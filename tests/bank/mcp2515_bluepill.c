#include <stddef.h>
#include <stdint.h>
#include "stm32f1xx.h"

/* ECU de banco independiente. SPI2, MCP2515 de 8 MHz, CAN clásico a 125 kbit/s. */
enum {
    MCP_WRITE = 0x02, MCP_READ = 0x03, MCP_BIT_MODIFY = 0x05,
    MCP_RTS_TXB0 = 0x81, MCP_RESET = 0xC0,
    MCP_CANSTAT = 0x0E, MCP_CANCTRL = 0x0F, MCP_CNF3 = 0x28,
    MCP_CANINTF = 0x2C, MCP_TXB0CTRL = 0x30, MCP_TXB0SIDH = 0x31,
    MCP_RXB0CTRL = 0x60, MCP_RXB1CTRL = 0x70,
    MCP_CONFIG = 0x80, MCP_MODE_MASK = 0xE0, MCP_ONE_SHOT = 0x08,
    MCP_RX_ANY = 0x60, MCP_RX_ROLLOVER = 0x04,
    MCP_RX_REMOTE = 0x08, MCP_EXTENDED_ID = 0x08, MCP_TX_PENDING = 0x08
};

/* 1: SPI sin respuesta válida, 2: configuración CAN fallida, 3: listo. */
static volatile uint32_t bank_status;
/* Dirección y último valor observado si falla una verificación. */
static volatile uint8_t bank_failed_register;
static volatile uint8_t bank_readback;

static void spi_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    RCC->APB1ENR |= RCC_APB1ENR_SPI2EN;
    (void)RCC->APB1ENR;
    GPIOB->BSRR = GPIO_BSRR_BS12;
    /* PB12 CS, PB13 SCK, PB14 MISO (entrada flotante), PB15 MOSI. */
#if CAN_SPI_OPEN_DRAIN
    GPIOB->CRH = (GPIOB->CRH & 0x0000FFFFU) | 0xE4E60000U;
#else
    GPIOB->CRH = (GPIOB->CRH & 0x0000FFFFU) | 0xA4A20000U;
#endif
    /* HSI/APB1 a 8 MHz, divisor 128. SPI modo 0, 8 bits, CS por software. */
    SPI2->CR1 = SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI | SPI_CR1_BR_2 | SPI_CR1_BR_1;
    SPI2->CR1 |= SPI_CR1_SPE;
}

static void select_mcp(void)
{
    GPIOB->BSRR = GPIO_BSRR_BR12;
}

static void deselect_mcp(void)
{
    while (SPI2->SR & SPI_SR_BSY) {}
    GPIOB->BSRR = GPIO_BSRR_BS12;
    /* Dejar CS liberado entre comandos. */
    for (unsigned n = 0; n < 8U; ++n) __NOP();
}

static uint8_t spi_byte(uint8_t value)
{
    while (!(SPI2->SR & SPI_SR_TXE)) {}
    SPI2->DR = value;
    while (!(SPI2->SR & SPI_SR_RXNE)) {}
    return (uint8_t)SPI2->DR;
}

static void read_registers(uint8_t address, uint8_t *bytes, size_t count)
{
    select_mcp();
    spi_byte(MCP_READ);
    spi_byte(address);
    while (count-- > 0U) *bytes++ = spi_byte(0U);
    deselect_mcp();
}

static uint8_t read_register(uint8_t address)
{
    uint8_t value;
    read_registers(address, &value, 1U);
    return value;
}

static void write_registers(uint8_t address, const uint8_t *bytes, size_t count)
{
    select_mcp();
    spi_byte(MCP_WRITE);
    spi_byte(address);
    while (count-- > 0U) spi_byte(*bytes++);
    deselect_mcp();
}

static void write_register(uint8_t address, uint8_t value)
{
    write_registers(address, &value, 1U);
}

static void clear_rx_flag(uint8_t flag)
{
    select_mcp();
    spi_byte(MCP_BIT_MODIFY);
    spi_byte(MCP_CANINTF);
    spi_byte(flag);
    spi_byte(0U);
    deselect_mcp();
}

static void start_can(void)
{
    select_mcp();
    spi_byte(MCP_RESET);
    deselect_mcp();
    for (unsigned n = 0; n < 16000U; ++n) __NOP();
    bank_status = 1U;
    if ((read_register(MCP_CANSTAT) & MCP_MODE_MASK) != MCP_CONFIG) return;

    bank_status = 2U;
    /* CNF3, CNF2, CNF1. TQ=0,5 us, segmentos 1+5+7+3, SJW=1 TQ. */
    static const uint8_t timing[] = {0x02U, 0xB4U, 0x01U};
    for (unsigned n = 0; n < sizeof(timing); ++n) {
        uint8_t address = (uint8_t)(MCP_CNF3 + n);
        write_register(address, timing[n]);
        uint8_t observed = read_register(address);
        if (observed != timing[n]) {
            bank_failed_register = address;
            bank_readback = observed;
            return;
        }
    }
    write_register(MCP_RXB0CTRL, MCP_RX_ANY | MCP_RX_ROLLOVER);
    write_register(MCP_RXB1CTRL, MCP_RX_ANY);
    write_register(MCP_CANCTRL, MCP_ONE_SHOT);
    for (unsigned n = 0; n < 32U; ++n) {
        uint8_t observed = read_register(MCP_CANSTAT);
        if ((observed & MCP_MODE_MASK) == 0U) {
            bank_status = 3U;
            return;
        }
        bank_readback = observed;
    }
    bank_failed_register = MCP_CANSTAT;
}

static uint8_t requested_pid(uint8_t rx_control, uint8_t flag)
{
    uint8_t rx[9]; /* CTRL, SIDH, SIDL, EID8, EID0, DLC, longitud, modo, PID. */
    read_registers(rx_control, rx, sizeof(rx));
    clear_rx_flag(flag);

    uint16_t id = (uint16_t)((uint16_t)rx[1] << 3U | rx[2] >> 5U);
    uint8_t dlc = rx[5] & 0x0FU;
    if ((rx[0] & MCP_RX_REMOTE) || (rx[2] & MCP_EXTENDED_ID) ||
        (id != 0x7E0U && id != 0x7DFU) || dlc < 3U || dlc > 8U ||
        rx[6] != 0x02U || rx[7] != 0x01U) {
        return 0U;
    }
    return rx[8];
}

static void reply(uint8_t pid)
{
    if (read_register(MCP_TXB0CTRL) & MCP_TX_PENDING) return;
    /* ID 0x7E8, DLC 8, servicio 41. Temperatura 85 °C y RPM 1000. */
    uint8_t tx[13] = {0xFDU, 0U, 0U, 0U, 8U, 3U, 0x41U, pid, 0x7DU};
    if (pid == 0x0CU) {
        tx[5] = 4U;
        tx[8] = 0x0FU;
        tx[9] = 0xA0U;
    } else if (pid != 0x05U) {
        return;
    }
    write_registers(MCP_TXB0SIDH, tx, sizeof(tx));
    select_mcp();
    spi_byte(MCP_RTS_TXB0);
    deselect_mcp();
}

int main(void)
{
    spi_init();
    start_can();
    while (bank_status == 3U) {
        uint8_t pending = read_register(MCP_CANINTF);
        if (pending & 1U) reply(requested_pid(MCP_RXB0CTRL, 1U));
        if (pending & 2U) reply(requested_pid(MCP_RXB1CTRL, 2U));
    }
    for (;;) {}
}
