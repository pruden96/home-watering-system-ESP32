#include "IrrigationController.h"
#include <Arduino_JSON.h>

IrrigationController::IrrigationController(ESP32Time &rtcRef)
  : rtc(rtcRef) {
  // Inicializamos la referencia
}

bool IrrigationController::isTaskRunning(JSONVar task) {

  if (JSON.typeof(task) == "undefined" || task.length() == 0) {
    return false;
  }

  bool isActive = (bool)task["active"];
  if (!isActive) {
    return false;  // Si está desactivada, no corre.
  }

  // 2. Verificación de Día
  // NOTA: ESP32Time suele usar 0=Domingo, 1=Lunes... 6=Sábado.
  int currentDay = rtc.getDayofWeek();

  JSONVar days = task["dayOfWeek"];
  bool validDay = false;
  for (int i = 0; i < days.length(); i++) {
    if ((int)days[i] == currentDay) {
      validDay = true;
      break;
    }
  }
  if (!validDay) return false;

  // 3. Convertir hora actual a "minutos del día"
  // getHour(true) devuelve formato 24h (0-23)
  int currentMinutesOfDay = (rtc.getHour(true) * 60) + rtc.getMinute();

  // 4. Calcular inicio y fin de la tarea en "minutos del día"
  int startHour = (int)task["hour"];
  int startMinute = (int)task["minute"];
  int duration = (int)task["duration"];

  int taskStartMinutes = (startHour * 60) + startMinute;
  int taskEndMinutes = taskStartMinutes + duration;

  // 5. Comparación de Rango
  if (currentMinutesOfDay >= taskStartMinutes && currentMinutesOfDay < taskEndMinutes) {
    return true;  // La tarea está EN CURSO
  }

  return false;  // La tarea ya terminó o no ha empezado
}

bool IrrigationController::isTimeForTask(JSONVar task) {
  if (JSON.typeof(task) == "undefined" || task.length() == 0) {
    return false;
  }

  // 1. Verificación rápida: Está activa la tarea?
  bool isActive = (bool)task["active"];
  if (!isActive) {
    return false;
  }

  int currentDay = rtc.getDayofWeek();
  int currentHour = rtc.getHour(true);
  int currentMinute = rtc.getMinute();

  JSONVar days = task["dayOfWeek"];
  int taskHour = (int)task["hour"];
  int taskMinute = (int)task["minute"];

  bool validDay = false;
  for (int i = 0; i < days.length(); i++) {
    if ((int)days[i] == currentDay) {
      validDay = true;
      break;
    }
  }

  if (!validDay) return false;

  if (currentHour != taskHour) {
    return false;  // No es el día correcto
  }

  if (currentMinute != taskMinute) {
    return false;  // No es el día correcto
  }

  return true;
}