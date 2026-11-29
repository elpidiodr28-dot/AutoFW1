#include "autonode_build.h"

#if AUTONODE_CAN_MCP2515
#include "port_can.h"
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include <string.h>

enum {
    MCP_WRITE = 0x02, MCP_READ = 0x03, MCP_MODIFY = 0x05,
    MCP_RTS_TX0 = 0x81, MCP_RESET = 0xC0,
    MCP_CANSTAT = 0x0E, MCP_CANCTRL = 0x0F, MCP_CNF3 = 0x28,
    MCP_CANINTF = 0x2C, MCP_EFLG = 0x2D,
    MCP_TXB0CTRL = 0x30, MCP_TXB0SIDH = 0x31,
    MCP_RXB0CTRL = 0x60, MCP_RXB1CTRL = 0x70,
    MCP_MODE_MASK = 0xE0, MCP_CONFIG = 0x80, MCP_ONE_SHOT = 0x08,
    MCP_RX_ANY = 0x60, MCP_ROLLOVER = 0x04,
    MCP_RX0 = 0x01, MCP_RX1 = 0x02, MCP_TX0 = 0x04,
    MCP_REMOTE = 0x08, MCP_EXTENDED = 0x08, MCP_TX_PENDING = 0x08,
    MCP_ABORT_ALL = 0x10, MCP_RX_OVERFLOW = 0xC0
};

/* Driven exclusively from the communications task. INT is unconnected. */
static bool ready, tx_active;
static can_port_stats_t stats;

/* Last failed configuration check, available in GDB. */
static volatile uint8_t mcp2515_failed_register;
static volatile uint8_t mcp2515_readback;

static void spi_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    RCC->APB1ENR |= RCC_APB1ENR_SPI2EN;
    (void)RCC->APB1ENR;
    GPIOB->BSRR = GPIO_BSRR_BS12;
    /* PB12 CS, PB13 SCK, PB14 floating MISO, PB15 MOSI. */
    GPIOB->CRH = (GPIOB->CRH & 0x0000FFFFU) | 0xA4A20000U;
    /* Same SPI settings as the working bank image, 8 MHz / 128, mode 0. */
    SPI2->CR1 = SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI | SPI_CR1_BR_2 | SPI_CR1_BR_1;
    SPI2->CR1 |= SPI_CR1_SPE;
}

static bool spi_wait(uint32_t flag, bool set)
{
    /* Bound a peripheral fault without relying on a tick interrupt. */
    for (unsigned attempt = 0; attempt < 4096U; ++attempt) {
        if (((SPI2->SR & flag) != 0U) == set) return true;
    }
    return false;
}

static bool spi_byte(uint8_t out, uint8_t *in)
{
    if (!spi_wait(SPI_SR_TXE, true)) return false;
    SPI2->DR = out;
    if (!spi_wait(SPI_SR_RXNE, true)) return false;
    const uint8_t received = (uint8_t)SPI2->DR;
    if (in) *in = received;
    return true;
}

static bool transfer(const uint8_t *prefix, size_t prefix_size,
                     const uint8_t *out, uint8_t *in, size_t size)
{
    GPIOB->BSRR = GPIO_BSRR_BR12;
    bool ok = true;
    for (size_t i = 0; i < prefix_size && ok; ++i) ok = spi_byte(prefix[i], NULL);
    for (size_t i = 0; i < size && ok; ++i)
        ok = spi_byte(out ? out[i] : 0U, in ? &in[i] : NULL);
    const bool idle = spi_wait(SPI_SR_BSY, false);
    GPIOB->BSRR = GPIO_BSRR_BS12;
    for (unsigned n = 0; n < 8U; ++n) __NOP();
    return ok && idle;
}

static bool read_registers(uint8_t address, uint8_t *bytes, size_t count)
{
    const uint8_t command[] = {MCP_READ, address};
    return transfer(command, sizeof(command), NULL, bytes, count);
}

