/* Patterns: a formula over the whole menorah, in the colors of the theme */
/* patterns that use the whole theme. nth = color number n of the theme. stripe = the color at k, counted in stripes: soft 1 = blended, 0 = clean edges.
   dens = stripes over the full height, from 1.5 to 12, so a stripe is the same size in every theme. pace = stripes a second */
const nth=n=>{const P=S.pal.c,k=P.length;return P[((n%k)+k)%k]},stripe=(k,soft)=>{const i=Math.floor(k),f=k-i;return mix(nth(i),nth(i+1),soft?f:sm((f-.94)/.06))};
const dens=z=>1.5*8**z,pace=z=>.5*(dens(z)/4.24)**.5;
/* one pattern = a shape (how far along the pattern each LED is, in menorah heights) x a direction x an edge */
const pat=(at,dir,soft)=>(p,t,s)=>stripe(at(p)*dens(s.z)-dir*t*pace(s.z),soft);
const side=p=>Math.abs(p.x)*.39;

/* 111 Stripes up */
DRAW.sup=pat(p=>p.y,1,0);

/* 112 Stripes up, smooth */
DRAW.supb=pat(p=>p.y,1,1);

/* 113 Stripes down */
DRAW.sdn=pat(p=>p.y,-1,0);

/* 114 Stripes down, smooth */
DRAW.sdnb=pat(p=>p.y,-1,1);

/* 115 Stripes right */
DRAW.srt=pat(p=>p.x*.39,1,0);

/* 116 Stripes right, smooth */
DRAW.srtb=pat(p=>p.x*.39,1,1);

/* 117 Stripes left */
DRAW.slt=pat(p=>p.x*.39,-1,0);

/* 118 Stripes left, smooth */
DRAW.sltb=pat(p=>p.x*.39,-1,1);

/* 119 Stripes out to the sides */
DRAW.sout=pat(p=>side(p)*1.5,1,0);

/* 120 Stripes out to the sides, smooth */
DRAW.soutb=pat(p=>side(p)*1.5,1,1);

/* 121 Stripes out up and down */
DRAW.sud=pat(p=>Math.abs(p.y-.62)*1.5,1,0);

/* 122 Stripes out up and down, smooth */
DRAW.sudb=pat(p=>Math.abs(p.y-.62)*1.5,1,1);

/* 123 Circles out */
DRAW.cout=pat(p=>Math.hypot(p.x*.39,p.y-.6)*1.5,1,0);

/* 124 Circles out, smooth */
DRAW.coutb=pat(p=>Math.hypot(p.x*.39,p.y-.6)*1.5,1,1);

/* 125 Circles in */
DRAW.cin=pat(p=>Math.hypot(p.x*.39,p.y-.6)*1.5,-1,0);

/* 126 Circles in, smooth */
DRAW.cinb=pat(p=>Math.hypot(p.x*.39,p.y-.6)*1.5,-1,1);

/* 127 Arrows up */
DRAW.aup=pat(p=>p.y+side(p),1,0);

/* 128 Arrows up, smooth */
DRAW.aupb=pat(p=>p.y+side(p),1,1);

/* 129 Arrows down */
DRAW.adn=pat(p=>p.y-side(p),-1,0);

/* 130 Arrows down, smooth */
DRAW.adnb=pat(p=>p.y-side(p),-1,1);

/* 41 Diamonds */
DRAW.diamond=(p,t,s)=>{const[x,y]=XY(p);return stripe((Math.abs(x)+Math.abs(y))*dens(s.z)*1.5-t*pace(s.z),0)};

/* 65 Palette rays */
DRAW.rrays=(p,t,s)=>{const n=3+Math.round(s.z*5),a=ang(p,0,.6)-t*.6;return mul(hue(Math.round(a*n/(2*PI))/n+t*.03),.16+.84*ray(p,0,.6,n,t*.6,1.6))};

/* 92 Colors in a spiral */
DRAW.jswirl=(p,t,s)=>{const[x,y]=XY(p);return hue(Math.atan2(y,x)/(2*PI)-Math.hypot(x,y)*(.5+s.z*2)-t*.07)};

/* 101 Colors on a diagonal */
DRAW.rdiag=(p,t,s)=>hue((p.x*.5+p.y)*(.4+s.z)-t*.15);

/* 103 Colors in a pinwheel */
DRAW.rpin=(p,t,s)=>hue(Math.atan2(p.y-.6,p.x*.39)/(2*PI)*(1+Math.floor(s.z*2.99))-t*.12);

/* 104 Colors arm by arm */
DRAW.rarms=(p,t,s)=>hue(p.a/9-t*.1);

/* 105 Colors in nested Vs */
DRAW.rnest=(p,t,s)=>hue(Math.abs(p.a-4)*(.08+s.z*.24)-t*.12);

/* 107 Colors up and down */
DRAW.rzig=(p,t,s)=>hue(p.u*(.3+s.z)+(p.a%2?1:-1)*t*.15);


/* 15 Aurora */
DRAW.aurora=(p,t,s)=>{const n=.5+.5*Math.sin(p.x*strength(s,.8,3,8)+t*.6+Math.sin(p.y*4-t*.3))*Math.cos(p.y*3-t*.4);return mul(stripe((n+t*.03)*S.pal.c.length,1),.4+.6*(.5+.5*Math.sin(p.x*2-t*.5+p.y*5)))};

/* 109 Color fade */
DRAW.rall=(p,t,s)=>fadehue(t/3);

/* 110 Colors one by one */
DRAW.rstep=(p,t,s)=>stephue(t/2);

/* 9 Solid */
DRAW.solid=(p,t,s)=>s.A;

/* 10 Breathe */
DRAW.breathe=(p,t,s)=>mul(s.A,.1+.9*(.5-.5*Math.cos(t*1.5))**1.5);

/* 14 Left and right */
DRAW.sides=(p,t,s)=>p.a===4?mix(s.A,s.B,.5):p.x<0?s.A:s.B;

/* 44 Turning halves */
DRAW.flip=(p,t,s)=>mix(s.A,s.B,edge(XY(p,t*.8)[1],.02));

/* 45 Kaleidoscope */
DRAW.kaleido=(p,t,s)=>{const[x,y]=XY(p),n=6,a=Math.abs(frac(Math.atan2(y,x)/(2*PI)*n+t*.08)-.5)*2,d=Math.hypot(x,y);return mix(s.B,s.A,cl((Math.sin(d*(16+s.z*18)-t*1.8+a*3)+Math.cos(a*5+t*.7))*1.6+.5))};

/* 132 Glitter */
DRAW.glitter=(p,t,s)=>{const e=t*(.45+p.r*.6)+p.r2*9,n=Math.floor(e),v=hash(p.i*1.3+n*5.1)<strength(s,.04,.33,1)?Math.sin(PI*(e-n))**4:0;return mix(mul(s.A,.6),[255,255,255],v)};


/* 77 Fire in your colors */
DRAW.cfire=(p,t,s)=>{const h=cl((1.15-p.q*(1.2-s.z*.7))*(.3+1*flame(p,t)));return mul(mix(s.A,s.B,sm(h*1.5-.55)),sm(h*2))};
