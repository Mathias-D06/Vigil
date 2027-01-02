#version 300 es
precision highp float;
precision highp int;
out vec4 o;
uniform vec2 uRes;      // size of this buffer
uniform vec2 uPx;       // screen size in device px
uniform float uS;       // eye half-width in device px
uniform float uCell;    // cell width in eye units
uniform float uT, uOpen, uPupil, uSlit, uStorm, uPh, uDust, uNoise, uLash, uLift;
uniform vec2 uSub, uMouse; // samples per cell, cursor position
uniform float uPosY;
uniform float uLight;   // strength of the light the cursor carries
uniform int uForm, uVar, uPup; // form, its style, pupil shape
uniform vec4 uK;        // the current form's own controls
uniform ivec4 uDig;     // digits for the digital dial
uniform vec2 uGaze;     // yaw, pitch
uniform vec3 uClock;    // hour, minute, second hand angles
uniform vec3 uA, uB, uW;// theme: main, accent, white of the eye
uniform vec4 uShock[4]; // x, y, age, on
uniform int uBgStyle, uCursorFx, uCompanion;
uniform vec2 uViewOff;
uniform float uViewScale;
uniform vec4 uSpine[16];
uniform vec4 uTrail[8];
uniform vec4 uPart[24];
uniform vec4 uHead[6];  // three dandelions: x, y, size, how grown; then which way the seeds were blown, and for how long
uniform vec4 uWorld;    // a world unit in eye units, half the screen in world units
uniform float uEye, uOwn, uAct, uWt, uDet; // eye drawn, scene's own colours, cursor in use, the worlds' clock, detail

#ifndef LINK // the Windows app turns this on for displays that share a world
#define LINK 0
#endif
#if LINK
uniform vec4 uLink;     // from this display's world units to those of the one that has the creature: x, y, scale. Then this display's number
uniform vec4 uNear[3], uNearE[3]; // the other displays: the same to their units, and on; half their size in their units, and number
uniform vec4 uGal[5], uGalB[5], uFlash; // galaxies: x, y, size, brightness; tilt, flatness, how close the stars are, turn. The last is the big one. Then a collision: x, y, age, size
#define ID uLink.w
#else
#define ID 0.
#endif

const float PI=3.14159265, TAU=6.2831853;
#ifndef BG // the page builds one shader for each scene, as Windows browsers take very long over all of them at once. The apps build this one shader for everything
#define BG uBgStyle
#define COMP uCompanion
#define CFX uCursorFx
#define EYE (uEye>.5)
#endif
float h1(float n){return fract(sin(n*127.1)*43758.5453);}
float h2(vec2 p){p=fract(p*vec2(123.34,456.21));p+=dot(p,p+45.32);return fract(p.x*p.y);}
float h3(vec3 p){p=fract(p*.3183099+.1);p*=17.;return fract(p.x*p.y*p.z*(p.x+p.y+p.z));}
float n3(vec3 x){vec3 i=floor(x),f=fract(x);f=f*f*(3.-2.*f);
  return mix(mix(mix(h3(i),h3(i+vec3(1,0,0)),f.x),mix(h3(i+vec3(0,1,0)),h3(i+vec3(1,1,0)),f.x),f.y),
             mix(mix(h3(i+vec3(0,0,1)),h3(i+vec3(1,0,1)),f.x),mix(h3(i+vec3(0,1,1)),h3(i+vec3(1,1,1)),f.x),f.y),f.z);}
float n3(vec3 x,ivec3 m){ // the same noise, repeating every m cells, so it can drift for an hour and join up with its own start
  ivec3 a=(ivec3(floor(x))+2*m)%m,b=(a+1)%m; vec3 f=fract(x);f=f*f*(3.-2.*f); vec3 A=vec3(a),B=vec3(b);
  return mix(mix(mix(h3(A),h3(vec3(B.x,A.yz)),f.x),mix(h3(vec3(A.x,B.y,A.z)),h3(vec3(B.xy,A.z)),f.x),f.y),
             mix(mix(h3(vec3(A.xy,B.z)),h3(vec3(B.x,A.y,B.z)),f.x),mix(h3(vec3(A.x,B.yz)),h3(B),f.x),f.y),f.z);}
float hr(float w){return floor(w*3600./TAU+.5)*TAU/3600.;} // the nearest speed that makes whole turns in an hour, when the clock goes back
mat2 rot(float a){float c=cos(a),s=sin(a);return mat2(c,s,-s,c);}
float sqr(float x){return x*x;}                                          // pow() is undefined below zero
float at2(float y,float x){return x==0.&&y==0.?0.:atan(y,x);}            // so is atan(0,0)
float rstep(float hi,float lo,float x){return 1.-smoothstep(lo,hi,x);}   // falls from 1 to 0: smoothstep needs its smaller edge first
float seg(vec2 p,vec2 a,vec2 b){vec2 q=p-a,d=b-a;return length(q-d*clamp(dot(q,d)/max(dot(d,d),1e-8),0.,1.));}

// lids
float upLid(float x){float k=max(0.,1.-x*x);return .53*pow(k,.74)*(1.-.10*x)+x*.045+uLift*k;}
float loLid(float x){float k=max(0.,1.-x*x);return -.37*pow(k,.88)*(1.+.14*x)+x*.045+uLift*.35*k;}

// ---- shared helpers for the forms
float ringL(float r,float at,float w){return rstep(w,w*.35,abs(r-at));}
vec2 vor(vec2 p){ // distance to nearest cell centre, distance to nearest border
  vec2 g=floor(p),f=fract(p); float a=9.,b=9.;
  for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){vec2 o_=vec2(x,y),q=o_+vec2(h2(g+o_),h2(g+o_+31.))-f;float d=length(q);if(d<a){b=a;a=d;}else if(d<b)b=d;}
  return vec2(a,b-a);
}
vec3 starField(vec2 s,float dens){vec2 g=s*17.;float k=h2(floor(g)+7.);
  return uW*step(1.-dens,k)*(.42+.38*sin(uT*2.*k+k*90.))*rstep(.45,.1,length(fract(g)-.5));}

// I. IRIS  uK: detail, two-tone amount, pupil size, -
float pupilD(vec2 u){ // <1 inside the pupil
  float s=uPupil*uK.z, r=length(u);
  if(uPup==1)return length(u/vec2(mix(.36,.24,uSlit),1.75))/s;
  if(uPup==2){vec2 b=abs(u)/vec2(1.6,.58);return pow(pow(b.x,4.)+pow(b.y,4.),.25)/s;}
  if(uPup==3){vec2 b=abs(u)/1.75;return pow(pow(b.x,.62)+pow(b.y,.62),1.613)/s;}
  if(uPup==4){vec2 h=u/(s*1.12);h.y=h.y*1.08+.12-abs(h.x)*.62;return length(h);}
  return length(u/vec2(mix(1.,.30,uSlit),mix(1.,1.75,uSlit)))/s;
}
vec3 fIris(vec2 u,float r,float a){
  vec2 d=vec2(cos(a),sin(a)); vec3 c; float k=uK.x;
  float two=rstep(.75-.35*uK.y,.22,r)*uK.y;
  if(uVar==1){                                         // crystal
    vec2 v=vor(u*2.5*k+3.7); float fc=v.x;             // bright facets, dark cuts
    c=mix(uA,uB,min(1.,two+.55*rstep(.35,.05,fc)))*(.20+.95*pow(1.-min(1.,fc),1.4)*(.75+.25*sin(uPh*.8+fc*9.)));
    c*=smoothstep(.02,.17,v.y)*.92+.08;
  }else if(uVar==2){                                   // ripples
    float w=max(0.,.5+.5*sin(r*26.*k-uPh*1.3+n3(vec3(d*2.,uT*.2))*2.2)); // a sine can land a hair below -1
    c=mix(uA,uB,two+.35*pow(w,4.))*(.16+1.0*pow(w,1.6));
  }else if(uVar==3){                                   // sunburst
    float n=floor(18.*k), ra=pow(max(0.,.5+.5*cos(a*n)),2.5), rb=pow(max(0.,.5+.5*cos(a*n*.5+PI)),5.);
    float len=mix(.62,.96,h1(floor(a/TAU*n+.5+n)));
    c=mix(uA*.65,uB,two)*(.18+1.1*ra*rstep(len,len-.18,r)+.6*rb*rstep(.98,.6,r));
  }else{                                               // natural fibres
    float w=n3(vec3(d*3.,r*2.5))*.55; vec2 e=vec2(cos(a+w*.22),sin(a+w*.22));
    float f=n3(vec3(e*10.*k,r*1.3)), g=n3(vec3(e*26.*k,r*2.2+4.)), h=n3(vec3(e*58.*k,r*3.+9.));
    float fib=pow(f*.40+g*.36+h*.24,2.0)*2.55;
    float cr=.50+.06*(f-.5)+.03*sin(a*7.+w*6.), col=exp(-sqr((r-cr)*10.));                   // the collarette ring
    float crypt=smoothstep(.62,.80,n3(vec3(e*5.5*k,r*4.5+20.)))*smoothstep(.36,.5,r)*rstep(.92,.7,r);
    float fur=.5+.5*sin(r*52.+f*5.), pig=smoothstep(.80,.90,n3(vec3(u*13.,7.)))*smoothstep(.4,.6,r);
    c=mix(uA*.80,uB*.92,min(1.,col*1.25*uK.y+two*.85))*(.13+fib*(1.+.10*fur*step(.6,r)));
    c*=1.-.62*crypt; c=mix(c,uA*.16,pig*.75);
  }
  c*=1.-.85*smoothstep(.84,1.,r);
  return c*smoothstep(.94,1.10,pupilD(u));
}

// II. DIAL  uK: hand width, second hand on, sweep glow, -
float hand(vec2 u,float a,float len,float w){vec2 d=vec2(sin(a),cos(a));return rstep(w,w*.35,seg(u,-d*.06,d*len));}
float digit(vec2 p,int n){ // seven segments in a 1 x 2 box, centred
  int m[10]=int[10](63,6,91,79,102,109,125,7,127,111); int b=m[clamp(n,0,9)]; float d=9.;
  vec2 A=vec2(-.36,.82),B=vec2(.36,.82),C=vec2(-.5,.70),D=vec2(-.5,.12),E=vec2(.5,.70),F=vec2(.5,.12);
  if((b&1)>0)d=min(d,seg(p,A,B)); if((b&2)>0)d=min(d,seg(p,E,F));
  if((b&4)>0)d=min(d,seg(p,-D,-C)); if((b&8)>0)d=min(d,seg(p,-B,-A));
  if((b&16)>0)d=min(d,seg(p,-F,-E)); if((b&32)>0)d=min(d,seg(p,C,D));
  if((b&64)>0)d=min(d,seg(p,vec2(-.36,0),vec2(.36,0)));
  return rstep(.25,.13,d);
}
float band(float th,float r,float at,float w,float ang){
  float f=th/TAU; f=fract(f+1.); return rstep(w,w*.7,abs(r-at))*(step(f,ang/TAU)+.13);
}
vec3 fDial(vec2 u,float r,float a){
  float th=at2(u.x,u.y), sweep=fract((uClock.z-th)/TAU), w=uK.x; vec3 c;
  vec3 face=uA*(.08+.12*n3(vec3(u*7.,uT*.15))), rim=uA*ringL(r,.955,.03)*.95;
  if(uVar==3){                                         // digital
    c=face*.8; vec2 h=vec2(.27,.235);
    float d=digit((u-vec2(-.265,.31))/h,uDig.x)+digit((u-vec2(.265,.31))/h,uDig.y)
           +digit((u-vec2(-.265,-.31))/h,uDig.z)+digit((u-vec2(.265,-.31))/h,uDig.w);
    c=mix(c,uB*1.1,min(1.,d));
    float m=abs(fract(th/TAU*60.+.5)-.5)/60.*TAU*r, on=step(fract(th/TAU+1.),uClock.z/TAU+.004);
    c+=mix(uA*.4,uB,on*uK.y)*rstep(.04,.018,m)*step(.86,r)*step(r,.97);
    return c;
  }
  if(uVar==2){                                         // rings that fill up
    c=face*.6+mix(uA,uB,.75)*band(th,r,.42,.085*w,uClock.x)*1.05+mix(uA,uB,.3)*band(th,r,.66,.075*w,uClock.y);
    c+=uA*band(th,r,.88,.045*w,uClock.z)*uK.y;
    return c+uB*rstep(.12,.08,r)*.9;
  }
  c=face+rim;
  float m=abs(fract(th/TAU*60.+.5)-.5)/60.*TAU*r, M=abs(fract(th/TAU*12.+.5)-.5)/12.*TAU*r;
  if(uVar==0){
    c+=uA*rstep(.022,.008,m)*step(.80,r)*step(r,.90)*.55;
    c=mix(c,uB,rstep(.045,.02,M)*step(.68,r)*step(r,.90));
  }else{                                               // minimal: dots at 12, 3, 6, 9
    float Q=abs(fract(th/TAU*4.+.5)-.5)/4.*TAU*r; c+=uB*rstep(.06,.035,length(vec2(Q,r-.80)));
  }
  c+=uA*.65*uK.z*pow(1.-sweep,5.)*step(r,.64)*uK.y;
  c=mix(c,uB*1.15,hand(u,uClock.x,.40,.085*w));
  c=mix(c,uB*1.15,hand(u,uClock.y,.64,.06*w));
  c=mix(c,uA*1.3,hand(u,uClock.z,.72,.03*w)*uK.y);
  return mix(c,vec3(0),rstep(.13,.10,r)*.98)+uB*ringL(r,.135,.03);
}

