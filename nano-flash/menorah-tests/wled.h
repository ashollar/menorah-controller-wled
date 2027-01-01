#pragma once
#define CONFIG_IDF_TARGET_ESP32S3
#include <cmath>
#include <vector>
#include <cstdint>
#include <algorithm>
#include <cstdio>
using std::max;using std::min;typedef uint8_t byte;
#define PROGMEM
// names that Arduino already uses, so that a clash shows up here and not only in the real build
#define LOW 0
#define HIGH 1
#define INPUT 1
#define OUTPUT 3
#define DISABLED 0
#define RISING 1
#define FALLING 2
#define CHANGE 3
#define DEFAULT 1
#define EXTERNAL 0
#define INPUT_PULLUP 5
#define RED (uint32_t)0xFF0000
#define GREEN (uint32_t)0x00FF00
#define BLUE (uint32_t)0x0000FF
struct Button{};
#define EULER 2.718281828459045
class Print{public:virtual void write()=0;};class Stream:public Print{};class Client_;class Printable;class Server;class Ticker;
#define F(x) x
#define DEG_TO_RAD 0.017453292519943295
#define BLACK 0u
#define RGBW32(r,g,b,w) (uint32_t((byte(w)<<24)|(byte(r)<<16)|(byte(g)<<8)|(byte(b))))
#define R(c) (byte((c)>>16))
#define G(c) (byte((c)>>8))
#define B(c) (byte(c))
#define W(c) (byte((c)>>24))

