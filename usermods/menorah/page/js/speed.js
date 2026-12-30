/* Speed and intensity: from 0-255 to what the effects use */
/* 0-255 to what the effects use, in 10 steps of 10%. Speed: 10% is a tenth of normal, 50% is normal, 100% is as many times normal as "top" in effects.json: 4, less for effects that flash or flicker. Intensity: 10% is the least an effect can do, 100% the most */
const rate=(v,id)=>{const k=v/255;return k<.5?.1**((.5-k)/.4):by[id].top**((k-.5)/.5)},inten=v=>{const k=v/255;return k<.5?Math.max(0,(k-.1)/.4*.5):k};
const env=(id,t=T)=>{const[A,B]=pair(t,id),c=cols(),z=inten(tune(id)[1]);Object.assign(E.S,{A,B,pal:c?{c,s:S.sm}:null,size:z*255,night:S.night});return{A,B,z,n:S.night,lit:a=>S.night>0&&(a===4||ORDER.indexOf(a)<S.night)}};