// III. CIRCUIT  uK: density, -, core size, -
vec3 fChip(vec2 u,float r,float a){
  vec3 c=uA*.07, rim=uA*.9*ringL(r,.965,.03); float w=uPupil*.92*uK.z;
  if(uVar==1){                                         // honeycomb
    vec2 s=vec2(1.,1.7320508),q=u*5.2*uK.x; vec4 hc=floor(vec4(q,q-vec2(.5,.866))/s.xyxy)+.5;
    vec4 h=vec4(q-hc.xy*s,q-(hc.zw+.5)*s); vec2 g=dot(h.xy,h.xy)<dot(h.zw,h.zw)?h.xy:h.zw, id=q-g;
    vec2 b=abs(g); float e=.5-max(dot(b,s*.5),b.x), k=h2(floor(id*3.1+.5)), dc=length(id)/(5.2*uK.x);
    float wave=pow(max(0.,.5+.5*sin(dc*9.-uPh*2.2)),6.), fl=step(.72,fract(k*7.+uPh*.12));
    c+=uA*rstep(.10,.03,e)*.75+mix(uA,uB,wave)*smoothstep(.06,.14,e)*(.10+.45*fl*k+.85*wave*step(dc,.95));
    float core=rstep(w*1.02,w*.94,dc); c=mix(c,uB*rstep(.10,.03,e)*.9,core);
    return c+rim;
  }
  if(uVar==2){                                         // radar
    float sw=fract((uPh*1.1-a)/TAU+0.), tail=pow(1.-sw,4.);
    float nr=floor(4.*uK.x), rg=abs(fract(r*nr+.5)-.5)/nr;
    c+=uA*(.42*rstep(.02,.007,rg)+.38*rstep(.022,.008,min(abs(u.x),abs(u.y))));
    c+=uA*tail*.85+uB*smoothstep(.985,1.,1.-sw)*step(r,.95);
    for(float i=0.;i<7.;i++){float ba=h1(i+2.)*TAU,br=.28+.6*h1(i+11.);vec2 bp=br*vec2(cos(ba),sin(ba));
      float age=fract((uPh*1.1-ba)/TAU); c+=uB*1.3*rstep(.075,.03,length(u-bp))*pow(1.-age,2.2);}
    return c*step(w*.35,r)+uB*ringL(r,w*.35,.03)+rim;
  }
  if(uVar==3){                                         // cipher wheels
    float nr=floor(6.*uK.x), R=r*nr, id=floor(R), f=fract(R);
    float sp=(mod(id,2.)*2.-1.)*(.12+.25*h1(id+4.)), n=floor(8.+id*5.), t=fract(a/TAU+uPh*sp*.25+h1(id))*n;
    float on=step(.45,h2(vec2(floor(t),id))), hot=step(.86,h2(vec2(floor(t)+9.,id)));
    c+=mix(uA*.85,uB,hot)*on*smoothstep(.12,.24,f)*rstep(.95,.83,f)*smoothstep(.04,.14,fract(t))*rstep(1.,.88,fract(t));
    c*=step(w,r); return c+uB*ringL(r,w,.035)+uB*.8*rstep(.09,.05,r)+rim;
  }
  float n=floor(28.*uK.x);                             // chip and traces
  float jog=.10*smoothstep(.50,.60,r)-.10*smoothstep(.72,.80,r);
  float t=(a/TAU+jog)*n, id=mod(floor(t),n), x=(fract(t)-.5)/n*TAU*r;
  float e=mix(.62,.93,h1(id+3.)), line=rstep(.030,.012,abs(x))*step(.36,r)*step(r,e);
  float pad=rstep(.055,.035,length(vec2(x,r-e)));
  float pul=pow(fract(-r*.9+uPh*(.25+.45*h1(id))+h1(id+9.)),7.);
  c+=line*(uA*.62+uB*pul*1.5)+pad*uB*(.45+.75*step(.5,fract(uPh*.6+h1(id+5.))))+rim;
  vec2 b=abs(u); float sq=max(b.x,b.y);
  float pin=step(w,sq)*step(sq,w+.075)*step(.5,fract((b.x>b.y?u.y:u.x)*11.+.25))*step(min(b.x,b.y),w);
  c=mix(c,uA*.06,step(sq,w+.075)); c+=uB*pin*.9+uB*ringL(sq,w,.035);
  float bit_=step(.62,h2(floor(u*26.)+floor(uPh*3.)));
  return mix(c,uA*.7*bit_*step(sq,w*.55),step(sq,w*.80));
}

// IV. GALAXY  uK: arms, twist, tilt, -
vec3 fGalaxy(vec2 u,float r,float a,vec2 par){
  vec3 c=starField(u+par*.5,.10); float edge=1.-.6*smoothstep(.88,1.,r);
  if(uVar==3){                                         // nebula
    vec2 q=u*1.5+par*.25; float t=uPh*.10;
    float w1=n3(vec3(q*2.+t,1.)), w2=n3(vec3(q*2.-t,5.));
    float n=n3(vec3(q*2.6+vec2(w1,w2)*(1.+uK.y*.22),t))*.6+n3(vec3(q*6.+vec2(w2,w1)*2.,t+3.))*.4;
    float cl=smoothstep(.30,.72,n)*rstep(1.08,.45,r), hot=smoothstep(.56,.76,n)*rstep(1.,.3,r);
    c=c*(1.-cl)+mix(uA,uB,smoothstep(.45,.75,w2)*.8)*cl*(.35+.75*n)+uB*hot*.75;
    for(float i=0.;i<5.;i++){vec2 sp=vec2(h1(i+1.)-.5,h1(i+8.)-.5)*1.2;vec2 b=abs(u+par*.3-sp);
      c+=vec3(1)*(rstep(.05,.0,length(b))+.5*rstep(.016,.0,min(b.x,b.y))*rstep(.15,.0,max(b.x,b.y)));}
    return c*edge+uA*.55*ringL(r,.965,.03);
  }
  vec2 q=rot(-.5)*(u+par*.18)*.80; q.y*=uK.z; float l=length(q), th=at2(q.y,q.x);
  float cl=n3(vec3(rot(uPh*.12)*q*6.,3.)), dens;
  if(uVar==2){                                         // ring galaxy
    dens=exp(-sqr((l-.58)*8.))*(.5+1.0*cl)*1.15+exp(-sqr((l-.58)*3.))*.12;
  }else{
    float bar=uVar==1?smoothstep(.28,.42,l):1.;
    float arm=max(0.,.5+.5*cos(uK.x*th+uK.y*log(l+.06)*bar+uPh*.55));
    dens=pow(arm,2.2)*(.35+1.1*cl)*exp(-l*1.9)*1.9*rstep(1.05,.55,l);
    if(uVar==1){vec2 bq=rot(uPh*.55/uK.x)*q;dens*=smoothstep(.22,.42,l);c+=mix(uB,vec3(1),.25)*rstep(.10,.03,abs(bq.y))*rstep(.44,.30,abs(bq.x))*(.7+.4*cl);}
  }
  c+=mix(uB,uA,smoothstep(.12,.55,l))*dens;
  c+=mix(uB,vec3(1),.45)*exp(-l*l*42.)*1.3;
  return c*edge+uA*.55*ringL(r,.965,.03);
}

// V. EVENT HORIZON  uK: disc angle, size, -, -
vec3 fHole(vec2 u,float r,float a,vec2 par){
  vec3 rim=uA*.4*ringL(r,.965,.03);
  if(uVar==1){                                         // eclipse
    float R=.40*uK.y, d=max(0.,r-R); vec2 e=vec2(cos(a+uK.x),sin(a+uK.x));
    float st=n3(vec3(e*3.2,uPh*.12)), fi=n3(vec3(e*13.,r*2.-uPh*.35));
    vec3 c=starField(u+par*.4,.07); float reach=mix(3.,7.5,st);
    c+=mix(uB,uA,smoothstep(.0,.26,d))*exp(-d*reach)*(.45+.95*fi)*1.25;
    c+=uB*.9*exp(-d*30.); c*=smoothstep(R*.97,R*1.02,r);
    vec2 bd=u-R*vec2(cos(.8+uK.x),sin(.8+uK.x)); float g=length(bd);
    return c+vec3(1)*(rstep(.12,.03,g)+.35*exp(-g*9.))+rim;
  }
  if(uVar==2){                                         // wormhole
    float z=.34*uK.y/max(r,.05), tw=a+uK.x+z*.9-uPh*.25;
    float gz=abs(fract(z*3.4-uPh*.8)-.5), ga=abs(fract(tw/TAU*18.)-.5);
    float fade=smoothstep(.10,.75,r);
    vec3 c=mix(uB,uA,smoothstep(.2,.7,r))*(smoothstep(.36,.5,gz)*.95+smoothstep(.38,.5,ga)*.6)*(.25+.85*fade);
    float R=.21*uK.y; vec3 far=uB*.16+starField(u*2.2+par,.22)*1.5;
    c=mix(c,far,rstep(R*1.04,R*.92,r));
    return c+mix(uB,vec3(1),.4)*ringL(r,R,.035)+rim;
  }
  if(uVar==3){                                         // pulsar
    vec3 c=starField(u+par*.4,.08); float ang=uK.x+.75+.38*sin(uPh*.9); vec2 q=rot(ang)*u;
    float beam=rstep(.05+abs(q.x)*.22,.0,abs(q.y))*(.55+.45*sin(abs(q.x)*24.-uPh*9.))*rstep(1.,.3,abs(q.x));
    c+=mix(uB,uA,abs(q.x))*beam*1.25;
    vec2 f=rot(uK.x+.75)*u; float fr=length(f), L=fr/max(.03,pow(abs(f.y)/max(fr,.001),2.));  // dipole field lines
    c+=uA*.62*rstep(.13,.04,abs(fract(log(L+.02)*2.2)-.5))*step(.14,fr)*step(L,2.6);
    float R=.13*uK.y; c=mix(c,vec3(1),rstep(R*1.1,R*.8,r)); return c+uB*exp(-max(0.,r-R)*9.)*.9+rim;
  }
  u=rot(uK.x+.20)*u; vec2 s=u*(1.+.10/(r*r+.05));      // black hole
  vec3 c=starField(s+par*.4,.09); float R=.33*uK.y;
  float th=at2(u.y,u.x), beam=1.-.24*u.x/max(r,.2);
  float hw=.13+.09*max(0.,sin(th)), hr=(r-R-.05)/hw;
  float halo=smoothstep(-.35,.05,hr)*exp(-max(hr,0.)*2.4)*(.62+.38*sin(th));
  float st=n3(vec3(cos(th+uPh*.5)*3.,sin(th+uPh*.5)*3.,r*16.));
  c+=mix(uB,uA,clamp(hr*.8,0.,1.))*halo*(.55+.8*st)*beam*1.25;
  c*=smoothstep(R*.93,R*1.02,r);
  c+=mix(uB,vec3(1),.5)*rstep(.03,.008,abs(r-R*1.06))*beam;
  vec2 d=vec2(u.x,(u.y+.035)/.13); float l=length(d), dt=at2(d.y,d.x);
  float disc=smoothstep(R*.95,R*1.15,l)*rstep(1.,.68,l), ro=dt-uPh*1.4;
  float sw=n3(vec3(l*15.,cos(ro)*2.,sin(ro)*2.));
  float vis=max(step(u.y,-.01),smoothstep(R*.96,R*1.06,r));
  c=mix(c,mix(mix(uB,vec3(1),.35),uA,smoothstep(.4,.9,l))*(.92+.38*sw)*beam*1.1,disc*vis);
  return c+rim;
}

// ---- Living worlds (original designs). They are drawn in world units: 0,0 is the middle of the screen and its shorter half is 1, so every scene fills any screen
float cq, nearC=9.;     // the width of a character, and the distance to the companion
vec2 E2;                // half the screen
vec2 toW(vec2 p){return (p-vec2(0,uPosY))/uWorld.x;}
vec3 K(vec3 own,vec3 th){return mix(th,own,uOwn);}                       // the scene's own colour, or one from the theme
float ln(float d,float w){return rstep(w+cq*.85,w*.45,d);}               // a line, never thinner than a character
vec2 jag(float x,float s){float i=floor(x),a=h1(i*1.7+s),b=h1((i+1.)*1.7+s);return vec2(mix(a,b,x-i)-.5,b-a);} // a crooked line of straight pieces, and its slope
vec2 stray(float t,float L,float s){                                     // how far a channel strays from its straight path: big bends with ever smaller ones on them
  return min(1.,min(t,L-t)*9.)*min(1.,L*3.5)*(jag(t*2.6,s)*vec2(.20,.52)+jag(t*6.1,s+17.)*vec2(.085,.52)+jag(t*14.,s+31.)*vec2(.038,.53)+jag(t*31.,s+47.)*vec2(.016,.50));}
