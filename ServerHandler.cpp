#include <Arduino.h>
#include "ServerHandler.h"

#include <WebServer.h>
#include <HTTPClient.h>
#include <Arduino_JSON.h>

ServerHandler::ServerHandler(WebServer& server)
  : server(server) {
  this->manualTask = JSONVar();
  this->schedule = JSONVar();
}

void ServerHandler::begin() {
  const char* GET_SCHEDULE_ENDPOINT = "http://192.168.3.8:3030/api/control/schedule";
  JSONVar jsonData;
  for (int i = 0; i < 3; i++) {
    jsonData = JSON.parse(this->httpGET(GET_SCHEDULE_ENDPOINT));
    if (JSON.typeof(jsonData) == "undefined") {
      Serial.printf("Parsing input failed!. Retry: %d\n", i+1);
      delay(300);
      continue;
    }
    Serial.println("Success retrieving schedule");
    break;
  }


  if (jsonData.length() > 0) {
    this->schedule = jsonData;
  } else {
    this->schedule = JSON.parse("[]");
  }
  Serial.println("Schedule:");
  Serial.println(this->schedule);
  return;
}

String ServerHandler::httpGET(String url) {
  HTTPClient http;
  http.begin(url);
  String payload = "";
  int httpResponseCode = http.GET();
  if (httpResponseCode >= 200 && httpResponseCode < 300) {
    Serial.print("HTTP Response code: ");
    Serial.println(httpResponseCode);
    payload = http.getString();
  } else {
    Serial.print("Error code: ");
    Serial.println(httpResponseCode);
  }
  http.end();

  return payload;
}

void ServerHandler::httpPOST(String url, JSONVar body) {
  HTTPClient http;
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  String payload = JSONVar().stringify(body);
  Serial.print("Sending: ");
  Serial.println(payload);
  int httpResponseCode = http.POST(payload);
  if (httpResponseCode >= 200 && httpResponseCode < 300) {
    Serial.print("HTTP Response code: ");
    Serial.println(httpResponseCode);
    String response = http.getString();
    Serial.println(response);
  } else {
    Serial.print("Error code: ");
    Serial.println(httpResponseCode);
  }
  http.end();
}

void ServerHandler::httpDELETE(String url) {
  HTTPClient http;
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  int httpResponseCode = http.POST("{}");
  if (httpResponseCode >= 200 && httpResponseCode < 300) {
    Serial.print("HTTP Response code: ");
    Serial.println(httpResponseCode);
  } else {
    Serial.print("Error code: ");
    Serial.println(httpResponseCode);
  }
  http.end();
}

void ServerHandler::getServerTime() {
  const char* GET_TIME_ENDPOINT = "http://192.168.3.8:3030/api/get-time";
  JSONVar json_data;
  for (int i = 0; i < 3; i++) {
    json_data = JSON.parse(this->httpGET(GET_TIME_ENDPOINT));

    if (JSON.typeof(json_data) == "undefined") {
      Serial.printf("Parsing input failed!. Retry: %d\n", i + 1);
      if (i == 2) {
        return;
      }
      delay(300);
      continue;
    }
    break;
  }

  this->serverTime[0] = (int)json_data["year"];
  this->serverTime[1] = (int)json_data["month"];
  this->serverTime[2] = (int)json_data["day"];
  this->serverTime[3] = (int)json_data["hour"];
  this->serverTime[4] = (int)json_data["minute"];
  this->serverTime[5] = (int)json_data["second"];
  this->serverTime[6] = (int)json_data["dayOfWeek"];  // O lo que uses

  Serial.printf("Current Date & Time: %02d - %02d/%02d/%02d - %02d:%02d:%02d\n",
                this->serverTime[6],
                this->serverTime[2],
                this->serverTime[1],
                this->serverTime[0],
                this->serverTime[3],
                this->serverTime[4],
                this->serverTime[5]);
  // Serial.printf("Hora del server: %d\n", dateTime[4]);
  return;
}

