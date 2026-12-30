// Draws every firmware effect at a few moments, settings and themes, for match.js to compare with the page
#include "../../usermods/menorah/menorah.cpp"
Strip strip;Srv server;Wf WiFi;
int main(){
 const std::vector<std::vector<uint32_t>>themes={{0x0028FF,0xFFFFFF},{0x0F5FC8,0xFFBE00,0xFFFFFF},{0xFF0000,0xFFFF00,0x00FF00,0x00FFFF,0x0000FF,0xFF00FF},{0x0019BE,0x009655,0xFF960A,0xBE001E,0x5A00AA}};
 const double times[]={.3,2.1,7.7,31.4,4000.6};const int amounts[]={128,255,51,180,26};
 for(auto&e:EFFECTS)for(int v=1;v<256;v+=2)printf("V %d %d %.6f\n",e.id,v,fxRate(e.id,v));
 for(int v=0;v<256;v++){strip.s.intensity=v;printf("I %d %.6f\n",v,fxIntensity());}
 for(auto&e:EFFECTS){const Start&s=startOf(e.id);printf("N %d %d %d\n",e.id,s.speed,s.intensity);}
 for(int size:{0,1}){useSize(size);buildMap(0);for(int night:{0,3,8})for(auto&e:EFFECTS){shared.night=night;shared.themeSize=night?min(night,6):2;strip.s.mode=e.id;strip.s.intensity=128;printf("D %d %d %d %.4f\n",size,e.id,night,roundOf(e.id));}}
 for(auto&e:EFFECTS){const DemoThemes&t=DEMO_THEMES[startOf(e.id).suits];printf("U %d",e.id);for(int i=0;i<t.n;i++){printf(" %d",t.list[i].smooth);for(int k=0;k<t.list[i].n;k++)printf(":%06x",t.list[i].color[k]);}puts("");}
 for(int size:{0,1,2}){useSize(size%2);if(size==2)useShape({96,80,45,84,88,4,8,30,1}); // the third is a made-up menorah
  printf("G %d %s\n",size,shapeText().c_str());buildMap(0);
  for(auto&p:pixels)printf("P %d %d %.7f %.7f %.7f %.7f %d\n",size,p.arm,p.x,p.y,p.q,p.u,p.bulb);
  for(auto&e:EFFECTS)for(int k=0;k<50;k++){ // 20 mixes of setting and theme, then 30 moments in 25 seconds, for effects that tell a story
   const size_t c=k%4;const double time=k<20?times[k/4]:(k-20)*.83+.37;const int amount=amounts[k<20?k/4:k%5];shared.night=k<20?(k/4==1?8:k/4==2?1:5):k%9;shared.themeSize=themes[c].size();shared.themeSmooth=c>1;for(int i=2;i<shared.themeSize;i++)shared.moreColors[i-2]=themes[c][i];
   strip.s=Seg();strip.s.px.assign(pixels.size(),7);strip.s.mode=e.id;strip.s.intensity=amount;strip.s.colors[0]=themes[c][0];strip.s.colors[1]=themes[c][1];
   strip.now=1000;e.run();strip.s.call=1;strip.s.step=(uint32_t)(time*16000);const double t=strip.s.step/16000.0;e.run();
   printf("R %d %d %.7f %.7f %d %d",size,e.id,t,fxIntensity(),shared.night,shared.themeSmooth);printf(" %zu",themes[c].size());for(auto v:themes[c])printf(" %06x",v);for(auto v:strip.s.px)printf(" %06x",v&0xFFFFFF);puts("");
  }}
}
