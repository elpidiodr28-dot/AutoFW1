
#include <SPI.h>
#include <mcp_can.h>

// Pines SPI
#define CAN_SCK   18
#define CAN_MISO  19
#define CAN_MOSI  23
#define CAN_CS     5

MCP_CAN CAN0(CAN_CS);

// Identificadores CAN
#define ID_REQUEST    0x7E0
#define ID_BROADCAST  0x7DF
#define ID_RESPONSE   0x7E8

// Variables simuladas del motor
int temperatura = 85;
int rpm = 2500;

// Variables de recepcion
unsigned long rxId;
byte len = 0;
byte rxBuf[8];

// Imprimir trama CAN
void imprimirTrama(unsigned long id, byte longitud,
                   byte *datos) {

  Serial.printf("ID: 0x%03lX | DLC: %d | DATA: ",
                id, longitud);

  for (byte i = 0; i < longitud; i++) {
    Serial.printf("%02X ", datos[i]);
  }

  Serial.println();
}

// Enviar respuesta CAN
void enviarRespuesta(byte *datos) {

  byte estado = CAN0.sendMsgBuf(
    ID_RESPONSE, 0, 8, datos
  );

  if (estado == CAN_OK) {
    Serial.print("TX >> ");
    imprimirTrama(ID_RESPONSE, 8, datos);
  } else {
    Serial.println("ERROR al transmitir");
  }
}

// Responder temperatura
void responderTemperatura() {

  byte datos[8] = {
    0x03,
    0x41,
    0x05,
    (byte)(temperatura + 40),
    0x00,
    0x00,
    0x00,
    0x00
  };

  enviarRespuesta(datos);
}

// Responder RPM
void responderRPM() {

  uint16_t valor = rpm * 4;

  byte A = (valor >> 8) & 0xFF;
  byte B = valor & 0xFF;

  byte datos[8] = {
    0x04,
    0x41,
    0x0C,
    A,
    B,
    0x00,
    0x00,
    0x00
  };

  enviarRespuesta(datos);
}

void setup() {

  Serial.begin(115200);

  // Inicializar SPI
  SPI.begin(CAN_SCK, CAN_MISO, CAN_MOSI, CAN_CS);

  Serial.println("Iniciando ECU simulada...");

  // Inicializar MCP2515
  if (CAN0.begin(MCP_ANY,
                 CAN_125KBPS,
                 MCP_8MHZ) == CAN_OK) {

    Serial.println("MCP2515 inicializado correctamente");

  } else {

    Serial.println("ERROR al inicializar MCP2515");

    while (true) {
      delay(1000);
    }
  }

  // Configurar modo normal
  if (CAN0.setMode(MCP_NORMAL) != CAN_OK) {
    Serial.println("ERROR al configurar modo normal");

    while (true) {
      delay(1000);
    }
  }

  Serial.println("ECU lista");
  Serial.println("Esperando solicitudes OBD-II...");
}

void loop() {
static unsigned long ultimoDiagnostico = 0;

if (millis() - ultimoDiagnostico >= 3000) {

  ultimoDiagnostico = millis();

  Serial.print("EFLG: 0x");
  Serial.print(CAN0.getError(), HEX);

  Serial.print(" | Errores TX: ");
  Serial.print(CAN0.errorCountTX());

  Serial.print(" | Errores RX: ");
  Serial.print(CAN0.errorCountRX());

  Serial.print(" | Estado RX: ");
  Serial.println(CAN0.checkReceive());
}
  // Comprobar si existe una trama recibida
  if (CAN0.checkReceive() == CAN_MSGAVAIL) {

    if (CAN0.readMsgBuf(&rxId, &len, rxBuf) != CAN_OK) {
      return;
    }

    Serial.print("RX << ");
    imprimirTrama(rxId, len, rxBuf);

    // Verificar identificador CAN
    if (rxId != ID_REQUEST &&
        rxId != ID_BROADCAST) {
      return;
    }

    // Verificar longitud
    if (len < 3 || rxBuf[0] != 0x02) {
      return;
    }

    // Verificar servicio OBD-II
    if (rxBuf[1] != 0x01) {
      return;
    }

    // Identificar PID solicitado
    switch (rxBuf[2]) {

      case 0x05:
        Serial.println("Solicitud de temperatura");
        responderTemperatura();
        break;

      case 0x0C:
        Serial.println("Solicitud de RPM");
        responderRPM();
        break;

      default:
        Serial.println("PID no soportado");
        break;
    }
  }

  delay(1);
}