#include <functional>
#include <map>
#include <string>
#include <cstring>
static uint32_t esp_random(){static uint32_t s=2463534242u;s^=s<<13;s^=s>>17;s^=s<<5;return s;}
#define TWO_PI 6.283185307179586
#define PI 3.1415926535897932384626433832795
#define constrain(a,l,h) ((a)<(l)?(l):((a)>(h)?(h):(a)))
struct Seg{std::vector<uint32_t>px;uint8_t speed=128,intensity=128,palette=0,mode=0;uint32_t step=0,call=0;uint16_t aux0=0;uint32_t colors[3]={0xFFFFFF,0x0028FF,0};void setPixelColor(unsigned i,uint32_t c){px[i]=c;}Seg&setMode(uint8_t m){mode=m;call=0;return*this;}Seg&setColor(uint8_t s,uint32_t c){colors[s]=c;return*this;}uint32_t color_from_palette(uint16_t,bool,bool,uint8_t,uint8_t=255)const{return 0;}};
typedef Seg Segment;
static const char WLEDS_RESERVED[]="RSVD";
#define strncmp_P strncmp
struct Strip{int triggers=0;void trigger(){triggers++;}int getFps(){return 42;}bool quiet=false;void suspend(){quiet=true;}void resume(){quiet=false;}bool needsUpdate(){return false;}int getBrightness();Seg s;unsigned long now=0;std::map<int,void(*)()>fx;const char*names[223]={"Solid",WLEDS_RESERVED};const char**getModeDataSrc(){return names;}uint8_t getModeCount(){return 223;}uint8_t addEffect(uint8_t i,void(*f)(),const char*n){if(names[i]!=WLEDS_RESERVED)return 255;names[i]=n;fx[i]=f;return i;}unsigned getLengthTotal(){return s.px.size();}void setPixelColor(unsigned i,uint32_t c){s.px[i]=c;}uint32_t getPixelColorNoMap(unsigned i){return s.px[i];}Seg&getMainSegment(){return s;}void finalizeInit();};
extern Strip strip;
#define OUTPUT_MAX_PINS 5
struct BusConfig{uint8_t type;uint8_t pins[5];uint16_t start,count;uint8_t colorOrder;bool rev;uint8_t skipAmount,aw;uint16_t freq;uint8_t ma;uint16_t maMax;uint8_t drv;std::string text;BusConfig(uint8_t t,uint8_t*p,uint16_t st,uint16_t n,uint8_t o=0,bool r=false,uint8_t sk=0,uint8_t a=0,uint16_t f=0,uint8_t m=55,uint16_t mm=850,uint8_t d=0,std::string x=""):type(t),start(st),count(n),colorOrder(o),rev(r),skipAmount(sk),aw(a),freq(f),ma(m),maMax(mm),drv(d),text(x){memcpy(pins,p,5);}};
struct Bus{BusConfig c;uint8_t getType()const{return c.type&0x7F;}bool isOffRefreshRequired()const{return c.type>>7;}size_t getPins(uint8_t*p)const{p[0]=c.pins[0];return 1;}uint16_t getStart()const{return c.start;}uint16_t getLength()const{return c.count;}uint8_t getColorOrder()const{return c.colorOrder;}bool isReversed()const{return c.rev;}uint8_t skippedLeds()const{return c.skipAmount;}uint8_t getAutoWhiteMode()const{return c.aw;}uint16_t getFrequency()const{return c.freq;}uint8_t getLEDCurrent()const{return c.ma;}uint16_t getMaxCurrent()const{return c.maMax;}uint8_t getDriverType()const{return c.drv;}std::string getCustomText()const{return c.text;}static bool hasWhite(uint8_t t){return t==30||t==31||t==32||t==29;}bool isOk()const{return c.pins[0]!=20;}void setColorOrder(uint8_t o){c.colorOrder=o;}};
#define WLED_MAX_RMT_CHANNELS 4
#define RGBW_MODE_MANUAL_ONLY 0
#define RGBW_MODE_AUTO_BRIGHTER 1
#define RGBW_MODE_AUTO_ACCURATE 2
#define RGBW_MODE_DUAL 3
#define RGBW_MODE_MAX 4
#include <cstddef>
#define TYPE_WS2812_RGB 22
#define TYPE_WS2811_400KHZ 24
#define TYPE_SK6812_RGBW 30
#define TYPE_TM1814 31
#define TYPE_WS2805 32
#define TYPE_UCS8903 26
#define TYPE_UCS8904 29
#define TYPE_GS8608 23
static bool doInitBusses=false;static std::vector<BusConfig>busConfigs;static std::vector<Bus>BUSES;static int inits=0;
namespace BusManager{inline size_t getNumBusses(){return BUSES.size();}inline Bus*getBus(size_t i){return i<BUSES.size()?&BUSES[i]:nullptr;}inline void setBrightness(uint8_t){}static uint16_t MAXMA=850;inline void setMilliampsMax(uint16_t m){MAXMA=m;}}
inline uint8_t scaledBri(uint8_t b){return b;}
inline void Strip::finalizeInit(){inits++;BUSES.clear();unsigned n=0;for(auto&c:busConfigs){BUSES.push_back({c});n=max(n,(unsigned)c.start+c.count);}busConfigs.clear();s.px.assign(n,0);}
#define SEGMENT strip.s
#define SEGENV strip.s
#define SEGCOLOR(x) strip.s.colors[x]
#define SEGLEN (unsigned)strip.s.px.size()
static std::map<std::string,uint32_t> CFG;static std::map<std::string,std::string> CFGS;static bool cfgHas=false;
struct JsonVariant{std::string k;void operator=(uint32_t v){CFG[k]=v;}void operator=(const std::string&v){CFGS[k]=v;}};
struct JsonObject{JsonVariant operator[](const char*n){return{n};}bool isNull(){return !cfgHas;}JsonObject createNestedObject(const char*){return{};}JsonObject(){}JsonObject(JsonVariant){}};
template<class T>bool getJsonValue(JsonVariant v,T&d,uint32_t def){if(!CFG.count(v.k)){d=def;return false;}d=CFG[v.k];return true;}
inline bool getJsonValue(JsonVariant v,std::string&d){if(!CFGS.count(v.k))return false;d=CFGS[v.k];return true;}
struct Usermod{virtual void setup()=0;virtual void loop()=0;virtual void handleOverlayDraw(){}virtual void onUpdateBegin(bool){}virtual void addToConfig(JsonObject&){}virtual bool readFromConfig(JsonObject&){return true;}virtual bool onEspNowMessage(uint8_t*,uint8_t*,uint8_t){return false;}};
#define REGISTER_USERMOD(x)
#define HTTP_GET 1
#define HTTP_POST 2
#define AP_BEHAVIOR_ALWAYS 2
#define ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED 17
#define CALL_MODE_INIT 0
#define CALL_MODE_BUTTON 2
typedef int WiFiEvent_t;typedef std::string String;typedef int portMUX_TYPE;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(x) (void)(x)
#define portEXIT_CRITICAL(x) (void)(x)
struct WiFiEventInfo_t{struct{struct{uint32_t addr;}ip;}wifi_ap_staipassigned;struct{uint8_t reason;}wifi_sta_disconnected;};
static bool showWelcomePage=true,enableESPNow=false,stateChanged=false,configNeedsWrite=false,gammaCorrectCol=true;static float gammaCorrectVal=2.2;static int apBehavior=0;static uint8_t bri=128,briLast=128;inline int Strip::getBrightness(){return bri;}inline uint8_t gamma8(uint8_t v){return (uint8_t)(powf(v/255.f,gammaCorrectVal)*255+.5f);}static uint32_t MS=1000;static uint32_t millis(){return MS;}
// what WLED does with the lights on and off, handleOnOff() in button.cpp, without its relay
#define WLED_POWER() do{if(bri){offMode=false;lastOnTime=MS;}else if(MS-lastOnTime>600)offMode=true;}while(0)
// pins: what a test puts on them, and what the firmware did with them
static int PINLOW[49]={0},PINMV[49]={0},PINOUT[49]={0};
static void delay(int){}static void digitalWrite(int p,int v){PINOUT[p]=v;}static int digitalRead(int p){return PINLOW[p]?LOW:HIGH;}static void analogWrite(int p,int v){PINOUT[p]=v;}static void pinMode(int,int){}
enum class PinOwner{UM_Unspecified,Relay};static int8_t rlyPin=-1;static bool rlyMde=true,rlyOpenDrain=false,offMode=false;static unsigned long lastOnTime=0;
#define OUTPUT_OPEN_DRAIN 3
static bool PINUSED[49]={0};namespace PinManager{inline bool allocatePin(byte p,bool,PinOwner){if(PINUSED[p])return false;PINUSED[p]=true;return true;}inline bool deallocatePin(byte p,PinOwner){PINUSED[p]=false;return true;}}
static int analogReadMilliVolts(int p){return PINMV[p];}
static void toggleOnOff(){if(bri==0)bri=briLast;else{briLast=bri;bri=0;}}static void stateUpdated(uint8_t){}
struct AsyncWebServerResponse{int code;std::string type,body;std::map<std::string,std::string>h;void addHeader(const char*a,const char*b){h[a]=b;}};
struct IP{uint8_t b[4];uint8_t operator[](int i){return b[i];}};
struct Client{IP ip;IP remoteIP(){return ip;}};
struct AsyncWebServerRequest{Client c;AsyncWebServerResponse r;std::map<std::string,std::string>a;Client*client(){return&c;}bool hasArg(const char*n){return a.count(n);}bool hasParam(const char*n){return a.count(n);}const std::string&arg(const char*n){return a[n];}AsyncWebServerResponse*beginResponse(int k,const char*t="",const char*b=""){r={k,t,b,{}};return&r;}AsyncWebServerResponse*beginChunkedResponse(const char*t,std::function<size_t(uint8_t*,size_t,size_t)>f){r={200,t,"",{}};uint8_t b[700];while(size_t n=f(b,sizeof b,r.body.size()))r.body.append((char*)b,n);return&r;}AsyncWebServerResponse*beginResponse_P(int k,const char*t,const uint8_t*b,size_t n){r={k,t,std::string((const char*)b,n),{}};return&r;}void send(AsyncWebServerResponse*){}};
struct Hd{std::function<bool(AsyncWebServerRequest*)>f;void setFilter(std::function<bool(AsyncWebServerRequest*)>g){f=g;}};
struct Srv{std::map<std::string,std::function<void(AsyncWebServerRequest*)>>m;std::map<std::string,Hd>hd;Hd&on(const char*p,int k,std::function<void(AsyncWebServerRequest*)>f){std::string q=(k==HTTP_POST?"POST ":"")+std::string(p);m[q]=f;return hd[q];}
 std::map<std::string,std::function<void(AsyncWebServerRequest*,uint8_t*,size_t,size_t,size_t)>>body; // raw bodies, like POST /download
 Hd&on(const char*p,int k,std::function<void(AsyncWebServerRequest*)>f,std::nullptr_t,std::function<void(AsyncWebServerRequest*,uint8_t*,size_t,size_t,size_t)>b){body[std::string("POST ")+p]=b;return on(p,k,f);}};extern Srv server;