float chan(vec2 p,vec2 a,vec2 d,float L,float s,float w,float reach){    // one channel from a along d, thinner and weaker towards its end if it is a branch
  vec2 q=p-a; float t=dot(q,d), x=d.x*q.y-d.y*q.x; if(t<0.||t>L*reach||abs(x)>.24)return 0.;
  vec2 o_=stray(t,L,s); float e=abs(x-o_.x)/sqrt(1.+o_.y*o_.y), k=w>.006?1.:1.-t/L;
  return (rstep(w*k+cq*.75,w*k*.3,e)+.20*exp(-e*26.))*(.25+.75*k)*smoothstep(0.,.03,min(t,L-t)+.012);
}
float bolt(vec2 p,vec2 a,vec2 b,float seed,float w,float reach){         // a main channel that forks on its way down
  vec2 d=b-a; float L=length(d); if(L<.01)return 0.; d/=L; vec2 n=vec2(-d.y,d.x); if(abs(dot(p-a,n))>.40+L*.65)return 0.;
  float c=chan(p,a,d,L,seed,w,reach);
  for(int i=0;i<6;i++){
    float f=float(i), h=h1(seed*3.1+f*5.7), g=h1(seed*1.3+f*9.1+2.), t=(.10+.13*f+.10*h)*L; if(t>L*reach)break;
    vec2 a1=a+d*t+n*stray(t,L,seed).x, d1=rot((g<.5?-1.:1.)*(.38+.55*h))*d; float s1=seed+f*7.+3., L1=L*(.14+.30*g*h+.08*h)*(1.15-.10*f), t1=L1*(.30+.35*g);
    c=max(c,chan(p,a1,d1,L1,s1,.0045,1.)*.72);
    c=max(c,chan(p,a1+d1*t1+vec2(-d1.y,d1.x)*stray(t1,L1,s1).x,rot(g<.5?.62:-.62)*d1,L1*.5,s1+5.,.003,1.)*.45);
  }
  return c;
}
float strike(float t){return t<0.?0.:t<.05?.45:exp(-(t-.05)*8.)+(t>.17?.65*exp(-(t-.17)*6.):0.);} // the channel feels its way down, flashes, and flashes once more through the same path
float knobs(vec2 p,int m){                                              // small round heads that melt into each other. They repeat after m columns
  vec2 g=floor(p),f=p-g; float d=0.;
  for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){vec2 c=vec2(x,y),k=vec2((int(g.x)+x+m*4)%m,g.y+c.y);float h=h2(k+3.);vec2 e=c+.2+.6*vec2(h,h2(k+37.))-f;d+=exp(-dot(e,e)*(4.6-2.2*h));}
  return min(1.,d*.72);
}
vec2 bank(vec2 p,int m,float seed){                                      // a bank of cloud, made of soft balls that hang down: how deep it is here, and how much it faces the light
  float g=floor(p.x), z=0., l=0., n=1e-4, kn=knobs(p*vec2(3.,2.6)+seed,m*3)-.5;
  for(int k=-1;k<=1;k++){
    float id=float((int(g)+k+m*4)%m)+seed, h=h1(id*1.37+.3), r=.64+.42*h1(id*2.11+5.); vec2 d=p-vec2(g+float(k)+.25+.5*h,.55*h1(id*3.7+9.)); if(d.y<0.)d.y*=.55;
    float a=r*r*(1.+.55*kn)-dot(d,d); if(a<=0.)continue; float w=a*a; z+=a; n+=w; l+=w*dot(vec3(d,sqrt(a))/r,vec3(-.42,.80,.43));
  }
  return vec2(z,l/n+kn*.62);
}
float burst(vec2 d,float age,float seed,float grav){ // drops thrown out of a splash
  if(age>1.3||length(d)>1.1)return 0.; float s=0.;
  for(int i=0;i<16;i++){float f=float(i),a=h1(seed+f*3.7)*TAU,v=.22+.62*h1(seed+f*9.1);
    vec2 q=vec2(cos(a),sin(a)*.8+.35)*v*age-vec2(0,grav*age*age); s+=rstep(cq*1.5,cq*.4,length(d-q));}
  return min(1.,s)*(1.-age/1.3);
}
float dendrite(vec2 d,float age,float seed){ // small sparks that branch like nerves: the plane is folded, so each fold adds a fork
  const float Z=3.; d*=Z; float px=cq*Z, r=length(d), life=.9; if(age>life||r>.95)return 0.;
  float a=at2(d.y,d.x)/TAU*6.+seed, id=floor(a), k=h1(mod(id,6.)*5.3+seed*17.), th=(fract(a)-.5-.35*(k-.5))*TAU/6.;
  float x=r*cos(th), y=r*sin(th), len=(.45+.45*k)*min(1.,age*9.), w=.011;
  y+=.030*sin(x*17.+k*20.)*smoothstep(0.,.2,x)+.014*sin(x*43.+k*50.);
  float at=.16+.12*h1(k*9.); if(x>at)y=abs(y)-min(x-at,.24)*.42;
  return (rstep(w+px*.7,w*.3,abs(y))*rstep(len,len*.6,x)*.8+rstep(.05+px*.5,0.,r)*rstep(.3,0.,age))*rstep(life,life*.3,age);
}

vec3 codeBg(vec2 q,vec2 m,vec2 g){
  float col=floor(max(0.,g.x)/18.);
  float per=floor(220.+h1(col*3.7)*260.);
  int yy=max(0,int(g.y)+2*int(per))+int(floor(uWt*per*2./3600.)); float row=float((yy/2)%int(per));
  float ln_=h2(vec2(col,row));
  float ind=floor(h1(col*9.1+row*2.3)*4.)*3.;
  float lx=float(int(max(0.,g.x))%18);
  float len=4.+floor(h1(col*5.3+row*1.7)*11.);
  float on=step(ind,lx)*step(lx,ind+len)*step(.22,ln_)*float(1-(yy&1));
  float gap=step(.16,h2(vec2(floor(g.x),row*1.3+col*7.)));
  float tok=h2(vec2(floor(lx/3.),row+col*13.));
  float pv=fract(-row*.05+uWt*floor(360.)/3600.+h1(col+5.)); pv=pv*pv; pv=pv*pv*pv;
  bool ice=COMP==4; float lit=exp(-max(0.,nearC)*4.2)*1.5*smoothstep(-.02,.09,nearC)+uAct*exp(-length(q-m)*4.5)*.8; // the code wakes up around the creature and the cursor
  vec3 c1=K(ice?vec3(.13,.24,.95):vec3(.05,.72,.46),uA), c2=K(ice?vec3(.62,.78,1.):vec3(.66,1.,.80),uB);
  float block=smoothstep(.38,.62,h2(vec2(col*3.1,floor(row/9.))));      // whole blocks are written, others left empty
  vec3 tc=mix(c1*.48,c2*.95,min(1.,step(.78,tok)+pv*.65+lit*.5));
  float cur=float(1-(yy&1))*step(abs(lx-(ind+len)),.9)*step(.5,fract(uWt*1.6+col));
  return (tc*on*gap*(.40+.20*block+lit*.95)+c2*cur*(.22+.5*lit))*(EYE?1.:min(1.,.16+.84*block+lit*.6))*(.55+.45*h2(g+vec2(row*3.1,col*7.3)));
}
vec3 drawWeb(vec2 q,vec2 m){
  vec2 w=q-vec2(.10*E2.x,.07*E2.y), d=q-m; float l=length(d);
  w+=d*exp(-l*l*8.)*.50*uAct;                                            // the threads are drawn to the cursor
  for(int i=0;i<4;i++){vec4 s=uShock[i];if(s.w<.5)continue;vec2 e=q-toW(s.xy);float r=length(e); // a touch sends a shiver through it
    w+=e/max(r,.02)*sin(r*30.-s.z*15.)*exp(-r*1.8-s.z*1.9)*.030;}
  w+=.007*vec2(sin(uWt*hr(1.1)+q.y*3.),cos(uWt*hr(.9)+q.x*3.));
  float r=length(w), a=at2(w.y,w.x); a+=.09*sin(a*3.+1.)+.05*sin(a*5.+2.4);
  float N=floor(18.*uDet+.5), s=a/TAU*N, f=fract(s+.5)-.5, id=mod(floor(s+.5)+N,N), sp=mod(floor(s)+N,N);
  float af=abs(f)/N*TAU*r, spk=ln(af,.0018);
  float sag=1.+.17*(1.-sqr(1.-2.*abs(f))), k=6.2*uDet, v=pow(r*sag,.80)*k, x=abs(fract(v)-.5)/(.8*k*pow(max(r,.05),-.2)*sag), n=floor(v);
  float ring=ln(x,.0012)*step(.07,r)*step(.05,h2(vec2(sp,n)));
  float hd=h2(vec2(id,n+3.)), dew=rstep(.0065+cq*1.1,cq*.25,length(vec2(af,x)))*step(.34,hd)*step(.10,r)*(.60+.40*sin(uWt*hr(1.+2.*hd)+hd*40.));
  float hm=h2(vec2(floor(s*4.),n+9.)), bead=rstep(cq*1.2,cq*.2,length(vec2((fract(s*4.)-.5)/N/4.*TAU*r,x)))*step(.80,hm)*.55;
  float lit=exp(-max(0.,nearC)*4.);
  vec3 silk=mix(K(vec3(.50,.56,.68),mix(uA,uW,.35)),K(vec3(1.,.12,.24),uB),min(1.,lit*1.5));
  float shine=.62+.38*sin(uWt*hr(.5)+id*1.7+r*2.5);
  return silk*(spk*.52+ring*.38)*(shine+lit*1.2)+K(vec3(.94,.97,1.),uB)*(dew*1.15+bead);
}
vec2 flicker(float id,float T,float w,out float k,out float t){ // lightning of its own accord: how bright, and where
  float n=floor(T/5.); k=n+id*131.; t=T-n*5.-2.*h1(k+9.); return vec2(step(.40,h1(k+3.))*strike(t),(h1(k+5.)*1.5-.98)*w);}
