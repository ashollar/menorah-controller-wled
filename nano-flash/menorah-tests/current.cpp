// The current check on a made-up menorah: every branch a little different, jitter, a sensor that lags, and all the effects. Then branches come off
#include "../../usermods/menorah/menorah.cpp"
#include <cassert>
#include <random>
Strip strip;Srv server;Wf WiFi;
static std::mt19937 dice(7);static double rnd(){return dice()/4294967296.0;}
static std::vector<uint32_t> shown;static double TRUE_[SECTIONS][5],own=80,each=1.1;static bool gone[SECTIONS],noData[SECTIONS];static int popK=-1;static uint32_t popAt=0;static bool stuck=false;static double extra=0;static bool deadBulb[SECTIONS];static bool shorted=false;static double soft=0,leak[SECTIONS];static bool stuckOn[SECTIONS];static double jitter=1,leaky=0;
// for check.cpp: what is really there. Every section has two strips on its line, half of the current each. realLen 0 = as long as set, chips = one bit for each color of strip 0, and 16 times that of strip 1
static bool realStrips=false;static int realLen[SECTIONS][2];static std::map<std::pair<int,int>,int> chips;static int powered=0;
// what this menorah takes with this picture
static double takes(const std::vector<uint32_t>&px){double mA=own+extra;const bool white=hasWhite();for(int k=0;k<SECTIONS;k++){const int line=lineFor(k);if(line<0||gone[k])continue;const int bulb=bulbOf(shared.model,line,shared.adjust),n=countOf(shared.model,line,shared.adjust);uint8_t c[4];uint32_t sum=0,high=0;double part=0;
  if(realStrips){const int len=(line<(int)BUSES.size()?BUSES[line].c.count:0);const int first=line<(int)BUSES.size()?BUSES[line].c.start:0;double p=0;for(int i=0;i<len;i++){channelsOf(px[first+i],white,c);sum+=c[0]+c[1]+c[2]+c[3];high+=max(c[0],max(c[1],c[2]));if(i<bulb){p+=(c[0]+c[1]+c[2])/765.0*TRUE_[k][4];continue;}const int led=i-bulb+1;for(int z=0;z<2;z++)if(led<=realLen[k][z]){const auto d=chips.find({k,led});for(int q=0;q<4;q++)if(d==chips.end()||!(d->second>>(z*4+q)&1))p+=c[q]/510.0*TRUE_[k][q];}}
   mA+=(realLen[k][0]+realLen[k][1])*each/2+p*limiterOf(busOf(line),sum,high,white);continue;}
  for(int i=0;i<n+bulb;i++){channelsOf(px[lineFirst[line]+i],white,c);sum+=c[0]+c[1]+c[2]+c[3];high+=max(c[0],max(c[1],c[2]));if(i<bulb)part+=deadBulb[k]?0:(c[0]+c[1]+c[2])/765.0*TRUE_[k][4];else for(int q=0;q<4;q++)part+=c[q]/255.0*TRUE_[k][q];}
  if(k==popK){if(part>50&&calibration.ready){if(!popAt)popAt=MS;if(MS-popAt<25)mA+=3000;}if(!popAt)goto lit;continue;} // a short that trips the branch's own fuse when it is lit alone in the calibration: a spike, then nothing
  lit:
  mA+=n*each+(noData[k]?0:stuckOn[k]?(TRUE_[k][0]+TRUE_[k][1]+TRUE_[k][2])*n*.6:part*limiterOf(busOf(line),sum,high,white)*(1+leak[k]));}return mA;}