static bool write_registers(uint8_t address, const uint8_t *bytes, size_t count)
{
    const uint8_t command[] = {MCP_WRITE, address};
    return transfer(command, sizeof(command), bytes, NULL, count);
}

static bool modify_register(uint8_t address, uint8_t mask, uint8_t value)
{
    const uint8_t command[] = {MCP_MODIFY, address, mask, value};
    return transfer(command, sizeof(command), NULL, NULL, 0U);
}

static bool register_matches(uint8_t address, uint8_t mask, uint8_t expected)
{
    uint8_t observed = 0xFFU;
    if (read_registers(address, &observed, 1U) && (observed & mask) == expected)
        return true;
    mcp2515_failed_register = address;
    mcp2515_readback = observed;
    return false;
}

driver_status_t port_can_init(void)
{
    if (ready) return DRIVER_OK;
    spi_init();
    const uint8_t reset = MCP_RESET;
    if (!transfer(&reset, 1U, NULL, NULL, 0U)) return DRIVER_IO_ERROR;
    vTaskDelay(pdMS_TO_TICKS(5U));
    if (!register_matches(MCP_CANSTAT, MCP_MODE_MASK, MCP_CONFIG)) return DRIVER_IO_ERROR;

    /* 125 kbit/s with the bank modules' 8 MHz crystals. Write separately
     * and verify each register, as in the working bank image. */
    const uint8_t timing[] = {0x02U, 0xB4U, 0x01U};
    for (size_t i = 0; i < sizeof(timing); ++i) {
        const uint8_t address = (uint8_t)(MCP_CNF3 + i);
        if (!write_registers(address, &timing[i], 1U) ||
            !register_matches(address, 0xFFU, timing[i])) return DRIVER_IO_ERROR;
    }
    const uint8_t rx0 = MCP_RX_ANY | MCP_ROLLOVER;
    const uint8_t rx1 = MCP_RX_ANY;
    const uint8_t normal = MCP_ONE_SHOT;
    if (!write_registers(MCP_RXB0CTRL, &rx0, 1U) ||
        !write_registers(MCP_RXB1CTRL, &rx1, 1U) ||
        !write_registers(MCP_CANCTRL, &normal, 1U)) return DRIVER_IO_ERROR;

    for (unsigned attempt = 0U; attempt < 32U; ++attempt) {
        if (register_matches(MCP_CANSTAT, MCP_MODE_MASK, 0U)) {
            ready = true;
            return DRIVER_OK;
        }
    }
    return DRIVER_TIMEOUT;
}

driver_status_t port_can_send(const can_frame_t *frame)
{
    if (!frame || frame->fd || frame->brs || frame->extended ||
        frame->id > 0x7FFU || frame->length > 8U) return DRIVER_INVALID_ARG;
    if (!ready) return DRIVER_NOT_READY;
    if (tx_active) return DRIVER_BUSY;
    uint8_t control;
    if (!read_registers(MCP_TXB0CTRL, &control, 1U)) return DRIVER_IO_ERROR;
    if (control & MCP_TX_PENDING) return DRIVER_BUSY;

    uint8_t tx[13] = {(uint8_t)(frame->id >> 3U), (uint8_t)(frame->id << 5U),
                      0U, 0U, frame->length};
    memcpy(&tx[5], frame->data, frame->length);
    const uint8_t request = MCP_RTS_TX0;
    if (!modify_register(MCP_CANINTF, MCP_TX0, 0U) ||
        !write_registers(MCP_TXB0SIDH, tx, 5U + frame->length) ||
        !transfer(&request, 1U, NULL, NULL, 0U)) return DRIVER_IO_ERROR;
    tx_active = true;
    return DRIVER_OK;
}

driver_status_t port_can_tx_result(void)
{
    if (!ready || !tx_active) return DRIVER_NOT_READY;
    uint8_t control, flags;
    if (!read_registers(MCP_TXB0CTRL, &control, 1U)) return DRIVER_IO_ERROR;
    if (control & MCP_TX_PENDING) return DRIVER_BUSY;
    if (!read_registers(MCP_CANINTF, &flags, 1U)) return DRIVER_IO_ERROR;
    tx_active = false;
    if (!(flags & MCP_TX0)) {
        stats.tx_errors++;
        return DRIVER_IO_ERROR;
    }
    stats.tx_ok++;
    return DRIVER_OK;
}