vec3 beam(vec2 q,vec2 m,vec2 E,vec2 g,float id,vec3 gold){
  float a=uWt*hr(.35)+id*2.4; vec2 L=vec2(.50*E.x,-.34*E.y+1.10), v=vec2(cos(PI+.16+.36*sin(a)),0.); v.y=-sqrt(max(0.,1.-v.x*v.x))*sign(sin(a)+.44); // the beam sweeps, or follows the cursor
  vec2 tm=m-L; v=normalize(mix(v,tm/max(length(tm),.05),uAct*.98)+vec2(1e-4)); vec2 d=q-L; float al=dot(d,v), pe=abs(d.x*v.y-d.y*v.x), dust=h2(g*1.3+floor(uT*7.));
  float b=rstep(.030+al*.125,.012+al*.05,pe)*step(.05,al)*exp(-al*(LINK>0?.32:.62)); // it reaches further with a display next door to light
  return gold*b*(.16+.95*step(.52,dust)*dust)+gold*exp(-length(d)*9.)*.75;
}
vec3 drawSea(vec2 q,vec2 m,vec2 g){
  float T=uWt, y0=-.34*E2.y, lx=.50*E2.x; vec3 c=vec3(0);
  vec3 blue=K(vec3(.14,.30,1.),uA), ice=K(vec3(.62,.88,1.),uB), gold=K(vec3(1.,.78,.34),mix(uB,uW,.4)), red=K(vec3(1.,.13,.22),uA), wht=K(vec3(.93,.95,1.),uW);
  float k, t; vec2 fk=flicker(ID,T,E2.x,k,t); float fl=fk.x, bx=fk.y;
  float hit=0., hx=0.; for(int i=0;i<4;i++){vec4 s=uShock[i];if(s.w<.5)continue;float e=min(1.,strike(s.z));if(e>hit){hit=e;hx=toW(s.xy).x;}}
  float gl=h2(g+floor(uT*3.));
  if(q.y>.22*E2.y){                                                      // storm clouds: banks of round heads, lit from above, dark underneath, and from inside by lightning
    float S=.27*sqrt(E2.y), f=fl*exp(-abs(q.x-bx)*2.4)+hit*exp(-abs(q.x-hx)*2.4);
#if LINK
    for(int i=0;i<3;i++)if(uNear[i].w>.5){float a,b; vec2 o_=flicker(uNearE[i].z,T,uNearE[i].x,a,b); f+=o_.x*exp(-abs(q.x*uNear[i].z+uNear[i].x-o_.y)*2.4);} // and by the lightning next door
#endif
    vec2 rag=vec2(n3(vec3(q*6.,T*.1),ivec3(4096,4096,360)),n3(vec3(q*6.,T*.1+50.),ivec3(4096,4096,360)))-.5; float wisp=n3(vec3(q*vec2(13.,17.),T*.2),ivec3(4096,4096,720))*.65+n3(vec3(q*vec2(29.,37.),T*.3),ivec3(4096,4096,1080))*.35-.5;
    for(int i=0;i<4;i++){
      float fi=float(i), sz=S*(1.12-.13*fi); int m=90+36*i;
      vec2 p=vec2(q.x/sz*.74+T*float(m)/3600.+fi*3.3,(q.y-E2.y*(.93-.145*fi)-.10*(n3(vec3(q.x*1.1,fi*5.,T*.02),ivec3(4096,4096,72))-.5))/sz)+rag*.40;
      vec2 b=bank(p,m,fi*211.); if(b.x<=0.)continue;
      float k=smoothstep(.02,.40,b.x+wisp*.34), t=smoothstep(.0,1.20,b.y+wisp*.30);
      c=mix(c,mix(blue,ice,clamp(.12+t*.75+f*.5,0.,1.))*(.020+(.12+.065*fi)*t*t*(1.+t)+f*(.05+.75*t))*(.84+.16*gl),k);
    }
  }
  float rx=q.x*30.+q.y*5., ri=floor(rx), rk=h1(ri*1.7+.3), ry=1.-fract(q.y*.8+T*floor(3400.+900.*rk)/3600.+rk*7.); // rain
  c+=blue*step(.80,rk)*pow(ry,12.)*.55*step(y0,q.y);
  if(fl>.03)c+=mix(blue,wht,.75)*bolt(q,vec2(bx,.80*E2.y),vec2(bx+(h1(k+7.)-.5)*.5,y0),k,.007,t<.05?t*20.:1.)*min(1.,fl)*1.4;
  for(int i=0;i<8;i++){                                                  // the sea, far to near
    float fi=float(i), z=fi/7.;
    if(i==2){                                                            // the rock and the lighthouse stand between two waves
      float e=q.x-lx, k=max(0.,e-.10), sl=e-min(k,.16), ry_=mix(y0-.05+.25*exp(-sl*sl*7.5)+.035*n3(vec3(q.x*13.,3.,1.)),y0+.165,smoothstep(.07,.12,e)*rstep(.40,.31,e)), in_=step(q.y,ry_)*step(y0-.14,q.y); // level beside the tower, for the hut
      c=mix(c,blue*(.10+.34*gl*smoothstep(-.12,.0,q.y-ry_))+ice*.10*step(.86,gl),in_); c+=blue*ln(abs(q.y-ry_),.004)*step(y0-.10,q.y)*.9;
      float b=y0+.16, h=(q.y-b)/.86, w=mix(.098,.066,clamp(h,0.,1.)), u=e/w;
      if(abs(e)<.36&&q.y>b-.02&&q.y<b+1.2){
        float lit=.40+.75*sqrt(max(0.,1.-sqr(u*.8+.25)));
        float a=step(abs(u),1.)*step(h,1.)*step(0.,h); vec3 tw=mix(wht*.92,red,step(.5,fract(h*2.5+.0)))*lit;
        tw*=1.-.85*step(abs(u+.1),.17)*step(abs(fract(h*2.5+.25)-.5),.13)*step(h,.95); c=mix(c,tw,a);
        float v=q.y-b-.86; vec2 r=abs(vec2(e,v-.012))-vec2(.105,.014); c=mix(c,wht*.80,step(max(r.x,r.y),0.)); // the gallery
        float room=step(abs(e),.056)*step(.026,v)*step(v,.135); c=mix(c,mix(gold,vec3(1),.55)*(1.15-.5*step(.80,fract(e*36.+.5))),room);
        float roof=step(abs(e),.088*(1.-(v-.135)/.115))*step(.135,v)*step(v,.25); c=mix(c,red*(.55+.55*sqrt(max(0.,1.-sqr(e/.09)))),roof); c+=wht*ln(length(vec2(e,v-.275)),.006);
        vec2 hq=vec2(e-.215,q.y-b-.045); float hut=step(abs(hq.x),.062)*step(abs(hq.y),.045); c=mix(c,wht*.45,hut); c=mix(c,gold,step(length(hq-vec2(-.01,0)),.018)); // the keeper's hut
        float hr_=step(abs(hq.x),.085*(1.-(hq.y-.045)/.065))*step(.045,hq.y)*step(hq.y,.11); c=mix(c,red*.95,hr_);
      }
    }
    float base=mix(y0,-.93*E2.y,pow(z,1.25)), am=mix(.010,.060,z), fr=mix(9.,2.6,z), sp=((i&1)==1?-1.:1.)*(.55+.35*z);
    float y=base+am*(sin(q.x*fr+T*hr(sp)+fi*2.1)+.45*sin(q.x*fr*2.3-T*hr(sp*1.4)+fi*4.3));
    float mx=q.x-m.x; y+=.09*exp(-mx*mx*9.)*exp(-sqr((m.y-base)*3.))*uAct;     // it swells under the cursor
    for(int j=0;j<4;j++){vec4 s=uShock[j];if(s.w<.5)continue;vec2 e=toW(s.xy);float dx=abs(q.x-e.x);y+=.055*sin(dx*22.-s.z*11.)*exp(-dx*2.4-s.z*1.8);}
    float dy=q.y-y, under=step(dy,0.), lw=mix(.003,.010,z);
    if(dy>lw+cq*.85)continue;
    float n=n3(vec3(q.x*mix(10.,4.,z)+T*sign(sp)*.30,fi*3.7,T*.25),ivec3(1080,4096,900));
    c*=1.-.90*under;
    float foam=smoothstep(.46,.72,n), dash=smoothstep(.56,.70,n3(vec3(q.x*mix(13.,5.,z)-T*sign(sp)*.20,dy*mix(60.,24.,z),fi*5.),ivec3(720,4096,4096)));
    c+=under*(blue*(.05+.13*exp(dy*9.))+mix(blue,ice,foam)*dash*.42*exp(dy*5.));
    c+=mix(blue*1.1,ice,foam)*ln(abs(dy),lw)*(.42+.75*foam);
  }
  c+=beam(q,m,E2,g,ID,gold);
#if LINK
  for(int i=0;i<3;i++)if(uNear[i].w>.5)c+=beam(q*uNear[i].z+uNear[i].xy,m*uNear[i].z+uNear[i].xy,uNearE[i].xy,g,uNearE[i].z,gold); // the lighthouses next door
#endif
  for(int i=0;i<4;i++){vec4 s=uShock[i];if(s.w<.5)continue;vec2 e=toW(s.xy);e.y=min(e.y,y0-.02);e=q-e;c+=ice*burst(e,s.z,float(i)*7.+3.,.55)+wht*exp(-length(e*vec2(1.,1.8))*8.-s.z*6.);} // where it meets the water
  return c;
}
vec3 drawFalls(vec2 q,vec2 m,vec2 g){
  float T=uWt, top=.76*E2.y, bot=-.60*E2.y, hw=min(.46,E2.x*.52), ax=abs(q.x); vec3 c=vec3(0);
  vec3 sea=K(vec3(.03,.46,.80),uA), ice=K(vec3(.66,.97,1.),uB), leaf=K(vec3(.12,.92,.42),uA), stone=K(vec3(.22,.32,.62),uA*.7), pink=K(vec3(.95,.35,.75),uB);
  float gl=h2(g+3.), wob=.035*n3(vec3(q.y*7.,1.,sign(q.x)*4.+5.));
  if(ax>hw-.02){                                                         // the cave walls
    vec2 v=vor(vec2(q.x,q.y*1.25)*6.+7.); float o=ax-hw, sh=exp(-max(0.,o)*1.5);
    c+=stone*(rstep(.10,.01,v.y)*.55+.16*gl)*sh*step(q.y,top)*(.55+.45*step(.35,h2(floor(q*6.))));
    c+=leaf*step(.66,n3(vec3(q*vec2(16.,12.),2.)))*exp(-max(0.,o)*9.)*step(q.y,top-.1)*(.35+.65*gl);
  }
  float lip=top+.030*n3(vec3(q.x*6.,4.,2.))-.015; c+=stone*step(lip,q.y)*(.07+.50*step(.88,gl))*exp(-(q.y-lip)*5.); if(ax>hw)c+=mix(stone,leaf,.45)*ln(abs(q.y-lip),.008)*(.5+.5*gl);
  float R=0., hole=1., rim=0., gap=9., lead=0.; vec2 w=q;                // the water breaks around whatever the cursor points at, and tumbles back together below it
  float inF=rstep(hw+.12,hw-.05,abs(m.x))*step(m.y,top+.1)*step(bot-.05,m.y); R=.135*uAct*inF;
  bool anyT=R>.015;
  if(!anyT&&ax<hw+.1&&uTrail[0].w>0.)for(int i=0;i<8;i++){vec4 s=uTrail[i];if(s.w>.01&&s.z<.65){vec2 tp=toW(s.xy);if(abs(tp.x)<hw+.12&&tp.y<=top+.1&&tp.y>=bot-.05){anyT=true;break;}}}
  if(ax<hw+.1&&anyT){
    float tu=n3(vec3(q.x*6.,q.y*3.+T*3.5,T*.7),ivec3(4096,12600,2520))-.5+.55*(n3(vec3(q.x*17.,q.y*7.+T*8.,5.),ivec3(4096,28800,4096))-.5); // turbulence, falling with the water
    for(int i=0;i<9;i++){                                                // the cursor, then where it has been: those gaps fall away and close
      vec4 s=i==0?vec4(0):uTrail[max(i-1,0)]; vec2 tp=i==0?m:toW(s.xy);
      float inT=i==0?1.:rstep(hw+.12,hw-.05,abs(tp.x))*step(tp.y,top+.1)*step(bot-.05,tp.y);
      float r=i==0?R:.115*s.w*sqrt(max(0.,1.-s.z/.65))*inT; if(r<.015)continue;
      vec2 d=q-(i==0?m:tp-vec2(0,s.z*(.5+1.6*s.z))); float dn=max(0.,-d.y), hf=r*(1.-.85*smoothstep(.05,.40+3.2*r,dn));
      float e=(d.y>0.?length(d*vec2(1.,1.25))-r:abs(d.x+tu*.10*min(1.,dn*3.))-hf)+tu*(.11+.20*min(dn,.6)); if(e<gap){gap=e;lead=exp(-dn*3.5);}
      if(i==0){float l=d.y>0.?length(d):abs(d.x), h=d.y>0.?r:hf; w.x=m.x+d.x*sqrt(max(0.,l*l-h*h*.9))/max(l,1e-3);}
    }
    if(gap<.5){
      w.x+=tu*.07*exp(-max(gap,0.)*7.);
      float thr=smoothstep(.60,.80,n3(vec3(q.x*24.,q.y*1.7+T*2.5,9.),ivec3(4096,9000,4096)))*(1.-lead), row=floor(q.y*24.+T*26.), dr=h2(vec2(floor(q.x*52.),mod(row,480.)));
      hole=max(smoothstep(-.025,.03,gap),thr*.55);                        // some threads of water fall straight through
      rim=exp(-sqr((gap-.015-.02*tu)*mix(18.,38.,lead)))*(.08+.80*lead+.6*tu)*smoothstep(.22,.62,n3(vec3(q.x*15.,q.y*9.+T*7.,T*2.),ivec3(4096,25200,7200)))*1.25+step(.93,dr)*rstep(.10,.0,abs(gap+.02))*.85; // broken foam and loose drops
      rim=max(rim,0.);
    }
  }
  float in_=rstep(hw+.004,hw-.012,ax+wob)*step(bot,q.y)*step(q.y,top+.03);
  if(in_>0.){
    float f=0., hi=0.;
    for(int i=0;i<2;i++){float n=(i==0?38.:74.)*uDet, x=w.x*n+float(i)*9.3, id=floor(x), h=h1(id*3.17+1.9+float(i)*50.);
      float ph=fract(q.y*(i==0?.85:1.5)+T*floor((i==0?3300.:5200.)*(.75+.5*h))/3600.+h*7.), tl=1.-ph, a=rstep(.56,.16,abs(fract(x)-.5));
      f+=a*(.20+.55*tl*tl); hi+=a*tl*tl*tl*tl*tl;}
    float br=.75+.35*n3(vec3(w.x*9.,q.y*2.2+T*1.4,3.),ivec3(4096,5040,4096));
    c=mix(c,vec3(0),in_*.92); c+=in_*hole*br*(sea*f*.95+ice*hi*.85); c+=in_*ice*rim*.95; c+=ice*in_*exp(-sqr((q.y-top+.02)*22.))*.8*hole;
  }
  float ms=exp(-abs(q.y-bot)*9.)*rstep(hw+.26,hw-.15,ax); c+=mix(sea,ice,.6)*ms*(.25+.9*step(.42,h2(g+floor(uT*9.))))*n3(vec3(q.x*6.,T*.8,2.),ivec3(4096,2880,4096))*1.5; // spray
  if(q.y<bot){                                                           // the pool, seen at a slant
    float z=.30/(bot-q.y+.07), x=q.x*z*3.; vec2 r=vec2(q.x,(q.y-bot+.02)*3.2);
    float wv=sin(length(r)*30.-T*hr(5.)), ti=rstep(.16,.03,min(abs(fract(x*1.6)-.5),abs(fract(z*2.6)-.5)));
    for(int i=0;i<4;i++){vec4 s=uShock[i];if(s.w<.5)continue;vec2 e=toW(s.xy);float d=length(vec2(q.x-e.x,(q.y-min(e.y,bot-.05))*3.));wv+=1.6*sin(d*34.-s.z*17.)*exp(-d*1.6-s.z*1.6);}
    float fd=exp(-max(0.,ax-hw*.6)*1.7); c+=sea*(.13+.26*ti+.34*smoothstep(.25,1.,wv))*fd+ice*smoothstep(1.0,1.7,wv)*.5+ice*smoothstep(.75,1.,wv)*.40*rstep(hw+.1,0.,ax)*(.4+.6*gl);
  }
  float vx=q.x*8., vi=floor(vx), vh=h1(vi*5.7+3.3), len=(.26+.62*vh)*E2.y, y=lip-q.y;     // hanging vines
  if(ax>hw+.05&&y>0.&&y<len&&vh>.22){
    float o=(fract(vx)-.5-.25*(vh-.5))/8.+.030*sin(q.y*5.+T*hr(.9)+vh*6.)*y/len, lf=fract(y*13.+vh*4.), sd=(fract(y*6.5+vh*2.)<.5)?1.:-1.;
    c+=leaf*ln(abs(o),.003)*.55+leaf*rstep(.020+cq*.8,.004,length(vec2(o-sd*.020,(lf-.5)/13.)*vec2(1.,1.5)))*(.65+.45*vh);
    c+=pink*rstep(.022+cq*.5,.004,length(vec2(o,y-len+.03)))*step(.62,h1(vi+8.));
  }
  float gx=q.x*17., gi=floor(gx), gh=h1(gi*2.3+.7), bh=(.10+.26*gh*gh)*smoothstep(hw,hw+.45,ax), gy=q.y+E2.y; // ferns in the corners
  if(gy>0.&&gy<bh){float o=fract(gx)-.5-.35*sin(gi*3.)*gy/max(bh,.01)-.1*sin(T*hr(1.2)+gi)*gy/max(bh,.01);c=mix(c,leaf*(.35+.75*gy/bh),rstep(.34*(1.-gy/bh)+.16,.05,abs(o)));}
  for(int i=0;i<4;i++){vec4 s=uShock[i];if(s.w<.5)continue;vec2 e=toW(s.xy);c+=ice*burst(q-e,s.z,float(i)*7.+3.,.9);}
  return c;
}
vec3 galaxy(vec2 sq,float tilt,float z,float sc,float dn,float turn,float arms){
  float T=uWt; vec2 d=rot(tilt)*sq; d.y*=z; d/=sc; float r=length(d), th=at2(d.y,d.x);
  vec3 blue=K(vec3(.30,.46,1.),uA), vio=K(vec3(.80,.32,1.),mix(uA,uB,.55)), wht=K(vec3(.93,.94,1.),mix(uB,uW,.5)), c=vec3(0);
  float pat=T*hr(.05)+turn;                                                   // the arms turn as one, and the stars drift through them
  if(r<1.35)for(int i=0;i<4;i++){
    float fi=float(i), n=(15.+9.*fi)*uDet*dn, an=-T*hr(.028+.010*fi)-fi-turn; vec2 s=rot(an)*d*n, c0=floor(s); float h=h2(c0+fi*37.), h_=h2(c0+fi*91.+5.);
    vec2 o=c0+.22+.56*vec2(h_,h2(c0+fi*13.+9.)), w=o*rot(an)/n; float R=length(w), t=at2(w.y,w.x);
    float arm=max(0.,.5+.5*cos(arms*t+5.6*log(R+.09)+pat*arms)), de=(pow(arm,2.8)*1.30+.05)*exp(-R*1.05)*rstep(1.12,.80,R)+exp(-R*R*46.);
    if(h>de*1.05)continue;
    vec2 e=(s-o)*rot(an)/n*sc; e.y/=z; float b=.45+.55*h_*h_, tw=.78+.22*sin(T*hr(1.+3.*h_)+h_*50.);
    c+=mix(mix(blue,vio,step(.56,fract(h_*7.3))),wht,step(.80,fract(h_*3.7))*.8+exp(-R*5.)*.5)*rstep(cq*(.95+.65*h_),cq*.25,length(e))*b*tw*1.25;
  }
  float arm=max(0.,.5+.5*cos(arms*th+5.6*log(r+.09)+pat*arms)); c+=mix(blue,vio,smoothstep(.2,.8,r))*pow(arm,3.)*exp(-r*2.6)*.20;
  return c+wht*exp(-r*r*120.)*1.5+blue*exp(-r*6.5)*.42;
}
vec3 drawGalaxy(vec2 q){
  bool tall=E2.y>E2.x; float T=uWt; vec2 sq=q-vec2(-.05*E2.x,.02); vec3 wht=K(vec3(.93,.94,1.),mix(uB,uW,.5)), c=vec3(0);
#if LINK
  for(int i=0;i<5;i++){vec4 a=uGal[i],b=uGalB[i];if(a.w<=.002||length(q-a.xy)>a.z*1.4)continue;c+=galaxy(q-a.xy,b.x,b.y,a.z,b.z,b.w,i==4?4.:2.)*a.w;
    if(i==4)c+=K(vec3(1.,.66,.34),mix(uA,uB,.5))*exp(-length(q-a.xy)/a.z*6.)*.50*a.w;}
  if(uFlash.z>=0.){float l=length(q-uFlash.xy),t=uFlash.z;c+=wht*(exp(-l*(1.2+t*1.5))*exp(-t*1.1)*1.6+exp(-sqr((l-t*.9)*5.))*exp(-t*.55)*.60);} // the collision, and its wave
#else
  c+=galaxy(sq,tall?-1.15:-.34,tall?1.55:1.95,min(max(E2.x,E2.y)*.94,tall?1.50:1.62),1.,0.,2.);
#endif
  vec2 s=sq*13.+40., i0=floor(s); float h=h2(i0); c+=wht*step(.90,h)*rstep(cq*13.*.8,.02,length(fract(s)-.2-.6*vec2(h2(i0+3.),h2(i0+8.))))*(.35+.30*sin(T*hr(1.4)+h*90.)); // far stars
  return c;
}
float tuft(vec2 v,float s){float l=length(v);if(l>s)return 0.;return rstep(s*.42,0.,l)+.55*rstep(s,s*.2,l)*sqr(cos(3.*at2(v.y,v.x)));}
vec3 drawMeadow(vec2 q,vec2 m,vec2 g){
  float T=uWt, fl=q.y+E2.y; vec3 c=vec3(0);
  vec3 pale=K(vec3(.66,.84,1.),mix(uB,uW,.4)), hot=K(vec3(.95,.99,1.),uW), gr=K(vec3(.10,.82,.50),uA), gr2=K(vec3(.55,1.,.62),uB);
  vec2 s0=q*9.+30., i0=floor(s0); float sh=h2(i0); c+=pale*step(.93,sh)*rstep(cq*9.*.8,.02,length(fract(s0)-.5))*(.28+.22*sin(T*hr(1.2)+sh*90.));
  int n=int(84.*uDet);
  for(int k=0;k<3;k++){
    vec4 H=uHead[k], D=uHead[k+3]; float fk=float(k), R=H.z; vec2 am=H.xy-m;
    vec2 hd=H.xy+vec2(.022*sin(T*hr(.8)+fk*2.)+.05*exp(-dot(am,am)*5.)*sign(am.x+1e-4)*uAct,0.);
    float t=clamp((q.y+E2.y)/(hd.y+E2.y),0.,1.), bx=H.x-.10*sign(H.x)*(1.-.4*fk), x=mix(bx,hd.x,t*t*(3.-2.*t));      // the stem
    float st=rstep(.013+cq*.7,.005,abs(q.x-x))*step(q.y,hd.y); c=mix(c,mix(gr,gr2,.35+.4*sin(q.y*40.)*.5)*(.55+.45*t),st);
    vec2 d=q-hd; float l=length(d), gw=H.w;
    c+=mix(gr2,hot,.4)*rstep(.034,.010,l);
    float fly=D.z;                                                       // seconds since it was blown, or below zero
    if(fly<0.&&l>R*1.3||fly>=0.&&l>R+.35+fly*.62)continue;
    if(fly<0.||gw>.01)c+=pale*rstep(R*gw*1.05,R*gw*.5,l)*.09;
    float sz=R*.17;
    for(int i=0;i<n;i++){                                                // seeds spread evenly over a ball
      float f=float(i), z=1.-2.*(f+.5)/float(n), a=f*2.39996+fk+.25*sin(T*hr(.3)), h=h1(f+fk*70.), rr=sqrt(1.-z*z); vec2 o=vec2(cos(a)*rr,sin(a)*rr)*R; float br=.40+.60*(z*.5+.5);
      if(gw>.01){vec2 v=d-o*gw;float lv=length(v);if(lv<sz)c+=mix(pale,hot,.5*br)*tuft(v,sz*(.75+.25*br))*br*.80*gw;
        if(z>-.2)c+=pale*rstep(cq*.7,0.,seg(d,vec2(0),o*gw))*.11*gw;}
      if(fly>=0.){float u=fly-.55*h*(1.-.6*dot(o/R,D.xy));               // the near side lets go first
        vec2 v; float fade=1.; if(u<=0.)v=o; else{float e=1.-exp(-u*1.5);v=o*(1.+.7*e)+D.xy*e*(.35+.45*h)+vec2(.10*u*(.6+h),.050*u*(.4+h))+.045*min(u,1.)*vec2(sin(u*2.1+h*9.),cos(u*1.7+h*20.));fade=rstep(7.5,3.5+2.*h,u);}
        v=d-v; if(dot(v,v)<sz*sz*1.2)c+=mix(pale,hot,.6)*tuft(v,sz*.85)*br*fade*1.05;}
    }
  }
  for(int j=0;j<2;j++){                                                  // grass
    float fj=float(j), dn=(19.+12.*fj)*uDet, x=q.x*dn+fj*5., id=floor(x), h=h1(id*1.9+fj*31.), bh=(.10+.25*h*h)*(1.-.25*fj)*(E2.y>1.3?1.35:1.); if(fl>bh)continue;
    float y=fl/bh, sw=(.30*sin(T*hr(1.3)+id*.7+q.x*2.)+.55*(h-.5)+uAct*.8*exp(-sqr((q.x-m.x)*4.))*exp(-abs(m.y+E2.y)*2.5)*sign(q.x-m.x))*y*y;
    c=mix(c,mix(gr*.45,mix(gr,gr2,h),y)*(1.-.35*fj),rstep(.30*(1.-y)+cq*dn*.35,.05,abs(fract(x)-.5-sw)));
  }
  return c;
}