static void frame(){strip.now=MS;Segment&s=strip.s;if(strip.fx.count(s.mode))strip.fx[s.mode]();s.call++;menorah.handleOverlayDraw();}
static bool fresh_=true;static double said=0;static int frames=0;static std::vector<std::pair<uint32_t,int>> events;static uint32_t counted_=0;
static void run(double seconds){static uint32_t nextFrame=0,showAt=0;static std::vector<uint32_t> next;static double chip=0;static int ticks=0;static double add=0;
  for(uint32_t end=MS+seconds*1000;MS<end;){MS++;
    if(MS>=nextFrame&&bri&&!strip.quiet){nextFrame=MS+24;frame();next=strip.s.px;showAt=MS+6;frames++;}
    if(strip.triggers&&bri){strip.triggers=0;nextFrame=MS;}
    if(MS==showAt){shown=next;fresh_=true;}
    if(shown.size()==strip.s.px.size()&&MS%3==0){static double now=0;if(fresh_||MS%30==0){now=takes(shown);fresh_=false;}
      const bool power=PINOUT[1]&&!Wire.latched;static bool was=false;static uint32_t onAt=0;if(power&&!was){powered++;onAt=MS;}was=power;if(!power){std::fill(shown.begin(),shown.end(),0);fresh_=true;}add+=!power?own+leaky:shorted?38000:now+(MS-onAt<25?9000:0)+soft;if(++ticks==3){chip=add/3*(1+.004*jitter*(rnd()-.5))+6*jitter*(rnd()-.5);add=0;ticks=0;{const int raw=(int)lround(chip/1.25);Wire.shunt=raw&0xFFFF;if(Wire.mask&0x8000&&raw>(int16_t)Wire.limit)Wire.latched=true;}}}
    WLED_POWER();menorah.loop();if(configNeedsWrite){assert(!toolOn());configNeedsWrite=false;}if(doInitBusses){doInitBusses=false;strip.finalizeInit();}
    if(shared.anomalyCount!=counted_){counted_=shared.anomalyCount;events.push_back({MS,shared.anomaly});}}}
