/* Small helpers: math, colors, text */
const $=i=>document.getElementById(i),PI=Math.PI,fr=x=>x-Math.floor(x),cl=(x,a=0,b=1)=>x<a?a:x>b?b:x,sm=x=>{x=cl(x);return x*x*(3-2*x)};
const mix=(a,b,k)=>[a[0]+(b[0]-a[0])*k,a[1]+(b[1]-a[1])*k,a[2]+(b[2]-a[2])*k],mul=(a,k)=>[a[0]*k,a[1]*k,a[2]*k],add=(a,b)=>[Math.min(255,a[0]+b[0]),Math.min(255,a[1]+b[1]),Math.min(255,a[2]+b[2])];
const hsv=h=>{h=fr(h)*6;const f=n=>255*cl(Math.abs(((h+n)%6)-3)-1);return[f(0),f(4),f(2)]},hash=n=>fr(Math.sin(n*127.1)*43758.5453),css=c=>`rgb(${c.map(Math.round).join()})`,W3=[255,255,255];
const hex=c=>'#'+c.map(v=>Math.round(v).toString(16).padStart(2,'0')).join(''),un=h=>[1,3,5].map(i=>parseInt(h.slice(i,i+2),16));
const esc=v=>String(v).replace(/[&<>"']/g,c=>'&#'+c.charCodeAt(0)+';'),press=(i,v)=>$(i).setAttribute('aria-pressed',!!v);
/* saving a file. Never from a blob: a phone's pop-up browser for the menorah's Wi-Fi can't save what a page made itself, only what comes from an address (Aharon, Jan 1). See /download in firmware/web.h */
const getFile=(to,name)=>{const a=document.createElement('a');a.href=to;a.download=name;document.body.append(a);a.click();a.remove()};
const saveFile=async(name,text)=>{const c=new AbortController(),w=setTimeout(()=>c.abort(),30000);try{const q=await fetch('/download?name='+encodeURIComponent(name),{method:'POST',headers:{'Content-Type':'text/plain'},body:text,signal:c.signal});if(!q.ok)throw 0}finally{clearTimeout(w)}getFile('/download',name)};
