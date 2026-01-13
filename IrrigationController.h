#ifndef IrrigationController_h
#define IrrigationController_h

#include <Arduino.h>
#include <Arduino_JSON.h>
#include <ESP32Time.h>

class IrrigationController {
  private:
    // Referencia al objeto RTC externo (no una copia)
    ESP32Time &rtc;

  public:
    // Constructor: Recibe el RTC ya instanciado
    IrrigationController(ESP32Time &rtcRef);

    /**
     * Verifica si una tarea específica debe estar ejecutándose AHORA.
     * @param task Objeto JSONVar con la estructura {dayOfWeek, hour, minute, duration, active...}
     * @return true (1) si está en curso, false (0) si no lo está (ya acabó o no ha empezado).
     */
    bool isTaskRunning(JSONVar task);
    bool isTimeForTask(JSONVar task);
};

#endif