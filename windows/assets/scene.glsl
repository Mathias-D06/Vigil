#version 300 es
precision highp float;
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

const float PI=3.14159265, TAU=6.2831853;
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

// ---- Living Worlds helpers (original designs)
float bolt(vec2 p,vec2 a,vec2 b,float seed,float w){
  vec2 d=b-a; float len=length(d); if(len<.01)return 0.;
  vec2 t=d/len, n=vec2(-t.y,t.x), q0=a; float m=9.;
  for(int i=1;i<=7;i++){
    float f=float(i)/7.;
    float j=i==7?0.:(h1(seed*13.7+float(i)*7.3)-.5)*.30*len*sin(f*PI);
    vec2 q1=mix(a,b,f)+n*j;
    m=min(m,seg(p,q0,q1)); q0=q1;
  }
  return rstep(w*3.2,0.,m)*.55+rstep(w,0.,m);
}
vec3 codeBg(vec2 p,vec2 g){
  float fade=smoothstep(.55,1.45,length(p*vec2(.78,1.18)));
  float col=floor(max(0.,g.x)/18.);
  float per=floor(220.+h1(col*3.7)*260.);
  float row=float((int(floor(g.y*.5+uT*per/3600.))+int(per))%int(per));
  float ln=h2(vec2(col,row));
  float ind=floor(h1(col*9.1+row*2.3)*4.)*3.;
  float lx=float(int(max(0.,g.x))%18);
  float len=4.+floor(h1(col*5.3+row*1.7)*11.);
  float on=step(ind,lx)*step(lx,ind+len)*step(.22,ln);
  float gap=step(.28,h2(vec2(floor(g.x),row*1.3+col*7.)));
  float tok=h2(vec2(floor(lx/3.),row+col*13.));
  float pv=fract(-row*.05+uT*floor(360.)/3600.+h1(col+5.)); pv=pv*pv; pv=pv*pv*pv;
  vec3 tc=mix(uA*.48,uB*.95,step(.78,tok)+pv*.65);
  float cur=step(abs(lx-(ind+len)),.9)*step(.5,fract(uT*1.6+col));
  return (tc*on*gap*.55+uB*cur*.40)*(.55+.45*h2(g+vec2(row*3.1,col*7.3)))*fade;
}
vec3 drawWeb(vec2 p,vec2 ms,float cw){
  vec2 wp=p-vec2(0,.02);
  vec2 md=wp-ms; float ml=length(md);
  wp-=md*exp(-ml*ml*4.2)*.10*sin(uT*hr(1.4)+ml*4.)*clamp(uLight+.25,0.,1.);
  float r=length(wp), a=at2(wp.y,wp.x);
  float mask=smoothstep(.82,1.22,length(p*vec2(.90,1.12)));
  float spokes=14., sa=a/TAU*spokes, sid=floor(sa+.5), af=abs(fract(sa+.5)-.5)/spokes*TAU*r;
  float spk=rstep(cw*1.25,cw*.25,af);
  float dro=.045*(1.-4.*sqr(fract(sa+.5)-.5));
  float rg=r-dro*(.35+.55*min(1.,r*.55));
  float ring=rstep(cw*1.20,cw*.25,abs(fract(rg*3.2)-.5)/3.2);
  float node=rstep(cw*1.7,cw*.3,length(vec2(af,(fract(rg*3.2)-.5)/3.2)));
  float shimmer=.65+.35*sin(uT*hr(.7)+sid*1.7+r*3.);
  float dew=step(.82,h2(vec2(sid,floor(rg*3.2))))*node*(.5+.5*sin(uT*hr(2.5)+sid*5.));
  return (uA*(spk*.58+ring*.46)*shimmer+uB*dew*.95)*mask;
}
vec3 drawWaves(vec2 p,vec2 ms,float cw){
  vec3 c=vec3(0);
  float sky=smoothstep(.12,.85,p.y);
  float mist=smoothstep(.42,.80,n3(vec3(p.x*1.6-uT*.08,p.y*3.2,1.7),ivec3(288,4096,4096)))*sky*.22*smoothstep(.75,1.45,length(p*vec2(.72,1.10)));
  c+=uA*mist;
  float ba=.25*sin(uT*hr(.42))+.10;
  vec2 bd=vec2(cos(ba),sin(ba)), q=vec2(abs(p.x),p.y-.04);
  float proj=dot(q,bd), perp=abs(q.x*bd.y-q.y*bd.x);
  float beam=rstep(.08+max(0.,proj)*.34,0.,perp)*step(0.,proj)*exp(-max(0.,proj)*.65);
  c+=mix(uA,uB,.35)*beam*.18*smoothstep(.75,1.45,length(p*vec2(.72,1.10)));
  for(int i=0;i<5;i++){
    float fi=float(i), depth=fi/4., base=-.38-fi*.16, freq=1.6+fi*.35;
    float spd=((i&1)==1?-1.:1.)*floor(360.+fi*115.)*TAU/3600.;
    float y=base+.065*sin(p.x*freq+uT*spd+fi*2.1)+.03*sin(p.x*freq*2.3-uT*hr(spd*1.4)+fi*4.3);
    float md=abs(p.x-ms.x);
    y-=.05*exp(-md*md*5.)*clamp(1.-abs(ms.y-y)*1.8,0.,1.)*uLight;
    float dy=p.y-y;
    float crest=rstep(cw*1.4,0.,abs(dy));
    float body=step(dy,0.)*exp(-max(0.,-dy)*(2.5+depth*1.2))*(.14+.12*depth);
    float fd=floor(spd*2520.+.5); // cells of foam an hour
    float foam=rstep(.022,0.,abs(dy))*step(.52,n3(vec3(p.x*5.+uT*fd/3600.,fi*3.,uT*.25),ivec3(abs(int(fd)),4096,900)));
    c+=uA*(crest*.38+body)+uB*foam*.52;
  }
  return c;
}
vec3 drawWaterfall(vec2 pw,vec2 p,vec2 ms,float cw){
  vec3 c=vec3(0);
  float side=smoothstep(.65,1.25,abs(pw.x)+max(0.,pw.y-.35)*.2);
  float strm=floor(pw.x*22.), sh=h1(strm*3.17+1.9);
  float spd=floor(420.+sh*560.)/3600.;
  float fy=fract(pw.y*.75+uT*spd+sh*7.);
  float dr=1.-fy; float drop=dr*dr*dr;
  float rd=floor(spd*9000.+.5); // cells of water an hour
  float ribbon=smoothstep(.25,.65,n3(vec3(pw.x*9.,pw.y*1.4+uT*rd/3600.,sh*4.),ivec3(4096,int(rd),4096)));
  float streak=rstep(.48,.10,abs(fract(pw.x*22.)-.5));
  float fall=(ribbon*.55+drop*.65)*streak*side;
  float md=length(p-ms), rim=exp(-sqr((md-.28)*9.))*uLight*side;
  c+=mix(uA*.65,uB*1.15,clamp(drop*.75+rim*.9,0.,1.))*(fall*.72+rim*.42);
  if(abs(p.x)>.62&&p.y>-.25){
    float vid=floor(p.x*9.), vh=h1(vid*5.7+3.3), vl=.55+.65*vh, top=1.35;
    float vxoff=p.x-(vid+.5)/9.+.045*sin(p.y*3.2+uT*hr(.9)+vh*6.)*rstep(top,top-.9,p.y);
    float vin=rstep(cw*1.4,0.,abs(vxoff))*step(top-vl,p.y)*step(p.y,top);
    float leaf=step(.55,fract(p.y*8.+vh*4.))*rstep(cw*3.8,0.,abs(vxoff))*step(top-vl,p.y)*step(p.y,top);
    c+=mix(uA*.9,uB*.85,leaf)*max(vin*.75,leaf*.48);
  }
  float mist=exp(-abs(p.y+1.05)*2.4)*(.45+.55*n3(vec3(pw.x*3.,uT*.4,2.1),ivec3(4096,1440,4096)));
  c+=mix(uA,uB,.4)*mist*.28;
  return c;
}
vec3 drawCompanion(vec2 p,float cw){
  vec3 c=vec3(0);
  if(uCompanion==1){
    float rid=0., aura=0.;
    for(int i=0;i<15;i++){
      vec2 a=uSpine[i].xy, b=uSpine[i+1].xy;
      float w=mix(uSpine[i].w,uSpine[i+1].w,.5);
      float d=seg(p,a,b);
      float body=rstep(w+cw*.9,w*.15,d);
      float sc=.62+.38*sin(float(i)*1.9-uT*hr(5.5));
      float core=rstep(w*.62+cw*.35,0.,d);
      c=max(c,mix(uA*.85,uB*1.25,core*sc)*body);
      aura+=exp(-max(0.,d-w)*7.5)*.08;
      vec2 dd=a-b; float dl=length(dd); vec2 t=dl>1e-4?dd/dl:vec2(1.,0.), n=vec2(-t.y,t.x);
      if(i==4||i==10){
        float sw=.12*sin(uT*hr(4.5)+float(i));
        for(float sd=-1.;sd<=1.;sd+=2.){
          vec2 knee=a+n*(sd*.14)-t*(.06+sw*sd), claw=knee+n*(sd*.10)-t*.09;
          float ld=min(seg(p,a,knee),seg(p,knee,claw));
          c=max(c,mix(uA,uB,.45)*rstep(cw*1.45,cw*.2,ld));
        }
      }
      vec2 mid=(a+b)*.5;
      rid=max(rid,rstep(cw*1.15,cw*.2,seg(p,mid,mid+n*(w*1.55+.025))));
    }
    vec2 hd=uSpine[0].xy; float ang=uSpine[0].z; vec2 fwd=vec2(cos(ang),sin(ang)), n=vec2(-fwd.y,fwd.x);
    c=max(c,mix(uA,uB,.9)*rstep(cw*2.6,cw*.4,seg(p,hd,hd+fwd*.13)));
    for(float sd=-1.;sd<=1.;sd+=2.){
      c=max(c,uB*rstep(cw*1.3,cw*.2,seg(p,hd+n*sd*.035,hd-fwd*.13+n*sd*.09)));
      vec2 w1=hd+fwd*.11+n*sd*.04, w2=w1+fwd*.10+n*sd*(.07+.03*sin(uT*hr(5.)+sd));
      c=max(c,mix(uA,uB,.65)*rstep(cw*.9,cw*.15,seg(p,w1,w2))*.85);
      c+=uB*1.2*rstep(cw*1.15,0.,length(p-(hd+fwd*.04+n*sd*.032)));
    }
    vec2 tl=uSpine[15].xy; float ta=uSpine[15].z; vec2 tf=-vec2(cos(ta),sin(ta));
    float flk=.75+.25*sin(uT*hr(16.)+p.x*14.);
    c+=uB*rstep(.065,0.,seg(p,tl,tl+tf*(.16+.06*flk)))*flk*1.15;
    vec2 gg=floor(gl_FragCoord.xy/uSub);
    c+=uA*min(.32,aura)*(.45+.55*h2(gg+floor(uT*5.)))+uB*rid*.72;
  }else if(uCompanion==2){
    vec2 bp=uSpine[0].xy, an=uSpine[1].xy; float ang=uSpine[0].z, wp=uSpine[0].w;
    vec2 fwd=vec2(cos(ang),sin(ang)), n=vec2(-fwd.y,fwd.x);
    c+=uW*.38*rstep(cw*.9,cw*.15,seg(p,an,bp-fwd*.09));
    for(int i=0;i<4;i++){
      float fi=float(i);
      for(float side=-1.;side<=1.;side+=2.){
        float ph=wp+fi*1.57+(side<0.?PI:0.);
        float stepF=sin(ph)*.065, lift=max(0.,cos(ph))*.028;
        vec2 root=bp+fwd*((1.5-fi)*.022)+n*(side*.045);
        vec2 knee=root+n*(side*.15)+fwd*((1.5-fi)*.065+stepF)+vec2(0,lift);
        vec2 foot=root+n*(side*.27)+fwd*((1.5-fi)*.115+stepF*1.3);
        c=max(c,mix(uA*.85,uB,.55)*rstep(cw*1.45,cw*.25,min(seg(p,root,knee),seg(p,knee,foot))));
        c+=uB*.35*rstep(cw*1.05,0.,length(p-knee));
      }
    }
    vec2 abd=bp-fwd*.105; float ab=length(p-abd)/.095, th=length(p-bp)/.058;
    float body=max(rstep(1.05,.62,ab),rstep(1.05,.62,th));
    float chev=rstep(.022,0.,abs(length(p-abd)-.048))*step(.5,sin(dot(p-abd,fwd)*48.));
    c=max(c,mix(uA*.95,uB*1.1,chev*.85+.15)*body);
    for(float side=-1.;side<=1.;side+=2.)
      c+=uB*1.2*rstep(cw*1.05,0.,length(p-(bp+fwd*.048+n*side*.018)));
    vec2 gg=floor(gl_FragCoord.xy/uSub);
    c+=uA*exp(-max(0.,length(p-bp)-.12)*6.5)*.22*(.5+.5*h2(gg+floor(uT*4.)));
  }else if(uCompanion==3){
    for(int i=0;i<16;i++){
      vec4 f=uSpine[i]; float d=length(p-f.xy), br=f.z, sz=max(.015,f.w);
      c+=mix(uA,uB,rstep(sz*1.8,0.,d))*(rstep(sz,0.,d)*1.15+exp(-max(0.,d)/sz*2.2)*.42)*br;
    }
  }
  return c;
}

