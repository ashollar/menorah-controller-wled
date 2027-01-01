// What came after the current check, on the same made-up menorah as current.cpp: a MOSFET that is stuck on, the full self-check, the vandal alarm. Quick, some seconds
#define main main_of_current
#include "current.cpp"
#undef main
static void plugIn(int size,bool rgbw){shared.size=size;useShape(PRESETS[size]);uint8_t pin[5]={5,255,255,255,255};unsigned at=0;const Model M=modelOf(PRESETS[size]);for(auto&q:M.s)if(q.count){busConfigs.emplace_back(rgbw?30:22,pin,at,q.count+q.bulb);at+=q.count+q.bulb;}strip.finalizeInit();for(auto&b:BUSES){b.c.maMax=LINE_MILLIAMPS;b.c.ma=rgbw?55:255;}
 Wire.at=0x68; Wire.meterOn=true;Wire.volts=9600;shared.pins[PIN_SIZE_SWITCH]=-1;menorah.setup();assert(meter.at);run(9);assert(currentsMade==1&&!calibrating());}
int main(int argc,char**argv){setvbuf(stdout,0,_IONBF,0);const int size=argc>1?atoi(argv[1]):0;const bool rgbw=argc>2&&atoi(argv[2]);if(argc>3)dice.seed(atoi(argv[3]));
 for(auto&r:TRUE_){const double f=.94+.12*rnd();for(int q=0;q<3;q++)r[q]=(q==2?5.5:q==1?6.3:7)*f*(.98+.04*rnd());r[3]=9*f;r[4]=25*f;}
 const int how=argc>4?atoi(argv[4]):0; // the start of a new menorah: 1 = the very first, 2 = after a crash, 3 = it was interrupted 3 times. 4 = one in use that gets this by update, 5 = its settings were lost, but its result is there
 if(!how)strlcpy(shared.checkedVersion,MENORAH_VERSION,24);if(how==2){RESET=ESP_RST_PANIC;}if(how==3)shared.checkTries=3;
 if(how){strcpy(shared.checkedVersion,how==4?"older":"");if(how==2){currents.magic=0;}if(how==5){checked.magic=CHECK_MAGIC;strcpy(checked.version,"0.5.6");}Wire.meterOn=true;}
 if(how){shared.size=size;useShape(PRESETS[size]);uint8_t pin[5]={5,255,255,255,255};unsigned at=0;const Model M=modelOf(PRESETS[size]);for(auto&q:M.s)if(q.count){busConfigs.emplace_back(rgbw?30:22,pin,at,q.count+q.bulb);at+=q.count+q.bulb;}strip.finalizeInit();for(auto&b:BUSES){b.c.maMax=LINE_MILLIAMPS;b.c.ma=rgbw?55:255;}Wire.volts=9600;shared.pins[PIN_SIZE_SWITCH]=-1;menorah.setup();run(12);
  if(how==1){assert(selfChecking()&&self.byItself&&shared.checkTries==1&&currentsMade==1);}else assert(!selfChecking()&&!toolOn());if(how==2)assert(!shared.checkedVersion[0]&&!shared.checkTries);if(how==3)assert(!strcmp(shared.checkedVersion,MENORAH_VERSION)&&!shared.checkTries);if(how==4)assert(!strcmp(shared.checkedVersion,"older"));if(how==5)assert(!strcmp(shared.checkedVersion,"0.5.6"));printf("a start of kind %d ok\n",how);puts("CHECK ALL OK");return 0;}
 plugIn(size,rgbw);
 // ---- the MOSFET lets current through while it is off: severe, also when that is so from the start
 {post({{"on","0"}});run(2);assert(!PINOUT[1]&&!shared.flags);leaky=700;run(.4);assert(!(shared.flags&STUCK_ON));run(.6);assert(shared.flags==STUCK_ON&&errorsText().find("106.3.0.0")!=std::string::npos&&shared.boxFlashes);leaky=150;run(1);assert(!shared.flags);
  leaky=700;post({{"on","1"}});run(1);assert(!stripsOn());run(1.5);assert(stripsOn()&&shared.flags==STUCK_ON);leaky=0;run(3);assert(shared.flags==STUCK_ON);post({{"on","0"}});run(2);assert(!shared.flags&&worstError!=SEVERE_ERROR);powered=0;post({{"on","1"}});run(3);assert(stripsOn()&&powered==1&&!shared.anomaly);puts("a MOSFET that is stuck on ok");}
 auto get=[](const char*path="/menorah"){AsyncWebServerRequest q;server.m.at(path)(&q);return q.r.body;};auto has=[&](const char*t){return get().find(t)!=std::string::npos;};
 // ---- what was said about the meter and the voltage doesn't stay when that changes
 {post({{"on","0"}});run(2);Wire.volts=19200;post({{"on","1"}});run(2);assert(shared.flags==WRONG_VOLTAGE&&!stripsOn());Wire.meterOn=false;run(5);assert(stripsOn()&&!(shared.flags&WRONG_VOLTAGE)&&errorsText().find("301.2")==0);Wire.volts=9600;Wire.meterOn=true;Wire.mask=0;run(62);assert(meter.at&&!shared.flags&&errorsText().find("301")==std::string::npos&&stripsOn());run(5);assert(!shared.anomaly);puts("the meter comes and goes ok");}
 // ---- the three protections while the lights are on (Dec 31)
 {post({{"fx","9"},{"c","ffffff,0028ff"},{"night","8"},{"bri","2"},{"seen","301,302,303,306"}});run(3);assert(stripsOn()&&!shared.flags&&!shared.anomaly);
  // a wrong voltage while lit: off after 3 seconds, on again after 30 good ones. A car's starter is shorter than that
  Wire.volts=6400;run(1.5);Wire.volts=9600;run(3);assert(stripsOn()&&!shared.flags);
  Wire.volts=14400;run(2);assert(stripsOn()&&!shared.flags);run(2.5);assert(!stripsOn()&&!PINOUT[1]&&shared.flags==WRONG_VOLTAGE&&has("101.3")&&shared.boxFlashes);
  Wire.volts=9600;run(10);assert(!stripsOn()&&shared.flags==WRONG_VOLTAGE);run(25);assert(stripsOn()&&PINOUT[1]&&!shared.flags&&!has("101."));run(5);assert(!shared.anomaly);
  // the meter starts over by itself: its setup and the 16 A limit come back. Then only the limit and its alert are gone, the setup looks right
  Wire.setup=0x4127;Wire.limit=0;Wire.mask=0;run(7);assert(Wire.setup==0x4327&&Wire.limit==12800&&Wire.mask==0x8001);
  Wire.limit=0;Wire.mask=0;run(7);assert(Wire.limit==12800&&Wire.mask==0x8001&&stripsOn()&&!shared.flags);
  // a steady leak that no branch explains: severe after a minute, the lights stay on. Less than 3 A stays "something is off"
  extra=1500;run(75);assert(shared.anomaly==-1&&!shared.branches.leakAll&&!has("208."));extra=0;run(5);assert(!shared.anomaly);
  extra=3500;run(30);assert(shared.anomaly==-1&&!shared.branches.leakAll);run(40);assert(shared.branches.leakAll&&has("208.3")&&shared.boxFlashes&&stripsOn()&&PINOUT[1]);
  extra=0;run(5);assert(!shared.branches.leakAll&&!has("208.")&&!shared.anomaly&&stripsOn());
  puts("the three protections ok");}
 // ---- a branch is plugged in while it is on
 {post({{"fx","9"},{"c","ffffff,0028ff"},{"night","8"},{"bri","5"},{"seen","301,302,303,306"}});run(3);assert(!shared.hotPlug&&!shared.boxFlashes);gone[7]=true;run(6);assert(shared.anomaly==2&&!shared.boxFlashes);gone[7]=false;run(5);assert(shared.hotPlug==1<<7&&has("207.1.0.128")&&!shared.boxFlashes);JsonObject c;menorah.addToConfig(c);assert(CFG["hotPlug"]==128);run(180);assert(!shared.boxFlashes&&shared.hotPlug);post({{"seen","207"}});run(1);assert(!shared.hotPlug&&!has("207."));puts("plugged in while on ok");}
 // ---- the vandal alarm
 {auto striped=[]{int y=0,b=0,o=0;for(uint32_t c:strip.s.px)(c==0xFFB400?y:c?o:b)++;return y>200/(shared.size+1)&&b>200/(shared.size+1)&&o<200;};
  gone[1]=true;run(6);assert(!shared.alarm.on&&shared.anomaly==8);gone[1]=false;run(6);assert(!shared.anomaly); // off by default
  post({{"va","1"}});run(2);assert(!shared.alarm.on&&has("\"va\":1,\"ag\":0"));gone[1]=true;run(6);assert(shared.alarm.on&&striped()&&has("\"ag\":1"));const auto a=strip.s.px;int swaps=0;auto was=a;for(int i=0;i<100;i++){run(.1);int d=0;for(size_t k=0;k<a.size();k++)d+=was[k]!=strip.s.px[k];if(d>200)swaps++;was=strip.s.px;}assert(swaps>=9&&swaps<=11);assert(shared.anomaly==8);
  gone[1]=false;run(5);assert(!shared.alarm.on&&!striped()&&!shared.anomaly);gone[1]=true;run(100);assert(shared.alarm.on);run(30);assert(!shared.alarm.on&&shared.anomaly==8);run(30);assert(!shared.alarm.on);
  gone[2]=true;run(8);assert(shared.alarm.on);post({{"on","0"}});run(1);assert(!shared.alarm.on);post({{"on","1"}});run(5);assert(!shared.alarm.on);gone[1]=gone[2]=false;run(15);assert(!shared.anomaly);
  shorted=true;run(.1);gone[3]=true;shorted=false;run(12);assert(shared.anomalyKind==BRANCH_DAMAGED&&!shared.alarm.on);gone[3]=false;run(8); // a short is no thief
  gone[4+(size?1:0)]=false;gone[6]=true;post({{"measure","1"}});run(12);assert(shared.anomaly==3&&!shared.alarm.on);gone[6]=false;run(6); // missing in the calibration is not taken off
  post({{"va","0"},{"seen","207"}});run(1);assert(!shared.anomaly);puts("the alarm ok");}
 // ---- the full self-check
 {realStrips=true;for(int k=0;k<SECTIONS;k++)realLen[k][0]=realLen[k][1]=ledsOf(k);post({{"measure","1"}});run(12);if(shared.anomaly)printf("anomaly %d kind %d es %s hot %d\n%s\n",shared.anomaly,(int)shared.anomalyKind,errorsText().c_str(),(int)shared.hotPlug,get("/currents").c_str());assert(!shared.anomaly);const std::string before=adjustText();
  auto check=[&](double most){const uint32_t n=checksDone,t=MS;assert(selfChecking());while(selfChecking()&&MS<t+most*1000)run(.5);printf("  %.0f s: %s\n",(MS-t)/1000.0,get("/check").c_str());const double took=(MS-t)/1000.0;const bool alone=get("/check").find("\"auto\":1")!=std::string::npos;
    assert(checksDone==n+1);if(!alone)assert(!toolOn()); // the one by itself goes on to the visual check (Aharon, Jan 1), after the current was measured again
    else{const uint32_t w=MS;while(tool.kind!=VISUAL&&MS<w+30000)run(.5);assert(tool.kind==VISUAL&&!calibrating());run(3*VISUAL_PART/1000.0+1);assert(!toolOn());}return took;};
  assert(get("/check")=="{\"ok\":0}");post({{"check","1"}});run(5);assert(has("\"fc\":")&&!has("\"fc\":-1")&&has("\"fa\":0"));{int lit=0;for(uint32_t c:strip.s.px)lit+=c!=0;assert(lit<=1);}
  // cancel, buttons do nothing
  const uint8_t night=shared.night;leave(NEXT_NIGHT,BY_BOX);run(1);assert(shared.night==night&&selfChecking());post({{"check","0"}});run(1);assert(!selfChecking()&&!toolOn()&&get("/check")=="{\"ok\":0}"&&strip.getLengthTotal()==pixels.size()&&stripsOn());
  // all well
  post({{"check","1"}});check(600);assert(!checked.deadCount&&!has("206."));for(int k=0;k<SECTIONS;k++)assert(checked.found[k]==(lineFor(k)<0?-1:ledsOf(k))&&!checked.shorter[k]);run(8);assert(!shared.anomaly&&currentsFit());
  // one strip shorter than the other: no dead pixels. Night 1 longer than set, night 2 a lot longer, night 3 shorter. Dead: all of LED 5 of night 8, blue of LED 9 in one of its two strips, LED 20 of night 7 in one strip
  realLen[0][1]-=4;realLen[8][0]+=6;realLen[8][1]+=3;realLen[7][0]=realLen[7][1]=ledsOf(7)+70;realLen[6][0]-=2;realLen[6][1]-=2;chips[{0,5}]=0xFF;chips[{0,9}]=0x04;chips[{1,20}]=0x0F;const int had8=ledsOf(8),had7=ledsOf(7);
  post({{"check","1"}});check(700);assert(checked.found[0]==ledsOf(0)&&checked.shorter[0]==ledsOf(0)-4&&checked.found[8]==had8+6&&checked.shorter[8]==had8+3&&checked.found[7]==had7+70&&!checked.shorter[7]&&checked.found[6]==ledsOf(6)-2);
  assert(checked.deadCount==3);for(int i=0;i<3;i++){const DeadPixel&d=checked.dead[i];const int all=rgbw?15:7;assert((d.section==0&&d.pixel==5&&d.colors==all)||(d.section==0&&d.pixel==9&&d.colors==4)||(d.section==1&&d.pixel==20&&d.colors==all));}
  run(1);assert(has("206.2.0."));post({{"seen","206"}});run(1);assert(has("206.2.1."));{const CheckResult r=checked;checked={};loadCheck();assert(!memcmp(&r,&checked,sizeof r));}assert(adjustText()==before); // nothing is used without asking
  post({{"check","2"}});run(12);assert(ledsOf(8)==had8+6&&ledsOf(7)==had7+70&&shared.adjust[8].counted&&currentsFit()&&!shared.anomaly);
  // by itself, at the first start of a new menorah: only what is close to the preset. Interrupted: again, 3 times at most
  realLen[8][0]=realLen[8][1]=had8+2;chips.clear();auto start=[&](const char*was,esp_reset_reason_t why=ESP_RST_POWERON){strlcpy(shared.checkedVersion,was,24);RESET=why;startDone=false;menorah.loop();};(void)start;
  strcpy(shared.checkedVersion,"");shared.checkTries=0;assert(startSelfCheck(true));shared.checkTries=1;post({{"check","0"}});run(1);assert(selfChecking()&&has("\"fa\":1"));Wire.meterOn=false;run(3);assert(!selfChecking()&&!shared.checkedVersion[0]);Wire.meterOn=true;Wire.mask=0;run(62);assert(meter.at);
  assert(startSelfCheck(true));check(700);run(14);assert(!strcmp(shared.checkedVersion,MENORAH_VERSION)&&!shared.checkTries&&ledsOf(8)==had8+2&&ledsOf(7)==had7+70&&currentsFit()&&!checked.deadCount&&!has("206.")&&!shared.anomaly);
  // a branch that isn't there: 0 LEDs, and its length stays
  gone[2]=true;run(6);const int had2=ledsOf(2);post({{"check","1"}});check(700);assert(!checked.found[2]&&!lengthsFound(shared.adjust,false)&&ledsOf(2)==had2);gone[2]=false;puts("the self-check ok");}
 // ---- the sensor recorder: every second, the average with the lowest and highest, for the graphs. A spike between two points still shows
 {auto get=[](const std::string&path,std::map<std::string,std::string>a={}){AsyncWebServerRequest q;q.a=a;server.m.at(path)(&q);return q.r.body;};
  post({{"bri","2"}});run(3);post({{"rec","3"},{"re","1"}});run(1);assert(rec.mask==3&&rec.every==1&&get("/menorah").find("\"rm\":3,\"rv\":1")!=std::string::npos);
  run(20);extra=3000;run(.1);extra=0;run(20);
  const std::string j=get("/record",{{"last","60"},{"points","300"}});int rows=0;for(size_t i=0;(i=j.find("],[",i))!=std::string::npos;i++)rows++;rows++;
  assert(j.find("\"on\":1")!=std::string::npos&&j.find("\"mask\":3,\"every\":1")!=std::string::npos&&rows>=38&&rows<=42);
  double high=0;{size_t i=0;while((i=j.find('[',i+1))!=std::string::npos){double t,v,vl,vh,a,al,ah;if(sscanf(j.c_str()+i,"[%lf,%lf,%lf,%lf,%lf,%lf,%lf",&t,&v,&vl,&vh,&a,&al,&ah)==7){assert(vl<=v&&v<=vh&&al<=a+1&&a<=ah+1&&fabs(v-12000)<200);high=std::max(high,ah);}}}if(!(high>lastReading.live+2000))printf("high %.0f live %.0f on %d\n%s\n",high,lastReading.live,stripsOn(),j.substr(0,400).c_str());assert(high>lastReading.live+2000);
  const std::string few=get("/record",{{"last","60"},{"points","10"}});rows=0;for(size_t i=0;(i=few.find("],[",i))!=std::string::npos;i++)rows++;assert(rows+1<=10);
  const std::string csv=get("/record",{{"csv","1"}});assert(csv.rfind("time,mV,mV lowest,mV highest,mA,mA lowest,mA highest\n",0)==0&&std::count(csv.begin(),csv.end(),'\n')>=40);
  post({{"rec","0"}});run(2);assert(!rec.mask&&get("/record").find("\"on\":0")!=std::string::npos&&get("/record").find("\"mask\":3")!=std::string::npos); // what it recorded stays
  post({{"rec","15"},{"re","30"}});run(1);assert(get("/record").find("\"points\":0")!=std::string::npos);run(65);const std::string all=get("/record",{{"csv","1"}});assert(all.find(",UV,lux,chip C\n")!=std::string::npos&&std::count(all.begin(),all.end(),'\n')==3);
  run(24*3600.0/30);post({{"rec","0"}});puts("the sensor recorder ok");}
 // ---- everything dark cuts the power, as Off does (Aharon, Jan 1). A branch plugged in while it was cut is no E207
 {post({{"seen","207"}});run(1);assert(!shared.hotPlug);post({{"bri","0"},{"night","0"}});run(7);assert(!stripsOn()&&!PINOUT[1]&&bri&&!shared.anomaly&&!shared.boxFlashes); // 3 seconds after the night count went away: off, but WLED still says on
  post({{"bri","1"}});run(1);assert(stripsOn()&&PINOUT[1]);post({{"bri","0"}});run(2);assert(stripsOn()&&PINOUT[1]);run(2);assert(!PINOUT[1]); // sliding through 0%: no blink, then off
  post({{"night","3"}});run(1);assert(stripsOn()&&PINOUT[1]);run(8);assert(stripsOn()&&PINOUT[1]); // bulbs lit: not dark
  post({{"bri","5"},{"night","8"}});run(5);assert(!shared.anomaly);gone[7]=true;run(6);assert(shared.anomaly==2);
  post({{"bri","0"},{"night","0"}});run(6);assert(!PINOUT[1]);gone[7]=false;post({{"bri","5"},{"night","8"}});run(8);assert(PINOUT[1]&&!shared.anomaly&&!shared.hotPlug&&!has("207."));
  gone[7]=true;run(6);assert(shared.anomaly==2);gone[7]=false;run(5);assert(shared.hotPlug==1<<7);post({{"seen","207"}});run(1);assert(!shared.hotPlug); // with the power on it still is
  puts("dark cuts the power ok");}
 // ---- too high a voltage is watched while the power is off too, too low only on the way on and while lit (Aharon, Jan 1)
 {post({{"on","0"}});run(2);assert(!PINOUT[1]&&!has("101."));Wire.volts=13200;run(1.6);assert(shared.flags&WRONG_VOLTAGE&&has("101.3")&&shared.boxFlashes&&!PINOUT[1]);
  Wire.volts=9600;run(1.6);assert(!(shared.flags&WRONG_VOLTAGE)&&!has("101."));Wire.volts=6400;run(5);assert(!has("101."));Wire.volts=9600;
  post({{"on","1"}});run(3);assert(stripsOn()&&PINOUT[1]);post({{"bri","0"},{"night","0"}});run(7);assert(!PINOUT[1]);
  Wire.volts=13200;run(1.6);assert(has("101.3")&&!PINOUT[1]);post({{"bri","5"},{"night","8"}});run(3);assert(!PINOUT[1]&&has("101.3")); // and nothing turns on over it
  Wire.volts=9600;run(3);assert(stripsOn()&&PINOUT[1]&&!has("101."));run(5);assert(!shared.anomaly);
  puts("too high a voltage while off ok");}
 {AsyncWebServerRequest b;server.m.at("/logbook")(&b);const std::string&t=b.r.body;if(getenv("BOOK"))fputs(t.c_str(),stderr); // every fault has its number on every step, and it ends
  assert(t.find("power         #1 E106 CURRENT FLOWS WITH THE MOSFET OFF")!=std::string::npos&&t.find("errors        #1 E106 THE MOSFET IS STUCK ON")!=std::string::npos&&t.find("#1 over: all normal again")!=std::string::npos);
  assert(t.find("overcurrent   #")!=std::string::npos&&t.find("branch watch  #")!=std::string::npos&&t.find("CONFIRMED branch")!=std::string::npos);puts("incidents in the log ok");}
 puts("CHECK ALL OK");}