float dune(float x,int i,float z,out float s,out float h){ // height of one row of dunes: a long slope up, a sharp crest, a short slope down
  float fi=float(i), u=x*mix(.62,.34,z)+fi*.37+.18, id=floor(u); s=fract(u); h=s<.66?pow(s/.66,1.55):pow((1.-s)/.34,1.35);
  return mix(-.12*E2.y,-.90*E2.y,pow(z,1.15))+h*mix(.13,.34,z)*(.62+.38*h1(id*3.1+fi*7.7));
}
vec3 drawDesert(vec2 q,vec2 m,vec2 g){
  float T=uWt, hz=-.12*E2.y, gl=h2(g+5.), s, h; vec3 c=vec3(0);
  vec3 sand=K(vec3(1.,.56,.22),uA), pale=K(vec3(1.,.90,.68),mix(uB,uW,.4)), dusk=K(vec3(.34,.24,.86),uA*.7), star=K(vec3(.80,.86,1.),uW), leaf=K(vec3(.16,.62,.42),uA*.7);
  if(q.y>hz-.05){                                                        // the sky
    vec2 s0=q*9.+40., i0=floor(s0); float sh=h2(i0), al=q.y-hz; c+=star*step(.88,sh)*rstep(cq*9.*.8,.02,length(fract(s0)-.5))*(.60+.40*sin(T*hr(1.1)+sh*90.));
    c+=dusk*(exp(-max(0.,al)*2.4)*.40+.05)*(.35+.65*gl);
    float k=floor(T/9.), t=T-k*9.-5.*h1(k+2.); vec2 a=vec2((h1(k+4.)*1.4-.5)*E2.x,.92*E2.y), v=normalize(vec2(-1.,-.42)); if(t>0.&&t<.9){float w=dot(q-a,v)-t*1.5; c+=star*ln(abs(dot(q-a,vec2(v.y,-v.x))),.004)*step(w,0.)*exp(w*5.)*(1.-t/.9)*1.3;} // a shooting star now and then
    vec2 d=q-vec2(-.46*E2.x,.40*E2.y); float l=length(d), R=.27;          // the moon
    float cr=smoothstep(.40,.60,n3(vec3(d*8.+20.,2.)))*.62+smoothstep(.50,.70,n3(vec3(d*19.+9.,5.)))*.24; cr*=rstep(R*.96,R*.66,l);
    c=mix(c,pale*(.62-.50*cr)*(.55+.45*sqrt(max(0.,1.-l*l/(R*R)))),rstep(R+cq*.4,R-cq*.4,l)); c+=pale*exp(-max(0.,l-R)*4.5)*.16*(.4+.6*gl)*step(R,l);
    for(int i=0;i<2;i++){                                                // table mountains, far away
      float mx=(i==0?.70:.20)*E2.x, w=i==0?.34:.17, tp=(i==0?.34:.19)+.02*n3(vec3(q.x*9.,float(i),1.)), e=abs(q.x-mx)+.05*n3(vec3(q.y*14.,q.x*3.,4.)), y=tp*rstep(w,w*.62,e);
      if(al<y)c=mix(dusk*.10,dusk*(.20+.42*step(.55,n3(vec3(q.x*2.5,q.y*34.,3.)))),step(q.x,mx+.04))*(.6+.4*gl)+dusk*ln(abs(al-y),.004)*.8;
    }
  }
  for(int i=0;i<5;i++){                                                  // the dunes, far to near
    float fi=float(i), z=fi/4., y=dune(q.x,i,z,s,h), dy=q.y-y;
    if(i==3)for(int j=0;j<3;j++){                                        // cactuses between two rows
      float cx=(j==0?.80:j==1?.34:-.86)*E2.x, sz=j==0?1.:j==1?.62:.74, a,b; vec2 v=(q-vec2(cx,dune(cx,2,.5,a,b)-.05))/sz; if(abs(v.x)>.2||v.y>.7||v.y<-.1)continue;
      float d=min(seg(v,vec2(0),vec2(0,.50))-.036,min(min(seg(v,vec2(0,.20),vec2(.115,.22)),seg(v,vec2(.115,.22),vec2(.115,.37)))-.024,min(seg(v,vec2(0,.13),vec2(-.10,.15)),seg(v,vec2(-.10,.15),vec2(-.10,.27)))-.022)), k=cq/sz;
      c=mix(c,leaf*(.10+.30*step(.5,fract(v.x*46.))),rstep(k*.5,-k*.3,d)); c+=mix(leaf,pale,.55)*rstep(k*1.1,0.,abs(d+.006))*step(v.x,.10*step(.1,abs(v.x)))*.75;
    }
    if(dy<0.){
      vec2 e=q-m; float cu=exp(-dot(e,e)*7.)*uAct, wv=0.;                // the sand ripples, and rings run through it after a click
      for(int j=0;j<4;j++){vec4 k=uShock[j];if(k.w<.5)continue;vec2 r=q-toW(k.xy);r.y*=2.2;float l=length(r);wv+=2.4*sin(l*24.-k.z*12.)*exp(-l*1.7-k.z*1.7);}
      float a,b; dune(q.x-dy*.55-.05*sin(dy*13.+fi*2.)*min(1.,-dy*6.),i,z,a,b); // which side of the crest: the light comes from the moon
      float lit=rstep(.68,.63,a)*smoothstep(-.12,.10,a), far=mix(74.,30.,z), rp=.5+.5*sin(dy*far+q.x*mix(9.,5.,z)+2.6*n3(vec3(q.x*3.+fi*5.,dy*5.,T*.1),ivec3(4096,4096,360))+wv+cu*5.);
      c=sand*(.05+lit*(.20+.62*rp*rp)+(1.-lit)*.10*rp)*(.35+.65*exp(dy*mix(5.,2.4,z)))*(.72+.28*gl)*mix(.62,1.,z);
      c+=pale*(rp*rp*rp*(.55*cu+.22*max(0.,wv))+.10*lit*rp*rp);
      c+=mix(sand,pale,.55*lit)*ln(abs(dy),mix(.003,.006,z))*(.28+.72*h);
    }else if(dy<.16){float blow=n3(vec3(q.x*6.-T*2.,dy*46.,fi*7.),ivec3(7200,4096,4096));c+=mix(sand,pale,.35)*smoothstep(.52,.80,blow)*exp(-dy*17.)*h*h*step(.30,s)*(.45+.55*gl)*.75;} // sand blowing off the crests
  }
  for(int i=0;i<4;i++){vec4 k=uShock[i];if(k.w<.5)continue;vec2 e=toW(k.xy);c+=mix(sand,pale,.5)*burst(q-e,k.z,float(i)*7.+3.,.8);}
  return c;
}

