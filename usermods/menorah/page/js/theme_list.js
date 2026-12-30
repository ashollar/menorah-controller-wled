/* The built-in color themes and the 9 basic colors */
const ONE=[['White',W3],['Blue',[0,40,255]],['Red',[255,0,0]],['Green',[0,220,40]],['Orange',[255,80,0]],['Yellow',[255,180,0]],['Purple',[140,0,255]],['Pink',[255,20,110]],['Black',[0,0,0]]];
const PAL=[['Full color',[[255,0,0],[255,255,0],[0,255,0],[0,255,255],[0,0,255],[255,0,255]]],['Red, white, blue',[[255,0,0],W3,[0,20,255]]],['Chabad',[[170,10,45],[255,95,20]]],['Campus',[[15,95,200],[255,190,0],W3]],['CTeen',[[0,165,232],[255,140,60],W3]],['Friendship Circle',[[95,45,200],[255,165,35],[110,190,90]]],['CYP / YJP',[[0,165,170],W3,[0,22,26]]],['CKids',[[238,40,60],[30,65,200],[0,180,160],[255,185,40]]]];
/* one variable for color: S.live, an ordered list of 2-6 colors. 1st = A, 2nd = B, all = palette. S.sm = blended. Rainbow is one of them: six colors, blended. Picking a theme copies it here */
/* the first theme is Two colors: the last A and B that were set, here or on the remote. It changes along with them. Blue and white to begin with */
const TWO_START=[[0,40,255],W3],TWO={id:'Two colors',get n(){return tr('Two colors')},get c(){return S.two||TWO_START}};
const CS=[TWO].concat(PAL.map(([n,c])=>({id:n,get n(){return tr(n==='Full color'?'Rainbow':n)},c,...(n==='Full color'?{s:1}:{})})),E.LOOK.map(q=>({id:q.n,get n(){return tr(q.n)},c:q.c,s:1})));
