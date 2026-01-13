#include <Arduino.h>

class IrrigationSystem {
  
  // Definición de los estados internos de la máquina
  enum SystemState {
    IDLE,               // 0. Esperando
    STARTING_V1,        // 1. Abre V1, espera 3s para bomba
    RUNNING_V1,         // 2. Regando Zona 1
    OVERLAP_V1_V2,      // 3. Abre V2, espera 3s (ambas abiertas)
    RUNNING_V2,         // 4. Cierra V1, Regando Zona 2
    OVERLAP_V2_V3,      // 5. Abre V3, espera 3s (ambas abiertas)
    RUNNING_V3,         // 6. Cierra V2, Regando Zona 3
    STOPPING_PUMP       // 7. Apaga bomba, espera 3s para cerrar V3
  };

private:
  // Miembros de hardware (Pines)
  int pumpPin;
  int valve1Pin;
  int valve2Pin;
  int valve3Pin;

  // Miembros de control de tiempo y estado
  SystemState currentState;
  unsigned long lastTime;
  unsigned long zoneDurationMs;
  const unsigned long SAFETY_DELAY_MS = 3000; // 3 segundos de seguridad

public:
  // Constructor: Inicializa los pines
  IrrigationSystem(int pPin, int v1Pin, int v2Pin, int v3Pin) {
    this->pumpPin = pPin;
    this->valve1Pin = v1Pin;
    this->valve2Pin = v2Pin;
    this->valve3Pin = v3Pin;
    
    this->currentState = IDLE;
    this->lastTime = 0;
    this->zoneDurationMs = 0;
  }

  // Método para configurar los pines
  void init() {
    pinMode(this->pumpPin, OUTPUT);
    pinMode(this->valve1Pin, OUTPUT);
    pinMode(this->valve2Pin, OUTPUT);
    pinMode(this->valve3Pin, OUTPUT);

    // Asegurar todo apagado al inicio
    this->stop();
  }

  // Método de emergencia o para forzar apagado
  void stop() {
    digitalWrite(this->pumpPin, HIGH);
    digitalWrite(this->valve1Pin, HIGH);
    digitalWrite(this->valve2Pin, HIGH);
    digitalWrite(this->valve3Pin, HIGH);
    this->currentState = IDLE;
    Serial.println("Irrigation System STOPPED.");
  }

  // Método para iniciar el ciclo
  void startIrrigation(int durationMinutes) {
    if (durationMinutes <= 0) return;

    // Calcular tiempo por zona (Total / 3)
    this->zoneDurationMs = (unsigned long)durationMinutes * 60 * 1000 / 3;

    Serial.println("--- INICIANDO RIEGO ---");
    Serial.print("Tiempo por zona (ms): ");
    Serial.println(this->zoneDurationMs);

    // PASO 1: Abrir Válvula 1 primero
    digitalWrite(this->valve1Pin, LOW); // change
    
    // Configurar estado inicial
    this->currentState = STARTING_V1;
    this->lastTime = millis();
  }

  // Método principal de lógic
  void update() {
    // Si está en reposo, no hacemos nada
    if (this->currentState == IDLE) return;

    unsigned long currentMillis = millis();

    switch (this->currentState) {
      
      // --- FASE DE ARRANQUE ---
      case STARTING_V1:
        // Esperamos 3s con V1 abierta antes de prender bomba
        if (currentMillis - this->lastTime >= this->SAFETY_DELAY_MS) {
          Serial.println("Seguridad OK -> Encendiendo Bomba (Zona 1)");
          digitalWrite(this->pumpPin, LOW); // change
          
          this->lastTime = currentMillis;
          this->currentState = RUNNING_V1;
        }
        break;

      // --- ZONA 1 ---
      case RUNNING_V1:
        if (currentMillis - this->lastTime >= this->zoneDurationMs) {
          Serial.println("Tiempo Z1 cumplido -> Abriendo V2 (Overlap)");
          digitalWrite(this->valve2Pin, LOW); // Preparamos siguiente vía // change
          
          this->lastTime = currentMillis;
          this->currentState = OVERLAP_V1_V2;
        }
        break;

      // --- TRANSICIÓN 1 a 2 ---
      case OVERLAP_V1_V2:
        // Esperamos 3s con AMBAS valvulas abiertas para aliviar presión
        if (currentMillis - this->lastTime >= this->SAFETY_DELAY_MS) {
          Serial.println("Overlap OK -> Cerrando V1 (Zona 2 Sola)");
          digitalWrite(this->valve1Pin, HIGH);
          
          this->lastTime = currentMillis;
          this->currentState = RUNNING_V2;
        }
        break;

      // --- ZONA 2 ---
      case RUNNING_V2:
        if (currentMillis - this->lastTime >= this->zoneDurationMs) {
          Serial.println("Tiempo Z2 cumplido -> Abriendo V3 (Overlap)");
          digitalWrite(this->valve3Pin, LOW); // change
          
          this->lastTime = currentMillis;
          this->currentState = OVERLAP_V2_V3;
        }
        break;

      // --- TRANSICIÓN 2 a 3 ---
      case OVERLAP_V2_V3:
        if (currentMillis - this->lastTime >= this->SAFETY_DELAY_MS) {
          Serial.println("Overlap OK -> Cerrando V2 (Zona 3 Sola)");
          digitalWrite(this->valve2Pin, HIGH);
          
          this->lastTime = currentMillis;
          this->currentState = RUNNING_V3;
        }
        break;

      // --- ZONA 3 ---
      case RUNNING_V3:
        if (currentMillis - this->lastTime >= this->zoneDurationMs) {
          Serial.println("Tiempo Z3 cumplido -> Apagando Bomba");
          digitalWrite(this->pumpPin, HIGH); // Apagar fuente de presión primero
          
          this->lastTime = currentMillis;
          this->currentState = STOPPING_PUMP;
        }
        break;

      // --- FASE DE APAGADO ---
      case STOPPING_PUMP:
        // Esperamos 3s para que caiga la presión residual antes de cerrar la ultima valvula
        if (currentMillis - this->lastTime >= this->SAFETY_DELAY_MS) {
          Serial.println("Presion baja -> Cerrando V3. Fin del ciclo.");
          digitalWrite(this->valve3Pin, HIGH);
          
          this->currentState = IDLE;
        }
        break;
        
      default:
        this->stop();
        break;
    }
  }

  // Helper para saber si está regando actualmente
  bool isIrrigating() {
    return (this->currentState != IDLE);
  }
};