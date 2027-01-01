#include <set>
// The parts that make things happen by themselves: timer, clock, sunset sensor, power saving, and the box buttons
#include "../../usermods/menorah/menorah.cpp"
#include <cassert>
Strip strip;Srv server;Wf WiFi;
static JsonObject cfg;static uint32_t NOW=1798660000;
static void pass(double seconds,uint32_t step=1000){for(uint32_t left=seconds*1000;left;){const uint32_t d=min(left,step);MS+=d;left-=d;WLED_POWER();menorah.loop();}}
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
 pass(1.1*HOUR,60000);assert(shared.night==7);pass(48.1*HOUR,60000);assert(shared.night==8&&shared.nightMode==EVERY_24H);pass(100*HOUR,60000);assert(shared.night==8);puts("24-hour timer ok");
 // ---- after a power loss it goes on where it was, once a phone brings the time
 shared.night=1;post({{"md","0"}});post({{"md","2"}});post({{"tm",std::to_string(NOW)}});assert(clockNow()==NOW);pass(10*HOUR,60000);NOW+=10*3600;assert(clockNow()/60==NOW/60);
 powerLoss(5);assert(!clockNow()&&shared.night==1&&shared.nightMode==EVERY_24H);post({{"tm",std::to_string(NOW)}});pass(8.9*HOUR,60000);assert(shared.night==1);pass(.2*HOUR,60000);assert(shared.night==2);NOW+=9.1*3600;
 powerLoss(50);post({{"tm",std::to_string(NOW)}});pass(3);assert(shared.night==4); // out for two nights
 {menorah.addToConfig(cfg);powerLoss(1);pass(23.9*HOUR,60000);assert(shared.night==4);pass(.2*HOUR,60000);assert(shared.night==5);NOW+=24.1*3600;post({{"tm",std::to_string(NOW)}});pass(5);assert(shared.night==5);} // nobody opens the page: 24 hours from the start, and not counted twice later
 {configNeedsWrite=false;shared.saveAt=0;post({{"tm",std::to_string(NOW)}});pass(10);assert(!configNeedsWrite);post({{"tm","5"}});assert(clockNow()>1700000000u);} // the time alone saves nothing
 {post({{"md","0"}});clockAt=MS;clockTime=1800000000;for(int i=0;i<2;i++)pass(30*24*HOUR,600000);assert(clockNow()==1800000000u+60*24*3600);puts("clock and power loss ok");} // longer than millis() can count
 // ---- the sunset sensor
 Wire=Chip();Wire.uvOn=true;shared.pins[PIN_CLOCK]=-1;findChips();shared.pins[PIN_CLOCK]=11;findChips();assert(uvLive&&!meter.at&&clockChip==NO_CHIP);auto light=[&](int uv,double min){Wire.uv=uv;Wire.light=uv*10;pass(min*60);};shared.night=1;post({{"md","1"}});
 light(0,60);assert(!shared.dark&&shared.night==1); // no threshold yet: no sensor
 post({{"sl","100"}});light(0,30);assert(shared.dark&&shared.night==1); // dark when the plug goes in is no sunset
 light(800,30);assert(!shared.dark);light(20,5);light(800,30);assert(!shared.dark&&shared.night==1); // a cloud
 light(20,30);assert(shared.dark&&shared.night==2);light(110,60);assert(shared.dark);light(130,30);assert(!shared.dark);light(20,30);assert(shared.night==3);
 for(int i=0;i<200;i++){light(i&1?90:125,1);}assert(shared.night==3||shared.night==4);light(800,30);shared.night=3;
 post({{"dl","2"}});for(int want:{3,3,4,5}){light(20,30);assert(shared.night==want);light(800,30);}assert(!shared.delay);
 post({{"md","0"}});light(20,30);assert(shared.night==5&&shared.dark);light(800,30);shared.night=8;post({{"md","1"}});light(20,30);light(800,30);light(20,30);assert(shared.night==8&&shared.nightMode==AT_SUNSET);light(800,30);puts("sunset sensor ok");
 // ---- saving power
 {auto row=[&](bool on,int level,bool bulbs){return (bri>0)==on&&(!on||(shared.level==level&&shared.bulbs==bulbs));};auto has=[&](const char*t){return get().find(t)!=std::string::npos;};
  bri=255;shared.level=4;post({{"ec","1"}});assert(bri==255);pass(2);assert(bri==0&&rowNow==ROW_DAY&&has("\"sn\":-1"));light(20,15);assert(row(true,5,true)&&rowNow==ROW_NIGHT);light(20,4.7*60);assert(rowNow==ROW_NIGHT);light(20,20);assert(rowNow==ROW_LATE&&bri);light(800,30);assert(bri==0);
  post({{"ec","0"}});assert(bri==255&&shared.level==4&&shared.bulbs); // off: back to how it was
  // its own rows
  post({{"ps","0,2;1.1.0;1.3.1;1.2.0;600.1.5.1"},{"ec","1"}});pass(1);assert(row(true,1,false)&&has("\"ps\":\"0,2;1.1.0;1.3.1;1.2.0;600.1.5.1\"")&&has("\"ec\":1"));light(20,15);assert(row(true,3,true));light(20,100);assert(row(true,3,true));light(20,30);assert(row(true,2,false));
  // someone changes something: that stays until the next row. Changing the row itself counts at once, changing another one doesn't touch it
  post({{"bri","5"}});pass(60);assert(shared.level==5);leave(TURN_OFF);pass(60);assert(!bri);leave(TURN_ON);pass(5);assert(bri);post({{"ps","0,2;1.1.0;1.4.1;1.2.0;600.1.5.1"}});pass(5);assert(shared.level==5);post({{"ps","0,2;1.1.0;1.4.1;1.0.1;600.1.5.1"}});pass(5);assert(row(true,0,true));
  post({{"ps","0,2;1.1.0;1.4.1;1.0.0;600.1.5.1"}});pass(5);assert(!shared.bulbs);leave(NEXT_NIGHT);pass(1);assert(shared.bulbs); // the moon shows the night
  // wrong ones are refused
  for(const char*bad:{"","0","2,5;1.1.1;1.1.1;1.1.1;0.1.1.1","0,0;1.1.1;1.1.1;1.1.1;0.1.1.1","0,5;1.6.1;1.1.1;1.1.1;0.1.1.1","0,5;1.1.1;1.1.1;1.1.1","0,5;1.1.1;1.1.1;1.1.1;1440.1.1.1","0,5;1.1.1;1.1.1;1.1.1;9.1.1.1;9.1.1.1","0,5;1.1.1;1.1.1;1.1.1;9.1.1.1x","0,5;1.1.1;1.1.1;1.1.1;0.1.1.1;1.1.1.1;2.1.1.1;3.1.1.1;4.1.1.1;5.1.1.1;6.1.1.1"}){const String was=scheduleText();post({{"ps",bad}});assert(scheduleText()==was);}
  for(const char*bad:{"","1,0,0,1","1,3,100,1","1,0,100,3","1,0,20001,1","1,0,100,1x","1,0,100,3,4","1,0,100,3,96","1,0,100,3,15x","1,0,100,4,15","1,0,100,3,"}){post({{"bt",bad}});assert(batteryText()=="0,0,0,1");}
  post({{"bt","1,0,100,3,15"}});assert(batteryText()=="1,0,100,3,15"&&has("\"bt\":\"1,0,100,3,15\"")&&shared.battery.keep==15); // custom: 15% stays in it (Aharon, Jan 1)
  post({{"bt","1,0,100,1,15"}});assert(batteryText()=="1,0,100,1"&&!shared.battery.keep); // only custom keeps its own number
  post({{"bt","1,2,1005,0"}});assert(batteryText()=="1,2,1005,0"&&has("\"bt\":\"1,2,1005,0\""));
  light(800,30);assert(row(true,1,false));post({{"ec","0"}});
  // eco from the button: the same power save, by day and night, off by day. The rest of the rows stay
  post({{"ps","1,2;1.1.0;1.4.1;1.2.0;600.1.5.1"}});leave(SAVING_ECO);pass(2);assert(shared.saving==ECO&&!shared.schedule.timed&&!bri&&scheduleText()=="0,2;0.1.0;1.4.1;1.2.0;600.1.5.1");leave(SAVING_OFF);pass(1);assert(bri&&!shared.saving);
  // no sensor: it does nothing, and says so
  Wire.uvOn=false;pass(30);assert(uvNow<0);post({{"ec","1"}});pass(60);assert(bri&&has("\"sn\":-2"));post({{"ec","0"}});Wire.uvOn=true;pass(120);light(800,30);
  // a power loss late at night: it knows since when it is dark
  post({{"tm",std::to_string(NOW)},{"tz","-300"}});clockTime=0;{AsyncWebServerRequest q;q.a={{"tm","1800000000"},{"tz","-300"}};server.m.at("POST /menorah")(&q);pass(3);}assert(clockNow());
  post({{"ps","0,5;0.5.1;1.5.1;1.2.0;600.1.5.1"},{"ec","1"}});light(20,60);assert(rowNow==ROW_NIGHT);const uint32_t fell=shared.nightfallAt,at=clockNow();assert(fell&&at-fell<3600);
  auto again=[&](double hours){Wire.uvOn=false;pass(30);powerLoss(0);Wire.uvOn=true;findChips();evening=Evening();rowNow=-1;sinceNow=-2;AsyncWebServerRequest q;q.a={{"tm",std::to_string(at+(uint32_t)(hours*3600))},{"tz","-300"}};server.m.at("POST /menorah")(&q);bri=255;pass(3);};
  again(2);assert(shared.saving==ECO&&shared.nightfallAt==fell);light(20,15);assert(rowNow==ROW_NIGHT);again(6);light(20,15);assert(rowNow==ROW_LATE&&shared.level==2&&!shared.bulbs);again(40);light(20,15);assert(rowNow==ROW_NIGHT);light(800,30);post({{"ec","0"}});
  // every 24 hours: each round begins at nightfall, the night is 15 hours. With a delay it is still day until then
  post({{"md","2"},{"ps","0,5;0.5.1;1.5.1;1.3.1;600.1.5.1"},{"ec","1"}});pass(5);assert(rowNow==ROW_NIGHT);pass(4.9*HOUR,60000);assert(rowNow==ROW_NIGHT);pass(.2*HOUR,60000);assert(rowNow==ROW_LATE&&shared.level==3);pass(9.8*HOUR,60000);assert(bri);pass(.2*HOUR,60000);assert(!bri&&rowNow==ROW_DAY);pass(8.8*HOUR,60000);assert(!bri);pass(.2*HOUR,60000);assert(bri&&rowNow==ROW_NIGHT);
  post({{"dl","3"},{"md","1"}});post({{"md","2"},{"dl","3"}});pass(5);assert(!bri);pass(2.9*HOUR,60000);assert(!bri);pass(.2*HOUR,60000);assert(bri);
  // by date: nightfall is when the candles are lit. December 24, 2027 is a Friday
  auto clock=[&](uint32_t t){AsyncWebServerRequest q;q.a={{"tm",std::to_string(t)},{"tz","-300"}};server.m.at("POST /menorah")(&q);pass(3);};
  post({{"md","3"},{"tl","1050,960,1095"}});clock(1829682000-120);assert(rowNow==ROW_DAY&&!bri);clock(1829682000+60);assert(rowNow==ROW_NIGHT&&bri);clock(1829682000+6*3600);assert(rowNow==ROW_LATE);clock(1829682000+16*3600);assert(rowNow==ROW_DAY);
  // clock times, over midnight
  post({{"ps","1,5;0.5.1;1.5.1;1.3.1;360.0.5.1;1020.1.5.1;1320.1.2.0"}});clock(1829682000);assert(!bri&&has("\"lm\":960"));clock(1829682000+3600);assert(bri&&row(true,5,true));clock(1829682000+6*3600);assert(row(true,2,false));clock(1829682000+10*3600);assert(row(true,2,false));clock(1829682000+14*3600+60);assert(!bri);
  post({{"ec","0"}});assert(bri&&shared.level==4&&shared.bulbs);
  const uint32_t markWas=shared.resetMark;post({{"ec","1"}});pass(1);assert(!bri);post({{"reset","1"}});if(doInitBusses)doInitBusses=false;pass(1);assert(shared.resetMark&&shared.resetMark!=markWas);{const uint32_t m=shared.resetMark;post({{"reset","1"}});if(doInitBusses)doInitBusses=false;pass(1);assert(shared.resetMark!=m);} // a new mark at each hard reset: phones that stayed open lock again
  assert(bri&&!shared.saving&&scheduleText()=="0,5;0.5.1;1.5.1;1.5.1;360.0.5.1;1020.1.5.1;1320.1.2.1"&&!shared.battery.used);
  clockTime=0;shared.level=5;post({{"md","1"},{"sl","100"}});light(800,30);puts("power save ok");}
 // ---- while a tool is on, nothing gets lost
 {post({{"md","2"},{"ec","0"}});shared.night=3;pass(23.99*HOUR,60000);AsyncWebServerRequest q;for(int i=0;i<100;i++){q.a={{"s","0"},{"n","1"}};server.m.at("POST /tool")(&q);pass(1);}assert(toolOn()&&shared.night==4);pass(12);assert(!toolOn()&&shared.night==4);}
 post({{"md","2"},{"dl","5"},{"ec","1"}});powerLoss(0);assert(shared.nightMode==EVERY_24H&&shared.delay==5&&shared.saving==ECO&&shared.sunLevel==100);
 // ---- demo
 {post({{"md","0"},{"ec","0"},{"night","5"},{"fx","35"},{"c","112233,445566,778899"},{"sm","1"},{"on","1"}});pass(1);bri=255;Segment&seg=strip.s;const auto theme=[&]{return colorText();};
  post({{"dm","1"}});assert(shared.demo==1&&shared.before.effect==35&&toNumber(seg.mode)!=35);pass(6);assert(!shared.saveAt);
  std::vector<int>n(256);uint8_t was=0;int changes=0;configNeedsWrite=false;double total=0;
  while(shared.demo<=EFFECT_COUNT&&changes<EFFECT_COUNT){const uint8_t now=shared.demo,m=seg.mode;if(now!=was){n[m]++;assert(m!=9||true);changes++;was=now;}pass(.1,20);total+=.1;}
  for(auto&e:EFFECTS)assert(n[e.id]==1);assert(!configNeedsWrite); // every effect once, and nothing written to the memory chip
  printf("demo: %d effects, %.0f minutes a round\n",changes,total/60);
  for(int last=seg.mode,i=0;i<300;i++){pass(1,50);if(seg.mode!=last)last=seg.mode;}assert(shared.demo);
  {const int d=shared.demo,m=seg.mode;carryOut(TURN_OFF);pass(200);assert(shared.demo==d&&seg.mode==m);carryOut(TURN_ON);pass(60);assert(shared.demo!=d);} // off = pause
  menorah.addToConfig(cfg);assert(CFG["effect"]==DEMO&&CFG["before"]==35&&CFGS["theme"]=="112233,445566,778899"&&CFG["smooth"]==1);
  powerLoss(0);assert(shared.demo==1&&shared.before.effect==35&&shared.before.size==3&&shared.before.smooth);post({{"dm","0"}});assert(!shared.demo&&seg.mode==35&&theme()=="112233,445566,778899"&&shared.themeSmooth);
  post({{"dm","1"}});post({{"fx","18"}});assert(!shared.demo&&seg.mode==18&&theme()=="112233,445566,778899");
  post({{"dm","1"}});const int on=seg.mode;post({{"dm","0"},{"c","ff0000,00ff00"},{"sm","0"}});assert(!shared.demo&&seg.mode==on&&theme()=="ff0000,00ff00");
  post({{"mine","18,136,35"},{"fx","18"}});leave(EFFECT_NEXT);menorah.loop();assert(shared.demo);leave(EFFECT_NEXT);menorah.loop();assert(!shared.demo&&seg.mode==35);leave(EFFECT_BACK);menorah.loop();assert(shared.demo);
  menorah.onUpdateBegin(true);menorah.addToConfig(cfg);assert(CFG["effect"]==DEMO&&CFGS["theme"]=="ff0000,00ff00");shared.updating=false;powerLoss(0);assert(shared.demo&&shared.before.effect==35);
  post({{"dm","1"}});post({{"reset","1"}});if(doInitBusses)doInitBusses=false;pass(1);assert(!shared.demo&&seg.mode==18&&theme()=="ffb400,8c00ff");puts("demo ok");}
 // ---- favorites
 {Segment&seg=strip.s;auto theme=[]{return std::string(colorText().c_str());};post({{"mine","18,136,35,137"},{"fx","60"}});post({{"c","112233,445566"}});post({{"dm","1"},{"df","1"}});assert(shared.demo&&shared.favorites&&seg.mode==18&&theme()=="112233,445566"&&get().find("\"df\":1")!=std::string::npos);
  std::vector<int>order;std::vector<double>took;double t=0;int was=seg.mode;while(order.size()<6){pass(.1,20);t+=.1;if(seg.mode!=was){order.push_back(was);took.push_back(t);t=0;was=seg.mode;}}
  assert((order==std::vector<int>{18,35,137,18,35,137}));for(double x:took)assert(x>29&&x<90);printf("favorites: %.0f, %.0f and %.0f seconds\n",took[0],took[1],took[2]);assert(theme()=="112233,445566");
  post({{"c","aabbcc,ddeeff"}});leave(COLOR_A);pass(1);assert(shared.demo&&shared.favorites&&theme().substr(7)=="ddeeff"); // other colors: it goes on
  menorah.addToConfig(cfg);assert(CFG["effect"]==FAVORITES&&CFGS["theme"]==theme());powerLoss(0);assert(shared.favorites&&seg.mode==18&&shared.before.effect==60);
  post({{"dm","1"},{"df","0"}});assert(shared.demo&&!shared.favorites);const std::string mine="ddeeff";post({{"dm","1"},{"df","1"}});assert(shared.favorites&&theme().substr(7)==mine&&seg.mode==18);post({{"dm","0"}});assert(!shared.demo&&!shared.favorites&&seg.mode==60&&theme().substr(7)==mine);
  post({{"dm","1"},{"df","1"}});leave(EFFECT_NEXT);pass(1);assert(shared.demo&&!shared.favorites);leave(EFFECT_NEXT);pass(1);assert(!shared.demo&&seg.mode==35); // on from the one that showed: 18, then the demo, then 35
  post({{"dm","1"},{"df","1"}});post({{"mine","136"}});pass(120,50);assert(!shared.demo&&seg.mode==35);post({{"dm","1"},{"df","1"}});assert(shared.demo&&!shared.favorites); // no real effect left
  post({{"dm","0"}});post({{"mine","18,139,35"},{"fx","18"}});leave(EFFECT_NEXT);pass(1);assert(shared.favorites);menorah.onUpdateBegin(true);assert(shared.effect==FAVORITES);menorah.onUpdateBegin(false);pass(2);assert(shared.favorites&&theme().substr(7)==mine);
  post({{"reset","1"}});if(doInitBusses)doInitBusses=false;pass(1);assert(!shared.demo&&!shared.favorites&&seg.mode==18);puts("favorites ok");}
 // ---- the box buttons
 post({{"reset","1"}});if(doInitBusses){doInitBusses=false;}pass(1);const int*pin=nullptr;int PB[6];for(int i=0;i<6;i++)PB[i]=shared.pins[PIN_BUTTONS+i];(void)pin;
 auto hold=[&](std::vector<int>w,double sec){for(int i:w)PINLOW[PB[i]]=1;pass(sec,10);for(int i:w)PINLOW[PB[i]]=0;pass(.1,10);};auto lamp=[&](int i,double sec){pass(.2,20);int lo=255,hi=0;for(int k=0;k<sec*50;k++){pass(.02,20);lo=min(lo,PINOUT[PB[4+i]]);hi=max(hi,PINOUT[PB[4+i]]);}return std::make_pair(lo,hi);};
 const std::pair<int,int>OFF{0,0},SOLID{255,255};auto breathes=[&](int i){auto p=lamp(i,4);return p.first<20&&p.second>240;};
 auto bulbs=[&]{std::string o;for(int half=0;half<2;half++){strip.s.px.assign(722,0);menorah.handleOverlayDraw();std::string q;for(int k=0;k<9;k++)for(size_t i=0;i<pixels.size()&&i<722;i++)if(pixels[i].bulb&&NIGHT_OF_ARM[pixels[i].arm]==k&&strip.s.px[i])q+=char('0'+k);if(q.size()>o.size())o=q;pass(.5,10);}return o;};
 buildMap(0);shared.oneStrip=false;assert(shared.nightMode==AT_SUNSET&&lamp(0,1)==SOLID&&lamp(1,1)==OFF);
 hold({BOX_BLUE},.2);assert(shared.nightMode==BY_HAND&&lamp(0,1)==OFF);hold({BOX_BLUE},.2);assert(shared.nightMode==AT_SUNSET&&lamp(0,1)==SOLID);
 hold({BOX_BLUE},4);assert(shared.nightMode==EVERY_24H&&breathes(0));hold({BOX_BLUE},.2);assert(shared.nightMode==BY_HAND);hold({BOX_BLUE},3.2);assert(shared.nightMode==EVERY_24H);
 // the delay, right after that
 shared.night=5;assert(bulbs()=="0");for(int n=1;n<=8;n++){hold({BOX_GREEN},.2);assert(shared.delay==n&&bulbs()==std::string("012345678").substr(0,n+1));}hold({BOX_GREEN},.2);assert(!shared.delay&&!shared.saving);hold({BOX_GREEN},.2);hold({BOX_GREEN},.2);assert(shared.delay==2);
 pass(9,100);assert(shared.askDelay.running());pass(2,100);assert(!shared.askDelay.running()&&bulbs()=="012345");hold({BOX_GREEN},.2);assert(shared.delay==2&&shared.saving==ECO&&lamp(1,1)==SOLID);
 {justStarted=false;shared.anomalyKind=OVERCURRENT;const auto p=lamp(0,2),q=lamp(1,2);assert(p.first==0&&p.second==255&&q.first==0&&q.second==255);shared.anomalyKind=BRANCH_GONE;assert(lamp(1,1)==SOLID);shared.anomalyKind=ALL_NORMAL;}
 hold({BOX_GREEN},3.5);assert(shared.saving==ECO&&lamp(1,1)==SOLID);hold({BOX_GREEN},.2);assert(!shared.saving&&lamp(1,1)==OFF);hold({BOX_BLUE},.2);assert(!shared.delay&&shared.nightMode==BY_HAND);
 shared.level=5;std::string lv;for(int i=0;i<7;i++){hold({BOX_BRIGHTNESS},.1);lv+=std::to_string(shared.level);}assert(lv=="4321054");shared.night=7;hold({BOX_NIGHT},.1);assert(shared.night==8);hold({BOX_NIGHT},5);assert(shared.night==0);
 for(int i=0;i<4;i++){PINLOW[PB[BOX_NIGHT]]=i&1;pass(.01,10);}PINLOW[PB[BOX_NIGHT]]=0;pass(.2,10);assert(shared.night==0); // a bouncing contact
 // blue and green together
 post({{"ec","1"}});shared.night=6;hold({BOX_BLUE,BOX_GREEN},5);assert(shared.night==6&&shared.saving==ECO&&shared.nightMode==BY_HAND);
 PINLOW[PB[BOX_BLUE]]=PINLOW[PB[BOX_GREEN]]=1;pass(10.1,10);assert(shared.night==1&&!shared.saving&&shared.nightMode==AT_SUNSET);
 {int flashes=0;uint32_t last=0;for(int i=0;i<600;i++){pass(.01,10);strip.s.px.assign(722,0x112233);menorah.handleOverlayDraw();const uint32_t c=strip.s.px[5];if(c==0xFFFFFF&&last!=c)flashes++;last=c;}assert(flashes==5);}
 shared.night=3;PINLOW[PB[BOX_BLUE]]=PINLOW[PB[BOX_GREEN]]=0;pass(20,10);assert(shared.night==3&&shared.nightMode==AT_SUNSET&&!shared.saving);
 // clock battery empty
 {auto start=[]{MS=1000;justStarted=true;};auto flashes=[&](int i){return lamp(i,2)==std::make_pair(0,255);};auto has=[&](const char*t){return get().find(t)!=std::string::npos;};const uint8_t at=chipAt;const bool open=chipsOpen;const Chip wires=Wire;Wire=Chip();Wire.open=Wire.uvOn=Wire.meterOn=true;Wire.volts=9600;Wire.shunt=0;Wire.at=0x68;chipsOpen=true;chipAt=0x68;assert(findMeter());shared.seenCount=0;shared.flags=0;
  clockChip=CHIP_LOST_TIME;start();assert(flashes(0)&&flashes(1)&&has("303.2.0.0"));MS=181000;assert(lamp(0,1)==SOLID&&lamp(1,1)==OFF&&has("303.2.0.0"));
  clockChip=CHIP_NO_DATE;start();assert(!flashes(1)&&!has("303.")); // it runs, only the real time isn't known
  // someone has seen it: quiet, on every phone, also after a power loss. Another one is new again
  clockChip=CHIP_OK;start();shared.branches.deadBulbs=16;assert(flashes(1)&&has("203.2.0.16"));post({{"seen","203,101,x"}});pass(1,100);assert(!flashes(1)&&has("203.2.1.16")&&shared.seenCount==1);menorah.addToConfig(cfg);assert(CFGS["seen"]=="203.16");shared.seenCount=0;assert(flashes(1));readSeen(CFGS["seen"].c_str());start();assert(!flashes(1));
  shared.branches.deadBulbs=17;assert(flashes(1)&&has("203.2.0.17"));shared.branches.deadBulbs=16;pass(100);assert(has("203.2.1.16"));shared.branches.deadBulbs=0;pass(100);assert(shared.seenCount==1);pass(100);assert(!shared.seenCount); // over for 3 minutes: forgotten
  // a severe one can't be put away, and it doesn't stop after 3 minutes
  shared.flags=WRONG_VOLTAGE;pass(1);post({{"seen","101"}});pass(1000);assert(!shared.seenCount&&flashes(1)&&has("101.3.0.0"));shared.flags=0;pass(1);assert(!flashes(1));
  readSeen("999.1,203.70000,302.0");assert(!shared.seenCount||shared.seen[0].code!=999);shared.seenCount=0;Wire=wires;meter.at=0;meterLive=false;chipAt=at;chipsOpen=open;clockChip=NO_CHIP;puts("error levels ok");}
 // pins moved on the Advanced page: the old ones are free, the new ones work. And a pin that is still taken is tried again
 {const int was=PB[BOX_NIGHT];shared.pins[PIN_BUTTONS+BOX_NIGHT]=44;PINUSED[44]=true;pass(.1,10);assert(!PINUSED[was]);PINLOW[44]=1;pass(.1,10);assert(shared.night==3);PINLOW[44]=0;PINUSED[44]=false;pass(.1,10);PB[BOX_NIGHT]=44;hold({BOX_NIGHT},.1);assert(shared.night==4);shared.pins[PIN_BUTTONS+BOX_NIGHT]=-1;pass(.1,10);assert(!PINUSED[44]);}
 puts("box buttons ok");
 // ---- the size switch
 {const int P=shared.pins[PIN_SIZE_SWITCH];assert(P==14&&shared.sizeSwitch&&shared.size==0&&get().find("\"sw\":1")!=std::string::npos);
  PINLOW[P]=1;pass(5);assert(shared.size==0); // flipped while on: nothing
  auto restart=[&](int low){PINLOW[14]=low;const int8_t keep=shared.pins[PIN_SIZE_SWITCH];shared.pins[PIN_SIZE_SWITCH]=-1;menorah.loop();shared.pins[PIN_SIZE_SWITCH]=keep;pass(1);doInitBusses=false;pass(1);}; // reads it again, like a start
  restart(1);assert(shared.size==1&&shared.shape.height==72&&shared.model.sections==9);shared.adjust[8].more=5;restart(1);assert(shared.adjust[8].more==5);restart(0);assert(shared.size==0&&shared.shape.height==120&&shared.model.sections==10&&!shared.adjust[8].more);
  post({{"pins","5,6,7,8,9,10,17,18,21,38,1,2,3,4,13,47,48,11,12,-1"}});doInitBusses=false;pass(1);assert(!shared.sizeSwitch&&get().find("\"sw\":0")!=std::string::npos);post({{"ft","6"}});doInitBusses=false;pass(1);assert(shared.size==1);post({{"reset","1"}});doInitBusses=false;pass(1);assert(shared.size==1&&!shared.sizeSwitch&&shared.pins[PIN_SIZE_SWITCH]==-1&&shared.pins[0]==5);
  int8_t p[PARTS];assert(readPins("5,6,7,8,9,10,17,18,21,38,1,2,3,4,13,47,48,11,12",p)&&p[19]==14);assert(readPins("14,6,7,8,9,10,17,18,21,38,1,2,3,4,13,47,48,11,12",p)&&p[19]==-1);assert(!readPins("5,6,7",p));
  assert(readPins("5,6,7,8,9,10,17,18,21,38,1,2,3,4,13,47,48,11,12,14",p)&&p[19]==14&&p[20]==44);assert(readPins("5,6,7,8,9,10,17,18,21,38,1,2,3,4,13,47,48,11,12,44",p)&&p[20]==-1); // saved before the spare switch
  // the spare DIP switch: read at the start like the size switch, changes nothing yet (Aharon, Jan 1)
  {post({{"pins","5,6,7,8,9,10,17,18,21,38,1,2,3,4,13,47,48,11,12,14,44"}});doInitBusses=false;pass(1);assert(shared.spareSwitch==0&&get().find("\"d2\":0")!=std::string::npos);
   const int size=shared.size;PINLOW[44]=1;pass(5);assert(shared.spareSwitch==0);restart(PINLOW[14]);assert(shared.spareSwitch==1&&shared.size==size&&get().find("\"d2\":1")!=std::string::npos);
   PINLOW[44]=0;post({{"reset","1"}});doInitBusses=false;pass(1);assert(shared.spareSwitch==0);
   post({{"pins","5,6,7,8,9,10,17,18,21,38,1,2,3,4,13,47,48,11,12,14,-1"}});doInitBusses=false;pass(1);assert(shared.spareSwitch==-1&&get().find("\"d2\":-1")!=std::string::npos);puts("spare switch ok");}
  // the lower part of the 10 ft stem has no bulb and starts at pixel 0. The top has one, and so has the stem of the 6 ft
  const Model a=modelOf(PRESETS[0]),b=modelOf(PRESETS[1]);assert(!a.s[8].bulb&&!a.s[8].tipFirst&&a.s[9].bulb&&b.s[8].bulb&&b.sections==9);puts("size switch ok");}
 // ---- two changes before the loop comes by: both count, whoever left them
 {auto send=[](std::map<std::string,std::string>m){AsyncWebServerRequest q;q.a=m;server.m.at("POST /menorah")(&q);}; // without the loop
  Change c;c.size=1;c.bySwitch=true;leaveChange(c);send({{"night","3"},{"bri","2"}});send({{"ft","10"}});send({{"night","4"},{"seen","203"}});send({{"seen","302"},{"dm","1"},{"df","1"}});
  Change got;assert(nextChange(got)&&!nextChange(got));assert(got.size==1&&got.bySwitch&&got.night==4&&got.level==2&&got.seenCount==2&&got.seen[0]==203&&got.seen[1]==302&&got.demo==1&&got.favorites&&got.on==-1&&!got.reset);
  send({{"night","3"},{"wn","Shop"},{"wp","12345678"}});send({{"reset","1"}});send({{"bri","1"}});assert(nextChange(got)&&got.reset&&got.night==-1&&got.wifi==-1&&got.level==1);
  leaveChange(c);send({{"reset","1"}});assert(nextChange(got)&&got.reset&&got.size==1&&got.bySwitch);puts("changes together ok");}
 // ---- locks. The hard reset on the box still works, and takes them off
 {shared.pins[PIN_SIZE_SWITCH]=-1;post({{"ec","0"},{"md","1"}});shared.night=3;for(int i=0;i<4;i++)PB[i]=shared.pins[PIN_BUTTONS+i];pass(1);
  uint32_t seq=1;auto press=[&](uint8_t code){uint8_t m[13]={0x81,uint8_t(seq++),9,0,0,0x20,code,1,90,1,2,3,4},from[6]={1,2,3,4,5,6};assert(menorah.onEspNowMessage(from,m,13));pass(.1);};
  press(3);assert(shared.night==4);post({{"lr","1"},{"lb","1"}});assert(get().find("\"lr\":1,\"lb\":1")!=std::string::npos);const uint32_t heard=pressCount;for(int c:{1,2,3,8,9,16,17,18,19,20,21,22})press(c);assert(shared.night==4&&bri==255&&pressCount==heard+12);
  const uint8_t lv=shared.level;hold({BOX_BLUE},.2);hold({BOX_BLUE},4);hold({BOX_GREEN},.2);hold({BOX_GREEN},4);hold({BOX_BRIGHTNESS},.2);hold({BOX_NIGHT},.2);hold({BOX_BLUE,BOX_GREEN},5);assert(shared.night==4&&shared.level==lv&&shared.nightMode==AT_SUNSET&&!shared.saving);
  powerLoss(0);doInitBusses=false;pass(1);assert(shared.lockRemotes&&shared.lockBox);for(int i=0;i<4;i++)PB[i]=shared.pins[PIN_BUTTONS+i];
  hold({BOX_BLUE,BOX_GREEN},11);doInitBusses=false;pass(1);assert(shared.night==1&&!shared.lockRemotes&&!shared.lockBox);press(3);hold({BOX_NIGHT},.2);assert(shared.night==3);puts("locks ok");}
 // ---- new firmware: what was on is saved, not the lights that WLED takes apart
 {post({{"fx","60"},{"c","102030,405060,708090"}});menorah.onUpdateBegin(true);strip.s.mode=0;strip.s.colors[0]=strip.s.colors[1]=0;pass(20);menorah.addToConfig(cfg);assert(CFG["effect"]==60&&CFGS["theme"]=="102030,405060,708090");shared.updating=false;shared.started=true;puts("update ok");}
 // ---- an update that breaks off: WLED doesn't start again, so the menorah has to go on by itself
 {pass(1);post({{"fx","60"},{"c","102030,405060,708090"}});pass(1);menorah.onUpdateBegin(true);strip.s.mode=0;strip.s.colors[0]=0;pass(20);assert(strip.s.mode==0);menorah.onUpdateBegin(false);pass(2);assert(shared.started&&!shared.updating&&strip.s.mode==60&&strip.s.colors[0]==0x102030);post({{"fx","18"}});pass(1);assert(strip.s.mode==18);
  menorah.onUpdateBegin(false);pass(1);assert(strip.s.mode==18); // twice doesn't matter
  menorah.onUpdateBegin(true);strip.s.mode=0;strip.s.colors[0]=0;post({{"fx","1"}});pass(3);assert(strip.s.mode==0);menorah.onUpdateBegin(false);pass(2);assert(strip.s.mode==1&&strip.s.colors[0]==0x102030);
  // presses from while it came in are not carried out all at once after it. What happened by itself is, and it finds room between them
  {shared.night=2;menorah.onUpdateBegin(true);for(int i=0;i<3;i++)leave(NEXT_NIGHT,BY_REMOTE);leave(SUNSET);leave(TURN_OFF,BY_BOX);menorah.onUpdateBegin(false);const bool on=bri;shared.dark=false;pass(2);assert(shared.night<=3&&shared.dark&&(bool)bri==on);
  shared.dark=false;shared.night=2;shared.level=5;for(int i=0;i<8;i++)leave(DIMMER,BY_REMOTE);leave(DIMMER,BY_REMOTE);leave(STARTS_DARK);pass(1);assert(shared.dark&&shared.level==0&&stepsIn==stepsOut);shared.dark=false;shared.level=5;}
  puts("broken update ok");}
 // ---- how far an update is
 {auto up=[]{AsyncWebServerRequest r;server.m.at("/updating")(&r);return r.r.body;};assert(up()=="{\"p\":-1}");Update.on=true;assert(up()=="{\"p\":-1}");Update.all=1375776;assert(up()=="{\"p\":0}");Update.got=688000;assert(up()=="{\"p\":50}");Update.got=Update.all;assert(up()=="{\"p\":100}");Update.on=false;puts("update progress ok");}
 // ---- WLED's phone apps find it
 {assert(std::string(serverDescription)=="Beams of Light Menorah"&&!MDNS.begins);apActive=true;pass(5);assert(MDNS.begins==1&&MDNS.called=="wled-a1b2c3 http wled mac=f412faa1b2c3");
  MDNS.end();lastReconnectAttempt=9;pass(5);assert(MDNS.begins==2);HOMEWIFI=true;pass(5);interfacesInited=true;pass(5);assert(MDNS.begins==2);interfacesInited=HOMEWIFI=false;pass(5);assert(MDNS.begins==3);puts("phone apps ok");}
 // ---- the customer's Wi-Fi
 {AIR={{"Shop","12345678"},{"Free",""},{"a\"b\\c","12345678"}};auto wi=[&](const char*t){return get().find(t)!=std::string::npos;};auto saved=[&]{return std::string(multiWiFi[0].clientSSID)+"/"+multiWiFi[0].clientPass;};
  assert(wi("\"wi\":0,\"wn\":\"\",\"wa\":\"\"}"));configNeedsWrite=false;WiFi.scan=WIFI_SCAN_RUNNING;post({{"wn","Shop"},{"wp","wrong1234"}});pass(2);assert(!WiFi.begins&&wi("\"wi\":1,\"wn\":\"Shop\""));WiFi.scan=3;pass(5);assert(WiFi.begins==1&&shared.homeWifi==HOME_JOINING);
  pass(7);assert(wi("\"wi\":4,\"wn\":\"Shop\",\"wa\":\"\"")&&saved()=="/"&&!joining.pass[0]);
  post({{"wn","Gone"},{"wp","12345678"}});pass(14);assert(shared.homeWifi==HOME_NOT_FOUND&&saved()=="/");DEAD=true;post({{"wn","Shop"},{"wp","12345678"}});pass(20);assert(shared.homeWifi==HOME_JOINING);pass(7);assert(shared.homeWifi==HOME_FAILED&&saved()=="/");DEAD=false;
  {AsyncWebServerRequest q;q.a={{"s","0"},{"n","1"}};configNeedsWrite=false;shared.saveAt=0;post({{"wn","Shop"},{"wp","12345678"}});for(int i=0;i<5;i++){server.m.at("POST /tool")(&q);pass(2);assert(toolOn()&&!configNeedsWrite);}assert(shared.homeWifi==HOME_ON);pass(12);assert(!toolOn()&&configNeedsWrite);post({{"wn",""}});pass(8);} // joined while a tool has a longer line: saved after it
  configNeedsWrite=false;post({{"wn","Shop"},{"wp","12345678"}});pass(2);assert(wi("\"wi\":2,\"wn\":\"Shop\",\"wa\":\"192.168.1.50\"}")&&saved()=="Shop/12345678"&&configNeedsWrite&&!joining.pass[0]&&!wi("12345678"));
  WiFi.on="";pass(2);assert(wi("\"wi\":3,\"wn\":\"Shop\""));WiFi.on="Shop";pass(2);assert(shared.homeWifi==HOME_ON);
  post({{"wn","Free"},{"wp",""}});pass(2);assert(saved()=="Free/"&&WiFi.on=="Free");post({{"wn",""}});pass(2);assert(shared.homeWifi==HOME_NONE&&saved()=="/"&&WiFi.on.empty());
  post({{"wn","a\"b\\c"},{"wp","12345678"}});pass(2);assert(wi("\"wn\":\"a\\u0022b\\u005cc\""));
  for(auto&b:std::vector<std::pair<std::string,std::string>>{{"Shop","short"},{std::string(33,'x'),"12345678"},{"Shop",std::string(65,'x')}}){AsyncWebServerRequest r;r.a["wn"]=b.first;r.a["wp"]=b.second;server.m.at("POST /menorah")(&r);assert(r.r.code==400);}pass(2);assert(shared.homeWifi==HOME_ON);
  post({{"reset","1"}});doInitBusses=false;pass(2);assert(shared.homeWifi==HOME_NONE&&saved()=="/");puts("home Wi-Fi ok");}
 // ---- UV sensor and power meter
 {const uint8_t was=shared.night;Wire=Chip();Wire.uvOn=Wire.meterOn=true;Wire.at=0x68;shared.pins[PIN_CLOCK]=-1;findChips();assert(!PINUSED[11]&&uvNow==-1);shared.pins[PIN_CLOCK]=11;findChips();assert(uvLive&&meter.at==0x40&&chipAt==0x68&&Wire.setup==0x4327);
  auto has=[&](const char*t){return get().find(t)!=std::string::npos;};assert(has("\"uv\":-1")&&has("\"mv\":-1"));post({{"sl","0"}});Wire.uv=700123;Wire.light=1500;Wire.volts=9600;Wire.shunt=2720;pass(5);assert(uvNow==700123&&lightNow==300&&has("\"uv\":700123,\"lx\":300,\"mv\":12000,\"ma\":3400,\"mm\":3400"));
  Wire.shunt=-1600&0xFFFF;pass(3);assert(meter.milliAmps==2000&&meter.most==3400);post({{"sr","50"}});pass(3);assert(meter.milliAmps==800);post({{"sr","0"}});assert(shared.shunt==50);menorah.addToConfig(cfg);powerLoss(0);assert(shared.shunt==50);post({{"sr","20"}});
  Wire.meterOn=false;Wire.uvOn=false;pass(20);assert(!uvLive&&!meter.at&&has("\"uv\":-1,\"lx\":-1,\"mv\":-1")&&clockChip);Wire.meterOn=Wire.uvOn=true;pass(70);assert(uvLive&&meter.at&&uvNow==700123); // the plug fell out and is back
  shared.night=was;puts("UV sensor and power meter ok");}
 // ---- the MOSFET pin is ours, WLED never has it once the loop runs
 {Wire.shunt=0;pass(1);bri=255;pass(2,20);assert(rlyPin==-1&&powerPin==1&&PINUSED[1]&&PINOUT[1]==HIGH&&stripsOn());shared.pins[PIN_POWER]=43;pass(1,20);assert(powerPin==43&&!PINUSED[1]&&PINUSED[43]&&PINOUT[43]==HIGH);bri=0;pass(1,20);assert(PINOUT[43]==LOW&&strip.quiet&&!stripsOn());shared.pins[PIN_POWER]=1;pass(1,20);assert(powerPin==1&&PINOUT[1]==LOW);
  shared.pins[PIN_POWER]=-1;bri=255;pass(1,20);assert(powerPin==-1&&!PINUSED[1]&&stripsOn()&&!strip.quiet);shared.pins[PIN_POWER]=1;pass(1,20);assert(powerPin==1&&rlyPin==-1&&PINOUT[1]==HIGH);puts("power switch pin ok");}
 // ---- the clock chip, both kinds
 {assert(dayOf(1970,1,1)==0&&dayOf(2026,12,4)==20791&&FIRST_CANDLE[0]==20791);for(int32_t d=0;d<60000;d+=7){int y,m,n;dateOf(d,y,m,n);assert(dayOf(y,m,n)==d);}{int y,m,n;dateOf(dayOf(2028,2,29),y,m,n);assert(y==2028&&m==2&&n==29);}
  Wire=Chip();shared.pins[PIN_CLOCK]=-1;findChips();shared.pins[PIN_CLOCK]=11;shared.pins[PIN_CLOCK+1]=12;findChips();assert(clockChip==NO_CHIP&&get().find("\"ck\":0")!=std::string::npos&&!PINUSED[11]); // none connected: the pins are free again
  auto replug=[&]{shared.pins[PIN_CLOCK]=-1;findChips();shared.pins[PIN_CLOCK]=11;clockTime=0;findChips();};
  const uint32_t T=dayOf(2027,12,31)*86400UL+23*3600+59*60+50;
  {Wire.at=0x68;Wire.reg[15]=0x80;setClock(T,"a test");assert(clockLive);findChips();leaveLookAgain();findChips();assert(clockChip!=NO_CHIP&&clockLive);Wire.at=0;pass(200);assert(clockChip==NO_CHIP&&clockLive&&clockNow()>T);Wire.at=0x68;pass(70);assert(clockChip!=NO_CHIP&&clockLive&&clockNow()>T);} // its wires fell off and are back
  for(int a:{0x68,0x51}){Wire=Chip();Wire.at=a;Wire.reg[a==0x68?15:2]=0x80;const auto empty=[&]{Wire.reg[a==0x68?15:2]|=0x80;};
   // the first start ever: it gets a made-up date. Lost after that: the battery. A new battery: fine at the next start, without a phone
   shared.clockWasSet=false;replug();assert(clockChip==CHIP_NO_DATE&&!clockNow()&&shared.clockWasSet&&Wire.reg[a==0x68?6:8]==1);replug();assert(clockChip==CHIP_NO_DATE&&!clockNow());empty();replug();assert(clockChip==CHIP_LOST_TIME&&!clockNow());replug();assert(clockChip==CHIP_NO_DATE);empty();replug();assert(clockChip==CHIP_LOST_TIME&&!clockNow()&&PINUSED[11]&&PINUSED[12]);
   setClock(T,"a test");assert(Wire.reg[a==0x68?0:2]==0x50&&Wire.reg[a==0x68?5:7]==0x12&&Wire.reg[a==0x68?6:8]==0x27&&Wire.reg[a==0x68?4:5]==0x31);replug();assert(clockChip==CHIP_OK&&clockNow()==T&&get().find("\"ck\":2")!=std::string::npos);
   clockTime+=100;pass(3601);assert(clockNow()<=T+1);} // once an hour the chip is asked again
  Wire.reg[7]=0x13;replug();assert(clockChip==CHIP_LOST_TIME&&!clockNow());puts("clock chip ok");} // month 13: nonsense
 // ---- the 24-hour timer goes on through a power loss with a chip that only has its made-up date, and keeps its place when the real time comes (Aharon, Jan 1)
 {Wire=Chip();Wire.at=0x68;Wire.reg[15]=0x80;shared.clockWasSet=false;knowTime(0);shared.pins[PIN_CLOCK]=-1;findChips();shared.pins[PIN_CLOCK]=11;shared.pins[PIN_CLOCK+1]=12;findChips();
  assert(clockChip==CHIP_NO_DATE&&!clockLive&&steadyNow()>=MADE_UP&&steadyNow()<REAL_FROM);
  // the plug out for some hours: the memory is gone, the chip went on by that much. This chip doesn't run by itself, so it gets the time it would have
  auto restart=[&](double hours,bool empty=false,uint32_t was=0){if(!was)was=steadyNow();menorah.addToConfig(cfg);cfgHas=true;shared=Shared();knowTime(0);madeUpTime=0;stepsIn=stepsOut=0;MS+=1000;
   writeChip(was+(uint32_t)(hours*3600));if(empty)Wire.reg[15]|=0x80;leaveLookAgain();menorah.readFromConfig(cfg);menorah.setup();menorah.loop();};
  shared.night=1;post({{"md","0"}});post({{"md","2"}});pass(10*HOUR,60000);assert(shared.night==1);
  restart(5);assert(!clockLive&&clockChip==CHIP_NO_DATE&&shared.night==1&&shared.nightMode==EVERY_24H);
  pass(8.9*HOUR,60000);assert(shared.night==1);pass(.2*HOUR,60000);assert(shared.night==2); // 10 + 5 + 9 = 24
  pass(5*HOUR,60000);post({{"tm",std::to_string(NOW)}});assert(clockLive&&clockChip==CHIP_OK&&steadyNow()/10==NOW/10);pass(10); // the first real time: saved again in real time
  restart(2);assert(clockLive&&clockChip==CHIP_OK&&shared.night==2);pass(16.7*HOUR,60000);assert(shared.night==2);pass(.4*HOUR,60000);assert(shared.night==3); // 5 + 2 + 17 = 24
  pass(3*HOUR,60000);restart(1,true);assert(clockChip==CHIP_LOST_TIME&&!steadyNow());pass(23.9*HOUR,60000);assert(shared.night==3);pass(.2*HOUR,60000);assert(shared.night==4); // the battery: from the start again
  pass(1*HOUR,60000);restart(1,false,MADE_UP);assert(clockChip==CHIP_NO_DATE&&!clockLive&&shared.night==4);pass(23.9*HOUR,60000);assert(shared.night==4);pass(.2*HOUR,60000);assert(shared.night==5); // a new made-up count, and the saved one was from the count before: no harm
  post({{"md","0"}});Wire=Chip();shared.pins[PIN_CLOCK]=-1;findChips();shared.pins[PIN_CLOCK]=11;knowTime(0);madeUpTime=0;puts("24-hour timer with the chip ok");}
 // ---- by date
 {Wire=Chip();shared.pins[PIN_CLOCK]=-1;findChips();clockTime=0;shared.zone=NO_ZONE;auto at=[&](int y,int m,int d,int h,int min){return dayOf(y,m,d)*86400UL+(h+5)*3600UL+min*60;}; // Detroit
  auto phone=[&](uint32_t t){post({{"tm",std::to_string(t)},{"tz","-300"}});pass(1);};
  auto night=[&](int y,int m,int d,int h,int min){return nightByDate(dayOf(y,m,d)*1440+h*60+min);};
  // 2027: first candle Friday December 24. Friday 16:00, Saturday 18:15, others 17:30
  assert(night(2027,12,24,15,59)==0&&night(2027,12,24,16,0)==1&&night(2027,12,25,18,14)==1&&night(2027,12,25,18,15)==2&&night(2027,12,26,17,29)==2&&night(2027,12,26,17,30)==3&&night(2027,12,27,3,0)==3);
  assert(night(2027,12,31,15,59)==7&&night(2027,12,31,16,0)==8&&night(2028,1,20,1,0)==8&&night(2028,3,1,1,0)==0&&night(2028,12,12,17,29)==0&&night(2028,12,12,17,30)==1&&night(2026,1,1,20,0)==0&&night(2125,12,28,23,0)==8);
  shared.night=5;turnLights(true);post({{"md","3"}});pass(2);assert(shared.nightMode==BY_DATE&&shared.night==5); // it doesn't know the time yet
  assert(get().find("\"nx\":0,\"nc\":0")!=std::string::npos);phone(at(2027,12,24,15,30));assert(shared.night==0&&shared.zone==-300);assert(get().find("\"nx\":"+std::to_string(at(2027,12,24,16,0))+",\"nc\":1")!=std::string::npos);
  turnLights(false);pass(29*60);assert(shared.night==0&&!bri);pass(2*60);assert(shared.night==1&&bri);pass(26.3*3600);assert(shared.night==2);
  post({{"night","6"}});pass(5);assert(shared.night==6);pass(23.5*3600);assert(shared.night==3); // changed by hand: right again at the next candle
  post({{"tl","1200,960,1095"}});pass(2);assert(shared.night==2);post({{"tl","1050,960"}});post({{"tl","1050,960,1440"}});pass(2);assert(shared.lightAt[0]==1200);post({{"tl","1050,960,1095"}});pass(2);assert(shared.night==3);
  post({{"dl","3"}});assert(!shared.delay);pass(9);menorah.addToConfig(cfg);powerLoss(0);assert(shared.nightMode==BY_DATE&&shared.night==3&&shared.zone==-300&&shared.lightAt[2]==1095);turnLights(false);phone(at(2027,12,30,12,0));assert(shared.night==6&&!bri); // catches up, and that alone doesn't turn the lights on
  phone(at(2028,1,3,12,0));assert(shared.night==8);phone(at(2028,3,3,12,0));assert(shared.night==0);{int n=5;assert(!nextLighting(dayOf(2125,12,30)*1440,n)&&!n);}phone(at(2099,12,20,12,0));
  post({{"md","0"}});pass(1);shared.night=4;phone(at(2027,12,24,20,0));assert(shared.night==4);puts("by date ok");}
 // ---- the time from the internet
 {const uint32_t T=1829700000;Wire=Chip();Wire.at=0x68;shared.pins[PIN_CLOCK]=-1;findChips();shared.pins[PIN_CLOCK]=11;findChips();assert(ntpEnabled);auto phone=[&](uint32_t t){AsyncWebServerRequest q;q.a={{"tm",std::to_string(t)},{"tz","-300"}};server.m.at("POST /menorah")(&q);pass(1);};
  phone(T);assert(clockNow()/10==T/10&&clockChip);toki={T+500,MS,TOKI_TS_NTP};ntpLastSyncTime=MS;pass(1);assert(clockNow()/10==(T+500)/10&&readChip()/10==(T+500)/10); // the chip has it too
  phone(T+9000);assert(clockNow()<T+600);pass(25*HOUR,60000);phone(T+200000);assert(clockNow()/10==(T+200000)/10); // the phone counts again after a day
  toki.t=T+900000;toki.at=MS;ntpLastSyncTime=MS-300000;pass(1);assert(clockNow()<T+200100);toki.s=0;ntpLastSyncTime=MS;pass(1);assert(clockNow()<T+200100);puts("internet time ok");} // the server wasn't found
 // ---- the log on the chip
 {auto book=[]{AsyncWebServerRequest r;server.m.at("/logbook")(&r);assert(r.r.h["Cache-Control"]=="no-store");return r.r.body;};
  auto has=[&](const char*t){const bool y=book().find(t)!=std::string::npos;if(!y)fprintf(stderr,"not in the log: %s\n%s\n",t,book().c_str());return y;};
  auto count=[&](const char*t){int n=0;const std::string b=book();for(size_t i=0;(i=b.find(t,i))!=std::string::npos;i++)n++;return n;};
  auto restart=[&](esp_reset_reason_t why){RESET=why;powerLoss(0);}; // the RTC memory stays
  auto wipe=[]{FILES.clear();unsaved.used=0;unsaved.check=checkOf(unsaved);unsavedSince=0;};
  assert(FILES[LOG_NOW].size()<=LOG_FILE+2000&&FILES[LOG_OLD].size()<=LOG_FILE+2000);assert(FILES.count(LOG_NOW)+FILES.count(LOG_OLD)==2);printf("all tests above: %zu + %zu bytes of log, written %d times\n",FILES[LOG_OLD].size(),FILES[LOG_NOW].size(),fileWrites);
  // plugged in without the time, then a phone comes
  wipe();unsaved.magic=0;restart(ESP_RST_POWERON);assert(has("==== START    plugged in, or the reset button (1). Firmware test, board nano a1b2c3")&&has("+      0:00:00")&&!count("before."));pass(70);assert(has("settings      lights ")&&has("effect ")&&has("health        runs 0 h. Memory free 150000"));
  AsyncWebServerRequest q;q.a={{"tm","1829682000"},{"tz","-300"}};server.m.at("POST /menorah")(&q);pass(3);assert(has("clock         knows the time now, 7")&&has("clock         the time from a phone, it didn't know it before"));assert(has("2027-12-24 16:00:0"));
  // who did what
  shared.night=2;shared.level=5;pass(10);uint8_t from[6]={1,2,3,0xAB,0xCD,0xEF};uint8_t n=1;auto press=[&](int code){uint8_t m[13]={0x81,n++,77,0,0,0x20,(uint8_t)code,1,90,1,2,3,4};menorah.onEspNowMessage(from,m,13);pass(1);};
  press(B_MOON);assert(has("remote abcdef next night: night 2 > 3\n"));press(B_UP);assert(has("remote abcdef brighter\n"));
  leave(DIMMER_ROUND,BY_BOX);pass(1);assert(has("box           brightness: brightness 100% > 80%\n"));
  for(int v:{0,1,2,3})post({{"bri",std::to_string(v)}});post({{"fx","140"}});pass(3);assert(has("page          brightness 80% > 60%, effect ")&&has(" > Ball pit (140)"));assert(count("page   ")==1);
  post({{"lr","1"}});pass(3);press(B_MOON);assert(shared.night==3&&has("remote abcdef ignored, remotes are locked. Button Moon, code 3, 13 bytes"));post({{"lr","0"}});pass(3);
  for(int i=0;i<100;i++)press(77);assert(count("a button we don't know")<13);pass(700);press(77);assert(has("more like the next one were left out")); // a flood doesn't push out the rest
  strip.getMainSegment().speed=12;pass(12);assert(has("other         speed "));
  post({{"dm","1"}});pass(300);assert(has(" > DEMO (136)"));const int lines=count("\n");pass(3000);assert(count("\n")<=lines+2);post({{"dm","0"}});pass(3); // the demo is one line, not one for each effect
  // Wi-Fi: never the name or the password
  AIR={{"SecretShop","Secret-1234"}};post({{"wn","SecretShop"},{"wp","Wrong-1234"}});pass(30);assert(has("home Wi-Fi    wrong password"));post({{"wn","SecretShop"},{"wp","Secret-1234"}});pass(30);assert(has("home Wi-Fi    joined, -61 dBm"));assert(!count("Secret")&&!count("Wrong-"));
  // a hard reset keeps it, and is in it
  pass(20);const std::string before=book();post({{"reset","1"}});pass(20);assert(book().substr(0,before.size())==before&&has("page          HARD RESET: "));
  // a crash loses nothing, also what was not in the file yet
  press(B_MOON);assert(unsaved.used);const std::string kept=book();crash={CRASH_MAGIC,2,{0x42001234,0x4200ABCD},"LoadProhibited"};restart(ESP_RST_PANIC);assert(has("CRASH         LoadProhibited, at 42001234 4200abcd\n"));restart(ESP_RST_PANIC);assert(count("LoadProhibited")==1);assert(book().substr(0,kept.size())==kept&&has("==== START    CRASH (4). It ran 1:"));
  restart(ESP_RST_BROWNOUT);assert(has("THE VOLTAGE DROPPED TOO LOW (9)"));
  unsaved.text[0]^=1;unsaved.used=9;restart(ESP_RST_POWERON);assert(unsaved.used<300); // nonsense in the memory
  // an update that breaks off
  pass(6);menorah.onUpdateBegin(true);menorah.loop();assert(!unsaved.used&&has("update        new firmware is coming in"));menorah.onUpdateBegin(false);pass(2);assert(has("update        BROKE OFF"));
  // an update: the next start says from which version
  {FILES[LOG_VERSION]="0.0.1";restart(ESP_RST_SW);assert(has("update        the firmware is new: 0.0.1 > test\n")&&FILES[LOG_VERSION]=="test");restart(ESP_RST_SW);assert(count("the firmware is new")==1);}
  // lines left by other parts: in the order they came, with the numbers of that moment, and none lost in silence. And all of it on the USB cable too
  {for(int i=0;i<5;i++)leaveLog("power","left %d",i);leaveNote(NOTE_POWER,"a note");leaveNote(NOTE_CHECK,"another note");pass(1);const std::string b=book();size_t at=0;for(int i=0;i<5;i++){char t[16];snprintf(t,sizeof(t),"left %d\n",i);at=b.find(t,at);assert(at!=std::string::npos);}assert(b.find("power         a note\n",at)!=std::string::npos&&has("check         another note\n"));
   for(int i=0;i<LOG_WAITING+4;i++)leaveLog("power","burst %d",i);pass(1);assert(has("4 lines were left out here")&&count("burst ")==LOG_WAITING);
   leaveLog("power","late");MS+=3000;pass(1);assert(has("power         late (4.0 s ago)\n"));
   Serial.out.clear();Serial.room=10;leaveLog("power","on the cable");pass(1);assert(Serial.out.size()<=20);Serial.room=1<<20;pass(1);assert(Serial.out.find("power         on the cable\n")!=std::string::npos);
   serialCanTX=false;Serial.out.clear();leaveLog("power","pins taken");pass(1);assert(Serial.out.empty()&&has("pins taken"));serialCanTX=true;puts("lines from other parts, and the cable, ok");}
  // more detail: from the page, for 24 hours, then off by itself
  {post({{"ld","1"}});pass(2);assert(detailed()&&has("log           more detail: on, for 24 hours"));AsyncWebServerRequest g;server.m.at("/menorah")(&g);assert(g.r.body.find("\"ld\":8639")!=std::string::npos);
   pass(24*3600+5,60000);assert(!detailed()&&has("more detail: ended by itself"));post({{"ld","1"}});pass(1);post({{"ld","0"}});pass(1);assert(has("more detail: off")&&count("ended by itself")==1);puts("more detail ok");}
  // the sensor recorder: two files at most, the oldest goes, and it ends by itself after 24 hours
  {post({{"rec","15"},{"re","1"}});pass(2);assert(rec.mask==15&&has("recorder      on for 24 hours: voltage, current, UV and light, chip temperature, every 1 s"));
   for(size_t i=0;i<REC_FILE/25*2+2000;i++)pass(1);assert(FILES.count(REC_OLD)&&FILES[REC_NOW].size()<=REC_FILE+1100&&FILES[REC_OLD].size()<=REC_FILE+1100);
   AsyncWebServerRequest c;c.a["csv"]="1";server.m.at("/record")(&c);const size_t lines=std::count(c.r.body.begin(),c.r.body.end(),'\n');assert(lines>REC_FILE/25&&lines<REC_FILE/25*2+100);
   pass(24*3600,60000);assert(!rec.mask&&has("recorder      off by itself, after 24 hours"));puts("the sensor recorder, files and its end, ok");}
  // the chip is full: goes on, and never writes past its memory
  FSFULL=true;for(int i=0;i<200;i++){leave(NEXT_NIGHT,BY_BOX);pass(1);}assert(unsaved.used<=sizeof(unsaved.text));FSFULL=false;pass(30);assert(!unsaved.used);
  // two files, never more, and the end is always there
  for(size_t i=0;i<LOG_FILE/20;i++){leave(NEXT_NIGHT,BY_BOX);pass(1);}assert(FILES.count(LOG_NOW)+FILES.count(LOG_OLD)==2&&FILES[LOG_NOW].size()<LOG_FILE+2000&&FILES[LOG_OLD].size()<LOG_FILE+2000&&book().size()>LOG_FILE);assert(book().size()==FILES[LOG_OLD].size()+FILES[LOG_NOW].size()+unsaved.used);
  // only the newest part, for the support file: whole lines, and the end is there
  {AsyncWebServerRequest r;r.a["tail"]="5000";server.m.at("/logbook")(&r);const std::string t=r.r.body,all=book();assert(t.size()<=5000&&t.size()>4000&&all.substr(all.size()-t.size())==t&&all[all.size()-t.size()-1]=='\n');
   AsyncWebServerRequest w;w.a["tail"]="99999999";server.m.at("/logbook")(&w);assert(w.r.body==all);puts("the newest part ok");}
  if(getenv("SHOW"))puts(before.c_str());puts("the log ok");}
 {const std::string j=get();std::set<std::string> keys;int depth=0;bool inText=false;size_t from=0; // every name in the page's poll only once: JSON keeps only the last of two (rm was the recorder's and the reset mark's once)
  for(size_t i=0;i<j.size();i++){char c=j[i];if(inText){if(c=='\\')i++;else if(c=='"'){inText=false;if(depth==1&&i+1<j.size()&&j[i+1]==':'){const std::string k=j.substr(from,i-from);if(!keys.insert(k).second){printf("the poll has \"%s\" twice\n",k.c_str());assert(false);}}}continue;}
   if(c=='"'){inText=true;from=i+1;}else if(c=='{'||c=='[')depth++;else if(c=='}'||c==']')depth--;}
  assert(keys.count("rk")&&keys.count("rm")&&keys.size()>40);puts("poll names once ok");}
 puts("INPUTS ALL OK");}
