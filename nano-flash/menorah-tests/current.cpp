// The current check on a made-up menorah: every branch a little different, noise, a sensor that lags, and all the effects. Then branches come off
#include "../../usermods/menorah/menorah.cpp"
#include <cassert>
#include <random>
Strip strip;Srv server;Wf WiFi;
static std::mt19937 dice(7);static double rnd(){return dice()/4294967296.0;}
static std::vector<uint32_t> shown;static double TRUE_[SECTIONS][5],own=80,each=1.1;static bool gone[SECTIONS];static bool stuck=false;static double extra=0;
// what this menorah takes with this picture
static double takes(const std::vector<uint32_t>&px){double mA=own+extra;const bool white=hasWhite();for(int k=0;k<SECTIONS;k++){const int line=lineFor(k);if(line<0||gone[k])continue;const int bulb=bulbOf(shared.model,line,shared.adjust),n=countOf(shared.model,line,shared.adjust);uint8_t c[4];uint32_t sum=0,high=0;double part=0;
  for(int i=0;i<n+bulb;i++){channelsOf(px[lineFirst[line]+i],white,c);sum+=c[0]+c[1]+c[2]+c[3];high+=max(c[0],max(c[1],c[2]));if(i<bulb)part+=(c[0]+c[1]+c[2])/765.0*TRUE_[k][4];else for(int q=0;q<4;q++)part+=c[q]/255.0*TRUE_[k][q];}
  mA+=n*each+part*limiterOf(busOf(line),sum,high,white);}return mA;}
static void frame(){strip.now=MS;Segment&s=strip.s;if(strip.fx.count(s.mode))strip.fx[s.mode]();s.call++;menorah.handleOverlayDraw();}
static double said=0;static int frames=0;static std::vector<std::pair<uint32_t,int>> events;static uint32_t counted_=0;
static void run(double seconds){static uint32_t nextFrame=0,showAt=0;static std::vector<uint32_t> next;static double chip=0;static int ticks=0;static double add=0;
  for(uint32_t end=MS+seconds*1000;MS<end;){MS++;
    if(MS>=nextFrame&&bri){nextFrame=MS+24;frame();next=strip.s.px;showAt=MS+6;frames++;}
    if(strip.triggers&&bri){strip.triggers=0;nextFrame=MS;}
    if(MS==showAt)shown=next;
    if(shown.size()==strip.s.px.size()&&MS%3==0){static double now=0;static uint32_t of=0;if(of!=showAt||MS%30==0){now=takes(shown);of=showAt;}add+=now;if(++ticks==3){chip=add/3*(1+.004*(rnd()-.5))+6*(rnd()-.5);add=0;ticks=0;Wire.shunt=(int)lround(chip/1.25)&0xFFFF;}}
    menorah.loop();if(doInitBusses){doInitBusses=false;strip.finalizeInit();}
    if(shared.anomalyCount!=counted_){counted_=shared.anomalyCount;events.push_back({MS,shared.anomaly});}}}
