#include "../../usermods/menorah/menorah.cpp"
#include <cassert>
#include <chrono>
Strip strip;Srv server;Wf WiFi;
static uint8_t MAC1[6]={1,2,3,4,5,6},MAC2[6]={9,9,9,9,9,9};static uint32_t seq=5;
static void push(uint8_t code,int copies=6,uint8_t*mac=MAC1,uint8_t first=0x81){uint8_t m[13]={first,uint8_t(seq),uint8_t(seq>>8),0,0,0x20,code,1,90,1,2,3,4};seq++;for(int i=0;i<copies;i++)assert(menorah.onEspNowMessage(mac,m,13));menorah.loop();}
static const Model MODELS[2]={modelOf(PRESETS[0]),modelOf(PRESETS[1])};
int main(){
 for(int i=1;i<223;i++)strip.names[i]=i==143?WLEDS_RESERVED:"one of WLED's own";
 // the built-in counts of both sizes, as they were before they came from the shape
 {const int want[2][10]={{110,83,55,28,28,55,83,110,143,18},{66,49,33,16,16,33,49,66,92,0}};for(int m:{0,1}){assert(MODELS[m].sections==(m?9:10));for(int i=0;i<MODELS[m].sections;i++)assert(MODELS[m].s[i].count==want[m][i]&&MODELS[m].s[i].bulb==(m||i!=8)&&MODELS[m].s[i].tipFirst==(m||i!=8));}}
 buildMap(0);strip.s.px.assign(pixels.size(),0);menorah.setup();FILE*f=fopen("out.json","w");
 fprintf(f,"{\"px\":[");for(size_t i=0;i<pixels.size();i++)fprintf(f,"%s[%d,%.6f,%.6f,%.6f,%d]",i?",":"",pixels[i].arm,pixels[i].x,pixels[i].y,pixels[i].q,pixels[i].bulb);fprintf(f,"]");
 shared.night=5;float ts[]={.3,2.1,7.7,31.4};int ix[]={128,255,51,180};
 for(auto&e:EFFECTS){fprintf(f,",\"%d\":[",e.id);for(int k=0;k<4;k++){size_t n=strip.s.px.size();strip.s=Seg();strip.s.px.assign(n,7);strip.s.intensity=ix[k];strip.now=1000;e.run();strip.s.call=1;strip.s.step=(uint32_t)(ts[k]*16000);e.run();fprintf(f,"%s[",k?",":"");for(size_t i=0;i<n;i++)fprintf(f,"%s%u",i?",":"",strip.s.px[i]);fprintf(f,"]");}fprintf(f,"]");}
 fprintf(f,"}");fclose(f);
 // whole menorah through the theme: 110 = one solid color at a time, 109 = always fading
 {auto at=[&](int id,double sec){size_t n=strip.s.px.size();uint32_t a=strip.s.colors[0],b=strip.s.colors[1];strip.s=Seg();strip.s.colors[0]=a;strip.s.colors[1]=b;strip.s.px.assign(n,7);strip.now=1000;for(auto&e:EFFECTS)if(e.id==id){e.run();strip.s.call=1;strip.s.step=(uint32_t)(sec*16000);e.run();}uint32_t c=0;for(size_t i=0;i<n;i++){if(pixels[i].bulb)assert(!strip.s.px[i]);else{if(!c)c=strip.s.px[i];assert(strip.s.px[i]==c);}}return c;};
 strip.s.colors[0]=0xFF0000;strip.s.colors[1]=0x00FF00;shared.moreColors[0]=0x0000FF;shared.themeSize=3;for(int sm:{0,1}){shared.themeSmooth=sm;
 uint32_t want[4]={0xFF0000,0x00FF00,0x0000FF,0xFF0000};for(int i=0;i<4;i++){assert(at(110,i*2+.01)==want[i]&&at(110,i*2+1.99)==want[i]);assert(at(109,i*3)==want[i]);}assert(at(109,1.5)==0x7F8000);}
 shared.themeSmooth=false;shared.themeSize=2;strip.s.colors[0]=0xFFFFFF;strip.s.colors[1]=0x28FF;puts("109 and 110 ok");}
 // long run, odd lengths, all settings
 for(auto&e:EFFECTS)for(int len:{1,7,60,722})for(int z:{0,51,255}){strip.s=Seg();strip.s.px.assign(len,7);strip.s.intensity=z;strip.s.call=1;for(uint32_t st:{0u,4000000000u}){strip.s.step=st;e.run();}}
 // remote, on a real-size menorah
 shared.night=1;strip.s=Seg();strip.s.px.assign(722,0);uint8_t junk[5]={1,2,3,4,5};assert(!menorah.onEspNowMessage(MAC1,junk,5));
 menorah.loop();auto&s=strip.s;assert(enableESPNow&&s.mode==18&&bri==255&&s.colors[0]==START_A&&s.colors[1]==START_B);
 push(2,6);assert(bri==0);push(1,6,MAC1,0x91);assert(bri==255);
 push(3);assert(shared.night==2);for(int i=0;i<7;i++)push(3);assert(shared.night==0);push(3);assert(shared.night==1);
 std::string order;int inMine=0;for(uint8_t n:START_MINE)inMine+=isEffect(n);for(int i=0;i<inMine;i++){push(19);order+=std::to_string(s.mode)+" ";}printf("S4 order: %s\n",order.c_str());assert(s.mode==18);push(18);assert(s.mode==11);push(19);
 printf("S5:");for(int i=0;i<9;i++){push(20);assert(s.colors[0]!=s.colors[1]);printf(" %06X",s.colors[0]);}puts("");push(22);assert(s.colors[0]!=s.colors[1]);
 printf("S2:");for(int i=0;i<6;i++){push(17);printf(" %d",s.speed*100/255);}printf("  S1:");for(int i=0;i<6;i++){push(16);printf(" %d",s.intensity*100/255);}printf("  S6:");for(int i=0;i<6;i++){push(21);printf(" %d",s.speed*100/255);}puts("");
 assert(s.speed!=128&&s.intensity!=128);push(19);assert(s.speed==128&&s.intensity==128);push(17);push(18);assert(s.speed==128&&s.intensity==128); // always back to the effect's own start
 push(2);push(19);assert(bri==255);push(22);
 // two remotes at once, interleaved copies
 uint8_t a[13]={0x81,200,0,0,0,0x20,3},b[13]={0x81,77,0,0,0,0x20,3};uint8_t n0=shared.night;for(int i=0;i<5;i++){menorah.onEspNowMessage(MAC1,a,13);menorah.onEspNowMessage(MAC2,b,13);}menorah.loop();assert(shared.night==(n0+2)%9);
 // pairing. MAC1 ends in 040506, MAC2 in 090909
 {auto ask=[&](std::map<std::string,std::string>m){AsyncWebServerRequest q;q.a=m;server.m.at("POST /menorah")(&q);menorah.loop();};auto pr=[&]{AsyncWebServerRequest q;server.m.at("/menorah")(&q);const std::string&b=q.r.body;size_t i=b.find("\"pair\":\"")+8;return b.substr(i,b.find('"',i)-i);};
 shared.night=1;assert(pr()=="");ask({{"pairing","1"}});push(3,6,MAC2);assert(shared.night==2&&pr()=="");push(2);assert(bri==0);push(1,6,MAC2);assert(bri==0&&pr()=="090909"); // ON only pairs
 push(3);assert(shared.night==2);push(3,6,MAC2);assert(shared.night==3);push(1);assert(bri==0);push(1,6,MAC2);assert(bri==255); // the other remote does nothing now
 ask({{"pairing","1"}});push(1,6,MAC2);assert(pr()=="090909");push(1);assert(pr()=="090909,040506");push(3);assert(shared.night==4);
 ask({{"pair","090909"}});push(3);assert(shared.night==4);ask({{"pairing","1"}});ask({{"pairing","0"}});push(1);assert(pr()=="090909");ask({{"pairing","1"}});MS+=30500;push(1);assert(pr()=="090909");
 ask({{"pair","4A2F1C,xyz,12,91B07E,4A2F1C,C35D28,0E6FA4,111111"}});assert(pr()=="4A2F1C,91B07E,C35D28,0E6FA4");ask({{"pairing","1"}});push(1);assert(pr()=="4A2F1C,91B07E,C35D28,0E6FA4");
 {JsonObject r;cfgHas=true;menorah.addToConfig(r);setPaired(Paired());MenorahUsermod boot;boot.readFromConfig(r);assert(pr()=="4A2F1C,91B07E,C35D28,0E6FA4");CFG.clear();CFGS.clear();cfgHas=false;}
 ask({{"pair",""}});assert(pr()=="");push(3);assert(shared.night==5);shared.night=1;bri=255;puts("pairing ok");}
 // brightness: bulbs stay, branches dim
 shared.night=3;s.px.assign(722,0xFFFFFF);menorah.handleOverlayDraw();printf("100%%: led %02X\n",s.px[5]&255);
 for(int i=0;i<5;i++){push(8);s.px.assign(722,0xFFFFFF);menorah.handleOverlayDraw();int on=0,bl=0;for(size_t k=0;k<722;k++)if(pixels[k].bulb){bl++;on+=s.px[k]==0xFFFFFF;}printf("down: led after gamma %.0f%%, bulbs on %d of %d\n",100*pow((s.px[5]&255)/255.,2.2),on,bl);}
 push(8);push(9);
 // Count the nights: shamash first, then one bulb at a time from shared.night 1, never past tonight. Every other effect: tonight's number
 {auto on=[&](double sec){s.step=(uint32_t)(sec*16000);s.px.assign(722,0);menorah.handleOverlayDraw();std::string o;for(int k=0;k<9;k++)for(size_t i=0;i<722;i++)if(pixels[i].bulb&&NIGHT_OF_ARM[pixels[i].arm]==k&&s.px[i])o+=char('0'+k);return o;};const uint8_t m0=s.mode,n0=shared.night;
 for(int n:{1,4,8}){s.mode=18;shared.night=n;const std::string all=std::string("012345678").substr(0,n+1);assert(on(0)==all&&on(500)==all);s.mode=19;assert(on(0)==""&&on(1.0)==""&&on(1.05)=="0"&&on(2.6)=="0"&&on(2.63)=="01");for(int k=1;k<=n;k++)assert(on((k+.85)/.7)==all.substr(0,k+1));assert(on((n+5)/.7+.1)==all&&on(0)==all);s.mode=18;assert(on(0)==all);}
 s.mode=19;shared.night=0;assert(on(0)==""&&on(60)=="");s.mode=m0;shared.night=n0;s.step=0;puts("bulbs ok");}
 // the homepage
 auto post=[&](std::map<std::string,std::string>m){AsyncWebServerRequest q;q.a=m;server.m.at("POST /menorah")(&q);};auto get=[&]{AsyncWebServerRequest q;server.m.at("/menorah")(&q);return q.r.body;};
 {AsyncWebServerRequest q;assert(server.hd["/"].f(&q));q.a["wled"]="";assert(!server.hd["/"].f(&q));server.m.at("/")(&q);assert(q.r.body.size()==PAGE_MENORAH_LENGTH&&q.r.h["Content-Encoding"]=="gzip"&&(uint8_t)q.r.body[0]==0x1f);}
 post({{"on","0"}});post({{"bri","2"},{"night","6"},{"fx","112"}});post({{"c","ff0000,00ff00,0000ff"},{"sm","1"},{"rb","0"}});assert(s.mode!=112);menorah.loop();
 assert(bri==0&&shared.night==6&&s.mode==112&&shared.themeSize==3&&shared.themeSmooth&&s.colors[0]==0xFF0000&&shared.moreColors[0]==0xFF);puts(get().c_str());
 for(int k=0;k<4;k++)printf("%06X ",themeColor(k/3.f+(k==3?-.5f:0)));puts("");
 post({{"on","1"},{"c","ff0000,ffff00,00ff00,00ffff,0000ff,ff00ff"},{"sm","1"}});menorah.loop();assert(bri==255&&shared.themeSize==6&&themeColor(0)==0xFF0000&&themeColor(1/12.)==0xFF8000);
 s.mode=18;s.step=0;assert(colorA()==0xFF0000&&colorB()==0x00FFFF);s.mode=9;s.step=16000*5;assert(colorA()==0xFF0000);s.mode=18;assert(colorA()!=0xFF0000);push(22);assert(s.colors[0]==0xFF0000&&s.colors[1]==0xFFFFFF&&shared.themeSize==2);
 post({{"mine","48,5,999,48,71,-5,abc"}});menorah.loop();push(19);assert(s.mode==48);push(19);assert(s.mode==5);push(18);push(18);assert(s.mode==71);
 post({{"fx","9"}});menorah.loop();assert(s.mode==9);push(17);assert(s.speed==128);strip.s.call=0;strip.fx[9]();
 // S5 and S7 on a theme of three colors: only A and B stay, not blended
 for(int k:{20,22}){post({{"c","0f5fc8,ffbe00,ffffff"},{"sm","1"}});menorah.loop();assert(shared.themeSize==3&&shared.themeSmooth);push(k);assert(shared.themeSize==2&&!shared.themeSmooth&&s.colors[k==22]==0xFFFFFF&&s.colors[k==20]==(k==20?0xFFBE00u:0x0F5FC8u));}
 post({{"fx","55"},{"bri","9"},{"night","-1"},{"c","ff"},{"mine",""},{"sx","300"}});std::string g0=get();menorah.loop();assert(get()==g0);
 post({{"c","102030,405060,708090,a0b0c0,d0e0f0,ffffff,111111"},{"sx","200"},{"ix","77"},{"fx","124"}});menorah.loop();assert(shared.themeSize==6&&s.speed==200&&s.intensity==77);puts(get().c_str());
 post({{"sm","1"}});menorah.loop();configNeedsWrite=false;
 // save and restore
 assert(!configNeedsWrite);MS+=6000;menorah.loop();assert(configNeedsWrite);JsonObject r;menorah.addToConfig(r);cfgHas=true;MenorahUsermod two;JsonObject r2;assert(two.readFromConfig(r2));printf("saved: night %u level %u effect %u smooth %u theme %s mine %s\n",CFG["night"],CFG["level"],CFG["effect"],CFG["smooth"],CFGS["theme"].c_str(),CFGS["mine"].c_str());
 std::string b4=get();s.mode=0;shared.themeSize=2;shared.themeSmooth=false;s.colors[0]=s.colors[1]=0;s.speed=s.intensity=128;{shared=Shared();MenorahUsermod boot;assert(boot.readFromConfig(r2));boot.setup();boot.loop();std::string a=get();puts(b4.c_str());puts(a.c_str());assert(shared.themeSize==6&&shared.themeSmooth&&s.colors[0]==0x102030&&s.mode==124&&shared.moreColors[3]==0xffffff&&s.speed==128&&s.intensity==128);}menorah.setup();
 {auto keep=CFGS;CFGS.clear();CFG["effect"]=200;shared=Shared();MenorahUsermod old;assert(!old.readFromConfig(r2));old.setup();old.loop();assert(s.mode==18&&s.colors[0]==START_A);CFGS=keep;menorah.setup();}
 {auto keep=CFGS;const bool had=cfgHas;CFGS.erase("checked");cfgHas=true;shared=Shared();MenorahUsermod upd;JsonObject r3;upd.readFromConfig(r3);assert(!strcmp(shared.checkedVersion,"older")); // updated from a version without the self-check: not a first start
  cfgHas=false;shared=Shared();MenorahUsermod fresh;fresh.readFromConfig(r3);assert(!shared.checkedVersion[0]);CFGS=keep;cfgHas=had;shared=Shared();menorah.readFromConfig(r3);menorah.setup();} // never set up: it is
 // bench: one strip shows the shared.night, then one-branch mode
 s.px.assign(60,0x102030);push(3);menorah.handleOverlayDraw();int w=0;for(int i=0;i<9;i++)w+=s.px[i]==0xFFFFFF;assert(w==shared.night);
 CFGS.erase("shape");CFG["model"]=2;menorah.readFromConfig(r);menorah.loop();assert(pixels.size()==60&&pixels[0].bulb);s.px.assign(60,0);menorah.handleOverlayDraw();printf("one branch: bulb %06X at shared.night %d\n",s.px[0],shared.night);s.px.assign(111,0);menorah.loop();assert(pixels.size()==111);
 AsyncWebServerRequest q;server.m.at("/remote")(&q);printf("remote page %zu bytes: %s\n",q.r.body.size(),q.r.body.substr(q.r.body.find("<table>"),170).c_str());FILE*h=fopen("/tmp/remote.html","w");fputs(q.r.body.c_str(),h);fclose(h);
 // the log: every press once, with code, remote and age
 auto lg=[&](unsigned long a){AsyncWebServerRequest q;if(a)q.a["after"]=std::to_string(a);server.m.at("/log")(&q);return q.r.body;};auto cnt=[](const std::string&x,const char*w){int n=0;for(size_t i=0;(i=x.find(w,i))!=std::string::npos;i++)n++;return n;};
 uint32_t n1=pressCount;assert(cnt(lg(n1),"[")==1);push(16);MS+=1500;push(22,6,MAC2);std::string l2=lg(n1);puts(l2.c_str());assert(cnt(l2,"[")==3&&l2.find("[1500,16,\"040506\"")!=std::string::npos&&l2.find("[0,22,\"090909\"")!=std::string::npos);
 menorah.onEspNowMessage(MAC1,junk,5);assert(lg(n1+2).find("[0,-1,\"040506\",\"0102030405\"]")!=std::string::npos);
 for(int i=0;i<40;i++)push(9);assert(cnt(lg(0),"[")==33&&cnt(lg(999999),"[")==33&&cnt(lg(pressCount-2),"[")==3&&get().find("\"lg\":"+std::to_string(pressCount))!=std::string::npos);
 // Count LEDs
 uint8_t pin[5]={5,255,255,255,255};auto wire=[&](std::vector<int>c,int mdl){busConfigs.clear();unsigned at=0;for(int k:c){busConfigs.emplace_back(22,pin,at,k,1,false,0,0,0,55,850,0,"");at+=k;}strip.finalizeInit();CFGS.erase("shape");CFG["model"]=mdl;menorah.readFromConfig(r);menorah.loop();};
 auto count=[&](int s,int n){AsyncWebServerRequest q;if(s>=0)q.a={{"s",std::to_string(s)},{"n",std::to_string(n)}};server.m.at("POST /tool")(&q);menorah.loop();strip.s.px.assign(strip.s.px.size(),0x777777);menorah.handleOverlayDraw();return q.r.body;};
 auto lit=[&](unsigned first,int n){for(unsigned i=0;i<strip.s.px.size();i++){int k=(int)i-(int)first+1;uint32_t w=k<1||k>n?0:k==n?0xFF0000:k%10?0x6E6E6E:0x003CFF;if((strip.s.px[i]&0xFFFFFF)!=w){printf("LED %u is %06X, want %06X\n",i,strip.s.px[i],w);return false;}}return true;};
 wire({30},0);push(1);assert(count(8,1)=="{\"one\":1,\"bulb\":0}");assert(lit(0,1)&&strip.s.px.size()>=631);int in0=inits;for(int n:{2,10,11,30,31,144,600}){count(8,n);assert(lit(0,n));}count(0,25);assert(lit(0,25)&&inits==in0);puts("bench strip: counts past its set length");
 {int e=strip.s.mode;uint8_t nn=shared.night;std::string m0=get();push(4+15);push(3);push(2);assert(strip.s.mode==e&&shared.night==nn&&bri==255);} // presses only go to the log
 post({{"night","4"}});menorah.loop();assert(shared.night==4&&lit(0,25)); configNeedsWrite=false;MS+=6000;count(0,25);menorah.loop();assert(!configNeedsWrite);
 assert(count(-1,0)!="");assert(strip.s.px.size()==30&&BUSES[0].c.count==30&&BUSES[0].c.pins[0]==5&&strip.s.px[0]==strip.s.px[29]);menorah.loop();assert(configNeedsWrite);
 push(2);count(8,5);assert(bri==255&&lit(0,5)&&get().find("\"on\":0")!=std::string::npos);MS+=9000;menorah.loop();assert(strip.s.px.size()>30);MS+=1500;menorah.loop();assert(strip.s.px.size()==30&&bri==0);puts("page gone: back to normal, lights off again");push(1);
 count(3,4);post({{"on","0"}});menorah.loop();assert(bri==255);count(-1,0);assert(bri==0);push(1);
 wire({60},2);count(8,12);assert(lit(1,12));menorah.loop();assert(lit(1,12));count(-1,0);assert(strip.s.px.size()==60&&pixels.size()==60);
 for(int mdl:{0,1}){std::vector<int>c;for(int i=0;i<MODELS[mdl].sections;i++)c.push_back(MODELS[mdl].s[i].count+MODELS[mdl].s[i].bulb);wire(c,mdl);size_t full=strip.s.px.size();assert(full==pixels.size());
  for(int k=0;k<MODELS[mdl].sections;k++){auto&q=MODELS[mdl].s[k];int s=q.arm==4&&k==9?9:q.arm;unsigned first=0;for(int i=0;i<k;i++)first+=c[i];for(int n:{1,(int)q.count,q.count+25,600}){count(s,n);assert(lit(first+q.bulb,n)&&BUSES[k].c.start==first&&BUSES[k].c.count>=n+q.bulb);}}
  count(-1,0);assert(strip.s.px.size()==full);for(int i=0;i<MODELS[mdl].sections;i++)assert(BUSES[i].c.count==c[i]);
  wire({(int)full},mdl);count(5,28);unsigned f5=c[0]+c[1]+c[2];assert(lit(f5+1,28));count(-1,0);}
 puts("one line per section and all on one line, both sizes: right LEDs");
 {std::vector<int>c;for(int i=0;i<MODELS[0].sections;i++)c.push_back(MODELS[0].s[i].count+MODELS[0].s[i].bulb);wire(c,0); // the visual check (Jan 1): by itself, 10 s level lines moving, 10 s upright lines moving, 10 s red dots on the ends
  auto ask=[&](const char*k,const char*v){AsyncWebServerRequest q;q.a={{k,v}};server.m.at("POST /menorah")(&q);menorah.loop();menorah.loop();};
  auto draw=[&]{menorah.loop();strip.s.px.assign(strip.s.px.size(),0x777777);menorah.handleOverlayDraw();};
  auto lights=[&]{std::vector<bool>v;for(size_t i=0;i<pixels.size();i++)v.push_back((strip.s.px[i]&0xFFFFFF)==0xFFFFFF);return v;};
  auto near=[](float p,float off,float gap){float d=fmodf(p-off,gap);if(d<0)d+=gap;return std::min(d,gap-d);};
  ask("visual","1");assert(tool.kind==VISUAL&&visualAt()>=0);{AsyncWebServerRequest q;server.m.at("/menorah")(&q);assert(q.r.body.find("\"vc\":")!=std::string::npos);}
  for(int part=0;part<2;part++){std::vector<bool>first;for(int k=0;k<3;k++){draw();const auto v=lights();const float m=(float)(visualAt()%VISUAL_MOVE)/VISUAL_MOVE;int on=0;
    for(size_t i=0;i<pixels.size();i++){const Pixel&p=pixels[i];const bool want=part==0?near(p.y,m/6.0f,1/6.0f)<.03f:near(p.x,m*.4f,.4f)<.04f;assert(v[i]==want);on+=v[i];assert(v[i]||(strip.s.px[i]&0xFFFFFF)==0);}
    assert(on>3*(part?9:4));if(!k)first=v;else if(k==1)assert(v!=first);MS+=700;} // several lines, and they move
   MS+=VISUAL_PART-2100;}
  // the ends (Aharon, Jan 1): every line a little longer, its first and last LED green, red after the last and on the last LED to skip, never on a bulb
  auto ends=[&]{draw();assert(countLine==ENDS_LINES);size_t at=0;int bulbs=0;for(size_t i=0;i<lines.size();i++){const int sk=lines[i].skipAmount,cnt=lines[i].count,b=endsBulb[i];bulbs+=b;
    for(int j=0;j<sk+cnt+1;j++){const uint32_t c=strip.s.px[at+j]&0xFFFFFF,want=j==sk+b||j==sk+cnt-1?0x00FF00:j==sk+cnt||(sk&&j==sk-1)?0xFF0000:0;assert(c==want);}at+=sk+cnt+1;}
    assert(at==strip.s.px.size()&&bulbs==9);};
  ends();
  MS+=VISUAL_PART;draw();assert(!toolOn()&&visualAt()<0&&strip.s.px.size()==pixels.size()); // over by itself
  auto skipAll=[&](int k){for(auto&b:BUSES){b.c.skipAmount=k;busConfigs.push_back(b.c);}strip.finalizeInit();};
  skipAll(2);ask("visual","1");MS+=2*VISUAL_PART;ends();assert(strip.s.px.size()==pixels.size()+10*3); // 2 LEDs to skip on every line: the second one red
  ask("visual","0");assert(!toolOn()&&BUSES.size()==10&&BUSES[0].c.skipAmount==2&&strip.s.px.size()==pixels.size());skipAll(0);
  ask("visual","1");assert(tool.kind==VISUAL);ask("visual","0");assert(!toolOn()&&visualAt()<0); // and it stops when asked
  {AsyncWebServerRequest q;q.a={{"a","3"}};server.m.at("POST /tool")(&q);menorah.loop();}assert(!toolOn()); // the page can't start it step by step anymore
  puts("visual check ok");}
 {auto ask=[&](std::map<std::string,std::string>m){AsyncWebServerRequest q;q.a=m;server.m.at("POST /menorah")(&q);for(int k=0;k<3;k++){MS+=600;menorah.loop();}}; // the sensor test (Jan 1): made-up readings in the same values, for 10 minutes
  auto st=[&]{AsyncWebServerRequest q;server.m.at("/menorah")(&q);return q.r.body;};
  const uint32_t real=clockNow();ask({{"fake","1"},{"fv","9000"},{"fi","2500"},{"fu","900"},{"fz","1800000000"}});
  assert(fakeLeft()>590&&uvNow==900&&meter.milliVolts==9000&&abs((int)meter.milliAmps-2500)<30&&meterLive&&clockNow()>=1800000000u&&clockNow()<1800000010u);{const std::string s=st();assert(s.find("\"fk\":")!=std::string::npos&&s.find("\"fk\":-1")==std::string::npos);}
  MS+=FAKE_LASTS;ask({});assert(fakeLeft()<0&&clockNow()<1800000000u&&(!real||clockNow()>=real)&&uvNow!=900); // over by itself
  ask({{"fake","1"},{"fu","5"}});assert(uvNow==5&&clockNow()<1800000000u);ask({{"fake","0"}});assert(fakeLeft()<0&&uvNow!=5);
  ask({{"fake","1"},{"fv","99999"}});assert(fakeLeft()<0); // nothing usable: stays off
  puts("sensor test ok");}
 // Advanced page: one data line per section, shared.pins, calibration, reset
 {auto wled=[&]{menorah.loop();if(doInitBusses){doInitBusses=false;strip.finalizeInit();for(auto&b:BUSES)assert(b.c.count<=COUNT_MAX+1);}menorah.loop();strip.s.px.assign(strip.s.px.size(),0xFFFFFF);menorah.handleOverlayDraw();};
 wire({30},0);BusManager::MAXMA=850;post({{"cal",""}});wled();assert(BUSES.size()==10&&strip.s.px.size()==722&&pixels.size()==722&&BusManager::MAXMA==0&&BUSES[0].c.maMax==LINE_MILLIAMPS&&BUSES[0].c.pins[0]==5&&BUSES[4].c.drv==1&&BUSES[0].c.colorOrder==1);
 int i0=inits;post({{"cal","8:2:0:0:0"}});wled();assert(inits==i0&&get().find("8:2:0:0:0")!=std::string::npos); // a shift alone doesn't restart the lights
 post({{"cal","8:0:-10:1:1,9:1:2:0:1,12:1:1:1:1"}});wled();assert(BUSES[0].c.count==101&&BUSES[9].c.count==21&&strip.s.px.size()==714&&pixels[1].u<.01f&&pixels[100].u>.99f);
 BUSES[0].c.maMax=3000;std::string bad[]={"5,5,7,8,9,10,17,18,21,38,1,2,3,4,13,47,48,11,12","5,6","-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,1,2,3,4,13,47,48,11,12","5,6,7,8,9,10,17,18,21,99,1,2,3,4,13,47,48,11,12"};i0=inits;std::string g1=get();for(auto&b:bad){post({{"pins",b}});wled();}assert(inits==i0&&pinsText()=="5,6,7,8,9,10,17,18,21,38,1,2,3,4,13,47,48,11,12,14,44");
 post({{"pins","6,-1,7,8,9,10,17,18,20,38,1,2,3,4,13,47,48,11,12"}});wled();menorah.loop();assert(BUSES.size()==9&&BUSES[0].c.maMax==3000&&BUSES[1].c.pins[0]==7&&pixels.size()==strip.s.px.size()&&get().find("\"bad\":16")!=std::string::npos); // shared.night 2 not used, the stem's pin refused
 count(7,5);for(auto c:strip.s.px)assert(!c);count(6,5);{int n=0;for(auto c:strip.s.px)n+=c!=0;assert(n==5);}count(-1,0);
 // saved and read back
 menorah.addToConfig(r);{std::string c0=CFGS["cal"],p0=CFGS["pins"];for(auto&a:shared.adjust)a=Adjust();memset(shared.pins,0,sizeof(shared.pins));menorah.readFromConfig(r);assert(adjustText()==c0&&pinsText()==p0&&c0=="8:0:-10:1:1,9:1:2:0:1");}
 // a save while counting: the lines go back first, then counting goes on
 count(8,5);post({{"cal","8:0:20:0:1"}});wled();assert(BUSES[0].c.count>600&&strip.s.px[1]);count(-1,0);assert(BUSES[0].c.count==131);
 post({{"co","2"}});wled();for(auto&b:BUSES)assert(b.c.colorOrder==2);
 for(int k:{1,3,4,5,6,7,8,9,2,0}){post({{"st",std::to_string(k)}});wled();for(auto&b:BUSES)assert(b.c.type==STRIPS[k].type&&b.c.ma==STRIPS[k].milliAmps&&b.c.colorOrder==2&&b.c.maMax==3000);assert(get().find("\"st\":"+std::to_string(k))!=std::string::npos);}post({{"st","10"}});i0=inits;wled();assert(inits==i0);post({{"st","1"}});wled();
 post({{"ft","6"}});wled();assert(BUSES.size()==8&&BUSES[0].c.ma==255&&adjustText()==""&&pixels.size()==strip.s.px.size());
 strlcpy(shared.checkedVersion,"0.5.8",sizeof(shared.checkedVersion));checked.magic=CHECK_MAGIC;FILES[CHECK_FILE]="x";shared.checkTries=2;const int sz0=shared.size;PINLOW[FACTORY_PINS[PIN_SIZE_SWITCH]]=sz0==1; // the switch in the box says the size it is now
 setPaired(readPaired("090909"));post({{"reset","1"}});wled();assert(!paired.count);assert(!shared.checkedVersion[0]&&checked.magic!=CHECK_MAGIC&&!FILES.count(CHECK_FILE)&&!shared.checkTries&&shared.size==sz0); // a hard reset forgets the self-check and reads the switch again (Aharon, Jan 1)
 PINLOW[FACTORY_PINS[PIN_SIZE_SWITCH]]=false;
 assert(BUSES.size()==9&&BUSES[0].c.pins[0]==5&&BUSES[0].c.colorOrder==2&&strip.s.mode==18&&shared.night==1);
 // the technical settings: refused, kept, saved, and gone again
 {post({{"cal","8:0:-10:1:1,0:2:0:0:0"}});wled();i0=inits;for(auto&b:{"","120","0,0,0,0,0,0,0,0,0","120,92,39.5,130,110,5,12,60,1","72,55,39.5,61,65.2,5,0,60,x","72,55,39.5,61,65.2,5,0,60,1,2","inf,55,39.5,61,65.2,5,0,60,1"})post({{"sh",b}});wled();assert(shared.shape.height==72&&inits==i0);
  for(auto&k:{"sp","wh","mx"})post({{k,"99999"}});wled();assert(inits==i0&&shared.skip==0&&shared.white==0);
  post({{"sh","100,80,45,90,95.5,4,10,60,3"},{"sp","2"},{"wh","1"},{"mx","2500"}});wled();menorah.loop();assert(BUSES.size()==10&&shared.model.sections==10&&BUSES[0].c.count==56+1&&BUSES[0].c.skipAmount==2&&BUSES[0].c.aw==1&&BUSES[9].c.maMax==2500&&pixels.size()==strip.s.px.size());
  assert(shapeText()=="100,80,45,90,95.5,4,10,60,3"&&get().find("\"wh\":1,\"sp\":2,\"mx\":2500")!=std::string::npos);
  for(auto&e:EFFECTS){strip.s.mode=e.id;strip.s.call=1;for(uint32_t t:{16000u*3,16000u*11,16000u*19}){strip.s.step=t;e.run();}}
  const unsigned full=BUSES[0].c.count;post({{"cal","8:0:-10:1:1:1"}});wled();assert(BUSES[0].c.count==shared.model.s[0].count-10&&BUSES[0].c.count<full&&!pixels[0].bulb);count(8,3);assert(strip.s.px[0]&&strip.s.px[2]&&!strip.s.px[3]);count(-1,0);
  menorah.addToConfig(r);const std::string c0=adjustText();shared=Shared();MenorahUsermod boot;boot.readFromConfig(r);assert(shapeText()=="100,80,45,90,95.5,4,10,60,3"&&adjustText()==c0&&c0.find("8:0:-10:1:1:1")!=std::string::npos);
  CFGS.erase("shape");shared=Shared();assert(!boot.readFromConfig(r)&&shared.size==1&&shared.shape.height==72); // saved by an older version
  menorah.setup();menorah.loop();wled();PINLOW[FACTORY_PINS[PIN_SIZE_SWITCH]]=true;post({{"reset","1"}});wled();PINLOW[FACTORY_PINS[PIN_SIZE_SWITCH]]=false;assert(shapeText()=="72,55,39.5,61,65.2,5,0,60,1"&&BUSES.size()==9&&BUSES[0].c.skipAmount==2); /* the switch says 6 ft */post({{"sp","0"},{"wh","0"},{"mx","5000"}});wled();puts("technical settings ok");}
 // a new start with the same settings changes nothing
 {menorah.addToConfig(r);i0=inits;shared=Shared();MenorahUsermod boot;boot.readFromConfig(r);boot.setup();boot.loop();assert(!doInitBusses&&inits==i0);menorah.setup();}
 puts("lines, shared.pins, calibration, size, reset ok");}
 {int ours=0;for(int i=0;i<223;i++)ours+=strip.names[i]!=WLEDS_RESERVED;assert(ours==1+(int)(sizeof(EFFECTS)/sizeof(EFFECTS[0]))&&strip.fx.size()+1==(size_t)ours&&!strcmp(strip.names[0],"Solid"));} // WLED's own are off the list
 // files to save: a phone's pop-up browser can't save what the page made itself (Jan 1)
 {auto post=[](const std::string&name,const std::string&text,size_t part){for(size_t i=0;i<text.size()||!i;i+=part){AsyncWebServerRequest q;const size_t n=std::min(part,text.size()-i);server.body.at("POST /download")(&q,(uint8_t*)text.data()+i,n,i,text.size());if(!text.size())break;}AsyncWebServerRequest q;q.a["name"]=name;server.m.at("POST /download")(&q);return q.r.code;};
  auto get=[]{AsyncWebServerRequest q;server.m.at("/download")(&q);return q.r;};
  assert(get().code==404);std::string big(1000,'x');for(int i=0;i<1000;i++)big[i]='a'+i%26;
  assert(post("menorah-support-2027-01-01.json",big,300)==200);{auto r=get();assert(r.code==200&&r.body==big&&r.type=="application/json"&&r.h["Content-Disposition"]=="attachment; filename=\"menorah-support-2027-01-01.json\"");}
  assert(post("../cfg.json",big,300)==400&&get().code==404);assert(post("a b.txt",big,300)==400);assert(post("menorah.exe",big,300)==400);
  assert(post("menorah-setup.json",std::string(500*1024,'y'),4096)==400&&get().code==404); // too big
  assert(post("menorah-setup-10ft.json","{}",10)==200&&get().body=="{}");
  AsyncWebServerRequest q;q.a["dl"]="menorah-log-2027-01-01.txt";server.m.at("/logbook")(&q);assert(q.r.h["Content-Disposition"]=="attachment; filename=\"menorah-log-2027-01-01.txt\"");
  AsyncWebServerRequest w;server.m.at("/logbook")(&w);assert(!w.r.h.count("Content-Disposition"));AsyncWebServerRequest b;b.a["dl"]="x\";\"y.txt";server.m.at("/logbook")(&b);assert(!b.r.h.count("Content-Disposition"));
  puts("downloads ok");}
 puts("ALL OK");}