static void post(std::map<std::string,std::string>m){AsyncWebServerRequest q;q.a=m;server.m.at("POST /menorah")(&q);menorah.loop();}
int main(int argc,char**argv){setvbuf(stdout,0,_IONBF,0);
 const int size=argc>1?atoi(argv[1]):0;if(argc>3)dice.seed(atoi(argv[3]));const int rounds=argc>4?atoi(argv[4]):3;const bool rgbw=argc>2&&atoi(argv[2]);
 for(auto&r:TRUE_){const double f=.94+.12*rnd();for(int q=0;q<3;q++)r[q]=(q==2?5.5:q==1?6.3:7)*f*(.98+.04*rnd());r[3]=9*f;r[4]=25*f;}
 shared.size=size;useShape(PRESETS[size]);uint8_t pin[5]={5,255,255,255,255};unsigned at=0;const Model M=modelOf(PRESETS[size]);for(auto&q:M.s)if(q.count){busConfigs.emplace_back(rgbw?30:22,pin,at,q.count+q.bulb);at+=q.count+q.bulb;}strip.finalizeInit();for(auto&b:BUSES){b.c.maMax=LINE_MILLIAMPS;b.c.ma=rgbw?55:255;}
 Wire.meterOn=true;Wire.volts=9600;shared.sizeSwitch=false;shared.pins[PIN_SIZE_SWITCH]=-1;strlcpy(shared.checkedVersion,MENORAH_VERSION,24);menorah.setup();assert(meter.at);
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
 // what each effect takes on average, for power save: against its own average over a minute or 3 cycles, whatever is longer
 {double most=0,slow=0;int n=0;post({{"night","8"},{"bri","5"}});for(int id:all){const char*look=n%2?"ffb400,8c00ff":"ff0000,00ff00,0000ff,ffff00";post({{"fx",std::to_string(id)},{"c",look},{"ix",std::to_string(64+n*7%160)},{"sx","128"},{"bri",std::to_string(5-n%4)}});run(.1);assert(!drawReady);
   const uint32_t t=MS;while(!drawReady&&MS<t+200000)run(.1);const double took=(MS-t)/1000.0;assert(drawReady);slow=max(slow,took);const double first=draws.mA[id];if(!cycleOf(id))run(60);const double got=draws.mA[id];if(fabs(first/got-1)>.05)printf("  effect %d: %.0f at first, %.0f after a minute\n",id,first,got);
   double sum=0;int m=0;const double cycle=cycleOf(id);const int frames=(cycle?cycle*max(1.0,ceil(60/cycle)):60)*20;for(int i=0;i<frames;i++){run(.05);double mA=0;const Predicted&p=framesBack[(framesSeen-1)&3];for(int k=0;k<SECTIONS;k++)mA+=p.part[k]-p.bulb[k];sum+=mA*5/shared.level;m++;}
   const double is=sum/m,off=fabs(got/is-1);if(off>(cycle?.02:.06))printf("  draw of effect %d, cycle %.1f: %.0f, over a longer time %.0f, off by %.1f%%\n",id,cycle,got,is,off*100);most=max(most,cycle?off:0);n++;}
  printf("the draw of %d effects: with a cycle off by %.1f%% at most, ready after %.0f seconds at most\n",n,most*100,slow);
  // another brightness changes nothing, another color starts over and keeps the number until then
  post({{"fx","111"},{"c","ffb400,8c00ff"},{"ix","128"},{"bri","5"}});run(10);assert(drawReady);const int full=draws.mA[111];post({{"bri","2"}});run(6);assert(drawReady&&draws.mA[111]==full);AsyncWebServerRequest q;server.m.at("/menorah")(&q);const std::string s=q.r.body;assert(s.find("\"ed\":"+std::to_string(full)+",\"er\":1,\"eb\":")!=std::string::npos);
  post({{"c","ffffff,ffffff"}});run(.5);assert(!drawReady&&draws.mA[111]==full);run(8);assert(drawReady&&draws.mA[111]>full);
  run(700);assert(FILES.count(DRAWS_FILE));{const Draws d=draws;Draws f;memcpy(&f,FILES[DRAWS_FILE].data(),sizeof f);assert(f.mA[111]==d.mA[111]&&f.layout==currents.layout);}post({{"bri","5"}});events.clear();}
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
 post({{"fx","9"},{"c","ffffff,0028ff"}});run(3);events.clear();extra=700;run(12);for(auto&e:events)printf("   700 mA more: %d kind %d\n",e.second,shared.anomalyKind);assert(events.size()==1&&events[0].second==-1);extra=0;run(3);assert(events.size()==2&&!events[1].second);
 // lights off: silence, and no alarm when they go on
 events.clear();post({{"on","0"}});const uint32_t f=lastReading.frame;run(3);assert(lastReading.frame==f);post({{"on","1"}});run(3);for(auto&e:events)printf("   after on: %d kind %d flags %d, %u ms\n",e.second,shared.anomalyKind,shared.flags,e.first);assert(events.empty()&&!shared.anomaly);
 // a branch that is missing when the plug goes in
 gone[7]=true;post({{"measure","1"}});assert(calibrating());run(9);assert(currentsMade==2&&!calibrating()&&currents.missing==1<<7&&fabs(currents.branch[7][0]/(TRUE_[7][0]*ledsOf(7))-1)<.05);assert(currentsText().find("\"missing\":128")!=std::string::npos);run(3);assert(shared.anomaly==2);gone[7]=false;run(5);assert(!shared.anomaly); // back, without a new calibration
 gone[7]=gone[2]=true;post({{"measure","1"}});run(9);assert(currents.missing==((1<<7)|4)&&shared.anomaly==-1);gone[2]=false;run(8);assert(shared.anomaly==2);gone[7]=false;run(8);assert(!shared.anomaly);
 {currents=CurrentTable();gone[7]=true;post({{"measure","1"}});run(9);assert(currents.missing==1<<7&&fabs(currents.branch[7][0]/(TRUE_[7][0]*ledsOf(7))-1)<.15);run(2);assert(shared.anomaly==2);gone[7]=false;run(5);assert(!shared.anomaly);post({{"measure","1"}});run(9);assert(!currents.missing&&!shared.anomaly);} // never seen before: a guess from the others
 // a connector that flickers, and two that come off together
 for(int i=0;i<5;i++){events.clear();gone[1]=true;run(.25);gone[1]=false;run(2);if(!events.empty())printf("   a flicker gave %d\n",events[0].second);assert(events.empty());}
 events.clear();gone[0]=gone[6]=true;run(12);assert(shared.anomaly==-1&&shared.branches.gone==((1<<0)|(1<<6)));gone[0]=gone[6]=false;run(12);assert(!shared.anomaly);
 // from the button while the lights are off: they go off again. A press in the middle counts
 post({{"on","0"}});post({{"measure","1"}});assert(bri&&!lightsOn());run(9);assert(!bri&&!calibrating());post({{"measure","1"}});run(1);leave(TURN_ON);run(9);assert(bri);post({{"measure","1"}});run(1);leave(TURN_OFF);run(.1);assert(!bri&&!calibrating());leave(TURN_ON);run(1);
 // another menorah: the table doesn't fit, so no guesses
 post({{"cal","8:0:-20:0:1"}});run(2);assert(!currentsFit());const uint32_t last=lastReading.at;run(1);assert(lastReading.at==last);post({{"measure","1"}});run(9);assert(currentsFit());run(1);assert(lastReading.at>last);
 // a meter that doesn't see the strips: no table, and nobody is called missing
 {const uint32_t made=currentsMade;const CurrentTable t=currents;for(bool&g:gone)g=true;post({{"measure","1"}});run(9);assert(currentsMade==made&&!memcmp(&t,&currents,sizeof t)&&shared.anomaly!=5&&shared.flags&NOBODY_THERE&&noTable==NOBODY&&!(findErrors(),worstError==SEVERE_ERROR));for(bool&g:gone)g=false;run(12);assert(!shared.anomaly);post({{"measure","1"}});run(9);assert(currentsMade==made+1&&!shared.flags);
  AsyncWebServerRequest q;server.m.at("/logbook")(&q);assert(q.r.body.find("NO BRANCH TAKES ANY CURRENT")!=std::string::npos&&q.r.body.find("power meter found")!=std::string::npos);}
 // ---- too much current. The hardware cuts the power by itself (Wire.latched), here is what comes after it
 post({{"fx","9"},{"c","ffffff,0028ff"},{"night","8"},{"bri","5"}});run(5);assert(!shared.anomaly&&PINOUT[1]&&stripsOn());assert(Wire.mask==0x8001&&Wire.limit==12800);
 auto kinds=[]{std::string s;for(auto&e:events)s+=std::to_string(e.second)+" ";return s;};
 {events.clear();powered=0;shorted=true;run(.1);shorted=false;run(.2);assert(shared.anomalyKind==OVERCURRENT&&!PINOUT[1]&&strip.quiet&&!canPredict()&&lastReading.alert&&(findErrors(),worstError==SEVERE_ERROR));run(1.5);assert(!PINOUT[1]);run(8);assert(powered==1&&PINOUT[1]&&!strip.quiet&&!lastReading.alert&&!(findErrors(),worstError==SEVERE_ERROR)&&!shared.anomaly&&shared.anomalyKind==ALL_NORMAL&&events.size()==2);puts("a short that went away ok");}
 {events.clear();powered=0;shorted=true;run(.1);gone[3]=true;shorted=false;run(12);printf("a branch with a short: %skind %d, power %d times\n",kinds().c_str(),shared.anomalyKind,powered);assert(shared.anomaly==placeOf(3)&&shared.anomalyKind==BRANCH_DAMAGED&&powered==1);run(20);assert(shared.anomalyKind==BRANCH_DAMAGED);gone[3]=false;run(12);assert(!shared.anomaly&&shared.anomalyKind==ALL_NORMAL);
  run(10);gone[3]=true;run(6);assert(shared.anomaly==placeOf(3)&&shared.anomalyKind==BRANCH_GONE);gone[3]=false;run(8);assert(!shared.anomaly);} // much later it is only gone
 // its own fuse trips on a short under 16 A: a spike, then it is gone (Aharon, Jan 1). Has power but no data: its dark LEDs still take current
 {run(5);events.clear();extra=3000;run(.3);extra=0;gone[3]=true;run(12);printf("a spike, then gone: %skind %d\n",kinds().c_str(),shared.anomalyKind);assert(shared.anomaly==placeOf(3)&&shared.anomalyKind==BRANCH_DAMAGED);gone[3]=false;run(8);assert(!shared.anomaly);
  noData[7]=true;run(12);printf("no data: %skind %d\n",kinds().c_str(),shared.anomalyKind);assert(shared.anomaly==placeOf(7)&&(watching.idleEach*ledsOf(7)>(float)watchLeast?shared.anomalyKind==BRANCH_NO_DATA&&!(shared.branches.taken>>7&1):shared.anomalyKind==BRANCH_GONE));noData[7]=false;run(8);assert(!shared.anomaly); // too few LEDs to see their idle: only gone
  gone[7]=true;run(12);printf("taken off: %skind %d\n",kinds().c_str(),shared.anomalyKind);assert(shared.anomaly==placeOf(7)&&shared.anomalyKind==BRANCH_GONE);gone[7]=false;run(8);printf("back: %d\n",shared.anomaly);assert(!shared.anomaly); // taken off is still gone
  post({{"fx","9"},{"c","ffffff,0028ff"},{"bri","5"}});run(3);post({{"measure","1"}});popK=7;popAt=0;run(9);assert(currents.missing==1<<7);run(3);assert(shared.anomaly==placeOf(7)&&shared.anomalyKind==BRANCH_DAMAGED);
  popK=-1;post({{"measure","1"}});run(9);assert(!currents.missing);run(3);assert(!shared.anomaly);puts("popped fuse, no data ok");}
 {post({{"measure","1"}});run(2);events.clear();shorted=true;run(.1);gone[6]=true;shorted=false;run(.5);assert(calibrating()&&shared.anomalyKind==OVERCURRENT);run(12);printf("a short while it measures: %skind %d\n",kinds().c_str(),shared.anomalyKind);assert(!calibrating()&&currents.missing==1<<6&&shared.anomaly==placeOf(6)&&shared.anomalyKind==BRANCH_DAMAGED);gone[6]=false;run(12);assert(!shared.anomaly);post({{"measure","1"}});run(9);assert(!currents.missing);}
 {events.clear();powered=0;shorted=true;run(60);printf("a hard short: %skind %d, power %d times\n",kinds().c_str(),shared.anomalyKind,powered);assert(shared.anomalyKind==OVERCURRENT&&shared.flags&HARD_SHORT&&shared.anomaly==-1&&powered==1&&!PINOUT[1]&&strip.quiet);
  post({{"on","0"}});run(1);post({{"on","1"}});post({{"fx","10"}});post({{"measure","1"}});run(20);assert(powered==1&&!PINOUT[1]&&shared.flags&HARD_SHORT);post({{"restart","1"}});assert(doReboot);
  Wire.latched=false;shorted=false;trip=Trip();shared.powerSettles=false;restorePower();leaveFlag(HARD_SHORT,false);post({{"on","1"}});if(calibrating())endCalibration();run(12);assert(!shared.anomaly&&PINOUT[1]);}
 {for(bool&g:gone)g=true;events.clear();powered=0;run(30);printf("all unplugged: %skind %d, power %d times\n",kinds().c_str(),shared.anomalyKind,powered);assert(shared.anomalyKind!=OVERCURRENT&&powered<=1&&PINOUT[1]&&shared.flags&NO_CURRENT);for(bool&g:gone)g=false;run(40);assert(!shared.anomaly&&!shared.flags);}
 // ---- a branch that takes too much: more than its picture, or it doesn't listen anymore
 {int yes=0,wrongOne=0,none=0,home=0,n=0;for(int way=0;way<2;way++)for(int k=0;k<SECTIONS;k++){if(!canGo(k)||(k==9&&way==0))continue;n++;const int id=all[dice()%all.size()];post({{"fx",way?std::to_string(id):"111"},{"c",themes[dice()%3]},{"night","8"},{"bri","5"}});run(33);if(way)stuckOn[k]=true;else leak[k]=.8;run(15);
   if(shared.anomalyKind==BRANCH_DAMAGED&&shared.anomaly==placeOf(k)){yes++;assert((findErrors(),worstError==SEVERE_ERROR));}else if(shared.anomaly>0||shared.anomalyKind==BRANCH_DAMAGED)wrongOne++;else none++;leak[k]=0;stuckOn[k]=false;run(6);home+=!shared.anomaly;}
  printf("%d branches that take too much: %d right, %d wrong, %d only -1 or nothing, %d back to normal\n",n,yes,wrongOne,none,home);assert(wrongOne==0&&yes>=n*2/3&&home==n);}
 // ---- before the power goes on, and right after
 {post({{"fx","9"},{"c","ffffff,0028ff"}});run(3);auto offOn=[&](double s){post({{"on","0"}});run(1.5);assert(!PINOUT[1]&&strip.quiet);powered=0;post({{"on","1"}});run(s);};
  offOn(.5);assert(PINOUT[1]&&stripsOn()&&!shared.flags&&powered==1);assert(turnOn.volts>11990&&turnOn.volts<12010&&turnOn.mA<200);
  for(int raw:{19200,6400}){Wire.volts=raw;offOn(3);if(shared.flags!=WRONG_VOLTAGE||powered)printf("   volts %.0f flags %d pin %d state %d powered %d quiet %d\n",turnOn.volts,shared.flags,PINOUT[1],shared.strips,powered,strip.quiet);assert(!PINOUT[1]&&strip.quiet&&shared.flags==WRONG_VOLTAGE&&(findErrors(),worstError==SEVERE_ERROR)&&!powered);AsyncWebServerRequest q;server.m.at("/menorah")(&q);assert(q.r.body.find("\"fl\":16")!=std::string::npos);Wire.volts=9600;run(1);assert(PINOUT[1]&&!shared.flags&&stripsOn());}
  Wire.volts=100;offOn(2);assert(PINOUT[1]&&stripsOn()&&shared.flags==NO_VOLTAGE&&!(findErrors(),worstError==SEVERE_ERROR));Wire.volts=9600;run(3);assert(!shared.flags);
  Wire.meterOn=false;offOn(1);assert(PINOUT[1]&&stripsOn()&&!meterLive&&!shared.flags);Wire.meterOn=true;Wire.mask=0;Wire.limit=0x7FFF;offOn(1);assert(!shared.flags&&stripsOn()&&meter.at);run(3);assert(Wire.mask==0x8001);
  // a short that is too small for the alert: cut, tried once more, then it stays off
  run(5);post({{"on","0"}});run(1.5);soft=6000;offOn(6);printf("a small short: kind %d flags %d, power %d times\n",shared.anomalyKind,shared.flags,powered);assert(!PINOUT[1]&&shared.flags&HARD_SHORT&&powered==2);soft=0;trip=Trip();shared.powerSettles=false;restorePower();leaveFlag(HARD_SHORT,false);run(10);assert(stripsOn()&&!shared.anomaly);
  post({{"on","0"}});run(1.5);soft=6000;post({{"on","1"}});run(.5);assert(shared.anomalyKind==OVERCURRENT&&!PINOUT[1]);soft=0;run(8);assert(stripsOn()&&!shared.anomaly&&!shared.flags);}
 // ---- a battery: over 12.4 V at the start, and slowly down. A supply that stays, or one that only sags with the load, is none
 {run(60*25);assert(!(shared.flags&LIKELY_BATTERY));auto from=[&](double v){post({{"on","0"}});run(1);Wire.volts=v*800;batteryFresh();post({{"on","1"}});};
  from(12.6);run(60*45);assert(!(shared.flags&LIKELY_BATTERY)); // stays the same
  from(13.3);for(int i=0;i<90&&!(shared.flags&LIKELY_BATTERY);i++){Wire.volts=lround((13.3-i*.002)*800);run(60);if(i<25)assert(!(shared.flags&LIKELY_BATTERY));}assert(shared.flags==LIKELY_BATTERY&&!(findErrors(),worstError==SEVERE_ERROR)&&!shared.anomaly);puts("a battery ok");leaveFlag(LIKELY_BATTERY,false);Wire.volts=9600;batteryFresh();run(1);}
 // ---- a bulb dies
 {post({{"fx","9"},{"c","ffffff,0028ff"},{"night","8"},{"bri","5"}});int yes=0,other=0,none=0,n=0;for(int k=0;k<SECTIONS;k++){if(lineFor(k)<0||!bulbOf(shared.model,lineFor(k),shared.adjust))continue;run(35);n++;events.clear();deadBulb[k]=true;run(15);if(shared.anomalyKind==BULB_DEAD)(shared.anomaly==placeOf(k)?yes:other)++;else none++;
   run(20);assert(events.size()<=1);deadBulb[k]=false;post({{"measure","1"}});run(9);assert(!shared.anomaly&&!currents.deadBulbs);}
  printf("%d bulbs die in Solid: %d right, %d wrong, %d the test didn't confirm\n",n,yes,other,none);assert(!other);
  // with a quiet meter, and bulbs that differ enough to tell them apart: then it names the right one
  jitter=.1;yes=other=none=n=0;std::vector<double> was;for(int k=0;k<SECTIONS;k++){was.push_back(TRUE_[k][4]);TRUE_[k][4]=20*pow(1.25,k==9?4:k);}post({{"measure","1"}});run(9);assert(!shared.anomaly);
  for(int k=0;k<SECTIONS;k++){if(lineFor(k)<0||!bulbOf(shared.model,lineFor(k),shared.adjust))continue;run(35);n++;events.clear();deadBulb[k]=true;run(15);if(shared.anomalyKind==BULB_DEAD)(shared.anomaly==placeOf(k)?yes:other)++;else none++;run(10);assert(events.size()<=1);deadBulb[k]=false;post({{"measure","1"}});run(9);assert(!shared.anomaly);}
  printf("%d bulbs that differ, a quiet meter: %d right, %d wrong, %d not confirmed\n",n,yes,other,none);assert(!other&&yes>=n-2);for(int k=0;k<SECTIONS;k++)TRUE_[k][4]=was[k];jitter=1;post({{"measure","1"}});run(9);
  deadBulb[1]=true;post({{"measure","1"}});run(9);printf("a dead bulb at the start: missing %lu, dead %lu, says %d kind %d\n",(unsigned long)currents.missing,(unsigned long)currents.deadBulbs,shared.anomaly,shared.anomalyKind);assert(!currents.missing&&currents.deadBulbs==2&&shared.anomaly==placeOf(1)&&shared.anomalyKind==BULB_DEAD);run(20);assert(shared.anomalyKind==BULB_DEAD);deadBulb[1]=false;post({{"measure","1"}});run(9);assert(!shared.anomaly);}
 // the sensor dies in the middle: the old table stays
 {const uint32_t made=currentsMade;post({{"measure","1"}});run(2);Wire.meterOn=false;run(9);assert(currentsMade==made&&!calibrating()&&currentsFit());}
 // the numbers
 {assert(tunesText()=="1,100,40,500,10,15,30,100,60,3,600,30000,2,16000,2000,1000,15,60,2500,9000,15500,80,200,70,70");post({{"tu","0,200,40,500,10,15,30,100,60,3,600,30000,2,16000,2000,1000,15,60,2500,9000,15500,80,200,70,70"}});assert(!measureAtStart&&stepTime==200);post({{"tu","0,20,40,500,10,15,30,100,60,3,600,30000,2,16000,2000,1000,15,60,2500,9000,15500,80,200,70,70"}});post({{"tu","1,2"}});assert(stepTime==200);JsonObject c;menorah.addToConfig(c);useTunes(nullptr);cfgHas=true;menorah.readFromConfig(c);assert(stepTime==200);post({{"reset","1"}});assert(stepTime==100);}
 {uint16_t v[TUNES];assert(!readTunes("0,200,40,500,10,15,30,100,60,3,600,30000,2",v)&&readTunes("0,200,40,500,10,15,30,100,60,3,600,30000,2",v,true)&&v[1]==200&&v[13]==16000&&v[15]==1000&&v[16]==15);} // saved by 13 numbers
 puts("CURRENT ALL OK");}