driver_status_t port_can_abort_tx(void)
{
    if (!ready) return DRIVER_NOT_READY;
    if (!tx_active) return DRIVER_OK;
    uint8_t control;
    if (!modify_register(MCP_CANCTRL, MCP_ABORT_ALL, MCP_ABORT_ALL) ||
        !read_registers(MCP_TXB0CTRL, &control, 1U)) return DRIVER_IO_ERROR;
    if (control & MCP_TX_PENDING) return DRIVER_BUSY;
    if (!modify_register(MCP_CANCTRL, MCP_ABORT_ALL, 0U)) return DRIVER_IO_ERROR;
    tx_active = false;
    return DRIVER_OK;
}

static driver_status_t poll_frame(can_frame_t *frame)
{
    uint8_t flags[2];
    if (!read_registers(MCP_CANINTF, flags, sizeof(flags))) return DRIVER_IO_ERROR;
    const uint8_t overflow = flags[1] & MCP_RX_OVERFLOW;
    if (overflow) {
        if (!modify_register(MCP_EFLG, overflow, 0U)) return DRIVER_IO_ERROR;
        stats.rx_dropped += overflow == MCP_RX_OVERFLOW ? 2U : 1U;
    }

    for (uint8_t slot = MCP_RX0; slot <= MCP_RX1; slot <<= 1U) {
        if (!(flags[0] & slot)) continue;
        const uint8_t address = slot == MCP_RX0 ? MCP_RXB0CTRL : MCP_RXB1CTRL;
        uint8_t rx[14]; /* CTRL, four identifier bytes, DLC and eight data bytes. */
        if (!read_registers(address, rx, sizeof(rx)) ||
            !modify_register(MCP_CANINTF, slot, 0U)) return DRIVER_IO_ERROR;
        const uint32_t id = ((uint32_t)rx[1] << 3U) | (rx[2] >> 5U);
        const uint8_t length = rx[5] & 0x0FU;
        if ((rx[0] & MCP_REMOTE) || (rx[2] & MCP_EXTENDED) || length > 8U) {
            stats.rx_rejected++;
            continue;
        }
        if (id != 0x7DFU && id != 0x7E0U && id != 0x7E8U) continue;
        *frame = (can_frame_t){.id = id, .length = length};
        memcpy(frame->data, &rx[6], length);
        stats.rx++;
        return DRIVER_OK;
    }
    return DRIVER_TIMEOUT;
}

driver_status_t port_can_receive_wait(can_frame_t *frame, uint32_t timeout_ms)
{
    if (!frame || timeout_ms > 1000U) return DRIVER_INVALID_ARG;
    if (!ready) return DRIVER_NOT_READY;
    const TickType_t start = xTaskGetTickCount();
    const TickType_t timeout = pdMS_TO_TICKS(timeout_ms);
    const TickType_t poll_interval = pdMS_TO_TICKS(3U);
    for (;;) {
        const driver_status_t status = poll_frame(frame);
        if (status == DRIVER_IO_ERROR) stats.errors++;
        const TickType_t elapsed = xTaskGetTickCount() - start;
        if (status != DRIVER_TIMEOUT || elapsed >= timeout) return status;
        const TickType_t remaining = timeout - elapsed;
        /* Let the lower-priority UART logger transmit between SPI polls. */
        vTaskDelay(remaining < poll_interval ? remaining : poll_interval);
    }
}

driver_status_t port_can_receive(can_frame_t *frame)
{
    return port_can_receive_wait(frame, 0U);
}

driver_status_t port_can_get_stats(can_port_stats_t *value)
{
    if (!value) return DRIVER_INVALID_ARG;
    *value = stats;
    return DRIVER_OK;
}
#endif
