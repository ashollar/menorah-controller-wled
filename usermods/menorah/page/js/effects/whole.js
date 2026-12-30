/* The whole menorah together: one color, slow changes, soft clouds */

/* 9 Solid */
DRAW.solid=(p,t,s)=>s.A;

/* 10 Breathe */
DRAW.breathe=(p,t,s)=>mul(s.A,.1+.9*(.5-.5*Math.cos(t*1.5))**1.5);

/* 11 Golden glow */
DRAW.golden=(p,t,s)=>{const w=.5-.5*Math.cos(t-p.q*1.1);return mul(mix([255,160,20],[255,235,200],sm(w)),1-(.2+.5*s.z)*(1-w))};

/* 109 Color fade */
DRAW.rall=(p,t,s)=>fadehue(t/3);

/* 110 Colors one by one */
DRAW.rstep=(p,t,s)=>stephue(t/2);

/* 14 Left and right */
DRAW.sides=(p,t,s)=>p.a===4?mix(s.A,s.B,.5):p.x<0?s.A:s.B;

/* 15 Aurora */
DRAW.aurora=(p,t,s)=>{const n=.5+.5*Math.sin(p.x*(1.5+s.z*3)+t*.6+Math.sin(p.y*4-t*.3))*Math.cos(p.y*3-t*.4);return mul(stripe((n+t*.03)*S.pal.c.length,1),.4+.6*(.5+.5*Math.sin(p.x*2-t*.5+p.y*5)))};

/* 95 Northern lights */
DRAW.north=(p,t,s)=>{const w=p.x*1.6+.5*Math.sin(p.y*4-t*.35)+.3*Math.sin(p.x*3+t*.5),b=.35+.65*(.5+.5*Math.sin(w*(3+s.z*5)+t*.7))**1.5;return mul(pal(NORTH,w*.22+t*.04+p.y*.25),b)};

/* 132 Glitter */
DRAW.glitter=(p,t,s)=>{const e=t*(.45+p.r*.6)+p.r2*9,n=Math.floor(e),v=hash(p.i*1.3+n*5.1)<.08+.5*s.z?Math.sin(PI*(e-n))**4:0;return mix(mul(s.A,.6),[255,255,255],v)};