// home Wi-Fi: AIR is what is around, name -> password. DEAD = the router gives no address
#define ARDUINO_EVENT_WIFI_STA_DISCONNECTED 5
#define WIFI_SCAN_RUNNING -1
enum{WIFI_REASON_ASSOC_LEAVE=8,WIFI_REASON_MIC_FAILURE=14,WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT=15,WIFI_REASON_NO_AP_FOUND=201,WIFI_REASON_AUTH_FAIL=202,WIFI_REASON_HANDSHAKE_TIMEOUT=204};
static std::map<std::string,std::string>AIR;static bool DEAD=false,noWifiSleep=true;
struct Wf{int RSSI(){return -61;}int softAPgetStationNum(){return 1;}std::function<void(WiFiEvent_t,WiFiEventInfo_t)>f;std::map<int,std::function<void(WiFiEvent_t,WiFiEventInfo_t)>>fs;int scan=-2,begins=0;std::string on;void onEvent(std::function<void(WiFiEvent_t,WiFiEventInfo_t)>g,int e){fs[e]=g;if(e==17)f=g;}int scanComplete(){return scan;}void setSleep(bool){}
 void off(int why){on="";WiFiEventInfo_t i{};i.wifi_sta_disconnected.reason=why;if(fs.count(5))fs[5](5,i);}void disconnect(){off(WIFI_REASON_ASSOC_LEAVE);}
 void begin(const char*n,const char*p){begins++;if(!AIR.count(n))off(WIFI_REASON_NO_AP_FOUND);else if(AIR[n]!=p)off(WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT);else if(!DEAD)on=n;}};extern Wf WiFi;