// ---- companions: colour, and how much they cover
vec4 over(vec4 a,vec3 c,float k){k=clamp(k,0.,1.);return vec4(mix(a.rgb,c,k),max(a.a,k));}
vec2 leg(vec2 q,vec2 a,vec2 b,vec2 fwd,float h){ // a leg with two knees, bowed towards fwd: distance to the thigh, distance to the shin
  vec2 v=b-a,p=vec2(-v.y,v.x);p*=(dot(p,fwd)<0.?-h:h)/max(length(v),1e-3);vec2 j=a+v*.34+p,k=a+v*.74+p*.85;return vec2(min(seg(q,a,j),seg(q,j,k)),seg(q,k,b));}
vec4 drawDragon(vec2 q){
  float T=uWt; vec3 dk=K(vec3(.02,.42,.24),uA*.55), gn=K(vec3(.10,.95,.52),uA), lt=K(vec3(.74,1.,.80),uB), au=K(vec3(1.,.72,.18),mix(uB,uW,.45)), fire=K(vec3(1.,.40,.10),uB);
  vec4 o=vec4(0); float best=9.,bs=0.,bv=0.,bw=.05,lap=9.;                             // from the tail up, so where it crosses itself the part nearer the head lies on top
  for(int i=14;i>=0;i--){vec2 a=uSpine[i].xy,e=uSpine[i+1].xy-a,v=q-a;float h=clamp(dot(v,e)/max(dot(e,e),1e-6),0.,1.),w=mix(uSpine[i].w,uSpine[i+1].w,h),d=length(v-e*h)-w;
    bool up=bs-float(i)-h>2.5; if(d<best||up&&d<0.){best=d;bs=float(i)+h;bw=w;bv=(e.x*v.y-e.y*v.x)/max(length(e),1e-4);lap=9.;}else if(up)lap=min(lap,d);} // lap: how close the part on top is, for its shadow
  nearC=best; vec2 hd=uSpine[0].xy; float ha=uSpine[0].z; vec2 f=vec2(cos(ha),sin(ha)), n=vec2(-f.y,f.x), l=vec2(dot(q-hd,f),dot(q-hd,n))/1.22; float ay=abs(l.y), sd=l.y<0.?-1.:1.;
  if(best>.75&&length(l)>.9)return o;
  vec2 tl=uSpine[15].xy, tf=normalize(tl-uSpine[14].xy+1e-5), t=vec2(dot(q-tl,tf),dot(q-tl,vec2(-tf.y,tf.x))); // the flame at the end of the tail
  float ft=t.x/.30, fw=.105*sin(clamp(ft,0.,1.)*PI*.86+.30)*(.72+.28*cos(t.y*70.+T*hr(9.)+t.x*22.)); if(ft>-.1&&ft<1.)o=over(o,mix(mix(lt,au,.7),fire,smoothstep(.0,.9,ft+abs(t.y)*3.)),rstep(fw,fw*.45,abs(t.y))*rstep(1.,.75,ft)*1.1);
  for(int k=0;k<2;k++){int i=k==0?4:10;vec2 a=uSpine[i].xy,e=normalize(uSpine[i-1].xy-uSpine[i+1].xy+1e-5),p=vec2(-e.y,e.x);float w=uSpine[i].w; // four legs with claws
    for(float s=-1.;s<=1.;s+=2.){float sw=.075*sin(T*hr(3.)+s*1.6+float(k)*2.);vec2 r=a+p*s*w*.6,kn=r+p*s*.125+e*(.055+sw),ft=kn+p*s*.050+e*(.115+sw*.5);
      o=over(o,mix(gn,lt,.35),rstep(.030+cq*.5,.016,min(seg(q,r,kn),seg(q,kn,ft)))); for(float c=-1.;c<=1.;c++)o=over(o,mix(lt,au,.35),ln(seg(q,ft,ft+rot(-c*.62)*(e*.8+p*s*.4)*.075),.006));}}
  float u=bv/max(bw,1e-4), rib=.5+.5*cos((bs*2.+u*u*.42)*TAU), hull=rstep(cq*.6,-cq*.4,best), sh=sqrt(max(0.,1.-u*u)); // the body: ribs, a bright belly line and fins
  float fin=rstep(.050*(1.-fract(bs*2.))+cq*.3,0.,best)*step(0.,best)*step(.6,bs); o=over(o,au*.95,fin*.95*step(bs,14.6));
  o=over(o,mix(dk,mix(gn,lt,rib*sh*.75),.12+.88*rib*(.35+.65*sh))*mix(.25,1.,smoothstep(0.,.07,lap)),hull);
  float cr=abs(u)+abs(fract(bs*2.+.5)-.5)*1.1; o=over(o,mix(au,vec3(1),.25),rstep(.46,.26,cr)*hull*.95);
  if(length(l)<.50){                                                     // the head, seen from above
    float mn=0.; for(int i=0;i<5;i++){float fi=float(i),a=2.05+fi*.24,len=.17+.05*sin(fi*2.3)+.018*sin(T*hr(4.)+fi*1.7+sd);mn=max(mn,rstep(.020+cq*.4,.004,seg(vec2(l.x+.03,ay),vec2(0,.05),vec2(cos(a),sin(a)*.72)*len)));} o=over(o,mix(au,gn,.35),mn*.95);
    float h1_=min(seg(vec2(l.x,ay),vec2(-.02,.045),vec2(-.13,.115)),seg(vec2(l.x,ay),vec2(-.13,.115),vec2(-.27,.105))); h1_=min(h1_,seg(vec2(l.x,ay),vec2(-.13,.115),vec2(-.17,.175))); o=over(o,mix(au,vec3(1),.35),ln(h1_,.013));
    float w1=min(seg(vec2(l.x,ay),vec2(.17,.035),vec2(.16+.02*sin(T*hr(2.5)+sd),.13)),seg(vec2(l.x,ay),vec2(.16+.02*sin(T*hr(2.5)+sd),.13),vec2(-.02,.215+.03*sin(T*hr(2.)+sd)))); o=over(o,mix(lt,au,.4),ln(w1,.004)*.9);
    vec2 h=vec2(l.x,ay); float sn=mix(.070,.036,smoothstep(.02,.20,l.x)), sk=max(length(vec2(max(0.,l.x-.17)*1.1+max(0.,-l.x-.01)*.9,ay))-sn,-.2); // a long muzzle, flared at the nose, on a broad skull
    sk=min(min(sk,length((h-vec2(.175,.022))*vec2(.9,1.))-.024),length((h-vec2(-.005,.045))*vec2(.72,1.))-.046);
    float in_=rstep(cq*.6,-cq*.4,sk), sc=.5+.5*cos((l.x*26.-ay*9.)*3.); o=over(o,mix(lt,mix(dk,gn,.35+.45*sc*step(l.x,.12)),smoothstep(.004,.024,-sk)),in_);
    o=over(o,au,ln(ay,.005)*in_*step(l.x,.13)*step(-.05,l.x)); o=over(o,lt,ln(seg(h,vec2(.10,.030),vec2(-.045,.088)),.010)); // crest and brows
    o=over(o,mix(au,vec3(1),.35),ln(seg(h,vec2(-.01,.082),vec2(-.085,.125)),.007)); o=over(o,dk*.35,rstep(.011+cq*.2,.003,length(h-vec2(.182,.017))));
    o=over(o,dk*.2,rstep(.027,.018,length((h-vec2(.040,.044))*vec2(.75,1.)))); o=over(o,vec3(1,.98,.85),rstep(.015+cq*.4,.004,length(h-vec2(.044,.044))));
  }
  o.rgb+=gn*exp(-max(0.,best)*9.)*.16*(1.-o.a); return o;
}
vec4 drawSpider(vec2 q){
  vec2 b=uSpine[0].xy; float ba=uSpine[0].z; vec2 f=vec2(cos(ba),sin(ba)), n=vec2(-f.y,f.x), l=vec2(dot(q-b,f),dot(q-b,n)); vec4 o=vec4(0); nearC=length(q-b)-.13; if(nearC>.75)return o;
  vec3 red=K(vec3(1.,.08,.20),uA), hot=K(vec3(1.,.60,.62),uB); float nl=9.;
  for(int i=0;i<8;i++){float s=i<4?1.:-1.;int k=i%4;vec4 F=uSpine[1+i];vec2 r=b+f*(.045-.028*float(k))+n*s*.040,g=leg(q,r,F.xy,k<2?f:-f,.075+.02*F.z); // eight jointed legs that really step
    nl=min(nl,min(g.x,g.y));o=over(o,mix(red,hot,.15+.6*F.z),max(ln(g.x,.015),ln(g.y,.008)));}
  vec2 ab=vec2(l.x+.150,l.y); float A=length(ab/vec2(.128,.098)), H=length(vec2(l.x,l.y)/vec2(.070,.058)), wd=length(vec2(l.x+.045,l.y))-.022;
  o=over(o,mix(red*.75,hot,.55*sqrt(max(0.,1.-A*A))),rstep(1.08,.90,A)); float ch=rstep(.30,.12,abs(fract(ab.x*24.-abs(ab.y)*14.)-.5))*step(A,.86); o=over(o,mix(hot,vec3(1),.45),ch*.8*rstep(.085,.045,abs(ab.y)));
  o=over(o,mix(red,hot,.45),rstep(cq*.6,0.,wd)); o=over(o,mix(red,hot,.35+.4*sqrt(max(0.,1.-H*H))),rstep(1.1,.9,H));
  for(float s=-1.;s<=1.;s+=2.){o=over(o,hot,ln(seg(l,vec2(.055,s*.022),vec2(.105,s*.030+.006*sin(uWt*hr(4.)+s))),.007));o=over(o,vec3(1),rstep(.011+cq*.35,.003,length(l-vec2(.045,s*.018))));}
  o.rgb+=red*(exp(-nl*11.)*.26+exp(-max(0.,nearC)*7.)*.20)*(1.-o.a); return o;
}
vec4 drawScorpion(vec2 q){
  const float Z=.72; /* its size: WALK[4] holds its steps at the same scale */ cq/=Z; q=uSpine[0].xy+(q-uSpine[0].xy)/Z;
  vec2 b=uSpine[0].xy; float ba=uSpine[0].z, st=uSpine[9].z, T=uWt; vec2 f=vec2(cos(ba),sin(ba)), n=vec2(-f.y,f.x), l=vec2(dot(q-b,f),dot(q-b,n)); vec4 o=vec4(0); nearC=length(vec2(max(0.,abs(l.x)-.16),l.y))-.12; nearC*=Z; if(length(q-b)>.85){cq*=Z;return o;}
  vec3 dp=K(vec3(.10,.18,.85),uA), md=K(vec3(.32,.48,1.),mix(uA,uB,.35)), hi=K(vec3(.80,.90,1.),uB); float nl=9.;
  for(int i=0;i<8;i++){float s=i<4?1.:-1.;int k=i%4;vec4 F=uSpine[1+i];vec2 r=b+f*(.070-.055*float(k))+n*s*.055,g=leg(q,r,b+(F.xy-b)/Z,k<2?f:-f,.045);nl=min(nl,min(g.x,g.y));o=over(o,mix(dp,md,.35+.6*F.z),max(ln(g.x,.012),ln(g.y,.006)));}
  float side=uSpine[9].w; vec2 p=vec2(-.225,0.); float an=PI, bd=.040;    // the tail curls over, and straightens to strike
  for(int i=0;i<8;i++){float fi=float(i);an-=side*mix(.10+.075*fi,.02+.02*fi,st)+.03*sin(T*hr(1.6)+fi*.8);vec2 e=p+vec2(cos(an),sin(an))*.082;float w=mix(.043,.024,fi/7.);
    float d=length(l-(p+e)*.5)-w; d=min(d,seg(l,p,e)-w*.70); nl=min(nl,max(0.,d)); if(i<7){o=over(o,mix(dp,md,.75),rstep(cq*.6,-.006,d));o=over(o,hi,rstep(w*.75,w*.2,length(l-(p+e)*.5))*.75);}
    else{o=over(o,hi,rstep(cq*.6,-.006,length(l-p)-.034));vec2 v=e-p;o=over(o,vec3(1),ln(seg(l,p,p+v*.9+vec2(v.y,-v.x)*side*.35),.007));} p=e;}
  for(float s=-1.;s<=1.;s+=2.){                                          // arms and pincers
    float wv=.03*sin(T*hr(1.9)+s*1.3), op=.30+.16*sin(T*hr(2.3)+s)+.30*st; vec2 L=vec2(l.x,l.y*s),a=vec2(.120,.055),e=vec2(.185+wv,.185),h=vec2(.300+wv*1.6,.165-.03*st);
    float d=min(seg(L,a,e),seg(L,e,h)); nl=min(nl,d); o=over(o,mix(md,hi,.25),ln(d,.020)); o=over(o,hi,ln(length(L-e),.020));
    vec2 k=rot(.42)*(L-h); float pm=length((k-vec2(.040,0.))/vec2(.074,.054)); o=over(o,mix(md,hi,.15+.5*sqrt(max(0.,1.-pm*pm))),rstep(1.1,.85,pm));
    for(float j=-1.;j<=1.;j+=2.){vec2 g0=vec2(.080,j*.030),g1=g0+vec2(cos(op),j*sin(op))*.062,g2=g1+vec2(cos(op*.4),-j*sin(op*.4+.18))*.078;float c=min(seg(k,g0,g1),seg(k,g1,g2));nl=min(nl,c);o=over(o,mix(md,hi,.45),ln(c,mix(.024,.006,smoothstep(.09,.21,k.x))));}
  }
  float bx=clamp((l.x+.24)/.375,0.,1.), bw=mix(.044,.082,smoothstep(0.,.75,bx))*(1.-.35*smoothstep(.86,1.,bx)), in_=step(l.x,.135)*step(-.24,l.x)*rstep(bw+cq*.5,bw-cq*.3,abs(l.y)); // plated back
  float u=l.y/bw, pl=fract((l.x+.03*u*u)*19.), sh=sqrt(max(0.,1.-u*u)); o=over(o,mix(dp,mix(md,hi,.65*sh),smoothstep(.02,.45,pl)*(.35+.65*sh)),in_); o=over(o,hi,in_*rstep(.20,.06,abs(u))*step(.35,pl)*.85);
  vec2 h=vec2(l.x-.165,abs(l.y)); float jw=.006*sin(T*hr(3.1))+.012*st, hw=mix(.078,.040,smoothstep(-.03,.075,h.x)), hd=length(vec2(max(0.,abs(h.x-.008)-.030),max(0.,h.y-hw+.034)))-.034, hc=sqrt(clamp(1.-sqr(h.y/hw),0.,1.)); // the head: a plate like those on the back, narrowing to the front
  float ja=min(seg(h,vec2(.055,.020),vec2(.100,.028+jw))-.013,seg(h,vec2(.100,.028+jw),vec2(.128,.012+jw))-.007); nl=min(nl,max(0.,min(hd,ja))); o=over(o,mix(md,hi,.55),rstep(cq*.6,-cq*.3,ja)); // two small jaws
  o=over(o,dp*.6,rstep(.008+cq*.8,.004,hd)*rstep(-.005,-.030,h.x)); o=over(o,mix(md,hi,.15+.75*hc),rstep(cq*.5,-cq*.4,hd)); // set off from the back by a dark line
  o=over(o,dp*.15,rstep(.011+cq*.42,.006+cq*.1,length(h-vec2(.022,.021)))); // eyes
  o.rgb+=dp*(exp(-nl*13.)*.30)*(1.-o.a); cq*=Z; return o;
}
vec4 drawCompanion(vec2 q){
  if(COMP==1)return drawDragon(q);
  if(COMP==2)return drawSpider(q);
  if(COMP==4)return drawScorpion(q);
  vec3 c=vec3(0), a=K(vec3(.35,.90,.30),uA), b=K(vec3(1.,.95,.55),uB);   // fireflies
  for(int i=0;i<16;i++){vec4 f=uSpine[i];if(f.w<=0.)continue;float d=length(q-f.xy);c+=mix(a,b,rstep(f.w*1.8,0.,d))*(rstep(f.w+cq*.4,0.,d)*1.15+exp(-d/f.w*2.2)*.42)*f.z;}
  return vec4(c,0.);
}

