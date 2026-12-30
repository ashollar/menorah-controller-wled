/* Puts the effects together. Nothing outside sees what is in here, only what it returns */
const E=(()=>{
/* include js/shape.js */
/* include js/effects/_shared.js */
/* include js/effects/patterns.js */
/* include js/effects/moving.js */
/* include js/effects/own_colors.js */
/* include js/bulbs.js */
/* one round of an effect, in effect seconds. Short loops repeat to fill at least 8 */
const LOOP={rall:()=>3*(S.pal?.c?.length||6),rstep:()=>2*(S.pal?.c?.length||6),rise:()=>1/.32,count:()=>(nn()+5)/.7,charge:()=>1/.08,travel:()=>ROUTE.L/105,paint:()=>(S.pal?.c?.length||2)*ROUTE.L/125,twins:()=>TWIN.L/70,stack:()=>tetris(S.size/255).P,crash:()=>1/.13,tree:()=>1/.045,volcano:()=>10,worm:()=>1100/30,marbles:()=>marbles(0,S.size/255).P,paints:()=>24,fireworks:()=>8.7};
const round=id=>{const p=LOOP[id]?LOOP[id]():8;return p*Math.ceil(7.9/p)};
/* the list of effects comes from effects.json. style and color are the two filters, demo = which themes the Demo shows it in, see js/demo.js, picture = the second its little picture shows */
const LIST=/* data effects.json */;
const FX=LIST.map(e=>({...e,f:DRAW[e.id]}));
const LOOK=[{n:'Ocean to sky',c:OCEAN,s:1},{n:'Fire and ice',c:FICE,s:1},{n:'Northern lights',c:NORTH,s:1},{n:'Jewel tones',c:JEWEL,s:1}];
return{round,even,S,FX,ORDER,bulb,LOOK,get ARMS(){return ARMS},get LED(){return LED},get G(){return G},SPEC,SHAPE,setFt:(f,shape)=>{S.ft=f;S.geo[f]=shape||SPEC[f];build()}}})();