struct WiFiConfig{char clientSSID[33],clientPass[65];WiFiConfig(const char*n="",const char*p=""){snprintf(clientSSID,33,"%s",n);snprintf(clientPass,65,"%s",p);}};static std::vector<WiFiConfig>multiWiFi(1);static int8_t selectedWiFi=0;
struct Addr{std::string toString(){return"192.168.1.50";}};static struct{bool isConnected(){return!WiFi.on.empty();}Addr localIP(){return{};}}Network;
#define PSTR(x) x
#define strcmp_P strcmp
#define snprintf_P snprintf
#define WLED_AP_SSID "Menorah"
#define SERVERNAME "Beams of Light Menorah"
#define strncpy_P strncpy
#define WLED_WIFI_CONFIGURED (HOMEWIFI||multiWiFi[0].clientSSID[0])
// the chips on the two wires. at + reg = the clock chip and its address, 0 = none. uvOn: LTR390 with uv counts and light counts. meterOn: INA226 with its two raw numbers
static struct Chip{uint8_t at=0,reg[20]={0},ptr=0,r53[32]={0},p53=0,p40=0;bool uvOn=false,meterOn=false;long uv=0,light=0;int shunt=0,volts=0;uint16_t setup=0,mask=0,limit=0x7FFF;bool latched=false;std::vector<uint8_t>out,in;int to=0;bool open=false;void begin(int,int){open=true;}void end(){open=false;}void setTimeOut(int){}void beginTransmission(int a){to=a;out.clear();}void write(uint8_t b){out.push_back(b);}
 bool there(int a){return open&&((at&&a==at)||(uvOn&&a==0x53)||(meterOn&&a==0x40));}
 int endTransmission(){if(!there(to))return 2;if(out.empty())return 0;if(to==0x53){p53=out[0];for(size_t i=1;i<out.size();i++)r53[p53++]=out[i];}else if(to==0x40){p40=out[0];if(out.size()==3){const uint16_t v=out[1]<<8|out[2];(p40==0?setup:p40==6?mask:limit)=v;}}else{ptr=out[0];for(size_t i=1;i<out.size();i++)reg[ptr++]=out[i];}return 0;}
 int requestFrom(int a,int n){in.clear();if(!there(a))return 0;if(a==0x53){r53[6]=0xB2;const bool u=r53[0]==0x0A,l=r53[0]==0x02;r53[7]=u||l?8:0;if(u&&r53[4]==4&&r53[5]==4)for(int i=0;i<3;i++)r53[16+i]=uv>>8*i;if(l&&r53[4]==0x22&&r53[5]==1)for(int i=0;i<3;i++)r53[13+i]=light>>8*i;for(int i=0;i<n;i++)in.push_back(r53[p53+i]);}
  else if(a==0x40){const int v=p40==0xFE?0x5449:p40==1?shunt:p40==2?volts:p40==6?(mask|latched<<4):p40==7?limit:setup;if(p40==6)latched=false;in={(uint8_t)(v>>8),(uint8_t)v};}else for(int i=0;i<n;i++)in.push_back(reg[ptr++]);return n;}int read(){if(in.empty())return 255;const int v=in[0];in.erase(in.begin());return v;}}Wire;static int8_t i2c_sda=-1;