void main(){
  float vs=uViewScale>0.?uViewScale:1.;
  vec2 p=(gl_FragCoord.xy/uRes*uPx-uPx*.5)/uS*vs+uViewOff; p.y+=uPosY; // where the eye sits on screen
  vec3 add=vec3(0);
  bool scene=!EYE&&(BG>1||COMP>0);               // a scene answers a click in its own way
  for(int i=0;i<4;i++){ vec4 s=uShock[i]; if(s.w<.5||s.z>1.15||scene)continue;
    vec2 d=p-s.xy; float l=length(d), k=(l-s.z*2.3)*19., f=max(0.,1.-s.z/1.15), g=exp(-k*k)*f;
    add+=mix(uA,uB,g)*g*.85; p-=d/max(l,.001)*g*.09*sign(k+.001);
  }
  float rad=length(p);
  p=rot(uStorm*2.6*exp(-rad*1.7)*sin(uT*5.))*p;

  vec3 c=vec3(0);
  float x=p.x, in_=step(abs(x),1.), line=-.10*(1.-min(1.,x*x))+x*.045;
  float U=mix(line,upLid(x),uOpen), L=mix(line,loLid(x),min(1.,uOpen*.75+.25*step(.02,uOpen)));
  float cw=max(uCell*vs,.0075); cq=uCell*vs/uWorld.x; E2=uWorld.yz;
#if LINK
  cq*=uLink.z; vec4 cr=COMP>0?drawCompanion(toW(p)*uLink.z+uLink.xy):vec4(0); cq/=uLink.z; nearC/=uLink.z; // drawn where it is on whichever display has it
#else
  vec4 cr=COMP>0?drawCompanion(toW(p)):vec4(0);
#endif

  vec2 pw=p; float wakeRim=0.;
  if(CFX==4&&BG!=4){                                  // the falls open around the cursor by themselves
    vec2 md=pw-uMouse; float ml=length(md);
    float push=exp(-ml*ml*4.2)*.26*uLight;
    if(ml>.001)pw-=md/ml*push;
    wakeRim=exp(-sqr((ml-.24)*10.))*uLight;
    for(int i=0;i<8;i++){ vec4 tr=uTrail[i]; if(tr.w<.05)continue;
      float f=max(0.,1.-tr.z/.65); vec2 td=pw-tr.xy; float tl=length(td);
      if(tl>.001){ pw-=td/tl*exp(-tl*tl*7.5)*.11*f*tr.w; wakeRim=max(wakeRim,exp(-sqr((tl-.18)*11.))*f*.55); }
    }
  }
  if(CFX==2){
    vec2 md=pw-uMouse; float ml=length(md);
    float pull=exp(-ml*ml*3.8)*.16*uLight;
    if(ml>.001)pw=uMouse+rot(pull*2.8)*md*(1.-pull*.45);
  }

  // eyeball
  if(EYE && in_>.5 && p.y<U && p.y>L){
    float R=1.14; vec3 n=vec3(p,sqrt(max(0.,R*R-dot(p,p))))/R;
    vec3 q=n; q.yz=rot(uGaze.y)*q.yz; q.xz=rot(uGaze.x)*q.xz;
    float ir=.36; vec2 u=q.xy/ir; float r=length(u);
    float shade=(.45+.55*max(0.,dot(n,normalize(mix(vec3(-.35,.45,.9),vec3((uMouse-p)*1.3,.62),uLight*.85)))));
    c=vec3(0);
    vec3 V=vec3(0,0,1), Ld=normalize(mix(vec3(-.42,.52,.74),vec3((uMouse-p)*1.1,.70),uLight*.75)), Ll=Ld;
    V.yz=rot(uGaze.y)*V.yz; V.xz=rot(uGaze.x)*V.xz; Ll.yz=rot(uGaze.y)*Ll.yz; Ll.xz=rot(uGaze.x)*Ll.xz;
    bool inIris=q.z>0.&&r<1.10;
    if(!inIris||r>.985){
      // white of the eye with fine vessels toward the corners
      float v1=abs(n3(q*vec3(7.,17.,7.)+n3(q*9.)*2.2)-.5), v2=abs(n3(q*vec3(13.,29.,9.)+7.)-.5);
      float ves=(rstep(.060,.015,v1)*.85+rstep(.05,.0,v2)*.4)*smoothstep(.22,.8,abs(x));
      float rr=length(p-vec2(sin(uGaze.x),sin(uGaze.y))*.9);
      vec3 sc=uW*shade*mix(.30,.60,rstep(1.25,.35,rr))*(.80+.40*n3(q*vec3(5.,11.,5.)+30.));
      sc=mix(sc,uA*.62,ves);
      sc=mix(sc,uA*.5+uW*.12,smoothstep(.86,1.,abs(x))*.7);
      c=sc;
    }
    if(inIris){
      vec3 N=normalize(vec3(q.xy*(1.+1.15*rstep(1.1,.5,r)),q.z));                          // the cornea bulges
      vec3 T=refract(-V,N,1./1.34); vec2 v=(q.xy+T.xy*(.085*rstep(1.04,.80,r)/max(.2,-T.z)))/ir*1.02;
      float rr2=length(v), a=at2(v.y,v.x); vec2 par=uGaze*vec2(-1.,-1.)*.9; vec3 i;
      if(uForm==0)i=fIris(v,rr2,a); else if(uForm==1)i=fDial(v,rr2,a); else if(uForm==2)i=fChip(v,rr2,a);
      else if(uForm==3)i=fGalaxy(v,rr2,a,par); else i=fHole(v,rr2,a,par);
      float lit=dot(v/max(rr2,1e-4),Ll.xy/max(length(Ll.xy),1e-4));
      float gather=smoothstep(.1,1.,-lit)*smoothstep(.35,.85,rr2)*length(Ll.xy);                // caustic opposite the light
      float shadow=smoothstep(.0,1.,lit)*smoothstep(.55,1.0,rr2);                               // rim shadow on the near side
      i*=(.74+.40*shade)*(1.+(uForm==0?.75:.35)*gather)*(1.-.55*shadow*(uForm==0?1.:.5));
      c=mix(i,c,smoothstep(.985,1.055,r)); c*=1.-.92*exp(-sqr((r-1.02)*20.));
      vec2 h=rot(.10)*(u-Ll.xy*.74), bx=abs(h)-vec2(.085,.120);                                 // softbox highlight
      float sb=rstep(.045,-.030,length(max(bx,0.))+min(max(bx.x,bx.y),0.));
      c*=1.-.35*rstep(.16,.0,max(bx.x,bx.y))*(uForm==0?1.:.0);                             // darker surround makes it read as wet
      sb+=.30*rstep(.10,.02,length(u+Ll.xy*.66));
      float fres=pow(1.-clamp(dot(N,V),0.,1.),3.);
      c=mix(c,vec3(1.05),min(1.,sb)*(uForm==0?.96:.50)*rstep(1.08,.98,r)); c+=uW*fres*.22*rstep(1.1,.9,r);
    }
    float du=U-p.y, dl=p.y-L;
    { vec3 ws=reflect(vec3(0,0,-1),n); float gloss=pow(max(0.,dot(ws,Ld)),46.); c+=uW*gloss*.34*step(1.05,r); }  // moist sheen
    c*=.14+.86*smoothstep(-.01,.24,du)*(.90+.10*smoothstep(.2,.5,du)); c*=.50+.50*smoothstep(0.,.07,dl);
    c+=uB*.30*rstep(.022,.0,dl)*in_;           // wet lower rim
  } else {
    if(EYE){
    float du=p.y-U, dl=L-p.y;
    if(in_>.5&&du>0.){
      float k=1.-x*x;
      c+=uA*.62*rstep(cw*1.6,0.,du);             // lash line
      float cr=.115*sqrt(k)+.02; c+=uA*.30*exp(-sqr((du-cr)*30.))*k; // crease
      float fold=smoothstep(.0,cr,du)*rstep(cr*1.9+.12,cr,du), sk=.55+.6*n3(vec3(p*vec2(9.,16.),1.))+.25*n3(vec3(p*31.,2.));
      c+=mix(uA,uW,.18)*(.085*rstep(.34,.0,du)+.075*fold)*k*sk*(.8+.5*rstep(.5,-.8,x));
    }
    // lashes: single curved strands, longer toward the outer corner
    if(uLash>0.&&du>0.&&du<.34){
      float lx=x-du*(x*1.05+.10)-du*du*x*.9, id0=floor(lx*15.);
      for(float k=-1.;k<=1.;k++){
        float id=id0+k, xc=(id+.5+.5*(h1(id+3.)-.5))/15.;
        if(abs(xc)>.93)continue;
        float ll=(.10+.11*smoothstep(-1.,.6,xc))*(.65+.6*h1(id+40.))*smoothstep(.0,.25,1.-abs(xc))*(.75+.25*uOpen);
        float w=max(cw*.52,.016*(1.-du/ll));
        c+=mix(uA,uB,.2)*(.95-.55*du/ll)*rstep(w,w*.45,abs(lx-xc))*step(du,ll);
      }
    }
    if(uLash>0.&&dl>0.&&dl<.12){
      float lx=x-dl*(x*.9+.05), id0=floor(lx*19.);
      for(float k=-1.;k<=1.;k++){
        float id=id0+k, xc=(id+.5+.6*(h1(id+63.)-.5))/19.; if(abs(xc)>.86||abs(xc)<.0)continue;
        float ll=(.030+.045*smoothstep(-.6,.7,xc))*(.6+.7*h1(id+80.))*(.5+.5*uOpen), w=max(cw*.45,.010*(1.-dl/ll));
        c+=uA*.42*(1.-dl/ll)*rstep(w,w*.4,abs(lx-xc))*step(dl,ll);
      }
    }
    if(in_>.5&&dl>0.) c+=uA*(.34*rstep(cw*1.4,0.,dl)+.14*exp(-sqr((dl-.075)*26.))*(1.-x*x));
    // star dust shed from the lower lid
    if(uDust>0.&&abs(p.x)<.86+cw*1.1&&p.y<.15+max(0.,uLift)*.45)
    for(int i=0;i<14;i++){
      float f=float(i); if(f>=uDust*14.)break;
      float per=floor(360.+468.*h1(f+1.)), cyc=uT*per/3600.+h1(f+20.), n=float(int(cyc)%int(per)), ph=fract(cyc); // a whole number of falls an hour, so nothing jumps when the clock goes back one
      float x0=(h1(f*3.1+n*7.7)-.5)*1.62, y0=mix(-.10*(1.-x0*x0)+x0*.045,loLid(x0),uOpen);
      float hd=y0-ph*ph*1.15, wob=.018*sin(p.y*13.+f*4.);
      float up=p.y-hd, tl=.10+.34*ph;
      float in2=rstep(cw*1.05,cw*.35,abs(p.x-x0-wob))*step(p.y,y0);
      float br=step(.35,h2(floor(vec2(f+n,p.y/uCell*.6))+floor(uT*4.)));
      c+=in2*(1.-ph*.8)*(uB*1.2*rstep(cw*2.2,0.,abs(up))+uA*.75*br*step(0.,up)*exp(-max(0.,up)/tl*2.6));
    }
    }
    // living background
    if(uNoise>0.){
      float ef=EYE?smoothstep(.62,1.40,length(p*vec2(.80,1.18))):1.; // it keeps clear of the eye
      vec2 g=floor((gl_FragCoord.xy+(pw-p)*uS/vs*uRes/uPx)/uSub); // which character, once the cursor has bent the space
      float bgK=clamp(uNoise*2.1,0.,1.35);
      if(BG==0){
        float cx=h1(g.x*.37+2.);
        float fl=fract(g.y/60.*(.6+cx)+uT*floor(108.+324.*cx)/3600.+cx*13.);
        c+=uA*uNoise*step(.60,h1(g.x*1.3))*pow(1.-fl,9.)*.36*(.5+.5*h2(g+floor(uT*5.)))*(EYE?smoothstep(.5,1.5,length(p*vec2(.8,1.25))):1.);
      }else if(BG==1) c+=codeBg(toW(pw),toW(uMouse),g)*bgK*ef;
      else{
        vec2 q=toW(pw), m=toW(uMouse), gc=floor(gl_FragCoord.xy/uSub); vec3 w;
        if(BG==2)w=drawWeb(q,m); else if(BG==3)w=drawSea(q,m,gc); else if(BG==4)w=drawFalls(q,m,gc); else if(BG==5)w=drawGalaxy(q); else if(BG==6)w=drawMeadow(q,m,gc); else w=drawDesert(q,m,gc);
        c+=max(w,0.)*min(bgK,1.)*ef;
      }
    }
  }
  c=mix(c,cr.rgb,cr.a)+cr.rgb*(1.-cr.a);                          // the companion walks in front
  // cursor effects
  if(CFX==0&&uLight>0.){ // characters surface around the cursor
    vec2 g=floor(gl_FragCoord.xy/uSub); float d=length(p-uMouse), k=exp(-d*d*9.);
    c+=uLight*k*(uA*.16*(.35+.65*h2(g+floor(uT*3.)))+c*.45);
  }else if(CFX==1){ // lightning strikes on click + subtle micro-arc
    float d=length(p-uMouse); vec2 q=toW(p); bool sea=BG==3&&!EYE;
    if(uLight>0.)c+=uLight*exp(-d*d*10.)*(uA*.10+c*.28);
    if(uLight>.15&&!sea){
      float tk=floor(uT*14.); vec2 ea=vec2(cos(tk*2.3),sin(tk*1.7))*.18;
      vec2 e=ea*1.8/uWorld.x; float L=length(e); c+=mix(uA,uB,.85)*chan(q,toW(uMouse+ea),-e/L,L,mod(tk,97.),.0061,1.)*uLight*.65;
    }
    for(int i=0;i<4;i++){ vec4 s=uShock[i]; if(s.w<.5||s.z>.75)continue;
      float sd=length(s.xy), k=mod(floor((uT-s.z)*8.)+floor(s.x*40.),97.); // each click has a path of its own, and keeps it
      vec2 b=toW(s.xy), a=!EYE?vec2(b.x+(h1(k)-.5)*.5,E2.y*.95):toW(sd>.25?s.xy/sd*.68*vec2(1.,.7):vec2(0.)); if(sea)b.y=min(b.y,-.34*E2.y); // from the sky down to the water, or from the eye
      c+=mix(uA,vec3(1),.72)*bolt(q,a,b,k,.009,s.z<.05?s.z*20.:1.)*min(1.,strike(s.z))*rstep(.75,.45,s.z)*1.4;
    }
  }else if(CFX==2){ // gravity halo + 4-point star flare on click
    if(uLight>0.){
      float d=length(p-uMouse), ring=exp(-sqr((d-.20)*13.))*uLight;
      c+=mix(uA,uB,.45)*ring*.42+uA*exp(-d*d*6.)*uLight*.14;
    }
    for(int i=0;i<4;i++){ vec4 s=uShock[i]; if(s.w<.5||s.z>.85)continue;
      float f=max(0.,1.-s.z/.85); vec2 q=abs(p-s.xy);
      float sp=rstep(.018+s.z*.04,0.,q.x)*rstep(.48*f+.10,0.,q.y)+rstep(.018+s.z*.04,0.,q.y)*rstep(.48*f+.10,0.,q.x);
      float dia=rstep(.16*(.4+s.z),0.,q.x+q.y);
      c+=mix(uA,uB,.85)*(sp*.75+dia*1.15)*f;
    }
  }else if(CFX==3){ // wind breeze + dandelion seeds/embers
    if(uLight>0.&&EYE){ float d=length(p-uMouse); c+=uA*exp(-d*d*7.)*uLight*.16; }
    for(int i=0;i<24;i++){ vec4 pt=uPart[i]; if(pt.z<=0.||pt.w>=.5)continue;
      if(!EYE){c+=K(vec3(.80,.92,1.),mix(uA,uB,.7))*tuft(toW(p)-toW(pt.xy),.040)*pt.z*.8;continue;}
      float d=length(p-pt.xy);
      float puff=rstep(.045,0.,d)*(.5+.5*sin(float(i)*3.1+uT*hr(7.)));
      float ray=rstep(.012,0.,min(abs(p.x-pt.x),abs(p.y-pt.y)))*rstep(.065,0.,d);
      c+=mix(uA,uB,.7)*(puff+ray*.65)*pt.z;
    }
  }else if(CFX==4&&BG!=4){ // parting fluid slipstream rim + wake droplets
    c+=mix(uA,uB,.65)*wakeRim*.55;
    for(int i=0;i<8;i++){ vec4 tr=uTrail[i]; if(tr.w<.05)continue;
      float f=max(0.,1.-tr.z/.65);
      c+=uB*rstep(.038,0.,length(p-tr.xy))*f*tr.w*.45;
    }
  }
  if(COMP==1){                                              // dragon sparks
    vec2 q=toW(p);
    for(int i=0;i<24;i++){ vec4 pt=uPart[i]; if(pt.z<=0.||pt.w<.5)continue;
      c+=K(mix(vec3(1.,.30,.06),vec3(1.,.86,.40),pt.z),mix(uA,uB,pt.z))*rstep(.030+.022*pt.z,0.,length(q-toW(pt.xy)))*pt.z*1.35;
    }
  }else if(COMP==4){
    for(int i=0;i<4;i++){ vec4 s=uShock[i]; if(s.w<.5)continue;
      c+=K(vec3(.42,.56,1.),mix(uA,uB,.5))*dendrite(toW(p)-toW(s.xy),s.z,h1(float(i)+floor(s.x*40.)))*1.15;
    }
  }
  o=vec4(clamp(c+add,0.,1.),1);
}