void ServerHandler::addCORSHeader() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "*");
}

void ServerHandler::sendBadRequest() {
  Serial.println("Error con la solicitud");
  this->addCORSHeader();
  server.send(400, "application/json", "{\"error\":\"Bad request\"}");
  return;
}

JSONVar ServerHandler::parseIncomingRequest() {
  if (!server.hasArg("plain")) {
    return JSONVar();
  }

  String body = server.arg("plain");
  Serial.println("Datos recibidos:");
  Serial.println(body);

  // Parsear JSON recibido
  JSONVar jsonData = JSON.parse(body);

  if (JSON.typeof(jsonData) == "undefined") {
    return JSONVar();
  }

  return jsonData;
}

void ServerHandler::CORSController() {
  Serial.println("¡PETICIÓN OPTIONS RECIBIDA!");
  this->addCORSHeader();  // Envía las cabeceras CORS
  server.send(200);       // Responde 200 OK. No necesita cuerpo.
  return;
}

void ServerHandler::scheduleTasks() {
  JSONVar jsonData = parseIncomingRequest();

  if (JSON.typeof(jsonData) == "undefined") {
    sendBadRequest();
    return;
  }

  if (jsonData.length() > 0) {
    this->schedule = jsonData;
  } else {
    this->schedule = JSON.parse("[]");
  }

  this->addCORSHeader();
  server.send(200);
  return;
}

void ServerHandler::startManualIrrigation() {
  JSONVar jsonData = parseIncomingRequest();

  if (JSON.typeof(jsonData) == "undefined") {
    sendBadRequest();
    return;
  }

  this->manualTask = jsonData;
  this->addCORSHeader();
  server.send(200);
  return;
}

void ServerHandler::stopIrrigation(){
  JSONVar jsonData = parseIncomingRequest();

  if (JSON.typeof(jsonData) == "undefined") {
    sendBadRequest();
    return;
  }

  this->isStopped = (bool)jsonData["stopped"];
  this->addCORSHeader();
  server.send(200);
  return;
}

void ServerHandler::setupRoutes() {
  // server.on("/", HTTP_GET, handleRoot);
  server.on("/irrigate", HTTP_OPTIONS, [this]() {
    this->CORSController();
  });

  server.on("/schedule", HTTP_OPTIONS, [this]() {
    this->CORSController();
  });

  // --- Rutas POST ---
  server.on("/irrigate", HTTP_POST, [this]() {
    this->startManualIrrigation();
  });

  server.on("/stop", HTTP_POST, [this]() {
    this->stopIrrigation();
  });

  server.on("/schedule", HTTP_POST, [this]() {
    this->scheduleTasks();
  });
  return;
}

JSONVar ServerHandler::getManualTask() {
  return this->manualTask;
}

JSONVar ServerHandler::getSchedule() {
  return this->schedule;
}

bool ServerHandler::getStopStatus() {
  return this->isStopped;
}

const int* ServerHandler::getServerTimeArray() {
  this->getServerTime();
  return this->serverTime;
}

void ServerHandler::setStopStatus(bool status) {
  this->isStopped = status;
  return;
}

void ServerHandler::setManualTask(JSONVar manualTask) {
  this->manualTask = manualTask;
  return;
}

void ServerHandler::setSchedule(JSONVar schedule) {
  this->schedule = schedule;
  return;
}

void ServerHandler::setActiveTask(JSONVar task) {
  const char* POST_ACTIVE_TASK_ENDPOINT = "http://192.168.3.8:3030/api/control/status";
  this->httpPOST(POST_ACTIVE_TASK_ENDPOINT, task);
  return;
}

void ServerHandler::deleteActiveTask() {
  const char* DELETE_ACTIVE_TASK_ENDPOINT = "http://192.168.3.8:3030/api/control/irrigation";
  this->httpDELETE(DELETE_ACTIVE_TASK_ENDPOINT);
  return;
}
