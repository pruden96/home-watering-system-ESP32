#include <WiFi.h>
#include <WebServer.h>
#include <Arduino_JSON.h>
#include <ESP32Time.h>
#include "ServerHandler.h"
#include "IrrigationController.h"
#include "IrrigationSystem.h"

// ===== I/O ========
// Definir pines
#define PUMP_PIN 22
#define V1_PIN 18
#define V2_PIN 19
#define V3_PIN 21

// ======= CLASE DE CONTROL DE VALVULAS ========
// Instanciar la clase (Valvula 1, 2, 3 y Bomba)
IrrigationSystem irrigation(PUMP_PIN, V1_PIN, V2_PIN, V3_PIN);


// ===== CONFIGURACIÓN WiFi =====
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// ===== CREACIÓN DEL SERVIDOR =====
WebServer server(80);
ServerHandler controller(server);

// ===== CREACION DEL RELOJ DE TIEMPO REAL RTC =====
ESP32Time rtc;

// ===== CREACIÓN DEL CONTROLADOR DE RIEGO ======
IrrigationController irrigationCtrl(rtc);

// VARIABLES GLOBALES
int scheduleIndex = 0;
String type;
bool isManual = false;
bool isAuto = false;

// ===== MANEJADOR DE CILOS =====
volatile unsigned long lastTime = 0;
unsigned long timerDelay = 5000;  // Ciclo de solicitud del tiempo actual en ms

// ===== WiFi SETUP =====
void wifiSetup() {
  WiFi.begin(ssid, password);
  Serial.println("Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("Connected to WiFi network with IP Address: ");
  Serial.println(WiFi.localIP());
}

void setup() {
  Serial.begin(115200);
  wifiSetup();

  // <------ INICIO DEL SERVIDOR ------>
  controller.setupRoutes();
  server.begin();
  controller.begin();
  Serial.println("Servidor iniciado");

  // <------ TIME SYNC ------>
  const int* dateTime = controller.getServerTimeArray();
  rtc.setTime(dateTime[5], dateTime[4], dateTime[3], dateTime[2], dateTime[1], dateTime[0]);

  // <----- CONTROL DE VALVULAS ------->
  irrigation.init();
}

void loop() {
  server.handleClient();

  // Esto maneja los millis, cambios de válvula y apagado automático
  irrigation.update();

  JSONVar activeTask = JSONVar();

  if (millis() - lastTime >= timerDelay) {

    // --- BLOQUE DE STOP ---
    bool stop = controller.getStopStatus();
    if (stop) {
      Serial.println("ORDEN DE PARADA RECIBIDA");
      irrigation.stop();  // FRENAMOS EL HARDWARE INMEDIATAMENTE

      // Limpieza de estados lógicos
      isManual = false;
      isAuto = false;
      controller.setManualTask(JSONVar());
      controller.setStopStatus(false);
    }

    // Si el hardware está ocupado regando, NO buscamos nuevas tareas
    if (irrigation.isIrrigating()) {
      lastTime = millis();
      return;
    }

    // --- BLOQUE DE BÚSQUEDA DE TAREAS (Solo si el hardware está libre) ---

    // 1. Revisar Tarea Manual (Prioridad Alta)
    JSONVar manualTask = controller.getManualTask();
    if (!(JSON.typeof(manualTask) == "undefined")) {
      if (!isManual) {
        controller.setActiveTask(manualTask);
      }
      isManual = true;
      type = "MANUAL";
      activeTask = manualTask;  // Asignamos directamente
    }

    // 2. Revisar Schedule (Solo si no hay manual)
    JSONVar schedule = controller.getSchedule();
    if (!(JSON.typeof(schedule) == "undefined")) {
      for (int i = 0; i < schedule.length(); i++) {
        if (irrigationCtrl.isTimeForTask(schedule[i])) {
          scheduleIndex = i;
          controller.setManualTask(JSONVar());  // Limpiar manual porsiaca
          isManual = false;

          if (!isAuto) {
            controller.setActiveTask(schedule[scheduleIndex]);
          }
          isAuto = true;
          type = "AUTOMATICO";
          activeTask = schedule[i];  // Asignamos la tarea encontrada
          break;
        }
      }
    }

    // --- BLOQUE DE EJECUCIÓN ---

    // Aquí validamos
    bool logicalRunCondition = false;

    // Si ya detectamos tarea arriba, activeTask no será null/undefined
    if (!(JSON.typeof(activeTask) == "undefined")) {
      logicalRunCondition = irrigationCtrl.isTaskRunning(activeTask);
    }

    if (logicalRunCondition) {
      // Solo iniciamos si el hardware NO está ya regando
      if (!irrigation.isIrrigating()) {
        int duration = (int)activeTask["duration"];

        Serial.print("Iniciando Riego: ");
        Serial.print(type);
        Serial.print(" por ");
        Serial.print(duration);
        Serial.println(" minutos.");

        irrigation.startIrrigation(duration);
      }
    } else {
      // Lógica de limpieza cuando no hay tareas
      if (!irrigation.isIrrigating()) {
        // Solo limpiamos banderas si realmente todo está apagado
        if (isManual) controller.setManualTask(JSONVar());
        if (isAuto || isManual) controller.deleteActiveTask();
        isManual = false;
        isAuto = false;
        // Serial.println("SISTEMA EN ESPERA (IDLE)");
      }
    }

    lastTime = millis();
  }
}