static void post(std::map<std::string,std::string>m){AsyncWebServerRequest q;q.a=m;server.m.at("POST /menorah")(&q);menorah.loop();}
int main(int argc,char**argv){setvbuf(stdout,0,_IONBF,0);
 const int size=argc>1?atoi(argv[1]):0;if(argc>3)dice.seed(atoi(argv[3]));const int rounds=argc>4?atoi(argv[4]):3;const bool rgbw=argc>2&&atoi(argv[2]);
 for(auto&r:TRUE_){const double f=.94+.12*rnd();for(int q=0;q<3;q++)r[q]=(q==2?5.5:q==1?6.3:7)*f*(.98+.04*rnd());r[3]=9*f;r[4]=25*f;}
 shared.size=size;useShape(PRESETS[size]);uint8_t pin[5]={5,255,255,255,255};unsigned at=0;const Model M=modelOf(PRESETS[size]);for(auto&q:M.s)if(q.count){busConfigs.emplace_back(rgbw?30:22,pin,at,q.count+q.bulb);at+=q.count+q.bulb;}strip.finalizeInit();for(auto&b:BUSES){b.c.maMax=LINE_MILLIAMPS;b.c.ma=rgbw?55:255;}
 Wire.meterOn=true;Wire.volts=9600;shared.sizeSwitch=false;shared.pins[PIN_SIZE_SWITCH]=-1;menorah.setup();assert(meter.at);
 // the start: measured by itself, once, in the right order
 std::vector<std::string> order;std::string was;const uint32_t t0=MS;while(!currentsMade&&MS<t0+20000){run(.005);if(calibrating()&&calibration.ready){const CalStep s=calibration.steps[calibration.step];const std::string n=std::to_string(s.pass)+":"+std::to_string(s.section);if(n!=was)order.push_back(was=n);}}
 printf("%zu steps in %.1f seconds: ",order.size(),(MS-t0)/1000.0);for(auto&o:order)printf("%s ",o.c_str());puts("");assert(currentsMade==1&&!calibrating());
 const int parts=size?9:10;assert((int)order.size()==1+9+parts*(rgbw?4:3)&&order[1]=="1:8"&&order[5]==(size?"1:4":"1:9")&&order[9]=="1:0"&&order[10]=="2:8");
 double worst=0;for(int k=0;k<SECTIONS;k++){const int l=lineFor(k);if(l<0)continue;const int n=countOf(shared.model,l,shared.adjust);for(int q=0;q<(rgbw?4:3);q++)worst=max(worst,fabs(currents.branch[k][q]/(TRUE_[k][q]*n)-1));}
 printf("idle %.0f mA, the table is off by %.1f%% at most\n",currents.idle,worst*100);assert(worst<.05);puts(currentsText().c_str());
 // saved, and read again after a power loss
 {const CurrentTable t=currents;currents={};loadCurrents();assert(!memcmp(&t,&currents,sizeof t));FILES[CURRENTS_FILE][9]^=1;currents={};loadCurrents();assert(!currents.magic);currents=t;}
 // all effects, nothing wrong: it must not say anything
 double off=0;int n=0;events.clear();std::vector<int> all;for(auto&e:EFFECTS)all.push_back(e.id);std::vector<std::string> themes={"ffb400,8c00ff","ffffff,0028ff","ff0000,00ff00,0000ff,ffff00,ff00ff,00ffff"};
 for(int id:all){post({{"fx",std::to_string(id)},{"c",themes[n%3]},{"night",std::to_string(n%9)},{"bri",std::to_string(5-n%5)}});double worstHere=0;run(1);for(int i=0;i<40;i++){run(.1);worstHere=max(worstHere,(double)fabs(lastReading.live-lastReading.predicted));}if(worstHere>60)printf("  effect %d: once off by %.0f of %.0f mA\n",id,worstHere,lastReading.predicted);off=max(off,worstHere);n++;static size_t had=0;if(events.size()!=had){had=events.size();printf("   ALARM %d in effect %d, off by %.0f of %.0f\n",shared.anomaly,id,worstHere,lastReading.predicted);}}
 printf("%d effects without a fault: %zu false alarms, off by %.0f mA at most\n",n,events.size(),off);for(auto&e:events)printf("   %u: %d\n",e.first,e.second);const size_t falseAlarms=events.size();
 // a branch comes off, and is put back
 int right=0,wrong=0,unsure=0,missed=0,back=0,tries=0;double took=0;
 for(int round=0;round<rounds;round++)for(int k=0;k<SECTIONS;k++){if(!canGo(k))continue;const int id=all[dice()%all.size()];post({{"fx",std::to_string(id)},{"c",themes[dice()%3]},{"night","8"},{"bri","5"}});run(2);events.clear();const uint32_t t=MS;gone[k]=true;run(12);tries++;
  int first=0;for(auto&e:events)if(e.second>0){if(!first){first=e.second;took+=(e.first-t)/1000.0;}}
  std::string s;for(auto&e:events)s+=std::to_string(e.second)+"("+std::to_string((e.first-t)/1000.0).substr(0,4)+"s) ";
  if(first==placeOf(k))right++;else if(first){wrong++;printf("   WRONG: effect %d, place %d: %s\n",id,placeOf(k),s.c_str());}else if(events.size()){unsure++;printf("   unsure: effect %d, place %d\n",id,placeOf(k));}else{missed++;printf("   missed: effect %d, place %d\n",id,placeOf(k));}
  gone[k]=false;run(6);if(!shared.anomaly)back++;else{printf("   not back to normal: effect %d, place %d, says %d\n",id,placeOf(k),shared.anomaly);post({{"fx","9"},{"c","ffffff,0028ff"}});run(8);printf("      after Solid: %d\n",shared.anomaly);}}
 printf("%d times off: %d right (after %.1f s), %d wrong, %d only -1, %d missed, %d back to normal\n",tries,right,took/max(1,right+wrong),wrong,unsure,missed,back);
 // the same while the effect changes every 5 seconds, for a minute
 {int found=0,other=0,n=0,home=0;double s=0;for(int k=0;k<SECTIONS;k++){if(!canGo(k))continue;n++;events.clear();gone[k]=true;const uint32_t t=MS;bool yes=false;for(int i=0;i<12&&!yes;i++){post({{"fx",std::to_string(all[dice()%all.size()])},{"c",themes[dice()%3]}});run(5);for(auto&e:events){if(e.second>0&&e.second!=placeOf(k))other++;if(e.second==placeOf(k)){yes=true;s+=(e.first-t)/1000.0;break;}}events.clear();}found+=yes;gone[k]=false;for(int i=0;i<6;i++){post({{"fx",std::to_string(all[dice()%all.size()])}});run(3);}home+=!shared.anomaly;}
  printf("changing effects: %d of %d found, after %.1f s, %d wrong, %d back to normal\n",found,n,s/max(1,found),other,home);assert(argc>4||(!other&&home==n));}
 if(argc>4)return 0;assert(!wrong&&!falseAlarms);
 // something else takes current
 post({{"fx","9"},{"c","ffffff,0028ff"}});run(3);events.clear();extra=700;run(6);assert(events.size()==1&&events[0].second==-1);extra=0;run(3);assert(events.size()==2&&!events[1].second);
 // lights off: silence, and no alarm when they go on
 events.clear();post({{"on","0"}});const uint32_t f=lastReading.frame;run(3);assert(lastReading.frame==f);post({{"on","1"}});run(3);assert(events.empty()&&!shared.anomaly);
 // a branch that is missing when the plug goes in
 gone[7]=true;post({{"measure","1"}});assert(calibrating());run(9);assert(currentsMade==2&&!calibrating()&&currents.missing==1<<7&&fabs(currents.branch[7][0]/(TRUE_[7][0]*ledsOf(7))-1)<.05);assert(currentsText().find("\"missing\":128")!=std::string::npos);run(3);assert(shared.anomaly==2);gone[7]=false;run(5);assert(!shared.anomaly); // back, without a new calibration
 gone[7]=gone[2]=true;post({{"measure","1"}});run(9);assert(currents.missing==((1<<7)|4)&&shared.anomaly==-1);gone[2]=false;run(8);assert(shared.anomaly==2);gone[7]=false;run(8);assert(!shared.anomaly);
 {currents=CurrentTable();gone[7]=true;post({{"measure","1"}});run(9);assert(currents.missing==1<<7&&fabs(currents.branch[7][0]/(TRUE_[7][0]*ledsOf(7))-1)<.15);run(2);assert(shared.anomaly==2);gone[7]=false;run(5);assert(!shared.anomaly);post({{"measure","1"}});run(9);assert(!currents.missing&&!shared.anomaly);} // never seen before: a guess from the others
 // a connector that flickers, and two that come off together
 for(int i=0;i<5;i++){events.clear();gone[1]=true;run(.25);gone[1]=false;run(2);if(!events.empty())printf("   a flicker gave %d\n",events[0].second);assert(events.empty());}
 events.clear();gone[0]=gone[6]=true;run(12);assert(shared.anomaly==-1&&watching.gone==((1<<0)|(1<<6)));gone[0]=gone[6]=false;run(12);assert(!shared.anomaly);
 // from the button while the lights are off: they go off again. A press in the middle counts
 post({{"on","0"}});post({{"measure","1"}});assert(bri&&!lightsOn());run(9);assert(!bri&&!calibrating());post({{"measure","1"}});run(1);leave(TURN_ON);run(9);assert(bri);post({{"measure","1"}});run(1);leave(TURN_OFF);run(.1);assert(!bri&&!calibrating());leave(TURN_ON);run(1);
 // another menorah: the table doesn't fit, so no guesses
 post({{"cal","8:0:-20:0:1"}});run(2);assert(!currentsFit());const uint32_t last=lastReading.at;run(1);assert(lastReading.at==last);post({{"measure","1"}});run(9);assert(currentsFit());run(1);assert(lastReading.at>last);
 // a meter that doesn't see the strips: no table, and nobody is called missing
 {const uint32_t made=currentsMade;const CurrentTable t=currents;for(bool&g:gone)g=true;post({{"measure","1"}});run(9);assert(currentsMade==made&&!memcmp(&t,&currents,sizeof t)&&shared.anomaly!=5);for(bool&g:gone)g=false;run(12);assert(!shared.anomaly);}
 // the sensor dies in the middle: the old table stays
 {const uint32_t made=currentsMade;post({{"measure","1"}});run(2);Wire.meterOn=false;run(9);assert(currentsMade==made&&!calibrating()&&currentsFit());}
 // the numbers
 {assert(tunesText()=="1,100,40,500,10,15,30,100,60,3,600,30000,2");post({{"tu","0,200,40,500,10,15,30,100,60,3,600,30000,2"}});assert(!measureAtStart&&stepTime==200);post({{"tu","0,20,40,500,10,15,30,100,60,3,600,30000,2"}});post({{"tu","1,2"}});assert(stepTime==200);JsonObject c;menorah.addToConfig(c);useTunes(nullptr);cfgHas=true;menorah.readFromConfig(c);assert(stepTime==200);post({{"reset","1"}});assert(stepTime==100);}
 puts("CURRENT ALL OK");}
