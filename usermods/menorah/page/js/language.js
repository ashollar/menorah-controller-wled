/* Languages. The English text itself is the key: tr('Settings'), or _`Added ${name}`, whose key is 'Added {0}'.
   lang/words.json has every text in English, Hebrew and Chinese, effects.json the effect names. Anything missing shows in English. The choice belongs to this phone, not to the menorah */
const WORDS=/* data lang/words.json */;
const LKEY='bol-lang',LANGS={en:['ENG','English'],he:['עבר','עברית'],zh:['中文','中文']},DIC={he:{},zh:{}};for(const[e,h,z]of WORDS){DIC.he[e]=h;DIC.zh[e]=z}
let lang='en';try{const l=localStorage.getItem(LKEY);if(LANGS[l])lang=l}catch(e){}
const tr=k=>DIC[lang]?.[k]??k,_=(q,...v)=>tr(q.reduce((a,b,i)=>a+`{${i-1}}`+b)).replace(/\{(\d)\}/g,(m,i)=>v[i]);
