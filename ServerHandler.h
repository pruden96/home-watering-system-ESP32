#ifndef ServerHandler_h
#define ServerHandler_h

#include <WebServer.h>
#include <Arduino_JSON.h>

class ServerHandler {
private:
  // Fields
  WebServer &server;
  JSONVar schedule;
  JSONVar manualTask;
  bool isStopped = false;
  int serverTime[7];

  // Methods
  String httpGET(String url);
  void httpPOST(String url, JSONVar body);
  void httpDELETE(String url);
  JSONVar parseIncomingRequest();
  void getServerTime();  // Fetch GET
  void addCORSHeader();
  void sendBadRequest();
  void scheduleTasks();          // POST
  void startManualIrrigation();  // POST
  void stopIrrigation();         // POST
  void CORSController();         // OPTIONS


public:
  // Constructor
  ServerHandler(WebServer &server);

  // Methods
  void begin();
  JSONVar getSchedule();
  JSONVar getManualTask();
  bool getStopStatus();
  const int* getServerTimeArray();
  void setStopStatus(bool status);
  void setupRoutes();
  void setManualTask(JSONVar manualTask);
  void setSchedule(JSONVar schedule);
  void setActiveTask(JSONVar task);
  void deleteActiveTask();
};
#endif