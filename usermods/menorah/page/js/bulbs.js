/* The 9 bulbs. On or off only, never dimmed by effects */
/* bulbs are on/off only, and simply show tonight's number. Only Count the nights may touch them. P: seconds of the first run, f: when each bulb comes on during it. Never past tonight's number, and once lit they stay lit while the arms keep looping */
const nn=()=>S.night||8;
const BULB={count:{P:()=>(nn()+5)/.7,f:(a,t)=>a===4?t*.7>.72:t*.7-1-ORDER.indexOf(a)>=.83}};
const lit=a=>S.night>0&&(a===4||ORDER.indexOf(a)>=0&&ORDER.indexOf(a)<S.night);
/* is this bulb on? */
const bulb=(id,a,T,warm)=>{if(!lit(a))return false;const b=BULB[id];return !b||warm||T>=b.P()||b.f(a,T)};
