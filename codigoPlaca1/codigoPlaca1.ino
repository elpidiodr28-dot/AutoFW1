
#include <SPI.h>
#include <mcp_can.h>

// Pines SPI
#define CAN_SCK   18
#define CAN_MISO  19
#define CAN_MOSI  23
#define CAN_CS     5

MCP_CAN CAN0(CAN_CS);

// Identificadores OBD-II
#define ID_REQUEST   0x7E0
#define ID_RESPONSE  0x7E8

String comando = "";

// Mostrar comandos disponibles
void mostrarAyuda() {

  Serial.println();
  Serial.println("===== ESCANER OBD-II =====");
  Serial.println("TEMP   - Solicitar temperatura");
  Serial.println("RPM    - Solicitar revoluciones");
  Serial.println("STATUS - Solicitar temperatura y RPM");
  Serial.println("HELP   - Mostrar comandos");
  Serial.println("==========================");
  Serial.println();
}

// Imprimir trama CAN
void imprimirTrama(unsigned long id, byte len,
                   byte *datos) {

  Serial.printf("ID: 0x%03lX | DLC: %d | DATA: ",
                id, len);

  for (byte i = 0; i < len; i++) {
    Serial.printf("%02X ", datos[i]);
  }

  Serial.println();
}

// Solicitar PID mediante CAN
void solicitarPID(byte pid) {

  byte datos[8] = {
    0x02,
    0x01,
    pid,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00
  };

  // Enviar solicitud
  byte estado = CAN0.sendMsgBuf(
    ID_REQUEST, 0, 8, datos
  );

  if (estado != CAN_OK) {
    Serial.println("ERROR: No se pudo transmitir");
    return;
  }

  Serial.print("TX >> ");
  imprimirTrama(ID_REQUEST, 8, datos);

  unsigned long inicio = millis();

  // Esperar respuesta durante 500 ms
  while (millis() - inicio < 500) {

    if (CAN0.checkReceive() == CAN_MSGAVAIL) {

      unsigned long rxId;
      byte len = 0;
      byte rxBuf[8];

      if (CAN0.readMsgBuf(&rxId, &len, rxBuf) != CAN_OK) {
        continue;
      }

      Serial.print("RX << ");
      imprimirTrama(rxId, len, rxBuf);

      // Verificar identificador y longitud
      if (rxId != ID_RESPONSE || len < 4) {
        continue;
      }

      // Verificar servicio y PID
      if (rxBuf[1] != 0x41 || rxBuf[2] != pid) {
        continue;
      }

      // Interpretar temperatura
      if (pid == 0x05 && rxBuf[0] == 0x03) {

        int temperatura = (int)rxBuf[3] - 40;

        Serial.print("Temperatura: ");
        Serial.print(temperatura);
        Serial.println(" C");

        return;
      }

      // Interpretar RPM
      if (pid == 0x0C && len >= 5 &&
          rxBuf[0] == 0x04) {

        float rpm =
          ((256UL * rxBuf[3]) + rxBuf[4]) / 4.0;

        Serial.print("RPM: ");
        Serial.println(rpm);

        return;
      }
    }

    delay(1);
  }

  Serial.println("TIMEOUT: Sin respuesta de la ECU");

Serial.print("EFLG: 0x");
Serial.println(CAN0.getError(), HEX);

Serial.print("Errores TX: ");
Serial.println(CAN0.errorCountTX());

Serial.print("Errores RX: ");
Serial.println(CAN0.errorCountRX());

Serial.print("Estado recepcion: ");
Serial.println(CAN0.checkReceive());
}

// Procesar comando recibido por terminal
void procesarComando(String cmd) {

  cmd.trim();
  cmd.toUpperCase();

  if (cmd == "TEMP") {

    Serial.println("Solicitando temperatura...");
    solicitarPID(0x05);

  } else if (cmd == "RPM") {

    Serial.println("Solicitando RPM...");
    solicitarPID(0x0C);

  } else if (cmd == "STATUS") {

    solicitarPID(0x05);
    delay(100);
    solicitarPID(0x0C);

  } else if (cmd == "HELP") {

    mostrarAyuda();

  } else {

    Serial.println("ERROR: Comando desconocido");
    Serial.println("Escriba HELP");
  }

  Serial.println();
  Serial.println("Esperando comando...");
}

void setup() {

  Serial.begin(115200);

  SPI.begin(
    CAN_SCK,
    CAN_MISO,
    CAN_MOSI,
    CAN_CS
  );

  Serial.println("Iniciando escaner OBD-II...");

  // Inicializar MCP2515
  if (CAN0.begin(
        MCP_ANY,
        CAN_125KBPS,
        MCP_8MHZ
      ) != CAN_OK) {

    Serial.println("ERROR al inicializar MCP2515");

    while (true) {
      delay(1000);
    }
  }

  Serial.println("MCP2515 inicializado correctamente");

  // Configurar modo normal
  //if (CAN0.setMode(MCP_LOOPBACK) != CAN_OK) {
  if (CAN0.setMode(MCP_NORMAL) != CAN_OK) {

    Serial.println("ERROR al configurar modo normal");

    while (true) {
      delay(1000);
    }
  }

  Serial.println("Escaner OBD-II listo");

  mostrarAyuda();

  Serial.println("Esperando comando...");
}

void loop() {

  // Esperar comando por puerto serie
  while (Serial.available() > 0) {

    char caracter = Serial.read();

    if (caracter == '\n' || caracter == '\r') {

      if (comando.length() > 0) {

        procesarComando(comando);
        comando = "";
      }

    } else {

      comando += caracter;
    }
  }

  delay(1);
}