void main(){
  float vs=uViewScale>0.?uViewScale:1.;
  vec2 p=(gl_FragCoord.xy/uRes*uPx-uPx*.5)/uS*vs+uViewOff; p.y+=uPosY; // where the eye sits on screen
  vec3 add=vec3(0);
  for(int i=0;i<4;i++){ vec4 s=uShock[i]; if(s.w<.5)continue;
    vec2 d=p-s.xy; float l=length(d), k=(l-s.z*2.3)*19., f=max(0.,1.-s.z/1.15), g=exp(-k*k)*f;
    add+=mix(uA,uB,g)*g*.85; p-=d/max(l,.001)*g*.09*sign(k+.001);
  }
  float rad=length(p);
  p=rot(uStorm*2.6*exp(-rad*1.7)*sin(uT*5.))*p;

  vec3 c=vec3(0);
  float x=p.x, in_=step(abs(x),1.), line=-.10*(1.-min(1.,x*x))+x*.045;
  float U=mix(line,upLid(x),uOpen), L=mix(line,loLid(x),min(1.,uOpen*.75+.25*step(.02,uOpen)));
  float cw=max(uCell*vs,.0075);

  vec2 pw=p; float wakeRim=0.;
  if(uCursorFx==4||uBgStyle==4){
    vec2 md=pw-uMouse; float ml=length(md);
    float push=exp(-ml*ml*4.2)*.26*(uBgStyle==4?max(.45,uLight):uLight);
    if(ml>.001)pw-=md/ml*push;
    wakeRim=exp(-sqr((ml-.24)*10.))*uLight;
    for(int i=0;i<8;i++){ vec4 tr=uTrail[i]; if(tr.w<.05)continue;
      float f=max(0.,1.-tr.z/.65); vec2 td=pw-tr.xy; float tl=length(td);
      if(tl>.001){ pw-=td/tl*exp(-tl*tl*7.5)*.11*f*tr.w; wakeRim=max(wakeRim,exp(-sqr((tl-.18)*11.))*f*.55); }
    }
  }
  if(uCursorFx==2){
    vec2 md=pw-uMouse; float ml=length(md);
    float pull=exp(-ml*ml*3.8)*.16*uLight;
    if(ml>.001)pw=uMouse+rot(pull*2.8)*md*(1.-pull*.45);
  }

  // eyeball
  if(in_>.5 && p.y<U && p.y>L){
    float R=1.14; vec3 n=vec3(p,sqrt(max(0.,R*R-dot(p,p))))/R;
    vec3 q=n; q.yz=rot(uGaze.y)*q.yz; q.xz=rot(uGaze.x)*q.xz;
    float ir=.36; vec2 u=q.xy/ir; float r=length(u);
    float shade=(.45+.55*max(0.,dot(n,normalize(mix(vec3(-.35,.45,.9),vec3((uMouse-p)*1.3,.62),uLight*.85)))));
    // white of the eye with fine vessels toward the corners
    float v1=abs(n3(q*vec3(7.,17.,7.)+n3(q*9.)*2.2)-.5), v2=abs(n3(q*vec3(13.,29.,9.)+7.)-.5);
    float ves=(rstep(.060,.015,v1)*.85+rstep(.05,.0,v2)*.4)*smoothstep(.22,.8,abs(x));
    float rr=length(p-vec2(sin(uGaze.x),sin(uGaze.y))*.9);
    vec3 sc=uW*shade*mix(.30,.60,rstep(1.25,.35,rr))*(.80+.40*n3(q*vec3(5.,11.,5.)+30.));
    sc=mix(sc,uA*.62,ves);
    sc=mix(sc,uA*.5+uW*.12,smoothstep(.86,1.,abs(x))*.7);
    c=sc;
    vec3 V=vec3(0,0,1), Ld=normalize(mix(vec3(-.42,.52,.74),vec3((uMouse-p)*1.1,.70),uLight*.75)), Ll=Ld;
    V.yz=rot(uGaze.y)*V.yz; V.xz=rot(uGaze.x)*V.xz; Ll.yz=rot(uGaze.y)*Ll.yz; Ll.xz=rot(uGaze.x)*Ll.xz;
    if(q.z>0.&&r<1.10){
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
    // living background
    if(uNoise>0.){
      vec2 g=floor((gl_FragCoord.xy+(pw-p)*uS/vs*uRes/uPx)/uSub); // which character, once the cursor has bent the space
      float bgK=clamp(uNoise*2.1,0.,1.35);
      if(uBgStyle==0){
        float cx=h1(g.x*.37+2.);
        float fl=fract(g.y/60.*(.6+cx)+uT*floor(108.+324.*cx)/3600.+cx*13.);
        c+=uA*uNoise*step(.60,h1(g.x*1.3))*pow(1.-fl,9.)*.36*(.5+.5*h2(g+floor(uT*5.)))*smoothstep(.5,1.5,length(p*vec2(.8,1.25)));
      }else if(uBgStyle==1) c+=codeBg(pw,g)*bgK;
      else if(uBgStyle==2) c+=drawWeb(pw,uMouse,cw)*bgK;
      else if(uBgStyle==3) c+=drawWaves(pw,uMouse,cw)*bgK;
      else if(uBgStyle==4) c+=drawWaterfall(pw,p,uMouse,cw)*bgK;
    }
  }
  // cursor effects
  if(uCursorFx==0&&uLight>0.){ // characters surface around the cursor
    vec2 g=floor(gl_FragCoord.xy/uSub); float d=length(p-uMouse), k=exp(-d*d*9.);
    c+=uLight*k*(uA*.16*(.35+.65*h2(g+floor(uT*3.)))+c*.45);
  }else if(uCursorFx==1){ // lightning strikes on click + subtle micro-arc
    float d=length(p-uMouse);
    if(uLight>0.)c+=uLight*exp(-d*d*10.)*(uA*.10+c*.28);
    if(uLight>.15){
      float tk=floor(uT*14.); vec2 ea=vec2(cos(tk*2.3),sin(tk*1.7))*.18;
      c+=mix(uA,uB,.85)*bolt(p,uMouse+ea,uMouse-ea*.8,tk,.010)*uLight*.65;
    }
    for(int i=0;i<4;i++){ vec4 s=uShock[i]; if(s.w<.5||s.z>.45)continue;
      float f=max(0.,1.-s.z/.45); float sd=length(s.xy);
      vec2 anc=sd>.25?s.xy/sd*.68*vec2(1.,.7):vec2(0.,0.);
      float tk=floor(uT*18.)+float(i)*17.;
      c+=mix(uA,uB,f)*bolt(p,anc,s.xy,tk,.014)*f*1.45;
      c+=uB*bolt(p,mix(anc,s.xy,.5),s.xy+vec2(sin(tk)*.25,cos(tk*1.3)*.22),tk+31.,.009)*f*.9;
    }
  }else if(uCursorFx==2){ // gravity halo + 4-point star flare on click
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
  }else if(uCursorFx==3){ // wind breeze + dandelion seeds/embers
    if(uLight>0.){ float d=length(p-uMouse); c+=uA*exp(-d*d*7.)*uLight*.16; }
    for(int i=0;i<24;i++){ vec4 pt=uPart[i]; if(pt.z<=0.||pt.w>=.5)continue;
      float d=length(p-pt.xy);
      float puff=rstep(.045,0.,d)*(.5+.5*sin(float(i)*3.1+uT*hr(7.)));
      float ray=rstep(.012,0.,min(abs(p.x-pt.x),abs(p.y-pt.y)))*rstep(.065,0.,d);
      c+=mix(uA,uB,.7)*(puff+ray*.65)*pt.z;
    }
  }else if(uCursorFx==4){ // parting fluid slipstream rim + wake droplets
    c+=mix(uA,uB,.65)*wakeRim*.55;
    for(int i=0;i<8;i++){ vec4 tr=uTrail[i]; if(tr.w<.05)continue;
      float f=max(0.,1.-tr.z/.65);
      c+=uB*rstep(.038,0.,length(p-tr.xy))*f*tr.w*.45;
    }
  }
  // companion + dragon fire sparks
  if(uCompanion>0)c+=drawCompanion(p,cw);
  if(uCompanion==1){
    for(int i=0;i<24;i++){ vec4 pt=uPart[i]; if(pt.z<=0.||pt.w<.5)continue;
      float d=length(p-pt.xy);
      c+=mix(uA,uB,pt.z)*rstep(.055,0.,d)*pt.z*1.35;
    }
  }
  o=vec4(clamp(c+add,0.,1.),1);
}
