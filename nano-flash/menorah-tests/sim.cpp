#include "../../usermods/menorah/menorah.cpp"
#include <iostream>
#include <sstream>
Strip strip;Srv server;Wf WiFi;
// like WLED: it makes the data lines again at the end of its loop
static void FRAME(){menorah.handleOverlayDraw();if(Wire.meterOn){long lit=0;for(uint32_t c:strip.s.px)lit+=R(c)+G(c)+B(c);Wire.shunt=2720+lit/64;}} // 3.4 A and what is lit
static void LOOP(){WLED_POWER();menorah.loop();configNeedsWrite=false;if(calibrating())FRAME();if(doInitBusses){doInitBusses=false;strip.finalizeInit();menorah.loop();}}
int main(){uint8_t pin[5]={5,255,255,255,255};unsigned at=0;const Model M=modelOf(PRESETS[0]);for(auto&q:M.s){busConfigs.emplace_back(22,pin,at,q.count+q.bulb);at+=q.count+q.bulb;}strip.finalizeInit();for(auto&b:BUSES)b.c.maMax=LINE_MILLIAMPS;strlcpy(shared.checkedVersion,MENORAH_VERSION,24);AIR={{"Shop","Abcd-1234"}};menorah.setup();LOOP();uint32_t seq=1;std::string l;
while(std::getline(std::cin,l)){MS+=100;std::istringstream i(l);std::string c,q;i>>c>>q;AsyncWebServerRequest r;
if(c=="LOG"){r.a["after"]=q;server.m.at("/log")(&r);std::cout<<r.r.body<<std::endl;}
else if(c=="BOOK"){LOOP();server.m.at("/logbook")(&r);std::string o=r.r.body;for(char&x:o)if(x=='\n')x='\t';std::cout<<o<<std::endl;}
else if(c=="CHECK"){server.m.at("/check")(&r);std::cout<<r.r.body<<std::endl;}
else if(c=="CURRENTS"){server.m.at("/currents")(&r);std::cout<<r.r.body<<std::endl;}
else if(c=="TOOL"){std::stringstream s(q);std::string kv;while(std::getline(s,kv,'&')){auto e=kv.find('=');r.a[kv.substr(0,e)]=kv.substr(e+1);}server.m.at("POST /tool")(&r);LOOP();std::cout<<r.r.body<<std::endl;}
else if(c=="LIT"){LOOP();strip.s.px.assign(strip.s.px.size(),0);menorah.handleOverlayDraw();std::string o;int a=-1,n=0;for(size_t i=0;i<strip.s.px.size();i++)if(strip.s.px[i]&0xFFFFFF){if(a<0)a=i;n++;}std::cout<<strip.s.px.size()<<" "<<a<<" "<<n<<std::endl;}
else if(c=="LINES"){std::string o;for(auto&b:BUSES)o+=std::to_string(b.c.pins[0])+":"+std::to_string(b.c.count)+":"+std::to_string(b.c.drv)+":"+std::to_string(b.c.colorOrder)+" ";std::cout<<o<<std::endl;}
else if(c=="COLORS"){LOOP();strip.s.px.assign(strip.s.px.size(),0);menorah.handleOverlayDraw();std::string o;for(auto&b:BUSES){std::map<uint32_t,int>m;for(int i=0;i<b.c.count;i++)m[strip.s.px[b.c.start+i]&0xFFFFFF]++;m.erase(0);char t[60];o+="[";for(auto&e:m){snprintf(t,60,"%06X*%d ",e.first,e.second);o+=t;}o+="]";}std::cout<<o<<std::endl;}
else if(c=="WIRE"){busConfigs.clear();busConfigs.emplace_back(22,pin,0,atoi(q.c_str()));strip.finalizeInit();LOOP();std::cout<<"ok"<<std::endl;}
else if(c=="PASS"){for(int i=atoi(q.c_str())*20;i>0;i--){MS+=50;WLED_POWER();menorah.loop();configNeedsWrite=false;if(calibrating())FRAME();}std::cout<<"ok"<<std::endl;}
else if(c=="CHIP"){Wire=Chip();{const int v=atoi(q.c_str());Wire.at=v%1000;Wire.uvOn=Wire.meterOn=v>=1000;Wire.uv=850;Wire.light=1500;Wire.volts=9600;Wire.shunt=2720;}const int8_t a=shared.pins[PIN_CLOCK];shared.pins[PIN_CLOCK]=-1;findChips();shared.pins[PIN_CLOCK]=a;LOOP();std::cout<<int(clockChip)<<std::endl;}
else if(c=="GET"){LOOP();server.m.at("/menorah")(&r);std::cout<<r.r.body<<std::endl;}
else if(c=="POST"){std::stringstream s(q);std::string kv;while(std::getline(s,kv,'&')){auto e=kv.find('=');r.a[kv.substr(0,e)]=kv.substr(e+1);}server.m.at("POST /menorah")(&r);LOOP();std::cout<<r.r.body<<std::endl;}
else if(c=="PRESS"){uint8_t m[13]={0x81,uint8_t(seq),uint8_t(seq>>8),0,0,0x20,(uint8_t)atoi(q.c_str()),1,90,1,2,3,4},a[6]={1,2,3,4,5,6};seq++;menorah.onEspNowMessage(a,m,13);LOOP();std::cout<<"ok"<<std::endl;}}}
