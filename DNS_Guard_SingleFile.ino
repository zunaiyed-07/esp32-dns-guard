/*
  Single-file amalgamation of the ESP32_AdBlocker v5.1 firmware.
  Target: ESP32-S3 N16R8; Arduino-ESP32 core 3.1.1 or newer.
  Built-in web pages are embedded below; no separate data upload is required.
  Source components are kept inline; see each section marker for provenance.
*/

/* ===== globals.h ===== */
#line 1 "globals.h"
// Global generic declarations
//
// s60sc 2021, 2022, 2026
#include "esp_arduino_version.h"

#if ESP_ARDUINO_VERSION < ESP_ARDUINO_VERSION_VAL(3, 1, 1)
#error Must be compiled with arduino-esp32 core v3.1.1 or higher
#endif

#if (__has_include("../devUtilities.cpp") || __has_include("./devUtilities.cpp"))
#define DEV_ONLY
#endif
#ifdef DEV_ONLY
// to compile with -Wall -Werror=all -Wextra
#pragma GCC diagnostic error "-Wformat=2"
#pragma GCC diagnostic ignored "-Wformat-truncation"
#pragma GCC diagnostic ignored "-Wformat-y2k"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
//#pragma GCC diagnostic ignored "-Wunused-variable"
//#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
//#pragma GCC diagnostic ignored "-Wignored-qualifiers"
//#pragma GCC diagnostic ignored "-Wclass-memaccess"
#pragma GCC diagnostic ignored "-Wvolatile"
#endif

/******************** Libraries *******************/

#include "Arduino.h"
#include <ESPmDNS.h> 
#include "lwip/sockets.h"
#include <charconv>
#include <vector>
#include "ping/ping_sock.h"
#include <Preferences.h>
#if (!CONFIG_IDF_TARGET_ESP32C3 && !CONFIG_IDF_TARGET_ESP32S2)
#include <SD_MMC.h>
#endif
#include <LittleFS.h>
#include <FFat.h>
#include <sstream>
#include <Update.h>
#include <WiFi.h>
#include <ETH.h>
#ifdef APP_BT_ENABLED
#include <esp_bt.h>
#endif
#include <HTTPClient.h>
#include <NetworkClient.h> 
#include <NetworkClientSecure.h> 
#include <WiFiClientSecure.h>
#include <esp_http_server.h>
#include <esp_https_server.h>
#include "esp_sntp.h"
#include "driver/uart.h"
#include <atomic>

// ADC
#define ADC_ATTEN ADC_11db
#define ADC_SAMPLES 16
#if CONFIG_IDF_TARGET_ESP32S3 || CONFIG_IDF_TARGET_ESP32S2
#define ADC_BITS 13
#define MAX_ADC 8191 // maximum ADC value at given resolution
#else
#define ADC_BITS 12
#define MAX_ADC 4095 // maximum ADC value at given resolution
#endif
#define CENTER_ADC (MAX_ADC / 2) 

// data folder defs
#define DATA_DIR "/data"
#define HTML_EXT ".htm"
#define TEXT_EXT ".txt"
#define JS_EXT ".js"
#define CSS_EXT ".css"
#define ICO_EXT ".ico"
#define SVG_EXT ".svg"
#define JPG_EXT ".jpg"
#define CONFIG_FILE_PATH DATA_DIR "/configs" TEXT_EXT
#define LOG_FILE_PATH DATA_DIR "/log" TEXT_EXT
#define OTA_FILE_PATH DATA_DIR "/OTA" HTML_EXT
#define COMMON_JS_PATH DATA_DIR "/common" JS_EXT 
#define WEBDAV "/webdav"
#define GITHUB_HOST "raw.githubusercontent.com"
#define FILLSTAR "****************************************************************"
#define DELIM '~'

// general defs
#define ONEMEG (1024 * 1024)
#define MAX_PWD_LEN 64
#define MAX_HOST_LEN 32
#define MAX_IP_LEN 16
#define BOUNDARY_VAL "123456789000000000000987654321"
#define SF_LEN 128
#define WAV_HDR_LEN 44
#define RAM_LOG_LEN (512 * 13) // size of system message log in bytes stored in slow RTC ram (max 8KB - vars)
#define MIN_STACK_FREE 512
#define STARTUP_FAIL "Startup Failure: "
#define MAX_PAYLOAD_LEN 672 // set bigger than any incoming websocket payload (20ms audio)
#define NULL_TEMP -127
#define OneMHz 1000000
#define USECS 1000000
#define MAGIC_NUM 987654321
#define MAX_FAIL 5
#define PANIC_DELAY 5 // seconds before restart after panic
#define DAY_LENGTH (24 * 60 * 60) // in secs
#define LOG_MAX_ARGS 8   // max arguments per log message
#define LOG_STR_AREA 128 // store %s arguments for one message
#define HB_PING 0xF0
#define HB_PONG 0xF1

enum RemoteFail {SETASSIST, GETEXTIP, TGRAMCONN, FSFTP, EMAILCONN, EXTERNALHB, BLOCKLIST, GETEXTMSL, GETEXTMAG, GETEXTNOCT, REMFAILCNT}; // REMFAILCNT always last
enum class Brightness : uint8_t  { Off = 0, Low, Medium, High, Full, Count }; //  Perceived brightness 25/50/75/100%
enum class LedType : uint8_t { Mono = 0, WS2812, RGB3Pin }; // Status LED type

// global mandatory app specific functions, in appSpecific.cpp 
bool appDataFiles();
bool appSetup(); 
bool appSpecificSMTP();
esp_err_t appSpecificSustainHandler(httpd_req_t* req);
esp_err_t appSpecificWebHandler(httpd_req_t *req, const char* variable, const char* value);
void appSpecificWsBinHandler(uint8_t* wsMsg, size_t wsMsgLen);
void appSpecificWsHandler(const char* wsMsg);
void appSpecificTelegramTask(void* p);
char* buildAppJsonString(bool filter);
bool updateAppStatus(const char* variable, const char* value, bool fromUser = true);

// global general utility functions in utils.cpp / utilsFS.cpp / peripherals.cpp etc
void auxProcess(const uint8_t* payload, uint8_t length);
void auxPeriphSend(const char cmd, int controlVal = 0, bool cmdOnly = true);
void auxResponse(const uint8_t* payload, uint8_t length);
void buildJsonString(uint8_t filter);
bool calcProgress(int progressVal, int totalVal, int percentReport, uint8_t &pcProgress);
bool changeExtension(char* fileName, const char* newExt);
bool checkAlarm();
bool checkAppReady();
bool checkAuth(httpd_req_t* req);
void checkDataFiles();
bool checkFreeStorage();
bool checkI2Cdevice(const char* devName);
void checkMemory(const char* source = "");
uint32_t checkStackUse(TaskHandle_t thisTask, int taskIdx);
void debugMemory(const char* caller);
void dateFormat(char* inBuff, size_t inBuffLen, bool isFolder);
void deleteFolderOrFile(const char* deleteThis);
void devCheck();
void devSetup();
void doAppPing(bool timeSynced);
void doRestart(const char* restartStr);
esp_err_t downloadFile(File& df, httpd_req_t* req);
void dumpAllocs(const char* caller = "", uint32_t minSize = 4096);
void emailAlert(const char* _subject, const char* _message);
const char* encode64(const char* inp);
const uint8_t* encode64chunk(const uint8_t* inp, size_t rem);
const char* espErrMsg(esp_err_t errCode);
void externalAlert(const char* subject, const char* message);
bool externalPeripheral(byte pinNum, uint32_t outputData = 0);
esp_err_t extractHeaderVal(httpd_req_t *req, const char* variable, char* value, size_t valueSize);
esp_err_t extractQueryKeyVal(httpd_req_t *req, char* variable, char* value, size_t valueSize);
esp_err_t fileHandler(httpd_req_t* req, bool download = false);
void flush_log(bool andClose = false);
char* fmtSize (uint64_t sizeVal);
void formatElapsedTime(char* timeStr, uint32_t timeVal, bool noDays = false);
void formatHex(const char* inData, size_t inLen);
const char* formatIPstr(bool getAP = false);
bool formatSDcard();
bool fsStartTransfer(const char* fileFolder);
const char* getEncType(int ssidIndex);
void getExtIP();
time_t getEpoch();
size_t getFreeStorage();
uint32_t getFrequency();
int getLogStartPtr(int startPtr);
float getNTCcelsius(uint16_t resistance, float oldTemp);
void goToSleep(bool deepSleep);
bool handleWebDav(httpd_req_t* rreq);
void initStatus(int cfgGroup, int delayVal);
bool isPathTraversal(const char* path);
void killSocket(int skt = -99);
bool getJsonValue(const char* json, const char* key, char* value, const char* nestedKey = nullptr, int occurrence = 1);
void listBuff(const uint8_t* b, size_t len); 
bool listDir(const char* fname, char* jsonBuff, size_t jsonBuffLen, const char* extension);
void loadCerts();
bool loadConfig();
bool logFlush(uint32_t timeout_ms);
void logLine();
bool logSetup();
void OTAprereq();
bool parseJson(int rxSize);
bool prepFreq(int maxFreq, int sampleInterval);
bool prepI2C();
void prepPeripherals();
void prepSMTP();
bool prepTelegram();
void prepTemperature();
void prepUpload();
void printAllTasksInfo();
void reloadConfigs();
float readInternalTemp();
float readTemperature(bool isCelsius, bool onlyDS18 = false);
float readVoltage();
void logReleaseEspLog();
void remote_log_init();
void remoteServerClose(Client& client);
bool remoteServerConnect(Client& client, const char* host, uint16_t port, uint8_t idx);
bool remoteServerConnect(NetworkClientSecure& client, const char* host, uint16_t port, uint8_t idx);
bool remoteServerConnect(NetworkClientSecure& client, const char* host, uint16_t port, const char* cert, uint8_t idx);
void remoteServerReset();
void removeChar(char* s, char c);
void replaceChar(char* s, char c, char r);
void resetCrashLoop();
void reset_log();
void resetWatchDog(int wdIndex, uint32_t wdTimeout = 1);
bool retrieveConfigVal(const char* variable, char* value);
void runStatusCheck();
void runTaskStats(bool _onceOnly = false);
void saveRamLog(const char* ramLogName);
esp_err_t sendChunks(File df, httpd_req_t *req, bool endChunking = true);
void sendSSE(const char* eventType, const char* eventData);
void setFolderName(const char* fname, char* fileName, size_t fileNameSize);
void setLamp(uint8_t lampLevel);
void setPeripheralResponse(const byte pinNum, const uint32_t responseData);
void setupADC();
void showHWM(const char* msg);
void showProgress(const char* marker = ".");
void showSys();
uint16_t smoothAnalog(int analogPin, int samples = ADC_SAMPLES);
float smoothSensor(float latestVal, float smoothedVal, float alpha);
void startOTAtask();
void startSecTimer(bool startTimer);
bool startStorage();
bool startWebServer();
void stopPing();
void syncToBrowser(uint32_t browserUTC);
char* toCase(char *s, bool toLower = true);
char* trim(char* str);
bool uartTxPayload(const uint8_t *payload, uint8_t length);
void updateAuthCache();
bool updateConfigVect(const char* variable, int value);
bool updateConfigVect(const char* variable, const char* value);
void updateStatus(const char* variable, const char* _value, bool fromUser = true);
esp_err_t uploadHandler(httpd_req_t *req);
void urlDecode(char* inVal);
bool urlEncode(const char* inVal, char* encoded, size_t maxSize);
bool updateGNSS();
uint32_t usePeripheral(const byte pinNum, const uint32_t receivedData);
bool utilsStartup();
void wsAsyncSendBinary(uint8_t* data, size_t len);
bool wsAsyncSendJson(const char* dataType, const char* wsData);
bool wsAsyncSendText(const char* wsData);

// unified networking helpers (WiFi or Ethernet)
bool startNetwork(bool firstcall = true);
const char* netMacAddress();
int netRSSI();
bool netIsConnected();
// mqtt.cpp
void startMqttClient();  
void stopMqttClient();  
void mqttPublish(const char* payload);
void mqttPublishPath(const char* suffix, const char* payload, const char *device = "sensor");
// telegram.cpp
bool getTgramUpdate(char* response);
bool sendTgramMessage(const char* info, const char* item, const char* parseMode);
bool sendTgramPhoto(uint8_t* photoData, size_t photoSize, const char* caption);
bool sendTgramFile(const char* fileName, const char* contentType, const char* caption);
void tgramAlert(const char* subject, const char* message);
// externalHeartbeat.cpp
void sendExternalHeartbeat();

/******************** Global utility declarations *******************/

extern char AP_SSID[];
extern char AP_Pass[];
extern char AP_ip[];
extern char AP_sn[];
extern char AP_gw[];

extern int netMode; // 0=WiFi, 1=Ethernet, 2=Eth+AP
extern char hostName[]; //Host name for ddns
extern char ST_SSID[]; //Router ssid
extern char ST_Pass[]; //Router passd
extern bool useHttps;
extern bool useSecure;
extern bool useFtps;

extern char ST_ip[]; //Leave blank for dhcp
extern char ST_sn[];
extern char ST_gw[];
extern char ST_ns1[];
extern char ST_ns2[];
extern char extIP[];

extern int ethCS;   // chip select
extern int ethInt;  // interrupt
extern int ethRst;  // reset
extern int ethSclk; // SPI clock
extern int ethMiso; // SPI data pin
extern int ethMosi; // SPI data pin

extern char Auth_Name[]; 
extern char Auth_Pass[];

extern int responseTimeoutSecs; // how long to wait for remote server in secs
extern bool allowAP; // set to true to allow AP to startup if cannot reconnect to STA (router)
extern uint32_t wifiTimeoutSecs; // how often to check wifi status
extern bool wifiPower;
extern uint8_t percentLoaded;
extern int refreshVal;
extern bool dataFilesChecked;
extern char ipExtAddr[];
extern bool doGetExtIP;
extern bool setExtIP;
extern bool usePing; // set to false if problems related to this issue occur: https://github.com/s60sc/ESP32-CAM_MJPEG2SD/issues/221
extern uint16_t sustainId;
extern bool heartBeatDone;
extern TaskHandle_t heartBeatHandle;
extern TaskHandle_t checkDataHandle;
extern TaskHandle_t statusCheckHandle;
extern char portFwd[];
extern float latLon[];
extern uint32_t deepSleepTimer;

// remote file server
extern char fsServer[];
extern char ftpUser[];
extern uint16_t fsPort;
extern char FS_Pass[];
extern char fsWd[];
extern bool autoUpload;
extern bool deleteAfter;
extern bool fsUse;
extern char inFileName[];

//  SMTP server
extern char smtp_login[];
extern char SMTP_Pass[];
extern char smtp_email[];
extern char smtp_server[];
extern uint16_t smtp_port;
extern bool smtpUse; // whether or not to use smtp
extern int emailCount;

// Mqtt broker
extern bool mqtt_active;
extern char mqtt_broker[];
extern char mqtt_port[];
extern char mqtt_user[];
extern char mqtt_user_Pass[];
extern char mqtt_topic_prefix[];  

// control sending alerts 
extern size_t alertBufferSize;
extern size_t maxAlertBuffSize;
extern byte* alertBuffer;

// Telegram
extern bool tgramUse;
extern char tgramToken[];
extern char tgramChatId[];
extern char tgramHdr[];

// web serve
extern char timezone[];
extern char ntpServer[];
extern const char* setupPage_html;
extern const char* loginPage_html;
extern const char* otaPage_html;
extern const char* failPageS_html;
extern const char* failPageE_html;
extern char startupFailure[];
extern char* serverCerts[];

// app status
extern uint8_t alarmHour;
extern char* jsonBuff; 
extern bool dbgVerbose;
extern bool sdLog;
extern int logType;
extern char messageLog[];
extern uint16_t mlogEnd;
extern bool timeSynchronized;
extern bool monitorOpen;
extern time_t currEpoch;
extern bool RCactive;
extern int wakePin;
extern int wakeLevel;
extern UBaseType_t uxHighWaterMarkArr[];
extern UBaseType_t STACK_MEM;
extern bool appSetupDone;

// SD storage
extern int sdMinCardFreeSpace; // Minimum amount of card free Megabytes before freeSpaceMode action is enabled
extern int sdFreeSpaceMode; // 0 - No Check, 1 - Delete oldest dir, 2 - Upload to ftp and then delete folder on SD 
extern bool formatIfMountFailed ; // Auto format the file system if mount failed. Set to false to not auto format.
extern const char* storageType;

// I2C pins
extern int I2C0sda;
extern int I2C0scl;
extern int I2C1sda;
extern int I2C1scl;

#define HTTP_METHOD_STRING(method) \
  (method == HTTP_DELETE) ? "DELETE" : \
  (method == HTTP_GET) ? "GET" : \
  (method == HTTP_HEAD) ? "HEAD" : \
  (method == HTTP_POST) ? "POST" : \
  (method == HTTP_PUT) ? "PUT" : \
  (method == HTTP_CONNECT) ? "CONNECT" : \
  (method == HTTP_OPTIONS) ? "OPTIONS" : \
  (method == HTTP_TRACE) ? "TRACE" : \
  (method == HTTP_COPY) ? "COPY" : \
  (method == HTTP_LOCK) ? "LOCK" : \
  (method == HTTP_MKCOL) ? "MKCOL" : \
  (method == HTTP_MOVE) ? "MOVE" : \
  (method == HTTP_PROPFIND) ? "PROPFIND" : \
  (method == HTTP_PROPPATCH) ? "PROPPATCH" : \
  (method == HTTP_SEARCH) ? "SEARCH" : \
  (method == HTTP_UNLOCK) ? "UNLOCK" : \
  (method == HTTP_BIND) ? "BIND" : \
  (method == HTTP_REBIND) ? "REBIND" : \
  (method == HTTP_UNBIND) ? "UNBIND" : \
  (method == HTTP_ACL) ? "ACL" : \
  (method == HTTP_REPORT) ? "REPORT" : \
  (method == HTTP_MKACTIVITY) ? "MKACTIVITY" : \
  (method == HTTP_CHECKOUT) ? "CHECKOUT" : \
  (method == HTTP_MERGE) ? "MERGE" : \
  (method == HTTP_MSEARCH) ? "MSEARCH" : \
  (method == HTTP_NOTIFY) ? "NOTIFY" : \
  (method == HTTP_SUBSCRIBE) ? "SUBSCRIBE" : \
  (method == HTTP_UNSUBSCRIBE) ? "UNSUBSCRIBE" : \
  (method == HTTP_PATCH) ? "PATCH" : \
  (method == HTTP_PURGE) ? "PURGE" : \
  (method == HTTP_MKCALENDAR) ? "MKCALENDAR" : \
  (method == HTTP_LINK) ? "LINK" : \
  (method == HTTP_UNLINK) ? "UNLINK" : \
  "UNKNOWN"

/*********************** Log formatting ************************/

#include "esp_debug_helpers.h"

// log levels
enum logLevel_t : uint8_t {
  LOG_LEVEL_RAW = 0,
  LOG_LEVEL_COMMAND,
  LOG_LEVEL_ERROR,
  LOG_LEVEL_WARN,
  LOG_LEVEL_ALERT,
  LOG_LEVEL_INFO,
  LOG_LEVEL_DEBUG,
  LOG_LEVEL_VERBOSE
};

// queued data types
enum logArgType_t : uint8_t {
  LOG_ARG_INT,
  LOG_ARG_UINT,
  LOG_ARG_DOUBLE,
  LOG_ARG_STR,      // v.str_off = offset into entry strs[]
  LOG_ARG_PTR
};

struct logArg_t {
  logArgType_t type;
  uint8_t size;     // sizeof original integer type (for %x/%u of negatives)
  union {
    int64_t   i;
    uint64_t  u;
    double    d;
    uintptr_t p;
    uint16_t  str_off;
  } v;
};

struct logEntry_t {
  const char* fmt;   // static lifetime
  const char* file;             // __FILE__, static lifetime (path stripped in the log task)
  const char* func;             // __FUNCTION__, static lifetime
  uint16_t line;                // __LINE__
  const char* timestamp;
  uint8_t level;
  uint8_t nargs;
  uint8_t raw = 0;    // 1 = line captured from esp_log: already fully decorated by IDF, 2 = verbatim (LOG_RAW. LOG_CMD) 
  uint16_t str_used;
  logArg_t args[LOG_MAX_ARGS];
  char strs[LOG_STR_AREA + 1]; // last byte is always NUL (target of "empty" strings)
};


void logCopyStr(logEntry_t* e, logArg_t &a, const char* s);
logEntry_t* logAcquire(logLevel_t level, const char* timestamp, const char* file, int line, const char* func, const char* fmt);
void logPost(logEntry_t* e);
static inline void logFormatCheck(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static inline void logFormatCheck(const char *, ...) {}

template <class> struct logAlways_false : std::false_type {};

// Stores one argument with its type; no formatting happens here.
template <typename T>
inline void logPush(logEntry_t* e, T value) {
  logArg_t &a = e->args[e->nargs++];
  using D = std::remove_cv_t<T>;
  a.size = 8;
  if constexpr (std::is_floating_point_v<D>) {
    a.type = LOG_ARG_DOUBLE;
    a.v.d = (double)value;
  } else if constexpr (std::is_same_v<D, const char *> || std::is_same_v<D, char *>) {
    a.type = LOG_ARG_STR;
    logCopyStr(e, a, value);
  } else if constexpr (std::is_pointer_v<D>) {
    a.type = LOG_ARG_PTR;
    a.v.p = reinterpret_cast<uintptr_t>(value);
  } else if constexpr (std::is_enum_v<D>) {
    a.type = LOG_ARG_INT;
    a.v.i = static_cast<int64_t>(value);
  } else if constexpr (std::is_integral_v<D>) {
    a.size = (uint8_t)sizeof(D);
    if constexpr (std::is_signed_v<D>) { a.type = LOG_ARG_INT;  a.v.i = (int64_t)value; }
    else                               { a.type = LOG_ARG_UINT; a.v.u = (uint64_t)value; }
  } else {
    static_assert(logAlways_false<D>::value, "LOG: unsupported argument type (use numbers, enums, pointers or C strings)");
  }
}

template <typename... Args>
static inline void logSubmit(logLevel_t level, const char* timestamp, const char* file, int line, const char* func, const char* fmt, Args... args) {
  static_assert(sizeof...(Args) <= LOG_MAX_ARGS, "ERR: too many args, increase LOG_MAX_ARGS");
  logEntry_t* e = logAcquire(level, timestamp, file, line, func, fmt);
  if (!e) return; // pool empty or not initialised: drop, never block
  if (!timestamp[0]) e->raw = 2;
  (logPush(e, args), ...); // left-to-right
  logPost(e);
}

//  macros
#define LOG_SUBMIT(level, fmt, ...)  \
  do {  \
    if (false) { logFormatCheck((fmt), ##__VA_ARGS__); }  \
    if ((level == LOG_LEVEL_RAW) || (level == LOG_LEVEL_COMMAND)) logSubmit((level), "", NULL, 0, NULL, (fmt), ##__VA_ARGS__);  \
    else logSubmit((level), esp_log_system_timestamp(), __FILE__, __LINE__, __FUNCTION__, (fmt), ##__VA_ARGS__);  \
  } while (0)

#define LOG_RAW(fmt, ...) LOG_SUBMIT(LOG_LEVEL_RAW, fmt, ##__VA_ARGS__)
#define LOG_ERR(fmt, ...) LOG_SUBMIT(LOG_LEVEL_ERROR, fmt, ##__VA_ARGS__)
#define LOG_WRN(fmt, ...) LOG_SUBMIT(LOG_LEVEL_WARN, fmt, ##__VA_ARGS__)
#define LOG_INF(fmt, ...) LOG_SUBMIT(LOG_LEVEL_INFO, fmt, ##__VA_ARGS__)
#define LOG_ALT(fmt, ...) LOG_SUBMIT(LOG_LEVEL_ALERT, fmt, ##__VA_ARGS__)
#define LOG_DBG(fmt, ...) LOG_SUBMIT(LOG_LEVEL_DEBUG, fmt, ##__VA_ARGS__)
#define LOG_VRB(fmt, ...) do {if (dbgVerbose) LOG_SUBMIT(LOG_LEVEL_VERBOSE, fmt, ##__VA_ARGS__);} while(0)
#define LOG_CMD(fmt, ...) LOG_SUBMIT(LOG_LEVEL_COMMAND, fmt, ##__VA_ARGS__)
#define LOG_PRT(buff, bufflen) log_print_buf((const uint8_t*)buff, bufflen)

// function call backtrace for decoding, frames is number indicating depth limit
#define LOG_TRC(frames) \
  do { \
  Serial.setDebugOutput(true);  \
  esp_backtrace_print(frames);  \
  Serial.setDebugOutput(false); \
  } while (0)



/* ===== appGlobals.h ===== */
#line 1 "appGlobals.h"
// Global AdBlocker declarations
//
// dateno1 2026
// s60sc 2022
#if CONFIG_IDF_TARGET_ESP32C3 || CONFIG_IDF_TARGET_ESP32S2
#error "App not compatible with ESP32 C3 or S2 model"
#endif

#define USE_EMBEDDED true // set false for user convenience but less security

#define ALLOW_SPACES false // set true to allow whitespace in configs.txt key values

// Waveshare ESP32-S3-ETH (onboard W5500 over SPI, WS2812 on GPIO21).
// Enable per build with: --build-property "compiler.cpp.extra_flags=-DBOARD_WAVESHARE_S3_ETH"
// Pin mapping is retained for board compatibility; this firmware now uses Wi-Fi only.
#ifdef BOARD_WAVESHARE_S3_ETH
#define ETH_CS   14
#define ETH_INT  10
#define ETH_RST  9
#define ETH_SCLK 13
#define ETH_MISO 12
#define ETH_MOSI 11
#define LED_GPIO_NUM 21
#define USE_WS2812
#endif

// web server ports
#define HTTP_PORT 80 // app access
#define HTTPS_PORT 443 // secure app access

/*********************** Fixed defines leave as is ***********************/ 
/** Do not change anything below here unless you know what you are doing **/

#define DEBUG_MEM false // leave as false
#define FLUSH_DELAY 0 // for debugging crashes
#define DBG_ON false // esp debug output
#define DBG_LVL ESP_LOG_ERROR // level if DBG_ON true: ESP_LOG_ERROR, ESP_LOG_WARN, ESP_LOG_INFO, ESP_LOG_DEBUG, ESP_LOG_VERBOSE
#define DOT_MAX 50
#define HOSTNAME_GRP 0
#define USE_IP6 false
#define NEED_PSRAM true
#define MIN_PSRAM 4

#define APP_NAME "ESP32_AdBlocker" // max 15 chars
#define APP_VER "5.1"
#define CFG_VER 13 // to determine if newer data files need to be loaded

#define HTTP_CLIENTS 4 // http, ws, sse, spare
#define MAX_STREAMS 0
#define INDEX_PAGE_PATH DATA_DIR "/AdBlocker" HTML_EXT
#define FILE_NAME_LEN 96
#define IN_FILE_NAME_LEN 128
#define JSON_BUFF_LEN (1024 * 4) // set big enough to hold json string
#define MAX_CONFIGS 70 // > number of entries in configs.txt

#if USE_EMBEDDED
#define GITHUB_PATH ""
#else
#define GITHUB_PATH "/s60sc/ESP32_AdBlocker/main"
#endif
#define CUSTOM_FILE_NAME "/custom" TEXT_EXT
#define CUSTOM_FILE_PATH DATA_DIR CUSTOM_FILE_NAME

#define STORAGE FFat // Matches the 16MB FATFS partition selected in Arduino IDE
#define RAMSIZE (1024 * 8) 
#define CHUNKSIZE (1024 * 4)
#define MIN_RAM 8 // min object size stored in ram instead of PSRAM default is 4096
#define MAX_RAM 4096 // max object size stored in ram instead of PSRAM default is 4096
#define TLS_HEAP (64 * 1024) // min free heap for TLS session
#define WARN_HEAP (32 * 1024) // low free heap warning
#define WARN_ALLOC (16 * 1024) // low free max allocatable free heap block
#define MAX_ALERT 1024

#define INCLUDE_FTP_HFS false // ftp.cpp (file upload)
#define INCLUDE_SMTP false    // smtp.cpp (email)
#define INCLUDE_MQTT false    // mqtt.cpp
#define INCLUDE_TGRAM false   // telegram.cpp
#define INCLUDE_CERTS false   // setupAssist.cpp (if using app https server)
#if USE_EMBEDDED
#define INCLUDE_WEBDAV false 
#else
#define INCLUDE_WEBDAV true   // webDav.cpp (WebDAV protocol)
#endif

#define IS_ADBLOCKER // for app specific actions in common files

#if CONFIG_IDF_TARGET_ESP32S3 || CONFIG_IDF_TARGET_ESP32P4
#define SERVER_STACK_SIZE (1024 * 8)
#define DS18B20_STACK_SIZE (1024 * 2)
#define STICK_STACK_SIZE (1024 * 4)
#else
#define SERVER_STACK_SIZE (1024 * 4)
#define DS18B20_STACK_SIZE (1024)
#define STICK_STACK_SIZE (1024 * 2)
#endif
#define BATT_STACK_SIZE (1024 * 2)
#define EMAIL_STACK_SIZE (1024 * 6)
#define FS_STACK_SIZE (1024 * 4)
#define LOG_STACK_SIZE (1024 * 3)
#define MQTT_STACK_SIZE (1024 * 4)
#define PING_STACK_SIZE (1024 * 3)
#define SERVO_STACK_SIZE (1024)
#define STATUS_STACK_SIZE (1024 * 12) // scheduled/retry blocklist download runs TLS + snapshot save in this task
#define SUSTAIN_STACK_SIZE (1024 * 4)
#define TGRAM_STACK_SIZE (1024 * 6)
#define TELEM_STACK_SIZE (1024 * 4)
#define UART_STACK_SIZE (1024 * 2)
#define CHECK_STACK_SIZE (1024 * 6)
#define LED_STACK_SIZE (1024 * 2)

// task priorities
#define HTTP_PRI 5
#define TGRAM_PRI 1
#define EMAIL_PRI 1
#define FTP_PRI 1
#define LOG_PRI 1
#define STATUS_PRI 1
#define UART_PRI 1
#define BATT_PRI 1
#define CHECK_PRI 1
#define LED_PRI 1

// Private CA
#define CA_PEM_PATH "/data/CA.pem"   // #define CA_PEM_PATH "/data/CA.pem" // optional extra root store (PEM, multi-cert allowed)
#define CA_PEM_MAX  (64 * 1024)    // sanity cap for CA.pem

// for IPv6 Support
bool resolveAAAA(const char* host, uint8_t out[16]); // true + 16-byte address on success

#define NO_WIFI_SLEEP  // maximise DNS response times

enum class DevStatus : uint8_t { NA, STARTING, FAILURE, DOWNLOAD, READY, OFFLINE, AP_MODE, Count };  // device status shown by LED 

/******************** Function declarations *******************/

// global app specific functions

bool appSetup();
void prepDNS();
void dnsCacheInit(); // allocate DNS cache before blocklist storage
void dnsStats();     // DNS counters to log (System button)
// callbacks from the #ifdef IS_ADBLOCKER hooks in the shared files
bool appSpecificRequestCheck(httpd_req_t* req);                     // webServer.cpp checkAuth()
static void setPageSecurityHeaders(httpd_req_t* req);
esp_err_t appSpecificPageHandler(httpd_req_t* req, const char* name); // webServer.cpp, built-in pages
void appNetworkEvents();                                             // .ino, before startNetwork()
extern bool rebindProtect;              // strip private addresses from public names
extern char rebindAllow[IN_FILE_NAME_LEN]; // comma separated domains exempt from rebind check
extern bool safeMode; // set after repeated crashes, the app is then not started
void setLamp(DevStatus s);
void setLamp(DevStatus s, Brightness b);

/******************** Added for More Functions *******************/
/* ---------- AdBlocker DNS result contract ----------
 * Shared between appSpecific.cpp (blocklist decision)
 * and externalDNS.cpp (reply construction).
 * The numeric order MUST stay: blocked < resolved < nxdomain < servfail,
 * logs print this value directly.*/
enum DnsResult : uint8_t {
  DNS_BLOCKED  = 0,  // name matched blocklist        -> reply A 0.0.0.0
  DNS_RESOLVED = 1,  // upstream returned an address  -> reply A <ip>
  DNS_NXDOMAIN = 2,  // upstream RCODE 3 (no name)    -> reply RCODE 3
  DNS_SERVFAIL = 3,  // timeout / RCODE 2,4,5         -> reply RCODE 2
  DNS_NODATA   = 4   // upstream RCODE 0, 0 answers   -> reply RCODE 0, ancount 0
};

bool isDomainBlocked(const char* domainName, bool* pausedHit = nullptr); // Normalizes name (incl. www.) and checks blocklist (thread-safe); pausedHit: listed but pause active
bool blockingPaused(); // local change: timed pause active
DnsResult checkBlocklist(const char* domainName, IPAddress& retIP); // Returns BLOCKED (retIP=0.0.0.0) or RESOLVED (not in list)
DnsResult resolveDomainStatus(const char* domainName, IPAddress& retIP); // Synchronous upstream UDP resolve (web UI): RESOLVED, NXDOMAIN, NODATA, or SERVFAIL
IPAddress resolveDomain(const char* domainName); // Legacy wrapper: returns IP or 0.0.0.0 on any failure

/******************** Global app declarations *******************/

extern const char* appConfig;

extern int lampPin;
extern int lampType;
extern int lampActiveHi;
extern uint8_t lampLevel;



/* ===== webPages.h (generated embedded gzip assets) ===== */
#include "webPages.h"

/* ===== jsonParser.cpp ===== */
#line 1 "jsonParser.cpp"
/*
Usage: 
  char value[FILE_NAME_LEN]; // Caller must ensure buffer is at least FILE_NAME_LEN bytes.
  String json = http.getString();
  getJsonValue(json.c_str(), "find", value, nullptr, 1); // 'value' contains the returned string.

  s60sc 2026
*/
struct Slice {
    const char* ptr;
    size_t len;
};

struct SearchContext {
    const char* key;
    size_t keyLen;
    int targetOccurrence;
    bool extractNested;
    const char* nestedKey;
    size_t nestedKeyLen;
};

static inline __attribute__((always_inline)) bool isJsonWhitespace(char c) noexcept {
    const auto uc = static_cast<unsigned char>(c);
    if (uc > 0x20) return false;
    return uc == ' ' || uc == '\t' || uc == '\n' || uc == '\r';
}

static inline __attribute__((always_inline)) bool isDelimiterOrWhitespace(char c) noexcept {
    const auto uc = static_cast<unsigned char>(c);
    if (uc <= 0x20) return true; // whitespace and control characters
    return uc == ',' || uc == '}' || uc == ']';
}

static inline void skipWhitespace(const char*& p, const char* end) {
    while (p < end && isJsonWhitespace(*p)) p++;
}

static Slice parseString(const char*& p, const char* end) {
    if (p >= end || *p != '"') return {nullptr, 0};
    p++; // skip opening quote
    const char* start = p;
    while (p < end) {
        char c = *p;
        if (c == '\\' && (p + 1) < end) {
            p += 2; // skip escaped character safely
        } else if (c == '"') {
            size_t len = p - start;
            p++; // skip closing quote
            return {start, len};
        } else {
            p++;
        }
    }
    return {nullptr, 0};
}

static void skipValue(const char*& p, const char* end) {
    if (p >= end) return;
    char c = *p;
    if (c == '"') {
        (void)parseString(p, end);
        return;
    }

    if (c == '{') {
        int depth = 1;
        p++;
        while (p < end) {
            char ch = *p;
            if (ch == '"') {
                (void)parseString(p, end);
            } else if (ch == '{') {
                depth++; p++;
            } else if (ch == '}') {
                depth--; p++;
            } else {
                p++;
            }
        }
        return;
    }

    if (c == '[') {
        int depth = 1;
        p++;
        while (p < end) {
            char ch = *p;
            if (ch == '"') {
                (void)parseString(p, end);
            } else if (ch == '[') {
                depth++; p++;
            } else if (ch == ']') {
                depth--; p++;
            } else {
                p++;
            }
        }
        return;
    }
    // Skip number, boolean, or null
    while (p < end && !isDelimiterOrWhitespace(*p)) p++;
}

static Slice parseValue(const char*& p, const char* end) {
    if (p >= end) return {nullptr, 0};
    const char* start = p;
    char c = *p;
    if (c == '"') return parseString(p, end);

    if (c == '{' || c == '[') {
        skipValue(p, end);
        return {start, size_t(p - start)};
    }
    // Skip number, boolean, or null
    while (p < end && !isDelimiterOrWhitespace(*p)) p++;

    // Trim trailing whitespace
    const char* finish = p;
    while (finish > start && isJsonWhitespace(*(finish - 1))) finish--;
    
    return {start, size_t(finish - start)};
}

static Slice findNthOccurrence(const char*& p, const char* end, const SearchContext& ctx, int& occurrence, int depth);

static Slice extractNestedValue(const char* obj, size_t len, const char* nestedKey, size_t nestedKeyLen) {
    const char* p = obj;
    const char* end = obj + len;
    int count = 0;
    SearchContext ctx = {nestedKey, nestedKeyLen, 1, false, nullptr, 0};
    return findNthOccurrence(p, end, ctx, count, 0);
}

static Slice findNthOccurrence(const char*& p, const char* end, const SearchContext& ctx, int& occurrence, int depth) {
    // Prevent stack overflow on deeply nested or malformed JSON (max 16 levels)
    if (depth > 16) return {nullptr, 0};

    skipWhitespace(p, end);
    if (p >= end) return {nullptr, 0};

    char c = *p;
    if (c == '{') {
        p++;
        while (p < end) {
            skipWhitespace(p, end);
            if (p >= end) break;
            char ch = *p;
            if (ch == '}') { p++; break; }

            Slice k = parseString(p, end);
            skipWhitespace(p, end);
            if (p >= end || *p != ':') return {nullptr, 0};
            p++;
            skipWhitespace(p, end);

            bool match = (k.len == ctx.keyLen && memcmp(k.ptr, ctx.key, ctx.keyLen) == 0);
            if (match) {
                occurrence++;
                if (occurrence == ctx.targetOccurrence) {
                    Slice v = parseValue(p, end);
                    if (ctx.extractNested && v.ptr && v.len && *v.ptr == '{') {
                        return extractNestedValue(v.ptr, v.len, ctx.nestedKey, ctx.nestedKeyLen);
                    }
                    return v;
                } else {
                    skipValue(p, end);
                }
            } else {
                char nextC = *p;
                if (nextC == '{' || nextC == '[') {
                    Slice r = findNthOccurrence(p, end, ctx, occurrence, depth + 1);
                    if (r.ptr) return r;
                } else {
                    skipValue(p, end);
                }
            }

            skipWhitespace(p, end);
            if (p < end && *p == ',') p++;
        }
    } else if (c == '[') {
        p++;
        while (p < end) {
            skipWhitespace(p, end);
            if (p >= end) break;
            char ch = *p;
            if (ch == ']') { p++; break; }
            if (ch == '{' || ch == '[') {
                Slice r = findNthOccurrence(p, end, ctx, occurrence, depth + 1);
                if (r.ptr) return r;
            } else {
                skipValue(p, end);
            }
            skipWhitespace(p, end);
            if (p < end && *p == ',') p++;
        }
    }

    return {nullptr, 0};
}

bool getJsonValue(const char* json, const char* key, char* value, const char* nestedKey, int occurrence) {
    // Returns nth occurrence (1-indexed, default is 1).
    // If nestedKey is provided, extracts that field from the object value.
    if (!json || !key || !value) return false;

    size_t keyLen = strlen(key);
    if (keyLen == 0) return false; // Prevent matching empty keys

    const char* p = json;
    const char* end = json + strlen(json);
    size_t nestedKeyLen = nestedKey ? strlen(nestedKey) : 0;
    if (occurrence < 1) occurrence = 1;
    
    int count = 0;
    SearchContext ctx = {key, keyLen, occurrence, nestedKey && nestedKey[0], nestedKey, nestedKeyLen};
    Slice result = findNthOccurrence(p, end, ctx, count, 0);

    if (!result.ptr) {
        value[0] = '\0';
        return false;
    }

    // Safe truncation to prevent buffer overflow
    size_t len = (result.len < (FILE_NAME_LEN - 1)) ? result.len : (FILE_NAME_LEN - 1);
    memcpy(value, result.ptr, len);
    value[len] = '\0';
    return true;
}


/* ===== utilsFS.cpp ===== */
#line 1 "utilsFS.cpp"
// General purpose SD card and flash storage utilities
//
// Card can be accessed using a 1 data bit or 4 data bits (if allowed by board)
// 4 data bits is potentially faster on ESP32S3 (depending on card spec) 
// but requires 3 additional pins
/* The following #defines must be declared under the relevant camera entry in camera_pins.h
   1 bit       4 bit        
   SD_MMC_CMD  SD_MMC_CMD  
   SD_MMC_CLK  SD_MMC_CLK   
   SD_MMC_D0   SD_MMC_D0    
               SD_MMC_D1     
               SD_MMC_D2    
               SD_MMC_D3    
*/
// s60sc 2021, 2022, 2025
#include "ff.h"
#include "vfs_fat_internal.h"

// choose file sytem to use by assigning one of following values to #define STORAGE in file appGlobals.h:
// - SD_MMC, LittleFS, FFat, SPIFFS

// Storage settings
int sdMinCardFreeSpace = 100; // Minimum amount of card free Megabytes before sdFreeSpaceMode action is enabled
int sdFreeSpaceMode = 1; // 0 - No Check, 1 - Delete oldest dir, 2 - Upload oldest dir to FTP/HFS and then delete on SD 
bool formatIfMountFailed = true; // Auto format the file system if mount failed. Set to false to not auto format.
static bool use1bitMode = true;
#if (!CONFIG_IDF_TARGET_ESP32C3 && !CONFIG_IDF_TARGET_ESP32S2)
static int sdmmcFreq = BOARD_MAX_SDMMC_FREQ; // board specific default SD_MMC speed
#endif

enum fsInd {SDMMC, LITTLEFS, SPIFFSS, FATFSS, TBD};
static fsInd thisFS = TBD; 
static const char* fsTypes[] = {"SD_MMC", "LittleFS", "SPIFFS", "FatFS", "TBD"};
static const char* fsPaths[] = {"/sdcard", "/littlefs", "/spiffs", "/ffat", "/tbd"};

// hold sorted list of filenames/folders names in order of newest first
static std::vector<std::string> fileVec;
static auto currentDir = "/~current";
static auto previousDir = "/~previous";


static void infoSD() {
#if (!CONFIG_IDF_TARGET_ESP32C3 && !CONFIG_IDF_TARGET_ESP32S2)
  uint8_t cardType = SD_MMC.cardType();
  if (cardType == CARD_NONE) LOG_WRN("No SD card attached");
  else {
    char typeStr[8] = "UNKNOWN";
    if (cardType == CARD_MMC) strcpy(typeStr, "MMC");
    else if (cardType == CARD_SD) strcpy(typeStr, "SDSC");
    else if (cardType == CARD_SDHC) strcpy(typeStr, "SDHC");
    LOG_INF("SD card type %s, Size: %s, using %d bit mode @ %uMHz", typeStr, fmtSize(SD_MMC.cardSize()), use1bitMode ? 1 : 4, sdmmcFreq / 1000);
  }
#endif
}

static bool prepSD_MMC() {
  bool res = false;
#if (!CONFIG_IDF_TARGET_ESP32C3 && !CONFIG_IDF_TARGET_ESP32S2)
  if (psramFound()) heap_caps_malloc_extmem_enable(MIN_RAM); // small number to force vector into psram
  fileVec.reserve(1000);
  if (psramFound()) heap_caps_malloc_extmem_enable(MAX_RAM);
#if CONFIG_IDF_TARGET_ESP32S3
#if !defined(SD_MMC_CLK)
  LOG_WRN("SD card pins not defined");
  return false;
#else
 #if defined(SD_MMC_D1)
  // assume 4 bit mode
  SD_MMC.setPins(SD_MMC_CLK, SD_MMC_CMD, SD_MMC_D0, SD_MMC_D1, SD_MMC_D2, SD_MMC_D3);
  use1bitMode = false;
 #else
  // assume 1 bit mode
  SD_MMC.setPins(SD_MMC_CLK, SD_MMC_CMD, SD_MMC_D0);
 #endif
#endif
#endif
  
  res = SD_MMC.begin("/sdcard", use1bitMode, formatIfMountFailed, sdmmcFreq);
#if defined(CAMERA_MODEL_AI_THINKER)
  pinMode(4, OUTPUT);
  digitalWrite(4, 0); // set lamp pin fully off as sd_mmc library still initialises pin 4 in 1 line mode
#endif 
  if (res) {
    STORAGE.mkdir(DATA_DIR);
    infoSD();
  } else LOG_WRN("SD card mount failed");
#endif
  return res;
}

static void fileModifiedDate(const char* fileName, char* timebuf, size_t buflen) {
  // return file last modified date
  timebuf[0] = 0;
  struct stat st;
  if (stat(fileName, &st) == 0) {
    struct tm tm;
    gmtime_r(&st.st_mtime, &tm);
    strftime(timebuf, buflen, "%d %b %Y %H:%M:%S", &tm);
  } else LOG_WRN("%s not found\n", fileName);
}

static void listFolder(const char* rootDir) { 
  // list contents of folder
  LOG_INF("Sketch size %s", fmtSize(ESP.getSketchSize()));    
  File root = STORAGE.open(rootDir);
  File file = root.openNextFile();
  char fPath[FILE_NAME_LEN];
  char timebuf[30] = {0};
  while (file) {
    sprintf(fPath, "%s%s", fsPaths[thisFS], file.path());
    fileModifiedDate(fPath, timebuf, sizeof(timebuf));
    LOG_INF("File: %s, size: %s, Date: %s", file.path(), fmtSize(file.size()), timebuf);
    file = root.openNextFile();
  }
  char totalBytes[20];
  strcpy(totalBytes, fmtSize(STORAGE.totalBytes()));
  LOG_INF("%s: %s used of %s", fsTypes[thisFS], fmtSize(STORAGE.usedBytes()), totalBytes);
}

bool startStorage() {
  // start required storage device (SD card or flash file system)
  bool res = false;

#if (!CONFIG_IDF_TARGET_ESP32C3 && !CONFIG_IDF_TARGET_ESP32S2)
  if ((void*)&STORAGE == (void*)&SD_MMC) {
  	thisFS = SDMMC;
    // Yield to scheduler to prevent Task Watchdog timeout before slow operation
    vTaskDelay(pdMS_TO_TICKS(1));
    res = prepSD_MMC();
    if (res) listFolder(DATA_DIR);
    else snprintf(startupFailure, SF_LEN, STARTUP_FAIL "Check SD card inserted");
    debugMemory("startStorage");
    return res; 
  }
#endif

  // One of SPIFFS, LittleFS, FatFS
  if (thisFS == TBD) {
#ifdef _SPIFFS_H_
    if ((void*)&STORAGE == (void*)&SPIFFS) {
      thisFS = SPIFFSS;
      // Yield to scheduler to prevent Task Watchdog timeout before slow operation
      vTaskDelay(pdMS_TO_TICKS(1));
      res = SPIFFS.begin(formatIfMountFailed);
    }
#endif
#ifdef _LITTLEFS_H_
    if ((void*)&STORAGE == (void*)&LittleFS) {
      thisFS = LITTLEFS;
      // Yield to scheduler to prevent Task Watchdog timeout before slow operation
      vTaskDelay(pdMS_TO_TICKS(1));
      res = LittleFS.begin(formatIfMountFailed);
      // create data folder if not present
      if (res) LittleFS.mkdir(DATA_DIR);
    }
#endif
#ifdef _FFAT_H_
    if ((void*)&STORAGE == (void*)&FFat) {
      thisFS = FATFSS;
      // Yield to scheduler to prevent Task Watchdog timeout before slow operation
      vTaskDelay(pdMS_TO_TICKS(1));
      res = FFat.begin(formatIfMountFailed);
      // create data folder if not present
      if (res && !FFat.exists(DATA_DIR)) FFat.mkdir(DATA_DIR);
    }
#endif
  }

  if (res) {
    // list details of files on file system
    const char* rootDir = (thisFS == LITTLEFS) ? DATA_DIR : "/";
    listFolder(rootDir);
  } else {
    const char* fsName = (thisFS >= SDMMC && thisFS < TBD) ? fsTypes[thisFS] : "Unknown";
    snprintf(startupFailure, SF_LEN, STARTUP_FAIL "Failed to mount %s", fsName);  
    dataFilesChecked = true; // disable setupAssist as no file system
  }

  debugMemory("startStorage");
  return res;
}

static void getOldestDir(char* oldestDir) {
  // get oldest folder by its date name
  File root = STORAGE.open("/");
  File file = root.openNextFile();
  if (file) strcpy(oldestDir, file.path()); // initialise oldestDir
  while (file) {
    if (file.isDirectory() && strstr(file.name(), "System") == NULL // ignore Sys Vol Info
        && strstr(DATA_DIR, file.name()) == NULL) { // ignore data folder
      if (strcmp(oldestDir, file.path()) > 0) strcpy(oldestDir, file.path()); 
    }
    file = root.openNextFile();
  }
}

void inline getFileDate(File& file, char* fileDate) {
  // get last write date of file as string
  time_t writeTime = file.getLastWrite();
  struct tm lt;
  localtime_r(&writeTime, &lt);
  strftime(fileDate, strlen(fileDate), "%Y-%m-%d %H:%M:%S", &lt);
}

bool checkFreeStorage() { 
  // Check for sufficient space on storage
  bool res = false;
  size_t freeSize = (size_t)((STORAGE.totalBytes() - STORAGE.usedBytes()) / ONEMEG);
  if (!sdFreeSpaceMode && freeSize < sdMinCardFreeSpace) 
    LOG_WRN("Space left %uMB is less than minimum %uMB", freeSize, sdMinCardFreeSpace);
  else {
    // delete to make space
    while (freeSize < sdMinCardFreeSpace) {
      char oldestDir[FILE_NAME_LEN] = {0};
      getOldestDir(oldestDir);
      LOG_WRN("Deleting oldest folder: %s %s", oldestDir, sdFreeSpaceMode == 2 ? "after uploading" : "");
#if INCLUDE_FTP_HFS
      if (sdFreeSpaceMode == 2) fsStartTransfer(oldestDir); // transfer and then delete oldest folder
#endif
      deleteFolderOrFile(oldestDir);
      freeSize = (size_t)((STORAGE.totalBytes() - STORAGE.usedBytes()) / ONEMEG);
    }
    LOG_INF("Storage free space: %s", fmtSize(STORAGE.totalBytes() - STORAGE.usedBytes()));
    res = true;
  }
  return res;
} 

void setFolderName(const char* fname, char* fileName, size_t fileNameSize) {
  // set current or previous folder 
  char partName[FILE_NAME_LEN];
  if (strchr(fname, '~') != NULL) {
    if (!strcmp(fname, currentDir)) {
      dateFormat(partName, sizeof(partName), true);
      snprintf(fileName, fileNameSize, "%s", partName);
      LOG_INF("Current directory set to %s", fileName);
    }
    else if (!strcmp(fname, previousDir)) {
      struct timeval tv;
      gettimeofday(&tv, NULL);
      struct tm* tm = localtime(&tv.tv_sec);
      tm->tm_mday -= 1;
      time_t prev = mktime(tm);
      strftime(partName, sizeof(partName), "/%Y%m%d", localtime(&prev));
      snprintf(fileName, fileNameSize, "%s", partName);
      LOG_INF("Previous directory set to %s", fileName);
    } else fileName[0] = 0;
  } else snprintf(fileName, fileNameSize, "%s", fname);
}

bool listDir(const char* fname, char* jsonBuff, size_t jsonBuffLen, const char* extension) {
  // either list day folders in root, or files in a day folder
  bool hasExtension = false;
  char partJson[200]; // used to build SD page json buffer
  bool noEntries = true;
  char fileName[FILE_NAME_LEN];
  setFolderName(fname, fileName, sizeof(fileName));

  // check if folder or file
  if (strstr(fileName, extension) != NULL) {
    // required file type selected
    hasExtension = true;
    noEntries = true; 
    strcpy(jsonBuff, "{}");     
  } else {
    // ignore leading '/' if not the only character
    bool returnDirs = strlen(fileName) > 1 ? (strchr(fileName+1, '/') == NULL ? false : true) : true; 
    // open relevant folder to list contents
    File root = STORAGE.open(fileName);
    if (fileName[0]) {
      if (!root) LOG_WRN("Failed to open directory %s", fileName);
      else if (!root.isDirectory()) LOG_WRN("Not a directory %s", fileName);
      LOG_VRB("Retrieving %s in %s", returnDirs ? "folders" : "files", fileName);
    }
    
    // build relevant option list
    strcpy(jsonBuff, returnDirs ? "{" : "{\"/\":\".. [ Up ]\",");            
    File file = root.openNextFile();
    if (psramFound()) heap_caps_malloc_extmem_enable(MIN_RAM); // small number to force vector into psram
    while (file) {
      if (returnDirs && file.isDirectory() && strstr(DATA_DIR, file.name()) == NULL) {  
        // build folder list, ignore data folder
        sprintf(partJson, "\"%s\":\"%s\",", file.path(), file.name());
        fileVec.push_back(std::string(partJson));
        noEntries = false;
      }
      if (!returnDirs && !file.isDirectory()) {
        // build file list
        if (strstr(file.name(), extension) != NULL) {
          sprintf(partJson, "\"%s\":\"%s %s\",", file.path(), file.name(), fmtSize(file.size()));
          fileVec.push_back(std::string(partJson));
          noEntries = false;
        }
      }
      file = root.openNextFile();
    }
    if (psramFound()) heap_caps_malloc_extmem_enable(MAX_RAM);
  }
  
  if (noEntries && !hasExtension) sprintf(jsonBuff, "{\"/\":\"List folders\",\"%s\":\"Go to current (today)\",\"%s\":\"Go to previous (yesterday)\"}", currentDir, previousDir);
  else {
    // build json string content
    sort(fileVec.begin(), fileVec.end(), std::greater<std::string>());
    size_t buffLen = strlen(jsonBuff);
    for (const auto& fileInfo : fileVec) {
      size_t infoLen = fileInfo.length();
      if (buffLen + infoLen < jsonBuffLen) {
        snprintf(jsonBuff + buffLen, jsonBuffLen - buffLen, "%s", fileInfo.c_str());
        buffLen += infoLen;
      } else {
        LOG_WRN("Too many folders/files to list %u+%u in %u bytes", buffLen, infoLen, jsonBuffLen);
        break;
      }
    }
    jsonBuff[buffLen - 1] = '}'; // lose trailing comma
  }
  fileVec.clear();
  return hasExtension;
}

static void deleteOthers(const char* baseFile) {
#ifdef ISCAM
  // delete corresponding csv and srt files if exist
  char otherDeleteName[FILE_NAME_LEN];
  strcpy(otherDeleteName, baseFile);
  changeExtension(otherDeleteName, CSV_EXT);
  if (STORAGE.remove(otherDeleteName)) LOG_INF("File %s deleted", otherDeleteName);
  changeExtension(otherDeleteName, SRT_EXT);
  if (STORAGE.remove(otherDeleteName)) LOG_INF("File %s deleted", otherDeleteName);
#endif  
}

void deleteFolderOrFile(const char* deleteThis) {
  // delete supplied file or folder, unless it is a reserved folder
  char fileName[FILE_NAME_LEN];
  setFolderName(deleteThis, fileName, sizeof(fileName));
  File df = STORAGE.open(fileName);
  if (!df) {
    LOG_WRN("Failed to open %s", fileName);
    return;
  }
  if (df.isDirectory() && (strstr(fileName, "System") != NULL)) {
    df.close();   
    LOG_WRN("Deletion of %s not permitted", fileName);
    delay(1000); // reduce thrashing on same error
    return;
  }  
  LOG_INF("Deleting : %s", fileName);
  // Empty named folder first
  if (df.isDirectory() || (thisFS == SPIFFSS && strstr("/", fileName) != NULL)) {
    LOG_INF("Folder %s contents", fileName);
    File file = df.openNextFile();
    while (file) {
      char filepath[FILE_NAME_LEN];
      snprintf(filepath, sizeof(filepath), "%s", file.path());
      if (file.isDirectory()) LOG_INF("  DIR : %s", filepath);
      else {
        size_t fSize = file.size();
        file.close();
        LOG_INF("  FILE : %s Size : %s %sdeleted", filepath, fmtSize(fSize), STORAGE.remove(filepath) ? "" : "not ");
        deleteOthers(filepath);
      }
      file = df.openNextFile();
    }
    // Remove the folder
    if (df.isDirectory()) LOG_ALT("Folder %s %sdeleted", fileName, STORAGE.rmdir(fileName) ? "" : "not ");
    else df.close();
  } else {
    // delete individual file
    df.close();
    LOG_ALT("File %s %sdeleted", deleteThis, STORAGE.remove(deleteThis) ? "" : "not ");  //Remove the file
    deleteOthers(deleteThis);
  }
}

/************** uncompressed tarball **************/

#define BLOCKSIZE 512

static esp_err_t writeHeader(File& inFile, httpd_req_t* req) {  
  char tarHeader[BLOCKSIZE] = {0}; // 512 bytes tar header
  strncpy(tarHeader, inFile.name(), 99); // name of file
  sprintf(tarHeader + 100, "0000666"); // file permissions stored as ascii octal number
  sprintf(tarHeader + 124, "%011o", inFile.size()); // length of file in bytes as 6 digit ascii octal number
  memcpy(tarHeader + 148, "        ", 8); // init as 8 spaces to calc checksum
  tarHeader[156] = '0'; // type of entry - 0 for ordinary file
  strcpy(tarHeader + 257, "ustar"); // magic
  memcpy(tarHeader + 263, "00", 2); // version as two 0 digits

  // Calculate and set the checksum
  uint32_t checksum = 0;
  for (const auto& ch : tarHeader) checksum += ch;
  sprintf(tarHeader + 148, "%06lo ", checksum); // six digit octal number with leading zeroes followed by a NUL and then a space.
  return httpd_resp_send_chunk(req, tarHeader, BLOCKSIZE);
}

esp_err_t downloadFile(File& df, httpd_req_t* req) {
  // download file as attachment, required file name in inFileName
  // setup download header, create zip file if required, and download file
  esp_err_t res = ESP_OK;
  bool needZip = false;
  char downloadName[IN_FILE_NAME_LEN];
  snprintf(downloadName, sizeof(downloadName), "%s", df.name());
  size_t downloadSize = df.size();
  char fsSavePath[IN_FILE_NAME_LEN];
  snprintf(fsSavePath, sizeof(fsSavePath), "%s", inFileName);
#ifdef ISCAM
  changeExtension(fsSavePath, CSV_EXT);
  
  // check if ancillary files present
  needZip = STORAGE.exists(fsSavePath);
  const char* extensions[3] = {AVI_EXT, CSV_EXT, SRT_EXT};
  if (needZip) {
    // ancillary files, calculate total size for http header
    downloadSize = 0;
    for (const auto& ext : extensions) {
      changeExtension(fsSavePath, ext);
      File inFile = STORAGE.open(fsSavePath, FILE_READ);
      if (inFile) {
        // round up file size to 512 byte boundary and add header size
        downloadSize += (((inFile.size() + BLOCKSIZE - 1) / BLOCKSIZE) * BLOCKSIZE) + BLOCKSIZE;
        strcpy(downloadName, inFile.name());
        inFile.close();
      }
    }
    downloadSize += BLOCKSIZE * 2; // end of tarball marker
    changeExtension(downloadName, "zip"); 
  } 
#endif 

  // create http header
  LOG_INF("Download file: %s, size: %s", downloadName, fmtSize(downloadSize));
  httpd_resp_set_type(req, "application/octet-stream");
  // header field values must remain valid until first send
  char contentDisp[IN_FILE_NAME_LEN + 50];
  snprintf(contentDisp, sizeof(contentDisp) - 1, "attachment; filename=%s", downloadName);
  httpd_resp_set_hdr(req, "Content-Disposition", contentDisp);
  char contentLength[10];
  snprintf(contentLength, sizeof(contentLength) - 1, "%zu", downloadSize);
  httpd_resp_set_hdr(req, "Content-Length", contentLength);

  if (needZip) {
#ifdef ISCAM
    // package avi file and ancillary files into uncompressed tarball
    for (const auto& ext : extensions) {
      changeExtension(fsSavePath, ext);
      File inFile = STORAGE.open(fsSavePath, FILE_READ);
      if (inFile) {
        res = writeHeader(inFile, req);
        if (res == ESP_OK) res = sendChunks(inFile, req, false);
        if (res == ESP_OK) {
          // write end of file filler
          size_t remainingBytes = inFile.size() % BLOCKSIZE;
          if (remainingBytes) {
            char zeroBlock[BLOCKSIZE - remainingBytes] = {};
            res = httpd_resp_send_chunk(req, zeroBlock, sizeof(zeroBlock));
          }
          inFile.close();
        }
      }
    }

    // Write two blocks filled with zeros to mark the end of the archive
    char zeroBlock[BLOCKSIZE] = {};
    res = httpd_resp_send_chunk(req, zeroBlock, BLOCKSIZE);
    res = httpd_resp_send_chunk(req, zeroBlock, BLOCKSIZE);
    res = httpd_resp_sendstr_chunk(req, NULL);
#endif
  } else res = sendChunks(df, req); // send AVI
  return res;
}

bool formatSDcard() {
  // format SD card, erases existing content
  // can take some time to complete
  // invoke from url: <cam ip>/control?formatsd=1
  LOG_INF("Format the SD card, wait ...");
  char drv[3] = {'0', ':', 0};
  const size_t workbuf_size = 4096;
  void* workbuf = NULL;
  size_t allocation_unit_size = 4 * 1024;
  int sector_size_default = 512;

  workbuf = ff_memalloc(workbuf_size);
  if (workbuf == NULL) {
    LOG_ERR("workbuf memory not allocated");
    return false;
  }

  size_t alloc_unit_size = esp_vfs_fat_get_allocation_unit_size(
      sector_size_default, allocation_unit_size);
  const MKFS_PARM opt = {(BYTE)FM_ANY, 0, 0, 0, alloc_unit_size};
  FRESULT res = f_mkfs(drv, &opt, workbuf, workbuf_size);
  ff_memfree(workbuf);
  if (res != FR_OK) LOG_ERR("SD card format failed");
  else LOG_INF("SD card formatted with alloc unit size %d", alloc_unit_size);
  return res != FR_OK ? false : true;
}


/* ===== utilsLog.cpp ===== */
#line 1 "utilsLog.cpp"

/*********************** Remote loggging ***********************/
/*
 * Log mode selection in user interface: 
 * false : log to serial / web monitor only
 * true  : also saves log on SD card. To download the log generated, either:
 *  - To view the log, press Show Log button on the browser
 * - To clear the log file contents, on log web page press Clear Log link
 *
 * s60sc 2026
 */
#include "esp_memory_utils.h"
#include <freertos/timers.h>

// configuration
#define MAX_OUT_BODY 128
#define MAX_OUT_FULL 192
#define LOG_POOL_SIZE 8  // messages that can be in flight

static logEntry_t s_pool[LOG_POOL_SIZE];       // .bss, not stack
static QueueHandle_t s_free_q = NULL;
static QueueHandle_t s_filled_q = NULL;

#define HWM_MIN 32 // less than these bytes with debug exception probably indicates stack overflow
#define HWM_MAX 128 // more than these bytes with debug exception probably indicates printf formatting causing break
#define WRITE_CACHE_CYCLE 5
TaskHandle_t logHandle = NULL;

bool sdLog = false; // log to SD
int logType = 0; // which log contents to display (0 : ram, 1 : sd)
static FILE* log_remote_fp = NULL;
static uint32_t counter_write = 0;
bool monitorOpen = true;
bool dbgVerbose = false;
// allow any startup failures to be reported via browser for remote devices
char startupFailure[SF_LEN] = {0};
RTC_NOINIT_ATTR char brownoutStatus;

// RAM memory based logging in RTC slow memory (cannot init)
RTC_NOINIT_ATTR char messageLog[RAM_LOG_LEN];
RTC_NOINIT_ATTR uint16_t mlogEnd;
static RTC_NOINIT_ATTR uint32_t crashLoop;
static RTC_NOINIT_ATTR uint32_t crashCount; // local change: consecutive unstable boots
bool safeMode = false; // local change: web server only (app not started) after repeated crashes
static RTC_NOINIT_ATTR uint32_t backtrace[60]; // array of backtrace addresses
static RTC_NOINIT_ATTR size_t btLen; // number of backtrace entries
static RTC_NOINIT_ATTR char btReason[64]; // reason for panic
static RTC_NOINIT_ATTR char btTask[20]; // task name
static RTC_NOINIT_ATTR int btCore; // cpu core id
static RTC_NOINIT_ATTR uint32_t btHWM; // high water mark bytes left
static RTC_NOINIT_ATTR uint32_t haveTrace; // boolean

// ====================================================================
// Per-level decoration
// ====================================================================
struct levelStyle_t {
  const char* identifier;
  const char* color;     // ANSI start sequence, "" for none
  bool useFunc; // true for function name, false for filename:lineno
};

static const levelStyle_t k_style[] = {
              // identifier, color, function or file:line
  /* RAW     */ { "", "", false},
  /* CMD     */ { "", "", false},
  /* ERROR   */ { "ERROR ", "\033[0;31m", false},   // red
  /* WARN    */ { "WARN ",  "\033[0;33m", true},   // yellow
  /* INFO    */ { "", "", true},   
  /* ALERT   */ { "", "", true},
  /* DEBUG   */ { "### DEBUG ", "\033[0;34m", false},   // blue
  /* VERBOSE */ { "VERBOSE ", "\033[0;36m", true},   // cyan
};
static_assert(sizeof(k_style) / sizeof(k_style[0]) == LOG_LEVEL_VERBOSE + 1, "style table size");


// persistent log management

void resetCrashLoop() {
  crashLoop = 0;
  crashCount = 0;
}

static void bootTimerCb(TimerHandle_t t) {
  // a boot that survived 2 min is stable; safe mode retries a normal start after 10 min
  resetCrashLoop();
  if (safeMode) esp_restart(); // timer task: no logging / delays here
  xTimerDelete(t, 0);
}

void logLine() {
  LOG_RAW(" \n");
}

int getLogStartPtr(int mlogEnd) {
  // skip over nulls
  int startPtr = mlogEnd;
  while (messageLog[startPtr] == 0) {
    startPtr++;
    if (startPtr >= RAM_LOG_LEN) startPtr = 0;
    if (startPtr == mlogEnd) break;
  }
  return startPtr;
}

void saveRamLog(const char* ramLogName) {
  // save ramlog to storage 
  File ramFile = STORAGE.open(ramLogName, FILE_WRITE);
  int startPtr = getLogStartPtr(mlogEnd);
  int endPtr = mlogEnd;  

  // write log in chunks
  do {
    int maxChunk = startPtr < endPtr ? endPtr - startPtr : RAM_LOG_LEN - startPtr;
    size_t chunkSize = std::min(CHUNKSIZE, maxChunk);    
    if (chunkSize > 0) ramFile.write((uint8_t*)messageLog + startPtr, chunkSize);
    startPtr += chunkSize;
    if (startPtr >= RAM_LOG_LEN) startPtr = 0;
    delay(1);
  } while (startPtr != endPtr);
  ramFile.close();
}

static void ramLogClear() {
  mlogEnd = 0;
  memset(messageLog, 0, RAM_LOG_LEN);
}
  
static void ramLogStore(const char* outBuf, size_t msgLen) {
  // save log entry in ram buffer
  if (mlogEnd + msgLen >= RAM_LOG_LEN) {
    // log needs to roll around cyclic buffer
    uint16_t firstPart = RAM_LOG_LEN - mlogEnd;
    memcpy(messageLog + mlogEnd, outBuf, firstPart);
    msgLen -= firstPart;
    memcpy(messageLog, outBuf + firstPart, msgLen);
    mlogEnd = 0;
  } else memcpy(messageLog + mlogEnd, outBuf, msgLen);
  mlogEnd += msgLen;
}

void flush_log(bool andClose) {
  if (log_remote_fp != NULL) {
    fsync(fileno(log_remote_fp));  
    fflush(log_remote_fp);
    if (andClose) {
      LOG_INF("Closed SD file for logging");
      fclose(log_remote_fp);
      log_remote_fp = NULL;
    } else delay(1000);
  }  
}

static void remote_log_init_SD() {
#if (!CONFIG_IDF_TARGET_ESP32C3 && !CONFIG_IDF_TARGET_ESP32S2)
  STORAGE.mkdir(DATA_DIR);
  // Open remote file
  log_remote_fp = NULL;
  log_remote_fp = fopen("/sdcard" LOG_FILE_PATH, "a");
  if (log_remote_fp == NULL) {LOG_WRN("Failed to open SD log file %s", LOG_FILE_PATH);}
  else {
    logLine();
    LOG_INF("Opened SD file for logging");
  }
#endif
}

void reset_log() {
  if (logType == 0) ramLogClear();
  if (logType == 1) {
    if (log_remote_fp != NULL) flush_log(true); // Close log file
    STORAGE.remove(LOG_FILE_PATH);
    remote_log_init_SD();
  }
  LOG_INF("Cleared %s log file", logType == 0 ? "RAM" : "SD"); 
}

void remote_log_init() {
  // setup required log mode
  if (sdLog) {
    flush_log(false);
    remote_log_init_SD(); // store log on sd card
  } else flush_log(true);
}

// helpers

void formatHex(const char* inData, size_t inLen) {
  // format data as hex bytes for output
  char formatted[(inLen * 3) + 1];
  for (int i=0; i<inLen; i++) sprintf(formatted + (i*3), "%02x ", inData[i]);
  formatted[(inLen * 3)] = 0; // terminator
  LOG_INF("Hex: %s", formatted);
}

const char* espErrMsg(esp_err_t errCode) {
  // convert esp error code to text
  // https://github.com/espressif/esp-idf/blob/master/components/esp_common/include/esp_err.h
  static char errText[100];
  esp_err_to_name_r(errCode, errText, 100);
  return errText;
}

static void appPanicHandler(arduino_panic_info_t *info, void *arg) {
  // store crash backtrace and delay reboot to avoid thrashing
  // https://github.com/espressif/arduino-esp32/blob/master/cores/esp32/esp32-hal-misc.c
  TaskHandle_t task =  xTaskGetCurrentTaskHandleForCore(info->core);
  btHWM = uxTaskGetStackHighWaterMark(task);
  const char* taskName = task ? pcTaskGetName(task) : "idle";
  strncpy(btTask, taskName, sizeof(btTask) - 1);
  strncpy(btReason, info->reason, sizeof(btReason) - 1);
  btCore = info->core;
  btLen = info->backtrace_len;
  int start = (btLen > 60) ? btLen - 60 : 0; // later entries more important
  for (int i = start; i < info->backtrace_len; i++) backtrace[i - start] = info->backtrace[i];
  haveTrace = MAGIC_NUM; // flag that backtrace available
  esp_rom_delay_us(PANIC_DELAY * 1000 * 1000);
}

static void expandReason() {
  if (!btReason[0]) strcpy(btReason, "unknown");
#if CONFIG_IDF_TARGET_ARCH_RISCV
  // riscV
  else if (strstr(btReason, "Breakpoint") != NULL) sprintf(btReason, "probably printf format"); // usually misplaced or misformatted vsnprintf()
  else if (strstr(btReason, "Stack protection fault") != NULL) sprintf(btReason, "stack overflow after HWM: %lu bytes", btHWM);  
  else if (!strcmp(btReason, "LoadAccessFault") || !strcmp(btReason, "StoreAccessFault") || !strcmp(btReason, "InstructionAccessFault")) strcat(btReason, " (pointer issue)");
#else
  // Xtensa
  else if (strstr(btReason, "Unhandled debug exception") != NULL) {
    if (btHWM < HWM_MIN) sprintf(btReason, "probably stack overflow @ HWM: %lu bytes", btHWM);
    else if (btHWM > HWM_MAX) sprintf(btReason, "probably printf format"); // usually misplaced or misformatted vsnprintf()
    else sprintf(btReason, "stack overflow / printf format. HWM: %lu bytes", btHWM); 
  }
  else if (!strcmp(btReason, "LoadProhibited") || !strcmp(btReason, "StoreProhibited") || !strcmp(btReason, "InstructionFetchError")) strcat(btReason, " (pointer issue)");
#endif
}

static void showBacktrace() {
  // display reason and backtrace following restart after a panic
  if (haveTrace == MAGIC_NUM) {
    haveTrace = 0;
    expandReason();
    LOG_WRN("Core %d task: %s - %s", btCore, btTask, btReason); 
    char bt[(11 * btLen) + 1]; // 11 is size of each trace hex
    bt[0] = 0;
    int offset = 0;
    for (int i = 0; i < btLen; i++) {
      int remaining = sizeof(bt) - offset;
      if (remaining < 12) break; // Need space for 11 chars + null terminator
      int written = snprintf(bt + offset, remaining, "0x%08x ", (unsigned int)backtrace[i]);
      if (written > 0 && written < remaining) offset += written;
      else  break;
    }
    LOG_WRN("Paste backtrace below into Arduino Exception Decoder:\n");
    LOG_RAW("Backtrace: %s\n\n", bt);
  }
}

static void printWakeupReason() {
  uint32_t causes = 0;
#if ESP_ARDUINO_VERSION < ESP_ARDUINO_VERSION_VAL(4, 0, 0)
  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  if (cause != ESP_SLEEP_WAKEUP_UNDEFINED) causes = (1UL << cause);
#else
  causes = esp_sleep_get_wakeup_causes();
#endif
  if (causes == 0) LOG_INF("Wakeup by reset");
  if (causes & (1UL << ESP_SLEEP_WAKEUP_EXT0))     LOG_INF("Wakeup by external signal using RTC_IO");
  if (causes & (1UL << ESP_SLEEP_WAKEUP_EXT1))     LOG_INF("Wakeup by external signal using RTC_CNTL");
  if (causes & (1UL << ESP_SLEEP_WAKEUP_TIMER))    LOG_INF("Wakeup by internal timer");
  if (causes & (1UL << ESP_SLEEP_WAKEUP_TOUCHPAD)) LOG_INF("Wakeup by touchpad");
  if (causes & (1UL << ESP_SLEEP_WAKEUP_ULP))      LOG_INF("Wakeup by ULP program");
  if (causes & (1UL << ESP_SLEEP_WAKEUP_GPIO))     LOG_INF("Wakeup by GPIO");
  if (causes & (1UL << ESP_SLEEP_WAKEUP_UART))     LOG_INF("Wakeup by UART");
}

static esp_reset_reason_t printResetReason() {
  esp_reset_reason_t bootReason = esp_reset_reason();
  switch (bootReason) {
    case ESP_RST_UNKNOWN: LOG_INF("Reset for unknown reason"); break;
    case ESP_RST_POWERON: {
      LOG_INF("Power on reset");
      brownoutStatus = 0;
      messageLog[0] = 0; 
      break;
    }
    case ESP_RST_EXT: LOG_INF("Reset from external pin"); break;
    case ESP_RST_SW: LOG_INF("Software reset via esp_restart"); break;
    case ESP_RST_PANIC: LOG_INF("Software reset due to exception/panic"); break;
    case ESP_RST_INT_WDT: LOG_INF("Reset due to interrupt watchdog"); break;
    case ESP_RST_TASK_WDT: LOG_INF("Reset due to task watchdog"); break;
    case ESP_RST_WDT: LOG_INF("Reset due to other watchdogs"); break;
    case ESP_RST_DEEPSLEEP: LOG_INF("Reset after exiting deep sleep mode"); break;
    case ESP_RST_BROWNOUT: LOG_INF("Software reset due to brownout"); break;
    case ESP_RST_SDIO: LOG_INF("Reset over SDIO"); break;
    case ESP_RST_USB: LOG_INF("Reset by USB peripheral"); break;
    case ESP_RST_JTAG: LOG_INF("Reset by JTAG"); break;
    default: LOG_WRN("Unhandled reset reason"); break;
  }
  showBacktrace();
  return bootReason;
}

static void wakeupResetReason() {
  printResetReason();
  printWakeupReason();
}

static void boardInfo() {
  LOG_INF("Chip %s, %u cores @ %luMhz, rev %u", ESP.getChipModel(), ESP.getChipCores(), ESP.getCpuFreqMHz(), ESP.getChipRevision() / 100);
  FlashMode_t ideMode = ESP.getFlashChipMode();
  LOG_INF("Flash %s, mode %s @ %luMhz", fmtSize(ESP.getFlashChipSize()), (ideMode == FM_QIO ? "QIO" : ideMode == FM_QOUT ? "QOUT" : ideMode == FM_DIO ? "DIO" : ideMode == FM_DOUT ? "DOUT" : "UNKNOWN"), ESP.getFlashChipSpeed() / OneMHz);

#if defined(CONFIG_SPIRAM_MODE_OCT)
  const char* psramMode = "OPI";
#elif defined(CONFIG_SPIRAM_MODE_HEX)
  const char* psramMode = "HEX";
#else 
  const char* psramMode = "QSPI";
#endif
  char memInfo[100] = "none";
#if !CONFIG_IDF_TARGET_ESP32C3
  if (psramFound()) sprintf(memInfo, "%s, mode %s @ %dMhz", fmtSize(ESP.getPsramSize()), psramMode, CONFIG_SPIRAM_SPEED);
#endif
  LOG_INF("PSRAM %s", memInfo);
}

// Logging API

logEntry_t* logAcquire(logLevel_t level, const char* timestamp, const char* file, int line, const char* func, const char* fmt);
void logPost(logEntry_t* e);

void logCopyStr(logEntry_t* e, logArg_t &a, const char* s) {
  if (!s) s = "(null)";
  uint16_t off = e->str_used;
  size_t room = (size_t)LOG_STR_AREA - off;       // bytes left incl. NUL
  if (room == 0) {               // area full: point at the terminator
    a.v.str_off = LOG_STR_AREA;
    return;
  }
  size_t n = 0;
  while (s[n] && n < room - 1) { e->strs[off + n] = s[n]; n++; }
  e->strs[off + n] = '\0';
  a.v.str_off = off;
  e->str_used = (uint16_t)(off + n + 1);
}

// ====================================================================
// Argument coercion: the format spec decides how a stored arg is printed,
// so a mismatched type degrades gracefully instead of corrupting the stack
// like a real printf would.
// ====================================================================
static int64_t asInt(const logArg_t *a) {
  switch (a->type) {
    case LOG_ARG_INT:    return a->v.i;
    case LOG_ARG_UINT:   return (int64_t)a->v.u;
    case LOG_ARG_DOUBLE: return (int64_t)a->v.d;
    case LOG_ARG_PTR:    return (int64_t)a->v.p;
    default:               return 0;
  }
}

static uint64_t asUInt(const logArg_t *a) {
  uint64_t u;
  switch (a->type) {
    case LOG_ARG_INT:    u = (uint64_t)a->v.i; break;
    case LOG_ARG_UINT:   u = a->v.u; break;
    case LOG_ARG_DOUBLE: u = (uint64_t)(int64_t)a->v.d; break;
    case LOG_ARG_PTR:    u = (uint64_t)a->v.p; break;
    default:               u = 0; break;
  }
  // %x/%u/%o of a negative 32-bit int must print 32 bits, as real printf does
  if (a->type == LOG_ARG_INT && a->size < 8) u &= ((1ULL << (a->size * 8)) - 1ULL);
  return u;
}

static double asDouble(const logArg_t *a) {
  switch (a->type) {
    case LOG_ARG_INT:    return (double)a->v.i;
    case LOG_ARG_UINT:   return (double)a->v.u;
    case LOG_ARG_DOUBLE: return a->v.d;
    default:               return 0.0;
  }
}

static const char *asStr(const logEntry_t *e, const logArg_t *a) {
  return (a->type == LOG_ARG_STR) ? &e->strs[a->v.str_off] : "<?>";
}

static const logArg_t *nextArg(const logEntry_t *e, uint8_t *idx) {
  return (*idx < e->nargs) ? &e->args[(*idx)++] : NULL;
}

// ====================================================================
// Message body: walk the format string, format each conversion on its own
// ====================================================================
#define EMIT(...)                                                              \
  do {                                                                         \
    size_t room_ = cap - pos;                                                  \
    int r_ = snprintf(out + pos, room_, __VA_ARGS__);                          \
    if (r_ < 0) r_ = 0;                                                        \
    if ((size_t)r_ >= room_) { pos = cap - 1; trunc = true; }                  \
    else pos += (size_t)r_;                                                    \
  } while (0)

// renderBody builds each conversion spec at runtime, so snprintf legitimately gets a
// non-literal format here, so exempt warning
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
static size_t renderBody(const logEntry_t *e, char *out, size_t cap) {
  size_t pos = 0;
  bool trunc = false;
  uint8_t ai = 0;
  const char *p = e->fmt ? e->fmt : "";
  out[0] = '\0';

  while (*p && !trunc) {
    // ---- literal text up to the next '%'
    if (*p != '%') {
      size_t run = strcspn(p, "%");
      size_t room = cap - 1 - pos;
      size_t c = run < room ? run : room;
      memcpy(out + pos, p, c);
      pos += c;
      out[pos] = '\0';
      if (c < run) trunc = true;
      p += run;
      continue;
    }

    p++; // skip '%'
    if (*p == '%') { EMIT("%%"); p++; continue; }

    // ---- rebuild the conversion spec (flags, width, precision) in `spec`
    char spec[24];
    size_t sl = 0;
    auto put = [&](char c) { if (sl < sizeof(spec) - 5) spec[sl++] = c; };  // keep room for "ll"+conv+NUL
    auto putInt = [&](int v) { char t[12]; snprintf(t, sizeof t, "%d", v); for (char *q = t; *q; q++) put(*q); };

    put('%');
    while (*p && strchr("-+ #0", *p)) put(*p++);

    if (*p == '*') {  // width from argument
      const logArg_t *w = nextArg(e, &ai);
      putInt(w ? (int)asInt(w) : 0);
      p++;
    } else {
      while (isdigit((unsigned char)*p)) put(*p++);
    }

    if (*p == '.') {
      p++;
      if (*p == '*') {  // precision from argument (negative = none)
        const logArg_t *pr = nextArg(e, &ai);
        int v = pr ? (int)asInt(pr) : -1;
        if (v >= 0) { put('.'); putInt(v); }
        p++;
      } else {
        put('.');
        while (isdigit((unsigned char)*p)) put(*p++);
      }
    }

    // length modifiers are dropped: width is decided by the stored argument type
    while (*p && strchr("hljztLq", *p)) p++;

    char conv = *p;
    if (!conv) break;
    p++;

    auto finish = [&](const char *lenmod, char c) {
      for (const char *m = lenmod; *m; m++) spec[sl++] = *m;
      spec[sl++] = c;
      spec[sl] = '\0';
    };

    const logArg_t *a = nextArg(e, &ai);
    if (!a) { EMIT("<?>"); continue; }     // more conversions than arguments

    switch (conv) {
      case 'd': case 'i':
        finish("ll", 'd');
        EMIT(spec, (long long)asInt(a));
      break;
      case 'u': case 'x': case 'X': case 'o':
        finish("ll", conv);
        EMIT(spec, (unsigned long long)asUInt(a));
      break;
      case 'c':
        finish("", 'c');
        EMIT(spec, (int)asInt(a));
      break;
      case 'f': case 'F': case 'e': case 'E': case 'g': case 'G': case 'a': case 'A':
        finish("", conv);
        EMIT(spec, asDouble(a));
      break;
      case 's':
        finish("", 's');
        EMIT(spec, asStr(e, a));
      break;
      case 'p':
        finish("", 'p');
        EMIT(spec, (void *)(uintptr_t)asUInt(a));
      break;
      default:  // %n and anything unknown are not supported
        EMIT("<%%%c?>", conv);
      break;
    }
  }

  if (trunc && pos >= 3) { out[pos - 3] = '.'; out[pos - 2] = '.'; out[pos - 1] = '.'; }
  return pos;
}
#pragma GCC diagnostic pop

// ====================================================================
// Full output line
// ====================================================================
static size_t renderLine(char* out, size_t cap, uint8_t level, const char* timestamp, const char* file, int line, const char* func, const char* body) {
  const levelStyle_t &st = k_style[level];
//#define LOG_USE_COLOR // uncomment if serial monitor supports colors - eg platformio, but not arduino
#ifdef LOG_USE_COLOR
  const char* color = st.color;
  const char* reset = st.color[0] ? "\033[0m" : "";
#else
  const char* color = "";
  const char* reset = "";
#endif
  int n = 0;
  if (st.useFunc) n = snprintf(out, cap, "%s[%s %s%s] %s%s", color, timestamp, st.identifier, func, body, reset);
  else n = snprintf(out, cap, "%s[%s %s@ %s:%u] %s%s", color, timestamp, st.identifier, pathToFileName(file), line, body, reset);
  // clamp before appending (snprintf returns the untruncated length), and keep the line NUL terminated - sendSSE() uses strlen
  if (n < 0) n = 0;
  if ((size_t)n > cap - 3) n = (int)cap - 3;
  if (level < LOG_LEVEL_INFO) out[n++] = '~';
  out[n++] = '\n';
  out[n] = 0;
  return (size_t)n;
}

// ====================================================================
//
//  Log output Mssage formatting. 
//
// Caller -> logAcquire() -> fill entry -> logPost() -> [s_filled_q]
// logTask: receive -> renderBody() -> renderLine() -> output -> return entry to [s_free_q]
//
// Both queues carry entry pointers into s_pool, so nothing is copied and an entry
// is owned by exactly one party at a time (free queue, a caller, filled queue, or the log task).

// The Calling task does almost no work and uses almost no stack:
//   1. grabs a pre-allocated entry from a fixed pool (non-blocking)
//   2. stores tag/fmt pointers, timestamp, task name, core and the raw, typed
//      argument values (strings are copied)
//   3. posts the entry pointer to the log task (non-blocking)
// No vsnprintf, no float formatting and no large buffer ever runs on the caller's stack.
//
// The LOG Task (own, larger stack) walks the format string, formats each
// argument and prints the line with per-level decoration 
//
// Rules:
//  - fmt` must have static lifetime (string literals): only the pointers
//    are stored. %s ARGUMENTS are copied, so those may be temporary buffers.
//  - Up to LOG_MAX_ARGS arguments (compile-time checked).
//  - NOT callable from an ISR.
//  - Format strings are checked by the compiler (-Wformat) exactly like printf.
// ====================================================================

static void logTask(void *pvParameters) {
  // static: these (and printf's internals) are why this task has a big stack
  static char msgBody[MAX_OUT_BODY];
  static char msgFull[MAX_OUT_FULL];
  size_t msgLen = 0;

  while (1) {
    logEntry_t *e = NULL;
    if (xQueueReceive(s_filled_q, &e, portMAX_DELAY) != pdTRUE || e == NULL) continue;
    msgLen = renderBody(e, msgBody, sizeof msgBody);
    if (e->raw) {   
      // no additional decoration required
      if (msgLen >= sizeof msgBody) msgLen = sizeof msgBody - 1;
      memcpy(msgFull, msgBody, msgLen);
      msgFull[msgLen] = 0; // sendSSE() uses strlen
    } else {
      // apply required decoration
      msgLen = renderLine(msgFull, sizeof msgFull, e->level, e->timestamp, e->file, e->line, e->func, msgBody);
    }
    if (e->level == LOG_LEVEL_COMMAND) {
      msgFull[msgLen] = 0;
      sendSSE("cmd", msgFull); // send command to browser
    } else {
      // ensure have newline and terminator for overlong msg
      msgFull[MAX_OUT_FULL - 2] = '\n'; 
      msgFull[MAX_OUT_FULL - 1] = 0; 
      // output message to various recipients
      if (msgLen > 1) { // skips progress markers
        sendSSE("log", msgFull); // output log message to browser 
        if (msgFull[msgLen - 2] == '~') msgFull[msgLen - 2] = ' '; // remove '~' if present
      }
      if (monitorOpen && msgLen) {
        // output to monitor console if attached
        fwrite(msgFull, 1, msgLen, stdout); 
        fflush(stdout);
      } else delay(10); // allow time for other tasks
      if (msgLen > 1) {
        ramLogStore(msgFull, msgLen); // store in rtc ram 
        if (sdLog) {
          if (log_remote_fp != NULL) {
            // output to SD if file opened
            fwrite(msgFull, sizeof(char), msgLen, log_remote_fp); // log.txt
            // periodic sync to SD
            if (counter_write++ % WRITE_CACHE_CYCLE == 0) fsync(fileno(log_remote_fp));
          } 
        }
      }
    }
    if (e->level == LOG_LEVEL_DEBUG) delay(FLUSH_DELAY);
    xQueueSend(s_free_q, &e, 0);  // hand the entry back; cannot fail (capacity == pool size)
  }
}

// ====================================================================
// Producer side (runs on the caller's task, kept tiny and non-blocking)
// ====================================================================
logEntry_t* logAcquire(logLevel_t level, const char* timestamp, const char* file, int line, const char* func, const char* fmt) {
  if (s_free_q == NULL) return NULL;       // not initialised

  logEntry_t* e = NULL;
  if (xQueueReceive(s_free_q, &e, 0) != pdTRUE) return NULL;

  e->fmt = fmt;
  e->file = file;
  e->line = (uint16_t)line;
  e->func = func;
  e->level = (uint8_t)level;
  e->timestamp = timestamp;
  e->nargs = 0;
  e->raw = 0;
  e->str_used = 0;
  e->strs[LOG_STR_AREA] = '\0';
  return e;
}

void logPost(logEntry_t* e) {
  xQueueSend(s_filled_q, &e, 0);  // capacity == pool size, so this never fails
}

// ====================================================================
// esp_log capture: replaces esp_log_set_vprintf(vprintfRedirect).
// The hook cannot hand its va_list to another task (it points into the caller's
// stack), so it walks the format string and stores the typed values instead.
// Formatting still happens in the log task.
// ====================================================================
static vprintf_like_t s_prev_vprintf = NULL;

static void releaseEntry(logEntry_t* e) { xQueueSend(s_free_q, &e, 0); }

static bool captureStar(logEntry_t* e, va_list &ap) {
  if (e->nargs >= LOG_MAX_ARGS) return false;
  logPush(e, va_arg(ap, int));
  return true;
}

// Reads `ap` as dictated by `fmt`. Returns false if it can't (too many args, %n, unknown conversion).
static bool captureVaList(logEntry_t* e, const char* fmt, va_list &ap) {
  const char* p = fmt;
  while (*p) {
    if (*p++ != '%') continue;
    if (*p == '%') { p++; continue; }

    while (*p && strchr("-+ #0", *p)) p++;
    if (*p == '*') { if (!captureStar(e, ap)) return false; p++; }
    else while (isdigit((unsigned char)*p)) p++;
    if (*p == '.') {
      p++;
      if (*p == '*') { if (!captureStar(e, ap)) return false; p++; }
      else while (isdigit((unsigned char)*p)) p++;
    }

    int lm = 0;  // 0 none/h/hh, 2 l, 3 ll, 4 j, 5 z, 6 t, 7 L
    for (;; p++) {
      if (*p == 'h') { /* promoted to int */ }
      else if (*p == 'l') lm = (lm == 2) ? 3 : 2;
      else if (*p == 'j') lm = 4;
      else if (*p == 'z') lm = 5;
      else if (*p == 't') lm = 6;
      else if (*p == 'L') lm = 7;
      else break;
    }

    char conv = *p;
    if (!conv) return false;
    p++;
    if (e->nargs >= LOG_MAX_ARGS) return false;

    switch (conv) {
      case 'd': case 'i':
        if (lm == 3)                logPush(e, va_arg(ap, long long));
        else if (lm == 2)           logPush(e, va_arg(ap, long));
        else if (lm == 4)           logPush(e, va_arg(ap, intmax_t));
        else if (lm == 5 || lm == 6) logPush(e, va_arg(ap, ptrdiff_t));
        else                        logPush(e, va_arg(ap, int));
      break;
      case 'u': case 'x': case 'X': case 'o':
        if (lm == 3)                logPush(e, va_arg(ap, unsigned long long));
        else if (lm == 2)           logPush(e, va_arg(ap, unsigned long));
        else if (lm == 4)           logPush(e, va_arg(ap, uintmax_t));
        else if (lm == 5 || lm == 6) logPush(e, va_arg(ap, size_t));
        else                        logPush(e, va_arg(ap, unsigned int));
      break;
      case 'c':
        logPush(e, va_arg(ap, int));
      break;
      case 'f': case 'F': case 'e': case 'E': case 'g': case 'G': case 'a': case 'A':
        if (lm == 7) logPush(e, (double)va_arg(ap, long double));
        else         logPush(e, va_arg(ap, double));
      break;
      case 's':
        logPush(e, va_arg(ap, const char *));   // copied into the entry
      break;
      case 'p':
        logPush(e, va_arg(ap, void *));
      break;
      default:
        return false;  // %n or unknown
    }
  }
  return true;
}

static int logVprintfHook(const char* fmt, va_list ap) {
  vprintf_like_t prev = s_prev_vprintf ? s_prev_vprintf : vprintf;

  // Not initialised, or ISR context (log queue calls are task-only): behave as before
  if (s_free_q == NULL || xPortInIsrContext()) return prev(fmt, ap);

  logEntry_t* e = logAcquire(LOG_LEVEL_INFO, NULL, NULL, 0, NULL, fmt);
  if (!e) return 0;  // pool exhausted: never blocks
  e->raw = 1;

  // Normally fmt is a literal in flash/rodata and only the pointer is kept. If it lives in
  // DRAM (stack/heap/.data) it may not outlive this call, so copy it into the entry.
  if (esp_ptr_in_dram(fmt)) {
    logArg_t tmp;
    logCopyStr(e, tmp, fmt);
    e->fmt = &e->strs[tmp.v.str_off];
  }

  va_list copy;
  va_copy(copy, ap);
  bool ok = captureVaList(e, fmt, copy);
  va_end(copy);

  if (!ok) {  // rare: fall back to the old handler (uses caller stack)
    releaseEntry(e);
    return prev(fmt, ap);
  }
  logPost(e);
  return 0;
}

static void logCaptureEspLog() {
  if (s_prev_vprintf != NULL) return;  // already installed
  s_prev_vprintf = esp_log_set_vprintf(logVprintfHook);
}

void logReleaseEspLog() {
  if (s_prev_vprintf == NULL) return;
  esp_log_set_vprintf(s_prev_vprintf);
  s_prev_vprintf = NULL;
}

bool logSetup() {
  // prep logging environment
  // a USB/JTAG, reset-pin or power-on reset is not a crash, even within the first ping interval
  esp_reset_reason_t rr = esp_reset_reason();
  if (rr == ESP_RST_POWERON || rr == ESP_RST_EXT || rr == ESP_RST_USB || rr == ESP_RST_JTAG) crashLoop = 0;
  // a single crash before the boot became stable is retried normally (the app keeps
  // running); only the 3rd unstable boot in a row enters safe mode (web server only, app not started),
  // which retries a normal start after 10 minutes
  crashCount = (crashLoop == MAGIC_NUM) ? (crashCount < 100 ? crashCount + 1 : crashCount) : 0;
  if (crashCount >= 3) {
    safeMode = true;
    snprintf(startupFailure, SF_LEN, STARTUP_FAIL "Crash loop detected, check log %s", (brownoutStatus == 'B' || brownoutStatus == 'R') ? "(brownout)" : " ");
  }
  crashLoop = MAGIC_NUM;
  TimerHandle_t bootTimer = xTimerCreate("bootTimer", pdMS_TO_TICKS(safeMode ? 10 * 60 * 1000 + 1000 : 2 * 60 * 1000), pdFALSE, NULL, bootTimerCb);
  if (bootTimer) xTimerStart(bootTimer, 0);
  if (logHandle == NULL) {
    set_arduino_panic_handler(appPanicHandler, NULL);
    Serial.begin(115200);
    Serial.setDebugOutput(DBG_ON);
    esp_rom_printf("\n\n");
    if (DEBUG_MEM) esp_rom_printf("init > Free: heap %lu\n", ESP.getFreeHeap()); 
    (DBG_ON) ? esp_log_level_set("*", DBG_LVL) : esp_log_level_set("*", ESP_LOG_ERROR); // show ESP_LOG_ERROR messages during init
    logCaptureEspLog(); // redirect esp_log output to app log

    QueueHandle_t fq = xQueueCreate(LOG_POOL_SIZE, sizeof(logEntry_t *));
    QueueHandle_t lq = xQueueCreate(LOG_POOL_SIZE, sizeof(logEntry_t *));
    if (!fq || !lq) {
      if (fq) vQueueDelete(fq);
      if (lq) vQueueDelete(lq);
      return false;
    }

    for (int i = 0; i < LOG_POOL_SIZE; i++) {
      logEntry_t *p = &s_pool[i];
      xQueueSend(fq, &p, 0);
    }

    s_filled_q = lq;  // set before the task can run
    if (xTaskCreateWithCaps(logTask, "logTask", LOG_STACK_SIZE, NULL, LOG_PRI, &logHandle, STACK_MEM) != pdPASS) {
      s_filled_q = NULL;
      vQueueDelete(fq);
      vQueueDelete(lq);
      return false;
    }
    if (esp_reset_reason() == ESP_RST_POWERON || mlogEnd >= RAM_LOG_LEN) ramLogClear(); // init

    s_free_q = fq;  // enables producer

    LOG_RAW("\n\n=============== %s %s ===============\n", APP_NAME, APP_VER);
    LOG_INF("Setup RAM based log, size %u, starting from %u", RAM_LOG_LEN, mlogEnd);
    wakeupResetReason();
    boardInfo();
    debugMemory("logSetup");
  }
  return true;
}

// Returns true once every entry is back in the free pool (i.e. everything queued has been printed).
bool logFlush(uint32_t timeout_ms) {
  if (s_free_q == NULL) return true;
  TickType_t start = xTaskGetTickCount();
  TickType_t limit = pdMS_TO_TICKS(timeout_ms);
  while (uxQueueMessagesWaiting(s_free_q) < LOG_POOL_SIZE) {
    if ((TickType_t)(xTaskGetTickCount() - start) >= limit) return false;
    vTaskDelay(1);
  }
  return true;
}

void debugMemory(const char* caller) {
  if (DEBUG_MEM) {
    LOG_RAW("%s > Free: heap %lu, block: %lu, min: %lu, pSRAM %lu\n", caller, ESP.getFreeHeap(), ESP.getMaxAllocHeap(), ESP.getMinFreeHeap(), ESP.getFreePsram());
    delay(FLUSH_DELAY);
  }
}

void showProgress(const char* marker) {
  // show progess as dots or supplied single char marker
  static uint8_t dotCnt = 0;
  uart_write_bytes(UART_NUM_0, marker, 1); // progress marker
  if (++dotCnt >= DOT_MAX) {
    dotCnt = 0;
    uart_write_bytes(UART_NUM_0, "\n", 1);
  }
}


/************** task monitoring ***************/

#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 1, 0)

static const char* getTaskStateString(eTaskState state) {
  // 
  switch (state) { 
    case eRunning: return "Running"; 
    case eReady: return "Ready"; 
    case eBlocked: return "Blocked"; 
    case eSuspended: return "Suspended"; 
    case eDeleted: return "Deleted"; 
    case eInvalid: return "Invalid"; 
    default: return "Unknown";
  }
}

static void statsTask(void *arg) { 
  // Output real time task stats periodically
  #define STATS_TASK_PRIO     10
  #define STATS_INTERVAL      30000 // ms
  #define ARRAY_SIZE_OFFSET   40   // Increase this if ESP_ERR_INVALID_SIZE

  bool onceOnly = *(bool*)arg; 
  esp_err_t ret = ESP_OK;  
  TaskStatus_t *statsArray = NULL;
  UBaseType_t statsArraySize;
  static configRUN_TIME_COUNTER_TYPE prevRunCounter = 0;
  configRUN_TIME_COUNTER_TYPE runCounter;
  
  do {
    delay(STATS_INTERVAL);

    do { // fake loop for breaks
      // Allocate array to store current task states
      statsArraySize = uxTaskGetNumberOfTasks() + ARRAY_SIZE_OFFSET;
      statsArray = (TaskStatus_t *)malloc(sizeof(TaskStatus_t) * statsArraySize);
      if (statsArray == NULL) {
        ret = ESP_ERR_NO_MEM;
        break;
      }

      // Get current task states
      statsArraySize = uxTaskGetSystemState(statsArray, statsArraySize, &runCounter);
      if (statsArraySize == 0) {
        ret = ESP_ERR_INVALID_SIZE;
        break;
      }

      // Calculate total_elapsed_time in units of run time stats clock period
      if (runCounter - prevRunCounter == 0) {
        ret = ESP_ERR_INVALID_STATE;
        break;
      }

      LOG_RAW("\nTask stats interval %ds on %u cores\n", STATS_INTERVAL / 1000, CONFIG_FREERTOS_NUMBER_OF_CORES);
      LOG_RAW("\n| %-16s | %-10s | %-3s | %-4s | %-6s |\n", "Task name", "State", "Pri", "Core", "Core%");
      LOG_RAW("|------------------|------------|-----|------|--------|\n"); 
      // Match each task in start_array to those in the end_array
      for (int i = 0; i < statsArraySize; i++) {
        float percentage_time = ((float)statsArray[i].ulRunTimeCounter * 100.0f) / runCounter;
        UBaseType_t coreId = statsArray[i].xCoreID;
        delay(5);
        LOG_RAW("| %-16s | %-10s | %3u | %4c | %5.1f%% |\n", 
          statsArray[i].pcTaskName, getTaskStateString(statsArray[i].eCurrentState), (int)statsArray[i].uxCurrentPriority, coreId == tskNO_AFFINITY ? '*' : '0' + (int)coreId, percentage_time);
      }
      LOG_RAW("|------------------|------------|-----|------|--------|\n"); 
    } while (false);

    prevRunCounter = runCounter;
    free(statsArray);
    if (ret != ESP_OK) LOG_WRN("Failed to start task monitoring %s", espErrMsg(ret));
  } while (!onceOnly);
  vTaskDelete(NULL);
}

void runTaskStats(bool _onceOnly) {
  // invoke task stats monitoring
  static bool onceOnly = _onceOnly;
  // Allow other core to finish initialization
  vTaskDelay(pdMS_TO_TICKS(100));
  // Create and start stats task
  xTaskCreatePinnedToCore(statsTask, "statsTask", 4096, &onceOnly, STATS_TASK_PRIO, NULL, tskNO_AFFINITY);
}
#endif

// Check memory statistics and log warnings if limits are low.
void checkMemory(const char* source) {
    // Read memory values once to ensure one consistent reading.
    const uint32_t free_heap  = ESP.getFreeHeap();
    const uint32_t max_alloc  = ESP.getMaxAllocHeap();
    const uint32_t min_free   = ESP.getMinFreeHeap();
    const uint32_t free_psram = ESP.getFreePsram();

    // Determine the source label safely to prevent null pointer access.
    const char* label = (source != nullptr && source[0] != '\0') ? source : "Setup";

    LOG_INF("%s Free: heap %lu, block: %lu, min: %lu, pSRAM %lu", 
            label, 
            static_cast<unsigned long>(free_heap), 
            static_cast<unsigned long>(max_alloc), 
            static_cast<unsigned long>(min_free), 
            static_cast<unsigned long>(free_psram));

    // Log a warning if the free heap is below the limit.
    if (free_heap < WARN_HEAP) {
        LOG_WRN("Free heap only %lu, min %lu", 
                static_cast<unsigned long>(free_heap), 
                static_cast<unsigned long>(min_free));
    }

    // Log a warning if the maximum allocatable block is below the limit.
    if (max_alloc < WARN_ALLOC) {
        LOG_WRN("Max allocatable heap block is only %lu", 
                static_cast<unsigned long>(max_alloc));
    }

    // Run task statistics if the source is empty and debug is enabled.
    if ((source == nullptr || source[0] == '\0') && DEBUG_MEM) {
        runTaskStats();
    }
}

uint32_t checkStackUse(TaskHandle_t thisTask, int taskIdx) {
  // get minimum free stack size for task since started
  // taskIdx used to index minStack[] array
  static uint32_t minStack[20]; 
  uint32_t freeStack = 0;
  if (thisTask != NULL) {
    freeStack = (uint32_t)uxTaskGetStackHighWaterMark(thisTask);
    if (!minStack[taskIdx]) {
      minStack[taskIdx] = freeStack; // initialise
      LOG_INF("Task %s on core %d, initial stack space %lu", pcTaskGetTaskName(thisTask), xPortGetCoreID(), freeStack);
    }
    if (freeStack < minStack[taskIdx]) {
      minStack[taskIdx] = freeStack;
      if (freeStack < MIN_STACK_FREE) LOG_WRN("Task %s on core %d, stack space only: %lu", pcTaskGetTaskName(thisTask), xPortGetCoreID(), freeStack);
      else LOG_INF("Task %s on core %d, stack space reduced to %lu", pcTaskGetTaskName(thisTask), xPortGetCoreID(), freeStack);
    }
  }
  return freeStack;
}

/************************ system info **************************/

#include <driver/gpio.h>
#include "esp32-hal-periman.h"

static void printGpioInfo() {
  // from https://github.com/espressif/arduino-esp32/blob/master/cores/esp32/chip-debug-report.cpp
  LOG_RAW("Assigned GPIO Info:\n");
  for (uint8_t i = 0; i < SOC_GPIO_PIN_COUNT; i++) {
    if (!perimanPinIsValid(i)) continue;  //invalid pin
    peripheral_bus_type_t type = perimanGetPinBusType(i);
    if (type == ESP32_BUS_TYPE_INIT) continue;  //unused pin

    char gpioInf[100];
    char* p = gpioInf;
#if defined(BOARD_HAS_PIN_REMAP)
    int dpin = gpioNumberToDigitalPin(i);
    if (dpin < 0) continue;  //pin is not exported
    else p+= sprintf(p, "  D%-3d|%4u : ", dpin, i);
#else
    p+= sprintf(p, "  %4u : ", i);
#endif
    const char *extra_type = perimanGetPinBusExtraType(i);
    if (extra_type) p+= sprintf(p, "%s", extra_type);
    else p+= sprintf(p, "%s", perimanGetTypeName(type));
    int8_t bus_number = perimanGetPinBusNum(i);
    if (bus_number != -1) p+= sprintf(p, "[%u]", bus_number);

    int8_t bus_channel = perimanGetPinBusChannel(i);
    if (bus_channel != -1) p+= sprintf(p, "[%u]", bus_channel);
    *p = 0;
    delay(5);
    LOG_RAW("%s\n", gpioInf);
  }
}

// display partition map
const char* partitionTypeToStr(uint8_t type) {
  // Map type to string
  switch (type) {
    case ESP_PARTITION_TYPE_APP: return "APP";
    case ESP_PARTITION_TYPE_DATA: return "DATA";
    default: return "UNKNOWN";
  }
}

const char* partitionSubtypeToStr(uint8_t type, uint8_t subtype) {
  // Map subtype to string based on type
  if (type == ESP_PARTITION_TYPE_APP) {
    switch (subtype) {
      case ESP_PARTITION_SUBTYPE_APP_FACTORY: return "Factory";
      case ESP_PARTITION_SUBTYPE_APP_OTA_0: return "OTA_0";
      case ESP_PARTITION_SUBTYPE_APP_OTA_1: return "OTA_1";
      case ESP_PARTITION_SUBTYPE_APP_OTA_2: return "OTA_2";
      case ESP_PARTITION_SUBTYPE_APP_OTA_3: return "OTA_3";
      case ESP_PARTITION_SUBTYPE_APP_OTA_4: return "OTA_4";
      case ESP_PARTITION_SUBTYPE_APP_OTA_5: return "OTA_5";
      default: return "App_Other";
    }
  } else if (type == ESP_PARTITION_TYPE_DATA) {
    switch (subtype) {
      case ESP_PARTITION_SUBTYPE_DATA_OTA: return "OTA_Data";
      case ESP_PARTITION_SUBTYPE_DATA_PHY: return "PHY";
      case ESP_PARTITION_SUBTYPE_DATA_NVS: return "NVS";
      case ESP_PARTITION_SUBTYPE_DATA_NVS_KEYS: return "NVS_Keys";
      case ESP_PARTITION_SUBTYPE_DATA_SPIFFS: return "SPIFFS";
      case ESP_PARTITION_SUBTYPE_DATA_FAT: return "FAT";
      default: return "Data_Other";
    }
  }
  return "Unknown";
}

static void printPartitionTable() {
  // print all partitions
  delay(10);
  LOG_RAW("%-12s %-6s %-12s %-10s %-12s %-10s", "Partition", "Type", "Subtype", "Address", "Size", "Encrypted\n");
  LOG_RAW("-----------------------------------------------------------------\n");

  // Get iterator for all partitions
  esp_partition_iterator_t iter = esp_partition_find(ESP_PARTITION_TYPE_ANY, ESP_PARTITION_SUBTYPE_ANY, NULL);

  if (iter == NULL) {
    LOG_ERR("No partitions found");
    return;
  }

  // Iterate through all partitions
  do {
    const esp_partition_t* part = esp_partition_get(iter);
    const char* typeStr = partitionTypeToStr(part->type);
    const char* subtypeStr = partitionSubtypeToStr(part->type, part->subtype);
    const char* label = part->label;
    delay(5);
    LOG_RAW("%-12s %-6s %-12s 0x%08lX %-12s %-10s\n",
      label, typeStr, subtypeStr, part->address, fmtSize(part->size), part->encrypted ? "Yes" : "No");
    iter = esp_partition_next(iter);
  } while (iter != NULL);

  // Free iterator
  esp_partition_iterator_release(iter);
}

void showSys() {
  // output system details to web log
  logLine();
  boardInfo();
  logLine();
  LOG_RAW("%s v%s, arduino-esp32 v%s\n", APP_NAME, APP_VER, ESP_ARDUINO_VERSION_STR);
#ifdef IS_ADBLOCKER
  // show uptime and clock state
  char upTime[20];
  formatElapsedTime(upTime, millis());
  time_t nowEpoch = getEpoch();
  char clockStr[20];
  strftime(clockStr, sizeof(clockStr), "%Y-%m-%d %H:%M:%S", localtime(&nowEpoch));
  LOG_RAW("Uptime %s (d-hh:mm:ss), clock %s %s (%s)\n", upTime, clockStr, timezone, timeSynchronized ? "NTP synced" : "not NTP synced");
  dnsStats(); // DNS counters
#endif
  logLine();
  printPartitionTable();
  logLine();
  printGpioInfo();
  logLine();
  runTaskStats(true);
  logLine();
  //gpio_dump_io_configuration(stdout, SOC_GPIO_VALID_GPIO_MASK);
}

void showHWM(const char* msg) {
  uint32_t freeStack = (uint32_t)uxTaskGetStackHighWaterMark(NULL);
  LOG_DBG("%s: stack for task %s has min %lu bytes",  msg, pcTaskGetName(NULL), freeStack);
  delay(250);
}



/* ===== prefs.cpp ===== */
#define variable prefs_variable
#define value prefs_value
#line 1 "prefs.cpp"

/* 
  Management and storage of application configuration state.
  Configuration file stored on flash or SD, except passwords which are stored in NVS
   
  Workflow:
  loadConfig:
    file -> loadConfigVect+loadKeyVal -> vector -> getNextKeyVal+updatestatus+updateAppStatus -> vars 
                                                   retrieveConfigVal (as required)
  statusHandler:
    vector -> buildJsonString+buildAppJsonString -> browser 
  controlHandler: 
    browser -> updateStatus+updateAppStatus -> updateConfigVect -> vector -> saveConfigVect -> file 
                                            -> vars
                                            
  config field types:
  - A : Action button
  - B : Radio Buttons B:lab1:lab2:etc
  - C : Checkbox (as slider)
  - D : Display only text
  - L : Binary string input
  - N : Number
  - R : Range (as slider) R:min:max:step
  - S : Select options S:lab1:lab2:etc
  - T : Editable Text
  - X : Text input field not updated by app

  s60sc 2022, 2024, 2026
  with contributions from PoloB12
*/
using Entry = std::vector<std::string>;
static std::vector<Entry> configs;
static Preferences prefs; 
static char appId[16];
static char variable[FILE_NAME_LEN] = {0};
static char value[IN_FILE_NAME_LEN] = {0};
time_t currEpoch = 0;

// the configs vector is shared by httpd (status JSON, saves), statusCheckTask
// (download progress) and the ping task (extIP); sorting or a string reallocation during a read
// could crash. Recursive because buildJsonString() -> updateAppStatus() -> updateConfigVect().
static SemaphoreHandle_t cfgMutex() {
  static SemaphoreHandle_t m = xSemaphoreCreateRecursiveMutex();
  return m;
}
struct CfgLock {
  CfgLock() { xSemaphoreTakeRecursive(cfgMutex(), portMAX_DELAY); }
  ~CfgLock() { xSemaphoreGiveRecursive(cfgMutex()); }
};

static inline bool isPassKey(const std::string& k) {
  return k.length() >= 5 && k.compare(k.length() - 5, 5, "_Pass") == 0;
}

/********************* generic Config functions ****************************/

static bool getNextKeyVal() {
  // return next key and value from configs on each call in key order
  static int row = 0;
  if (row++ < configs.size()) {
    strncpy(variable, configs[row - 1][0].c_str(), sizeof(variable) - 1);
    strncpy(value, configs[row - 1][1].c_str(), sizeof(value) - 1); 
    return true;
  }
  // end of vector reached, reset
  row = 0;
  return false;
}

void showConfigVect() {
  for (const std::vector<std::string>& innerVector : configs) {
    // Print each element of the inner vector
    for (const std::string& element : innerVector) {
      LOG_RAW("%s,", element.c_str()); 
      delay(10);
    }
    logLine(); // Add a newline after each inner vector
  }
}

void reloadConfigs() {
  while (getNextKeyVal()) updateStatus(variable, value, false);
#if INCLUDE_MQTT
  if (mqtt_active) {
    buildJsonString(1);
    mqttPublishPath("status", jsonBuff);
  }
#endif
}

static int getKeyPos(const std::string& thisKey) {
  // get location of given key to retrieve other elements
  if (configs.empty()) return -1;
  auto lower = std::lower_bound(configs.begin(), configs.end(), thisKey, [](
    const std::vector<std::string> &a, const std::string &b) { 
    return a[0] < b;}
  );
  int keyPos = std::distance(configs.begin(), lower); 
  if (keyPos < configs.size() && thisKey == configs[keyPos][0]) return keyPos;
//  else LOG_VRB("Key %s not found", thisKey.c_str()); 
  return -1; // not found
}

bool updateConfigVect(const char* variable, const char* value) {
  CfgLock lock;
  std::string thisKey(variable);
  std::string thisVal(value);
  // passwords live only in NVS and their variables; the vector (served by /status)
  // holds asterisks of the same length - the Wi-Fi password used to be in the /status response
  if (isPassKey(thisKey)) thisVal.assign(thisVal.length(), '*');
  int keyPos = getKeyPos(thisKey);
  if (keyPos >= 0) {
    // update value unless read only, eg button
    if (configs[keyPos][3] != "A") {
      if (psramFound()) heap_caps_malloc_extmem_enable(MIN_RAM); 
      configs[keyPos][1] = thisVal;
      if (psramFound()) heap_caps_malloc_extmem_enable(MAX_RAM);
    }
    return true;
  }
  return false; 
}

bool retrieveConfigVal(const char* variable, char* value) {
  CfgLock lock;
  std::string thisKey(variable);
  int keyPos = getKeyPos(thisKey);
  if (keyPos >= 0) {
    strcpy(value, configs[keyPos][1].c_str()); 
    return true;  
  } else {
    value[0] = 0; // empty string
    LOG_WRN("Key %s not set", variable);
  }
  return false; 
}

static bool loadVectItem(std::string_view keyValGrpLabel) {
  // Return early if input is empty to avoid unnecessary processing.
  if (keyValGrpLabel.empty()) {
    return false;
  }

  constexpr size_t tokens = 5;
  std::array<std::string_view, tokens> views;
  
  size_t start = 0;
  size_t count = 0;
  
  // Parse tokens manually to avoid std::istringstream heap allocation overhead.
  for (size_t i = 0; i < keyValGrpLabel.length() && count < tokens; ++i) {
    if (keyValGrpLabel[i] == DELIM) {
      views[count++] = keyValGrpLabel.substr(start, i - start);
      start = i + 1;
    }
  }
  
  // Capture the final token (handles cases with fewer than 'tokens' delimiters).
  if (count < tokens) {
    views[count++] = keyValGrpLabel.substr(start);
  }

  // Validate that exactly the expected number of tokens were found.
  if (count != tokens) {
    LOG_ERR("Unable to parse config line, len %u", static_cast<unsigned int>(keyValGrpLabel.length()));
    return false;
  }

  // Materialize views into owned strings for modification and storage.
  std::string t0(views[0]);
  std::string t1(views[1]);
  std::string t2(views[2]);
  std::string t3(views[3]);
  std::string t4(views[4]);

  // Remove spaces from the value token if not allowed.
  if (!ALLOW_SPACES) {
    t1.erase(std::remove(t1.begin(), t1.end(), ' '), t1.end());
  }

  // Safely remove trailing carriage return from the label token.
  if (!t4.empty() && t4.back() == '\r') {
    t4.pop_back();
  }

  // Enforce maximum capacity limit before insertion to prevent heap exhaustion.
  if (configs.size() >= MAX_CONFIGS) {
    LOG_ERR("Config file entries: %u exceed max: %u", 
            static_cast<unsigned int>(configs.size() + 1), 
            static_cast<unsigned int>(MAX_CONFIGS));
    return false;
  }

  // Use move semantics to transfer ownership and avoid redundant string copies.
  configs.push_back({std::move(t0), std::move(t1), std::move(t2), std::move(t3), std::move(t4)});
  return true;
}

static void saveConfigVect();

static Entry splitRange(const char *b, const char *e) {
  Entry fields;
  const char *start = b;
  for (const char *p = b; p < e; ++p) {
    if (*p == DELIM) {
      fields.emplace_back(start, p);
      start = p + 1;
    }
  }
  fields.emplace_back(start, e);
  return fields;
}

static void stripWhitespace(std::string &s) {
  s.erase(std::remove_if(s.begin(), s.end(), [](unsigned char c) { return std::isspace(c); }), s.end());
}


static void mergeDefaultConfigs() {
  // compare entries that exist in built-in appConfig with configs vector containing configs.txt
  // update entries that already exist, add any new entries, delete any obsolete entries
  CfgLock lock;
  if (psramFound()) heap_caps_malloc_extmem_enable(MIN_RAM);

  // track obsolote entries for deletion
  std::unordered_map<std::string, size_t> index;
  index.reserve(configs.size());
  for (size_t i = 0; i < configs.size(); ++i) index[configs[i][0]] = i;
  std::vector<bool> seen(configs.size(), false);

  const char *p = appConfig;
  while (*p) {
    // read each line of appConfig in turn
    const char *lineEnd = p;
    while (*lineEnd && *lineEnd != '\n') ++lineEnd;
    const char *b = p;
    const char *e = lineEnd;
    while (b < e && std::isspace((unsigned char)*b)) ++b;
    while (e > b && std::isspace((unsigned char)*(e - 1))) --e;
    if (b < e) {
      // valid appConfig line
      Entry fields = splitRange(b, e);
      if (fields.size() >= 2) {
        auto it = index.find(fields[0]);
        if (it != index.end()) {
          // Existing key: overwrite all fields except the existing value
          Entry &old = configs[it->second];
          if (old.size() > 1 && !old[1].empty()) fields[1] = std::move(old[1]); // retain old value if present
          else if (!ALLOW_SPACES) stripWhitespace(fields[1]); // use new value if no old value defined
          old = std::move(fields);
          seen[it->second] = true;
        } else {
          // New key - add
          if (!ALLOW_SPACES) stripWhitespace(fields[1]);
          std::string key = fields[0];            // copy before the move
          configs.push_back(std::move(fields));
          seen.push_back(true);
          index.emplace(std::move(key), configs.size() - 1);
        }
      }
    }
    p = *lineEnd ? lineEnd + 1 : lineEnd;
  }

  // delete obsolete entries
  size_t out = 0;
  for (size_t i = 0; i < configs.size(); ++i) {
    if (seen[i]) {
      if (out != i) configs[out] = std::move(configs[i]);
      ++out;
    }
  }
  configs.resize(out);
  configs.shrink_to_fit();

  // sort and save updated vector to configs file
  std::sort(configs.begin(), configs.end(), [] (
    const std::vector<std::string> &a, const std::vector<std::string> &b) {
    return a[0] < b[0];}
  );
  if (psramFound()) heap_caps_malloc_extmem_enable(MAX_RAM);
  saveConfigVect();
}

static void saveConfigVect() {
  CfgLock lock;
  File file = STORAGE.open(CONFIG_FILE_PATH, FILE_WRITE);
  char configLine[FILE_NAME_LEN + 101];
  int cfgCnt = 0;
  if (!file) LOG_WRN("Failed to save to configs file");
  else {
    sort(configs.begin(), configs.end());
    configs.erase(unique(configs.begin(), configs.end()), configs.end()); // remove any dups
    for (const auto& row: configs) {
      // recreate config file with updated content
      if ((row[0].length() >= 5 && row[0].compare(row[0].length() - 5, 5, "_Pass") == 0))
        // replace passwords with asterisks
        snprintf(configLine, FILE_NAME_LEN + 100, "%s%c%.*s%c%s%c%s%c%s\n", row[0].c_str(), DELIM, (int)row[1].length(), FILLSTAR, DELIM, row[2].c_str(), DELIM, row[3].c_str(), DELIM, row[4].c_str());
      else snprintf(configLine, FILE_NAME_LEN + 100, "%s%c%s%c%s%c%s%c%s\n", row[0].c_str(), DELIM, row[1].c_str(), DELIM, row[2].c_str(), DELIM, row[3].c_str(), DELIM, row[4].c_str());
      file.write((uint8_t*)configLine, strlen(configLine));
      cfgCnt++;
    }
    LOG_ALT("Config file saved %d entries", cfgCnt);
  }
  file.close();
}

static bool loadConfigVect() {
  // force config vector into psram if available
  if (psramFound()) heap_caps_malloc_extmem_enable(MIN_RAM); 
  configs.reserve(MAX_CONFIGS);
  // extract each config line from file
  File file = STORAGE.open(CONFIG_FILE_PATH, FILE_READ);
  bool res = true;
  while (file.available()) {
    String configLineStr = file.readStringUntil('\n');
    if (configLineStr.length()) res = loadVectItem(configLineStr.c_str());
    if (!res) break;
  } 
  // sort vector by key (element 0 in row)
  std::sort(configs.begin(), configs.end(), [] (
    const std::vector<std::string> &a, const std::vector<std::string> &b) {
    return a[0] < b[0];}
  );
  // return malloc to default 
  if (psramFound()) heap_caps_malloc_extmem_enable(MAX_RAM);
  file.close();
  return true;
}

static bool savePrefs(bool retain = true) {
  // use preferences for passwords
  if (!prefs.begin(APP_NAME, false)) {  
    LOG_WRN("Failed to save preferences");
    return false;
  }
  if (!retain) { 
    prefs.clear(); 
    LOG_INF("Cleared preferences");
    return true;
  }
  prefs.putString("ST_SSID", ST_SSID);
  prefs.putString("ST_Pass", ST_Pass);
  prefs.putString("AP_Pass", AP_Pass); 
  prefs.putString("Auth_Pass", Auth_Pass); 
#if INCLUDE_FTP_HFS
  prefs.putString("FS_Pass", FS_Pass);
#endif
#if INCLUDE_SMTP
  prefs.putString("SMTP_Pass", SMTP_Pass);
#endif
#if INCLUDE_MQTT
  prefs.putString("mqtt_user_Pass", mqtt_user_Pass);
#endif
#if INCLUDE_RTSP
  prefs.putString("RTSP_Pass", RTSP_Pass);
#endif
  prefs.end();
  LOG_INF("Saved preferences");
  return true;
}

static bool loadPrefs() {
  // use preferences for passwords
  if (!prefs.begin(APP_NAME, false)) {  
    savePrefs(); // if prefs do not yet exist
    return false;
  }
  if (!strlen(ST_SSID)) {
     // first call only after instal
    prefs.getString("ST_SSID", ST_SSID, MAX_PWD_LEN); // max 15 chars
    updateConfigVect("ST_SSID", ST_SSID);
  } 

  prefs.getString("ST_Pass", ST_Pass, MAX_PWD_LEN);
  updateConfigVect("ST_Pass", ST_Pass); // stored masked (see updateConfigVect)
  prefs.getString("AP_Pass", AP_Pass, MAX_PWD_LEN);
  prefs.getString("Auth_Pass", Auth_Pass, MAX_PWD_LEN); 
#if INCLUDE_FTP_HFS
  prefs.getString("FS_Pass", FS_Pass, MAX_PWD_LEN);
#endif
#if INCLUDE_SMTP
  prefs.getString("SMTP_Pass", SMTP_Pass, MAX_PWD_LEN);
#endif
#if INCLUDE_MQTT
  prefs.getString("mqtt_user_Pass", mqtt_user_Pass, MAX_PWD_LEN);
#endif
#if INCLUDE_RTSP
  prefs.getString("RTSP_Pass", RTSP_Pass, MAX_PWD_LEN);
#endif
  prefs.end();
  return true;
}

// Add compile-time MurmurHash3 function for safe string switching.
static constexpr uint32_t murmur3_scramble(uint32_t k) {
    k *= 0xcc9e2d51u;
    k = (k << 15u) | (k >> 17u);
    k *= 0x1b873593u;
    return k;
}

static constexpr uint32_t murmur3_32(const char* str) {
    uint32_t h = 0x9747b28cu; // Standard seed
    uint32_t k = 0u;
    uint32_t len = 0u;
    
    // Calculate string length at compile time.
    while (str[len] != '\0') {
        len++;
    }

    uint32_t i = 0u;
    // Process 4-byte blocks.
    for (; i + 4u <= len; i += 4u) {
        k = (uint32_t)str[i] | ((uint32_t)str[i + 1u] << 8u) | 
            ((uint32_t)str[i + 2u] << 16u) | ((uint32_t)str[i + 3u] << 24u);
        h ^= murmur3_scramble(k);
        h = (h << 13u) | (h >> 19u);
        h = h * 5u + 0xe6546b64u;
    }

    // Process remaining bytes.
    k = 0u;
    uint32_t rem = len & 3u;
    if (rem >= 3u) k ^= (uint32_t)str[i + 2u] << 16u;
    if (rem >= 2u) k ^= (uint32_t)str[i + 1u] << 8u;
    if (rem >= 1u) {
        k ^= (uint32_t)str[i];
        k = murmur3_scramble(k);
        h ^= k;
    }

    // Mix final hash value.
    h ^= len;
    h ^= h >> 16u;
    h *= 0x85ebca6bu;
    h ^= h >> 13u;
    h *= 0xc2b2ae35u;
    h ^= h >> 16u;

    return h;
}

void updateStatus(const char* variable, const char* _value, bool fromUser) {
  // called from controlHandler() to update app status from changes made on browser
  // or from loadConfig() to update app status from stored preferences
  
  // Defensive programming: prevent null pointer dereference
  if (variable == nullptr || _value == nullptr) {
    return;
  }

  bool res = true;
  char value[IN_FILE_NAME_LEN];
  strncpy(value, _value, sizeof(value));
  value[sizeof(value) - 1] = '\0'; // DEFECT FIX: Ensure null-termination

#if INCLUDE_MQTT
  if (mqtt_active) {
    // +2 for '=' and null terminator, preventing potential silent truncation
    char buff[(IN_FILE_NAME_LEN * 2) + 2];
    snprintf(buff, sizeof(buff), "%s=%s", variable, value);
    mqttPublishPath("state", buff);
  }
#endif

  int intVal = 0;
  const char* start = value;
  
  // Use std::from_chars for safe, locale-independent string-to-int conversion.
  // It stops at the first invalid character or the end of the buffer.
  std::from_chars(start, start + strlen(start), intVal);

  // Runtime hash of the variable name determines the action.
  // The constexpr murmur3_32 function guarantees compile-time evaluation of these case labels.
  switch (murmur3_32(variable)) {
    case murmur3_32("hostName"):
      strncpy(hostName, value, MAX_HOST_LEN - 1);
      hostName[MAX_HOST_LEN - 1] = '\0';
      break;
    case murmur3_32("ST_SSID"):
      strncpy(ST_SSID, value, MAX_HOST_LEN - 1);
      ST_SSID[MAX_HOST_LEN - 1] = '\0';
      break;
    case murmur3_32("ST_Pass"):
      if (value[0] != '*') {
        strncpy(ST_Pass, value, MAX_PWD_LEN - 1);
        ST_Pass[MAX_PWD_LEN - 1] = '\0';
      }
      break;
    case murmur3_32("ST_ip"):
      strncpy(ST_ip, value, MAX_IP_LEN - 1);
      ST_ip[MAX_IP_LEN - 1] = '\0';
      break;
    case murmur3_32("ST_gw"):
      strncpy(ST_gw, value, MAX_IP_LEN - 1);
      ST_gw[MAX_IP_LEN - 1] = '\0';
      break;
    case murmur3_32("ST_sn"):
      strncpy(ST_sn, value, MAX_IP_LEN - 1);
      ST_sn[MAX_IP_LEN - 1] = '\0';
      break;
    case murmur3_32("ST_ns1"):
      strncpy(ST_ns1, value, MAX_IP_LEN - 1);
      ST_ns1[MAX_IP_LEN - 1] = '\0';
      break;
    case murmur3_32("ST_ns2"):
      strncpy(ST_ns2, value, MAX_IP_LEN - 1);
      ST_ns2[MAX_IP_LEN - 1] = '\0';
      break;
    case murmur3_32("Auth_Name"):
      strncpy(Auth_Name, value, MAX_HOST_LEN - 1);
      Auth_Name[MAX_HOST_LEN - 1] = '\0';
      updateAuthCache(); // Immediately update the cached credentials
      break;
    case murmur3_32("Auth_Pass"):
      if (value[0] != '*') {
        strncpy(Auth_Pass, value, MAX_PWD_LEN - 1);
        Auth_Pass[MAX_PWD_LEN - 1] = '\0';
        updateAuthCache(); // Immediately update the cached credentials
      }
      break;
    case murmur3_32("AP_ip"):
      strncpy(AP_ip, value, MAX_IP_LEN - 1);
      AP_ip[MAX_IP_LEN - 1] = '\0';
      break;
    case murmur3_32("AP_gw"):
      strncpy(AP_gw, value, MAX_IP_LEN - 1);
      AP_gw[MAX_IP_LEN - 1] = '\0';
      break;
    case murmur3_32("AP_sn"):
      strncpy(AP_sn, value, MAX_IP_LEN - 1);
      AP_sn[MAX_IP_LEN - 1] = '\0';
      break;
    case murmur3_32("AP_SSID"):
      strncpy(AP_SSID, value, MAX_HOST_LEN - 1);
      AP_SSID[MAX_HOST_LEN - 1] = '\0';
      break;
    case murmur3_32("AP_Pass"):
      if (value[0] != '*') {
        strncpy(AP_Pass, value, MAX_PWD_LEN - 1);
        AP_Pass[MAX_PWD_LEN - 1] = '\0';
      }
      break;
    case murmur3_32("allowAP"):
      allowAP = (intVal != 0);
      break;
    case murmur3_32("useHttps"):
      useHttps = (intVal != 0);
      break;
    case murmur3_32("useSecure"):
      useSecure = (intVal != 0);
      break;
    case murmur3_32("doGetExtIP"):
      doGetExtIP = (intVal != 0);
      break;
    case murmur3_32("netMode"):
      netMode = 0;
      strlcpy(value, "0", sizeof(value));
      break;
    case murmur3_32("ethCS"):
      ethCS = intVal;
      break;
    case murmur3_32("ethInt"):
      ethInt = intVal;
      break;
    case murmur3_32("ethRst"):
      ethRst = intVal;
      break;
    case murmur3_32("ethSclk"):
      ethSclk = intVal;
      break;
    case murmur3_32("ethMiso"):
      ethMiso = intVal;
      break;
    case murmur3_32("ethMosi"):
      ethMosi = intVal;
      break;
    case murmur3_32("extIP"):
      strncpy(extIP, value, MAX_IP_LEN - 1);
      extIP[MAX_IP_LEN - 1] = '\0';
      break;

#if INCLUDE_TGRAM
    case murmur3_32("tgramUse"):
      tgramUse = (intVal != 0);
      if (tgramUse) {
#if INCLUDE_SMTP
        smtpUse = false;
#endif
        updateConfigVect("smtpUse", "0");
      }
      break;
    case murmur3_32("tgramToken"):
      strncpy(tgramToken, value, MAX_PWD_LEN - 1);
      tgramToken[MAX_PWD_LEN - 1] = '\0';
      break;
    case murmur3_32("tgramChatId"):
      strncpy(tgramChatId, value, MAX_IP_LEN - 1);
      tgramChatId[MAX_IP_LEN - 1] = '\0';
      break;
#endif

#if INCLUDE_FTP_HFS
    case murmur3_32("fsServer"):
      strncpy(fsServer, value, MAX_HOST_LEN - 1);
      fsServer[MAX_HOST_LEN - 1] = '\0';
      break;
    case murmur3_32("fsPort"):
      fsPort = intVal;
      break;
    case murmur3_32("ftpUser"):
      strncpy(ftpUser, value, MAX_HOST_LEN - 1);
      ftpUser[MAX_HOST_LEN - 1] = '\0';
      break;
    case murmur3_32("FS_Pass"):
      if (value[0] != '*') {
        strncpy(FS_Pass, value, MAX_PWD_LEN - 1);
        FS_Pass[MAX_PWD_LEN - 1] = '\0';
      }
      break;
    case murmur3_32("fsWd"):
      strncpy(fsWd, value, FILE_NAME_LEN - 1);
      fsWd[FILE_NAME_LEN - 1] = '\0';
      break;
    case murmur3_32("fsUse"):
      fsUse = (intVal != 0);
      break;
    case murmur3_32("autoUpload"):
      autoUpload = (intVal != 0);
      break;
    case murmur3_32("deleteAfter"):
      deleteAfter = (intVal != 0);
      break;
    case murmur3_32("useFtps"):
      useFtps = (intVal != 0);
      break;
#endif

#if INCLUDE_SMTP
    case murmur3_32("smtpUse"):
      smtpUse = (intVal != 0);
      if (smtpUse) {
#if INCLUDE_TGRAM
        tgramUse = false;
#endif
        updateConfigVect("tgramUse", "0");
      }
      break;
    case murmur3_32("smtp_login"):
      strncpy(smtp_login, value, MAX_HOST_LEN - 1);
      smtp_login[MAX_HOST_LEN - 1] = '\0';
      break;
    case murmur3_32("smtp_server"):
      strncpy(smtp_server, value, MAX_HOST_LEN - 1);
      smtp_server[MAX_HOST_LEN - 1] = '\0';
      break;
    case murmur3_32("smtp_email"):
      strncpy(smtp_email, value, MAX_HOST_LEN - 1);
      smtp_email[MAX_HOST_LEN - 1] = '\0';
      break;
    case murmur3_32("SMTP_Pass"):
      if (value[0] != '*') {
        strncpy(SMTP_Pass, value, MAX_PWD_LEN - 1);
        SMTP_Pass[MAX_PWD_LEN - 1] = '\0';
      }
      break;
    case murmur3_32("smtp_port"):
      smtp_port = intVal;
      break;
    case murmur3_32("smtpMaxEmails"):
      alertMax = intVal;
      break;
#endif

#if INCLUDE_MQTT
    case murmur3_32("mqtt_active"):
      mqtt_active = (intVal != 0);
      if (!mqtt_active) {
        stopMqttClient();
      }
      break;
    case murmur3_32("mqtt_broker"):
      strncpy(mqtt_broker, value, MAX_HOST_LEN - 1);
      mqtt_broker[MAX_HOST_LEN - 1] = '\0';
      break;
    case murmur3_32("mqtt_port"):
      // DEFECT MITIGATION: Original code lacked guaranteed null-termination.
      strncpy(mqtt_port, value, 5);
      mqtt_port[4] = '\0'; 
      break;
    case murmur3_32("mqtt_user"):
      strncpy(mqtt_user, value, MAX_HOST_LEN - 1);
      mqtt_user[MAX_HOST_LEN - 1] = '\0';
      break;
    case murmur3_32("mqtt_user_Pass"):
      if (value[0] != '*') {
        strncpy(mqtt_user_Pass, value, MAX_PWD_LEN - 1);
        mqtt_user_Pass[MAX_PWD_LEN - 1] = '\0';
      }
      break;
    case murmur3_32("mqtt_topic_prefix"):
      strncpy(mqtt_topic_prefix, value, (FILE_NAME_LEN / 2) - 1);
      mqtt_topic_prefix[(FILE_NAME_LEN / 2) - 1] = '\0';
      break;
#endif

#if INCLUDE_RTSP
    case murmur3_32("RTSP_Name"):
      strncpy(RTSP_Name, value, MAX_HOST_LEN - 1);
      RTSP_Name[MAX_HOST_LEN - 1] = '\0';
      break;
    case murmur3_32("RTSP_Pass"):
      if (value[0] != '*') {
        strncpy(RTSP_Pass, value, MAX_PWD_LEN - 1);
        RTSP_Pass[MAX_PWD_LEN - 1] = '\0';
      }
      break;
    case murmur3_32("rtsp00Video"):
      rtspVideo = streamVid = (intVal != 0);
      break;
    case murmur3_32("rtsp01Audio"):
      rtspAudio = streamAud = (intVal != 0);
      break;
    case murmur3_32("rtsp02Subtitles"):
      rtspSubtitles = streamSrt = (intVal != 0);
      break;
    case murmur3_32("rtsp03Port"):
      rtspPort = intVal;
      break;
    case murmur3_32("rtsp04VideoPort"):
      rtpVideoPort = intVal;
      break;
    case murmur3_32("rtsp05AudioPort"):
      rtpAudioPort = intVal;
      break;
    case murmur3_32("rtsp06SubtitlesPort"):
      rtpSubtitlesPort = intVal;
      break;
    case murmur3_32("rtsp07Ip"):
      strncpy(RTP_ip, value, MAX_IP_LEN - 1);
      RTP_ip[MAX_IP_LEN - 1] = '\0';
      break;
    case murmur3_32("rtsp08MaxC"):
      rtspMaxClients = intVal;
      break;
    case murmur3_32("rtsp09TTL"):
      rtpTTL = intVal;
      break;
#endif

    // Other settings
    case murmur3_32("clockUTC"):
      syncToBrowser((uint32_t)intVal);
      break;
    case murmur3_32("timezone"):
      // Older installs used GMT0 as the untouched default; use Bangladesh time there.
      if (!strcmp(value, "GMT0")) strlcpy(value, "UTC-6", sizeof(value));
      strlcpy(timezone, value, FILE_NAME_LEN);
      setenv("TZ", timezone, 1);
      tzset();
      break;
    case murmur3_32("ntpServer"):
      strlcpy(ntpServer, value, MAX_HOST_LEN);
      break;
    case murmur3_32("alarmHour"):
      alarmHour = (uint8_t)intVal;
      break;
    case murmur3_32("sdMinCardFreeSpace"):
      sdMinCardFreeSpace = intVal;
      break;
    case murmur3_32("sdFreeSpaceMode"):
      sdFreeSpaceMode = intVal;
      break;
    case murmur3_32("responseTimeoutSecs"):
      responseTimeoutSecs = intVal;
      break;
    case murmur3_32("wifiTimeoutSecs"):
      wifiTimeoutSecs = intVal;
      break;
    case murmur3_32("wifiPower"):
      wifiPower = (bool)intVal;
      break;
    case murmur3_32("usePing"):
      usePing = (intVal != 0);
      break;
    case murmur3_32("dbgVerbose"):
      dbgVerbose = (intVal != 0);
      Serial.setDebugOutput(dbgVerbose);
      break;
    case murmur3_32("logType"):
      logType = intVal;
      remote_log_init();
      break;
    case murmur3_32("sdLog"):
      sdLog = (intVal != 0);
      remote_log_init();
      break;
    case murmur3_32("refreshVal"):
      refreshVal = intVal;
      break;
    case murmur3_32("formatIfMountFailed"):
      formatIfMountFailed = (intVal != 0);
      break;
    case murmur3_32("resetLog"):
      reset_log();
      break;
    case murmur3_32("clear"):
      savePrefs(false); // /control?clear=1
      break;
    case murmur3_32("deldata"):
      if (intVal != 0) {
        deleteFolderOrFile(DATA_DIR); // entire folder
      } else {
        // manually specified file, eg control?deldata=favicon.ico
        char delFile[FILE_NAME_LEN];
        int dlen = snprintf(delFile, FILE_NAME_LEN, "%s/%s", DATA_DIR, value);
        // DEFECT FIX: snprintf returns length excluding null terminator. 
        // If dlen >= FILE_NAME_LEN, the string was truncated and lacks null-termination.
        if (dlen >= FILE_NAME_LEN) {
          LOG_WRN("File name %s too long", value);
        } else {
          deleteFolderOrFile(delFile);
        }
      }
      // Preserved original behavior: restart occurs regardless of truncation warning
      doRestart("user requested restart after data deletion");
      break;
    case murmur3_32("showsys"):
      showSys();
      break;
    case murmur3_32("save"):
      if (intVal != 0) {
        savePrefs();
      }
      saveConfigVect();
      break;

    default:
      res = updateAppStatus(variable, value, fromUser);
      if (!res) {
        if (fromUser) {
          updateConfigVect(variable, value); // in case value previously set in different compilation state
          LOG_WRN("Unable to use %s as required cpp file not included", variable);
        } else {
          LOG_VRB("Unrecognised config: %s", variable);
        }
      }
      break;
  }

  if (res) {
    updateConfigVect(variable, value);
  }
}

// JSON is built with bounds and escaping. Unbounded sprintf of ~60 user supplied
// values (and quotes inside them) could overrun the 4 KB buffer or produce invalid JSON.
static char* jsonEsc(char* p, char* end, const char* s) {
  while (*s && p < end - 6) {
    unsigned char c = (unsigned char)*s++;
    if (c == '"' || c == '\\') { *p++ = '\\'; *p++ = (char)c; }
    else if (c < 0x20) p += snprintf(p, end - p, "\\u%04x", c);
    else *p++ = (char)c;
  }
  return p;
}

static char* jsonFmt(char* p, char* end, const char* fmt, ...) {
  if (p >= end) return end;
  va_list ap;
  va_start(ap, fmt);
  int n = vsnprintf(p, end - p, fmt, ap);
  va_end(ap);
  if (n < 0) return p;
  return (n >= end - p) ? end : p + n;
}

static char* jsonPair(char* p, char* end, const char* key, const char* val) {
  p = jsonFmt(p, end, "\"%s\":\"", key);
  p = jsonEsc(p, end, val);
  return jsonFmt(p, end, "\",");
}

static int sampleCpuUsagePercent() {
#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 1, 0) && CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS
  static TaskStatus_t* taskStats = NULL;
  static UBaseType_t taskCapacity = 0;
  static configRUN_TIME_COUNTER_TYPE previousTotalRuntime = 0;
  static configRUN_TIME_COUNTER_TYPE previousIdleRuntime[CONFIG_FREERTOS_NUMBER_OF_CORES] = {};
  static uint32_t lastSampleMs = 0;
  static bool havePreviousSample = false;
  static bool allocationWarningLogged = false;
  static int lastCpuUsage = -1;

  uint32_t now = millis();
  if (lastSampleMs && (uint32_t)(now - lastSampleMs) < 5000) return lastCpuUsage;

  UBaseType_t needed = uxTaskGetNumberOfTasks() + 8;
  if (needed > taskCapacity) {
    TaskStatus_t* resized = (TaskStatus_t*)realloc(taskStats, sizeof(TaskStatus_t) * needed);
    if (!resized) {
      if (!allocationWarningLogged) {
        LOG_WRN("CPU monitor could not allocate task statistics");
        allocationWarningLogged = true;
      }
      return -1;
    }
    taskStats = resized;
    taskCapacity = needed;
  }

  configRUN_TIME_COUNTER_TYPE totalRuntime = 0;
  UBaseType_t taskCount = uxTaskGetSystemState(taskStats, taskCapacity, &totalRuntime);
  if (!taskCount) return -1;

  configRUN_TIME_COUNTER_TYPE idleRuntime[CONFIG_FREERTOS_NUMBER_OF_CORES] = {};
  bool idleFound[CONFIG_FREERTOS_NUMBER_OF_CORES] = {};
  for (UBaseType_t i = 0; i < taskCount; i++) {
    if (!taskStats[i].pcTaskName || strncmp(taskStats[i].pcTaskName, "IDLE", 4)) continue;
    BaseType_t core = taskStats[i].xCoreID;
    if (core >= 0 && core < CONFIG_FREERTOS_NUMBER_OF_CORES) {
      idleRuntime[core] = taskStats[i].ulRunTimeCounter;
      idleFound[core] = true;
    }
  }

  for (int core = 0; core < CONFIG_FREERTOS_NUMBER_OF_CORES; core++)
    if (!idleFound[core]) return -1;

  if (!havePreviousSample) {
    previousTotalRuntime = totalRuntime;
    memcpy(previousIdleRuntime, idleRuntime, sizeof(previousIdleRuntime));
    havePreviousSample = true;
    lastSampleMs = now;
    return -1;
  }

  uint64_t totalDelta = (uint64_t)(totalRuntime - previousTotalRuntime);
  uint64_t idleDelta = 0;
  for (int core = 0; core < CONFIG_FREERTOS_NUMBER_OF_CORES; core++)
    idleDelta += (uint64_t)(idleRuntime[core] - previousIdleRuntime[core]);

  previousTotalRuntime = totalRuntime;
  memcpy(previousIdleRuntime, idleRuntime, sizeof(previousIdleRuntime));
  lastSampleMs = now;
  if (!totalDelta) return -1;

  uint64_t totalCapacity = totalDelta * CONFIG_FREERTOS_NUMBER_OF_CORES;
  lastCpuUsage = idleDelta >= totalCapacity
    ? 0
    : (int)(((totalCapacity - idleDelta) * 100 + totalCapacity / 2) / totalCapacity);
  return lastCpuUsage;
#else
  return -1;
#endif
}

void buildJsonString(uint8_t filter) {
  // called from statusHandler() to build json string with current status to return to browser
  CfgLock lock;
  char* p = jsonBuff;
  char* end = jsonBuff + JSON_BUFF_LEN - 2; // room for closing '}' and terminator
  *p++ = '{';
  if (filter < 2) {
    // build json string for main page refresh
    p = buildAppJsonString((bool)filter);
    p = jsonFmt(p, end, "\"cfgGroup\":\"-1\",");
    // generic footer
    currEpoch = getEpoch();
    p = jsonFmt(p, end, "\"clockUTC\":\"%lu\",", (uint32_t)currEpoch);
    char timeBuff[32];
    strftime(timeBuff, sizeof(timeBuff), "%Y-%m-%d %H:%M:%S", localtime(&currEpoch));
    p = jsonFmt(p, end, "\"clock\":\"%s\",", timeBuff);
    formatElapsedTime(timeBuff, millis()); // rolls over after 49.7 days due to max uint32
    p = jsonFmt(p, end, "\"up_time\":\"%s\",", timeBuff);
    uint32_t heapTotal = heap_caps_get_total_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    uint32_t heapFree = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    uint32_t psramTotal = ESP.getPsramSize();
    uint32_t psramFree = ESP.getFreePsram();
    uint64_t storageTotal = thisFS == TBD ? 0 : STORAGE.totalBytes();
    uint64_t storageUsed = storageTotal ? STORAGE.usedBytes() : 0;
    p = jsonFmt(p, end, "\"free_heap\":\"%s\",", fmtSize(ESP.getFreeHeap()));
    p = jsonFmt(p, end,
      "\"cpu_usage_pct\":%d,\"heap_total_bytes\":%lu,\"heap_free_bytes\":%lu,"
      "\"psram_total_bytes\":%lu,\"psram_free_bytes\":%lu,"
      "\"storage_total_bytes\":%llu,\"storage_used_bytes\":%llu,",
      sampleCpuUsagePercent(),
      (unsigned long)heapTotal, (unsigned long)heapFree,
      (unsigned long)psramTotal, (unsigned long)psramFree,
      (unsigned long long)storageTotal, (unsigned long long)storageUsed);
    p = jsonFmt(p, end, "\"wifi_rssi\":\"%i dBm\",", netRSSI() );
    if (!filter) {
      // populate first part of json string from config vect
      for (const auto& row : configs)
        if (!isPassKey(row[0])) p = jsonPair(p, end, row[0].c_str(), row[1].c_str());
      p = jsonFmt(p, end, "\"logType\":\"%d\",", logType);
      // passwords stored in prefs on NVS
      p = jsonFmt(p, end, "\"ST_Pass\":\"%.*s\",", strlen(ST_Pass), FILLSTAR);
      p = jsonFmt(p, end, "\"AP_Pass\":\"%.*s\",", strlen(AP_Pass), FILLSTAR);
      p = jsonFmt(p, end, "\"Auth_Pass\":\"%.*s\",", strlen(Auth_Pass), FILLSTAR);
#if INCLUDE_FTP_HFS
      p = jsonFmt(p, end, "\"FS_Pass\":\"%.*s\",", strlen(FS_Pass), FILLSTAR);
#endif
#if INCLUDE_SMTP
      p = jsonFmt(p, end, "\"SMTP_Pass\":\"%.*s\",", strlen(SMTP_Pass), FILLSTAR);
#endif
#if INCLUDE_MQTT
      p = jsonFmt(p, end, "\"mqtt_user_Pass\":\"%.*s\",", strlen(mqtt_user_Pass), FILLSTAR);
#endif
#if INCLUDE_RTSP
      p = jsonFmt(p, end, "\"RTSP_Pass\":\"%.*s\",", strlen(RTSP_Pass), FILLSTAR);
#endif
      // session constants
      p = jsonFmt(p, end, "\"fw_version\":\"%s\",", APP_VER);
      p = jsonFmt(p, end, "\"macAddressEfuse\":\"%012llX\",", ESP.getEfuseMac() );
      p = jsonFmt(p, end, "\"macAddressWiFi\":\"%s\",", netMacAddress() );
      p = jsonFmt(p, end, "\"extIP\":\"%s\",", extIP);
      p = jsonFmt(p, end, "\"httpPort\":\"%u\",", HTTP_PORT);
      p = jsonFmt(p, end, "\"httpsPort\":\"%u\",", HTTPS_PORT);
      p = jsonFmt(p, end, "\"ip\":\"%s\",", formatIPstr());
    }
  } else {
    // build json string for requested config group
    updateAppStatus("custom", "");
    uint8_t cfgGroup = filter - 10; // filter number is length of url query string, config group number is length of string - 10
    p = jsonFmt(p, end, "\"cfgGroup\":\"%u\",", cfgGroup);
    for (const auto& row : configs) {
      if (atoi(row[2].c_str()) == cfgGroup) {
        // for each config item, list - key:value, key:label text, key:type identifier
        std::string val = isPassKey(row[0]) ? std::string(row[1].length(), '*') : row[1];
        p = jsonPair(p, end, row[0].c_str(), val.c_str());
        p = jsonFmt(p, end, "\"lab%s\":\"", row[0].c_str());
        p = jsonEsc(p, end, row[4].c_str());
        p = jsonFmt(p, end, "\",\"typ%s\":\"", row[0].c_str());
        p = jsonEsc(p, end, row[3].c_str());
        p = jsonFmt(p, end, "\",");
      }
    }
  }
  if (p >= end) LOG_ERR("jsonBuff full, status truncated");
  if (p > jsonBuff + 1 && *(p - 1) == ',') p--; // overwrite final comma
  *p++ = '}';
  *p = 0;
}

void initStatus(int cfgGroup, int delayVal) {
  // update app status for given config group
  for (const auto& row : configs) {
    if (atoi(row[2].c_str()) == cfgGroup) updateAppStatus(row[0].c_str(), row[1].c_str());
    delay(delayVal);
  }
}

static bool generatedDefaults() {
  // add generated fields not in appConfig
  File file = STORAGE.open(CONFIG_FILE_PATH, FILE_APPEND);
  if (file) {
    sprintf(hostName, "%s_%012llX", APP_NAME, ESP.getEfuseMac());
    char cfg[100];
    sprintf(cfg, "appId~%s~99~T~na\n", APP_NAME);
    file.write((uint8_t*)cfg, strlen(cfg));
    sprintf(cfg, "hostName~%s~%d~T~Device host name\n", hostName, HOSTNAME_GRP);
    file.write((uint8_t*)cfg, strlen(cfg));
    sprintf(cfg, "AP_SSID~%s~0~T~AP SSID name\n", hostName);
    file.write((uint8_t*)cfg, strlen(cfg));
    sprintf(cfg, "cfgVer~%u~99~T~na\n", CFG_VER);
    file.write((uint8_t*)cfg, strlen(cfg));
    file.close();
    return true;
  } else LOG_WRN("Failed to update file %s", CONFIG_FILE_PATH);
  return false;
}

static bool checkConfigFile() {
  // check config file exists
  File file;
  if (!STORAGE.exists(CONFIG_FILE_PATH)) {
    // create new file from default in appGlobals.cpp
    file = STORAGE.open(CONFIG_FILE_PATH, FILE_WRITE);
    if (file) {
      // apply initial defaults
      uint8_t* p = (uint8_t*)appConfig;
      int cfgLen = strlen(appConfig);
      while (cfgLen > 0) {
        int toWrite = min(512, cfgLen);
        file.write(p, toWrite);
        p += toWrite;
        cfgLen -= toWrite;
      }
      file.close();
      // add generated data
      if (generatedDefaults()) {
        LOG_INF("Created %s from local store", CONFIG_FILE_PATH);
        return true;
      } 
    }
    LOG_WRN("Failed to create file %s", CONFIG_FILE_PATH);
    return false;
  }

  // file exists, check if valid
  bool goodFile = true;
  file = STORAGE.open(CONFIG_FILE_PATH, FILE_READ);
  if (!file || !file.size()) {
    LOG_WRN("Failed to load file %s", CONFIG_FILE_PATH);
    goodFile = false;
  } else {
    // check file contents are valid
    loadConfigVect();
    delay(100);
    retrieveConfigVal("appId", appId);

    if (strcmp(appId, APP_NAME)) {
      // cleanup storage if config file for different app
      LOG_WRN("Delete invalid %s, expected %s, got %s", CONFIG_FILE_PATH, APP_NAME, appId);
      savePrefs(false);
      goodFile = false;
    }
    if (goodFile) {
      if (!retrieveConfigVal("cfgVer", appId)) {
        goodFile = false; // obsolete config file
        LOG_WRN("Delete obsolete %s", CONFIG_FILE_PATH);
      } else if (atoi(appId) != CFG_VER) {
        // outdated config file, update it
        mergeDefaultConfigs();
        saveConfigVect();
        generatedDefaults();
        LOG_INF("Updated old %s", CONFIG_FILE_PATH);
      }
    }
    configs.clear();
  }
  file.close();
  if (!goodFile) {
#ifdef IS_ADBLOCKER
    // keep the user's custom block/allow list across a config reset
    if (STORAGE.exists(CUSTOM_FILE_PATH)) STORAGE.rename(CUSTOM_FILE_PATH, CUSTOM_FILE_NAME);
#endif
    deleteFolderOrFile(DATA_DIR);
    STORAGE.mkdir(DATA_DIR);
#ifdef IS_ADBLOCKER
    if (STORAGE.exists(CUSTOM_FILE_NAME)) {
      STORAGE.rename(CUSTOM_FILE_NAME, CUSTOM_FILE_PATH);
      LOG_INF("Kept %s across config reset", CUSTOM_FILE_PATH);
    }
#endif
  }
  return goodFile;
}

bool loadConfig() {
  // called on startup
  LOG_INF("Load config");
  bool res = checkConfigFile();
  if (!res) res = checkConfigFile(); // to recreate file if deleted on first call
  if (res) {
    loadConfigVect();
    //showConfigVect();
    loadPrefs(); // overwrites any corresponding entries in config
    // load variables from stored config vector
    reloadConfigs();
#if INCLUDE_CERTS
    loadCerts();
#else
    if (useHttps) {
      LOG_WRN("Need to compile with INCLUDE_CERTS true to use HTTPS");
      useHttps = false;
    }
#endif
    debugMemory("loadConfig");
    return true;
  }
  // no config file
  snprintf(startupFailure, SF_LEN, STARTUP_FAIL "No file: %s", CONFIG_FILE_PATH);
  return false;
}

#undef variable
#undef value

/* ===== utils.cpp ===== */
#line 1 "utils.cpp"

// General utilities to support:
// - NTP and time
// - base64 / URl encoding
// - device startup & sleep
// - string functions
// - LED handler
//
// s60sc 2021, 2023, 2025, 2026
// some functions based on code contributed by gemi254
size_t alertBufferSize = 0;
size_t maxAlertBuffSize = 32 * 1024;
byte* alertBuffer = NULL; // buffer for telegram / smtp alert image
int wakePin = -1; // if wakeUse is true
int wakeLevel; // if wakeUse is true
bool wakeUse = false; // true to allow app to sleep and wake
char* jsonBuff = NULL;
UBaseType_t STACK_MEM; // allow some task stacks to use psram if available
RTC_DATA_ATTR uint32_t remainingSeconds = 0;
uint32_t deepSleepTimer = 0;
TaskHandle_t statusCheckHandle = NULL;

#define xstr(s) str(s)
#define str(s) #s
const char* storageType = xstr(STORAGE);

static void initBrownout();

/************************** NTP  **************************/

// Needs to be a time zone string from: https://raw.githubusercontent.com/nayarsystems/posix_tz_db/master/zones.csv
uint8_t alarmHour = 1;

time_t getEpoch() {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return tv.tv_sec;
}

void dateFormat(char* inBuff, size_t inBuffLen, bool isFolder) {
  // construct filename from date/time
  time_t currEpoch = getEpoch();
  if (isFolder) strftime(inBuff, inBuffLen, "/%Y%m%d", localtime(&currEpoch));
  else strftime(inBuff, inBuffLen, "/%Y%m%d/%Y%m%d_%H%M%S", localtime(&currEpoch));
}

static void showLocalTime(const char* timeSrc) {
  time_t currEpoch = getEpoch();
  char timeFormat[20];
  strftime(timeFormat, sizeof(timeFormat), "%d/%m/%Y %H:%M:%S", localtime(&currEpoch));
  LOG_INF("Got current time from %s: %s with tz: %s", timeSrc, timeFormat, timezone);
}

void syncToBrowser(uint32_t browserUTC) {
  // Synchronize to browser clock if out of sync
  if (!timeSynchronized) {
    struct timeval tv;
    tv.tv_sec = browserUTC;
    settimeofday(&tv, NULL);
    setenv("TZ", timezone, 1);
    tzset();
    showLocalTime("browser");
  }
}

void formatElapsedTime(char* timeStr, uint32_t timeVal, bool noDays) {
  // elapsed time that app has been running
  uint32_t secs = timeVal / 1000; //convert milliseconds to seconds
  uint32_t mins = secs / 60; //convert seconds to minutes
  uint32_t hours = mins / 60; //convert minutes to hours
  uint32_t days = hours / 24; //convert hours to days
  secs = secs - (mins * 60); //subtract the converted seconds to minutes in order to display 59 secs max
  mins = mins - (hours * 60); //subtract the converted minutes to hours in order to display 59 minutes max
  hours = hours - (days * 24); //subtract the converted hours to days in order to display 23 hours max
  if (noDays) sprintf(timeStr, "%02lu:%02lu:%02lu", hours, mins, secs);
  else sprintf(timeStr, "%lu-%02lu:%02lu:%02lu", days, hours, mins, secs);
}

static time_t setAlarm(uint8_t alarmHour) {
  // calculate future alarm datetime based on current datetime
  // localtime uses the configured timezone (Bangladesh UTC+06:00 by default).
  time_t currEpoch = getEpoch();
  struct tm* timeinfo = localtime(&currEpoch);
  // set alarm date & time for next given hour
  int nextDay = 0; // try same day then next day
  do {
    timeinfo->tm_mday += nextDay;
    timeinfo->tm_hour = alarmHour;
    timeinfo->tm_min = 0;
    timeinfo->tm_sec = 0;
    nextDay = 1;
  } while (mktime(timeinfo) < currEpoch);
  char inBuff[30];
  strftime(inBuff, sizeof(inBuff), "%d/%m/%Y %H:%M:%S", timeinfo);
  LOG_INF("Alarm scheduled at %s", inBuff);
  // return future alarm time as epoch seconds
  return mktime(timeinfo);
}

bool checkAlarm() {
  // call from appPing() to check if daily alarm time at given hour has occurred
  static time_t rolloverEpoch = 0;
  if (timeSynchronized && getEpoch() >= rolloverEpoch) {
    // alarm time reached, unless first call
    bool notInit = (rolloverEpoch == 0) ? false : true;
    rolloverEpoch = setAlarm(alarmHour); // set next alarm time
    return notInit;
  }
  return false;
}

/****************** weekly scheduled restart ******************/
// restart c. 02:00 every Tuesday (local time per 'timezone' setting), to clear any
// long term memory fragmentation. If NTP time is never obtained, falls back to a
// restart 7 days after boot, based on millis() uptime.

#define RESTART_WDAY 2 // struct tm tm_wday: 0=Sun, 1=Mon, 2=Tue, ...
#define RESTART_HOUR 2 // 02:00
#define MIN_RESTART_GAP_SECS (24UL * 60 * 60) // ignore a scheduled restart if the last one was more recent than this
#define FALLBACK_UPTIME_MS (7UL * 24 * 60 * 60 * 1000UL) // 7 days, compared against millis() (wraps safely after c. 49.7 days)

// last scheduled restart time (epoch secs), guarding against a runaway restart loop caused
// eg by a miscalculated next-restart time. RTC_DATA_ATTR is reinitialised on ESP.restart()
// (it only survives deep sleep wake), so RTC_NOINIT_ATTR + a magic number validity flag is
// used instead, matching the messageLog/crashLoop pattern in utilsLog.cpp - this does mean it
// contains random data on a genuine power up, which lastScheduledRestartValid guards against
RTC_NOINIT_ATTR time_t lastScheduledRestartEpoch;
RTC_NOINIT_ATTR uint32_t lastScheduledRestartValid;

static time_t nextWeeklyRestartEpoch(time_t fromEpoch) {
  // next occurrence of RESTART_WDAY at RESTART_HOUR:00:00, strictly after fromEpoch
  struct tm timeinfo = *localtime(&fromEpoch);
  int daysAhead = (RESTART_WDAY - timeinfo.tm_wday + 7) % 7;
  timeinfo.tm_mday += daysAhead;
  timeinfo.tm_hour = RESTART_HOUR;
  timeinfo.tm_min = 0;
  timeinfo.tm_sec = 0;
  timeinfo.tm_isdst = -1;
  time_t nextEpoch = mktime(&timeinfo);
  if (nextEpoch <= fromEpoch) nextEpoch += 7UL * 24 * 60 * 60; // today is restart day but time already passed
  return nextEpoch;
}

static void checkScheduledRestart() {
  // call regularly (from statusCheckTask()) to trigger the weekly restart, or the NTP-unavailable fallback
  static time_t nextRestartEpoch = 0;
  static bool fallbackArmed = true;

  if (timeSynchronized) {
    time_t nowEpoch = getEpoch();
    if (!nextRestartEpoch) {
      nextRestartEpoch = nextWeeklyRestartEpoch(nowEpoch);
      char inBuff[30];
      strftime(inBuff, sizeof(inBuff), "%d/%m/%Y %H:%M:%S", localtime(&nextRestartEpoch));
      LOG_INF("Next scheduled weekly restart due: %s", inBuff);
    }
    if (nowEpoch >= nextRestartEpoch) {
      bool noPriorRestart = (lastScheduledRestartValid != MAGIC_NUM);
      if (noPriorRestart || (nowEpoch - lastScheduledRestartEpoch) >= (time_t)MIN_RESTART_GAP_SECS) {
        lastScheduledRestartEpoch = nowEpoch;
        lastScheduledRestartValid = MAGIC_NUM;
        LOG_ALT("Weekly scheduled restart due (Tuesday %02u:00 %s)", RESTART_HOUR, timezone);
        doRestart("weekly scheduled restart");
      } else {
        LOG_WRN("Weekly scheduled restart due, but skipped as last restart was under 24 hrs ago");
        nextRestartEpoch = nextWeeklyRestartEpoch(nowEpoch); // reschedule so this isn't retried every cycle
      }
    }
  } else if (fallbackArmed && millis() >= FALLBACK_UPTIME_MS) {
    // NTP time never obtained - fallback to uptime based restart
    fallbackArmed = false; // guard re-entry until actual reboot occurs
    LOG_ALT("Weekly scheduled restart fallback: 7 days uptime reached without NTP sync");
    doRestart("uptime fallback restart (no NTP sync)");
  }
}

/********************** misc functions ************************/

bool changeExtension(char* fileName, const char* newExt) {
  // replace original file extension with supplied extension (buffer must be large enough)
  size_t inNamePtr = strlen(fileName);
  // find '.' before extension text
  while (inNamePtr > 0 && fileName[inNamePtr] != '.') inNamePtr--;
  inNamePtr++;
  size_t extLen = strlen(newExt);
  memcpy(fileName + inNamePtr, newExt, extLen);
  fileName[inNamePtr + extLen] = 0;
  return (inNamePtr > 1) ? true : false;
}

bool calcProgress(int progressVal, int totalVal, int percentReport, uint8_t &pcProgress) {
  // calculate percentage progress, only report back on percentReport boundary
  uint8_t percentage = (progressVal * 100) / totalVal;
  if (percentage >= pcProgress + percentReport) {
    pcProgress = percentage;
    return true;
  } else return false;
}

bool urlEncode(const char* inVal, char* encoded, size_t maxSize) {
  int encodedLen = 0;
  char hexTable[] = "0123456789ABCDEF";
  while (*inVal) {
    if (isalnum(*inVal) || strchr("$-_.+!*'(),:@~#", *inVal)) {
      *encoded++ = *inVal;
      encodedLen++;
    } else {
      encodedLen += 3; 
      *encoded++ = '%';
      *encoded++ = hexTable[(*inVal) >> 4];
      *encoded++ = hexTable[*inVal & 0xf];
    }
    if (encodedLen >= maxSize) return false;  // Buffer overflow
    inVal++;
  }
  *encoded = 0;
  return true;
}

void urlDecode(char* inVal) {
  // Optimized: Precomputed constant-time lookup table (LUT) to eliminate generic bitwise
  // and arithmetic operations in the hot loop, reducing CPU overhead during hex decoding.
  static const uint8_t hexDecodeLUT[256] = {
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
      0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0, 0, 0, 0, 0, 0,
      0, 10, 11, 12, 13, 14, 15, 0, 0, 0, 0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
      0, 10, 11, 12, 13, 14, 15, 0, 0, 0, 0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
      0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  };

  // replace url encoded characters in-place
  char* readPtr = inVal;
  char* writePtr = inVal;
  while (*readPtr) {
    if (*readPtr == '%' && isxdigit((unsigned char)readPtr[1]) && isxdigit((unsigned char)readPtr[2])) {
      char h1 = readPtr[1];
      char h2 = readPtr[2];
      int v1 = hexDecodeLUT[(unsigned char)h1];
      int v2 = hexDecodeLUT[(unsigned char)h2];
      *writePtr++ = (char)((v1 << 4) | v2);
      readPtr += 3;
    } else if (*readPtr == '+') {
      // + is encoded space in form data
      *writePtr++ = ' ';
      readPtr++;
    } else {
      *writePtr++ = *readPtr++;
    }
  }
  *writePtr = 0;
}

void listBuff (const uint8_t* b, size_t len) {
  // output buffer content as hex, 16 bytes per line
  if (!len || !b) LOG_WRN("Nothing to print");
  else {
    for (size_t i = 0; i < len; i += 16) {
      int linelen = (len - i) < 16 ? (len - i) : 16;
      for (size_t k = 0; k < linelen; k++) LOG_RAW(" %02x", b[i+k]);
      puts(" ");
    }
  }
}

size_t isSubArray(uint8_t* haystack, uint8_t* needle, size_t hSize, size_t nSize) {
  // find a subarray (needle) in another array (haystack)
  size_t h = 0, n = 0; // Two pointers to traverse the arrays
  // Traverse both arrays simultaneously
  while (h < hSize && n < nSize) {
    // If element matches, increment both pointers
    if (haystack[h] == needle[n]) {
      h++;
      n++;
      // If needle is completely traversed
      if (n == nSize) return h; // position of end of needle
    } else {
      // if not, increment h and reset n
      h = h - n + 1;
      n = 0;
    }
  }
  return 0; // not found
}

void removeChar(char* s, char c) {
  // remove specified character from string
  int writer = 0, reader = 0;
  while (s[reader]) {
    if (s[reader] != c) s[writer++] = s[reader];
    reader++;       
  }
  s[writer] = 0;
}

void replaceChar(char* s, char c, char r) {
  // replace specified character in string
  int reader = 0;
  while (s[reader]) {
    if (s[reader] == c) s[reader] = r;
    reader++;
  }
}

char* fmtSize (uint64_t sizeVal) {
  // format size according to magnitude
   // rotating buffer pool to support up to 4 calls per format string
  static char returnStr[4][24];
  static uint8_t idx = 0;
  char* buf = returnStr[idx++ & 3];
  if (sizeVal < 50 * 1024) snprintf(buf, sizeof(returnStr[0]), "%llu bytes", (unsigned long long)sizeVal);
  else if (sizeVal < ONEMEG) snprintf(buf, sizeof(returnStr[0]), "%lluKB", (unsigned long long)(sizeVal / 1024));
  else if (sizeVal < ONEMEG * 1024) snprintf(buf, sizeof(returnStr[0]), "%0.1fMB", (double)(sizeVal) / ONEMEG);
  else snprintf(buf, sizeof(returnStr[0]), "%0.1fGB", (double)(sizeVal) / (ONEMEG * 1024));
  return buf;
}

char* trim(char* str) {
  // trim whitespace around string
    char* start = str;
    char* end;
    // Trim leading whitespace
    while (*start && isspace((unsigned char)*start)) start++;
    if (*start == '\0') {
        *str = '\0';
        return str;
    }
    // Trim trailing whitespace
    end = start + strlen(start) - 1;
    while (end > start && isspace((unsigned char)*end)) end--;
    *(end + 1) = '\0';
    // Shift string back to original buffer if needed
    if (start != str) memmove(str, start, end - start + 2);
    return str;
}

char* toCase(char *s, bool toLower) {
  // convert supplied string to lower or upper case
  for (char *p = s; *p; ++p) *p = toLower ? (char)tolower((unsigned char)*p) : (char)toupper((unsigned char)*p);
  return s;
}

/********************** analog functions ************************/

uint16_t smoothAnalog(int analogPin, int samples) {
  // get averaged analog pin value 
  uint32_t level = 0; 
  if (analogPin > 0) {
    for (int j = 0; j < samples; j++) level += analogRead(analogPin); 
    level /= samples;
  }
  return level;
}

void setupADC() {
  analogSetAttenuation(ADC_ATTEN);
  analogReadResolution(ADC_BITS);
}

float smoothSensor(float latestVal, float smoothedVal, float alpha) {
  // simple Exponential Moving Average filter 
  // where alpha between 0.0 (max smooth) and 1.0 (no smooth)
  return (latestVal * alpha) + smoothedVal * (1.0f - alpha);
}

// onboard chip temperature sensor
#if CONFIG_IDF_TARGET_ESP32
extern "C" {
// Use internal on-chip temperature sensor (if present)
uint8_t temprature_sens_read(); // sic
}
#elif CONFIG_IDF_TARGET_ESP32S3 || CONFIG_IDF_TARGET_ESP32C3 || CONFIG_IDF_TARGET_ESP32S2 || CONFIG_IDF_TARGET_ESP32P4
#include "driver/temperature_sensor.h"
static temperature_sensor_handle_t temp_sensor = NULL;
#endif

static void prepInternalTemp() {
#if CONFIG_IDF_TARGET_ESP32S3 || CONFIG_IDF_TARGET_ESP32C3 || CONFIG_IDF_TARGET_ESP32S2 || CONFIG_IDF_TARGET_ESP32P4
  // setup internal sensor
  temperature_sensor_config_t temp_sensor_config = TEMPERATURE_SENSOR_CONFIG_DEFAULT(20, 100);
  temperature_sensor_install(&temp_sensor_config, &temp_sensor);
  temperature_sensor_enable(temp_sensor);
#endif
}

float readInternalTemp() {
  float intTemp = NULL_TEMP;
#if CONFIG_IDF_TARGET_ESP32
  // convert on chip raw temperature in F to Celsius degrees
  intTemp = (temprature_sens_read() - 32) / 1.8f;  // value of 55 means not present
#elif CONFIG_IDF_TARGET_ESP32S2 || CONFIG_IDF_TARGET_ESP32C3 || CONFIG_IDF_TARGET_ESP32S3 || CONFIG_IDF_TARGET_ESP32P4
    temperature_sensor_get_celsius(temp_sensor, &intTemp); 
#endif
  return intTemp;
}


/****************** base 64 ******************/

// Optimal Base64 Lookup Table
// - constexpr: Evaluated at compile-time, placed in .rodata (Flash), no RAM usage.
// - uint8_t: Matches the destination buffer type exactly, preventing implicit conversions.
// - [64]: Exact size for 6-bit indices (0-63). No wasted null-terminator byte.
constexpr uint8_t BASE64_LUT[64] = {
    'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P',
    'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', 'a', 'b', 'c', 'd', 'e', 'f',
    'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p', 'q', 'r', 's', 't', 'u', 'v',
    'w', 'x', 'y', 'z', '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', '+', '/'
};

const uint8_t* encode64chunk(const uint8_t* inp, size_t valid_bytes) {
  // Receive up to 3 bytes of input and return a 4-byte base64 buffer.
  // valid_bytes must be 1, 2, or 3.
  const size_t missing_bytes = 3 - valid_bytes;
  thread_local static uint8_t b64[4]; // Thread-local to prevent race conditions
  uint32_t buff = 0; // Hold up to 3 bytes as shifted 24 bits

  // Unrolled shift input into buffer for maximum performance
  if (valid_bytes > 0) {
    buff |= ((uint32_t)inp[0]) << 16;
  }
  if (valid_bytes > 1) {
    buff |= ((uint32_t)inp[1]) << 8;
  }
  if (valid_bytes > 2) {
    buff |= ((uint32_t)inp[2]);
  }

  // Unrolled 6-bit output extraction and encoding
  b64[0] = BASE64_LUT[(buff >> 18) & 0x3F];
  b64[1] = BASE64_LUT[(buff >> 12) & 0x3F];
  b64[2] = BASE64_LUT[(buff >> 6) & 0x3F];
  b64[3] = BASE64_LUT[buff & 0x3F];

  // Filler for last chunk if less than 3 valid bytes
  if (missing_bytes > 0) {
    b64[3] = '=';
  }
  if (missing_bytes > 1) {
    b64[2] = '=';
  }

  return b64;
}

const char* encode64(const char* inp) {
  // Helper to base64 encode strings up to 90 chars long.
  thread_local static char encoded[121]; // Thread-safe space for 4/3 expansion + terminator
  encoded[0] = '\0';
  
  if (inp == nullptr) {
    return encoded;
  }

  size_t len = strlen(inp);
  if (len > 90) {
    LOG_WRN("Input string too long: %zu chars", len);
    len = 90;
  }

  size_t outLen = 0;
  for (size_t i = 0; i < len; i += 3) {
    // Calculate valid bytes for this chunk (1, 2, or 3)
    size_t valid_bytes = (len - i < 3) ? (len - i) : 3;
    
    // Copy 4 bytes from the chunk result
    const uint8_t* chunk = encode64chunk((const uint8_t*)inp + i, valid_bytes);
    encoded[outLen]     = (char)chunk[0];
    encoded[outLen + 1] = (char)chunk[1];
    encoded[outLen + 2] = (char)chunk[2];
    encoded[outLen + 3] = (char)chunk[3];
    
    outLen += 4;
  }
  
  encoded[outLen] = '\0';  
  return encoded;
}


/********************* LED Lamp Driver **********************/

// Single-colour (analogWrite), WS2812 / SK6812 (rgbLedWrite), 3-pin RGB (ledcWrite)
// DevStatus -> colour + blink, global perceptual brightness,
// Use the widest-separated colors (Red, Yellow, Green, Cyan, Blue, Magenta) for important states
// For single color LED the averages are Red/Green/Blue 85, Orange 98, Yellow 131, Lime 122, Cyan 170, Magenta 138, White 255.
//
// s60sc 2026

int lampPinG = -1; // RGB3Pin only (green)
int lampPinB = -1; // RGB3Pin only (blue)
int lampPin; // pin for single color LED, WS2812, 3 color RGB red
uint8_t lampLevel; // brightness of on board lamp led 
bool lampAuto = false; // if true in conjunction with pirUse and accelUse, switch on lamp when PIR or accelerometer activated at night
bool lampNight; // if true, lamp comes on at night (not used)
int lampMode; // how lamp is used
int lampType = 0; // type of lamp LED 
int lampActiveHi; // whether lamp lit when pulled Hi (true) or Lo (false)

// Multiples of 2 from Rapid blink duration
enum class Blink : uint8_t { Solid, Slow, Medium, Fast, Rapid, Count };
enum class Color : uint8_t {
  Red, Orange, Yellow, Lime, Green, Teal, Cyan, 
  Azure, Blue, Violet, Magenta, White, Count
};

// Data types
struct Rgb { uint8_t r, g, b; };

struct LedStyle {
  Color color;
  Blink blink;
};

TaskHandle_t ledHandle = NULL;
static Brightness thisBright = (Brightness)lampLevel;
static LedType thisLedType = (LedType)lampType;
static DevStatus thisStatus = DevStatus::STARTING; // initial state  DevStatus enum must start with {READY, STARTING, FAILURE, ...
static const uint32_t pwmFreqHz = 5000; // used by RGB3Pin and Mono
static constexpr uint32_t kTickMs = 125; // duration of rapid blink in ms
static bool lampInit = false;

// Predeclared tables 
constexpr Rgb kPalette[] = {
  // must be in same order as enum Color
    /* Red     */ {255,   0,   0},
    /* Orange  */ {255,  40,   0},
    /* Yellow  */ {255, 140,   0},
    /* Lime    */ {110, 255,   0},
    /* Green   */ {  0, 255,   0},
    /* Teal    */ {  0, 255,  80},
    /* Cyan    */ {  0, 255, 255},
    /* Azure   */ {  0, 100, 255},
    /* Blue    */ {  0,   0, 255},
    /* Violet  */ {120,   0, 255},
    /* Magenta */ {255,   0, 160},
    /* White   */ {255, 255, 255},
};
static_assert(std::size(kPalette) == static_cast<size_t>(Color::Count), "kPalette must have one entry per Color");

constexpr LedStyle kStyles[] = {
  // DevStatus values applied in this order
  // first entry should always be solid white if different states not used
  {Color::White,  Blink::Solid},
  {Color::Cyan,   Blink::Medium},
  {Color::Red,    Blink::Rapid},
  {Color::Blue,   Blink::Medium}, 
  {Color::Green,  Blink::Solid},
  {Color::Yellow, Blink::Fast},
  {Color::Magenta, Blink::Slow},
};
static_assert(std::size(kStyles) >= static_cast<size_t>(DevStatus::Count), "LedStyle must have an entry in order of each devStatus");

// Perceived % -> scale, gamma 2.2: round(255 * p^2.2)
constexpr uint8_t kBrightnessScale[] = { 0, 12, 55, 135, 255 };   // Off/Low/Medium/High/Full
static_assert(std::size(kBrightnessScale) == static_cast<size_t>(Brightness::Count),
    "kBrightnessScale must have one entry per Brightness");

constexpr uint8_t kBlinkToggleTicks[] = {
  0,   // Solid
  8,   // Slow   (toggle every 1000 ms)
  4,   // Medium (toggle every 500 ms)
  2,   // Fast   (toggle every 250 ms)
  1    // Rapid  (toggle every 125 ms)
};
static_assert(std::size(kBlinkToggleTicks) == static_cast<size_t>(Blink::Count), "kBlinkToggleTicks must have one entry per Blink");

// Lookup helpers 
constexpr const LedStyle& styleFor(DevStatus s) { return kStyles[static_cast<size_t>(s)]; }
constexpr Rgb rgbOf(Color c)                 { return kPalette[static_cast<size_t>(c)]; }

constexpr uint8_t scaleChannel(uint8_t ch, uint8_t s) {
  return static_cast<uint8_t>((ch * s + 127) / 255);
}

constexpr Rgb render(Color c, Brightness b) {
  const Rgb     p = rgbOf(c);
  const uint8_t s = kBrightnessScale[static_cast<size_t>(b)];
  return { scaleChannel(p.r, s), scaleChannel(p.g, s), scaleChannel(p.b, s) };
}

// Single-colour LED: average of the (already brightness-scaled) channels
constexpr uint8_t monoLevel(const Rgb& c) {
  return static_cast<uint8_t>((c.r + c.g + c.b) / 3);
}

static_assert(monoLevel({255, 255, 255}) == 255, "White must map to full level");

// Shared between API callers and ledTask (guarded by m_mux)
portMUX_TYPE m_mux  = portMUX_INITIALIZER_UNLOCKED;
Rgb          m_onColor     = {0, 0, 0};
uint8_t      m_toggleTicks = 0;  // 0 = solid
uint8_t      m_tickCount   = 0;
bool         m_phaseOn     = true;
bool         m_change      = false;   // change, redraw on next tick

// Output stage: called from ledTask (or ledInit before the task starts)
void writeLed(const Rgb& c) {
  switch (thisLedType) {
    case LedType::WS2812:
      rgbLedWrite(lampPin, c.r, c.g, c.b);
      break;
    case LedType::RGB3Pin: {
      const uint8_t r = lampActiveHi ? 255 - c.r : c.r;
      const uint8_t g = lampActiveHi ? 255 - c.g : c.g;
      const uint8_t b = lampActiveHi ? 255 - c.b : c.b;
      ledcWrite(lampPin, r);
      ledcWrite(lampPinG, g);
      ledcWrite(lampPinB, b);
      break;
    }
    case LedType::Mono: 
    default: {
      const uint8_t v = monoLevel(c);
      analogWrite(lampPin, lampActiveHi ? 255 - v : v);
      break;
    }
  }
}

void ledTask(void*) {
  TickType_t lastWake = xTaskGetTickCount();
  const TickType_t period = pdMS_TO_TICKS(kTickMs);

  while (true) {
    vTaskDelayUntil(&lastWake, period);
    bool doWrite = false;
    Rgb  out;

    portENTER_CRITICAL(&m_mux);
    if (m_change) {  // new status or brightness
      m_change = false;
      doWrite = true;
    } else if (m_toggleTicks != 0 && ++m_tickCount >= m_toggleTicks) {
      m_tickCount = 0;
      m_phaseOn   = !m_phaseOn;
      doWrite     = true;
    }
    out = m_phaseOn ? m_onColor : Rgb{0, 0, 0};
    portEXIT_CRITICAL(&m_mux);

    if (doWrite) writeLed(out);
  }
}

// Recompute task data from status + brightness; restart blink phase "on"
void applyState() {
  const LedStyle& st = styleFor(thisStatus);
  const Rgb     on = render(st.color, thisBright);
  const uint8_t tk = kBlinkToggleTicks[static_cast<size_t>(st.blink)];

  portENTER_CRITICAL(&m_mux);
  m_onColor     = on;
  m_toggleTicks = tk;
  m_tickCount   = 0;
  m_phaseOn     = true;
  m_change       = true;
  portEXIT_CRITICAL(&m_mux);
}

static void setupLamp() {
  // setup lamp LED according to type
  if (!lampInit) {
    char val[12];
    bool lampCfgChanged = false; // only rewrite configs.txt when the board values differ
#ifdef LED_GPIO_NUM
    lampCfgChanged = (lampPin != LED_GPIO_NUM);
    lampPin = LED_GPIO_NUM;
    snprintf(val, sizeof(val), "%d", lampPin);
#if !defined(STANDALONE)
    updateConfigVect("lampPin", val);
#endif
#endif // LED_GPIO_NUM
#ifdef USE_WS2812
    if (lampType != (int)LedType::WS2812) lampCfgChanged = true;
    lampType = (int)LedType::WS2812;
#else
    if (lampType == 0) lampType = (int)LedType::Mono;
#endif
    snprintf(val, sizeof(val), "%d", lampType);
#if !defined(STANDALONE)
    updateConfigVect("lampType", val);
#endif
    thisLedType = (LedType)lampType;
    char lampStr[16];
    if (lampPin) {
      // hardware setup
      switch (thisLedType) {
        case LedType::RGB3Pin:
          ledcAttach(lampPin, pwmFreqHz, 8);
          ledcAttach(lampPinG, pwmFreqHz, 8);
          ledcAttach(lampPinB, pwmFreqHz, 8);
          snprintf(lampStr, sizeof(lampStr), "RGB3Pin");
          break;
        case LedType::WS2812:
          // rgbLedWrite() sets up RMT on first call
          snprintf(lampStr, sizeof(lampStr), "WS2812");
          break;
        case LedType::Mono:
        default:
          analogWriteResolution(lampPin, 8);  // 8 bit
          analogWriteFrequency(lampPin, pwmFreqHz);
          snprintf(lampStr, sizeof(lampStr), "Mono");
          break;
      }
      applyState();
      m_change = false;
      writeLed(m_onColor);  // initial state
      if (ledHandle == NULL) {
        if (xTaskCreateWithCaps(&ledTask, "ledTask", LED_STACK_SIZE, NULL, LED_PRI, &ledHandle, STACK_MEM) != pdPASS) {
          LOG_ERR("Failed to create ledTask");
          return; // Do not set lampInit to true if task creation fails
        }
      }
      lampInit = true;
      lampLevel > 0 ? setLamp(lampLevel) : setLamp((uint8_t)Brightness::Medium);
 #ifdef LED_GPIO_NUM
      if (lampCfgChanged) updateStatus("save", "0", true);
 #endif
      LOG_INF("%s LED available on pin %d", lampStr, lampPin);
    }
  } 
}

// Set device status: colour and blink rate come from the predeclared table.
static void updateStatusLed(DevStatus s) {
  thisStatus = s;
  applyState();
}

// Set overall brightness (perceptually scaled)
static void setLedBrightness(Brightness b) {
  thisBright = b;
  applyState();
}

void setLamp(uint8_t lampLevel) {
  setLamp(DevStatus::READY, (Brightness)lampLevel);
}

void setLamp(DevStatus s, uint8_t lampLevel) {
  setLamp(s, (Brightness)lampLevel);
}

void setLamp(DevStatus s) {
  if (lampType == (int)LedType::WS2812) setLamp(s, Brightness::Low);
  else setLamp(s, Brightness::High);
}

void setLamp(DevStatus s, Brightness b) {
  // control lamp status
  if (lampPin) {
    if (!lampInit) setupLamp();
    if (lampInit) {
      if (b == Brightness::Off && !appSetupDone) b = Brightness::Medium; // show lamp status during startup if off      
      updateStatusLed(s);
      setLedBrightness(b);
    }
  }
}

void twinkleLed(uint8_t ledPin, uint16_t interval, uint8_t blinks) {
  // twinkle led, for given number of blinks, 
  //  with given interval in ms between blinks
  bool ledState = true;
  for (int i=0; i<blinks*2; i++) {
    digitalWrite(ledPin, ledState);
    delay(interval);
    ledState = !ledState;
  }
}

/****************** startup, send device to sleep (light or deep), restart ******************/

#include <esp_wifi.h>

void doRestart(const char* restartStr) {
  LOG_ALT("Controlled restart: %s", restartStr);
#ifdef ISCAM
  appShutdown();
#endif
#if INCLUDE_MQTT
  if (mqtt_active) stopMqttClient();
#endif  
  resetCrashLoop();
  flush_log(true); // SD
  logFlush(500); // monitor
  delay(1000);
  ESP.restart();
}

static void sleepTimer(bool startCycle) {
  // go into deep sleep for defined time
  // maximum sleep time is c. 2 hours, so multiple sleep cycles needed for long durations
  if (startCycle) remainingSeconds = deepSleepTimer;
  if (remainingSeconds > 0) {
    uint32_t sleepNow = min(remainingSeconds, (uint32_t)3600); // use 1 hour (3600 secs)  as sleep cycle duration
    remainingSeconds -= sleepNow;
    esp_sleep_enable_timer_wakeup((uint64_t)sleepNow * 1000000ULL); // in micro secs
    esp_deep_sleep_start();
  }
}

void goToSleep(bool deepSleep) {
#if !CONFIG_IDF_TARGET_ESP32C3 && !CONFIG_IDF_TARGET_ESP32P4
  // if deep sleep, restarts with reset
  // if light sleep, restarts by continuing this function
  LOG_INF("Going into %s sleep", deepSleep ? "deep" : "light");
  delay(100);
  if (deepSleep) { 
    if (wakePin >= 0) {
      // wakeup on pin low (0) or high (1)
      // needs to be RTC pin and support input pullup/down
      // Boot button can be used as manual wake pin
      // To use LDR or TDR on wake pin, connect it between pin and 3V3
      // uses internal pulldown resistor as voltage divider
      // but may need to add external pull down between pin
      // and GND to alter required level for wakeup
      pinMode(wakePin, wakeLevel == 0 ? INPUT_PULLUP : INPUT_PULLDOWN);
      esp_sleep_enable_ext0_wakeup((gpio_num_t)wakePin, wakeLevel);
      esp_deep_sleep_start();
    } else if (deepSleepTimer) sleepTimer(true); // use timer
    // no action if no wake pin or timer
  } else {
    // light sleep
    esp_wifi_stop();
    // wakeup on selected pin
    if (wakePin >= 0) gpio_wakeup_enable((gpio_num_t)wakePin, wakeLevel == 0 ? GPIO_INTR_LOW_LEVEL : GPIO_INTR_HIGH_LEVEL); 
    esp_light_sleep_start();
  }
  // light sleep restarts here
  LOG_INF("Light sleep wakeup");
  if (netMode != 1) esp_wifi_start();
#else
  LOG_WRN("This function not compatible with ESP32-C3");
#endif
}

static void statusCheckTask(void* parameter) {
  while (true) {
    // regular status checks
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    checkDataFiles(); // returns at once when done, retries a failed download
    if (appSetupDone) doAppPing(timeSynchronized);
    checkScheduledRestart();
#if INCLUDE_MQTT
    if (mqtt_active) startMqttClient();
#endif
  }
}

void runStatusCheck() {
  if (statusCheckHandle) xTaskNotifyGive(statusCheckHandle);
}

bool checkAppReady() {
  if (!DBG_ON) {
    esp_log_level_set("*", ESP_LOG_NONE); // suppress ESP_LOG_ERROR messages
    logReleaseEspLog();
  }
  // an app that sets it itself in appSetup() keeps its periodic retries (doAppPing) running after e.g. one failed boot download
  bool ok = !startupFailure[0];
  if (ok) appSetupDone = true;
  if (!ok) LOG_WRN("%s", startupFailure);
  ok ? setLamp(DevStatus::READY, lampLevel) : setLamp(DevStatus::FAILURE, Brightness::Low);
  return ok;
}

bool utilsStartup() {
  bool res = false;
  initBrownout();
  sleepTimer(false);
#if CONFIG_IDF_TARGET_ESP32S3 || CONFIG_IDF_TARGET_ESP32P4
  STACK_MEM = psramFound() ? MALLOC_CAP_SPIRAM : MALLOC_CAP_INTERNAL;
#else
  // Original ESP32 must use internal memory for stacks
  STACK_MEM = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
#endif
  logSetup();
#ifdef NEED_PSRAM
  if (psramFound()) {
    if (ESP.getPsramSize() < MIN_PSRAM * ONEMEG) 
      snprintf(startupFailure, SF_LEN, STARTUP_FAIL "App needs at least %dMB PSRAM", MIN_PSRAM);
  } else snprintf(startupFailure, SF_LEN, STARTUP_FAIL "Need PSRAM to be enabled");
  if (startupFailure[0]) LOG_WRN("%s", startupFailure);
#endif

  prepInternalTemp();
  if (jsonBuff == NULL) jsonBuff = psramFound() ? (char*)ps_malloc(JSON_BUFF_LEN) : (char*)malloc(JSON_BUFF_LEN);
  LOG_INF("Compiled with arduino-esp32 v%s", ESP_ARDUINO_VERSION_STR);
  // prep storage
  res = startStorage();
  // Load saved user configuration
  if (res) res = loadConfig();
  setupLamp();
  setLamp(DevStatus::STARTING, lampLevel);
#ifdef DEV_ONLY
  devSetup();
#endif
  if (statusCheckHandle == NULL) {
    if (!strcmp(storageType, "SD_MMC")) xTaskCreateWithCaps(&statusCheckTask, "statusCheckTask", STATUS_STACK_SIZE, NULL, STATUS_PRI, &statusCheckHandle, STACK_MEM);
    else xTaskCreate(&statusCheckTask, "statusCheckTask", STATUS_STACK_SIZE, NULL, STATUS_PRI, &statusCheckHandle); // cant use PSRAM as SPI conflict with flash storage
  } 
  return res;
}

// catch software resets due to brownouts
//https://github.com/espressif/esp-idf/blob/master/components/esp_system/port/brownout.c

#if !CONFIG_IDF_TARGET_ESP32P4
#include "esp_private/system_internal.h"
#include "esp_private/rtc_ctrl.h"
#include "hal/brownout_ll.h"

#include "soc/rtc_periph.h"
#include "hal/brownout_hal.h"

#define BROWNOUT_DET_LVL 7

IRAM_ATTR static void notifyBrownout(void *arg) {
  esp_cpu_stall(!xPortGetCoreID());  // Stop the other core.
  esp_reset_reason_set_hint(ESP_RST_BROWNOUT);
  brownoutStatus = 'B';
  esp_restart_noos(); // dirty reboot
}

static void initBrownout() {
  // brownout warning only output once to prevent bootloop
  if (brownoutStatus == 'R') LOG_WRN("Brownout warning previously notified");
  else if (brownoutStatus == 'B') {
    LOG_WRN("Brownout occurred due to inadequate power supply");
    brownoutStatus = 'R';
  } else {
    brownout_hal_config_t cfg = {
      .threshold = BROWNOUT_DET_LVL,
      .enabled = true,
      .reset_enabled = false,
      .flash_power_down = true,
      .rf_power_down = true,
    };
    brownout_hal_config(&cfg);
    brownout_ll_intr_clear();
    rtc_isr_register(notifyBrownout, NULL, RTC_CNTL_BROWN_OUT_INT_ENA_M, RTC_INTR_FLAG_IRAM);
    brownout_ll_intr_enable(true);
    brownoutStatus = 0; 
  }
}
#else
static void initBrownout() {
  // ESP32-P4 uses LP_ANA/LP_SYS rather than legacy RTC_CNTL; rely on IDF default brownout handling
  brownoutStatus = 0;
}
#endif


/* ===== wifiEth.cpp ===== */
#line 1 "wifiEth.cpp"

// Network functions for:
// - wifi / ethernet
// - REmote server connection
//
// s60sc 2021 - 2026
// some functions based on code contributed by gemi254
#include <esp_task_wdt.h>
#include <esp_wifi.h>
#include <atomic>

bool timeSynchronized = false;
bool dataFilesChecked = false;
char portFwd[7] = "";
float latLon[2] = {0};
bool appSetupDone = false;
bool setExtIP = true;

/************************** Network (WiFi/Ethernet) **************************/
 
/** Do not hard code anything below here unless you know what you are doing **/
/** Use the web interface to configure wifi settings **/

char hostName[MAX_HOST_LEN] = ""; // Default Host name
char ST_SSID[MAX_HOST_LEN]  = ""; // Default router ssid
char ST_Pass[MAX_PWD_LEN] = "";   // Default router passd

// leave following blank for dhcp
char ST_ip[MAX_IP_LEN]  = ""; // Static IP
char ST_sn[MAX_IP_LEN]  = ""; // subnet normally 255.255.255.0
char ST_gw[MAX_IP_LEN]  = ""; // gateway to internet, normally router IP
char ST_ns1[MAX_IP_LEN] = ""; // DNS Server, can be router IP (needed for SNTP)
char ST_ns2[MAX_IP_LEN] = ""; // alternative DNS Server, can be blank

// Access point Config Portal SSID and Pass
char AP_SSID[MAX_HOST_LEN] = "";
char AP_Pass[MAX_PWD_LEN] = "";
char AP_ip[MAX_IP_LEN]  = ""; // Leave blank to use 192.168.4.1
char AP_sn[MAX_IP_LEN]  = "";
char AP_gw[MAX_IP_LEN]  = "";

// SPI pins for Ethernet
int ethCS = -1; // W5500 chip select / LAN8720 MDC
int ethInt = -1; // W5500 interrupt / LAN8720 MDIO
int ethRst = -1; // W5500 reset / LAN8720 POWER
int ethSclk = -1; // W5500 SPI clock / LAN8720 CLOCK
int ethMiso = -1; // W5500 SPI data pin
int ethMosi = -1; // W5500 SPI data pin

// basic HTTP Authentication access to web page
char Auth_Name[MAX_HOST_LEN] = ""; 
char Auth_Pass[MAX_PWD_LEN] = "";

int responseTimeoutSecs = 10; // time to wait for FTP or SMTP response
bool allowAP = true;  // set to true to allow AP to startup if cannot connect to STA (router)
uint32_t wifiTimeoutSecs = 30; // how often to check wifi status
bool wifiPower = false; // 15dbm
static bool APstarted = false;
esp_ping_handle_t pingHandle = NULL;
bool usePing = true;

static bool startPing();
char timezone[FILE_NAME_LEN] = "UTC-6";
char ntpServer[MAX_HOST_LEN] = "pool.ntp.org";

int netMode = 0; // wireless only
// only route AP clients into the LAN (NAPT) when the AP is password protected
static inline bool apNaptAllowed() { return strlen(AP_Pass) >= 8; }
static bool ethWaitLink = false; // Ethernet chip up but no link/IP at boot, fell back to WiFi; restart when cable gives an IP
static bool ethFallback = false; // Ethernet configured but failed at boot, running on WiFi
static uint8_t pingFails = 0;    // consecutive gateway ping failures
#define PING_FAIL_LINK_DOWN 255


#if CONFIG_IDF_TARGET_ESP32P4
// Waveshare ESP32-P4-NANO onboard IP101GRI RMII PHY
#ifndef ETH_PHY_TYPE
#define ETH_PHY_TYPE  ETH_PHY_IP101
#endif
#ifndef ETH_PHY_ADDR
#define ETH_PHY_ADDR  1
#endif
#ifndef ETH_PHY_MDC
#define ETH_PHY_MDC   31
#endif
#ifndef ETH_PHY_MDIO
#define ETH_PHY_MDIO  52
#endif
#ifndef ETH_PHY_POWER
#define ETH_PHY_POWER 51
#endif
#ifndef ETH_CLK_MODE
#define ETH_CLK_MODE  EMAC_CLK_EXT_IN
#endif
#else
// LAN8720
#define ETH_PHY_ADDR  0 
#define ETH_CLK_MODE  ETH_CLOCK_GPIO0_IN // external clock from crystal oscillator
#endif

static const char* wifiModes[] = {"NULL", "STA", "AP", "STA+AP", "NAN"};

static wifi_mode_t getWifiMode() {
  wifi_mode_t wifiMode = WiFi.getMode();
  LOG_INF("WiFi Mode: %s", wifiModes[wifiMode]);
  return wifiMode;
}

static void setupMdnsHost() {  
  // set up MDNS service 
  const char* mdnsName = "adguard";
  MDNS.end();
  if (MDNS.begin(mdnsName)) {
    // Add service to MDNS
    useHttps ? MDNS.addService("https", "tcp", HTTPS_PORT) : MDNS.addService("http", "tcp", HTTP_PORT);
    MDNS.addService("ws", "udp", 83);
    MDNS.addService("ftp", "tcp", 21);    
    LOG_INF("mDNS service: http%s://%s.local", useHttps ? "s" : "", mdnsName);
  } else LOG_WRN("mDNS host: %s Failed", mdnsName);
  debugMemory("setupMdnsHost");
}

static const char* wifiStatusStr(wl_status_t wlStat) {
  switch (wlStat) {
    case WL_NO_SHIELD: return "wifi not initialised";
    case WL_IDLE_STATUS: return "WL_IDLE_STATUS";
    case WL_NO_SSID_AVAIL: return "not available, use AP";
    case WL_SCAN_COMPLETED: return "WL_SCAN_COMPLETED";
    case WL_CONNECTED: return "WL_CONNECTED";
    case WL_CONNECT_FAILED: return "WL_CONNECT_FAILED";
    case WL_CONNECTION_LOST: return "WL_CONNECTION_LOST";
    case WL_DISCONNECTED: return "unable to connect";  
    case WL_STOPPED: return "wifi stopped";
    default: return "Invalid WiFi.status";
  }
}

const char* getEncType(int ssidIndex) {
  switch (WiFi.encryptionType(ssidIndex)) {
    case (WIFI_AUTH_OPEN): return "Open";
    case (WIFI_AUTH_WEP): return "WEP";
    case (WIFI_AUTH_WPA_PSK): return "WPA_PSK";
    case (WIFI_AUTH_WPA2_PSK): return "WPA2_PSK";
    case (WIFI_AUTH_WPA_WPA2_PSK): return "WPA_WPA2_PSK";
    case (WIFI_AUTH_WPA2_ENTERPRISE): return "WPA2_ENTERPRISE";
   	case (WIFI_AUTH_WPA3_PSK): return "WPA3_PSK";
	  case (WIFI_AUTH_WPA2_WPA3_PSK): return "WPA2_WPA3_PSK";
    case (WIFI_AUTH_MAX): return "AUTH_MAX";
    default: return "Not listed";
  }
}

static void onNetEvent(arduino_event_id_t event, arduino_event_info_t info) {
  // callback to report on network events
  switch (event) {
    case ARDUINO_EVENT_WIFI_READY: break;
    case ARDUINO_EVENT_WIFI_SCAN_DONE: break;
    case ARDUINO_EVENT_WIFI_STA_START: LOG_INF("Wifi started"); break; 
    case ARDUINO_EVENT_WIFI_STA_STOP: LOG_INF("Wifi Station stopped %s", ST_SSID); break;
    case ARDUINO_EVENT_WIFI_AP_START: {
      if (WiFi.AP.SSID().length() > 0 && WiFi.AP.SSID() == AP_SSID) {
        LOG_INF("Wifi AP SSID: %s started, use 'http%s://%s' to connect", WiFi.AP.SSID().c_str(), useHttps ? "s" : "", formatIPstr(true));
        APstarted = true;
      }
      break;
    }
    case ARDUINO_EVENT_WIFI_AP_STOP: {
      if (WiFi.AP.SSID() == AP_SSID) {
        LOG_INF("Wifi AP stopped: %s", AP_SSID);
        APstarted = false;
      }
      break;
    }
    case ARDUINO_EVENT_WIFI_STA_GOT_IP:
      LOG_INF("Wifi Station IP, use '%s://%s' to connect", useHttps ? "https" : "http", formatIPstr());
      if (pingHandle == NULL) startPing(); // Start ping monitor when IP is guaranteed
#ifdef IS_ADBLOCKER
      if (APstarted && netMode == 0 && ST_SSID[0]) {
        // fallback hotspot no longer needed once the router is back
        LOG_INF("Router connected again, stopping fallback hotspot");
        WiFi.AP.end();
        APstarted = false;
      }
#endif
      break;
    case ARDUINO_EVENT_WIFI_STA_LOST_IP: LOG_INF("Wifi Station lost IP"); break;
    case ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED: break;
    case ARDUINO_EVENT_WIFI_STA_CONNECTED: LOG_INF("WiFi Station connection to %s, using hostname: %s", ST_SSID, hostName); break;
    case ARDUINO_EVENT_WIFI_STA_DISCONNECTED: LOG_INF("WiFi Station disconnected"); break;
    case ARDUINO_EVENT_WIFI_AP_STACONNECTED: LOG_INF("WiFi AP client connection"); break;
    case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED: LOG_INF("WiFi AP client disconnection"); break;
    case ARDUINO_EVENT_WIFI_AP_PROBEREQRECVED: break;
    case ARDUINO_EVENT_WIFI_AP_GOT_IP6: LOG_INF("AP interface V6 IP addr is preferred"); break;
    case ARDUINO_EVENT_WIFI_STA_GOT_IP6: LOG_INF("Station interface V6 IP addr is preferred"); break;
    case ARDUINO_EVENT_WIFI_OFF: LOG_INF("WiFi Off"); break;

    case ARDUINO_EVENT_ETH_START: LOG_INF("Ethernet started, speed %uMHz", ETH.linkSpeed()); break;
    case ARDUINO_EVENT_ETH_CONNECTED: LOG_INF("Ethernet connected, MAC: %s", ETH.macAddress().c_str()); break;
    case ARDUINO_EVENT_ETH_STOP: LOG_INF("Ethernet Stopped"); break;
    case ARDUINO_EVENT_ETH_GOT_IP: {
      if (ethWaitLink) {
        // local change: cable plugged in after a WiFi fallback, restart to run on Ethernet
        ethWaitLink = false;
        doRestart("Ethernet link now available");
        break;
      }
      LOG_INF("Ethernet IP, use '%s://%s' to connect", useHttps ? "https" : "http", formatIPstr()); 
      if (netMode == 2 && apNaptAllowed()) WiFi.AP.enableNAPT(true);
      if (pingHandle == NULL) startPing(); // Start ping monitor when IP is guaranteed
      break;
    }
    case ARDUINO_EVENT_ETH_DISCONNECTED: {
      LOG_INF("Ethernet disconnected");
      if (netMode == 2) WiFi.AP.enableNAPT(false);
      break;
    }
    case ARDUINO_EVENT_ETH_LOST_IP: {
      LOG_INF("Ethernet lost IP");
      if (netMode == 2) WiFi.AP.enableNAPT(false);
      break;
    }
    default: LOG_WRN("Unhandled network event %d", event); break;
  }
}

static void setWifiAP() {
  if (!APstarted) {
    WiFi.AP.clear();
    WiFi.AP.end(); // Terminate residual AP state from previous runs.
    delay(100);
    WiFi.mode(WIFI_AP_STA); // Enable concurrent Station and Access Point modes.
    // Configure Access Point (AP) bandwidth to 20 MHz (BW20) for connection stability
#if ESP_ARDUINO_VERSION < ESP_ARDUINO_VERSION_VAL(4, 0, 0)
    esp_err_t err_ap = esp_wifi_set_bandwidth(WIFI_IF_AP, WIFI_BW_HT20); // Options: WIFI_BW_HT20 - 72.2 Mbps, maximum stability; WIFI_BW_HT40 - 150 Mbps, higher throughput(NA due to hardware limitations).
#else
    esp_err_t err_ap = esp_wifi_set_bandwidth(WIFI_IF_AP, WIFI_BW20); // Options: WIFI_BW20 - 72.2 Mbps, maximum stability; WIFI_BW40 - 150 Mbps, higher throughput(NA due to hardware limitations).
#endif
    if (err_ap == ESP_OK) {
      LOG_VRB("AP bandwidth successfully changed to BW20\n");
    } else {
      LOG_WRN("AP bandwidth configuration error: 0x%X\n", err_ap);
    }
    WiFi.AP.begin();
    // Set access point with static ip if provided
    if (strlen(AP_ip) > 1) {
      LOG_INF("Set AP static IP :%s, %s, %s", AP_ip, AP_gw, AP_sn);  
      IPAddress _ip, _gw, _sn, _ns1, _ns2;
      _ip.fromString(AP_ip);
      _gw.fromString(AP_gw);
      _sn.fromString(AP_sn);
      // set static ip
      WiFi.AP.config(_ip, _gw, _sn);
    } 
    if (apNaptAllowed()) WiFi.AP.enableNAPT(true);
    else LOG_WRN("AP has no password: open for setup only, no routing to LAN. Set 'AP Mode Wifi Password'");
    WiFi.AP.create(AP_SSID, AP_Pass, WiFi.channel());
    // allow AP time to start
    uint32_t t0 = millis();
    while (!APstarted && millis() - t0 < 2000) delay(50);
    debugMemory("setWifiAP");
  }
}

static void setWifiIP() {
  // set station with static ip if provided
  if (ST_ip[0]) {
    IPAddress _ip, _gw, _sn, _ns1, _ns2;
    if (!_ip.fromString(ST_ip)) LOG_WRN("Failed to parse IP: %s", ST_ip);
    else {
      _ip.fromString(ST_ip);
      _gw.fromString(ST_gw);
      _sn.fromString(ST_sn);
      _ns1.fromString(ST_ns1);
      _ns2.fromString(ST_ns2);
      // set static ip
      WiFi.STA.config(_ip, _gw, _sn, _ns1); // need DNS for SNTP
      LOG_INF("Wifi Station set static IP");
    } 
  } else LOG_INF("Wifi Station IP from DHCP");
}

static void predefEthPins() {
  // set board specific pins if defined
#if defined(ETH_CS)
  char ethPin[3];
  sprintf(ethPin, "%d", ETH_CS);
  updateStatus("ethCS", ethPin);
  sprintf(ethPin, "%d", ETH_INT);
  updateStatus("ethInt", ethPin);
  sprintf(ethPin, "%d", ETH_RST);
  updateStatus("ethRst", ethPin);
  sprintf(ethPin, "%d", ETH_SCLK);
  updateStatus("ethSclk", ethPin);
  sprintf(ethPin, "%d", ETH_MISO);
  updateStatus("ethMiso", ethPin);
  sprintf(ethPin, "%d", ETH_MOSI);
  updateStatus("ethMosi", ethPin);
#endif
}

static bool startEth(bool firstcall) {
  // Initialize Ethernet (W5500 via SPI on S3, LAN8720 RMII on ESP32, IP101GRI RMII on ESP32-P4)
#if CONFIG_IDF_TARGET_ESP32P4
  if (true) {
#else
  if (ethCS != -1) {
#endif
    if (!firstcall) {
      // reset after ping failure
      ETH.end();
      // Give PHY time to fully de-assert
      delay(5000);
    }
#if CONFIG_IDF_TARGET_ESP32S3
    if (!ETH.begin(ETH_PHY_W5500,
                   ETH_PHY_ADDR_AUTO,
                   ethCS,
                   ethInt,
                   ethRst,
                   SPI2_HOST,
                   ethSclk,
                   ethMiso,
                   ethMosi,
                   ETH_PHY_SPI_FREQ_MHZ)) { 
      LOG_WRN("Ethernet W5500 init failed");
      return false;
    }
#endif
#if CONFIG_IDF_TARGET_ESP32
 #ifdef ISCAM
    LOG_WRN("Insufficient pins for Ethernet on ESP32");
    netMode = 0;
    return false;
 #else
    // RMII uses predefined pins 19, 21, 22, 25, 26, 27
    if (!ETH.begin(ETH_PHY_LAN8720,
                   ETH_PHY_ADDR,
                   ethCS,  // LAN8720 MDC 
                   ethInt, // LAN8720 MDIO
                   ethRst, // LAN8720 POWER
                   ETH_CLK_MODE)) { 
      LOG_WRN("Ethernet LAN8720 init failed");
      return false;
    }
 #endif
#endif
#if CONFIG_IDF_TARGET_ESP32P4
    int mdc = (ethCS >= 0) ? ethCS : ETH_PHY_MDC;
    int mdio = (ethInt >= 0) ? ethInt : ETH_PHY_MDIO;
    int pwr = (ethRst >= 0) ? ethRst : ETH_PHY_POWER;
    if (!ETH.begin(ETH_PHY_TYPE,
                   ETH_PHY_ADDR,
                   mdc,
                   mdio,
                   pwr,
                   ETH_CLK_MODE)) {
      LOG_WRN("Ethernet IP101 init failed");
      return false;
    }
#endif

    if (hostName[0]) ETH.setHostname(hostName); // show device name in router DHCP list
    // Apply static IP to Ethernet if configured in existing fields
    if (strlen(ST_ip) > 1) {
      IPAddress _ip, _gw, _sn, _ns1, _ns2;
      if (_ip.fromString(ST_ip)) {
        _gw.fromString(ST_gw);
        _sn.fromString(ST_sn);
        _ns1.fromString(ST_ns1);
        _ns2.fromString(ST_ns2);
        ETH.config(_ip, _gw, _sn, _ns1, _ns2);
        LOG_INF("Ethernet set static IP");
      } else LOG_WRN("Failed to parse Ethernet static IP: %s", ST_ip);
    }
  } else {
    LOG_WRN("Ethernet pins not defined");
    return false;
  }

  // wait for link and DHCP or static assignment
  uint32_t startAttemptTime = millis();
  while (!ETH.linkUp() && millis() - startAttemptTime < 8000) delay(100);
  if (!ETH.linkUp()) {
    LOG_WRN("Ethernet link not up");
    ethWaitLink = true;
    return false; // Abort early to prevent resource leaks
  }
  startAttemptTime = millis();
  // 30 s for DHCP (was 8 s) - slow routers / STP switches caused fallback + restart loops
  while (!ETH.localIP() && millis() - startAttemptTime < 30000) delay(100);
  if (!ETH.localIP()) {
    LOG_WRN("Ethernet no IP yet");
    ethWaitLink = true;
    return false; // Abort early to prevent resource leaks
  }
  setupMdnsHost();
  // startPing() is primarily handled by ARDUINO_EVENT_ETH_GOT_IP. 
  // Kept here as a safe fallback if the event was missed.
  if (pingHandle == NULL) startPing();
  return true;
}

// Event group handles and bits for Wi-Fi connection status
static EventGroupHandle_t wifiEventGroup = NULL;
static bool wifiEventHandlerRegistered = false;
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

static void wifiScan() {
  for (int i=0; i < WiFi.scanNetworks(); i++) {
    if (strcmp(WiFi.SSID(i).c_str(), ST_SSID) == 0) {
      LOG_INF("Connect to SSID: %s, signal strength: %ld dBm, Encryption: %s, channel: %lu", ST_SSID, WiFi.RSSI(i), getEncType(i), WiFi.channel(i));
      break;
    }
    yield();
  }
  WiFi.scanDelete(); // Release heap allocated for scan results.
  vTaskDelay(1);
}

// Initializes and manages Wi-Fi (STA/AP), returning true if STA connects successfully.
static bool startWifi(bool firstcall = true) { // firstcall: true on initial invocation to apply one-time HW config.
  // Apply one-time Wi-Fi hardware configuration and suppress default behaviors.
  wl_status_t wlStat = WL_NO_SSID_AVAIL;
  if (firstcall) {
    APstarted = false;
    WiFi.mode(WIFI_STA);
    vTaskDelay(1); // Yield to allow Wi-Fi driver task to process initialization.
    if (ST_SSID[0]) {
      wifiScan(); // get SSID details
      // Configure Station (STA) bandwidth to 20 MHz (BW20) for connection stability
#if ESP_ARDUINO_VERSION < ESP_ARDUINO_VERSION_VAL(4, 0, 0)
      esp_err_t err_sta = esp_wifi_set_bandwidth(WIFI_IF_STA, WIFI_BW_HT20); // Options: WIFI_BW_HT20 - 72.2 Mbps, maximum stability; WIFI_BW_HT40 - 150 Mbps, higher throughput(NA due to hardware limitations).
#else
      esp_err_t err_sta = esp_wifi_set_bandwidth(WIFI_IF_STA, WIFI_BW20); // Options: WIFI_BW20 - 72.2 Mbps, maximum stability; WIFI_BW40 - 150 Mbps, higher throughput(NA due to hardware limitations).
#endif
      if (err_sta == ESP_OK) {
        LOG_VRB("STA bandwidth successfully changed to BW20\n");
      } else {
        LOG_WRN("STA bandwidth configuration error: 0x%X\n", err_sta);
      }
#ifdef NO_WIFI_SLEEP
      WiFi.setSleep(false); // Disable Power Saving depending on app
#else
      WiFi.setSleep(true); // Setup modem sleep to configure association latency(Options: true/WIFI_PS_MIN_MODEM - for energy efficiency, false/WIFI_PS_NONE - for stable ping.
#endif
      // Set the Wi-Fi transmit power(range vs energy efficiency). Options: WIFI_POWER_19_5dBm, WIFI_POWER_15dBm, WIFI_POWER_8_5dBm, WIFI_POWER_2dBm, etc
      wifiPower ? WiFi.setTxPower(WIFI_POWER_19_5dBm) : WiFi.setTxPower(WIFI_POWER_15dBm);
      WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN); // Options: WIFI_FAST_SCAN or WIFI_ALL_CHANNEL_SCAN; fast vs reliable - helps with hopping STA
      WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL); // Options: WIFI_CONNECT_AP_BY_SIGNAL or WIFI_CONNECT_AP_BY_SECURITY
      WiFi.persistent(false); // Disable NVS flash writes for Wi-Fi credentials.
#ifdef IS_ADBLOCKER
      WiFi.STA.setAutoReconnect(true);
#else
      WiFi.STA.setAutoReconnect(false); // Disable auto-reconnect to manage connection lifecycle manually.
#endif
      WiFi.STA.setHostname(hostName); // Assign custom hostname for DHCP/DNS resolution.
      vTaskDelay(pdMS_TO_TICKS(1)); // Yield to allow Wi-Fi driver task to process initialization.
    }

    // Attempt Station mode connection if network mode permits (netMode == 0).
    if (netMode == 0) {
      // Create the event group if it does not exist, BEFORE registering the handler.
      if (wifiEventGroup == NULL) {
        wifiEventGroup = xEventGroupCreate();
      }
      // Register the Wi-Fi event handler once to update the event group.
      if (!wifiEventHandlerRegistered) {
        WiFi.onEvent([](arduino_event_id_t event, arduino_event_info_t info) {
          if (wifiEventGroup == NULL) return;
          if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
            xEventGroupSetBits(wifiEventGroup, WIFI_CONNECTED_BIT);
          } else if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
            xEventGroupSetBits(wifiEventGroup, WIFI_FAIL_BIT);
          }
        });
        wifiEventHandlerRegistered = true;
      }

      if (wifiEventGroup != NULL) {
        // Clear bits before starting the connection attempt to prevent race conditions.
        xEventGroupClearBits(wifiEventGroup, WIFI_CONNECTED_BIT | WIFI_FAIL_BIT);
      }

      setWifiIP();
      WiFi.STA.enableIPv6(USE_IP6); 
      WiFi.STA.begin();
      WiFi.STA.connect(ST_SSID, ST_Pass);
      wlStat = WL_NO_SSID_AVAIL; // Reset status; reconnection is deferred to background ping task.
      
      // Poll connection status with a 5-second timeout to prevent indefinite blocking.
      if (ST_SSID[0]) {
        if (wifiEventGroup != NULL) {
          EventBits_t bits = 0;
          uint32_t startAttemptTime = millis();
          // Wait for connection or failure with a 100ms loop to preserve progress logging.
          while (!(bits & (WIFI_CONNECTED_BIT | WIFI_FAIL_BIT)) && (millis() - startAttemptTime < 5000)) {
            bits = xEventGroupWaitBits(
              wifiEventGroup,
              WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
              pdFALSE, // Do not clear bits on exit
              pdFALSE, // Wait for any bit
              pdMS_TO_TICKS(100)
            );
          }
          
          if (bits & WIFI_CONNECTED_BIT) {
            wlStat = WL_CONNECTED;
          } else {
            wlStat = WiFi.STA.status(); // Get exact status if failed or timeout
          }
        } else {
          // Fallback to polling if event group creation failed
          uint32_t startAttemptTime = millis();
          wlStat = WiFi.STA.status();
          while (wlStat != WL_CONNECTED && (millis() - startAttemptTime < 5000)) {
            vTaskDelay(pdMS_TO_TICKS(100)); // Yield to prevent task watchdog timeout.
            wlStat = WiFi.STA.status();
          }
        }
      }
      if (wlStat != WL_CONNECTED) LOG_WRN("WiFi failed to connect to SSID: %s", ST_SSID);
    }
  } 

  if (!firstcall) wlStat = WiFi.STA.status(); // local change: was left at WL_NO_SSID_AVAIL, so the AP always started
#ifdef IS_ADBLOCKER
  // AdBlocker: start the hotspot only when needed - Eth+AP mode, no router configured (first-time
  // setup), or allowAP set and the network failed. A fallback hotspot must have a password: an open
  // one gave anyone in radio range the admin page whenever the router or cable was briefly down.
  bool provisioning = !ST_SSID[0] && !ethFallback;
  bool fallback = allowAP && (ethFallback || (ST_SSID[0] && wlStat != WL_CONNECTED));
  if (fallback && !provisioning && netMode != 2 && strlen(AP_Pass) < 8) {
    LOG_WRN("Fallback hotspot not started: set an AP Mode Wifi Password (8+ characters) to enable it");
    fallback = false;
  }
  if (netMode == 2 || provisioning || fallback) {
#else
  // Fallback to AP mode if STA connection failed or AP is explicitly allowed.
  if (allowAP ||
    wlStat == WL_NO_SSID_AVAIL ||
    wlStat == WL_CONNECT_FAILED ||
    wlStat == WL_DISCONNECTED ||
    wlStat == WL_IDLE_STATUS) {
#endif
    setWifiAP(); // Configure and start Access Point for provisioning or fallback access.
    // Fix Silent Initialization Failure: Verify AP actually started and has an IP.
    // This prevents waiting indefinitely for an IP that will never arrive if WiFi.softAP() fails.
    if (WiFi.getMode() == WIFI_AP || WiFi.getMode() == WIFI_AP_STA) {
      if (WiFi.softAPIP() != IPAddress(0, 0, 0, 0)) {
        APstarted = true;
      } else {
        LOG_WRN("WiFi AP start failed: No IP assigned");
      }
    } else {
      LOG_WRN("WiFi AP start failed: Mode not set to AP");
    }
  }
  
  // Start mDNS on ESP32-S3 / ESP32-P4 if the Station obtained a valid IP address.
#if CONFIG_IDF_TARGET_ESP32S3 || CONFIG_IDF_TARGET_ESP32P4
  if (netMode == 0) {
    if ((uint32_t)WiFi.localIP() != 0) {
      setupMdnsHost();
    }
  }
#endif

  // Ensure background ping task is active ONLY if Station mode achieved a connected state with a valid IP.
  if (wlStat == WL_CONNECTED && (uint32_t)WiFi.localIP() != 0) {
    if (pingHandle == NULL) startPing();
  }
  
  // Return true only if Station mode achieved a connected state or AP available
  return (wlStat == WL_CONNECTED || APstarted);
}

static void timeSyncCallback(struct timeval *tv) {
  // wait for local time to sync with NTP server
  LOG_INF("Time synced with NTP: %s, using timezone: %s", ntpServer, timezone);
  timeSynchronized = true;
  runStatusCheck(); // run checks waiting for a valid clock (e.g. HTTPS downloads) now, not at the next ping (~30 s)
}

// Helper to wait for network interface to become ready (synchronous barrier)
static bool waitForNetworkConnection(uint32_t timeoutMs) {
  uint32_t startWait = millis();
  while (millis() - startWait < timeoutMs) {
    // Check Ethernet first if it was attempted
    if (netMode > 0 && ETH.linkUp() && ETH.localIP() != IPAddress(0, 0, 0, 0)) {
      return true;
    }
    if (netMode != 1) {
      // Check WiFi STA
      if (WiFi.status() == WL_CONNECTED && WiFi.localIP() != IPAddress(0, 0, 0, 0)) {
        return true;
      }
      // Check WiFi AP (Network is ready as soon as AP is started and has an IP)
      if (WiFi.getMode() == WIFI_AP || WiFi.getMode() == WIFI_AP_STA) {
        if (WiFi.softAPIP() != IPAddress(0, 0, 0, 0)) {
          return true;
        }
      }
    }
    // Yield to FreeRTOS scheduler, prevent watchdog trigger
    vTaskDelay(pdMS_TO_TICKS(100)); 
  }
  return false;
}

bool startNetwork(bool firstcall) {
  // Start the configured Wi-Fi station or provisioning hotspot.
  bool res = false;
  if (firstcall) {
    netMode = 0;
    updateConfigVect("netMode", "0");
  }
  if (firstcall) Network.onEvent(onNetEvent);
  
  // Anti-pattern fix: Only configure Ethernet pins if Ethernet is actually requested
  if (netMode > 0) {
    predefEthPins();
  }

  bool networkReady = false;
  if (netMode > 0) {
    // Ethernet or Eth+AP
    if (startEth(firstcall)) {
      if (netMode == 1) {
        // Quiet mode: stop WiFi/BLE radios for RF silence (skip on P4 to avoid waking C6 via esp-hosted)
#if !CONFIG_IDF_TARGET_ESP32P4
        WiFi.mode(WIFI_OFF);
#ifdef APP_BT_ENABLED
        if (btStarted()) btStop();
#endif
#endif
        networkReady = true;
      }
    } else {
      LOG_WRN("Ethernet start failed, falling back to WiFi");
      if (!ethWaitLink) ETH.end(); // keep a started chip running to detect a later cable
      netMode = 0;
      ethFallback = true;
      // Anti-pattern fix: Only disable NAPT if WiFi AP mode is currently active
      if (WiFi.getMode() == WIFI_AP || WiFi.getMode() == WIFI_AP_STA) {
        WiFi.AP.enableNAPT(false);
      }
    }
  }

  // Wifi only / Eth fail / Eth + AP
  if (netMode == 2) allowAP = true;
  
  // connect wifi STA, or AP if router details not available
  if (!networkReady) {
    // Capture return value: startWifi returns true if STA connects OR AP starts successfully
    networkReady = startWifi(firstcall);
    if (!networkReady) {
      LOG_WRN("WiFi initialization failed (STA disconnected and AP failed to start)");
    }
  }
  
  // Anti-pattern fix: Enforce synchronous network readiness before starting dependent services
  if (networkReady) {
    const uint32_t networkTimeoutMs = 15000; // 15 seconds to acquire IP
    networkReady = waitForNetworkConnection(networkTimeoutMs);
    if (!networkReady) {
      LOG_WRN("Network connection timeout");
    }
  }

  // Web server start is a critical step for overall success
  bool webServerReady = false;
  bool isAPMode = (netMode != 1) && (WiFi.getMode() == WIFI_AP || WiFi.getMode() == WIFI_AP_STA);
  
  // always start the web server (binds all interfaces): a station that connects after
  // the boot timeout, or a cable plugged in later, must still reach the page
  (void)isAPMode;
  webServerReady = startWebServer();
  
#ifdef DEV_ONLY
  devCheck();
#endif
  
  if (webServerReady) {
    runStatusCheck();
    res = true;
	sntp_set_time_sync_notification_cb(timeSyncCallback);
    configTzTime(timezone, ntpServer);
  } else {
    snprintf(startupFailure, SF_LEN, STARTUP_FAIL "Failed to complete network setup");
    LOG_WRN("%s", startupFailure);
    res = false; // Preserve original behavior: failure here fails the whole function
  }
  
  if (res) {
    // Prevent infinite loop and watchdog reset by adding a bounded timeout
    const uint32_t maxWaitMs = 30000; // 30 seconds maximum wait time
    uint32_t startWait = millis();
    while (!dataFilesChecked) {
      if (millis() - startWait > maxWaitMs) {
        LOG_WRN("Timeout waiting for dataFilesChecked");
        res = false;
        break;
      }
      // Yield to FreeRTOS scheduler
      vTaskDelay(pdMS_TO_TICKS(100));
    }
  }
  if (res) LOG_INF("MAC Addr: %s", netMacAddress());
  return res;
}

static IPAddress netLocalIP() { return (netMode > 0) ? ETH.localIP() : WiFi.STA.localIP(); }
static IPAddress netGatewayIP() { return (netMode > 0) ? ETH.gatewayIP() : WiFi.STA.gatewayIP(); }
int netRSSI() { return (netMode == 1) ? 0 : WiFi.STA.RSSI(); }
bool netIsConnected() { return (netMode > 0) ? (ETH.linkUp() && ETH.localIP()) : (WiFi.STA.status() == WL_CONNECTED); }

const char* netMacAddress() {
  static char macStr[18];
  String mac = (netMode > 0) ? ETH.macAddress() : WiFi.STA.macAddress();
#ifdef ESPNOW_RECEIVER
  if (APstarted) mac = WiFi.AP.macAddress();
#endif
  strlcpy(macStr, mac.c_str(), sizeof(macStr));
  return macStr;
}

const char* formatIPstr(bool getAP) {
  // Rotating buffer pool supports up to 4 concurrent calls without data corruption
  static char localIP[4][16];
  static uint8_t idx = 0;
  char* buf = localIP[idx++ & 3];
  
  IPAddress ipLocal = getAP ? WiFi.AP.localIP() : netLocalIP();
  // snprintf prevents buffer overflow even if IP data is malformed
  snprintf(buf, sizeof(localIP[0]), "%u.%u.%u.%u", ipLocal[0], ipLocal[1], ipLocal[2], ipLocal[3]); 
  return buf;
}

void resetWatchDog(int wdIndex, uint32_t wdTimeout) {
  // customised watchdogs for particular tasks
  // ping task (0) used as watchdog in case of esp freeze
  static std::atomic<bool> watchDogStarted[4] = {false, false, false, false};
  
  // Prevent array out-of-bounds access
  if (wdIndex < 0 || wdIndex >= 4) {
    LOG_ERR("Invalid watchdog index: %d", wdIndex);
    return;
  }

  if (watchDogStarted[wdIndex].load(std::memory_order_relaxed)) {
    esp_task_wdt_reset();
  } else {
    // setup watchdog on first call for this index
    esp_task_wdt_config_t twdt_config = {
      .timeout_ms = wdTimeout,
      .idle_core_mask = (1 << portNUM_PROCESSORS) - 1,
      .trigger_panic = true, // panic abort on watchdog alert (contains wdt_isr)
    };
    
    // Reconfigure if the default Watchdog is already initialized by the system
    esp_err_t err = esp_task_wdt_reconfigure(&twdt_config);
    if (err == ESP_ERR_NOT_FOUND) {
      // TWDT is not initialized yet, initialize it
      err = esp_task_wdt_init(&twdt_config);
    }
    
    // ESP_ERR_INVALID_STATE from init means it was already initialized by another task or the system
    if (err == ESP_OK || err == ESP_ERR_INVALID_STATE) {
      // Subscribe the current task to the TWDT
      err = esp_task_wdt_add(NULL);
      if (err == ESP_OK || err == ESP_ERR_INVALID_STATE) {
        // ESP_ERR_INVALID_STATE means the task is already subscribed, which is safe to accept
        watchDogStarted[wdIndex].store(true, std::memory_order_relaxed);
        esp_task_wdt_reset();
        LOG_INF("WatchDog started for task: %s", pcTaskGetName(NULL));
      } else {
        LOG_ERR("WatchDog failed to add task: %s, error: 0x%X", pcTaskGetName(NULL), err);
      }
    } else {
      LOG_ERR("WatchDog failed to init/reconfigure for task: %s, error: 0x%X", pcTaskGetName(NULL), err);
    }
  }
}

static void pingSuccess(esp_ping_handle_t hdl, void *args) {
  //uint32_t elapsed_time;
  //esp_ping_get_profile(hdl, ESP_PING_PROF_TIMEGAP, &elapsed_time, sizeof(elapsed_time));
  if (DEBUG_MEM) {
    static uint32_t minStack = UINT32_MAX;
    uint32_t freeStack = (uint32_t)uxTaskGetStackHighWaterMark(NULL);
    if (freeStack < minStack) {
      minStack = freeStack;
      if (freeStack < MIN_STACK_FREE) LOG_WRN("Task ping stack space only: %lu", freeStack);
      else LOG_INF("Task ping stack space reduced to: %lu", freeStack);
    }
  }
  resetWatchDog(0, wifiTimeoutSecs * 1000 * 2);
  // crash-loop flag is now cleared by a 2 min uptime timer (utilsLog.cpp)
  if (pingFails) {
    if (pingFails != PING_FAIL_LINK_DOWN) LOG_INF("Gateway answers ping again");
    pingFails = 0;
  }
  runStatusCheck();
}

static void pingTimeout(esp_ping_handle_t hdl, void *args) {
  // a ping check is used because esp may maintain a connection to gateway which may be unuseable, which is detected by ping failure
  // but some routers may not respond to ping - https://github.com/s60sc/ESP32-CAM_MJPEG2SD/issues/221
  // so setting usePing to false ignores ping failure if connection still present
  resetWatchDog(0, wifiTimeoutSecs * 1000 * 2);
  // esp_eth / DHCP and the WiFi driver recover link and address by themselves; act only when the
  // problem persists, and on Ethernet never fall back to WiFi at runtime.
  const uint8_t maxFails = 10; // ~6 min at the default 30 s interval
  if (netMode > 0) {
    if (!ETH.linkUp()) {
      if (pingFails != PING_FAIL_LINK_DOWN) LOG_WRN("Ethernet link down, waiting for cable / switch");
      pingFails = PING_FAIL_LINK_DOWN;
    } else {
      if (pingFails == PING_FAIL_LINK_DOWN) pingFails = 0;
      if (!usePing && netIsConnected()) pingFails = 0; // router that ignores ping
      else if (++pingFails >= maxFails) {
        doRestart(netIsConnected() ? "Ethernet up but gateway unreachable" : "Ethernet link up but no IP address");
      } else LOG_WRN("Gateway not answering ping (%u/%u)", pingFails, maxFails);
    }
  } else if (ST_SSID[0]) {
    wl_status_t wStat = WiFi.STA.status();
    if (wStat != WL_CONNECTED) {
      if (++pingFails % 4 == 1) {
        LOG_WRN("WiFi not connected (%s), reconnecting ...", wifiStatusStr(wStat));
        WiFi.STA.reconnect();
      }
#ifdef IS_ADBLOCKER
      if (allowAP && !APstarted && strlen(AP_Pass) >= 8 && pingFails >= 4) setWifiAP(); // fallback hotspot
#endif
    } else if (usePing) {
      if (++pingFails >= 4) {
        LOG_WRN("Failed to ping gateway, reconnecting WiFi ...");
        WiFi.STA.reconnect();
        pingFails = 0;
      }
    } else pingFails = 0;
  }
  runStatusCheck();
}

static bool startPing() {
  IPAddress ipAddr = netGatewayIP();
  if (!ipAddr) return false; // don't start ping until gateway is known
  ip_addr_t pingDest; 
  IP_ADDR4(&pingDest, ipAddr[0], ipAddr[1], ipAddr[2], ipAddr[3]);
  esp_ping_config_t pingConfig = ESP_PING_DEFAULT_CONFIG();
  pingConfig.target_addr = pingDest;  
  pingConfig.count = ESP_PING_COUNT_INFINITE;
  pingConfig.interval_ms = wifiTimeoutSecs * 1000;
  pingConfig.timeout_ms = 5000;
  pingConfig.task_stack_size = PING_STACK_SIZE;
  pingConfig.task_prio = 1;
  // set ping task callback functions 
  esp_ping_callbacks_t cbs;
  cbs.on_ping_success = pingSuccess;
  cbs.on_ping_timeout = pingTimeout;
  cbs.on_ping_end = NULL; 
  cbs.cb_args = NULL;
  esp_ping_new_session(&pingConfig, &cbs, &pingHandle);
  esp_ping_start(pingHandle);
  LOG_INF("Started ping monitoring - %s", usePing ? "On" : "Off");
  debugMemory("startPing");
  return true;
}

void stopPing() {
  if (pingHandle != NULL) {
    esp_ping_stop(pingHandle);
    esp_ping_delete_session(pingHandle);
    pingHandle = NULL;
  }
}

#define EXT_IP_HOST "ipwho.is"
#define EXT_IP_PATH "/"
char extIP[MAX_IP_LEN] = "Not assigned"; // router external IP
bool doGetExtIP = true;

void getExtIP() {
#ifndef AUXILIARY
  // Get external IP address
  if (doGetExtIP && setExtIP) { 
    NetworkClient hclient;
    if (remoteServerConnect(hclient, EXT_IP_HOST, HTTP_PORT, GETEXTIP)) {
      HTTPClient http;
      int httpCode = HTTP_CODE_NOT_FOUND;
      if (http.begin(hclient, EXT_IP_HOST, HTTP_PORT, EXT_IP_PATH)) {
        httpCode = http.GET();
        if (httpCode == HTTP_CODE_OK) {
          String payload = http.getString();
          char jsonVal[FILE_NAME_LEN] = "";
          if (getJsonValue(payload.c_str(), "ip", jsonVal)) {
            if (strcmp(jsonVal, extIP)) {
              // external IP changed
              strncpy(extIP, jsonVal, sizeof(extIP) - 1);
              updateStatus("extIP", extIP);
              updateStatus("save", "0");
              externalAlert("External IP changed", extIP);
            } else LOG_INF("External IP: %s", extIP);
            setExtIP = false;
          } else LOG_WRN("'ip' field not present");
          
          if (getJsonValue(payload.c_str(), "latitude", jsonVal)) latLon[0] = atof(jsonVal);
          else LOG_WRN("'latitude' field not present");
          if (getJsonValue(payload.c_str(), "longitude", jsonVal)) latLon[1] = atof(jsonVal);
          else LOG_WRN("'longitude' field not present");
        } else LOG_WRN("External IP request failed, error: %d %s", httpCode, http.errorToString(httpCode).c_str());    
        
        if (httpCode != HTTP_CODE_OK) doGetExtIP = false;
        http.end();
      }
      remoteServerClose(hclient);
    }
  }
#endif // AUXILIARY
}


/************** generic NetworkClientSecure functions ******************/

#include <esp_crt_bundle.h>
extern const uint8_t x509_certificate_bundle_start[] __asm__("_binary_x509_crt_bundle_start");
extern const uint8_t x509_certificate_bundle_end[]   __asm__("_binary_x509_crt_bundle_end");

static uint8_t failCounts[REMFAILCNT] = {0};

void remoteServerClose(Client& client) {
  uint32_t startAttempt = millis();
  uint8_t dumpBuf[64];
  while (client.available() > 0 && (millis() - startAttempt < 1000)) client.read(dumpBuf, sizeof(dumpBuf));
  if (client.connected()) client.stop();
}

static bool checkFailureThreshold(const char* host, uint8_t idx) {
  // Check failure threshold
  if (failCounts[idx] >= MAX_FAIL) {
    if (failCounts[idx] == MAX_FAIL) {
      LOG_ERR("Abandon %s connection attempt until next rollover", host);
      failCounts[idx] = MAX_FAIL + 1;
    }
    return false;
  } 
  return true;
}

bool remoteServerConnect(Client& client, const char* host, uint16_t port, uint8_t idx) {
  if (client.connected()) return true;
  // first check remote server exists / is available
  NetworkClient tcp;
  bool ok = tcp.connect(host, port);
  tcp.stop();
  if (!ok) {
    LOG_WRN("Server %s not reachable", host);
    return false;
  }

  if (checkFailureThreshold(host, idx)) {
    // Connection loop
    uint32_t start = millis();
    while (!client.connected()) {
      if (client.connect(host, port)) break;
      if (millis() - start > (uint32_t)responseTimeoutSecs * 1000) break;
      delay(500); 
    }
    // Final status & error reporting
    if (client.connected()) {
      failCounts[idx] = 0;
      return true;
    }
    failCounts[idx]++;
    LOG_WRN("Failed to connect to %s", host);
  }
  return false;
}

static bool remoteServerConnectSec(NetworkClientSecure& client, const char* host, uint16_t port, uint8_t idx) {
  if (checkFailureThreshold(host, idx)) {
    // Additional operations for secure client
    if (timeSynchronized || !useSecure) {
      if (ESP.getFreeHeap() <= TLS_HEAP) {
        LOG_WRN("Insufficient heap %s for %s TLS session", fmtSize(ESP.getFreeHeap()), host);
        failCounts[idx]++;
        return false;
      }
      if (remoteServerConnect(static_cast<Client&>(client), host, port, idx)) return true;
      else {
        // failed to connect in allocated time
        // 'Memory allocation failed' indicates lack of heap space
        // 'Generic error' can indicate DNS failure
        char buf[100];
        int err = client.lastError(buf, sizeof(buf));
        LOG_WRN("Failed to %s connect to %s: Err %d: %s", useSecure ? "securely" : "insecurely", host, err, buf);
        return false;
      }
    } else LOG_WRN("Remote server certificate checks require a valid device datetime");
  }
  return false;
}

bool remoteServerConnect(NetworkClientSecure& client, const char* host, uint16_t port, const char* cert, uint8_t idx) {
  // Configure security using own public certs
  if (useSecure) client.setCACert(cert);
  else client.setInsecure(); 
  return remoteServerConnectSec(client, host, port, idx);
}

bool remoteServerConnect(NetworkClientSecure& client, const char* host, uint16_t port, uint8_t idx) {
  // Configure security using certs from IDF ESP x509 Certificate Bundle
  if (useSecure) client.setCACertBundle(x509_certificate_bundle_start, (size_t)(x509_certificate_bundle_end - x509_certificate_bundle_start)); 
  else client.setInsecure(); 
  return remoteServerConnectSec(client, host, port, idx);
}

void remoteServerReset() {
  // reset fail counts
  for (uint8_t i = 0; i < REMFAILCNT; i++) failCounts[i] = 0;
}


/* ===== externalDNS.cpp ===== */
#line 1 "externalDNS.cpp"
/* DNS server + forwarder
 *
 * asynchronous pass-through forwarder (replaces the serial, rebuild-the-answer design)
 *
 * Two raw lwIP UDP pcbs: dnsPcb (clients -> :53) and upPcb (one ephemeral port for all upstream
 * traffic). Their receive callbacks run in the lwIP thread and only copy each datagram into a
 * 128-slot PSRAM queue; dnsTask processes the queue and sends with udp_sendto() under the core
 * lock. This bypasses the lwIP socket receive mailbox, which holds only 6 datagrams and silently
 * dropped every query beyond the 6th in a burst (Wi-Fi aggregation delivers bursts).
 * - Blocked names get a synthesized answer (A 0.0.0.0, AAAA ::, other types NODATA).
 * - Everything else is forwarded unchanged (only the transaction ID is rewritten) and the
 *   upstream reply is relayed unchanged, so every record type, all addresses, CNAME chains
 *   and real TTLs reach the client.
 * - Many queries are in flight at once, so one slow or lost upstream reply no longer stalls
 *   every other client.
 * - Replies are cached in PSRAM (set-associative, keyed by question + EDNS/CD/DO flags),
 *   honouring the upstream TTL, with TTLs aged on every cache hit.
 * - Upstream: ST_ns1 then ST_ns2 on timeout/SERVFAIL; the primary is swapped after repeated
 *   timeouts. Client EDNS buffer size is clamped to 1232 because lwIP here cannot reassemble
 *   fragmented UDP. Non-EDNS clients get oversized answers trimmed to 512 bytes instead of TC.
 * - DNS rebinding protection: a public name whose answer contains a private / loopback / link-local
 *   address gets an empty answer instead (allow-list rebindOk, e.g. plex.direct).
 * The synchronous resolveDomainStatus() path is kept for the web UI's "Add Domain" check.
 */
//
// dateno1 2026
// s60sc 2026
// additional rework by PoloB12
#include <lwip/sockets.h>
#include <lwip/udp.h>
#include <lwip/pbuf.h>
#include <lwip/tcpip.h>

#define DNS_DEFAULT_PORT   53
#define MAX_HOSTNAME       256    // longest name we accept from clients
#define RESOLVE_TIMEOUT_MS 2000   // synchronous path, per upstream server
#define MAX_PKT            1500   // receive buffer, one ethernet frame
#define EDNS_MAX           1232   // max EDNS UDP payload advertised upstream (no IP reassembly)
#define PLAIN_MAX          512    // reply limit for clients without EDNS
#define MAX_PENDING        128    // concurrent upstream queries (match RXQ_LEN, else bursts get SERVFAIL)
#define RXQ_LEN            128    // received datagrams waiting for dnsTask (64 dropped bursts > 64 on Ethernet)
#define QUERY_MAX          540    // stored forwarded query (client query + added OPT)
#define UP_TIMEOUT_MS      2000   // per upstream attempt
#define UP_TRIES           2      // attempts per query (primary, then other server)
#define SWAP_AFTER         3      // consecutive timeouts before swapping primary server
#define UP_REBIND_COOLDOWN_MS 15000 // min interval between upstream UDP socket rebinds
#if CONFIG_IDF_TARGET_ESP32
#define CACHE_SLOTS        128     // ESP32 usually have 4MB PSRAM
#else
#define CACHE_SLOTS        1024   // power of 2
#endif
#define CACHE_WAYS         4
#define CACHE_DATA         500    // largest cached reply
#define TTL_MIN            5      // do not cache shorter TTLs (s)
#define TTL_MAX            3600   // cap positive TTL (s)
#define NEG_TTL_MAX        120    // cap NXDOMAIN / NODATA TTL (s)
#define NODATA_TTL         30     // negative answer without SOA (s)
#define SYNTH_TTL          60     // TTL of synthesized answers (s)
#define PAUSE_TTL          30     // max TTL for blocklisted names answered during a pause (s)

#define TYPE_A    1
#define TYPE_AAAA 28
#define TYPE_OPT  41

typedef struct {
  uint32_t ip;          // network order
  uint16_t port;        // host order
} Peer;

#define KF_EDNS 1
#define KF_CD   2
#define KF_DO   4
#define KF_NORD 8   // RD=0 queries get a different answer, keep them out of the RD=1 entry

typedef struct {
  bool used;
  uint8_t tries;
  uint8_t srv;          // index of server last sent to
  uint8_t keyFlags;
  bool addedOpt;        // OPT appended by us for a non-EDNS client after a truncated reply
  bool capTtl;          // blocklisted name forwarded during a pause: keep client caching short
  uint16_t upId, cliId;
  uint16_t qlen, qEnd;
  uint32_t deadline;
  uint32_t hash;
  uint32_t srvAddr;     // network order, address the query was sent to
  Peer cli;
  uint8_t query[QUERY_MAX];
} Pending;

typedef struct {
  uint32_t hash;
  uint32_t stored;      // millis() when stored
  uint32_t expiry;      // millis() when stale
  uint16_t len, qEnd;   // len 0 = empty slot
  uint8_t data[CACHE_DATA];
} CacheSlot;

typedef struct {
  uint16_t len;
  uint8_t fromUpstream;
  Peer from;
  uint8_t data[MAX_PKT];
} RxSlot;

static struct udp_pcb* dnsPcb = NULL;
static struct udp_pcb* upPcb = NULL;
static RxSlot* rxSlots = NULL;
static QueueHandle_t rxQueue = NULL;   // indices of filled slots
static QueueHandle_t freeQueue = NULL; // indices of free slots
static volatile uint32_t statDropped = 0;
static volatile uint32_t statRefused = 0; // queries from non-local addresses ignored
static Pending* pending = NULL;
static CacheSlot* cache = NULL;
static uint8_t primarySrv = 0;
static uint8_t srvTimeouts[2] = {0, 0};
static uint32_t statQueries = 0, statHits = 0, statForwarded = 0, statTimeouts = 0, statRebind = 0;
#define DNS_CLIENT_SLOTS 16
#define DNS_CLIENT_WINDOW_MS (5UL * 60UL * 1000UL)
struct DnsClientStat {
  uint32_t ip;
  uint32_t queries;
  uint32_t blocked;
  uint32_t lastSeenMs;
};
static DnsClientStat dnsClients[DNS_CLIENT_SLOTS] = {};
static portMUX_TYPE dnsClientMux = portMUX_INITIALIZER_UNLOCKED;
bool rebindProtect = true;
char rebindAllow[IN_FILE_NAME_LEN] = "plex.direct";
static uint8_t txbuf[MAX_PKT];
static uint8_t swapCount = 0;
static uint32_t lastRebindMs = 0;
static struct udp_pcb* udpOpen(uint16_t port, void* arg);

static void noteDnsClient(uint32_t ip) {
  const uint32_t now = millis();
  portENTER_CRITICAL(&dnsClientMux);
  DnsClientStat* entry = NULL;
  DnsClientStat* oldest = dnsClients;
  for (DnsClientStat& client : dnsClients) {
    if (client.queries && client.ip == ip) {
      entry = &client;
      break;
    }
    if (!client.queries) oldest = &client;
    else if (oldest->queries && (uint32_t)(now - client.lastSeenMs) > (uint32_t)(now - oldest->lastSeenMs)) oldest = &client;
  }
  if (!entry) {
    entry = oldest;
    *entry = {ip, 0, 0, now};
  }
  entry->queries++;
  entry->lastSeenMs = now;
  portEXIT_CRITICAL(&dnsClientMux);
}

static void noteDnsClientBlocked(uint32_t ip) {
  portENTER_CRITICAL(&dnsClientMux);
  for (DnsClientStat& client : dnsClients) {
    if (client.queries && client.ip == ip) {
      client.blocked++;
      break;
    }
  }
  portEXIT_CRITICAL(&dnsClientMux);
}

static void rebindUpstreamPcb() {
  // Rebind helper & serverTimedOut()
  uint32_t now = millis();
  if (now - lastRebindMs < UP_REBIND_COOLDOWN_MS) return;
  lastRebindMs = now;
  uint16_t oldPort = 0, newPort = 0;
  LOCK_TCPIP_CORE();
  struct udp_pcb* next = udpOpen(0, (void*)1);
  if (next) {
    if (upPcb) {
      oldPort = upPcb->local_port;
      udp_remove(upPcb);
    }
    upPcb = next;
    newPort = upPcb->local_port;
  }
  UNLOCK_TCPIP_CORE();
  if (next) {
    srvTimeouts[0] = 0;
    srvTimeouts[1] = 0;
    swapCount = 0;
    LOG_WRN("Rebound DNS upstream UDP socket (port %u -> %u) after repeated timeouts", oldPort, newPort);
  }
}

static void udpSend(struct udp_pcb* pcb, const uint8_t* data, int len, const Peer* to) {
  // send from dnsTask: raw API needs the lwIP core lock
  struct pbuf* pb = pbuf_alloc(PBUF_TRANSPORT, len, PBUF_RAM);
  if (!pb) return;
  pbuf_take(pb, data, len);
  ip_addr_t dst;
  ip_addr_set_ip4_u32(&dst, to->ip);
  LOCK_TCPIP_CORE();
  udp_sendto(pcb, pb, &dst, to->port);
  UNLOCK_TCPIP_CORE();
  pbuf_free(pb);
}

static inline void sendClient(const uint8_t* data, int len, const Peer* cli) { udpSend(dnsPcb, data, len, cli); }

/************************ packet helpers **************************/

static inline uint16_t rd16(const uint8_t* p) { return ((uint16_t)p[0] << 8) | p[1]; }
static inline void wr16(uint8_t* p, uint16_t v) { p[0] = v >> 8; p[1] = v & 0xFF; }
static inline uint32_t rd32(const uint8_t* p) { return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3]; }
static inline void wr32(uint8_t* p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }

/* Parse the QNAME starting at 'offset' into dotted text form.
 * Returns offset just past the terminating root label, or -1 on malformed
 * input (overrun, compression pointer, empty). Bounds-checked throughout. */
int parseDNSname(uint8_t *packet, int offset, char *out, int outSize, int pktLen) {
  int i = 0;
  while (offset < pktLen && packet[offset] != 0) {
    int len = packet[offset++];
    if ((len & 0xC0) == 0xC0) return -1;      // pointers illegal in question section
    if (offset + len > pktLen) return -1;
    if (i + len + 2 >= outSize) return -1;    // reserve room for '.' + NUL
    for (int j = 0; j < len; j++) out[i++] = packet[offset++];
    out[i++] = '.';
  }
  if (i == 0 || offset >= pktLen) return -1;  // empty/unterminated name
  out[i - 1] = '\0';                          // strip trailing dot
  return offset + 1;
}

static int skipName(const uint8_t* p, int off, int len) {
  // skip a possibly compressed name, return offset after it or -1
  while (off < len) {
    uint8_t l = p[off];
    if (l == 0) return off + 1;
    if ((l & 0xC0) == 0xC0) return (off + 2 <= len) ? off + 2 : -1;
    if (l & 0xC0) return -1;
    off += l + 1;
  }
  return -1;
}

static int questionEnd(const uint8_t* p, int len) {
  // offset after the single question, or -1
  if (len < 12 || rd16(p + 4) != 1) return -1;
  int off = skipName(p, 12, len);
  if (off < 0 || off + 4 > len) return -1;
  return off + 4;
}

static int rrAt(const uint8_t* p, int off, int len, int* typeOff) {
  // resource record at off: *typeOff = offset of its TYPE field, returns offset after it or -1
  off = skipName(p, off, len);
  if (off < 0 || off + 10 > len) return -1;
  *typeOff = off;
  off += 10 + rd16(p + off + 8);
  return (off <= len) ? off : -1;
}

static inline int rrTotal(const uint8_t* p) { return rd16(p + 6) + rd16(p + 8) + rd16(p + 10); }

static uint32_t keyHash(const uint8_t* p, int qEnd, uint8_t flags) {
  // FNV-1a over lowercased name, exact qtype/qclass, key flags
  uint32_t h = 2166136261u;
  for (int i = 12; i < qEnd; i++) {
    uint8_t c = p[i];
    if (i < qEnd - 4 && c >= 'A' && c <= 'Z') c += 32;
    h = (h ^ c) * 16777619u;
  }
  return (h ^ flags) * 16777619u;
}

static bool sameQuestion(const uint8_t* a, int aEnd, const uint8_t* b, int bEnd) {
  if (aEnd != bEnd) return false;
  for (int i = 12; i < aEnd - 4; i++) if (tolower(a[i]) != tolower(b[i])) return false;
  return !memcmp(a + aEnd - 4, b + bEnd - 4, 4);
}

static int findOpt(const uint8_t* p, int len, int qEnd) {
  // offset of the OPT record's TYPE field, -1 if none, -2 if malformed
  int total = rrTotal(p), off = qEnd, t;
  for (int i = 0; i < total; i++) {
    off = rrAt(p, off, len, &t);
    if (off < 0) return -2;
    if (rd16(p + t) == TYPE_OPT) return t;
  }
  return -1;
}

/************************ synthesized replies **************************/

static int replyHeader(const uint8_t* q, int qEnd, uint8_t* tx, uint8_t rcode, uint16_t ancount) {
  // header + question copied from query, response flags, no OPT
  memcpy(tx, q, qEnd);
  tx[2] = 0x80 | (q[2] & 0x01);               // QR, keep RD
  tx[3] = 0x80 | (rcode & 0x0F);              // RA
  wr16(tx + 4, 1);
  wr16(tx + 6, ancount);
  wr16(tx + 8, 0);
  wr16(tx + 10, 0);
  return qEnd;
}

static int appendAddr(uint8_t* tx, int off, uint16_t type, const uint8_t* addr) {
  int alen = (type == TYPE_A) ? 4 : 16;
  tx[off++] = 0xC0; tx[off++] = 0x0C;         // pointer to question name
  wr16(tx + off, type); off += 2;
  wr16(tx + off, 1); off += 2;                // CLASS IN
  wr32(tx + off, SYNTH_TTL); off += 4;
  wr16(tx + off, alen); off += 2;
  memcpy(tx + off, addr, alen);
  return off + alen;
}

static int synthAddress(const uint8_t* q, int qEnd, uint16_t qtype, uint8_t* tx, const uint8_t* v4, const uint8_t* v6) {
  // A / AAAA answer, any other type NODATA
  bool isAddr = (qtype == TYPE_A || qtype == TYPE_AAAA);
  int off = replyHeader(q, qEnd, tx, 0, isAddr ? 1 : 0);
  if (isAddr) off = appendAddr(tx, off, qtype, qtype == TYPE_A ? v4 : v6);
  return off;
}

static void sendError(const uint8_t* q, int qEnd, const Peer* cli, uint8_t rcode) {
  uint8_t tx[QUERY_MAX];
  int len = (qEnd > 0 && qEnd <= (int)sizeof(tx)) ? replyHeader(q, qEnd, tx, rcode, 0) : 0;
  if (!len) {
    // no usable question: header only
    memcpy(tx, q, 12);
    tx[2] = 0x80 | (q[2] & 0x79);             // QR, keep opcode + RD
    tx[3] = 0x80 | rcode;
    memset(tx + 4, 0, 8);
    len = 12;
  }
  sendClient(tx, len, cli);
}

static bool isLocalName(const char* host) {
  size_t n = strlen(host);
  if (strstr(host, "wpad") == host) return true;
  if (n >= 5 && !strcmp(host + n - 5, ".home")) return true;
  if (n >= 6 && !strcmp(host + n - 6, ".local")) return true;
  return false;
}

/************************ rebinding protection **************************/

static bool isPrivate4(const uint8_t* a) {
  return a[0] == 0 || a[0] == 10 || a[0] == 127 || (a[0] == 169 && a[1] == 254) ||
         (a[0] == 172 && (a[1] & 0xF0) == 16) || (a[0] == 192 && a[1] == 168);
}

static bool isPrivate6(const uint8_t* a) {
  static const uint8_t mapped[12] = {0,0,0,0,0,0,0,0,0,0,0xFF,0xFF};
  bool lowZero = true;
  for (int i = 0; i < 15; i++) if (a[i]) { lowZero = false; break; }
  if (lowZero && a[15] <= 1) return true;                    // :: and ::1
  if ((a[0] & 0xFE) == 0xFC) return true;                    // fc00::/7 unique local
  if (a[0] == 0xFE && (a[1] & 0xC0) == 0x80) return true;    // fe80::/10 link local
  if (!memcmp(a, mapped, 12)) return isPrivate4(a + 12);     // ::ffff:a.b.c.d
  return false;
}

static bool rebindAllowed(const char* name) {
  // name equals or is a subdomain of an entry in rebindAllow
  size_t n = strlen(name);
  const char* e = rebindAllow;
  while (*e) {
    while (*e == ' ') e++;                                  // tolerate "a, b"
    const char* end = strchr(e, ',');
    size_t el = end ? (size_t)(end - e) : strlen(e);
    while (el && e[el - 1] == ' ') el--;
    if (el && el <= n && !strncasecmp(name + n - el, e, el) && (el == n || name[n - el - 1] == '.')) return true;
    if (!end) break;
    e = end + 1;
  }
  return false;
}

static bool hasPrivateAnswer(const uint8_t* r, int len, int qEnd) {
  int an = rd16(r + 6), off = qEnd, t;
  for (int i = 0; i < an; i++) {
    off = rrAt(r, off, len, &t);
    if (off < 0) return false;
    uint16_t type = rd16(r + t), rdl = rd16(r + t + 8);
    if (type == TYPE_A && rdl == 4 && isPrivate4(r + t + 10)) return true;
    if (type == TYPE_AAAA && rdl == 16 && isPrivate6(r + t + 10)) return true;
  }
  return false;
}

/************************ cache **************************/

static bool dnsCacheLogged = false;

void dnsCacheInit() {
  // called from appSetup() before the blocklist claims the remaining PSRAM
  if (!cache) cache = (CacheSlot*)ps_calloc(CACHE_SLOTS, sizeof(CacheSlot));
  if (!pending) pending = (Pending*)ps_calloc(MAX_PENDING, sizeof(Pending));
  if (!rxSlots) {
    rxSlots = (RxSlot*)ps_calloc(RXQ_LEN, sizeof(RxSlot));
    rxQueue = xQueueCreate(RXQ_LEN, sizeof(uint16_t));
    freeQueue = xQueueCreate(RXQ_LEN, sizeof(uint16_t));
    if (rxSlots && rxQueue && freeQueue) for (uint16_t i = 0; i < RXQ_LEN; i++) xQueueSend(freeQueue, &i, 0);
  }
  if (dnsCacheLogged) return;                 // log once
  dnsCacheLogged = true;
  if (cache) LOG_INF("DNS cache: %d entries (%s PSRAM)", CACHE_SLOTS, fmtSize(CACHE_SLOTS * sizeof(CacheSlot)));
  else LOG_WRN("DNS cache not allocated, running without cache");
}

static uint32_t replyTtl(const uint8_t* p, int len, int qEnd) {
  // TTL to cache a reply for (s), 0 = do not cache
  uint8_t rcode = p[3] & 0x0F;
  if ((p[2] & 0x02) || (rcode != 0 && rcode != 3)) return 0;   // truncated or error
  int an = rd16(p + 6), ns = rd16(p + 8), total = rrTotal(p), off = qEnd, t;
  uint32_t minTtl = UINT32_MAX;
  for (int i = 0; i < total; i++) {
    off = rrAt(p, off, len, &t);
    if (off < 0) return 0;
    uint16_t type = rd16(p + t);
    if (type == TYPE_OPT) {
      if (rd16(p + t + 8)) return 0;          // OPT carries options (e.g. cookies): client specific
      if (p[t + 4] || p[t + 5]) return 0;     // extended RCODE (eg BADVERS) / EDNS version != 0
      continue;
    }
    if (i < an + ns && rd32(p + t + 4) < minTtl) minTtl = rd32(p + t + 4);
  }
  bool negative = (rcode == 3 || an == 0);
  if (minTtl == UINT32_MAX) minTtl = NODATA_TTL;
  uint32_t cap = negative ? NEG_TTL_MAX : TTL_MAX;
  if (minTtl > cap) minTtl = cap;
  return (minTtl < TTL_MIN) ? 0 : minTtl;
}

static void capTtls(uint8_t* p, int len, int qEnd, uint32_t maxTtl) {
  int total = rrTotal(p), off = qEnd, t;
  for (int i = 0; i < total; i++) {
    off = rrAt(p, off, len, &t);
    if (off < 0) return;
    if (rd16(p + t) != TYPE_OPT && rd32(p + t + 4) > maxTtl) wr32(p + t + 4, maxTtl);
  }
}

static void ageTtls(uint8_t* p, int len, int qEnd, uint32_t elapsed) {
  int total = rrTotal(p), off = qEnd, t;
  for (int i = 0; i < total; i++) {
    off = rrAt(p, off, len, &t);
    if (off < 0) return;
    if (rd16(p + t) == TYPE_OPT) continue;    // OPT 'TTL' holds flags
    uint32_t ttl = rd32(p + t + 4);
    wr32(p + t + 4, ttl > elapsed ? ttl - elapsed : 0);
  }
}

static int cacheGet(uint32_t hash, const uint8_t* q, int qEnd, uint8_t* tx) {
  // copy a fresh cached reply into tx with the client's ID + question and aged TTLs, return length or 0
  if (!cache) return 0;
  uint32_t now = millis();
  CacheSlot* b = cache + (hash & (CACHE_SLOTS / CACHE_WAYS - 1)) * CACHE_WAYS;
  for (int w = 0; w < CACHE_WAYS; w++) {
    CacheSlot* s = b + w;
    if (!s->len || s->hash != hash) continue;
    if ((int32_t)(now - s->expiry) >= 0) { s->len = 0; continue; }
    if (!sameQuestion(s->data, s->qEnd, q, qEnd)) continue;
    memcpy(tx, s->data, s->len);
    memcpy(tx, q, 2);                         // client's transaction ID
    memcpy(tx + 12, q + 12, qEnd - 12);       // client's question (case as sent)
    ageTtls(tx, s->len, qEnd, (now - s->stored) / 1000);
    return s->len;
  }
  return 0;
}

static void cachePut(uint32_t hash, const uint8_t* r, int len, int qEnd) {
  if (!cache || len > CACHE_DATA) return;
  uint32_t ttl = replyTtl(r, len, qEnd);
  if (!ttl) return;
  uint32_t now = millis();
  CacheSlot* b = cache + (hash & (CACHE_SLOTS / CACHE_WAYS - 1)) * CACHE_WAYS;
  CacheSlot* victim = b;
  for (int w = 0; w < CACHE_WAYS; w++) {
    CacheSlot* s = b + w;
    if (s->len && s->hash == hash && sameQuestion(s->data, s->qEnd, r, qEnd)) { victim = s; break; } // refresh
    if (!s->len || (int32_t)(now - s->expiry) >= 0) { victim = s; continue; }                       // free / stale
    if (victim->len && (int32_t)(now - victim->expiry) < 0 && (int32_t)(s->expiry - victim->expiry) < 0) victim = s; // soonest to expire
  }
  memcpy(victim->data, r, len);
  victim->hash = hash;
  victim->len = len;
  victim->qEnd = qEnd;
  victim->stored = now;
  victim->expiry = now + ttl * 1000;
}

/************************ upstream **************************/

static bool serverAddr(int idx, uint32_t* addr) {
  const char* s = idx ? ST_ns2 : ST_ns1;
  IPAddress ip;
  if (!s[0] || !ip.fromString(s)) return false;
  *addr = (uint32_t)ip;
  return true;
}

static bool sendUpstream(Pending* p, int srv) {
  uint32_t addr;
  if (!serverAddr(srv, &addr)) {
    srv = 1 - srv;
    if (!serverAddr(srv, &addr)) return false;
  }
  Peer dst = {addr, DNS_DEFAULT_PORT};
  p->srv = srv;
  p->srvAddr = addr;
  p->tries++;
  p->deadline = millis() + UP_TIMEOUT_MS;
  udpSend(upPcb, p->query, p->qlen, &dst);
  return true;
}

static int otherServer(int srv) {
  uint32_t addr;
  return serverAddr(1 - srv, &addr) ? 1 - srv : srv;
}

static void failPending(Pending* p) {
  // no upstream answer: SERVFAIL to client
  wr16(p->query, p->cliId);
  sendError(p->query, p->qEnd, &p->cli, 2);
  p->used = false;
}

static void serverTimedOut(int srv) {
  statTimeouts++;
  if (srvTimeouts[srv] < 255) srvTimeouts[srv]++;
  bool hasAlt = otherServer(srv) != srv;
  if (srv == primarySrv && srvTimeouts[srv] >= SWAP_AFTER) {
    if (hasAlt) {
      primarySrv = 1 - srv;
      srvTimeouts[primarySrv] = 0;
      if (swapCount < 255) swapCount++;
      LOG_WRN("DNS upstream %s not responding, switching to %s", srv ? ST_ns2 : ST_ns1, primarySrv ? ST_ns2 : ST_ns1);
      if (swapCount >= 2) rebindUpstreamPcb();
    } else {
      rebindUpstreamPcb();
    }
  }
}

static void checkTimeouts() {
  uint32_t now = millis();
  for (int i = 0; i < MAX_PENDING; i++) {
    Pending* p = pending + i;
    if (!p->used || (int32_t)(now - p->deadline) < 0) continue;
    serverTimedOut(p->srv);
    if (p->tries >= UP_TRIES || !sendUpstream(p, otherServer(p->srv))) failPending(p);
  }
}

static uint16_t newUpId() {
  for (;;) {
    uint16_t id = (uint16_t)esp_random();
    bool clash = false;
    for (int i = 0; i < MAX_PENDING && !clash; i++) clash = pending[i].used && pending[i].upId == id;
    if (!clash) return id;
  }
}

static int trimAnswers(uint8_t* p, int len, int qEnd, int maxLen) {
  // keep as many whole answer records as fit, drop authority/additional, return new length or 0
  int an = rd16(p + 6), off = qEnd, keep = 0, end = qEnd, t;
  for (int i = 0; i < an; i++) {
    off = rrAt(p, off, len, &t);
    if (off < 0 || off > maxLen) break;
    end = off;
    keep++;
  }
  if (!keep) return 0;
  wr16(p + 6, keep);
  wr16(p + 8, 0);
  wr16(p + 10, 0);
  p[2] &= ~0x02;                              // clear TC
  return end;
}

static void handleUpstream(uint8_t* r, int len, const Peer* from) {
  if (len < 12 || !(r[2] & 0x80) || from->port != DNS_DEFAULT_PORT) return;
  uint16_t id = rd16(r);
  Pending* p = NULL;
  for (int i = 0; i < MAX_PENDING; i++) {
    if (pending[i].used && pending[i].upId == id) { p = pending + i; break; }
  }
  if (!p || from->ip != p->srvAddr) return;          // unknown or spoofed
  int qEnd = questionEnd(r, len);
  if (qEnd < 0 || !sameQuestion(r, qEnd, p->query, p->qEnd)) return;
  srvTimeouts[p->srv] = 0;
  swapCount = 0;

  uint8_t rcode = r[3] & 0x0F;
  if ((rcode == 2 || rcode == 5) && p->tries < UP_TRIES && otherServer(p->srv) != p->srv) {
    if (sendUpstream(p, otherServer(p->srv))) return;             // SERVFAIL/REFUSED: try other server
  }
  bool truncated = r[2] & 0x02;
  if (truncated && !(p->keyFlags & KF_EDNS) && !p->addedOpt && p->qlen + 11 <= QUERY_MAX) {
    // non-EDNS client: ask again with EDNS, then trim the full answer to 512 bytes
    uint8_t* q = p->query + p->qlen;
    q[0] = 0; wr16(q + 1, TYPE_OPT); wr16(q + 3, EDNS_MAX); wr32(q + 5, 0); wr16(q + 9, 0);
    p->qlen += 11;
    wr16(p->query + 10, rd16(p->query + 10) + 1);
    p->addedOpt = true;
    p->upId = newUpId();
    wr16(p->query, p->upId);
    p->tries = 0;
    if (sendUpstream(p, p->srv)) return;
    failPending(p);
    return;
  }
  if (p->addedOpt && len > PLAIN_MAX) {
    int trimmed = trimAnswers(r, len, qEnd, PLAIN_MAX);
    if (!trimmed) { failPending(p); return; }
    len = trimmed;
  } else if (p->addedOpt) {
    // strip our OPT: keep answer + authority only
    int an = rd16(r + 6), ns = rd16(r + 8), off = qEnd, t;
    for (int i = 0; i < an + ns && off >= 0; i++) off = rrAt(r, off, len, &t);
    if (off > 0) { len = off; wr16(r + 10, 0); }
  }
  if (rebindProtect && hasPrivateAnswer(r, len, qEnd)) {
    char name[MAX_HOSTNAME];
    if (parseDNSname(p->query, 12, name, sizeof(name), p->qlen) > 0 && !rebindAllowed(name)) {
      statRebind++;
      LOG_INF("DNS rebinding blocked: %s resolves to a private address", name);
      r[3] &= 0xF0;                                      // NOERROR, keep RA/AD/CD
      wr16(r + 6, 0); wr16(r + 8, 0); wr16(r + 10, 0);  // empty answer (cached as NODATA)
      len = qEnd;
    }
  }
  if (p->capTtl) capTtls(r, len, qEnd, PAUSE_TTL);   // not cached: blocked again when the pause ends
  else cachePut(p->hash, r, len, qEnd);
  wr16(r, p->cliId);
  memcpy(r + 12, p->query + 12, qEnd - 12);                       // client's question casing
  sendClient(r, len, &p->cli);
  p->used = false;
}

/************************ client queries **************************/

static void handleClient(uint8_t* q, int len, const Peer* cli) {
  if (len < 12 || (q[2] & 0x80)) return;                          // too short or not a query
  statQueries++;
  uint8_t opcode = (q[2] >> 3) & 0x0F;
  int qEnd = questionEnd(q, len);
  if (opcode != 0) { sendError(q, qEnd, cli, 4); return; }        // NOTIMP
  char domain[MAX_HOSTNAME];
  if (qEnd < 0 || parseDNSname(q, 12, domain, sizeof(domain), len) < 0) { sendError(q, -1, cli, 1); return; } // FORMERR
  noteDnsClient(cli->ip);
  for (char* c = domain; *c; c++) *c = (char)tolower((unsigned char)*c);
  uint16_t qtype = rd16(q + qEnd - 4);

  static const uint8_t zero[16] = {0};
  if (!strcmp(domain, "localhost")) {                             // RFC 6761
    static const uint8_t lo4[4] = {127, 0, 0, 1};
    static const uint8_t lo6[16] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1};
    int n = synthAddress(q, qEnd, qtype, txbuf, lo4, lo6);
    sendClient(txbuf, n, cli);
    return;
  }
  bool pausedHit = false;
  if (isDomainBlocked(domain, &pausedHit)) {
    noteDnsClientBlocked(cli->ip);
    LOG_VRB("Q '%s' type=%u -> blocked", domain, qtype);
    int n = synthAddress(q, qEnd, qtype, txbuf, zero, zero);
    sendClient(txbuf, n, cli);
    return;
  }
  if (isLocalName(domain)) { sendError(q, qEnd, cli, 3); return; } // local discovery names: NXDOMAIN

  // cache key flags; clamp advertised EDNS size so replies fit one unfragmented packet
  uint8_t flags = (q[3] & 0x10) ? KF_CD : 0;
  if (!(q[2] & 0x01)) flags |= KF_NORD;
  int opt = findOpt(q, len, qEnd);
  if (opt == -2) { sendError(q, qEnd, cli, 1); return; }
  if (opt >= 0) {
    flags |= KF_EDNS;
    if (rd16(q + opt + 6) & 0x8000) flags |= KF_DO;
    if (rd16(q + opt + 2) > EDNS_MAX) wr16(q + opt + 2, EDNS_MAX);
  }
  uint32_t hash = keyHash(q, qEnd, flags);
  int n = pausedHit ? 0 : cacheGet(hash, q, qEnd, txbuf);   // paused listed names: always fresh, short TTL
  if (n) {
    statHits++;
    LOG_VRB("Q '%s' type=%u -> cache", domain, qtype);
    sendClient(txbuf, n, cli);
    return;
  }

  uint16_t cliId = rd16(q);
  Pending* slot = NULL;
  for (int i = 0; i < MAX_PENDING; i++) {
    Pending* p = pending + i;
    if (!p->used) { if (!slot) slot = p; continue; }
    if (p->cliId == cliId && p->cli.ip == cli->ip && p->cli.port == cli->port) return; // retransmission
  }
  if (!slot || len > QUERY_MAX - 11) { sendError(q, qEnd, cli, 2); return; }  // overloaded / oversized: SERVFAIL

  memset(slot, 0, offsetof(Pending, query));
  memcpy(slot->query, q, len);
  slot->qlen = len;
  slot->qEnd = qEnd;
  slot->cliId = cliId;
  slot->cli = *cli;
  slot->hash = hash;
  slot->keyFlags = flags;
  slot->capTtl = pausedHit;
  slot->upId = newUpId();
  wr16(slot->query, slot->upId);
  slot->used = true;
  LOG_VRB("Q '%s' type=%u -> forward", domain, qtype);
  statForwarded++;
  if (!sendUpstream(slot, primarySrv)) failPending(slot);
}

/************************ task **************************/

static bool localClient(const ip_addr_t* addr) {
  // only answer clients in private / link-local / CGNAT ranges, so a forwarded or
  // exposed port 53 cannot be used as an open resolver (amplification) from the internet
  uint32_t ip = ip4_addr_get_u32(ip_2_ip4(addr));
  const uint8_t* a = (const uint8_t*)&ip;
  return isPrivate4(a) || (a[0] == 100 && (a[1] & 0xC0) == 64);
}

static void udpRecv(void* arg, struct udp_pcb* pcb, struct pbuf* p, const ip_addr_t* addr, u16_t port) {
  // lwIP thread: copy datagram into a free slot and hand it to dnsTask, never block
  uint16_t idx;
  if (IP_IS_V4(addr) && !arg && !localClient(addr)) statRefused++;
  else if (IP_IS_V4(addr) && p->tot_len <= MAX_PKT && xQueueReceive(freeQueue, &idx, 0) == pdTRUE) {
    RxSlot* s = rxSlots + idx;
    s->len = pbuf_copy_partial(p, s->data, p->tot_len, 0);
    s->fromUpstream = (arg != NULL);
    s->from.ip = ip4_addr_get_u32(ip_2_ip4(addr));
    s->from.port = port;
    xQueueSend(rxQueue, &idx, 0);
  } else statDropped++;
  pbuf_free(p);
}

static void dnsTask(void *parameter) {
  uint32_t lastSweep = millis();
  uint8_t burst = 0;
  for (;;) {
    uint16_t idx;
    if (xQueueReceive(rxQueue, &idx, pdMS_TO_TICKS(100)) == pdTRUE) {
      RxSlot* s = rxSlots + idx;
      if (s->fromUpstream) handleUpstream(s->data, s->len, &s->from);
      else handleClient(s->data, s->len, &s->from);
      xQueueSend(freeQueue, &idx, 0);
      // under a sustained flood let the idle task run, else the task watchdog
      // (idle tasks of both cores, 60 s) resets the device
      if (++burst >= 64) { burst = 0; vTaskDelay(1); }
    } else burst = 0;
    if (millis() - lastSweep >= 50) {
      lastSweep = millis();
      checkTimeouts();
    }
  }
}

void dnsStats() {
  uint32_t inFlight = 0;
  if (pending) for (int i = 0; i < MAX_PENDING; i++) if (pending[i].used) inFlight++;
  LOG_INF("DNS: %lu queries, %lu cache hits (%lu%%), %lu forwarded, %lu in flight, upstream %s",
          statQueries, statHits, statQueries ? statHits * 100 / statQueries : 0, statForwarded, inFlight,
          primarySrv ? ST_ns2 : ST_ns1);
  LOG_INF("DNS: %lu upstream timeouts, %lu dropped, %lu rebind blocked, %lu non-local refused", statTimeouts, statDropped, statRebind, statRefused);
}

static struct udp_pcb* udpOpen(uint16_t port, void* arg) {
  // call with the lwIP core lock held
  struct udp_pcb* pcb = udp_new_ip_type(IPADDR_TYPE_V4);
  if (!pcb) return NULL;
  if (udp_bind(pcb, IP4_ADDR_ANY, port) != ERR_OK) { udp_remove(pcb); return NULL; } // all interfaces
  udp_recv(pcb, udpRecv, arg);
  return pcb;
}

void prepDNS() {
  dnsCacheInit();                             // no-op if appSetup() already allocated
  if (!pending || !rxSlots || !rxQueue || !freeQueue) {
    snprintf(startupFailure, SF_LEN, STARTUP_FAIL "DNS buffers not allocated");
    LOG_WRN("%s", startupFailure);
    return;
  }
  LOCK_TCPIP_CORE();
  dnsPcb = udpOpen(DNS_DEFAULT_PORT, NULL);
  upPcb = udpOpen(0, (void*)1);               // ephemeral source port for upstream
  UNLOCK_TCPIP_CORE();
  if (!dnsPcb || !upPcb) {
    snprintf(startupFailure, SF_LEN, STARTUP_FAIL "DNS port 53 bind failed");
    LOG_WRN("%s", startupFailure);
    return;
  }
  //priority 6  above the web server (5) so UI activity cannot delay DNS,
  // still below the ETH (15), lwIP (18) and WiFi (23) tasks
  if (xTaskCreatePinnedToCore(dnsTask, "dnsTask", 6144, NULL, 6, NULL, 1) != pdPASS) {
    snprintf(startupFailure, SF_LEN, STARTUP_FAIL "DNS worker not started");
    LOG_WRN("%s", startupFailure);
    return;
  }
  LOG_INF("AdBlocker DNS Server started on %s:%d", formatIPstr(), DNS_DEFAULT_PORT);
}

/************************ synchronous resolver (web UI) **************************/

/* Query upstreams for 'qtype' (1=A, 28=AAAA) on a short-lived socket. Used by the web UI only,
 * so it never touches the forwarder's cache or sockets. */
static DnsResult queryUpstream(const char* host, uint16_t qtype, uint8_t* rdata, size_t rcap, size_t* rlen) {
  *rlen = 0;
  const uint8_t wantLen = (qtype == TYPE_AAAA) ? 16 : 4;
  for (int s = 0; s < 2; s++) {
    uint32_t addr;
    if (!serverAddr(s, &addr)) continue;
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) break;
    struct timeval tv = {RESOLVE_TIMEOUT_MS / 1000, (RESOLVE_TIMEOUT_MS % 1000) * 1000};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    uint16_t qid = (uint16_t)esp_random();
    uint8_t qbuf[280], rbuf[512];
    size_t pos = 12;
    wr16(qbuf, qid);
    qbuf[2] = 0x01; qbuf[3] = 0x00;            // RD=1
    wr16(qbuf + 4, 1);
    memset(qbuf + 6, 0, 6);
    const char* hp = host;
    bool ok = true;
    while (*hp) {
      const char* dot = strchr(hp, '.');
      size_t lbl = dot ? (size_t)(dot - hp) : strlen(hp);
      if (!lbl || lbl > 63 || pos + lbl + 6 > sizeof(qbuf)) { ok = false; break; } // label + root + type/class
      qbuf[pos++] = (uint8_t)lbl;
      memcpy(qbuf + pos, hp, lbl);
      pos += lbl;
      hp += lbl + (dot ? 1 : 0);
    }
    if (!ok) { close(fd); return DNS_SERVFAIL; }
    qbuf[pos++] = 0;
    wr16(qbuf + pos, qtype); pos += 2;
    wr16(qbuf + pos, 1); pos += 2;

    DnsResult res = DNS_SERVFAIL;
    bool haveAnswer = false;
    struct sockaddr_in dst;
    memset(&dst, 0, sizeof(dst));
    dst.sin_family = AF_INET;
    dst.sin_port = htons(DNS_DEFAULT_PORT);
    dst.sin_addr.s_addr = addr;
    if (sendto(fd, qbuf, pos, 0, (struct sockaddr*)&dst, sizeof(dst)) == (ssize_t)pos) {
      struct sockaddr_in from;
      socklen_t fl = sizeof(from);
      ssize_t rxLen = recvfrom(fd, rbuf, sizeof(rbuf), 0, (struct sockaddr*)&from, &fl);
      if (rxLen >= 12 && rd16(rbuf) == qid && (rbuf[2] & 0x80)) {
        uint8_t rcode = rbuf[3] & 0x0F;
        int qEnd = questionEnd(rbuf, rxLen);
        if (rcode == 3) res = DNS_NXDOMAIN;
        else if (rcode == 0 && qEnd > 0) {
          int an = rd16(rbuf + 6), off = qEnd, t;
          for (int a = 0; a < an; a++) {
            off = rrAt(rbuf, off, rxLen, &t);
            if (off < 0) break;
            if (rd16(rbuf + t) == qtype && rd16(rbuf + t + 8) == wantLen && wantLen <= rcap) {
              memcpy(rdata, rbuf + t + 10, wantLen);
              *rlen = wantLen;
              res = DNS_RESOLVED;
              break;
            }
          }
          if (res != DNS_RESOLVED) res = DNS_NODATA;
        }
        haveAnswer = true;
      }
    }
    close(fd);
    if (haveAnswer) return res;
  }
  return DNS_SERVFAIL;
}

DnsResult resolveDomainStatus(const char* host, IPAddress& retIP) {
  retIP = IPAddress(0, 0, 0, 0);
  if (isLocalName(host)) return DNS_NXDOMAIN;
  uint8_t a4[4]; size_t rl = 0;
  DnsResult r = queryUpstream(host, TYPE_A, a4, sizeof(a4), &rl);
  if (r == DNS_RESOLVED && rl == 4) retIP = IPAddress(a4[0], a4[1], a4[2], a4[3]);
  return r;
}

bool resolveAAAA(const char* host, uint8_t out[16]) {
  if (isLocalName(host)) return false;
  size_t rl = 0;
  return queryUpstream(host, TYPE_AAAA, out, 16, &rl) == DNS_RESOLVED && rl == 16;
}

/* Legacy synchronous wrapper retained for checkDomain()'s "must resolve
 * before adding" validation. Returns 0.0.0.0 on anything but a clean hit. */
IPAddress resolveDomain(const char* host) {
  IPAddress ip;
  return resolveDomainStatus(host, ip) == DNS_RESOLVED ? ip : IPAddress(0, 0, 0, 0);
}


/* ===== webServer.cpp ===== */
#define variable webServer_variable
#define value webServer_value
#define getMimeType webServer_getMimeType
#line 1 "webServer.cpp"
// Provides web server for user control of app
// 
// s60sc 2022 - 2026
#define MAX_HANDLERS 12

char inFileName[IN_FILE_NAME_LEN];
// room for key + a percent-encoded value (each ':' '/' becomes 3 chars); 96 bytes
// rejected values such as long URLs with "400 Invalid query string"
#define QUERY_LEN (FILE_NAME_LEN + 3 * IN_FILE_NAME_LEN)
static char variable[QUERY_LEN];
static char value[IN_FILE_NAME_LEN];
static char retainAction[2];
int refreshVal = 5000; // msecs

static httpd_handle_t httpServer = NULL; // web server port
static int fdWs = -1; // websocket sockfd
static httpd_handle_t sseSocketHD = NULL; // SSE support
static int sseSocketFD = -1;
static SemaphoreHandle_t sseMutex = NULL;
bool useHttps = false;
bool useSecure = false;
bool heartBeatDone = false;

static byte* chunk;

// Authorization cache static variables
static char expectedAuthCache[128] = {0};
static bool authCacheValid = false;
static char authSessionToken[33] = {0};
static uint32_t authSessionLastSeen = 0;
static constexpr uint32_t AUTH_SESSION_TIMEOUT_MS = 8UL * 60UL * 60UL * 1000UL;

esp_err_t sendChunks(File df, httpd_req_t *req, bool endChunking) {   
  // use chunked encoding to send large content to browser
  size_t chunksize = 0;
  esp_err_t res = ESP_OK;
  const size_t sendBlockSize = 1440; // Aligned with default value of TCP_MSS (1440) - maximum safe capacity in the official arduino-esp32 core, for optimal lwIP flow control
  while ((chunksize = df.read(chunk, sendBlockSize))) {
  	res = httpd_resp_send_chunk(req, (char*)chunk, chunksize);
    if (res != ESP_OK) break;
    // httpd_sess_update_lru_counter(req->handle, httpd_req_to_sockfd(req));
  } 
  if (endChunking) {
    df.close();
    if (res == ESP_OK) httpd_resp_sendstr_chunk(req, NULL);
  }
  if (res != ESP_OK) LOG_WRN("Failed to send to browser: %s, err %s", inFileName, espErrMsg(res));
  return res;
}

static void sendEscaped(httpd_req_t* req, const char* s) {
  // HTML-escape text into a chunked response
  char buf[64];
  size_t n = 0;
  for (; *s; s++) {
    const char* rep = NULL;
    switch (*s) {
      case '<': rep = "&lt;"; break;
      case '>': rep = "&gt;"; break;
      case '&': rep = "&amp;"; break;
      case '"': rep = "&quot;"; break;
      case '\'': rep = "&#39;"; break;
    }
    size_t rl = rep ? strlen(rep) : 1;
    if (n + rl >= sizeof(buf)) { httpd_resp_send_chunk(req, buf, n); n = 0; }
    if (rep) { memcpy(buf + n, rep, rl); n += rl; }
    else buf[n++] = *s;
  }
  if (n) httpd_resp_send_chunk(req, buf, n);
}

esp_err_t fileHandler(httpd_req_t* req, bool download) {
  // send file contents to browser
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  if (!strcmp(inFileName, LOG_FILE_PATH)) flush_log(false);
  File df = STORAGE.open(inFileName);
  if (!df) {
    LOG_WRN("File does not exist or cannot be opened: %s", inFileName);
    httpd_resp_send_404(req);
    return ESP_FAIL;
  } 
  if (!df.size()) {
    // file is empty
    df.close();
    httpd_resp_sendstr(req, NULL);
    return ESP_OK;
  }
  
  // Check if browser already has this version of the file
  static char etag[32]; // httpd keeps a pointer to header values until the response is sent
  snprintf(etag, sizeof(etag), "\"%x-%lx\"", (unsigned)df.size(), (unsigned long)df.getLastWrite());
  char inVer[32];
  if (httpd_req_get_hdr_value_str(req, "If-None-Match", inVer, sizeof(inVer)) == ESP_OK && !strcmp(inVer, etag)) {
    // already has version cached, no need to resend
    df.close();
    httpd_resp_set_status(req, "304 Not Modified");
    return httpd_resp_send(req, NULL, 0);
  }
  // this version not cached, so send it
  httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
  httpd_resp_set_hdr(req, "ETag", etag);
  httpd_resp_set_hdr(req, "X-Content-Type-Options", "nosniff");
  return (download) ? downloadFile(df, req) : sendChunks(df, req);
}

static void displayLog(httpd_req_t *req) {
  // output ram log to browser
  if (logType == 0) {
    int startPtr = getLogStartPtr(mlogEnd);
    int endPtr = mlogEnd;   
    httpd_resp_set_type(req, "text/plain"); 
    
    // output log in chunks
    do {
      int maxChunk = startPtr < endPtr ? endPtr - startPtr : RAM_LOG_LEN - startPtr;
      size_t chunkSize = std::min(CHUNKSIZE, maxChunk);    
      if (chunkSize > 0) httpd_resp_send_chunk(req, messageLog + startPtr, chunkSize); 
      startPtr += chunkSize;
      if (startPtr >= RAM_LOG_LEN) startPtr = 0;
    } while (startPtr != endPtr);
    httpd_resp_sendstr_chunk(req, NULL);
  } 
}

void updateAuthCache() {
  authSessionToken[0] = '\0';
  authSessionLastSeen = 0;
  // Pre-compute and cache the expected Authorization header value
  if (Auth_Name[0] && Auth_Pass[0]) {
    size_t credLen = strlen(Auth_Name) + strlen(Auth_Pass) + 2; // +2 for colon & terminator
    char credentials[credLen];
    snprintf(credentials, credLen, "%s:%s", Auth_Name, Auth_Pass);
    const char* encodedCreds = encode64(credentials);
    size_t expectedLen = (sizeof("Basic ") - 1) + strlen(encodedCreds) + 1;
    
    if (expectedLen < sizeof(expectedAuthCache)) {
      snprintf(expectedAuthCache, sizeof(expectedAuthCache), "Basic %s", encodedCreds);
      authCacheValid = true;
    } else {
      authCacheValid = false; // Credentials too long for the fixed cache
    }
  } else {
    expectedAuthCache[0] = '\0';
    authCacheValid = false;
  }
}

static bool authSessionValid(httpd_req_t* req) {
  if (!authSessionToken[0]) return false;
  size_t cookieLen = httpd_req_get_hdr_value_len(req, "Cookie");
  if (!cookieLen || cookieLen >= 256) return false;
  char cookies[256];
  if (httpd_req_get_hdr_value_str(req, "Cookie", cookies, sizeof(cookies)) != ESP_OK) return false;

  const char* p = cookies;
  while (*p) {
    while (*p == ' ' || *p == ';') p++;
    if (!strncmp(p, "adguard_session=", 16)) {
      p += 16;
      size_t tokenLen = strcspn(p, "; ");
      if (tokenLen == 32 && !strncmp(p, authSessionToken, tokenLen)) {
        uint32_t now = millis();
        if ((uint32_t)(now - authSessionLastSeen) < AUTH_SESSION_TIMEOUT_MS) {
          authSessionLastSeen = now;
          return true;
        }
      }
    }
    p += strcspn(p, ";");
    if (*p == ';') p++;
  }
  return false;
}

static bool basicAuthValid(httpd_req_t* req) {
  size_t authHdrLen = httpd_req_get_hdr_value_len(req, "Authorization");
  if (!authHdrLen || authHdrLen >= sizeof(expectedAuthCache)) return false;
  char auth[sizeof(expectedAuthCache)];
  return httpd_req_get_hdr_value_str(req, "Authorization", auth, sizeof(auth)) == ESP_OK &&
         strcmp(auth, expectedAuthCache) == 0;
}

bool checkAuth(httpd_req_t* req) {
#if USE_EMBEDDED
  if (!appSpecificRequestCheck(req)) return false; // CSRF / DNS rebinding guard
#endif
  // check if authentication is required
  if (Auth_Name[0] && Auth_Pass[0]) {
    // Lazy initialization of the cached credentials if not already valid
    if (!authCacheValid) {
      updateAuthCache();
    }

    // Fallback deny if cache couldn't be built (e.g., credentials exceeded cache size)
    if (!authCacheValid) {
      httpd_resp_set_status(req, "503 Authentication unavailable");
      httpd_resp_sendstr(req, "Authentication unavailable");
      return false;
    }

    bool authenticated = authSessionValid(req) || basicAuthValid(req);
    
    if (!authenticated) {
      // Do not send WWW-Authenticate: browsers would show a native Basic Auth popup.
      httpd_resp_set_status(req, "401 Login required");
      httpd_resp_sendstr(req, NULL);
      return false;
    }
  }
  return true; // authentication ok or not required
}

static esp_err_t loginHandler(httpd_req_t* req) {
  if (!appSpecificRequestCheck(req)) return ESP_OK;
  if (req->content_len < 2 || req->content_len >= 256) {
    httpd_resp_set_status(req, "400 Invalid login request");
    httpd_resp_sendstr(req, "{\"ok\":false}");
    return ESP_OK;
  }

  char body[256];
  int received = 0;
  while (received < req->content_len) {
    int n = httpd_req_recv(req, body + received, req->content_len - received);
    if (n <= 0) {
      httpd_resp_set_status(req, "400 Incomplete login request");
      httpd_resp_sendstr(req, "{\"ok\":false}");
      return ESP_OK;
    }
    received += n;
  }
  body[received] = '\0';

  char username[FILE_NAME_LEN] = {0};
  char password[FILE_NAME_LEN] = {0};
  if (!getJsonValue(body, "username", username) || !getJsonValue(body, "password", password)) {
    httpd_resp_set_status(req, "400 Invalid login request");
    httpd_resp_sendstr(req, "{\"ok\":false}");
    return ESP_OK;
  }
  if (!authCacheValid) updateAuthCache();
  if (!authCacheValid) {
    httpd_resp_set_status(req, "503 Authentication unavailable");
    httpd_resp_sendstr(req, "{\"ok\":false}");
    return ESP_OK;
  }

  size_t usernameLen = strlen(username);
  size_t passwordLen = strlen(password);
  if (usernameLen >= MAX_HOST_LEN || passwordLen >= MAX_PWD_LEN) {
    httpd_resp_set_status(req, "400 Invalid login request");
    httpd_resp_set_type(req, "application/json");
    httpd_resp_sendstr(req, "{\"ok\":false}");
    return ESP_OK;
  }
  char credentials[MAX_HOST_LEN + MAX_PWD_LEN];
  char authorization[sizeof(expectedAuthCache)];
  memcpy(credentials, username, usernameLen);
  credentials[usernameLen] = ':';
  memcpy(credentials + usernameLen + 1, password, passwordLen);
  credentials[usernameLen + passwordLen + 1] = '\0';
  const char* encoded = encode64(credentials);
  size_t encodedLen = strlen(encoded);
  if (encodedLen + sizeof("Basic ") > sizeof(authorization)) {
    httpd_resp_set_status(req, "503 Authentication unavailable");
    httpd_resp_set_type(req, "application/json");
    httpd_resp_sendstr(req, "{\"ok\":false}");
    return ESP_OK;
  }
  memcpy(authorization, "Basic ", sizeof("Basic ") - 1);
  memcpy(authorization + sizeof("Basic ") - 1, encoded, encodedLen + 1);
  if (strcmp(authorization, expectedAuthCache)) {
    httpd_resp_set_status(req, "401 Invalid credentials");
    httpd_resp_set_type(req, "application/json");
    httpd_resp_sendstr(req, "{\"ok\":false}");
    return ESP_OK;
  }

  uint32_t now = millis();
  if (!authSessionToken[0] || (uint32_t)(now - authSessionLastSeen) >= AUTH_SESSION_TIMEOUT_MS) {
    snprintf(authSessionToken, sizeof(authSessionToken), "%08lx%08lx%08lx%08lx",
      (unsigned long)esp_random(), (unsigned long)esp_random(),
      (unsigned long)esp_random(), (unsigned long)esp_random());
  }
  authSessionLastSeen = now;
  char cookie[128];
  snprintf(cookie, sizeof(cookie), "adguard_session=%s; Path=/; HttpOnly; SameSite=Strict; Max-Age=28800%s",
    authSessionToken, useHttps ? "; Secure" : "");
  httpd_resp_set_hdr(req, "Set-Cookie", cookie);
  httpd_resp_set_hdr(req, "Cache-Control", "no-store");
  httpd_resp_set_type(req, "application/json");
  httpd_resp_sendstr(req, "{\"ok\":true}");
  return ESP_OK;
}

bool isPathTraversal(const char* path) {
  if (!path) return false;
  return strstr(path, "../") || strstr(path, "..\\") ||
         strstr(path, "/..") || strstr(path, "\\..") ||
         !strcmp(path, "..");
}

static esp_err_t indexHandler(httpd_req_t* req) {
  strcpy(inFileName, INDEX_PAGE_PATH);
  if (isPathTraversal(inFileName)) {
    LOG_WRN("Path traversal attempt detected in index: %s", inFileName);
    httpd_resp_send_404(req);
    return ESP_FAIL;
  }  // first check if a startup failure needs to be reported
  if (startupFailure[0]) {
    httpd_resp_set_type(req, "text/html");
    httpd_resp_sendstr_chunk(req, failPageS_html);
    sendEscaped(req, startupFailure); // contains user supplied URLs
    httpd_resp_sendstr_chunk(req, failPageE_html);
    httpd_resp_sendstr_chunk(req, NULL);
    return ESP_OK;
  }
  // Show wifi wizard if not setup, using access point mode
  if (!STORAGE.exists(INDEX_PAGE_PATH) && !netIsConnected()) {
    // Open a basic wifi setup page
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_sendstr(req, setupPage_html);
  }
  if (Auth_Name[0] && Auth_Pass[0]) {
    if (!authCacheValid) updateAuthCache();
    if (!authSessionValid(req) && !basicAuthValid(req)) {
      if (!appSpecificRequestCheck(req)) return ESP_OK;
      httpd_resp_set_type(req, "text/html");
      httpd_resp_set_hdr(req, "Cache-Control", "no-store");
      setPageSecurityHeaders(req);
      return httpd_resp_sendstr(req, loginPage_html);
    }
  }
  if (!checkAuth(req)) return ESP_OK; // check if authentication is required & passed
#if USE_EMBEDDED
  if (appSpecificPageHandler(req, INDEX_PAGE_PATH) == ESP_OK) return ESP_OK; // built-in page
#endif
  return fileHandler(req);
}

esp_err_t extractHeaderVal(httpd_req_t *req, const char* variable, char* value, size_t valueSize) {
  // check if header field present, if so extract value
  esp_err_t res = ESP_FAIL;
  size_t hdrFieldLen = httpd_req_get_hdr_value_len(req, variable);
  if (!hdrFieldLen) return ESP_ERR_INVALID_ARG; // header not present
  else if (hdrFieldLen >= valueSize - 1) LOG_WRN("Field %s value too long (%d)", variable, hdrFieldLen);
  else {
    res = httpd_req_get_hdr_value_str(req, variable, value, hdrFieldLen + 1);
    if (res != ESP_OK) LOG_ERR("Value for %s could not be retrieved: %s", variable, espErrMsg(res));
  }
  return res;
}

esp_err_t extractQueryKeyVal(httpd_req_t *req, char* variable, char* value, size_t valueSize) {
  // get variable and value pair from URL query
  size_t queryLen = httpd_req_get_url_query_len(req) + 1;
  if (queryLen > QUERY_LEN) {
    LOG_ERR("Query string too long");
    httpd_resp_set_status(req, "400 Invalid query string");
    httpd_resp_sendstr(req, NULL);
    return ESP_FAIL;
  }
  httpd_req_get_url_query_str(req, variable, queryLen);
  // extract key
  char* endPtr = strchr(variable, '=');
  if (endPtr != NULL) {
    *endPtr = 0; // split variable into 2 strings, first is key name
    urlDecode(endPtr + 1); // decode before copying, the encoded form is up to 3x longer
    if (strlen(endPtr + 1) >= valueSize) {
      LOG_WRN("Value for %s too long", variable);
      httpd_resp_set_status(req, "400 Value too long");
      httpd_resp_sendstr(req, NULL);
      return ESP_FAIL;
    }
    strlcpy(value, endPtr + 1, valueSize);
    urlDecode(variable);
    if (strlen(variable) >= FILE_NAME_LEN) variable[FILE_NAME_LEN - 1] = 0; // keys go to FILE_NAME_LEN buffers
    if (isPathTraversal(variable) || isPathTraversal(value)) {
      LOG_WRN("Path traversal attempt detected in query string");
      httpd_resp_set_status(req, "400 Bad Request");
      httpd_resp_sendstr(req, "Path traversal not allowed");
      return ESP_FAIL;
    }  
  } else {
  	urlDecode(variable);
    LOG_ERR("Invalid query string %s", variable);
    httpd_resp_set_status(req, "400 Invalid query string");
    httpd_resp_sendstr(req, NULL);
    return ESP_FAIL;
  }
  return ESP_OK;
}

// MIME lookup table and helper function
struct MimeEntry {
    const char* ext;
    const char* mime;
};

static const MimeEntry mimeTable[] = {
    {".html", "text/html"},
    {".htm",  "text/html"},
    {".js",   "text/javascript"},
    {".css",  "text/css"},
    {".txt",  "text/plain"},
    {".ico",  "image/x-icon"},
    {".svg",  "image/svg+xml"},
    {NULL,    NULL} // Sentinel
};

static const char* getMimeType(const char* filename) {
    if (!filename) return "application/octet-stream";
    const char* dot = strrchr(filename, '.');
    if (dot) {
        for (size_t i = 0; mimeTable[i].ext != NULL; i++) {
            // Case-insensitive comparison for file extensions
            if (strcasecmp(dot, mimeTable[i].ext) == 0) {
                return mimeTable[i].mime;
            }
        }
    }
    return "application/octet-stream"; // Default fallback for unknown types
}

static esp_err_t webHandler(httpd_req_t* req) {
    if (!checkAuth(req)) return ESP_OK;
    
    // Return required web page or component to browser using filename from query string
    size_t queryLen = httpd_req_get_url_query_len(req) + 1;
    if (queryLen > FILE_NAME_LEN) { // file names: keep the original limit
        LOG_ERR("Query string too long");
        httpd_resp_set_status(req, "400 Invalid query string");
        httpd_resp_sendstr(req, NULL);
        return ESP_FAIL;
    }
    
    httpd_req_get_url_query_str(req, variable, queryLen);
    urlDecode(variable);

    // Strip query parameters for cache busting (e.g., common.js?v=41)
    char* qmark = strchr(variable, '?');
    if (qmark != NULL) *qmark = '\0';
    char* ampersand = strchr(variable, '&');
    if (ampersand != NULL) *ampersand = '\0';

#if USE_EMBEDDED
    if (!strcmp(variable, "OTA.htm")) {
      httpd_resp_send_404(req); // use OTA in webPages.h
      return ESP_OK;
    } else if (appSpecificPageHandler(req, variable) == ESP_OK) return ESP_OK; // return webPages.h
#endif

    // Special case for hardcoded OTA page, if index html is defective
    if (!strcmp(variable, "OTA.htm")) {
        httpd_resp_set_type(req, "text/html");
        return httpd_resp_sendstr(req, otaPage_html);
    }

    // Construct full path first
    int dlen = snprintf(inFileName, sizeof(inFileName), "%s/%s", DATA_DIR, variable);               
    if (dlen < 0 || dlen >= sizeof(inFileName)) {
        LOG_WRN("File name truncated or snprintf error");
        httpd_resp_send_404(req);
        return ESP_FAIL;
    }

    // Single robust path traversal check AFTER path construction
    if (isPathTraversal(inFileName)) {
        LOG_WRN("Path traversal attempt detected in formatted path: %s", inFileName);
        httpd_resp_send_404(req);
        return ESP_FAIL;
    }

    // Set MIME type using optimized lookup table
    httpd_resp_set_type(req, getMimeType(variable));

    return fileHandler(req);
}

static esp_err_t controlHandler(httpd_req_t *req) {
  // process control query from browser 
  // obtain details from query string
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  if (!checkAuth(req)) return ESP_OK;
  if (extractQueryKeyVal(req, variable, value, sizeof(value)) != ESP_OK) return ESP_FAIL;
  // replies are plain text (default text/html would render reflected user input)
  httpd_resp_set_type(req, "text/plain");
  httpd_resp_set_hdr(req, "X-Content-Type-Options", "nosniff");
  if (!strcmp(variable, "displayLog")) {
    displayLog(req);
    return ESP_OK;
  }    
  if (!strcmp(variable, "reset")) {
    httpd_resp_sendstr(req, NULL); // stop browser resending reset
    doRestart(value); 
    return ESP_OK;
  }
  if (!strcmp(variable, "startOTA")) {
    if (strstr(value, "..") != NULL || strchr(value, '/') != NULL || strchr(value, '\\') != NULL) {
      LOG_WRN("Path traversal attempt in startOTA: %s", value);
      httpd_resp_send_404(req);
      return ESP_FAIL;
    }
    snprintf(inFileName, IN_FILE_NAME_LEN - 1, "%s/%s", DATA_DIR, value);
    httpd_resp_sendstr(req, NULL);
    return ESP_OK;
  }
  // if not handled by appSpecificWebHandler(), try updateStatus()
  if (appSpecificWebHandler(req, variable, value) == ESP_FAIL) {
    updateStatus(variable, value);
    httpd_resp_sendstr(req, NULL);
  }  
  return ESP_OK;
}

static esp_err_t statusHandler(httpd_req_t *req) {
  if (!checkAuth(req)) return ESP_OK;
  uint8_t filter = (uint8_t)httpd_req_get_url_query_len(req); // filter number is length of query string
  buildJsonString(filter);
  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "X-Content-Type-Options", "nosniff");
  httpd_resp_set_hdr(req, "Cache-Control", "no-store");
  httpd_resp_sendstr(req, jsonBuff);
  return ESP_OK;
}

// bounded parser for flat {"key":"value",...} objects
static const char* jsonToken(const char* p, const char* end, char* out, size_t cap) {
  size_t n = 0;
  while (p < end && isspace((unsigned char)*p)) p++;
  if (p >= end) return NULL;
  if (*p == '"') {
    for (p++; p < end && *p != '"'; ) {
      char c = *p++;
      if (c == '\\' && p < end) {
        c = *p++;
        if (c == 'n') c = '\n';
        else if (c == 't') c = '\t';
        else if (c == 'u') {
          unsigned v = 0;
          for (int i = 0; i < 4 && p < end; i++, p++) v = v * 16 + (isdigit((unsigned char)*p) ? *p - '0' : (tolower((unsigned char)*p) - 'a' + 10) & 0xF);
          c = v < 0x80 ? (char)v : '?';
        }
      }
      if (n + 1 < cap) out[n++] = c;
    }
    if (p >= end) return NULL;
    p++; // closing quote
  } else {
    for (; p < end && *p != ',' && *p != '}' && *p != ':'; p++)
      if (n + 1 < cap && !isspace((unsigned char)*p)) out[n++] = *p;
  }
  out[n] = 0;
  return p;
}

bool parseJson(int rxSize) {
  // process json in jsonBuff to extract properly formatted flat key:value pairs
  bool retAction = false;
  if (rxSize < 2 || rxSize >= JSON_BUFF_LEN) {
    LOG_WRN("Received json size invalid %d", rxSize);
    return false;
  }
  jsonBuff[rxSize] = 0; // terminator
  const char* p = jsonBuff;
  const char* end = jsonBuff + rxSize;
  while (p < end && *p != '{') p++;
  if (p++ >= end) return false;
  while (p && p < end) {
    while (p < end && (isspace((unsigned char)*p) || *p == ',')) p++;
    if (p >= end || *p == '}') break;
    p = jsonToken(p, end, variable, FILE_NAME_LEN);
    while (p && p < end && isspace((unsigned char)*p)) p++;
    if (!p || p >= end || *p != ':') break;
    p = jsonToken(p + 1, end, value, sizeof(value));
    if (!p) break;
    if (!strcmp(variable, "action")) {
      strlcpy(retainAction, value, sizeof(retainAction));
      retAction = true;
    } else updateStatus(variable, value);
  }
  return retAction;
}

static esp_err_t sseHandler(httpd_req_t *req) {
  if (!checkAuth(req)) return ESP_OK;
  if (sseMutex == NULL) sseMutex = xSemaphoreCreateMutex();
  // enable Server Sent Events
  const char sseHeader[] = "HTTP/1.1 200 OK\r\n"
                          "Cache-Control: no-store\r\n"
                          "Connection: keep-alive\r\n"
                          "Access-Control-Allow-Origin: *\r\n"
                          "Content-Type: text/event-stream\r\n\r\n"
                          "retry: 5000\r\n\r\n";
  if (sseMutex && xSemaphoreTake(sseMutex, pdMS_TO_TICKS(200)) == pdTRUE) {
    sseSocketHD = req->handle;
    sseSocketFD = httpd_req_to_sockfd(req);
    int res = httpd_socket_send(sseSocketHD, sseSocketFD, sseHeader, strlen(sseHeader), 0);
    if (res < 0) {
      sseSocketFD = -1;
      sseSocketHD = NULL;
    }
    xSemaphoreGive(sseMutex);
  }
  return ESP_OK;
}

static void onClose(httpd_handle_t hd, int fd) {
  if (sseMutex && xSemaphoreTake(sseMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
    if (fd == sseSocketFD) {
      sseSocketFD = -1;
      sseSocketHD = NULL;
    }
    xSemaphoreGive(sseMutex);
  } else if (fd == sseSocketFD) {
    sseSocketFD = -1;
    sseSocketHD = NULL;
  }
  close(fd);
}

#define SSESEP "\r\n\r\n" // SSE event separator
void sendSSE(const char* eventType, const char* eventData) {
  // send event data to browser (serialized across FreeRTOS tasks)
  if (sseSocketFD <= 0 || sseSocketHD == NULL || sseMutex == NULL) return;
  if (xSemaphoreTake(sseMutex, pdMS_TO_TICKS(100)) != pdTRUE) return;
  if (sseSocketFD > 0 && sseSocketHD != NULL) {
    char eventMsg[32];
    int msgLen = snprintf(eventMsg, sizeof(eventMsg), "event: %s\ndata: ", eventType);
    if (msgLen >= (int)sizeof(eventMsg)) msgLen = sizeof(eventMsg) - 1;
    int res = httpd_socket_send(sseSocketHD, sseSocketFD, eventMsg, msgLen, 0);
    if (res >= 0) res = httpd_socket_send(sseSocketHD, sseSocketFD, eventData, strlen(eventData), 0);
    if (res >= 0) res = httpd_socket_send(sseSocketHD, sseSocketFD, SSESEP, (sizeof(SSESEP) - 1), 0);
    if (res == HTTPD_SOCK_ERR_TIMEOUT) esp_rom_printf("SENDSSE: Timeout/interrupted while using socket\n");
    else if (res == HTTPD_SOCK_ERR_FAIL) {
      esp_rom_printf("SENDSSE: Unrecoverable error while using socket\n");
      sseSocketFD = -1;
      sseSocketHD = NULL;
    }
    else if (res == HTTPD_SOCK_ERR_INVALID) {
      esp_rom_printf("SENDSSE: Invalid arguments %s, %s\n", eventType, eventData);
      sseSocketFD = -1;
      sseSocketHD = NULL;
    }
  }
  xSemaphoreGive(sseMutex);
}

static esp_err_t updateHandler(httpd_req_t *req) {
  if (!checkAuth(req)) return ESP_OK;
  // bulk update of config, extract key pairs from received json string
  // receive the whole body at increasing offsets (was overwritten per chunk)
  size_t total = req->content_len;
  if (!total || total >= JSON_BUFF_LEN) {
    httpd_resp_set_status(req, "413 Payload Too Large");
    httpd_resp_sendstr(req, NULL);
    return ESP_OK;
  }
  size_t got = 0;
  int timeouts = 0;
  while (got < total) {
    int ret = httpd_req_recv(req, jsonBuff + got, total - got);
    if (ret == HTTPD_SOCK_ERR_TIMEOUT && ++timeouts < 5) continue;
    if (ret <= 0) {
      LOG_WRN("Update request failed with status %i", ret);
      break;
    }
    got += ret;
  }
  httpd_resp_sendstr(req, NULL);
  if (got == total && parseJson((int)got)) appSpecificWebHandler(req, "action", retainAction);
  return got == total ? ESP_OK : ESP_FAIL;
}

void progress(size_t prg, size_t sz) {
  static uint8_t pcProgress = 0;
  if (calcProgress(prg, sz, 5, pcProgress)) LOG_INF("OTA uploaded %d%%", pcProgress); 
}

esp_err_t uploadHandler(httpd_req_t *req) {
  if (!checkAuth(req)) return ESP_OK;
  // upload file for storage or firmware update
  esp_err_t res = ESP_OK;
  size_t fileSize = req->content_len;
  size_t rxSize = min(fileSize, (size_t)JSON_BUFF_LEN);
  int bytesRead = -1;
  LOG_INF("Upload file %s", inFileName);
  
  if (isPathTraversal(inFileName)) {
    LOG_WRN("Path traversal attempt detected in upload: %s", inFileName);
    httpd_resp_send_404(req);
    return ESP_FAIL;
  }
  
  if (strstr(inFileName, ".bin") != NULL) {
    // partition update - sketch or SPIFFS
    LOG_INF("Firmware update using file %s", inFileName);
    OTAprereq();
    if (fdWs >= 0) httpd_sess_trigger_close(httpServer, fdWs);
    // a spiffs binary must have 'spiffs' in the filename
    int cmd = (strstr(inFileName, "spiffs") != NULL) ? U_SPIFFS : U_FLASH;
    if (cmd == U_SPIFFS) STORAGE.end(); // close relevant file system
    bool otaOk = false;
    if (Update.begin(UPDATE_SIZE_UNKNOWN, cmd)) {
      do {
        bytesRead = httpd_req_recv(req, jsonBuff, rxSize);
        if (bytesRead < 0) {  
          if (bytesRead == HTTPD_SOCK_ERR_TIMEOUT) {
            delay(10);
            continue;
          } else {
            LOG_WRN("Upload request failed with status %i", bytesRead);
            break;
          }
        }
        Update.write((uint8_t*)jsonBuff, (size_t)bytesRead);
        Update.onProgress(progress);
        fileSize -= bytesRead;
      } while (bytesRead > 0);
      if (!fileSize) otaOk = Update.end(true); // true to set the size to the current progress
    }
    if (!otaOk) {
      if (!Update.hasError()) Update.abort();
      LOG_WRN("OTA failed: %s", Update.hasError() ? Update.errorString() : "upload incomplete");
    } else LOG_INF("OTA update complete for %s", cmd == U_FLASH ? "Sketch" : "SPIFFS");
    httpd_resp_set_hdr(req, "Connection", "close");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_sendstr(req, otaOk ? "OTA update complete, restarting ..." : "OTA update failed, restarting ...");   
    doRestart("Restart after OTA");

  } else {
    // create / replace data file on storage
    File uf = STORAGE.open(inFileName, FILE_WRITE);
    if (!uf) LOG_WRN("Failed to open %s on storage", inFileName);
    else {
      // obtain file content
      do {
        bytesRead = httpd_req_recv(req, jsonBuff, rxSize);
        if (bytesRead < 0) {  
          if (bytesRead == HTTPD_SOCK_ERR_TIMEOUT) {
            delay(10);
            continue;
          } else {
            LOG_WRN("Upload request failed with status %i", bytesRead);
            break;
          }
        }
        uf.write((const uint8_t*)jsonBuff, bytesRead);
      } while (bytesRead > 0);
      uf.close();
      res = bytesRead < 0 ? ESP_FAIL : ESP_OK;
      httpd_resp_sendstr(req, res == ESP_OK ? "Completed upload file" : "Failed to upload file, retry");
      if (res == ESP_OK) LOG_INF("Uploaded file %s", inFileName);
      else LOG_WRN("Failed to upload file %s", inFileName);     
    }
  }
  return res;
}

static esp_err_t setupHandler(httpd_req_t *req) {
  if (!checkAuth(req)) return ESP_OK;
  // Scan for WiFi networks
  // bounded, SSIDs escaped, at most 20 networks, valid JSON also with none found
  int w = (netMode == 0) ? WiFi.scanNetworks() : 0;
  // Start building the JSON string
  char* p = jsonBuff;
  char* end = jsonBuff + JSON_BUFF_LEN - 4;
  p += snprintf(p, end - p, "{\"networks\":[");
  for (int i = 0; i < w && i < 20 && p < end - 160; ++i) {
    p += snprintf(p, end - p, "%s{\"ssid\":\"", i ? "," : "");
    String ssid = WiFi.SSID(i); // keep the String alive while reading its buffer
    for (const char* c = ssid.c_str(); *c && p < end - 100; c++) {
      if (*c == '"' || *c == '\\') *p++ = '\\';
      *p++ = ((unsigned char)*c < 0x20) ? '?' : *c;
    }
    p += snprintf(p, end - p, "\",\"encryption\":\"%s\",\"strength\":\"%ld\"}", getEncType(i), (long)WiFi.RSSI(i));
  }
  snprintf(p, jsonBuff + JSON_BUFF_LEN - p, "]}");
  if (w > 0) WiFi.scanDelete();
  // Set the response type to JSON and send JSON
  httpd_resp_set_type(req, "application/json");
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "GET, POST, OPTIONS");
  httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
  httpd_resp_sendstr(req, jsonBuff);
  return ESP_OK;
}


static esp_err_t sendCrossOriginHeader(httpd_req_t *req) {
  // prevent CORS from blocking request
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  httpd_resp_set_hdr(req, "Access-Control-Max-Age", "600");
  httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "POST,GET,HEAD,OPTIONS");
  httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "*");
  httpd_resp_set_status(req, "204");
  httpd_resp_sendstr(req, NULL); 
  return ESP_OK;
}

static bool checkWsSocketStatus() {
  // Check if connection is active and is a WebSocket
  return (httpd_ws_get_fd_info(httpServer, fdWs) == HTTPD_WS_CLIENT_WEBSOCKET) ? true : false;
}

bool wsAsyncSendText(const char* wsData) {
  // websockets send text function, used for async logging and status updates
  if (checkWsSocketStatus()) {
    // send if connection active
    httpd_ws_frame_t wsPkt;
    memset(&wsPkt, 0, sizeof(httpd_ws_frame_t));
    wsPkt.payload = (uint8_t*)wsData;
    wsPkt.len = strlen(wsData);
    wsPkt.type = HTTPD_WS_TYPE_TEXT;
    wsPkt.final = true;
    esp_err_t ret = httpd_ws_send_frame_async(httpServer, fdWs, &wsPkt);
    ////if (ret != ESP_OK) LOG_WRN("websocket send failed with %s", esp_err_to_name(ret));
    return ret == ESP_OK ? true : false;
  } 
  return false;
}

bool wsAsyncSendJson(const char* dataType, const char* wsData) {
  // build json to send
  char wsJson[strlen(dataType) + strlen(wsData) + 30];
  sprintf(wsJson, "{\"type\":\"%s\",\"payload\":{%s}}", dataType, wsData);
  return wsAsyncSendText(wsJson);
}

void wsAsyncSendBinary(uint8_t* data, size_t len) {
  // websockets send binary function, used for app specific features
  if (checkWsSocketStatus()) {
    if (data == NULL || len == 0) {
      LOG_WRN("Invalid data or length: data=%p, len=%u", data, len);
      return;
    }
    // send if connection active
    httpd_ws_frame_t wsPkt;
    memset(&wsPkt, 0, sizeof(httpd_ws_frame_t)); // Initialize all fields to zero
    wsPkt.type = HTTPD_WS_TYPE_BINARY;
    wsPkt.payload = data;
    wsPkt.len = len;
    esp_err_t ret = httpd_ws_send_frame_async(httpServer, fdWs, &wsPkt);
    if (ret != ESP_OK) LOG_WRN("websocket send failed with %s", esp_err_to_name(ret));
  } // else ignore
}

static esp_err_t wsHandler(httpd_req_t *req) {
  // receive websocket data and determine response
  // if a new connection is received, the old connection is closed, but the browser
  // page on the newer connection may need to be manually refreshed to take over the log
  esp_err_t ret = ESP_OK;
  if (req->method == HTTP_GET) {
    if (!checkAuth(req)) return ESP_OK;
    // websocket connection request from browser client
    if (fdWs != -1) {
      if (fdWs != httpd_req_to_sockfd(req)) {
        // websocket connection from browser when another browser connection is active
        LOG_VRB("closing connection, as newer Websocket on %u", httpd_req_to_sockfd(req));
        // kill older connection
        killSocket();
      }
    }
    fdWs = httpd_req_to_sockfd(req);
    if (fdWs < 0) {
      LOG_WRN("failed to get socket number");
      ret = ESP_FAIL;
    } else LOG_VRB("Websocket connection: %d", fdWs);
  } else {
    // data content received
    httpd_ws_frame_t wsPkt;
    uint8_t wsMsg[MAX_PAYLOAD_LEN];
    memset(&wsPkt, 0, sizeof(httpd_ws_frame_t));
    wsPkt.payload = wsMsg;
    ret = httpd_ws_recv_frame(req, &wsPkt, MAX_PAYLOAD_LEN); 
    if (ret == ESP_OK) {
      if (wsPkt.len >= MAX_PAYLOAD_LEN) {
        LOG_ERR("websocket payload too long %d", wsPkt.len);
        return ESP_FAIL;
      }
      wsMsg[wsPkt.len] = 0; // terminator
      if (wsPkt.type == HTTPD_WS_TYPE_BINARY && wsPkt.len) appSpecificWsBinHandler(wsMsg, wsPkt.len);
      else if (wsPkt.type == HTTPD_WS_TYPE_TEXT) appSpecificWsHandler((const char*)wsMsg);
      else if (wsPkt.type == HTTPD_WS_TYPE_CLOSE) appSpecificWsHandler("X");
    } else LOG_ERR("websocket receive failed with %s", esp_err_to_name(ret));
  }
  return ret;
}

void killSocket(int skt) {
  // user requested
  if (skt == -99) {
    skt = fdWs;
    fdWs = -1;
  }
  if (skt >= 0) {
    httpd_sess_trigger_close(httpServer, skt);
    delay(10);
  }
}

/*
static void https_server_user_callback(esp_https_server_user_cb_arg_t *user_cb) {
  LOG_DBG("Session created, socket: %d", user_cb->tls->sockfd);
}
*/

static esp_err_t customOrNotFoundHandler(httpd_req_t *req, httpd_err_code_t err) {
  // either handle WebDAV methods or report non existent URI
#if INCLUDE_WEBDAV
  if (strncmp(req->uri, WEBDAV, strlen(WEBDAV)) == 0) return handleWebDav(req) ? ESP_OK : ESP_FAIL;
#endif
  if (req->method == HTTP_OPTIONS) sendCrossOriginHeader(req);
  // For any other URI send 404 and close socket
  httpd_resp_send_404(req);
  return ESP_FAIL;
}

bool startWebServer() {
  esp_err_t res = ESP_FAIL;
  // Allocate chunk buffer, preferring internal DRAM to reduce latency during sendChunks
  if (!chunk) {
    // Check available internal DRAM (leaving a 4KB safety margin for other critical internal allocations)
    size_t freeInternalHeap = heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    
    if (freeInternalHeap >= (CHUNKSIZE + 4096)) { // 4KB safety margin check for other critical internal allocations
      chunk = (byte*)malloc(CHUNKSIZE); // Internal memory first, external fallback.
    } else if (psramFound()) {
      chunk = (byte*)ps_malloc(CHUNKSIZE);
    } else {
      chunk = (byte*)malloc(CHUNKSIZE); // Fallback if PSRAM is not available
    }
    
    if (!chunk) {
      LOG_ERR("Failed to allocate chunk buffer (%d bytes)", CHUNKSIZE);
      snprintf(startupFailure, SF_LEN, STARTUP_FAIL "Failed to allocate web server chunk buffer");
      return false;
    }
  }
  if (httpServer) {
    httpd_stop(httpServer);
    httpServer = NULL;
  }
  
#if INCLUDE_CERTS
  if (useHttps) {
    // HTTPS server
    httpd_ssl_config_t config = HTTPD_SSL_CONFIG_DEFAULT();
#if CONFIG_IDF_TARGET_ESP32S3 || CONFIG_IDF_TARGET_ESP32P4
    config.httpd.stack_size = SERVER_STACK_SIZE;
#endif  
    config.prvtkey_pem = (const uint8_t*)serverCerts[0];
    config.prvtkey_len = strlen(serverCerts[0]) + 1;
    config.servercert = (const uint8_t*)serverCerts[1];
    config.servercert_len = strlen(serverCerts[1]) + 1;
  
    //config.user_cb = https_server_user_callback;
    config.httpd.server_port = HTTPS_PORT;
////config.backlog = 16;                 // Queue incoming connections during spikes
////config.open_timeout = 5;             // Close connections if no data is sent within 5s
    config.httpd.max_resp_headers = 16;		 // maximum number of headers in an HTTP response
    config.httpd.keep_alive_enable = true;     // Enable persistent connections
    config.httpd.keep_alive_idle = 10;         // Seconds before sending Keep-Alive probes
    config.httpd.keep_alive_interval = 5;      // Seconds between Keep-Alive probes
    config.httpd.lru_purge_enable = true; // close least used socket 
    config.httpd.close_fn = onClose;
    config.httpd.max_uri_handlers = MAX_HANDLERS;
    config.httpd.max_open_sockets = HTTP_CLIENTS + MAX_STREAMS;
    config.httpd.task_priority = HTTP_PRI;
    //config.httpd.uri_match_fn = httpd_uri_match_wildcard;
    res = httpd_ssl_start(&httpServer, &config);
  } else {
#else
  if (true) {
#endif
    // HTTP server
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
#if CONFIG_IDF_TARGET_ESP32S3 || CONFIG_IDF_TARGET_ESP32P4
    config.stack_size = SERVER_STACK_SIZE;
#endif
    config.server_port = HTTP_PORT;
////config.backlog = 16;             // Queue incoming connections during spikes
////config.open_timeout = 5;         // Close connections if no data is sent within 5s
    config.max_resp_headers = 16;		     // maximum number of headers in an HTTP response
    config.keep_alive_enable = true;     // Enable persistent connections
    config.keep_alive_idle = 10;         // Seconds before sending Keep-Alive probes
    config.keep_alive_interval = 5;      // Seconds between Keep-Alive probes
    config.lru_purge_enable = true;
    config.close_fn = onClose;
    config.max_uri_handlers = MAX_HANDLERS;
    config.max_open_sockets = HTTP_CLIENTS + MAX_STREAMS;
    config.task_priority = HTTP_PRI;
    //config.uri_match_fn = httpd_uri_match_wildcard;
    config.send_wait_timeout = 3;
    config.recv_wait_timeout = 5;
    res = httpd_start(&httpServer, &config);
  }
  httpd_uri_t indexUri = {.uri = "/", .method = HTTP_GET, .handler = indexHandler, .user_ctx = NULL};
  httpd_uri_t webUri = {.uri = "/web", .method = HTTP_GET, .handler = webHandler, .user_ctx = NULL};
  httpd_uri_t controlUri = {.uri = "/control", .method = HTTP_GET, .handler = controlHandler, .user_ctx = NULL};
  httpd_uri_t updateUri = {.uri = "/update", .method = HTTP_POST, .handler = updateHandler, .user_ctx = NULL};
  httpd_uri_t statusUri = {.uri = "/status", .method = HTTP_GET, .handler = statusHandler, .user_ctx = NULL};
  httpd_uri_t uploadUri = {.uri = "/upload", .method = HTTP_POST, .handler = uploadHandler, .user_ctx = NULL};
  httpd_uri_t wifiUri = {.uri = "/wifi", .method = HTTP_GET, .handler = setupHandler, .user_ctx = NULL};
  httpd_uri_t loginUri = {.uri = "/login", .method = HTTP_POST, .handler = loginHandler, .user_ctx = NULL};
  httpd_uri_t sseUri = {.uri = "/sse", .method = HTTP_GET, .handler = sseHandler, .user_ctx = NULL};
  httpd_uri_t wsUri = {.uri = "/ws", .method = HTTP_GET, .handler = wsHandler, .user_ctx = NULL, .is_websocket = true};
  httpd_uri_t sustainUri = {.uri = "/sustain", .method = HTTP_GET, .handler = appSpecificSustainHandler, .user_ctx = NULL};
  httpd_uri_t checkUri = {.uri = "/sustain", .method = HTTP_HEAD, .handler = appSpecificSustainHandler, .user_ctx = NULL};

  if (res == ESP_OK) {
    httpd_register_uri_handler(httpServer, &indexUri);
    httpd_register_uri_handler(httpServer, &webUri);
    httpd_register_uri_handler(httpServer, &controlUri);
    httpd_register_uri_handler(httpServer, &updateUri);
    httpd_register_uri_handler(httpServer, &statusUri);
    httpd_register_uri_handler(httpServer, &uploadUri);
    httpd_register_uri_handler(httpServer, &sseUri);
    httpd_register_uri_handler(httpServer, &wifiUri);
    httpd_register_uri_handler(httpServer, &loginUri);
    httpd_register_uri_handler(httpServer, &wsUri);
    httpd_register_uri_handler(httpServer, &sustainUri);
    httpd_register_uri_handler(httpServer, &checkUri);
    httpd_register_err_handler(httpServer, HTTPD_404_NOT_FOUND, customOrNotFoundHandler);

    LOG_INF("Starting web server on port: %u", useHttps ? HTTPS_PORT : HTTP_PORT);
    LOG_INF("Remote server certificates %s checked", useSecure ? "are" : "not");
  #if INCLUDE_WEBDAV
    LOG_INF("Webdav server available");
  #endif
    if (DEBUG_MEM) {
      uint32_t freeStack = (uint32_t)uxTaskGetStackHighWaterMark(NULL);
      LOG_INF("Task httpServer stack space %lu", freeStack);
    }
  } else snprintf(startupFailure, SF_LEN, STARTUP_FAIL "Failed to start webserver %s", espErrMsg(res));
  if (!DBG_ON) esp_log_level_set("*", ESP_LOG_NONE); // suppress ESP_LOG_ERROR messages
  debugMemory("startWebserver");
  if (res != ESP_OK) {
    LOG_WRN("%s", startupFailure);
    return false;
  }
  return true;
}

#undef variable
#undef value
#undef getMimeType

/* ===== webDav.cpp ===== */
#define getMimeType webDav_getMimeType
#line 1 "webDav.cpp"

/*
  Using the WebDAV server:
    Windows 10 / 11:
    - Ensure windows webdav service is running:
        Open command window as administrator
        Enter: sc query WebClient
        If not running, enter: net start WebClient
    - Windows file explorer - in address bar enter: \\<ip_address>\webdav
    - Browser - in address bar enter: \\<ip_address>\webdav
    - Map Network Drive:
      - connect to: \\<ip_address>\webdav
      - Click on the link “Connect to a web site that you can use to store your documents and pictures.”
      - Click “Next” and then “Choose a custom network location.”
      - Re-enter \\<ip_address>\webdav
      
      To fix WebDAV connection issues between your OS client and the ESP32, you will need to address specific client quirks or server-side limitations.
      Here are the step-by-step diagnostic and debugging steps tailored to this specific code implementation:
      
      Fix the Windows "Basic Authentication over HTTP" Restriction
      By default, the Windows WebClient engine blocks unencrypted Basic Authentication over plain HTTP connections (which your ESP32 uses unless it's explicitly bundled with TLS). It will look like a generic connection or network error.
      The Registry Fix:
        1. Press Win + R, type regedit, and hit Enter.
        2. Navigate to: HKEY_LOCAL_MACHINE\SYSTEM\CurrentControlSet\Services\WebClient\Parameters.
        3. Look for the BasicAuthLevel DWORD value. If it isn't there, right-click -> New > DWORD (32-bit) Value and name it BasicAuthLevel.
        4. Double-click it and change the value data to 2 (This allows Basic Auth for both HTTP and HTTPS).
        5. Open a command prompt as an administrator and restart the service:cmd
      net stop webclient
      net start webclient

    Android:
    - Solid Explorer, enter <ip_address> for Remote host name, webdav for Path

  Not tested:
    MacOS:
    - Finder: command-K > http://<ip_address>/webdav (do not select anonymous to have write access)
    - cmdline: mkdir -p /tmp/esp; mount_webdav -S -i -v esp32 <ip_address>/webdav /tmp/esp && echo OK

    linux:
    - mount -t davs2 http://<ip_address>/webdav /mnt/
    - gio/gvfs/nautilus/YourFileExplorer http://<ip_address>/webdav

  Uses ideas from https://github.com/d-a-v/ESPWebDAV

  s60sc 2024
*/
#if INCLUDE_WEBDAV
#define ALLOW "OPTIONS,PROPFIND,PROPPATCH,LOCK,UNLOCK,MKCOL,DELETE,MOVE,COPY,HEAD,PUT,GET"
#define XML1 "<?xml version=\"1.0\" encoding=\"utf-8\"?><D:multistatus xmlns:D=\"DAV:\">"
#define XML2 "<D:response xmlns:D=\"DAV:\"><D:href>"
#define XML3 "</D:href><D:propstat><D:status>HTTP/1.1 200 OK</D:status><D:prop>"
#define XML4 "</D:prop></D:propstat></D:response>"
#define XML5 "<?xml version=\"1.0\" encoding=\"utf-8\"?><D:prop xmlns:D=\"DAV:\"><D:lockdiscovery><D:activelock><D:locktoken><D:href>"
#define XML6 "</D:href></D:locktoken></D:activelock></D:lockdiscovery></D:prop>"

static char pathName[IN_FILE_NAME_LEN];
static httpd_req_t* req;
static char formattedTime[80];
static const char* extensions[] = {".htm", ".css", ".txt", ".js", ".json", ".png", ".gif", ".jpg", ".ico", ".svg", ".xml", ".pdf", ".zip", ".gz"};
static const char* mimeTypes[] = {"application/octet-stream", "text/html", "text/css", "text/plain", "application/javascript", "application/json", "image/png", "image/gif", "image/jpeg", "image/x-icon", "image/svg+xml", "text/xml", "application/pdf", "application/zip", "application/x-gzip"};

static int getMimeType(const char* path) {
  // determine mime type for given file extension
  int mimePtr = 1;
  size_t len = strlen(path);
  for (const char* ext : extensions) {
    size_t slen = strlen(ext);
    if (len >= slen && !strncmp(path + len - slen, ext, slen)) return mimePtr;
    mimePtr++;
  }
  return 0; // default mime type
}

static void formatTime(time_t t) {
  // format time for XML property values
  tm* timeinfo = gmtime(&t);
  strftime(formattedTime, sizeof(formattedTime), "%a, %d %b %Y %H:%M:%S GMT", timeinfo);
}

static bool haveResource(bool ignore = false) {
  // check if file or folder exists
  if (STORAGE.exists(pathName)) return true;
  else if (!ignore) httpd_resp_send_404(req);
  return false;
}

static bool isFolder() {
  // identify if resource is file of folder
  File root = STORAGE.open(pathName);
  bool res = root.isDirectory();
  root.close();
  return res;
}

static void sendContentProp(const char* prop, const char* value) {
  // set individual XML properties in response
  char propStr[strlen(prop) * 2 + strlen(value) + 15];
  sprintf(propStr, "<D:%s>%s</D:%s>", prop, value, prop);
  httpd_resp_sendstr_chunk(req, propStr);
  LOG_VRB("propStr %s", propStr);
}

static void sendPropResponse(File& file, const char* payload) {
  // send SD properties details to PC
  size_t encodeLen = 3 + strlen(file.path()) * 2;
  size_t maxLen = strlen(XML2) + encodeLen + strlen(XML3);
  char resp[maxLen + 1];
  snprintf(resp, maxLen, "%s%s%s", XML2, file.path(), XML3);
  httpd_resp_sendstr_chunk(req, resp);
  LOG_VRB("resp xml: %s", resp);

  formatTime(file.getLastWrite());
  sendContentProp("getlastmodified", formattedTime);
  sendContentProp("creationdate", formattedTime);

  if (file.isDirectory()) sendContentProp("resourcetype", "<D:collection/>");
  else {
    char fsizeStr[15];
    sprintf(fsizeStr, "%u", file.size());
    sendContentProp("getcontentlength", fsizeStr);
    sendContentProp("getcontenttype", mimeTypes[getMimeType(file.path())]);
    httpd_resp_sendstr_chunk(req, "<resourcetype/>");
  }
  sendContentProp("displayname", file.name());

  if (payload[0]) {
    // return quota data if requested
    if (strstr(payload, "quota-available-bytes") != NULL || strstr(payload, "quota-used-bytes") != NULL) {
      char numberStr[24];
      sprintf(numberStr, "%llu", (uint64_t)STORAGE.totalBytes() - (uint64_t)STORAGE.usedBytes());
      sendContentProp("quota-available-bytes", numberStr);
      sprintf(numberStr, "%llu", (uint64_t)STORAGE.usedBytes());
      sendContentProp("quota-used-bytes", numberStr);
    }
  }
  httpd_resp_sendstr_chunk(req, XML4);
}

static bool getPayload(char* payload, size_t maxLen) {
  // get payload in PROPFIND message
  int bytesRead = 0;
  size_t offset = 0;
  size_t psize = req->content_len;
  if (psize >= maxLen) psize = maxLen - 1;
  if (psize) {
    while (offset < psize) {
      bytesRead = httpd_req_recv(req, payload + offset, psize - offset);
      if (bytesRead < 0) {
        if (bytesRead == HTTPD_SOCK_ERR_TIMEOUT) {
          delay(10);
          continue;
        } else {
          LOG_WRN("Transfer request failed with status %i", bytesRead);
          offset = 0;
          break;
        }
      } else if (bytesRead == 0) break;
      else offset += bytesRead;
    }
    payload[offset] = 0;
    LOG_VRB("payload: %s\n", payload);
  }
  return bytesRead < 0 ? false : true;
}

static bool handleProp() {
  // provide details of SD content to PC
  if (!haveResource()) return false;
  // get depth header
  bool depth = false;
  char value[10];
  if (extractHeaderVal(req, "Depth", value, sizeof(value)) == ESP_OK) depth = (!strcmp(value, "0")) ? false : true;

  // get request payload content if present (bounded to avoid stack overflow)
  char payload[512] = {0};
  if (req->content_len >= sizeof(payload)) {
    httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "PROPFIND payload too large");
    return false;
  }
  if (req->content_len) getPayload(payload, sizeof(payload));

  // common header
  httpd_resp_set_status(req, "207 Multi-Status");
  httpd_resp_set_type(req, "application/xml;charset=utf-8");
  httpd_resp_sendstr_chunk(req, XML1);

  // return details of selected folder
  File root = STORAGE.open(pathName);
  sendPropResponse(root, payload);
  if (depth && root.isDirectory()) {
    // if requested return details of each resource in folder
    File entry = root.openNextFile();
    while (entry) {
      sendPropResponse(entry, "");
      entry.close();
      entry = root.openNextFile();
    }
  }
  root.close();
  httpd_resp_sendstr_chunk(req, "</D:multistatus>");
  httpd_resp_sendstr_chunk(req, NULL);
  return true;
}

static bool handlePropPatch() {
  // ignore
  httpd_resp_set_status(req, "207 Multi-Status");
  httpd_resp_set_type(req, "application/xml; charset=utf-8");

  const char* response =
      "<?xml version=\"1.0\" encoding=\"utf-8\"?>"
      "<D:multistatus xmlns:D=\"DAV:\">"
      "</D:multistatus>";

  httpd_resp_sendstr(req, response);
  return true;
}

static bool handleOptions() {
  httpd_resp_sendstr(req, NULL);
  return true;
}

static bool handleGet() {
  // transfer file to PC
  if (!haveResource()) return false;
  if (isFolder()) {
    httpd_resp_send_404(req);
    return false;
  } else {
    httpd_resp_set_type(req, mimeTypes[getMimeType(pathName)]);
    strcpy(inFileName, pathName);
    esp_err_t res = fileHandler(req); // file content
    return res == ESP_OK ? true : false;
  }
  return true;
}

static bool handleHead() {
  if (!haveResource()) return false;
  httpd_resp_sendstr(req, NULL);
  return true;
}

static bool handleLock() {
  // provide (dummy) lock while file open
  const char* lockToken = "0123456789012345";
  httpd_resp_set_hdr(req, "Lock-Token", lockToken);
  char resp[strlen(XML5) + strlen(lockToken) + strlen(XML6) + 1];
  sprintf(resp, "%s%s%s", XML5, lockToken, XML6);
  httpd_resp_set_type(req, "application/xml;charset=utf-8");
  httpd_resp_sendstr(req, resp);
  return true;
}

static bool handleUnlock() {
  // unlock file when closed
  httpd_resp_set_status(req, "204 No Content");
  httpd_resp_sendstr(req, NULL);
  return true;
}

static bool handlePut() {
  // transfer file from PC
  if (isFolder()) return false;
  if (!haveResource(true) || !req->content_len) {
    // if no content, create file entry only
    File file = STORAGE.open(pathName, FILE_WRITE);
    file.close();
    httpd_resp_set_status(req, "201 Created");
    httpd_resp_sendstr(req, NULL);
  }
  if (req->content_len) {
    // transfer file content to SD
    strcpy(inFileName, pathName);
    esp_err_t res = uploadHandler(req);
    return res == ESP_OK ? true : false;
  }
  return true;
}

static bool handleDelete() {
  // delete file or folder
  if (!haveResource()) return false;
  // for this app, single folder level only
  deleteFolderOrFile(pathName);
  httpd_resp_sendstr(req, NULL);
  return true;
}

static bool handleMkdir() {
  // create new folder
  if (haveResource(true)) return false; // already exists
  bool res = STORAGE.mkdir(pathName);
  if (res) httpd_resp_set_status(req, "201 Created");
  else httpd_resp_set_status(req, "500 Internal Server Error");
  httpd_resp_sendstr(req, NULL);
  return res;
}

static bool checkSamePath(const char *source_path, const char *dest_path) {
  // Compare paths, excluding filenames
  const char* src_slash = strrchr(source_path, '/');
  const char* dest_slash = strrchr(dest_path, '/');

  if (!src_slash && !dest_slash) return true;
  if (!src_slash || !dest_slash) return false;

  size_t src_len = src_slash - source_path;
  size_t dest_len = dest_slash - dest_path;
  if (src_len != dest_len) return false;
  
  return strncmp(source_path, dest_path, src_len) == 0;
}

static bool handleMove() {
  // rename file or folder, or change file location
  bool res = false;
  char dest[IN_FILE_NAME_LEN];
  if (extractHeaderVal(req, "Destination", dest, sizeof(dest)) == ESP_OK) {
    // obtain destination filename
    res = true;
    urlDecode(dest);
    if (isPathTraversal(dest)) {
      httpd_resp_send_err(req, HTTPD_403_FORBIDDEN, "Path traversal not allowed");
      return false;
    }
    char* pos = strstr(dest, WEBDAV);
    if (!pos) {
      httpd_resp_send_404(req);
      return false;
    }
    memmove(dest, pos + strlen(WEBDAV), strlen(pos + strlen(WEBDAV)) + 1);

    // only allow renaming if a folder
    if (isFolder()) res = checkSamePath(pathName, dest);
    if (res) {
      res = STORAGE.rename(pathName, dest);
      if (res) httpd_resp_set_status(req, "201 Created");
      else httpd_resp_set_status(req, "500 Internal Server Error");
      httpd_resp_sendstr(req, NULL);
      return true;
    }
  }
  httpd_resp_send_404(req);
  return false;
}

static bool handleCopy() {
  // copy folder - not implemented
  // files can be copied by copy / paste actions
  httpd_resp_send_404(req);
  return false;
}

bool handleWebDav(httpd_req_t* rreq) {
  // extract method to determine which WebDAV action to take
  req = rreq;
  // common response header
  httpd_resp_set_hdr(req, "DAV", "1");
  httpd_resp_set_hdr(req, "Allow", ALLOW);

  if (req->method == HTTP_OPTIONS) return handleOptions(); // supported options
 
  snprintf(pathName, sizeof(pathName), "%s", req->uri + (sizeof(WEBDAV) - 1)); // strip out "/webdav"
  size_t pathLen = strlen(pathName);
  if (pathLen > 0 && pathName[pathLen - 1] == '/') {
    pathName[pathLen - 1] = 0; // remove final / if present
    pathLen--;
  }
  if (!pathLen) strcpy(pathName, "/"); // if pathname empty, use single /
  urlDecode(pathName);
  if (isPathTraversal(pathName)) {
    httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "Path traversal not allowed");
    return false;
  }

  if (req->method != HTTP_OPTIONS && !checkAuth(req)) return false;

  switch(req->method) {
    case HTTP_PUT: return handlePut(); // file create/uploads
    case HTTP_PROPFIND: return handleProp(); // get file or directory properties
    case HTTP_PROPPATCH: return handlePropPatch(); // property mod request
    case HTTP_GET: return handleGet(); // file downloads
    case HTTP_HEAD: return handleHead(); // file properties
    case HTTP_LOCK: return handleLock(); // open file lock
    case HTTP_UNLOCK: return handleUnlock(); // close file lock
    case HTTP_MKCOL: return handleMkdir(); // folder creation
    case HTTP_MOVE: return handleMove(); // rename or move file or directory
    case HTTP_DELETE: return handleDelete(); // delete a file or directory
    case HTTP_COPY: return handleCopy(); // copy a file or directory
    default: {
      LOG_ERR("Unhandled method %s", HTTP_METHOD_STRING(req->method));
      httpd_resp_send_err(req, HTTPD_404_NOT_FOUND, "Unhandled method");
      return false;
    }
  }
  return true;
}

#endif

#undef getMimeType

/* ===== setupAssist.cpp ===== */
#line 1 "setupAssist.cpp"

// Assist setup for new app installations
// original provided by gemi254
// 
// s60sc 2023, 2026
#if INCLUDE_CERTS

 /*

 To set app as HTTPS server, a server private key and public certificate are required
 Create keys and certificates using openssl tool
 On Windows, paste commands below into a Command Prompt (cmd) window

 Define app to have static IP address, and use this as variable substitution for openssl:
   set APP_IP="192.168.1.135"

 Create app server private key and public certificate:
   openssl req -nodes -x509 -sha256 -newkey rsa:2048 -subj "/CN=%APP_IP%" -addext "subjectAltName=IP:%APP_IP%" -extensions v3_ca -keyout prvtkey.pem -out servercert.pem -days 3660

 View server cert content:
   openssl x509 -in servercert.pem -noout -text

 Use app web page OTA Upload tab to copy servercert.pem and prvtkey.pem into ESP storage.

 Use of HTTPS is controlled on web page by option 'Use HTTPS' under Access Settings / Authentication settings or Edit Config / Network settings
 If the private key or public certificate is not loaded, the Use HTTPS setting is ignored.
 
 Enter `https://static_ip` to access the app from the browser. A security warning will be displayed as the certificate is self signed so untrusted. 
 To trust the certificate it needs to be installed on the device: 
 - open the Chrome settings page.
 - in the Privacy and security panel, expand the Security section, click on Manage certificates.
 - in the Certificate Manager panel, press Manage imported certificates from Windows
 - in the Certificates popup, select the Trusted Root Certification Authorities tab, click the Import... button to launch the Import Wizard.
 - click Next, on the next page, select Browse... All Files and locate the servercert.pem file.
 - click Next, then Finish, then in the Security Warning popup, click on Yes and another popup indicates that the import was successful.

 */

#ifndef CONFIG_MBEDTLS_EXTERNAL_MEM_ALLOC
#define CONFIG_MBEDTLS_EXTERNAL_MEM_ALLOC 1
#endif

/************************************************************************************************************/

#define PRVTKEY DATA_DIR "/prvtkey" ".pem"
#define SERVERCERT DATA_DIR "/servercert" ".pem"

char* serverCerts[2]; // private key, server key
#define NUM_CERTS 2

void loadCerts() {
  if (useHttps) {
    const char* certFiles[NUM_CERTS] = {PRVTKEY, SERVERCERT};
    for (int i = 0; i < NUM_CERTS; i++) {
      File file;
      if (STORAGE.exists(certFiles[i])) {
        file = STORAGE.open(certFiles[i], FILE_READ);
        if (!file || !file.size()) {
          LOG_WRN("Failed to load file %s", certFiles[i]);
          useHttps = false;
        } else {
          // load contents
          serverCerts[i] = psramFound() ? (char*)ps_malloc(file.size() + 1) : (char*)malloc(file.size() + 1); 
          size_t inBytes = file.read((uint8_t*)serverCerts[i], file.size());
          if (inBytes != file.size()) {
            LOG_WRN("File %s not correctly loaded", certFiles[i]);
            useHttps = false;
          }
        }
        file.close();
      } else {
        LOG_WRN("File %s not found", certFiles[i]);
        useHttps = false;
      }
    }
    if (!useHttps) LOG_WRN("HTTPS not available as server keys not loaded, using HTTP");
  }
}

#endif

/*****************************************************************/

TaskHandle_t checkDataHandle = NULL;
static bool abandonDL = false;

static bool wgetFile(const char* filePath) {
  // download required data file from github repository and store
  bool res = false;
  if (!STORAGE.exists(filePath)) {
    // HTTPS only - a plain HTTP fallback let a MITM plant the web UI's JavaScript
    bool isSecure = true;
    NetworkClientSecure sclient;
    NetworkClient pclient;
    if (!remoteServerConnect(sclient, GITHUB_HOST, HTTPS_PORT, SETASSIST)) return false; // failed to make connection

    char downloadURL[150];
    snprintf(downloadURL, 150, "%s%s", GITHUB_PATH, filePath);
    File f = STORAGE.open(filePath, FILE_WRITE);
    if (f) {
      HTTPClient https;
      if (isSecure) res = https.begin(sclient, GITHUB_HOST, HTTPS_PORT, downloadURL);
      else res = https.begin(pclient, GITHUB_HOST, HTTP_PORT, downloadURL);
      if (res) {
        LOG_INF("Downloading %s from %s over HTTP%s", filePath, downloadURL, isSecure ? "S" : "");
        int httpCode = https.GET();
        int fileSize = 0;
        if (httpCode == HTTP_CODE_OK) {
          fileSize = https.writeToStream(&f);
          if (fileSize <= 0) {
            LOG_WRN("Download failed: writeToStream - %s", https.errorToString(fileSize).c_str());
            httpCode = 0;
          } else LOG_INF("Downloaded %s, size %s", filePath, fmtSize(fileSize));       
        } else LOG_WRN("Download failed, error: %s", https.errorToString(httpCode).c_str());    
        https.end();
        f.close();
        if (httpCode == HTTP_CODE_OK) {
          if (!strcmp(filePath, CONFIG_FILE_PATH)) doRestart("Config file downloaded");
          res = true;
        } else {
          LOG_WRN("HTTP Get failed with code: %d", httpCode);
          STORAGE.remove(filePath);
#ifdef CONFIG_IDF_TARGET_ESP32
          // ESP32 devices may no longer have enough memory for HTTPS connection on this app due to increasing size of arduino-esp32 core memory footprint
          if (httpCode == 301) abandonDL = true;
#endif
        }
      }
    } else LOG_WRN("Open failed: %s", filePath);
    isSecure ? remoteServerClose(sclient) : remoteServerClose(pclient);
  } else res = true;
  return res;
}

static uint32_t lastDataFileTry = 0;

static void checkDataFilesTask(void* parameter) {
  // try and get get each remote file in turn
  bool ok = wgetFile(COMMON_JS_PATH);
  delay(100);
  ok = wgetFile(INDEX_PAGE_PATH) && ok;
  delay(100);
  appDataFiles();
  if (abandonDL) {
    snprintf(startupFailure, SF_LEN, STARTUP_FAIL "Insufficient memory to download /data folder files, OTA files from local folder");
    LOG_WRN("%s", startupFailure);
  } else if (ok) doRestart("Restart after web file download");
  else {
    // local change: no restart loop while GitHub/internet is unreachable; the app keeps running, retry later
    LOG_WRN("Web file download failed, retry in 5 min");
    lastDataFileTry = millis();
    dataFilesChecked = true; // let startup continue without the web UI files
  }
  checkDataHandle = NULL;
  vTaskDelete(NULL);
}

static bool checkFilePresent(const char* filePath) {
  if (STORAGE.exists(filePath)) {
    // if file exists but is empty, delete it to allow re-download
    File f = STORAGE.open(filePath, FILE_READ);
    size_t fSize = f.size();
    f.close();
    if (!fSize) STORAGE.remove(filePath);
  }
  return STORAGE.exists(filePath);
}

void checkDataFiles() {
  // check if required files have been downloaded
  // called on every status check; after a failed download retry every 5 min
  // also used for other external secure web requests to save stack space
#ifndef IS_ADBLOCKER
  if (setExtIP) getExtIP();
#endif
#ifdef ISCAM
  if (setGetNocturnal) getNocturnal();
#endif
  if (dataFilesChecked && !lastDataFileTry) return;
  if (lastDataFileTry && millis() - lastDataFileTry < 5 * 60 * 1000) return;
  if (abandonDL) dataFilesChecked = true;
  else {
    bool res = true;
    if (GITHUB_PATH[0]) { 
      res = checkFilePresent(COMMON_JS_PATH);
      if (res) res = checkFilePresent(INDEX_PAGE_PATH);
      if (!res) {
        if (!netIsConnected()) {
          if (netMode == 0 && (WiFi.status() == WL_NO_SSID_AVAIL || WiFi.status() == WL_DISCONNECTED)) LOG_WRN("Need to connect to AP to setup router");
          else snprintf(startupFailure, SF_LEN, STARTUP_FAIL "No internet connection to download files");
        } else if (useSecure && !timeSynchronized) {
          // the HTTPS download needs a valid clock to check the certificate;
          // timeSyncCallback() runs this check again as soon as NTP has synced (seconds)
          static bool told = false;
          if (!told) LOG_INF("Web files missing, download starts when the clock is set");
          told = true;
        } else if (checkDataHandle == NULL) {
          // separate transient download task due to TLS memory usage 
          LOG_INF("Download web files then restart");
          xTaskCreate(&checkDataFilesTask, "checkDataFilesTask", CHECK_STACK_SIZE, NULL, CHECK_PRI, &checkDataHandle);
        }
        if (startupFailure[0]) LOG_WRN("%s", startupFailure);
      } // else no download needed if GITHUB_PATH not defined
    }
    if (res) {
      dataFilesChecked = true;
      lastDataFileTry = 0; // files present (downloaded or uploaded by hand): stop retrying
    }
  }
}

const char* loginPage_html = R"~(
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="light dark">
<title>Sign in · AdGuard DNS</title>
<style>
  :root{font-family:Inter,ui-sans-serif,system-ui,-apple-system,"Segoe UI",sans-serif;color:#17233b;background:#eef3f9;font-synthesis:none}
  *{box-sizing:border-box}
  body{min-height:100vh;margin:0;display:grid;place-items:center;padding:24px;background:radial-gradient(ellipse at 18% 0%,#dceaff 0,transparent 42%),linear-gradient(145deg,#f8fbff,#edf2f8)}
  .card{width:min(100%,430px);padding:38px;border:1px solid #ffffffb8;border-radius:24px;background:#ffffffed;box-shadow:0 24px 70px #17345b20;backdrop-filter:blur(16px);animation:enter .45s ease-out}
  .brand{display:flex;align-items:center;gap:13px;margin-bottom:32px}
  .mark{width:46px;height:46px;display:grid;place-items:center;border-radius:15px;background:linear-gradient(145deg,#1475f8,#0b4ecb);color:white;font-size:22px;font-weight:800;box-shadow:0 8px 20px #1468d43d}
  .brand strong{display:block;font-size:16px;letter-spacing:-.02em}
  .brand span{display:block;margin-top:3px;color:#71809a;font-size:12px}
  h1{margin:0;color:#101c33;font-size:27px;letter-spacing:-.04em}
  .intro{margin:8px 0 25px;color:#66758f;font-size:14px;line-height:1.55}
  label{display:block;margin:17px 0 7px;color:#34435e;font-size:13px;font-weight:650}
  input{width:100%;height:48px;padding:0 14px;border:1px solid #d5deeb;border-radius:11px;background:#fbfdff;color:#15233c;font:inherit;outline:none;transition:border-color .18s,box-shadow .18s}
  input:focus{border-color:#2775ed;box-shadow:0 0 0 4px #2775ed1c}
  button{width:100%;height:49px;margin-top:23px;border:0;border-radius:11px;background:linear-gradient(100deg,#176bed,#0d56cd);color:white;font:inherit;font-weight:700;cursor:pointer;box-shadow:0 8px 18px #176bed30;transition:transform .18s,filter .18s}
  button:hover{filter:brightness(1.06);transform:translateY(-1px)}
  button:disabled{opacity:.65;cursor:wait;transform:none}
  #message{min-height:21px;margin:13px 0 0;color:#be3344;font-size:13px}
  .foot{margin-top:22px;padding-top:18px;border-top:1px solid #edf1f6;color:#78869b;font-size:12px}
  @keyframes enter{from{opacity:0;transform:translateY(12px)}to{opacity:1;transform:translateY(0)}}
  @media(prefers-reduced-motion:reduce){*,*::before,*::after{animation-duration:.01ms!important;transition-duration:.01ms!important}}
  @media(prefers-color-scheme:dark){:root{color:#e8eef9;background:#091322}body{background:radial-gradient(ellipse at 18% 0%,#102d50 0,transparent 42%),#091322}.card{border-color:#27364a;background:#111d2d;box-shadow:0 24px 70px #0006}h1,.brand strong{color:#f3f6fc}.brand span,.intro,.foot{color:#a7b5ca}label{color:#d3dced}input{border-color:#35445a;background:#0d1725;color:#e8eef9}.foot{border-color:#29364a}}
</style>
</head>
<body>
<main class="card">
  <div class="brand"><div class="mark">A</div><div><strong>AdGuard DNS</strong><span>Private network protection</span></div></div>
  <h1>Welcome back</h1>
  <p class="intro">Sign in to manage your DNS protection and device settings.</p>
  <form id="loginForm">
    <label for="username">Username</label>
    <input id="username" name="username" autocomplete="username" required autofocus>
    <label for="password">Password</label>
    <input id="password" name="password" type="password" autocomplete="current-password" required>
    <button id="submit" type="submit">Sign in</button>
    <p id="message" role="status" aria-live="polite"></p>
  </form>
  <div class="foot">Password-protected access to your local DNS dashboard.</div>
</main>
<script>
document.getElementById('loginForm').addEventListener('submit',async event=>{
  event.preventDefault();
  const button=document.getElementById('submit');
  const message=document.getElementById('message');
  button.disabled=true;button.textContent='Signing in…';message.textContent='';
  try{
    const response=await fetch('/login',{method:'POST',credentials:'same-origin',headers:{'Content-Type':'application/json','X-AdBlocker':'1'},body:JSON.stringify({username:document.getElementById('username').value,password:document.getElementById('password').value})});
    if(!response.ok)throw new Error(response.status===401?'The username or password is incorrect.':'Sign-in failed. Please try again.');
    window.location.replace('/');
  }catch(error){message.textContent=error.message;button.disabled=false;button.textContent='Sign in';}
});
</script>
</body>
</html>
)~";

const char* setupPage_html = R"~(
<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="color-scheme" content="light dark">
<title>Set up AdGuard DNS</title>
<style>
  :root{font-family:Inter,ui-sans-serif,system-ui,-apple-system,"Segoe UI",sans-serif;color:#17233b;background:#edf3f9;font-synthesis:none}
  *{box-sizing:border-box}
  body{min-height:100vh;margin:0;padding:32px 18px 56px;background:radial-gradient(ellipse at 12% 0%,#dceaff 0,transparent 38%),linear-gradient(145deg,#f8fbff,#edf2f8)}
  main{width:min(100%,860px);margin:auto}
  .hero{display:flex;align-items:center;gap:14px;margin:0 0 22px}
  .mark{width:48px;height:48px;display:grid;place-items:center;border-radius:16px;background:linear-gradient(145deg,#1475f8,#0b4ecb);color:white;font-size:22px;font-weight:800;box-shadow:0 8px 20px #1468d43d}
  .hero h1{margin:0;color:#111d33;font-size:clamp(23px,4vw,31px);letter-spacing:-.04em}
  .hero p{margin:4px 0 0;color:#66758f;font-size:14px}
  .card{margin:16px 0;padding:24px;border:1px solid #ffffffc7;border-radius:18px;background:#ffffffed;box-shadow:0 14px 40px #17345b12;backdrop-filter:blur(14px)}
  h2{margin:0 0 5px;color:#15223a;font-size:17px;letter-spacing:-.02em}
  .hint{margin:0 0 20px;color:#74829a;font-size:13px;line-height:1.55}
  .grid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:16px}
  .field{min-width:0}
  label{display:block;margin:0 0 7px;color:#34435e;font-size:13px;font-weight:650}
  input,select{width:100%;height:46px;padding:0 12px;border:1px solid #d5deeb;border-radius:10px;background:#fbfdff;color:#15233c;font:inherit;outline:none;transition:border-color .18s,box-shadow .18s}
  input:focus,select:focus{border-color:#2775ed;box-shadow:0 0 0 4px #2775ed1c}
  .ssid-wrap{position:relative}
  .dropdown{position:absolute;top:calc(100% + 6px);left:0;right:0;z-index:5;display:none;max-height:230px;overflow:auto;border:1px solid #d5deeb;border-radius:11px;background:white;box-shadow:0 12px 30px #1a2e4a20}
  .dropdown.open{display:block}
  .network{display:flex;justify-content:space-between;gap:12px;padding:11px 13px;color:#22314a;cursor:pointer}
  .network:hover,.network:focus{background:#edf4ff;outline:0}
  .signal{flex:none;color:#71809a;font-size:12px}
  .scan{margin-top:8px;border:0;background:transparent;color:#176bed;font:inherit;font-size:13px;font-weight:650;cursor:pointer}
  details{margin-top:14px;border-top:1px solid #edf1f6;padding-top:15px}
  summary{color:#33435e;font-size:13px;font-weight:650;cursor:pointer}
  details .grid{margin-top:16px}
  .actions{display:flex;align-items:center;gap:14px;margin-top:20px}
  button.primary{min-height:48px;padding:0 22px;border:0;border-radius:10px;background:linear-gradient(100deg,#176bed,#0d56cd);color:white;font:inherit;font-weight:700;cursor:pointer;box-shadow:0 8px 18px #176bed30;transition:transform .18s,filter .18s}
  button.primary:hover{filter:brightness(1.06);transform:translateY(-1px)}
  button.primary:disabled{opacity:.65;cursor:wait;transform:none}
  #message{margin:0;color:#66758f;font-size:13px}
  #message.error{color:#be3344}
  .local-address{margin-top:18px;padding:13px 15px;border-radius:11px;background:#edf5ff;color:#315b96;font-size:13px;line-height:1.5}
  code{font-family:ui-monospace,SFMono-Regular,Consolas,monospace;font-weight:700}
  @media(max-width:620px){body{padding:22px 13px 40px}.card{padding:19px}.grid{grid-template-columns:1fr;gap:13px}.actions{align-items:stretch;flex-direction:column}button.primary{width:100%}}
  @media(prefers-reduced-motion:reduce){*,*::before,*::after{transition-duration:.01ms!important}}
  @media(prefers-color-scheme:dark){:root{color:#e8eef9;background:#091322}body{background:radial-gradient(ellipse at 12% 0%,#102d50 0,transparent 38%),#091322}.hero h1,h2{color:#f3f6fc}.hero p,.hint,#message{color:#a7b5ca}.card{border-color:#27364a;background:#111d2d;box-shadow:0 14px 40px #0004}label,summary{color:#d3dced}input,select{border-color:#35445a;background:#0d1725;color:#e8eef9}.dropdown{border-color:#35445a;background:#111d2d}.network{color:#e8eef9}.network:hover,.network:focus{background:#1b2c43}.local-address{background:#152b45;color:#bdd8ff}details{border-color:#29364a}}
</style>
</head>
<body>
<main>
  <header class="hero"><div class="mark">A</div><div><h1>Set up AdGuard DNS</h1><p>Connect your ESP32 to Wi-Fi and configure the essentials.</p></div></header>
  <form id="setupForm">
    <section class="card">
      <h2>Wi-Fi connection</h2>
      <p class="hint">Choose your home network or enter its name. The device uses wireless networking only.</p>
      <div class="grid">
        <div class="field">
          <label for="ST_SSID">Network name (SSID)</label>
          <div class="ssid-wrap"><input id="ST_SSID" name="ST_SSID" placeholder="Select or enter a network" autocomplete="off" required><div id="networks" class="dropdown"></div></div>
          <button class="scan" id="scan" type="button">Scan for networks</button>
        </div>
        <div class="field">
          <label for="ST_Pass">Wi-Fi password</label>
          <input id="ST_Pass" name="ST_Pass" type="password" autocomplete="new-password" placeholder="Enter your network password">
        </div>
      </div>
    </section>
    <section class="card">
      <h2>DNS and local time</h2>
      <p class="hint">Use reliable upstream resolvers for allowed queries. Bangladesh time is selected by default.</p>
      <div class="grid">
        <div class="field"><label for="ST_ns1">Upstream DNS 1</label><input id="ST_ns1" value="1.1.1.1" inputmode="decimal"></div>
        <div class="field"><label for="ST_ns2">Upstream DNS 2</label><input id="ST_ns2" value="1.0.0.1" inputmode="decimal"></div>
        <div class="field"><label for="timezone">Time zone</label><select id="timezone"><option value="UTC-6" selected>Bangladesh Standard Time (UTC+06:00)</option><option value="UTC0">Coordinated Universal Time (UTC)</option><option value="EST5EDT,M3.2.0,M11.1.0">US Eastern (with daylight saving)</option></select></div>
        <div class="field"><label for="hostName">Device name</label><input id="hostName" value="adguard" maxlength="31" autocomplete="off"></div>
      </div>
      <div class="local-address">After setup, open <code>http://adguard.local</code> on a device that supports mDNS. The device IP is also available as a fallback.</div>
    </section>
    <section class="card">
      <h2>Protect device access</h2>
      <p class="hint">Optional but recommended. Set both fields to enable the sign-in page for the dashboard.</p>
      <div class="grid">
        <div class="field"><label for="Auth_Name">Dashboard username</label><input id="Auth_Name" autocomplete="username" maxlength="31" placeholder="Optional"></div>
        <div class="field"><label for="Auth_Pass">Dashboard password</label><input id="Auth_Pass" type="password" autocomplete="new-password" maxlength="63" placeholder="Use at least 8 characters"></div>
      </div>
      <details>
        <summary>Advanced network settings</summary>
        <div class="grid">
          <div class="field"><label for="ST_ip">Static device IP (optional)</label><input id="ST_ip" inputmode="decimal" placeholder="Leave blank for automatic"></div>
          <div class="field"><label for="ST_gw">Gateway (optional)</label><input id="ST_gw" inputmode="decimal" placeholder="Usually your router address"></div>
          <div class="field"><label for="ST_sn">Subnet mask</label><input id="ST_sn" value="255.255.255.0" inputmode="decimal"></div>
          <div class="field"><label for="AP_Pass">Fallback hotspot password</label><input id="AP_Pass" type="password" autocomplete="new-password" minlength="8" placeholder="Optional, 8+ characters"></div>
        </div>
      </details>
      <div class="actions"><button class="primary" id="connect" type="submit">Save and connect</button><p id="message" role="status" aria-live="polite">The device will restart after saving.</p></div>
    </section>
  </form>
</main>
<script>
const headers={'X-AdBlocker':'1'};
const networks=document.getElementById('networks');
async function scanNetworks(){
  const button=document.getElementById('scan');
  button.disabled=true;button.textContent='Scanning…';
  try{
    const response=await fetch('/wifi',{headers});
    if(!response.ok)throw new Error('Network scan failed.');
    const data=await response.json();
    networks.replaceChildren();
    if(!data.networks.length){const empty=document.createElement('div');empty.className='network';empty.textContent='No networks found. Enter the SSID manually.';networks.appendChild(empty);}
    data.networks.forEach(network=>{
      const option=document.createElement('div');option.className='network';option.tabIndex=0;
      const name=document.createElement('span');name.textContent=network.ssid;
      const signal=document.createElement('span');signal.className='signal';signal.textContent=network.encryption+' · '+network.strength+' dBm';
      option.append(name,signal);
      const choose=()=>{document.getElementById('ST_SSID').value=network.ssid;networks.classList.remove('open');};
      option.addEventListener('click',choose);option.addEventListener('keydown',event=>{if(event.key==='Enter'||event.key===' '){event.preventDefault();choose();}});
      networks.appendChild(option);
    });
    networks.classList.add('open');
  }catch(error){showMessage(error.message,true);}
  finally{button.disabled=false;button.textContent='Scan for networks';}
}
function showMessage(text,error=false){const message=document.getElementById('message');message.textContent=text;message.classList.toggle('error',error);}
function validIPv4(value){const parts=value.split('.');return parts.length===4&&parts.every(part=>/^\d{1,3}$/.test(part)&&Number(part)<=255);}
document.getElementById('scan').addEventListener('click',scanNetworks);
document.getElementById('ST_SSID').addEventListener('focus',()=>{if(networks.childElementCount)networks.classList.add('open');});
document.addEventListener('click',event=>{if(!event.target.closest('.ssid-wrap'))networks.classList.remove('open');});
document.getElementById('setupForm').addEventListener('submit',async event=>{
  event.preventDefault();
  const button=document.getElementById('connect');
  const values={
    ST_SSID:document.getElementById('ST_SSID').value.trim(),
    ST_Pass:document.getElementById('ST_Pass').value,
    ST_ns1:document.getElementById('ST_ns1').value.trim(),
    ST_ns2:document.getElementById('ST_ns2').value.trim(),
    timezone:document.getElementById('timezone').value,
    hostName:document.getElementById('hostName').value.trim()||'adguard',
    ST_ip:document.getElementById('ST_ip').value.trim(),
    ST_gw:document.getElementById('ST_gw').value.trim(),
    ST_sn:document.getElementById('ST_sn').value.trim(),
    AP_Pass:document.getElementById('AP_Pass').value,
    Auth_Name:document.getElementById('Auth_Name').value.trim(),
    Auth_Pass:document.getElementById('Auth_Pass').value
  };
  if(!values.ST_SSID){showMessage('Choose or enter your Wi-Fi network name.',true);return;}
  if((values.ST_ip||values.ST_gw)&&(!values.ST_ip||!values.ST_gw||!values.ST_sn)){showMessage('For a static IP, enter the device IP, gateway, and subnet mask.',true);return;}
  if((values.ST_ip||values.ST_gw)&&![values.ST_ip,values.ST_gw,values.ST_sn].every(validIPv4)){showMessage('Check the static IP, gateway, and subnet mask values.',true);return;}
  if((values.ST_ns1&&!validIPv4(values.ST_ns1))||(values.ST_ns2&&!validIPv4(values.ST_ns2))){showMessage('Enter valid IPv4 addresses for upstream DNS.',true);return;}
  if(Boolean(values.Auth_Name)!==Boolean(values.Auth_Pass)){showMessage('Enter both dashboard credentials, or leave both empty.',true);return;}
  if(values.Auth_Pass&&values.Auth_Pass.length<8){showMessage('Choose a dashboard password with at least 8 characters.',true);return;}
  if(values.AP_Pass&&values.AP_Pass.length<8){showMessage('The fallback hotspot password must be at least 8 characters.',true);return;}
  button.disabled=true;button.textContent='Saving settings…';showMessage('Saving your network and security settings…');
  try{
    const changes=['ST_SSID','ST_Pass','ST_ns1','ST_ns2','timezone','hostName','ST_ip','ST_gw','ST_sn','AP_Pass'];
    for(const key of changes){
      const response=await fetch('/control?'+encodeURIComponent(key)+'='+encodeURIComponent(values[key]),{headers});
      if(!response.ok)throw new Error('Could not save '+key+'.');
    }
    let authHeaders=headers;
    if(values.Auth_Name){
      for(const key of ['Auth_Name','Auth_Pass']){
        const response=await fetch('/control?'+key+'='+encodeURIComponent(values[key]),{headers});
        if(!response.ok)throw new Error('Could not save dashboard sign-in settings.');
      }
      authHeaders={...headers,Authorization:'Basic '+btoa(values.Auth_Name+':'+values.Auth_Pass)};
    }
    const saved=await fetch('/control?save=1',{headers:authHeaders});
    if(!saved.ok)throw new Error('Settings could not be written to device storage.');
    showMessage('Settings saved. Restarting and joining your Wi-Fi network…');
    await fetch('/control?reset=1',{headers:authHeaders});
  }catch(error){showMessage(error.message,true);button.disabled=false;button.textContent='Save and connect';}
});
</script>
</body>
</html>
)~";

#ifndef IS_ADBLOCKER
const char* otaPage_html = R"~(
<!DOCTYPE html>
<html>
  <head>
    <title>OTA</title>
    <style>
      html body {height: 100%;}
      body {
        font-family: Helvetica  !important;
        background: #181818;
        color: WhiteSmoke;
        font-size: 1rem;; 
      }
    </style>
  </head>
  <body>
    <br>
    <h3>Upload data file or bin file to ESP32</h3>
    <br>
    <a href="javascript:history.back()" style="color: WhiteSmoke;">Go Back</a>
    <br><br><br>
    <form id="upload_form" enctype="multipart/form-data" method="post">
      <input type="file" name="otafile" id="otafile" onchange="otaUploadFile()"><br>
      <br>
      <progress id="progressOta" value="0" max="100" style="width:200px;"></progress>%
      <h3 id="status"></h3>
      <p id="loaded_n_total"></p>
    </form>
    
    <script>
      const defaultPort = window.location.protocol == 'http:' ? 80 : 443; 
      const webPort = !window.location.port ? defaultPort : window.location.port; // in case alternative ports specified
      const webServer = window.location.protocol + '//' + document.location.hostname + ':' + webPort;
      const $ = document.querySelector.bind(document);
   
      async function otaUploadFile() {
        // notify server to start ota 
        let file = $("#otafile").files[0];
        const response = await fetch('/control?startOTA=' + file.name);
        if (response.ok) {
          // submit file for uploading
          let xhr = new XMLHttpRequest();
          xhr.upload.addEventListener("progress", progressHandler, false);
          xhr.addEventListener("load", completeHandler, false);
          xhr.addEventListener("error", errorHandler, false);
          xhr.addEventListener("abort", abortHandler, false);
          xhr.open("POST", webServer + '/upload');
          xhr.send(file);
        } else alert(response.status + ": " + response.statusText); 
      }

      function progressHandler(event) {
        $("#loaded_n_total").innerHTML = "Uploaded " + event.loaded + " of " + event.total + " bytes";
        let percent = (event.loaded / event.total) * 100;
        $("#progressOta").value = Math.round(percent);
        $("#status").innerHTML = Math.round(percent) + "% transferred";
        if (event.loaded == event.total) $("#status").innerHTML = 'Uploaded, wait for completion result';
      }

      function completeHandler(event) {
        $("#status").innerHTML = event.target.responseText;
        $("#progressOta").value = 0;
      }

      function errorHandler(event) {
        $("#status").innerHTML = "Upload Failed";
        $("#progressOta").value = 0;
      }

      function abortHandler(event) {
        $("#status").innerHTML = "Upload Aborted";
        $("#progressOta").value = 0;
      }
    </script>
  </body>
</html>
)~";

const char* failPageS_html = R"~(
<!DOCTYPE html>
<html>
  <head>
    <title>Startup Failure</title>
    <script>
      function getLog() {
        fetch('/control?displayLog=1')
        .then(response => response.text())
        .then(logdata => { document.getElementById('appLog').innerText = logdata;})
        .catch(error => alert('Error fetching log:', error));
      }
    </script>
  </head>
  <body>
    <h2>
)~";

const char* failPageE_html = R"~(
    </h2>
    <h3><a href="#" onclick="getLog(); return false;"><button class=styled-button>Check log</button></a></h3>
    <h3><a href=/control?reset=1><button class=styled-button>Reboot ESP after fix</button></a></h3>
    <h3><a href=/web?OTA.htm><button class=styled-button>OTA Update</button></a></h3>
    <div id="appLog"></div>
  </body>
</html>
)~";

#endif // IS_ADBLOCKER


/* ===== appSpecific.cpp ===== */
#line 1 "appSpecific.cpp"
// AdBlocker specific functions
//
// dateno1 2026
// s60sc 2020, 2023, 2026
#include <algorithm>
#include "esp_rom_crc.h"

#if USE_EMBEDDED
#endif

static void useConfiguredDns();

const size_t prvtkey_len = 0;
const size_t cacert_len = 0;
const char* prvtkey_pem = "";
const char* cacert_pem = "";

static size_t maxDomains; // for reserving ptrs memory
static size_t minMemory; // min free memory after vector populated
static const uint16_t maxLineLen = 1024; // max length of line processed in downloaded blocklists
static uint8_t maxDomLen; // max length of domain name in blocklist
static char fileURL[IN_FILE_NAME_LEN] = {0};
static char fileURL2[IN_FILE_NAME_LEN] = {0}; // optional extra blocklists, merged
static char fileURL3[IN_FILE_NAME_LEN] = {0};
static volatile bool pauseOn = false;          // timed pause of blocking
static uint32_t pauseUntilMs = 0;
static bool pauseShown = false;                // pauseLeft status text shows a pause
// downloads run in statusCheckTask via doAppPing(), never in setup() and never by
// restarting the device, so DNS is served from the first seconds of a boot and during a Reload
static volatile bool reloadRequested = false;  // user pressed Reload
static bool downloadPending = false;           // boot / retry download still to do
static uint32_t retryAtMs = 0;                 // earliest retry after a failed download
static time_t lastLoadEpoch = 0;               // when the active list was downloaded (0 = unknown)
static uint8_t listNum = 0, listTotal = 0;     // progress "1/2 45%" with extra lists
static uint8_t truncatedList = 0;              // list that hit the memory / domain limit (shown in progress)
static uint32_t parsedDomains = 0;             // domains found in the current download
#define MIN_LIST_DOMAINS 10                    // fewer = not a blocklist (error / captive page)
static char progText[32] = "";
static void setProg(const char* s) {
  strlcpy(progText, s, sizeof(progText));
  updateConfigVect("loadProg", s);
}
// last few blocked names for the web page ("what broke this site?")
#define RECENT_MAX 10
static char recentName[RECENT_MAX][64];
static time_t recentTime[RECENT_MAX];
static uint8_t recentHead = 0;

bool blockingPaused() {
  // cheap check for dnsTask; expiry is reported by doAppPing()
  if (pauseOn && (int32_t)(millis() - pauseUntilMs) >= 0) pauseOn = false;
  return pauseOn;
}
static char fmtStorageSize[FILE_NAME_LEN];

static int timeoutVal = 10000; // 10 secs on download stream data being available
static size_t blocklistSize = 0;
static uint8_t domainLine[maxLineLen];
static uint32_t blockCnt = 0, allowCnt = 0, itemsLoaded = 0, pendingItems = 0, duplicates = 0;
static bool stopLoad = false;
static bool downloading = false;
static bool adBlockOn = true; // whether app is set to block or not by user
static bool useSnap = false; // whether flash is used to store snapshot
static volatile bool blocklistReady = false; // false while rebuilding/sorting ptrs[]
static SemaphoreHandle_t blMutex = NULL;
static char lastBlockedDomain[IN_FILE_NAME_LEN] = {0};
size_t storageSize;
uint32_t* ptrs; // ordered pointers to domain names
char* storage; // linear domain name storage
static uint32_t lastLoadMs = 0; // millis() of last successful blocklist download
static char lastActionResult[160] = "";

static inline void blLock() {
  if (blMutex) xSemaphoreTake(blMutex, portMAX_DELAY);
}
static inline void blUnlock() {
  if (blMutex) xSemaphoreGive(blMutex);
}

/* Custom CA cache - kept for process lifetime, lives in PSRAM when
 * possible so even a multi-KB CA.pem never squeezes internal SRAM. */
static char*  g_caBuf = nullptr;  // NUL-terminated PEM text
static size_t g_caLen = 0;
static bool   g_caTried = false;  // load-once flag

static uint32_t binarySearch(const char* searchStr, bool doUpdate) {
  // binary split search
  // for an update, return 0 if found (duplicate) else return ptr
  // for a check, return ptr if found else return 0
  int first = 0, ptr = 0;
  int last = itemsLoaded - 1;
  while (first <= last) {
    ptr = (first + last) / 2;
    int diff = strcmp(storage + ptrs[ptr], searchStr);
    if (diff < 0) first = ptr + 1;
    else if (diff > 0) last = ptr - 1;
    else return doUpdate ? 0 : ptr; // found (diff = 0)
  }
  // not found
  return doUpdate ? ptr : 0;
}

static size_t formatDomain(char* domName) {
  // format input domain name by removing whitespace, www. prefix and converting to lowercase
  trim(domName);
  toCase(domName);
  size_t domLen = strlen(domName);
  int wwwOffset = (strncmp(domName, "www.", 4) == 0) ? 4 : 0;  // remove any leading "www."
  memmove(domName, domName + wwwOffset,  domLen + 1 - wwwOffset);
  return domLen - wwwOffset;
}

/* an entry blocks the name and all its subdomains, as "||name^" does in the adblock
 * lists of Pi-hole and AdGuard Home. Most current lists (Hagezi, OISD, AdGuard) are written that
 * way: they list doubleclick.net, not every host below it. Entries "@name" are exceptions (a list's
 * "@@||name^" rules and the user's Unblock); they sort together, between digits and letters. */
static uint32_t allowEntries = 0;              // number of "@" entries in [0, itemsLoaded)

static uint32_t lowerBound(const char* s) {
  uint32_t first = 0, last = itemsLoaded;
  while (first < last) {
    uint32_t mid = (first + last) / 2;
    if (strcmp(storage + ptrs[mid], s) < 0) first = mid + 1;
    else last = mid;
  }
  return first;
}

static void countExceptions() {
  // caller holds blLock or is the only writer
  allowEntries = itemsLoaded ? lowerBound("A") - lowerBound("@") : 0;
}

static bool validDomain(const char* d) {
  // a host name after formatDomain(): letters, digits, '-', '_' and dots, at least one dot, no
  // empty label, not an IP address. Rejects adblock patterns (*), paths and other rule syntax,
  // which were stored before as names that never match anything
  bool dot = false, alpha = false;
  if (!*d || *d == '.') return false;
  for (const char* p = d; *p; p++) {
    char c = *p;
    if (c == '.') {
      if (p[1] == '.' || p[1] == 0) return false;
      dot = true;
    } else if ((c >= 'a' && c <= 'z') || c == '-' || c == '_') alpha = true;
    else if (c < '0' || c > '9') return false;
  }
  return dot && alpha;
}

static bool validCustomKeyword(const char* keyword) {
  // Custom keywords intentionally match inside any DNS name, so reject short or numeric-only keys.
  if (strlen(keyword) < 3) return false;
  bool alpha = false;
  for (const char* p = keyword; *p; p++) {
    char c = *p;
    if (c >= 'a' && c <= 'z') alpha = true;
    else if ((c < '0' || c > '9') && c != '-' && c != '_') return false;
  }
  return alpha;
}

static int8_t matchDomain(const char* name, char* rule = nullptr, size_t ruleLen = 0) {
  // check the name, then each parent down to (not including) the top-level domain; the most
  // specific entry decides. Returns 1 blocked, -1 allowed by an exception, 0 not listed.
  // rule receives the matching domain name or "~keyword". Caller holds blLock.
  char buf[IN_FILE_NAME_LEN + 1];
  size_t n = strlen(name);
  if (n == 0 || n >= IN_FILE_NAME_LEN) return 0;
  buf[0] = '@';
  memcpy(buf + 1, name, n + 1);
  char* level = buf + 1;
  while (true) {
    int8_t res = 0;
    if (allowEntries) {
      char save = level[-1];                     // '.' before this level (or the '@' at buf[0])
      level[-1] = '@';
      if (binarySearch(level - 1, false)) res = -1;
      level[-1] = save;
    }
    if (!res && binarySearch(level, false)) res = 1;
    if (res) {
      if (rule) strlcpy(rule, level, ruleLen);
      return res;
    }
    char* dot = strchr(level, '.');
    if (!dot || !strchr(dot + 1, '.')) break; // next level would be the TLD alone
    level = dot + 1;
  }

  // Broad custom keywords match anywhere in a DNS name; domain exceptions above take precedence.
  for (uint32_t i = lowerBound("~"); i < itemsLoaded && storage[ptrs[i]] == '~'; i++) {
    const char* keyword = storage + ptrs[i] + 1;
    if (*keyword && strstr(name, keyword)) {
      if (rule) strlcpy(rule, storage + ptrs[i], ruleLen);
      return 1;
    }
  }
  return 0;
}

static void removeDomainAt(uint32_t idx) {
  // remove a sorted entry (caller holds blLock). Deleting used to blank the name in
  // place, which left "" inside the sorted table and made binary search miss neighbouring domains.
  if (idx < 2 || idx >= itemsLoaded) return;   // 0 and 1 are the "!" and "#" sentinels
  if (storage[ptrs[idx]] == '@' && allowEntries) allowEntries--;
  memmove(&ptrs[idx], &ptrs[idx + 1], (itemsLoaded - idx) * sizeof(uint32_t)); // incl. trailing sentinel
  itemsLoaded--;
  pendingItems = itemsLoaded;
  lastBlockedDomain[0] = 0;
}

static void noteRecent(const char* name) {
  blLock();
  uint8_t last = (recentHead + RECENT_MAX - 1) % RECENT_MAX;
  if (strcmp(recentName[last], name)) {
    strlcpy(recentName[recentHead], name, sizeof(recentName[0]));
    recentTime[recentHead] = time(NULL);
    recentHead = (recentHead + 1) % RECENT_MAX;
  }
  blUnlock();
}

static void addDomain(uint32_t ptr, const char* domainStr, size_t domLen) {
  // domain names stored linearly in 'storage' in order received
  // pointer to each domain stored in 'ptrs' sorted alphabetically by corresponding domain
  // the number of unique domains may be lower than the source file which may have
  // entries of the form www .vinted-pl-id002c.celebx.top and vinted-pl-id002c.celebx.top
  // which are treated in this app as a single entry as the www is ignored

  // central capacity guard - protects storage and ptrs[] bounds for ALL callers
  if (blocklistSize + domLen + 1 > storageSize || itemsLoaded >= maxDomains) {
    LOG_VRB("Ignored '%s', blocklist storage/limit reached", domainStr);
    return;
  }
  // check what is already at location
  int diff = strcmp(storage + ptrs[ptr], domainStr);
  // append domain name to storage
  memcpy(storage + blocklistSize, domainStr, domLen);
  storage[blocklistSize + domLen] = 0;
  // make space for new domain pointer at identified location by shifting following locations
  if (diff < 0) ptr++; // to insert after
  memmove(&ptrs[ptr + 1], &ptrs[ptr], (itemsLoaded - ptr) * sizeof(uint32_t));
  
  // insert new domain pointer
  ptrs[ptr] = blocklistSize; // points to latest domain name in 'storage'
  blocklistSize += domLen + 1; // add terminator
  itemsLoaded++;
  ptrs[itemsLoaded] = blocklistSize;
  pendingItems = itemsLoaded;
  if (domainStr[0] == '@') allowEntries++;
  lastBlockedDomain[0] = 0; // a new exception can unblock the cached name
}

/* Bulk load: downloaded domains are appended unsorted after the sorted prefix [0, itemsLoaded),
 * then sorted, deduplicated, and compacted in finalizeBlocklist().
 * DNS lookups only search [0, itemsLoaded) while downloading, and pause cleanly via
 * blMutex/blocklistReady during finalizeBlocklist(). */

static bool appendDomain(const char* domainStr, size_t domLen) {
  // cheap check for the common case of consecutive duplicates (eg "www.x" then "x")
  if (pendingItems > itemsLoaded && !strcmp(storage + ptrs[pendingItems - 1], domainStr)) {
    duplicates++;
    return true;
  }
  if (blocklistSize + domLen + 1 > storageSize || pendingItems >= maxDomains) {
    LOG_VRB("Ignored '%s', blocklist storage/limit reached", domainStr);
    return false;
  }
  memcpy(storage + blocklistSize, domainStr, domLen);
  storage[blocklistSize + domLen] = 0;
  ptrs[pendingItems++] = blocklistSize;
  blocklistSize += domLen + 1;
  return true;
}

static uint32_t cmpCount = 0;
static bool domainLess(uint32_t a, uint32_t b) {
  // yield occasionally so a long sort in PSRAM cannot starve other tasks or trip the watchdog
  if ((++cmpCount & 0x3FFF) == 0) vTaskDelay(1);
  return strcmp(storage + a, storage + b) < 0;
}

static void finalizeBlocklist(bool forSpace = false) {
  // Sort pointer table in O(N log N), drop duplicates & empty (deleted) entries, and compact storage
  // compaction (offset sort + move + second name sort, seconds of unfiltered DNS) only
  // when space is needed or more than 1/8 of the arena is wasted by dropped duplicates
  uint32_t n = pendingItems;
  if (n <= itemsLoaded) {
    blLock();
    ptrs[itemsLoaded] = blocklistSize;
    blocklistReady = true;
    blUnlock();
    return;
  }
  uint32_t t0 = millis();

  // Pause DNS lookups while ptrs[] and storage[] are reordered and compacted
  blLock();
  blocklistReady = false;
  lastBlockedDomain[0] = 0;
  blUnlock();

  std::sort(ptrs, ptrs + n, domainLess);

  // Deduplicate in place and drop empty (deleted) entries
  uint32_t u = 0;
  for (uint32_t i = 0; i < n; i++) {
    const char* cur = storage + ptrs[i];
    if (!*cur) continue;
    if (u > 0 && !strcmp(cur, storage + ptrs[u - 1])) {
      duplicates++;
    } else {
      ptrs[u++] = ptrs[i];
    }
    if ((i & 0xFFF) == 0) vTaskDelay(1);
  }

  size_t live = 0;
  for (uint32_t i = 0; i < u; i++) live += strlen(storage + ptrs[i]) + 1;
  if (forSpace || (blocklistSize - live) * 8 > storageSize) {
    // Compact storage: walk live names in storage order and slide each down over gaps
    vTaskDelay(1);
    std::sort(ptrs, ptrs + u);
    size_t w = 0;
    for (uint32_t i = 0; i < u; i++) {
      size_t len = strlen(storage + ptrs[i]) + 1;
      if (ptrs[i] != w) memmove(storage + w, storage + ptrs[i], len);
      ptrs[i] = w;
      w += len;
      if ((i & 0xFFF) == 0) vTaskDelay(1);
    }
    if (blocklistSize > w) memset(storage + w, 0, blocklistSize - w); // addDomain() relies on zeroed free space
    blocklistSize = w;
    std::sort(ptrs, ptrs + u, domainLess); // back into alphabetical order for binary search
  }
  ptrs[u] = blocklistSize; // trailing sentinel
  vTaskDelay(1);

  blLock();
  pendingItems = u;
  itemsLoaded = u;
  countExceptions();
  lastBlockedDomain[0] = 0;
  blocklistReady = true;
  blUnlock();
  LOG_INF("Sorted & compacted %lu domains in %lums", (unsigned long)(u > 2 ? u - 2 : 0), (unsigned long)(millis() - t0));
}

static bool updateCustomFile(const char* rule, bool doDelete) {
  // user supplied domain or keyword to add to or delete from blocklist
  File file = STORAGE.open(CUSTOM_FILE_PATH, FILE_APPEND);
  if (file) {
    if (doDelete) file.print("#"); // mark as deleted
    file.println(rule);
    file.close();
    return true;
  } else LOG_ERR("Failed to open %s", CUSTOM_FILE_PATH);
  return false;
}

bool isDomainBlocked(const char* domainName, bool* pausedHit) {
  if (pausedHit) *pausedHit = false;
  // normalize: strip trailing root dot, force lowercase, strip leading "www."
  // (matches formatDomain() used when populating the blocklist)
  char normName[IN_FILE_NAME_LEN];
  size_t n = strlen(domainName);
  if (n == 0 || n >= IN_FILE_NAME_LEN) return false;

  if (domainName[n - 1] == '.') n--; // tolerate "example.com."
  for (size_t i = 0; i < n; i++)
    normName[i] = (char)tolower((unsigned char)domainName[i]);
  normName[n] = 0;

  // RFC 6761: localhost is always loopback, never blocklisted
  if (!strcmp(normName, "localhost")) {
    ++allowCnt;
    LOG_VRB("%s -> loopback (fixed)", normName);
    return false;
  }

  // Strip leading "www." so "www.ads.example" matches stored "ads.example"
  const char* lookupName = (strncmp(normName, "www.", 4) == 0) ? normName + 4 : normName;

  bool blocked = false;
  if (adBlockOn) {
    uint64_t usElapsed = micros();
    blLock();
    if (blocklistReady && itemsLoaded > 2) {
      // check if received domain name same as previous blocked domain to skip search
      blocked = (lastBlockedDomain[0] && !strcmp(lookupName, lastBlockedDomain))
                ? true
                : matchDomain(lookupName) > 0; // parents count too, see matchDomain()
      if (blocked) strlcpy(lastBlockedDomain, lookupName, sizeof(lastBlockedDomain));
    }
    blUnlock();
    if (blocked && blockingPaused()) {
      // listed but blocking is paused: let it through, caller shortens the TTL
      blocked = false;
      if (pausedHit) *pausedHit = true;
    }
    if (blocked) noteRecent(lookupName);

    // Mitigate stat overcounting:
    // 1. Skip reverse-DNS PTR lookups (*.in-addr.arpa / *.ip6.arpa) which are not real domain visits.
    // 2. Deduplicate back-to-back queries for the same domain within 1s (e.g. simultaneous IPv4 A + IPv6 AAAA).
    const size_t normLen = strlen(normName);
    const bool isPtrLookup = (normLen > 13 && !strcmp(normName + normLen - 13, ".in-addr.arpa")) ||
                             (normLen > 9 && !strcmp(normName + normLen - 9, ".ip6.arpa"));
    if (!isPtrLookup) {
      static char lastCountedDomain[IN_FILE_NAME_LEN] = "";
      static uint32_t lastCountedMs = 0;
      uint32_t nowMs = millis();
      if (strcmp(lookupName, lastCountedDomain) != 0 || (nowMs - lastCountedMs) > 1000) {
        blocked ? ++blockCnt : ++allowCnt;
        strlcpy(lastCountedDomain, lookupName, sizeof(lastCountedDomain));
        lastCountedMs = nowMs;
      }
    }

    uint64_t checkTime = micros() - usElapsed;
    LOG_VRB("Check %s %s in %lluus", normName, (blocked) ? "*Blocked*" : "Allowed", checkTime);
  }
  return blocked;
}

DnsResult checkBlocklist(const char* domainName, IPAddress& retIP) {
  // legacy wrapper: check blocklist, else query upstream A forwarder
  char normName[IN_FILE_NAME_LEN];
  size_t n = strlen(domainName);
  if (n == 0 || n >= IN_FILE_NAME_LEN) {
    retIP = IPAddress(0, 0, 0, 0);
    return DNS_SERVFAIL;
  }
  if (domainName[n - 1] == '.') n--;
  for (size_t i = 0; i < n; i++)
    normName[i] = (char)tolower((unsigned char)domainName[i]);
  normName[n] = 0;

  if (!strcmp(normName, "localhost")) {
    retIP = IPAddress(127, 0, 0, 1);
    ++allowCnt;
    return DNS_RESOLVED;
  }
  if (isDomainBlocked(normName)) {
    retIP = IPAddress(0, 0, 0, 0);
    return DNS_BLOCKED;
  }
  return resolveDomainStatus(normName, retIP);
}

#define ACTION_RESULT(fmt, ...) do { snprintf(lastActionResult, sizeof(lastActionResult), fmt, ##__VA_ARGS__); LOG_INF(fmt, ##__VA_ARGS__); } while (0)

// block / unblock with the smallest change, shared by the web page and loadCustom().
// Unblocking deletes the name's own entry and, if a parent entry still blocks it, adds the
// exception "@name". Blocking removes that exception and adds an entry if still not blocked.
// Caller holds blLock. Return true if the list changed.
static bool unblockName(const char* name) {
  bool changed = false;
  if (uint32_t idx = binarySearch(name, false)) {
    removeDomainAt(idx);
    changed = true;
  }
  if (matchDomain(name) > 0) {
    char ex[IN_FILE_NAME_LEN + 1];
    snprintf(ex, sizeof(ex), "@%s", name);
    if (uint32_t at = binarySearch(ex, true)) {
      addDomain(at, ex, strlen(ex));
      changed = true;
    }
  }
  return changed;
}

static bool blockName(const char* name) {
  bool changed = false;
  char ex[IN_FILE_NAME_LEN + 1];
  snprintf(ex, sizeof(ex), "@%s", name);
  if (uint32_t idx = binarySearch(ex, false)) {
    removeDomainAt(idx);
    changed = true;
  }
  if (matchDomain(name) <= 0) {
    if (uint32_t at = binarySearch(name, true)) {
      addDomain(at, name, strlen(name));
      changed = true;
    }
  }
  return changed;
}

static bool changeKeywordRule(const char* keyword, bool doDelete) {
  char rule[IN_FILE_NAME_LEN + 1];
  snprintf(rule, sizeof(rule), "~%s", keyword);
  if (doDelete) {
    uint32_t idx = binarySearch(rule, false);
    if (!idx) return false;
    removeDomainAt(idx);
    return true;
  }
  uint32_t idx = binarySearch(rule, true);
  if (!idx) return false;
  addDomain(idx, rule, strlen(rule));
  return true;
}

static void checkDomain(const char* inName, bool doUpdate, bool doDelete) {
  // check, block (doUpdate) or unblock (doDelete) a user supplied domain or keyword
  char domName[IN_FILE_NAME_LEN];
  strlcpy(domName, inName, sizeof(domName));
  trim(domName);
  toCase(domName);
  bool keyword = strchr(domName, '.') == nullptr;
  size_t domLen = keyword ? strlen(domName) : formatDomain(domName);
  if (domLen && domName[domLen - 1] == '.') domName[--domLen] = 0;
  if (!domLen) {
    ACTION_RESULT("No domain name entered");
    return;
  }
  if (keyword) {
    if (domLen + 2 >= maxDomLen || !validCustomKeyword(domName)) {
      ACTION_RESULT("%s is not a valid keyword (use at least 3 letters)", domName);
      return;
    }
  } else {
    if (domLen + 1 >= maxDomLen) {
      ACTION_RESULT("Domain name %s is too long to process", domName);
      return;
    }
    if (!validDomain(domName)) {
      ACTION_RESULT("%s is not a valid domain name", domName);
      return;
    }
  }
  if (!blocklistReady || ((doUpdate || doDelete) && downloading)) {
    ACTION_RESULT("Blocklist reload in progress, try again shortly");
    return;
  }

  if (keyword) {
    char rule[IN_FILE_NAME_LEN + 1];
    snprintf(rule, sizeof(rule), "~%s", domName);
    blLock();
    bool exists = binarySearch(rule, false) != 0;
    blUnlock();

    if (!doUpdate && !doDelete) {
      ACTION_RESULT(exists ? "Custom keyword %s IS in blocklist" : "Custom keyword %s NOT in blocklist", domName);
      return;
    }
    if (doUpdate && exists) {
      ACTION_RESULT("Custom keyword %s NOT added as duplicate", domName);
      return;
    }
    if (doDelete && !exists) {
      ACTION_RESULT("Custom keyword %s NOT removed as not in blocklist", domName);
      return;
    }

    bool changed = false, reloading = false;
    blLock();
    if (blocklistReady && !downloading) changed = changeKeywordRule(domName, doDelete);
    else reloading = true;
    blUnlock();

    if (reloading) ACTION_RESULT("Blocklist reload in progress, try again shortly");
    else if (!changed) ACTION_RESULT("Custom keyword %s NOT changed, blocklist storage is full", domName);
    else if (!updateCustomFile(rule, doDelete)) ACTION_RESULT("Custom keyword %s changed but NOT saved", domName);
    else if (doUpdate) ACTION_RESULT("Custom keyword %s IS added; matching names may include unrelated domains", domName);
    else ACTION_RESULT("Custom keyword %s IS removed", domName);
    return;
  }

  char rule[IN_FILE_NAME_LEN] = "";
  blLock();
  int8_t m = matchDomain(domName, rule, sizeof(rule));
  blUnlock();
  bool viaParent = strcmp(rule, domName) != 0;

  if (!doUpdate && !doDelete) {
    // check only
    if (m > 0 && viaParent) ACTION_RESULT("Domain name %s IS blocked, by blocklist entry %s", domName, rule);
    else if (m > 0) ACTION_RESULT("Domain name %s IS in blocklist", domName);
    else if (m < 0 && viaParent) ACTION_RESULT("Domain name %s NOT blocked, %s is allowed (exception)", domName, rule);
    else if (m < 0) ACTION_RESULT("Domain name %s NOT blocked, allowed (exception)", domName);
    else ACTION_RESULT("Domain name %s NOT in blocklist", domName);
    return;
  }

  if (doUpdate && m > 0) {
    if (viaParent) ACTION_RESULT("Domain name %s NOT added, already blocked by %s", domName, rule);
    else ACTION_RESULT("Domain name %s NOT added to blocklist as duplicate", domName);
    return;
  }
  if (doDelete && m <= 0) {
    ACTION_RESULT("Domain name %s NOT unblocked as not blocked", domName);
    return;
  }
  // a name the user unblocked before is blocked again without the typo check below;
  // otherwise resolve first (outside the lock, it is network I/O)
  if (doUpdate && !(m < 0 && !viaParent) && resolveDomain(domName) == IPAddress(0, 0, 0, 0)) {
    ACTION_RESULT("Domain name %s NOT added to blocklist as not resolved", domName);
    return;
  }

  bool done = false, reloading = false;
  blLock();
  if (blocklistReady && !downloading) {
    if (doUpdate) blockName(domName);
    else unblockName(domName);
    int8_t now = matchDomain(domName);
    done = doUpdate ? now > 0 : now <= 0;
  } else reloading = true;
  blUnlock();

  if (reloading) ACTION_RESULT("Blocklist reload in progress, try again shortly");
  else if (!done) ACTION_RESULT("Domain name %s NOT changed, blocklist storage is full", domName);
  else if (!updateCustomFile(domName, doDelete)) ACTION_RESULT("Domain name %s changed but NOT saved", domName);
  else if (doUpdate) ACTION_RESULT("Domain name %s IS added to blocklist", domName);
  else if (viaParent) ACTION_RESULT("Domain name %s IS unblocked (was blocked by %s)", domName, rule);
  else ACTION_RESULT("Domain name %s IS unblocked", domName);
}

static void extractBlocklist() {
  // extract domain names from downloaded blocklist file
  // besides hosts ("0.0.0.0 name") and adblock ("||name^") lines, also plain domain
  // lists ("name" or "*.name", e.g. Firebog, Hagezi wildcard) and adblock exceptions ("@@||name^").
  // Adblock rules with options other than $important (eg $badfilter, which cancels a rule), with
  // wildcards or with paths mean something else than "block this name" and are skipped.
  char* line = (char*)domainLine;
  line += strspn(line, " \t");
  line[strcspn(line, "\r")] = 0;
  char* name = NULL;
  bool except = false;

  if (strncmp(line, "127.0.0.1", 9) == 0 || strncmp(line, "0.0.0.0", 7) == 0) {
    name = line + strcspn(line, " \t");          // skip the address
    name += strspn(name, " \t");
    name[strcspn(name, " \t#")] = 0;             // first name only, no trailing comment
  } else {
    if (strncmp(line, "@@", 2) == 0) {
      except = true;
      line += 2;
    }
    if (strncmp(line, "||", 2) == 0) {
      name = line + 2;
      char* end = strchr(name, '^');
      if (!end) return;                          // no separator: path or pattern rule
      *end++ = 0;
      if (*end == '|') end++;
      end[strcspn(end, " \t")] = 0;
      if (*end && strcmp(end, "$important")) {
        if (except || strcmp(end, "$badfilter")) return;
        except = true;                           // $badfilter cancels "||name^": same as an exception
      }
    } else if (except) return;
    else {
      if (strncmp(line, "*.", 2) == 0) line += 2; // wildcard list format, same meaning here
      line[strcspn(line, " \t#")] = 0;
      name = line;                               // comments and headers fail validDomain()
    }
  }

  size_t domLen = formatDomain(name);
  if (domLen && name[domLen - 1] == '.') name[--domLen] = 0;
  if (!domLen || domLen + except >= maxDomLen || !validDomain(name)) return; // also drops localhost / local
  if (!strcmp(name, "localhost.localdomain")) return;    // hosts file header
  if (except) {
    *--name = '@';                               // room: name started after "@@||"
    domLen++;
  }
  parsedDomains++;
  appendDomain(name, domLen); // capacity is checked by the download loop
}

static bool loadCustomCAs() {
  if (g_caTried) return g_caLen > 0;   // cached verdict
  g_caTried = true;
  File f = STORAGE.open(CA_PEM_PATH, FILE_READ);
  if (!f) { LOG_INF("No %s - using IDF bundle", CA_PEM_PATH); return false; }
  size_t sz = f.size();
  if (sz == 0 || sz > CA_PEM_MAX) {    // reject empty / absurd sizes
    LOG_WRN("%s skipped (size %u)", CA_PEM_PATH, (unsigned)sz);
    f.close(); return false;
  }
  /* PSRAM first; SRAM only as tiny-file fallback */
  char* buf = (char*)ps_malloc(sz + 1);
  bool inPsram = true;
  if (!buf) { buf = (char*)malloc(sz + 1); inPsram = false; }
  if (!buf) { f.close(); return false; }
  size_t rd = f.readBytes(buf, sz);
  f.close();
  buf[rd] = 0;                          // setCACert expects C string
  g_caBuf = buf; g_caLen = rd;
  LOG_INF("CA store ready: %u bytes in %s", (unsigned)rd, inPsram ? "PSRAM" : "SRAM");
  return true;
}

static bool downloadOne(const char* url) {
  // download one blocklist file and append it to the list
  bool res = false;
  char host[64] = GITHUB_HOST;                  // reachability precheck against the URL's own host
  const char* h = strstr(url, "://");
  if (h) {
    h += 3;
    size_t hl = strcspn(h, "/:?");
    if (hl > 0 && hl < sizeof(host)) { memcpy(host, h, hl); host[hl] = 0; }
  }

  // try own obtained certificate first if available,
  // then try IDF Certificate Bundle
  // if both fail and user has allowed certificate checks to be skipped
  // then try connecting without certificate check (MITM risk)
  NetworkClientSecure wclient;
  if (loadCustomCAs()) {
    LOG_INF("Try own obtained certificate");
    res = remoteServerConnect(wclient, host, HTTPS_PORT, g_caBuf, BLOCKLIST);
  } 
  if (!res) {
    LOG_INF("Try IDF Certificate Bundle");
    res = remoteServerConnect(wclient, host, HTTPS_PORT, BLOCKLIST);
  }

  if (res) {
    res = false; // only true once HTTP download actually succeeds
    HTTPClient https;
    size_t downloadSize = 0;
    char progStr[24];
    parsedDomains = 0;

    if (https.begin(wclient, url)) {
      downloading = true;
      // follow redirects (a 301 body used to be parsed as an empty list), and HTTP/1.0
      // so the server sends plain content and closes, instead of chunked framing parsed as data
      https.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
      https.useHTTP10(true);
      LOG_INF("Downloading %s\n", url);
      int httpCode = https.GET();
      if (httpCode > 0) {
        uint32_t loadTime = millis();
        if (httpCode == HTTP_CODE_OK) {
          // file available for download
          // get length of content (is -1 when Server sends no Content-Length header)
          int left = https.getSize();
          if (left > 0) LOG_INF("File size: %s", fmtSize(left));
          else LOG_WRN("File size unknown");
          LOG_INF("%s memory available for download", fmtStorageSize);
          if (left > (int)storageSize) LOG_WRN("File is larger than memory, may get truncated");
          NetworkClient* stream = https.getStreamPtr(); // stream data to client
          uint32_t lastRead = millis();
          size_t lineCnt = 0;

          // Read in 4KB chunks instead of byte-by-byte readBytesUntil() TLS calls;
          // allocate temporarily in PSRAM/heap (with small stack fallback) to avoid permanent internal SRAM use.
          size_t rxBufSize = CHUNKSIZE;
          uint8_t* rxBuf = (uint8_t*)ps_malloc(rxBufSize);
          if (!rxBuf) rxBuf = (uint8_t*)malloc(rxBufSize);
          uint8_t fallbackBuf[256];
          bool freeRxBuf = (rxBuf != NULL);
          if (!rxBuf) {
            rxBuf = fallbackBuf;
            rxBufSize = sizeof(fallbackBuf);
          }

          size_t lineLen = 0;
          bool full = false;
          bool timedOut = false;
          size_t savedBlSize = blocklistSize;
          pendingItems = itemsLoaded; // append after the existing sorted prefix [0, itemsLoaded)

          // Returns false if storage / domain limit is still reached even after sorting out duplicates
          auto processLine = [&]() -> bool {
            domainLine[lineLen] = 0;
            lineLen = 0;
            extractBlocklist();
            if (pendingItems >= maxDomains || storageSize - blocklistSize < maxLineLen) {
              // deduplicate to make room; compact the name storage only when that is what ran out
              finalizeBlocklist(storageSize - blocklistSize < maxLineLen);
              savedBlSize = blocklistSize;
              // carry on only if that freed at least 1% of the limit and 64 KB, else
              // every few new names cost another full re-sort (seconds of unfiltered DNS each time)
              if (maxDomains - pendingItems < maxDomains / 100) {
                LOG_ALT("Blocklist truncated as domain limit reached %u", maxDomains);
                return false;
              }
              if (storageSize - blocklistSize < 64 * 1024) {
                LOG_ALT("Blocklist truncated, memory full");
                return false;
              }
            }
            if (++lineCnt % 1000 == 0) {
              // show progress, with the list number when extra lists are configured
              char numStr[8] = "";
              if (listTotal > 1) snprintf(numStr, sizeof(numStr), "%u/%u ", listNum, listTotal);
              if (left > 0) {
                float loadProg = (float)(downloadSize * 100.0 / (downloadSize + left));
                snprintf(progStr, sizeof(progStr), "%s%0.1f%%", numStr, loadProg);
              } else snprintf(progStr, sizeof(progStr), "%s%s", numStr, fmtSize(downloadSize)); // size unknown
              setProg(progStr);
            }
            return true;
          };

          while (!full && (https.connected() || stream->available()) && (left > 0 || left == -1)) {
            if (stopLoad) break;
            int avail = stream->available();
            if (avail > 0) {
              size_t toRead = (size_t)avail;
              if (toRead > rxBufSize) toRead = rxBufSize;
              if (left > 0 && toRead > (size_t)left) toRead = (size_t)left;
              int got = stream->read(rxBuf, toRead);
              if (got <= 0) continue;
              downloadSize += got;
              if (left > 0) left = (got >= left) ? 0 : left - got;
              for (int i = 0; i < got && !full; i++) {
                uint8_t c = rxBuf[i];
                if (c == '\n') full = !processLine();
                else if (lineLen < maxLineLen - 1) domainLine[lineLen++] = c; // overlong lines truncated cleanly
              }
              lastRead = millis();
            } else if (millis() - lastRead > timeoutVal) {
              // timed out on read
              if (left > 0) LOG_WRN("Timeout on download, %s unread", fmtSize(left));
              else LOG_WRN("Timeout on download after %s", fmtSize(downloadSize));
              timedOut = true;
              break;
            } else delay(1); // nothing buffered yet, don't busy-spin
          }
          if (freeRxBuf) free(rxBuf);

          // A cut-off download (eg Wi-Fi drop or timeout) must not count as success,
          // otherwise a partial list replaces the active list and overwrites the flash snapshot.
          // a user Stop and a "list" without entries (error / captive page) fail too
          if (!full && !stopLoad && lineLen) processLine(); // last line without trailing newline
          bool tooFew = !full && parsedDomains < MIN_LIST_DOMAINS;
          if (((left > 0 || timedOut || downloadSize == 0) && !full) || stopLoad || tooFew) {
            if (blocklistSize > savedBlSize) {
              memset(storage + savedBlSize, 0, blocklistSize - savedBlSize);
              blocklistSize = savedBlSize;
            }
            pendingItems = itemsLoaded;
            if (stopLoad) LOG_WRN("Download stopped by user");
            else if (left > 0) LOG_WRN("Download incomplete, %s missing - treated as failed", fmtSize(left));
            else if (timedOut || downloadSize == 0) LOG_WRN("Download incomplete (%s read) - treated as failed", fmtSize(downloadSize));
            else LOG_WRN("Only %lu domains found in %s - not a blocklist, treated as failed", (unsigned long)parsedDomains, fmtSize(downloadSize));
            res = false;
          } else {
            finalizeBlocklist();
            // memory is reserved once at boot and every name is checked against it, so
            // a list that does not fit is cut off at the limit (the rest of the file is not read)
            if (full && !truncatedList) truncatedList = listNum;
            LOG_INF("Download complete, processed %s in %lu secs", fmtSize(downloadSize), (unsigned long)((millis() - loadTime) / 1000));
            LOG_ALT("Loaded %lu blocked domains excluding %lu duplicates, using %s of %s",
                    (unsigned long)(itemsLoaded > 2 ? itemsLoaded - 2 : 0), (unsigned long)duplicates, fmtSize(blocklistSize), fmtStorageSize);
            if (allowEntries) LOG_INF("Of these, %lu are exceptions (@@ rules)", (unsigned long)allowEntries);
            res = true;
          }
        } else LOG_WRN("Unexpected result code %u %s", httpCode, https.errorToString(httpCode).c_str());
      } else LOG_ERR("Connection failed with error: %s", https.errorToString(httpCode).c_str());
    } else {
      char errBuf[100] = {0};
      wclient.lastError(errBuf, 100);
      LOG_ERR("Could not connect to %s, err: %s", url, errBuf);
    }
    https.end();
  } 

  remoteServerClose(wclient);
  return res;
}

static bool downloadBlockList() {
  // primary URL (must succeed) plus optional extra URLs (best effort), merged and deduplicated
  const char* urls[] = {fileURL, fileURL2, fileURL3};
  bool res = false;
  int extras = 0, extrasOk = 0;
  listTotal = 0;
  listNum = 0;
  truncatedList = 0;
  for (int i = 0; i < 3; i++) if (urls[i][0]) listTotal++;
  for (int i = 0; i < 3 && !stopLoad; i++) {
    if (!urls[i][0]) continue;
    if (truncatedList) {
      LOG_ALT("Blocklist limit reached, extra blocklist %s skipped", urls[i]);
      extras++;
      continue;
    }
    listNum++;
    bool ok = downloadOne(urls[i]);
    if (i == 0) {
      res = ok;
      if (!ok) break;                          // primary failed: caller keeps the previous list
    } else {
      extras++;
      if (ok) extrasOk++;
      else LOG_ALT("Extra blocklist %s failed to load, skipped", urls[i]);
    }
  }
  if (stopLoad) {
    // a stop is a failed load - the caller restores the previous list, nothing is saved
    LOG_ALT("Blocklist load stopped by user request");
    setProg("Stopped");
    return false;
  }
  if (res && extras) LOG_ALT("Blocklists loaded: primary + %d of %d extra, %lu domains in total",
                             extrasOk, extras, (unsigned long)(itemsLoaded > 2 ? itemsLoaded - 2 : 0));
  if (res && truncatedList) {
    char msg[32];
    if (listTotal > 1) snprintf(msg, sizeof(msg), "Limit reached, list %u cut off", truncatedList);
    else strlcpy(msg, "Limit reached, list cut off", sizeof(msg));
    setProg(msg);
  } else setProg(res ? (extrasOk < extras ? "Complete (extra failed)" : "Complete") : "Failed");
  return res;
}

static void loadCustom() {
  // process custom blocklist file entries
  File file;
  uint32_t customAdded = 0, customDeleted = 0;
  if (!STORAGE.exists(CUSTOM_FILE_PATH)) {
    // create file on first call
    file = STORAGE.open(CUSTOM_FILE_PATH, FILE_WRITE);
    if (file) file.close();
    else LOG_WRN("Failed to create file %s", CUSTOM_FILE_PATH);
  } else {
    // read in entries
    file = STORAGE.open(CUSTOM_FILE_PATH, FILE_READ);
    char domName[IN_FILE_NAME_LEN];
    while (file.available()) {
      bool doAdd = true;
      String customLineStr = file.readStringUntil('\n');
      customLineStr.trim();
      if (customLineStr.length()) {
        if (customLineStr.charAt(0) == '#') {
          doAdd = false;  // deletion
          strlcpy(domName, customLineStr.substring(1).c_str(), sizeof(domName));
        } else strlcpy(domName, customLineStr.c_str(), sizeof(domName)); // addition
        bool keyword = domName[0] == '~';
        const char* name = keyword ? domName + 1 : domName;
        if (keyword ? !validCustomKeyword(name) : !validDomain(name)) {
          LOG_WRN("Ignored invalid custom rule %s", domName);
          continue;
        }
        // same rules as the web page, so an unblock below a listed parent survives
        // a reload; replaying the whole file in order gives the user's last decision per name
        blLock();
        bool changed = keyword ? changeKeywordRule(name, !doAdd)
                               : doAdd ? blockName(name) : unblockName(name);
        if (changed && doAdd) customAdded++;
        else if (changed) customDeleted++;
        else LOG_VRB("Custom %s of %s already applied", doAdd ? "addition" : "deletion", domName);
        blUnlock();
      }
    }
    file.close();
  }
  LOG_ALT("Loaded %lu custom block rules, removed %lu rules", customAdded, customDeleted);
}

static void showBlockList(int maxItems = 0) {
  // for info
  if (!maxItems) maxItems = itemsLoaded;
  for (int i = 0; i < maxItems; i++) LOG_RAW("%d: %s\n", i, storage + ptrs[i]);
  LOG_RAW("Total %lu items\n", itemsLoaded);
}

/* incremental CRC32 (standard zlib CRC-32)
 * table driven ROM routine instead of bit by bit; it handles the ~ pre/post
 * conditioning itself and continues from a previous result, so stored snapshots stay valid */
static uint32_t crc32_begin() { return 0; }
static uint32_t crc32_upd(uint32_t c, const uint8_t* d, size_t n) { return esp_rom_crc32_le(c, d, n); }
static uint32_t crc32_end(uint32_t c) { return c; }

static inline void snapSplit(const char* prev, size_t prevLen, const char* cur, size_t cl, size_t& ml, size_t& sl) {
  // front coding: length of prefix shared with the previous name, and the rest
  ml = 0;
  while (ml < cl && ml < prevLen && ml < 255 && cur[ml] == prev[ml]) ml++;
  sl = cl - ml;
  if (sl > 255) { ml -= (sl - 255); sl = 255; }
}

/* Logs the reason, closes the snapshot file, and bails out.
   GCC/Clang string-concatenation with __VA_ARGS__ keeps printf formatting. */
#pragma pack(push, 1)
struct SnapHdr {
  uint32_t magic, items, blsize;
  uint32_t blockCnt, allowCnt, duplicates;
  uint32_t rawLen, compLen, crc;
  uint16_t ver;
};
#pragma pack(pop)

#define SNAP_FAIL(...)                                        \
  do {                                                        \
    LOG_WRN("Snapshot rejected: " __VA_ARGS__);               \
    f.close();                                                \
    return false;                                             \
  } while (0)

#define SNAP_PATH DATA_DIR "/blsnap.bin"
#define SNAP_MAGIC 0x314C4253   // "SBL1"
#define SNAP_VER   1

/* Persist the used portion of the arena, compressed. Called after every
 * successful download; LittleFS wear-leveling makes 1 write/day trivial. */
static void saveSnapshot() {
  if (itemsLoaded < 3 || blocklistSize < 4096) {
    LOG_WRN("Snap skip: tiny");
    return;
  }

  // pass 1 encodes without writing - exact sizes and CRC - so an unchanged list
  // (most days) is not rewritten: saves flash wear and the CPU stalls of a multi-MB flash write
  uint32_t packedBlSize = 0, encBytes = 0;
  uint32_t crc = crc32_begin();
  const char* prev = "";
  size_t prevLen = 0;
  for (uint32_t i = 0; i < itemsLoaded; i++) {
    if ((i & 0x1FFF) == 0) vTaskDelay(1);
    const char* cur = storage + ptrs[i];
    size_t maxCur = blocklistSize - ptrs[i];
    size_t cl = strnlen(cur, maxCur);            // BOUNDED strlen
    if (cl >= maxCur) {
      LOG_ERR("Snap: entry %u UNTERMINATED at offset %u", (unsigned)i, (unsigned)ptrs[i]);
      return;
    }
    size_t ml, sl;
    snapSplit(prev, prevLen, cur, cl, ml, sl);
    uint8_t lens[2] = { (uint8_t)ml, (uint8_t)sl };
    crc = crc32_upd(crc, lens, 2);
    if (sl) crc = crc32_upd(crc, (const uint8_t*)cur + ml, sl);
    encBytes += 2 + sl;
    packedBlSize += cl + 1;
    prev = cur;
    prevLen = cl;
  }
  uint32_t finalCrc = crc32_end(crc);

  File old = STORAGE.open(SNAP_PATH, FILE_READ);
  if (old) {
    SnapHdr oh;
    uint32_t oldCrc = 0;
    bool same = old.size() == sizeof(oh) + encBytes + sizeof(oldCrc)
             && old.read((uint8_t*)&oh, sizeof(oh)) == sizeof(oh)
             && oh.magic == SNAP_MAGIC && oh.ver == SNAP_VER && oh.items == itemsLoaded && oh.blsize == packedBlSize
             && old.seek(old.size() - sizeof(oldCrc))
             && old.read((uint8_t*)&oldCrc, sizeof(oldCrc)) == sizeof(oldCrc) && oldCrc == finalCrc;
    old.close();
    if (same) {
      LOG_INF("Snapshot unchanged (%u items), flash not rewritten", (unsigned)itemsLoaded);
      return;
    }
  }

  // LittleFS space check (exact size + margin; the old file is only removed after the new one is written)
  uint32_t needed = sizeof(SnapHdr) + encBytes + sizeof(uint32_t) + 4096;
  uint32_t freeFs = STORAGE.totalBytes() - STORAGE.usedBytes();
  if (freeFs < needed) {
    LOG_WRN("Snap skipped: flash free %uKB < needed ~%uKB",
            (unsigned)(freeFs / 1024), (unsigned)(needed / 1024));
    return;
  }

  SnapHdr h;
  memset(&h, 0, sizeof(h));
  h.magic = SNAP_MAGIC;
  h.ver = SNAP_VER;
  h.items = itemsLoaded;
  h.blsize = packedBlSize;
  h.blockCnt = blockCnt;
  h.allowCnt = allowCnt;
  h.duplicates = duplicates;

  char tmpPath[80];
  snprintf(tmpPath, sizeof(tmpPath), "%s.tmp", SNAP_PATH);

  File f = STORAGE.open(tmpPath, FILE_WRITE);
  if (!f) {
    LOG_ERR("Snap OPEN FAILED: %s", tmpPath);
    return;
  }
  bool ok = f.write((uint8_t*)&h, sizeof(h)) == sizeof(h);
  uint32_t t0 = millis();

  // pass 2: write. Buffered, and throttled: every flash erase/program disables the cache on BOTH
  // cores, so give dnsTask / lwIP / the ETH driver a window every 4 KB
  uint8_t buf[512];
  size_t bufIdx = 0, sinceYield = 0;
  auto flushBuffer = [&]() -> bool {
    if (bufIdx > 0) {
      if (f.write(buf, bufIdx) != bufIdx) return false;
      sinceYield += bufIdx;
      bufIdx = 0;
      if (sinceYield >= 4096) { sinceYield = 0; vTaskDelay(pdMS_TO_TICKS(10)); }
    }
    return true;
  };
  auto put = [&](const uint8_t* d, size_t n) -> bool {
    while (n) {
      if (bufIdx >= sizeof(buf) && !flushBuffer()) return false;
      size_t chunk = sizeof(buf) - bufIdx;
      if (chunk > n) chunk = n;
      memcpy(buf + bufIdx, d, chunk);
      bufIdx += chunk;
      d += chunk;
      n -= chunk;
    }
    return true;
  };

  prev = "";
  prevLen = 0;
  for (uint32_t i = 0; i < itemsLoaded && ok; i++) {
    const char* cur = storage + ptrs[i];
    size_t cl = strnlen(cur, blocklistSize - ptrs[i]); // verified in pass 1, list unchanged since (downloading)
    size_t ml, sl;
    snapSplit(prev, prevLen, cur, cl, ml, sl);
    uint8_t lens[2] = { (uint8_t)ml, (uint8_t)sl };
    ok = put(lens, 2) && (!sl || put((const uint8_t*)cur + ml, sl));
    prev = cur;
    prevLen = cl;
  }
  if (ok) ok = flushBuffer() && f.write((uint8_t*)&finalCrc, sizeof(finalCrc)) == sizeof(finalCrc);
  f.close();

  if (!ok) {
    LOG_ERR("Snap WRITE FAILED. Cleaning up temporary files.");
    STORAGE.remove(tmpPath);
    return;
  }

  STORAGE.remove(SNAP_PATH);
  if (!STORAGE.rename(tmpPath, SNAP_PATH)) {
    LOG_ERR("Snap RENAME FAILED from %s to %s", tmpPath, SNAP_PATH);
    STORAGE.remove(tmpPath);
    return;
  }

  LOG_INF("Snap SAVED: %u items, %uKB raw -> %uKB enc (%u%%) in %ums",
          (unsigned)itemsLoaded,
          (unsigned)(blocklistSize / 1024),
          (unsigned)((encBytes + sizeof(h)) / 1024),
          (unsigned)((encBytes + sizeof(h)) * 100 / (blocklistSize ? blocklistSize : 1)),
          (unsigned)(millis() - t0));
}

static void resetBlocklistStorage();

/* Restore arena from snapshot. No WiFi / no valid clock required.
 * The sorted pointer table is rebuilt by walking the NUL-separated
 * entries, then verified against the stored item count. */
static bool loadSnapshot() {
  File f = STORAGE.open(SNAP_PATH, FILE_READ);
  if (!f) {
    LOG_INF("No snapshot yet (%s)", SNAP_PATH);
    return false;
  }
  time_t snapTime = f.getLastWrite(); // age of the saved list (0 / 1970 if unknown)

  SnapHdr h;
  if (f.read((uint8_t*)&h, sizeof(h)) != sizeof(h)) {
    f.close();
    SNAP_FAIL("header read");
  }
  if (h.magic != SNAP_MAGIC) {
    f.close();
    SNAP_FAIL("bad magic");
  }
  if (h.ver   != SNAP_VER) {
    f.close();
    SNAP_FAIL("version %u", h.ver);
  }
  if (h.items < 2 || h.items > maxDomains) {
    f.close();
    SNAP_FAIL("item count %lu", (unsigned long)h.items);
  }
  if (h.blsize == 0 || h.blsize > storageSize) {
    f.close();
    SNAP_FAIL("arena %luKB exceeds storage %luKB",
              (unsigned long)(h.blsize / 1024), (unsigned long)(storageSize / 1024));
  }

  blLock();
  blocklistReady = false;
  lastBlockedDomain[0] = 0;
  itemsLoaded = 0; // web UI checks search [0, itemsLoaded) while the table is rebuilt
  pendingItems = 0;
  allowEntries = 0;
  blUnlock();

  memset(ptrs, 0, (maxDomains + 2) * sizeof(uint32_t));
  uint32_t crc = crc32_begin();
  uint32_t pos = 0, idx = 0, enc = 0;
  uint32_t prevPtr = 0;
  bool havePrev = false, ok = true;

  // Stream reader buffer to maximize SPI Flash throughput on ESP32-S3
  uint8_t buf[512];
  size_t bufIdx = 0;
  size_t bufLen = 0;

  auto fillBuffer = [&]() -> bool {
    if (bufIdx >= bufLen) {
      int readBytes = f.read(buf, sizeof(buf));
      if (readBytes <= 0) return false;
      bufLen = readBytes;
      bufIdx = 0;
    }
    return true;
  };

  auto readBufferedBytes = [&](uint8_t* dest, size_t count) -> bool {
    size_t copied = 0;
    while (copied < count) {
      if (!fillBuffer()) return false;
      size_t chunk = bufLen - bufIdx;
      if (chunk > (count - copied)) chunk = count - copied;
      memcpy(dest + copied, buf + bufIdx, chunk);
      bufIdx += chunk;
      copied += chunk;
    }
    return true;
  };

  while (idx < h.items && ok) {
    // Keep Watchdog active during execution bursts
    if ((idx & 0x7FF) == 0) {
      vTaskDelay(pdMS_TO_TICKS(1));
    }

    uint8_t lens[2];
    if (!readBufferedBytes(lens, 2)) { ok = false; break; }
    crc = crc32_upd(crc, lens, 2); 
    enc += 2;
    size_t ml = lens[0], sl = lens[1];

    ptrs[idx] = pos;
    // bounds check for every entry (was only when sl > 0, so prefix-only entries of a
    // corrupt file could write past the arena before the CRC check at the end)
    if (pos + ml + sl + 1 > h.blsize) { ok = false; break; }
    if (ml) {                                   // shared prefix from neighbour
      if (!havePrev || ml > strlen(storage + prevPtr)) { ok = false; break; }
      memcpy(storage + pos, storage + prevPtr, ml);
    }
    if (sl) {
      if (!readBufferedBytes((uint8_t*)storage + pos + ml, sl)) { ok = false; break; }
      crc = crc32_upd(crc, (const uint8_t*)storage + pos + ml, sl);
    }
    storage[pos + ml + sl] = 0;
    enc += sl;
    prevPtr = pos; 
    havePrev = true;
    pos += ml + sl + 1;
    idx++;
  }
  
  uint32_t computedCrc = crc32_end(crc);
  uint32_t fileCrc = 0;
  
  // Extract trailing 4-byte checksum using the active optimization buffer stream
  if (ok) {
    if (!readBufferedBytes((uint8_t*)&fileCrc, sizeof(fileCrc))) {
      ok = false;
    }
  }
  f.close();

  if (!ok || idx != h.items || pos != h.blsize || computedCrc != fileCrc) {
    LOG_WRN("Snapshot invalid (%s)",
            computedCrc != fileCrc ? "CRC" : idx != h.items ? "count" : "bounds");
    resetBlocklistStorage();
    return false;
  }
  
  blLock();
  ptrs[idx] = pos;                              // trailing sentinel
  blocklistSize = h.blsize;
  itemsLoaded = h.items;
  pendingItems = itemsLoaded;
  countExceptions();
  // query counters are not restored - they jumped back to the snapshot's values
  duplicates = h.duplicates;
  lastLoadMs = millis();
  lastLoadEpoch = snapTime;
  startupFailure[0] = 0;
  lastBlockedDomain[0] = 0;
  blocklistReady = true;
  blUnlock();
  
  LOG_ALT("Restored %lu domains (%s) from snapshot", (unsigned long)(itemsLoaded - 2), fmtSize(blocklistSize));
  return true;
}

/* Reset storage to the primed ("!" + "#") state so a retry never inherits
 * partial data from an interrupted download (dedupe counts, truncation). */
static void resetBlocklistStorage() {
  blLock();
  blocklistReady = false;
  lastBlockedDomain[0] = 0;
  itemsLoaded = 0;
  pendingItems = 0;
  allowEntries = 0;
  blUnlock();
  // the ~7 MB clear runs outside the lock (it stalled every DNS query ~0.1 s);
  // lookups skip the list while it is not ready
  memset(ptrs, 0, (maxDomains + 2) * sizeof(uint32_t));
  memset(storage, 0, storageSize);  // ← FULL WIPE (was: maxDomLen + 8)
  blLock();
  // prime domain storage for binary search to prevent pointer 0 being returned
  memcpy(storage, "!", 1); // always first so ptrs[0] = 0
  blocklistSize = 2;
  itemsLoaded = 1;
  duplicates = 0; // don't carry a restored snapshot's duplicate count into a fresh rebuild
  addDomain(0, "#", 1);
  blocklistReady = true;
  blUnlock();
}

static bool loadBlockList(const char* reason) {
  // runs only from doAppPing() (statusCheckTask); DNS keeps answering throughout,
  // from the previous list until the rebuild starts, then unfiltered for the download + sort
  if (downloading) {
    LOG_WRN("Ignore request as download in progress");
    return false;
  }
  if (!storage || !ptrs) return false;
  if (!fileURL[0]) {
    LOG_ALT("Enter blocklist URL on web page ...");
    downloadPending = false;
    return false;
  }
  if (!timeSynchronized && useSecure) {
    LOG_WRN("%s load postponed until the clock is set (needed to check certificates)", reason);
    downloadPending = true;
    return false;
  }
  downloading = true;
  stopLoad = false;      // a Stop pressed earlier no longer cancels this load
  remoteServerReset();   // TLS failure counter was never reset, 5 failures blocked all loads
  duplicates = 0;
  setProg("0.0%");
  LOG_INF("%s load of latest blocklist", reason);

  /* REPLACE semantics: a successful full download rebuilds the list from scratch
   * Rollback safety: the previous generation lives in the flash snapshot.
   * Without a snapshot (very first ever run or not enabled), fall back to merge-mode */
  bool canReplace = useSnap && STORAGE.exists(SNAP_PATH);
  setLamp(DevStatus::DOWNLOAD); //Change Status LED
  if (canReplace && itemsLoaded > 2) resetBlocklistStorage(); // fresh build, not merge
  bool res = downloadBlockList();
  if (res) {
    setLamp(DevStatus::READY); //Change Status LED
    lastLoadMs = millis();
    lastLoadEpoch = getEpoch();
    startupFailure[0] = 0;
    downloadPending = false;
    if (useSnap) saveSnapshot(); // new generation persisted (skipped if unchanged)
  } else {
    if (canReplace) {
      /* rebuild failed - reinstate previous generation from flash */
      resetBlocklistStorage();
      if (useSnap) loadSnapshot();
    } else if (itemsLoaded <= 2) resetBlocklistStorage();
    setLamp(DevStatus::OFFLINE); //Change Status LED
    if (itemsLoaded <= 2) {
      if (netMode == 0 && !ST_SSID[0])
        LOG_ALT("First-time setup: set router SSID/Password in Network Settings");
      else {
        snprintf(startupFailure, SF_LEN, STARTUP_FAIL "Blocklist URL %s failed to load", fileURL);
        setLamp(DevStatus::FAILURE); //Change Status LED
        LOG_WRN("%s", startupFailure);
      }
    } else LOG_WRN("%s load failed - serving previous %lu-domain list", reason, (unsigned long)(itemsLoaded - 2));
    if (!stopLoad) {
      // retry - soon while nothing is blocked, hourly while the old list serves
      uint32_t mins = itemsLoaded > 2 ? 60 : 10;
      downloadPending = true;
      retryAtMs = millis() + mins * 60 * 1000;
      LOG_INF("Blocklist download retry in %lu min", (unsigned long)mins);
      setProg(itemsLoaded > 2 ? "Failed, using saved list" : "Failed");
    }
  }
  loadCustom();  // apply user provided rules either way
  downloading = false;
  return res;
}

bool appSetup() {
  if (!blMutex) blMutex = xSemaphoreCreateMutex();
  useConfiguredDns();
#if USE_EMBEDDED
  // pages are compiled in; old downloaded copies in /data would only cause confusion
  for (const char* f : {INDEX_PAGE_PATH, COMMON_JS_PATH}) {
    if (STORAGE.exists(f)) {
      STORAGE.remove(f);
      LOG_INF("Removed %s, web pages are built into the firmware", f);
    }
  }
#endif
  ptrs = (uint32_t*)ps_calloc((maxDomains + 2), sizeof(uint32_t)); // for sorted pointers
  dnsCacheInit(); // DNS cache + pending table in PSRAM before blocklist takes the rest
  size_t largest = heap_caps_get_largest_free_block(MALLOC_CAP_SPIRAM);
  storageSize = largest > minMemory ? largest - minMemory : 0;
  if (!ptrs || storageSize < ONEMEG * 2) {
    snprintf(startupFailure, SF_LEN, STARTUP_FAIL "Insufficient PSRAM - reduce maxDomains from %uk", maxDomains/1000);
    LOG_ERR("%s", startupFailure);
    prepDNS(); // still forward DNS (unfiltered) rather than leave the LAN without DNS
    appSetupDone = true;
    return false;
  }
  strcpy(fmtStorageSize, fmtSize(storageSize));
  storage = (char*)ps_malloc(storageSize); // zeroed by resetBlocklistStorage()
  if (!storage) {
    snprintf(startupFailure, SF_LEN, STARTUP_FAIL "Failed to allocate %s domain storage", fmtStorageSize);
    LOG_ERR("%s", startupFailure);
    prepDNS();
    appSetupDone = true;
    return false;
  }
  // ~28 bytes consumed per domain incl. pointer
  LOG_INF("Blocklist capacity: %s storage, approx %lu domains, limit %u",
          fmtStorageSize, (uint32_t)(storageSize / 28), maxDomains);
  resetBlocklistStorage();
  updateConfigVect("blockCnt", "0");
  updateConfigVect("allowCnt", "0");
  updateConfigVect("pauseLeft", "Off"); // a reboot always resumes blocking
  if (netMode == 0 && !ST_SSID[0]) setLamp(DevStatus::AP_MODE);   // setup-needed state ASAP
  // DNS first. It forwards (unfiltered) from here on; the saved list is restored
  // in ~1 s and the download happens later from doAppPing(), never before DNS is up.
  prepDNS();
  bool restored = useSnap && loadSnapshot();
  if (restored) {
    setProg("From Flash");
    loadCustom();
    setLamp(DevStatus::READY);
  } else if (!fileURL[0]) LOG_ALT("Enter blocklist URL on web page ...");
  downloadPending = !restored;
  if (netMode == 0 && !ST_SSID[0]) setLamp(DevStatus::AP_MODE); //Change Status LED
  appSetupDone = true;
  runStatusCheck(); // start the download now if network and clock allow
  return true;
}

/************************ webServer callbacks *************************/

bool updateAppStatus(const char* variable, const char* value, bool fromUser) {
  // update vars from configs and browser input
  bool res = true;
  int intVal = atoi(value);
  if (!strcmp(variable, "custom")) {
    // update config for latest stats to return on next main page call
    char cntStr[20];
    sprintf(cntStr, "%lu", blockCnt);
    updateConfigVect("blockCnt", cntStr);
    sprintf(cntStr, "%lu", allowCnt);
    updateConfigVect("allowCnt", cntStr);
    // uptime for the statistics card, and the device-wide verbose logging state so
    // every open browser shows the switch as it really is (both display only, config group 2)
    formatElapsedTime(cntStr, millis());
    updateConfigVect("upTime", cntStr);
    updateConfigVect("verbose", dbgVerbose ? "1" : "0");
    // one-line status for the main page
    char st[100], when[32] = "";
    unsigned long doms = itemsLoaded > 2 + allowEntries ? itemsLoaded - 2 - allowEntries : 0; // without exceptions
    if (lastLoadEpoch > 1600000000) strftime(when, sizeof(when), " · updated %d-%m %H:%M", localtime(&lastLoadEpoch));
    if (downloading) snprintf(st, sizeof(st), "Updating blocklist %s", progText);
    else if (!adBlockOn) snprintf(st, sizeof(st), "OFF · %lu domains%s", doms, when);
    else if (blockingPaused()) {
      time_t until = getEpoch() + (time_t)((pauseUntilMs - millis()) / 1000);
      char untilStr[16];
      strftime(untilStr, sizeof(untilStr), "%H:%M", localtime(&until));
      snprintf(st, sizeof(st), "PAUSED until %s · %lu domains%s", untilStr, doms, when);
    }
    else if (!doms) snprintf(st, sizeof(st), "No blocklist loaded%s", downloadPending ? ", download pending" : "");
    else snprintf(st, sizeof(st), "Blocking · %lu domains%s", doms, when);
    updateConfigVect("blStatus", st);
  }
  else if (!strcmp(variable, "fileURLc")) strncpy(fileURL, value, IN_FILE_NAME_LEN - 1);
  else if (!strcmp(variable, "fileURL2")) strlcpy(fileURL2, value, sizeof(fileURL2));
  else if (!strcmp(variable, "fileURL3")) strlcpy(fileURL3, value, sizeof(fileURL3));
  else if (!strcmp(variable, "maxDomains")) {
    // the pointer table is sized once at boot - a live change overflowed it
    size_t v = (size_t)constrain(intVal, 10, 1000) * 1000;
    if (!ptrs) maxDomains = v;
    else if (v != maxDomains) LOG_ALT("Max domains change applies after a restart");
  }
  else if (!strcmp(variable, "minMemory")) minMemory = intVal * 1024;
  else if (!strcmp(variable, "maxDomLen")) maxDomLen = intVal;
  else if (!strcmp(variable, "showBL")) showBlockList(intVal); // not on web page
  else if (!strcmp(variable, "useSnap")) useSnap = (bool)intVal;
  else if (!strcmp(variable, "rebindOn")) rebindProtect = (bool)intVal;
  else if (!strcmp(variable, "rebindOk")) strlcpy(rebindAllow, value, sizeof(rebindAllow));
  else if (fromUser && !strcmp(variable, "xStop")) {
    if (!downloading) ACTION_RESULT("No blocklist download in progress");
    else {
      stopLoad = true;
      ACTION_RESULT("Blocklist load being stopped");
    }
  }
  // add user supplied domain name to blocklist unless a duplicate or invalid
  else if (fromUser && !strcmp(variable, "uLoad")) checkDomain(value, true, false);
  // delete user supplied domain name from blocklist if present
  else if (fromUser && !strcmp(variable, "vLoad")) checkDomain(value, false, true);
  // check if user supplied domain name in blocklist
  else if (fromUser && !strcmp(variable, "wLoad")) checkDomain(value, false, false);
  else if (fromUser && !strcmp(variable, "zLoad")) {
    // reload in place in statusCheckTask - no restart, DNS keeps working
    if (value[0] && strcmp(value, fileURL) != 0) {
      if (strncmp(value, "https://", 8)) {
        ACTION_RESULT("Blocklist URL must start with https://");
        return res;
      }
      /* genuinely new source: persist */
      strlcpy(fileURL, value, sizeof(fileURL));
      updateConfigVect("fileURLc", value);
      updateStatus("save", "0");
    }
    if (downloading) ACTION_RESULT("Blocklist download already in progress");
    else {
      reloadRequested = true;
      runStatusCheck();
      ACTION_RESULT("Reloading blocklist, DNS keeps working");
    }
  }
  else if (fromUser && !strcmp(variable, "zzCustom")) {
    STORAGE.remove(CUSTOM_FILE_PATH);
    ACTION_RESULT("Deleted custom blocklist file");
  }
  else if (fromUser && !strcmp(variable, "pauseMin")) {
    // pause blocking for N minutes (0 = resume now); not persisted, a reboot resumes
    if (intVal > 0 && intVal <= 24 * 60) {
      pauseUntilMs = millis() + (uint32_t)intVal * 60000;
      pauseOn = true;
      pauseShown = true;
      time_t until = getEpoch() + intVal * 60;
      char untilStr[40];
      strftime(untilStr, sizeof(untilStr), "Paused until %H:%M", localtime(&until));
      updateConfigVect("pauseLeft", untilStr);
      ACTION_RESULT("Ad blocking paused for %d min", intVal);
    } else {
      pauseOn = false;
      pauseShown = false;
      updateConfigVect("pauseLeft", "Off");
      ACTION_RESULT("Ad blocking resumed");
    }
  }
  else if (!strcmp(variable, "zzzAdblockOn")) {
    bool was = adBlockOn;
    adBlockOn = (bool)intVal;
    if (fromUser && was != adBlockOn) {
      // persist at once, it was lost on the next restart unless something else saved
      updateConfigVect(variable, value);
      updateStatus("save", "0");
    }
    if (adBlockOn) LOG_ALT("Ad blocking enabled");
    else LOG_WRN("Ad blocking disabled");
  }
  else if (!strcmp(variable, "lampPin")) lampPin = intVal;
  else if (!strcmp(variable, "lampActiveHi")) lampActiveHi = (bool)intVal;
  else if (!strcmp(variable, "lampType")) lampType = intVal;
  else if (!strcmp(variable, "lampLevel")) lampLevel = intVal;
  return res;
}

void appSpecificWsBinHandler(uint8_t* wsMsg, size_t wsMsgLen) {
  LOG_ERR("Unexpected websocket binary frame");
}

void appSpecificWsHandler(const char* wsMsg) {
  // message from web socket
  int wsLen = strlen(wsMsg) - 1;
  switch ((char)wsMsg[0]) {
    case 'X':
    break;
    case 'H':
      // keepalive heartbeat, return status
    break;
    case 'S':
      // status request
      buildJsonString(wsLen); // required config number
      LOG_RAW("%s\n", jsonBuff);
    break;
    case 'U':
      // update or control request
      memcpy(jsonBuff, wsMsg + 1, wsLen); // remove 'U'
      parseJson(wsLen);
    break;
    case 'K':
      // kill websocket connection
      killSocket();
    break;
    default:
      LOG_WRN("unknown command %c", (char)wsMsg[0]);
    break;
  }
}

char* buildAppJsonString(bool filter) {
  // build app specific part of json string
  char* p = jsonBuff + 1;
  return p;
}

/************** web request checks and built-in pages (called from webServer.cpp) **************/

static bool getHdr(httpd_req_t* req, const char* field, char* buf, size_t bufLen, bool* tooLong = NULL) {
  size_t len = httpd_req_get_hdr_value_len(req, field);
  if (tooLong) *tooLong = (len >= bufLen);
  if (!len || len >= bufLen) return false;
  return httpd_req_get_hdr_value_str(req, field, buf, bufLen) == ESP_OK;
}

static bool isLocalHostName(const char* host) {
  // allow IP literals, single-label names and private-use suffixes, reject public domains
  if (!host[0] || host[0] == '[') return true;
  bool numeric = true, hasDot = false;
  for (const char* p = host; *p; p++) {
    if (*p == '.') hasDot = true;
    else if (!isdigit((unsigned char)*p)) numeric = false;
  }
  if (numeric || !hasDot) return true;
  static const char* suffixes[] = {".local", ".lan", ".home", ".home.arpa", ".internal", ".localdomain", ".fritz.box"};
  size_t n = strlen(host);
  for (const char* s : suffixes) {
    size_t sl = strlen(s);
    if (n > sl && !strcasecmp(host + n - sl, s)) return true;
  }
  return false;
}

static void clientAddr(httpd_req_t* req, char* out, size_t outLen) {
  // client IP for log lines (httpd listens on IPv6, so IPv4 arrives IPv4-mapped)
  struct sockaddr_storage sa;
  socklen_t saLen = sizeof(sa);
  strlcpy(out, "?", outLen);
  if (getpeername(httpd_req_to_sockfd(req), (struct sockaddr*)&sa, &saLen)) return;
  if (sa.ss_family == AF_INET) inet_ntop(AF_INET, &((struct sockaddr_in*)&sa)->sin_addr, out, outLen);
  else if (sa.ss_family == AF_INET6) {
    const uint8_t* b = (const uint8_t*)&((struct sockaddr_in6*)&sa)->sin6_addr;
    static const uint8_t mapped[12] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff};
    inet_ntop(memcmp(b, mapped, 12) ? AF_INET6 : AF_INET, memcmp(b, mapped, 12) ? b : b + 12, out, outLen);
  }
}

static bool rejectRequest(httpd_req_t* req, const char* why) {
  // name the sender (IP, and the device part of its User-Agent, e.g. "Windows NT 10.0; Win64; x64"
  // or "curl/8.9.0") so the source can be found. Log lines hold 128 chars: URL last.
  char ip[46], ua[160] = "", dev[40];
  clientAddr(req, ip, sizeof(ip));
  esp_err_t uaRes = httpd_req_get_hdr_value_str(req, "User-Agent", ua, sizeof(ua));
  if (uaRes != ESP_OK && uaRes != ESP_ERR_HTTPD_RESULT_TRUNC) ua[0] = 0;
  const char* open = strchr(ua, '(');
  if (open) {
    size_t n = strcspn(open + 1, ")");
    snprintf(dev, sizeof(dev), "%.*s", (int)n, open + 1);
  } else snprintf(dev, sizeof(dev), "%s", ua[0] ? ua : "no User-Agent");
  LOG_WRN("Blocked %s from %s [%s], %s: %s", HTTP_METHOD_STRING(req->method), ip, dev, why, req->uri);
  httpd_resp_set_status(req, "403 Forbidden");
  httpd_resp_sendstr(req, "Request blocked");
  return false;
}

static bool passiveGet(httpd_req_t* req) {
  // page loads and the event stream: no side effects, readable only by same-origin pages
  return req->method == HTTP_GET && (!strcmp(req->uri, "/") || !strncmp(req->uri, "/web?", 5)
         || !strcmp(req->uri, "/sse") || !strcmp(req->uri, "/sustain"));
}

bool appSpecificRequestCheck(httpd_req_t* req) {
  // reject cross-site requests (CSRF, drive-by OTA upload) and DNS-rebinding Host names.
  // Requests without browser headers (curl, scripts) only need the X-AdBlocker header.
  char hostPort[80] = "", host[80], buf[96];
  bool tooLong = false;
  getHdr(req, "Host", hostPort, sizeof(hostPort), &tooLong);
  if (tooLong) return rejectRequest(req, "Host header too long");
  strcpy(host, hostPort);
  if (host[0] != '[') { char* c = strchr(host, ':'); if (c) *c = 0; }
  if (!isLocalHostName(host)) return rejectRequest(req, "non-local Host (DNS rebinding?)");

  // Browsers send Sec-Fetch-* only to https/localhost and no Origin on GET, so on http://<ip> any
  // website could change settings with <img src="/control?...">. Every request with side effects
  // must carry a custom header, which a cross-site page cannot add without a CORS preflight, and
  // a cross-site request is refused below by its Origin. The pages add it; for curl use
  // -H "X-AdBlocker: 1". Exception: while the device is not connected to a network it can only be
  // reached over its own hotspot, where the generic setup page (setupAssist.cpp) sends no header.
  if (!passiveGet(req) && netIsConnected() && !httpd_req_get_hdr_value_len(req, "X-AdBlocker"))
    return rejectRequest(req, "missing X-AdBlocker header");

  if (getHdr(req, "Sec-Fetch-Site", buf, sizeof(buf))) {
    if (!strcmp(buf, "cross-site")) {
      // only allow plain page navigation from another site (e.g. a link), never actions
      char mode[16] = "";
      getHdr(req, "Sec-Fetch-Mode", mode, sizeof(mode));
      bool pageNav = req->method == HTTP_GET && !strcmp(mode, "navigate") && (!strcmp(req->uri, "/") || !strncmp(req->uri, "/web?", 5));
      if (!pageNav) return rejectRequest(req, "cross-site");
    }
  } else if (getHdr(req, "Origin", buf, sizeof(buf), &tooLong) || tooLong) {
    // older browsers without Fetch Metadata: Origin must match Host
    const char* o = tooLong ? NULL : strstr(buf, "://");
    if (!o || strcasecmp(o + 3, hostPort)) return rejectRequest(req, "foreign Origin");
  }
  return true;
}

static void setPageSecurityHeaders(httpd_req_t* req) {
  // no framing (clickjacking) and no script / connections to other origins, so even injected
  // markup cannot load attacker code or fetch a firmware image
  httpd_resp_set_hdr(req, "X-Frame-Options", "DENY");
  httpd_resp_set_hdr(req, "Content-Security-Policy",
    "default-src 'self'; script-src 'self' 'unsafe-inline'; style-src 'self' 'unsafe-inline'; "
    "img-src 'self' data:; connect-src 'self'; frame-ancestors 'none'");
}

#if USE_EMBEDDED
esp_err_t appSpecificPageHandler(httpd_req_t* req, const char* name) {
  // AdBlocker.htm and common.js can be compiled into the firmware (webPages.h, generated
  // by extras/embed_web.py), so the pages always match the firmware. ESP_FAIL: not a built-in page.
  const char* base = strrchr(name, '/');
  base = base ? base + 1 : name;
  const EmbeddedPage* pg = NULL;
  for (const EmbeddedPage& p : embeddedPages) if (!strcmp(p.name, base)) pg = &p;
  if (!pg) return ESP_FAIL;
  char inTag[24];
  if (httpd_req_get_hdr_value_str(req, "If-None-Match", inTag, sizeof(inTag)) == ESP_OK && !strcmp(inTag, pg->etag)) {
    httpd_resp_set_status(req, "304 Not Modified");
    httpd_resp_send(req, NULL, 0);
    return ESP_OK;
  }
  httpd_resp_set_type(req, pg->mime);
  httpd_resp_set_hdr(req, "Content-Encoding", "gzip");
  httpd_resp_set_hdr(req, "Cache-Control", "no-cache");
  httpd_resp_set_hdr(req, "ETag", pg->etag);
  httpd_resp_set_hdr(req, "X-Content-Type-Options", "nosniff");
  if (!strcmp(pg->mime, "text/html")) setPageSecurityHeaders(req);
  httpd_resp_send(req, (const char*)pg->data, pg->len);
  return ESP_OK;
}
#endif

/************** the device's own DNS lookups **************/

static void useConfiguredDns() {
  // the device's own lookups (blocklist download, NTP, OTA checks) use ST_ns1/ST_ns2,
  // never the DHCP-provided DNS. When the router hands out this AdBlocker as DNS server, the device
  // would otherwise ask itself at boot before its DNS server is running, and the blocklist fails to
  // load. Applied on every new IP and on every ping (DHCP lease renewals overwrite the servers).
  esp_netif_t* nif = netMode > 0 ? ETH.netif() : WiFi.STA.netif();
  if (!nif) return;
  const char* servers[] = {ST_ns1, ST_ns2};
  const esp_netif_dns_type_t types[] = {ESP_NETIF_DNS_MAIN, ESP_NETIF_DNS_BACKUP};
  for (int i = 0; i < 2; i++) {
    IPAddress ip;
    if (!servers[i][0] || !ip.fromString(servers[i])) continue;
    esp_netif_dns_info_t dns = {};
    dns.ip.type = ESP_IPADDR_TYPE_V4;
    dns.ip.u_addr.ip4.addr = (uint32_t)ip;
    esp_netif_set_dns_info(nif, types[i], &dns);
  }
}

void appNetworkEvents() {
  // called from setup() before startNetwork(): configured DNS servers from the first IP on
  Network.onEvent([](arduino_event_id_t event) { useConfiguredDns(); }, ARDUINO_EVENT_WIFI_STA_GOT_IP);
  Network.onEvent([](arduino_event_id_t event) { useConfiguredDns(); }, ARDUINO_EVENT_ETH_GOT_IP);
}

esp_err_t appSpecificWebHandler(httpd_req_t *req, const char* variable, const char* value) {
  if (!strcmp(variable, "recent")) {
    // recently blocked names, newest first, "hh:mm:ss AM/PM name" per line
    char out[RECENT_MAX * 76 + 1];
    size_t n = 0;
    out[0] = 0;
    blLock();
    for (int i = 0; i < RECENT_MAX && n < sizeof(out) - 1; i++) {
      int k = (recentHead + RECENT_MAX - 1 - i) % RECENT_MAX;
      if (!recentName[k][0]) break;
      struct tm tmv;
      localtime_r(&recentTime[k], &tmv);
      char timeText[16];
      strftime(timeText, sizeof(timeText), "%H:%M:%S", &tmv);
      int w = snprintf(out + n, sizeof(out) - n, "%s %s\n", timeText, recentName[k]);
      if (w < 0) break;
      n = std::min(n + (size_t)w, sizeof(out) - 1);
    }
    blUnlock();
    httpd_resp_set_type(req, "text/plain");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_send(req, out, n);
    return ESP_OK;
  }
  if (!strcmp(variable, "clients")) {
    DnsClientStat snapshot[DNS_CLIENT_SLOTS];
    uint32_t ages[DNS_CLIENT_SLOTS];
    size_t count = 0;
    const uint32_t now = millis();
    portENTER_CRITICAL(&dnsClientMux);
    for (const DnsClientStat& client : dnsClients) {
      const uint32_t age = now - client.lastSeenMs;
      if (client.queries && age < DNS_CLIENT_WINDOW_MS) {
        snapshot[count] = client;
        ages[count++] = age;
      }
    }
    portEXIT_CRITICAL(&dnsClientMux);
    for (size_t i = 0; i < count; i++) {
      for (size_t j = i + 1; j < count; j++) {
        if (ages[j] < ages[i]) {
          const uint32_t age = ages[i];
          ages[i] = ages[j];
          ages[j] = age;
          const DnsClientStat client = snapshot[i];
          snapshot[i] = snapshot[j];
          snapshot[j] = client;
        }
      }
    }
    char out[2048];
    size_t used = 0;
    int written = snprintf(out, sizeof(out), "{\"clients\":[");
    if (written < 0 || (size_t)written >= sizeof(out)) {
      httpd_resp_set_status(req, "500 Internal Server Error");
      httpd_resp_set_type(req, "text/plain");
      httpd_resp_sendstr(req, "Unable to build DNS client status");
      return ESP_OK;
    }
    used = (size_t)written;
    for (size_t i = 0; i < count; i++) {
      ip4_addr_t addr;
      addr.addr = snapshot[i].ip;
      char ip[16];
      if (!ip4addr_ntoa_r(&addr, ip, sizeof(ip))) {
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "text/plain");
        httpd_resp_sendstr(req, "Unable to format DNS client address");
        return ESP_OK;
      }
      written = snprintf(out + used, sizeof(out) - used,
                         "%s{\"ip\":\"%s\",\"queries\":%lu,\"blocked\":%lu,\"seenSeconds\":%lu}",
                         i ? "," : "", ip, (unsigned long)snapshot[i].queries,
                         (unsigned long)snapshot[i].blocked, (unsigned long)(ages[i] / 1000));
      if (written < 0 || (size_t)written >= sizeof(out) - used) {
        LOG_ERR("DNS client status response exceeded buffer");
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "text/plain");
        httpd_resp_sendstr(req, "DNS client status response exceeded buffer");
        return ESP_OK;
      }
      used += (size_t)written;
    }
    written = snprintf(out + used, sizeof(out) - used, "]}");
    if (written < 0 || (size_t)written >= sizeof(out) - used) {
      httpd_resp_set_status(req, "500 Internal Server Error");
      httpd_resp_set_type(req, "text/plain");
      httpd_resp_sendstr(req, "Unable to finish DNS client status");
      return ESP_OK;
    }
    used += (size_t)written;
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_hdr(req, "X-Content-Type-Options", "nosniff");
    httpd_resp_send(req, out, used);
    return ESP_OK;
  }
  if (!strcmp(variable, "action")) return ESP_FAIL; // from /update (reply already sent), not used
  // apply /control settings here, so the reply can carry the result of an action
  // (Check / Block / Unblock / Reload / Stop ...) that the page shows next to its button
  lastActionResult[0] = 0;
  updateStatus(variable, value);
  httpd_resp_set_type(req, "text/plain");
  httpd_resp_sendstr(req, lastActionResult[0] ? lastActionResult : NULL);
  lastActionResult[0] = 0;
  return ESP_OK;
}

esp_err_t appSpecificSustainHandler(httpd_req_t* req) {
  return ESP_OK;
}

void externalAlert(const char* subject, const char* message) {
  LOG_INF("%s: %s", subject, message);
}

bool appDataFiles() {
  // callback from setupAssist.cpp, for any app specific files
  return true;
}

void doAppPing(bool timeSynced) {
  // runs in statusCheckTask on every ping / NTP sync / runStatusCheck(); all downloads start here
  useConfiguredDns(); // DHCP lease renewals overwrite the DNS servers in lwIP
  if (pauseShown && !blockingPaused()) {      // timed pause ended
    pauseShown = false;
    updateConfigVect("pauseLeft", "Off");
    LOG_ALT("Ad blocking pause ended, blocking again");
  }
  if (reloadRequested) {
    reloadRequested = false;
    loadBlockList("Reload");
    return;
  }
  if (checkAlarm() && fileURL[0]) {
    loadBlockList("Scheduled");
    return;
  }
  // a saved list restored at boot that is over a day old (device was off) gets refreshed
  static bool ageChecked = false;
  if (!ageChecked && timeSynced && !downloadPending && lastLoadEpoch > 1600000000) {
    ageChecked = true;
    if (getEpoch() - lastLoadEpoch > 26 * 3600) {
      LOG_INF("Saved blocklist is over a day old, refreshing");
      downloadPending = true;
    }
  }
  if (downloadPending && fileURL[0] && netIsConnected() && (timeSynced || !useSecure)
      && (int32_t)(millis() - retryAtMs) >= 0)
    loadBlockList(lastLoadMs ? "Retry" : "Initial");
}

void OTAprereq() {
  stopPing();
}

/************** Default App Configuration **************/
const char* appConfig = R"~(
restart~~99~T~na
ST_SSID~~0~T~Wifi SSID name
ST_Pass~~0~T~Wifi SSID Password
ST_ip~~0~T~Device static IP address
ST_gw~~0~T~Gateway IP address
ST_sn~255.255.255.0~0~T~Network Subnet
ST_ns1~1.1.1.1~0~T~Upstream DNS server 1 (allowed queries go here)
ST_ns2~1.0.0.1~0~T~Upstream DNS server 2
AP_Pass~~0~T~Hotspot password (8+ chars, needed for fallback hotspot)
AP_ip~~0~T~AP Mode IP Address (Blank=192.168.4.1)
AP_sn~~0~T~AP Mode Subnet
AP_gw~~0~T~AP Mode Gateway
useHttps~0~99~C~Enable HTTPS connection to app
useSecure~1~0~C~Verify HTTPS certificates (blocklist download)
allowAP~1~0~C~Start hotspot if network fails (needs hotspot password)
timezone~UTC-6~1~T~Timezone (POSIX string; UTC-6 is Bangladesh Standard Time)
logType~0~99~N~Output log selection
Auth_Name~~0~T~Web page user name (optional)
Auth_Pass~~0~T~Web page password (optional, recommended)
formatIfMountFailed~0~1~C~Format File System on Failure
wifiTimeoutSecs~30~0~N~Network check interval (secs)
wifiPower~0~0~C~Wifi Power 15dBm <> 19.5dBm
usePing~1~0~C~Restart network if router stops answering ping
alarmHour~4~1~N~Daily blocklist update hour (0-23)
)~"
// snapshot on by default (16MB partitions.csv); also serves the list at boot while
// a certificate-checked download waits for NTP. saveSnapshot() skips with a warning if flash is short.
"useSnap~1~1~C~Store copy of blocklist in flash\n"
"rebindOn~1~1~C~Block DNS rebinding (public names to private IPs)\n"
"rebindOk~plex.direct~1~T~Domains allowed private IPs (comma separated)\n"
"fileURL2~~1~T~Extra blocklist URL 2 (optional, merged)\n"
"fileURL3~~1~T~Extra blocklist URL 3 (optional, merged)\n"
R"~(
maxDomains~200~1~N~Max domains in thousands (restart; reserves pointer table)
minMemory~128~1~N~Minimum free PSRAM after blocklist allocation (KB)
maxDomLen~100~1~N~Max length of domain name
allowCnt~0~2~D~Allowed queries (since restart)
blockCnt~0~2~D~Blocked queries (since restart)
upTime~~2~D~Uptime
verbose~0~2~D~Verbose logging
blStatus~~2~D~Status
fileURLc~https://raw.githubusercontent.com/StevenBlack/hosts/master/hosts~2~D~Current blocklist URL (edit it and press Reload)
fileURLn~~2~X~Domain name for Check, Block, or Allow
loadProg~0~2~D~Blocklist download progress
)~"
"netMode~0~3~S:WiFi~Wireless network mode\n"
R"~(
wLoad~Check~2~A~Check a domain or custom keyword
uLoad~Block~2~A~Add domain/subdomains, or a keyword (broad substring match; may block unrelated domains)
vLoad~Unblock~2~A~Remove from blocklist (allow)
zLoad~Reload~2~A~Reload blocklist now (DNS keeps working)
xStop~Stop Load~2~A~Stop Blocklist Load
zzCustom~Clear~2~A~Clear custom blocklist
zzzAdblockOn~1~2~C~Enable AdBlocker
pauseLeft~Off~2~D~Blocking pause status
lampPin~0~1~N~Led status pin
lampActiveHi~0~1~C~LED active high
lampType~0~1~C~LED is WS2812
lampLevel~2~1~R:0:4:1~Led brightness (0 off)
)~";

// adBlocker specific webpages: standalone OTA page (setup mode, the main page has an OTA tab)
// and startup failure page, same style as the main page

const char* otaPage_html = R"~(
<!DOCTYPE html>
<html>
  <head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width,initial-scale=1">
    <meta name="color-scheme" content="light dark">
    <title>ESP32 AdBlocker - OTA Upload</title>
    <link rel="icon" href='data:image/svg+xml,<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100"><text y="80" font-size="80">⛔</text></svg>'>
    <style>
      /* same palette, header and card style as the main pages (light + dark) */
      :root {
        --buttonReady: #2563eb;
        --buttonHover: #1d4ed8;
        --buttonText: #ffffff;
        --menuBackground: #ffffff;
        --pageText: #1e293b;
        --mutedText: #64748b;
        --itemBorder: #e2e8f0;
        --pageBackground: #f1f5f9;
        --headerBar: #0f172a;
        --headingText: #0f172a;
        --dropBg: #f8fafc;
        --dropHover: #eff6ff;
        --dropBorder: #cbd5e1;
        --okText: #166534;
        --errText: #991b1b;
      }
      @media (prefers-color-scheme: dark) {
        :root {
          --menuBackground: #1e293b;
          --pageText: #e2e8f0;
          --mutedText: #94a3b8;
          --itemBorder: #334155;
          --pageBackground: #0f172a;
          --headerBar: #020617;
          --headingText: #f1f5f9;
          --dropBg: #172033;
          --dropHover: #1e3a8a;
          --dropBorder: #475569;
          --okText: #bbf7d0;
          --errText: #fecaca;
        }
      }
      * { box-sizing: border-box; }
      html, body { min-height: 100%; margin: 0; padding: 0; }
      body {
        font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Helvetica, Arial, sans-serif;
        background: var(--pageBackground);
        color: var(--pageText);
        font-size: 0.95rem;
        line-height: 1.5;
      }
      .tab {
        position: sticky;
        top: 0;
        z-index: 50;
        display: flex;
        flex-wrap: wrap;
        align-items: center;
        gap: 0.35rem;
        padding: 0.65rem max(1.25rem, calc((100% - 820px) / 2 + 1rem));
        background: var(--headerBar);
        box-shadow: 0 2px 8px rgba(15, 23, 42, 0.15);
      }
      .brand {
        color: #f8fafc;
        font-weight: 700;
        font-size: 1.05rem;
        margin-right: auto;
        padding-right: 1rem;
        letter-spacing: -0.01em;
        white-space: nowrap;
      }
      .brand-host {
        color: #94a3b8;
        font-weight: 500;
        font-size: 0.85rem;
        margin-left: 0.5rem;
        letter-spacing: 0;
      }
      /* menu: same <button> elements and rules as the main page */
      .tab button {
        background: transparent;
        color: #cbd5e1;
        border: none;
        outline: none;
        cursor: pointer;
        padding: 0.45rem 0.9rem;
        margin: 0;
        border-radius: 6px;
        transition: background 0.2s, color 0.2s;
        font-size: 0.92rem;
        font-weight: 600;
      }
      .tab button:hover { background: rgba(255, 255, 255, 0.1); color: #ffffff; }
      .tab button.active { background: var(--buttonReady); color: #ffffff; box-shadow: none; }
      .container { max-width: 820px; margin: 1.5rem auto 3rem auto; padding: 0 1rem; }
      .card {
        background: var(--menuBackground);
        border: 1px solid var(--itemBorder);
        border-radius: 10px;
        box-shadow: 0 1px 4px rgba(15, 23, 42, 0.06);
        padding: 1.25rem;
      }
      .header { font-size: 1.15rem; font-weight: 700; color: var(--headingText); margin-bottom: 0.25rem; }
      .subheader { font-size: 0.88rem; color: var(--mutedText); margin-bottom: 1rem; }
      .upload-box {
        display: flex;
        flex-direction: column;
        align-items: center;
        justify-content: center;
        gap: 0.5rem;
        padding: 1.75rem 1rem;
        border: 2px dashed var(--dropBorder);
        border-radius: 8px;
        background: var(--dropBg);
        text-align: center;
        cursor: pointer;
        transition: border-color 0.15s, background 0.15s;
      }
      .upload-box:hover, .upload-box.drag { border-color: var(--buttonReady); background: var(--dropHover); }
      .upload-btn {
        display: inline-block;
        background: var(--buttonReady);
        color: var(--buttonText);
        padding: 0.5rem 1rem;
        border-radius: 6px;
        font-size: 0.88rem;
        font-weight: 600;
      }
      .upload-box:hover .upload-btn { background: var(--buttonHover); }
      .upload-hint { font-size: 0.8rem; color: var(--mutedText); }
      #otafile { display: none; }
      .progress-wrap { margin-top: 1.1rem; }
      progress { width: 100%; height: 10px; accent-color: var(--buttonReady); }
      #status { margin: 0.6rem 0 0.2rem 0; font-weight: 600; color: var(--headingText); min-height: 1.4em; }
      #status.ok { color: var(--okText); }
      #status.err { color: var(--errText); }
      #loaded_n_total {
        margin: 0;
        font-size: 0.82rem;
        color: var(--mutedText);
        font-family: ui-monospace, SFMono-Regular, Menlo, Monaco, Consolas, "Courier New", monospace;
        min-height: 1.2em;
      }
      .notes { margin: 1rem 0 0 0; padding-left: 1.1rem; font-size: 0.82rem; color: var(--mutedText); }
      @media (max-width: 600px) {
        .tab { padding: 0.45rem 0.5rem; gap: 0.25rem; }
        .brand { width: 100%; margin-bottom: 0.2rem; padding-left: 0.25rem; }
        .tab button.tablinks { flex: 1 1 0; min-width: 0; padding: 0.35rem 0.2rem; font-size: 0.8rem; white-space: nowrap; min-height: 36px; }
        .container { margin-top: 0.75rem; padding: 0 0.5rem; }
        .card { padding: 0.8rem; }
      }
    </style>
  </head>
  <body>
    <div class="tab">
      <span class="brand">⛔ ESP32 AdBlocker<span class="brand-host" id="devHost"></span></span>
      <button class="tablinks" onclick="location.href='/'">AdBlocker</button>
      <button class="tablinks" onclick="location.href='/#ShowLog'">Show Log</button>
      <button class="tablinks" onclick="location.href='/#EditConfig'">Edit Config</button>
      <button class="tablinks active">OTA Upload</button>
    </div>
    <div class="container">
      <div class="card">
        <div class="header">OTA &amp; File Upload</div>
        <div class="subheader">Upload new firmware (.bin), which includes the web pages, or a data file such as CA.pem.</div>
        <form id="upload_form" enctype="multipart/form-data" method="post">
          <label class="upload-box" for="otafile" id="dropBox">
            <span class="upload-btn">Choose file</span>
            <span class="upload-hint">or drop it here &ndash; the upload starts as soon as a file is selected</span>
            <input type="file" name="otafile" id="otafile" accept="*.*" onchange="otaUploadFile(this.files[0])">
          </label>
          <div class="progress-wrap">
            <progress id="progressOta" value="0" max="100"></progress>
            <div id="status"></div>
            <p id="loaded_n_total"></p>
          </div>
        </form>
        <ul class="notes">
          <li>Firmware: the device restarts after the upload; DNS is back within a few seconds.</li>
          <li>Other files are stored in /data on the device.</li>
        </ul>
      </div>
    </div>

    <script>
      const defaultPort = window.location.protocol == 'http:' ? 80 : 443;
      const webPort = !window.location.port ? defaultPort : window.location.port; // in case alternative ports specified
      const webServer = window.location.protocol + '//' + document.location.hostname + ':' + webPort;
      const $ = document.querySelector.bind(document);
      document.title = location.hostname + ' · OTA Upload';
      $('#devHost').textContent = location.hostname;

      function setStatus(text, cls = '') {
        $("#status").textContent = text;
        $("#status").className = cls;
      }

      // drag and drop onto the upload box
      const box = $('#dropBox');
      ['dragenter', 'dragover'].forEach(ev => box.addEventListener(ev, e => { e.preventDefault(); box.classList.add('drag'); }));
      ['dragleave', 'drop'].forEach(ev => box.addEventListener(ev, e => { e.preventDefault(); box.classList.remove('drag'); }));
      box.addEventListener('drop', e => { if (e.dataTransfer.files.length) otaUploadFile(e.dataTransfer.files[0]); });

      async function otaUploadFile(file) {
        // notify server to start ota
        if (!file) return;
        setStatus("Starting upload: " + file.name + "...");
        let response;
        try {
          response = await fetch('/control?startOTA=' + encodeURIComponent(file.name), {headers: {'X-AdBlocker': '1'}});
        } catch (e) {
          setStatus("Device not reachable", 'err');
          return;
        }
        if (response.ok) {
          // submit file for uploading
          let xhr = new XMLHttpRequest();
          xhr.upload.addEventListener("progress", progressHandler, false);
          xhr.addEventListener("load", completeHandler, false);
          xhr.addEventListener("error", errorHandler, false);
          xhr.addEventListener("abort", abortHandler, false);
          xhr.open("POST", webServer + '/upload');
          xhr.setRequestHeader('X-AdBlocker', '1'); // CSRF guard on the device
          xhr.send(file);
        } else setStatus("Refused: " + ((await response.text()).trim() || response.status + " " + response.statusText), 'err');
      }

      function progressHandler(event) {
        $("#loaded_n_total").textContent = "Uploaded " + event.loaded.toLocaleString() + " of " + event.total.toLocaleString() + " bytes";
        let percent = (event.loaded / event.total) * 100;
        $("#progressOta").value = Math.round(percent);
        setStatus(Math.round(percent) + "% transferred");
        if (event.loaded == event.total) setStatus('Uploaded, waiting for the result...');
      }

      function completeHandler(event) {
        const text = event.target.responseText || 'Done';
        setStatus(text, /fail/i.test(text) || event.target.status >= 400 ? 'err' : 'ok');
        $("#progressOta").value = 0;
      }

      function errorHandler(event) {
        setStatus("Upload failed", 'err');
        $("#progressOta").value = 0;
      }

      function abortHandler(event) {
        setStatus("Upload aborted", 'err');
        $("#progressOta").value = 0;
      }
    </script>
  </body>
</html>
)~";

const char* failPageS_html = R"~(
<!DOCTYPE html>
<html>
  <head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width,initial-scale=1">
    <meta name="color-scheme" content="light dark">
    <title>Startup Failure</title>
    <style>
      body{font-family:-apple-system,"Segoe UI",Roboto,Arial,sans-serif;background:#f1f5f9;color:#1e293b;margin:0;padding:1rem}
      .box{max-width:680px;margin:1rem auto;background:#fff;border:1px solid #e2e8f0;border-radius:10px;padding:1.25rem}
      h2{font-size:1.1rem;color:#991b1b;margin:0 0 1rem;overflow-wrap:anywhere}
      .styled-button{display:inline-block;background:#2563eb;color:#fff;border:0;border-radius:6px;padding:.6rem 1rem;margin:.25rem .3rem .25rem 0;min-height:44px;font-size:.95rem;font-weight:600;line-height:1.6;cursor:pointer;text-decoration:none}
      .styled-button:hover{background:#1d4ed8}
      #appLog{white-space:pre-wrap;overflow-wrap:anywhere;font-family:ui-monospace,Consolas,monospace;font-size:.8rem;background:#0f172a;color:#e2e8f0;border-radius:8px;padding:.75rem;margin-top:1rem;max-height:60vh;overflow:auto}
      #appLog:empty{display:none}
      @media (prefers-color-scheme:dark){body{background:#0f172a;color:#e2e8f0}.box{background:#1e293b;border-color:#334155}h2{color:#fecaca}#appLog{background:#020617}}
    </style>
    <script>
      // the device requires this header on /control (CSRF guard)
      const H = {headers: {'X-AdBlocker': '1'}};
      function msg(text) { document.getElementById('appLog').innerText = text; }
      function getLog() {
        fetch('/control?displayLog=1', H)
        .then(response => response.text())
        .then(logdata => { msg(logdata); })
        .catch(error => msg('Error fetching log: ' + error));
      }
      function resetBlocklist() {
        msg('Resetting blocklist URL to the default list and downloading it (no restart needed)...');
        fetch('/control?zLoad=https://raw.githubusercontent.com/StevenBlack/hosts/master/hosts', H)
        .then(response => response.text()).then(text => { if (text) msg(text); }).catch(() => {});
        setTimeout(() => { window.location.href = '/'; }, 15000);
      }
      function reboot() {
        if (!confirm('Reboot the device now? DNS stops for about 10 seconds.')) return;
        msg('Restarting...');
        fetch('/control?reset=1', H).catch(() => {});
        setTimeout(() => { window.location.href = '/'; }, 8000);
      }
    </script>
  </head>
  <body>
    <div class="box">
    <h2>
)~";

const char* failPageE_html = R"~(
    </h2>
    <button type="button" class="styled-button" onclick="getLog()">Check log</button>
    <button type="button" class="styled-button" onclick="resetBlocklist()">Reset blocklist URL to default</button>
    <button type="button" class="styled-button" onclick="reboot()">Reboot ESP after fix</button>
    <a class="styled-button" href="/web?AdBlocker.htm">Open main page anyway</a>
    <a class="styled-button" href="/web?OTA.htm">OTA Update</a>
    <div id="appLog"></div>
    </div>
  </body>
</html>
)~";


/* ===== ESP32_AdBlocker.ino entry points ===== */
#line 1 "ESP32_AdBlocker.ino"
/*
   ESP32_AdBlocker acts as a DNS Sinkhole by returning 0.0.0.0 for any domain names in its blocked list, 
   else forwards to an external DNS server to resolve IP addresses. This prevents content being retrieved 
   from or sent to blocked domains. Checks generally take <100us.

   To use ESP32_AdBlocker, enter its IP address in place of the DNS server IPs in your router/devices.
   Currently it does not have an IPv6 address and some devices use IPv6 by default, so disable IPv6 DNS on 
   your device / router to force it to use IPv4 DNS.

   Blocklist files can be downloaded from hosting sites and should either be in HOSTS format 
   or Adblock format (only domain name entries processed)

   Based on idea from https://github.com/rubfi/esphole

   s60sc 2020, 2023
*/
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("[BOOT] setup entered");
  bool res = utilsStartup();
  Serial.printf("[BOOT] utilsStartup=%s; %s\n", res ? "OK" : "FAIL", startupFailure);
  if (res) {
    // DNS starts even if network setup was incomplete (it binds all interfaces and
    // serves as soon as an IP arrives); only safe mode after repeated crashes skips the app
    appNetworkEvents(); // the device's own lookups use the configured DNS servers from the first IP
    startNetwork();
    if (!safeMode) appSetup();
    getExtIP(); // after DNS is up, it can take seconds
    checkMemory();
  }
  checkAppReady();
}

void loop() {
  // confirm not blocked in setup
  LOG_INF("=============== Total tasks: %u ===============\n", uxTaskGetNumberOfTasks() - 1);
  delay(1000);
  vTaskDelete(NULL); // free 8k ram
}

