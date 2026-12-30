// The parts that make things happen by themselves: timer, clock, sunset sensor, power saving, and the box buttons
#include "../../usermods/menorah/menorah.cpp"
#include <cassert>
Strip strip;Srv server;Wf WiFi;
static JsonObject cfg;static uint32_t NOW=1798660000;
static void pass(double seconds,uint32_t step=1000){for(uint32_t left=seconds*1000;left;){const uint32_t d=min(left,step);MS+=d;left-=d;menorah.loop();}}
static void post(std::map<std::string,std::string>m){AsyncWebServerRequest q;q.a=m;server.m.at("POST /menorah")(&q);menorah.loop();}
static std::string get(){AsyncWebServerRequest q;server.m.at("/menorah")(&q);return q.r.body;}
// the plug goes out and in again after some time. Saved settings stay, everything else is new
static void powerLoss(double hours){menorah.addToConfig(cfg);cfgHas=true;shared=Shared();clockTime=0;stepsIn=stepsOut=0;MS+=1000;
  menorah.readFromConfig(cfg);menorah.setup();menorah.loop();NOW+=(uint32_t)(hours*3600);}
constexpr double HOUR=3600;
int main(){
 strip.s.px.assign(722,0);shared.laidOut=true;menorah.setup();shared.laidOut=true;menorah.loop();
 // ---- every 24 hours
 shared.night=2;post({{"md","2"}});assert(shared.nightMode==EVERY_24H&&get().find("\"md\":2,\"dl\":0,\"ec\":0")!=std::string::npos);
 pass(23.9*HOUR,60000);assert(shared.night==2);pass(.2*HOUR,60000);assert(shared.night==3);pass(24*HOUR,60000);assert(shared.night==4);
 post({{"md","1"}});post({{"md","2"},{"dl","2"}});pass(25.9*HOUR,60000);assert(shared.night==4);pass(.2*HOUR,60000);assert(shared.night==5&&!shared.delay);pass(23.7*HOUR,60000);assert(shared.night==5);pass(.3*HOUR,60000);assert(shared.night==6); // 26, then 24
 post({{"md","2"}});pass(23*HOUR,60000);assert(shared.night==6); // picking the same again changes nothing
 pass(1.1*HOUR,60000);assert(shared.night==7);pass(48.1*HOUR,60000);assert(shared.night==0&&shared.nightMode==BY_HAND);pass(100*HOUR,60000);assert(shared.night==0);puts("24-hour timer ok");
 // ---- after a power loss it goes on where it was, once a phone brings the time
 shared.night=1;post({{"md","2"}});post({{"tm",std::to_string(NOW)}});assert(clockNow()==NOW);pass(10*HOUR,60000);NOW+=10*3600;assert(clockNow()/60==NOW/60);
 powerLoss(5);assert(!clockNow()&&shared.night==1&&shared.nightMode==EVERY_24H);post({{"tm",std::to_string(NOW)}});pass(8.9*HOUR,60000);assert(shared.night==1);pass(.2*HOUR,60000);assert(shared.night==2);NOW+=9.1*3600;
 powerLoss(50);post({{"tm",std::to_string(NOW)}});pass(3);assert(shared.night==4); // out for two nights
 {menorah.addToConfig(cfg);powerLoss(1);pass(23.9*HOUR,60000);assert(shared.night==4);pass(.2*HOUR,60000);assert(shared.night==5);NOW+=24.1*3600;post({{"tm",std::to_string(NOW)}});pass(5);assert(shared.night==5);} // nobody opens the page: 24 hours from the start, and not counted twice later
 {configNeedsWrite=false;shared.saveAt=0;post({{"tm",std::to_string(NOW)}});pass(10);assert(!configNeedsWrite);post({{"tm","5"}});assert(clockNow()>1700000000u);} // the time alone saves nothing
 {post({{"md","0"}});clockAt=MS;clockTime=1800000000;for(int i=0;i<2;i++)pass(30*24*HOUR,600000);assert(clockNow()==1800000000u+60*24*3600);puts("clock and power loss ok");} // longer than millis() can count
 // ---- the sunset sensor
 const int P=shared.pins[PIN_SENSOR];auto light=[&](int mv,double min){PINMV[P]=mv;pass(min*60);};shared.night=1;post({{"md","1"}});
 light(0,60);assert(!shared.dark&&shared.night==1); // no threshold yet: no sensor
 post({{"sl","100"}});light(0,30);assert(shared.dark&&shared.night==1); // dark when the plug goes in is no sunset
 light(800,30);assert(!shared.dark);light(20,5);light(800,30);assert(!shared.dark&&shared.night==1); // a cloud
 light(20,30);assert(shared.dark&&shared.night==2);light(110,60);assert(shared.dark);light(130,30);assert(!shared.dark);light(20,30);assert(shared.night==3);
 for(int i=0;i<200;i++){light(i&1?90:125,1);}assert(shared.night==3||shared.night==4);light(800,30);shared.night=3;
 post({{"dl","2"}});for(int want:{3,3,4,5}){light(20,30);assert(shared.night==want);light(800,30);}assert(!shared.delay);
 post({{"md","0"}});light(20,30);assert(shared.night==5&&shared.dark);light(800,30);shared.night=8;post({{"md","1"}});light(20,30);assert(shared.night==0&&shared.nightMode==BY_HAND);light(800,30);puts("sunset sensor ok");
 // ---- saving power
 bri=255;post({{"ec","1"}});light(20,30);assert(bri==255);light(20,4.4*60);assert(bri==255);light(20,30);assert(bri==0);light(20,60);light(800,120);assert(bri==0);light(20,15);assert(bri==255); // on at sunset, off after 5 hours, dark all day
 post({{"ec","0"}});light(20,8*60);assert(bri==255);post({{"ec","1"}});light(20,60);assert(bri==255);light(800,30);
 post({{"ec","2"}});shared.level=5;assert(levelNow()==5);light(20,30);assert(levelNow()==4&&shared.level==5);shared.level=1;assert(levelNow()==1);shared.level=0;assert(levelNow()==0);shared.level=5;light(800,30);assert(levelNow()==5);puts("eco and dimmer ok");
 // ---- while a tool is on, nothing gets lost
 {post({{"md","2"},{"ec","0"}});shared.night=3;pass(23.99*HOUR,60000);AsyncWebServerRequest q;for(int i=0;i<100;i++){q.a={{"t","0"}};server.m.at("POST /tool")(&q);pass(1);}assert(toolOn()&&shared.night==4);pass(12);assert(!toolOn()&&shared.night==4);}
 post({{"md","2"},{"dl","5"},{"ec","2"}});powerLoss(0);assert(shared.nightMode==EVERY_24H&&shared.delay==5&&shared.saving==DIMMER_AT_NIGHT&&shared.sunLevel==100);
 //BUTTONS
 puts("INPUTS ALL OK");}
