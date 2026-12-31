/* What is remembered: on this phone in the preview, on the menorah when the page runs there */
const START=['rise','aup','bumper','bounce','pendulum','ball','count','dreidel','rrays','bonfire','supb','coutb','golden'],MAX=20;
/* cut effects in a list saved earlier turn into the one that took their place */
const MOVED={rup:'supb',rainbow:'supb',arrows:'aup',rring:'coutb',spinrays:'rrays',chase:'sup',rbands:'sup',rdown:'sdnb',rside:'srtb',rmid:'soutb',ripple:'soutb',fade:'rall',split:'rarms',blades:'rpin',swirl:'jswirl',twinkle:'glitter',soft:'aurora',plasma:'blobs',ceremony:'count'};
/* state. In the finished page load() and save() talk to the controller, so every phone and the remote share one list */
/* REVIEW ONLY, comes out before the real build: effects marked for deletion, kept apart from the settings so a hard reset doesn't lose them */
/* on the controller DEV becomes the list of effects its firmware has. Here it's 0: a preview with everything */
const DEV=0;
const CKEY='bol-cut';let cut=new Set(DEV?FX.filter(f=>!DEV.includes(f.no)).map(f=>f.id):[]);if(!DEV)try{cut=new Set((JSON.parse(localStorage.getItem(CKEY))||[]).filter(i=>by[i]))}catch(e){}
const begin=()=>{const L=START.filter(i=>!cut.has(i));return L.length?L:[FX.find(f=>!cut.has(f.id)).id]};
/* the numbers of the current check as on a new menorah, see js/current.js */
const TUNES0='1,100,40,500,10,15,30,100,60,3,600,30000,2,16000,2000,1000,15,60,2500,9000,15500,80,200,70,70';
const KEY='bol-home-2',DEF=()=>({on:1,night:5,mode:'sun',delay:0,light:[1050,960,1095],sun:0,shunt:20,tunes:TUNES0,va:0,eco:'off',ps:'0,5;0.5.1;1.5.1;1.5.1;360.0.5.1;1020.1.5.1;1320.1.2.1',bt:'0,0,0,1',bri:5,fx:'rise',mine:begin(),own:[],sel:TWO.id,live:TWO_START,two:TWO_START,twoV:1,sm:0,tune:{},ft:10,board:'nano',pins:{},co:0,st:0,shape:null,white:0,skip:0,limit:5000,lock:0,lockR:0,lockB:0,pair:[]});
Object.assign(S,DEF());try{let o=JSON.parse(localStorage.getItem(KEY));if(o&&!o.twoV){const L=[o.two,o.live].map(c=>c&&c.map(hex).join());if(!o.two||L[0]==='#0028ff,#ffffff')o.two=TWO_START;if(L[1]==='#0028ff,#ffffff'){o.live=TWO_START;o.sel=TWO.id}o.twoV=1} /* blue and white was the start before */if(o&&!('live' in o)){o.own=(o.cs||[]).filter(c=>c.id[0]==='u'&&c.c).map(c=>({...c,c:c.c[1]?c.c:[c.c[0],[0,0,0]]}));delete o.cs;delete o.sel;delete o.sh}
  if(o){Object.assign(S,o);if(S.tunes.split(',').length!==TUNES0.split(',').length)S.tunes=TUNES0;if(S.eco==='dim')S.eco='off'; /* dimmer at night is gone */S.mine=[...new Set(S.mine.map(i=>MOVED[i]||i))].filter(i=>by[i]&&!cut.has(i));S.fx=MOVED[S.fx]||S.fx;if(!S.mine.length)S.mine=begin();if(!by[S.fx]||cut.has(S.fx))S.fx=S.mine[0]}}catch(e){}
if(!S.live){const q=CS.find(c=>c.id==='Full color');S.live=q.c.map(c=>[...c]);S.sm=1;S.sel=q.id} /* saved before Rainbow was a theme like the others */
if(S.live.length===2&&![...S.own,...CS].some(c=>c.id===S.sel)){S.two=S.live.map(c=>[...c]);S.sel=TWO.id} /* two colors from before there was a theme for them */
/* speed and intensity as they were changed, only for the effect that is on. Turning on any effect starts it at its own default, "start" in effects.json, in percent */
S.tune=S.tune?.[S.fx]?{[S.fx]:S.tune[S.fx]}:{};
useModel();
const save=()=>{try{localStorage.setItem(KEY,JSON.stringify(demo?{...S,...demo.was}:S))}catch(e){}},tune=id=>S.tune[id]||by[id].start.map(p=>Math.round(p*51/20));
let T=0,warm=false,editing=false,undo=null,tt=0;