static char serverDescription[33]="WLED",cmDNS[33]="wled-a1b2c3";static bool apActive=false,interfacesInited=false,HOMEWIFI=false;static unsigned long lastReconnectAttempt=0;
struct Mdns{int begins=0;std::string called;void end(){called="";}bool begin(const char*n){begins++;called=n;return true;}void addService(const char*a,const char*,int){called+=std::string(" ")+a;}void addServiceTxt(const char*,const char*,const char*k,const char*v){called+=std::string(" ")+k+"="+v;}};static Mdns MDNS;
static char apSSID[33]="Menorah";static std::string escapedMac="f412faa1b2c3";

// the files on the chip, and why it started. FSFULL = nothing can be written
#include <cstdarg>
#include <memory>
#define RTC_NOINIT_ATTR
static std::map<std::string,std::string>FILES;static bool FSFULL=false;static int fileWrites=0;
struct File{std::string n;size_t at=0;bool ok=false;operator bool()const{return ok;}size_t size(){return FILES[n].size();}void close(){ok=false;}size_t write(const uint8_t*b,size_t k){if(FSFULL)return 0;fileWrites++;FILES[n].append((const char*)b,k);return k;}bool seek(size_t p){at=std::min(p,FILES[n].size());return true;}size_t position(){return at;}size_t read(uint8_t*b,size_t k){k=std::min(k,FILES[n].size()-at);memcpy(b,FILES[n].data()+at,k);at+=k;return k;}};
static struct{File open(const char*n,const char*m){File f;f.n=n;f.ok=*m!='r'||FILES.count(n);if(*m=='a'&&!FSFULL)FILES[n];if(*m=='w'&&!FSFULL)FILES[n]="";return f;}bool exists(const char*n){return FILES.count(n);}bool remove(const char*n){return FILES.erase(n);}bool rename(const char*a,const char*b){FILES[b]=FILES[a];FILES.erase(a);return true;}}WLED_FS;
// the USB cable: what the log sends there. room = how much fits right now, as on the board
static bool serialCanTX=true;static struct{std::string out;int room=1<<20;int availableForWrite(){return room;}size_t write(const uint8_t*b,size_t n){n=std::min(n,(size_t)room);out.append((const char*)b,n);return n;}}Serial;
enum esp_reset_reason_t{ESP_RST_UNKNOWN,ESP_RST_POWERON,ESP_RST_EXT,ESP_RST_SW,ESP_RST_PANIC,ESP_RST_INT_WDT,ESP_RST_TASK_WDT,ESP_RST_WDT,ESP_RST_DEEPSLEEP,ESP_RST_BROWNOUT};static esp_reset_reason_t RESET=ESP_RST_POWERON;inline esp_reset_reason_t esp_reset_reason(){return RESET;}
static byte errorFlag=0;static bool doReboot=false;
#define ERR_SYS_BROWNOUT 91
static struct{uint32_t getFreeHeap(){return 150000;}uint32_t getMinFreeHeap(){return 120000;}uint32_t getMaxAllocHeap(){return 90000;}}ESP;inline float temperatureRead(){return 45;}
// the time from the internet
#define NTP_NEVER 999000000L
#define TOKI_TS_NTP 150
static bool ntpEnabled=false;static unsigned long ntpLastSyncTime=NTP_NEVER;static struct Tk{uint32_t t=0,at=0;uint8_t s=0;uint8_t getTimeSource(){return s;}uint32_t second(){return t+(millis()-at)/1000;}}toki;
