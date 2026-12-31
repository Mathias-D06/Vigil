#version 300 es
precision highp float;
precision highp int;
// PASS 2: one pixel per character cell. Decides which character goes there and what colour it is.
layout(location=0) out vec4 o;      // rgb colour, a = character number / 255
uniform sampler2D uTex, uInk, uPrev;
uniform vec2 uGrid, uSub, uCellPx;
uniform float uN, uT, uStorm, uShape, uKeep;
uniform int uOrder;                 // 0 by brightness, 1 random, 2 in reading order, 3 braille
uniform float uCon, uBri, uShadow, uCover, uFlick;
float h2(vec2 p){p=fract(p*vec2(123.34,456.21));p+=dot(p,p+45.32);return fract(p.x*p.y);}
float lum(vec3 c){return max(c.r,max(c.g,c.b));}
vec3 tone(vec3 c){
  float l=lum(c), t=clamp((l-.42)*uCon+.42+uBri*smoothstep(0.,.12,l),0.,1.4);
  t*=smoothstep(uShadow-.02,uShadow+.10,l+.02*step(uShadow,.001));
  return c*(t/max(l,.002));
}
vec3 S(vec2 c){return tone(textureLod(uTex,c/uGrid,0.).rgb);}
float bayer(vec2 p){
  ivec2 q=ivec2(p)&3; int m[16]=int[16](0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5);
  return (float(m[q.y*4+q.x])+.5)/16.;
}
void main(){
  vec2 cell=floor(gl_FragCoord.xy), s=cell; float tk=floor(uT*11.);
  if(uStorm>.01){                                   // horizontal tears
    float b=h2(vec2(floor(cell.y/3.),tk)), b2=h2(vec2(cell.y,tk+3.));
    s.x+=floor(((b>.62?(b-.8)*90.:0.)+(b2>.85?(b2-.92)*160.:0.))*uStorm);
  }
  o=vec4(0); if(h2(cell*1.7+5.)>uCover)return;
  if(uOrder==3){                                    // braille: eight dithered dots, stored as bits
    vec3 sum=vec3(0); float wt=0.; int bits=0;
    for(int i=0;i<8;i++){
      vec2 q=vec2(float(i&1),float(i>>1)), g=cell*vec2(2,4)+q;
      vec3 c=S(s+(q+.5)/vec2(2,4)); float l=lum(c), th=bayer(g)*.86+.05+(h2(g+floor(uT*6.))-.5)*uFlick*.35;
      if(pow(l,.85)>th){bits|=1<<i;sum+=c*(.2+l);wt+=.2+l;}
    }
    if(bits==0)return; vec3 c=sum/wt; float l=lum(c);
    o=vec4(c/max(l,.001)*mix(.50,1.12,min(l,1.)),float(bits)/255.); return;
  }
  vec3 k[6]; vec3 c=vec3(0); float v[6], mx=0.;     // six regions: two across, three down
  for(int i=0;i<6;i++){k[i]=S(s+vec2(.25+.5*float(i&1),(float(i>>1)+.5)/3.));c+=k[i]/6.;}
  float ab=floor(uStorm*3.5+.5);
  if(ab>0.){c.r=S(s+.5-vec2(ab,0)).r;c.b=S(s+.5+vec2(ab,0)).b;}
  float l=lum(c); if(l<.022)return;
  float idx, body;
  if(uOrder==0&&uShape>.5&&uStorm<.05){             // pick the character whose ink best fits the picture here
    for(int i=0;i<6;i++){v[i]=lum(k[i]);mx=max(mx,v[i]);}
    for(int i=0;i<6;i++)v[i]=pow(v[i]/max(mx,.001),1.7)*pow(min(mx,1.),.80);
    float lo=min(min(min(v[0],v[1]),min(v[2],v[3])),min(v[4],v[5])), hi=max(max(max(v[0],v[1]),max(v[2],v[3])),max(v[4],v[5]));
    float flat_=1.-smoothstep(.05,.30,hi-lo), tick=h2(cell+31.)<uFlick*.5?floor(uT*(1.+3.*h2(cell+7.))+h2(cell)*20.):0.;
    float best=1e9, prev=floor(texelFetch(uPrev,ivec2(cell),0).a*255.+.5), dp=1e9; idx=1.;
    for(int n=1;n<int(uN);n++){
      vec4 a=texelFetch(uInk,ivec2(0,n),0), b=texelFetch(uInk,ivec2(1,n),0);
      vec4 p=vec4(v[0],v[1],v[2],v[3])-a; vec2 q=vec2(v[4],v[5])-b.xy;
      float d=dot(p,p)+dot(q,q);
      if(flat_>.001){
        d+=flat_*b.z*.17*(.35+hi);                       // thin upright characters would line up into stripes
        d+=flat_*(.022+.050*hi)*h2(cell*.731+vec2(float(n)*1.37,float(n)*.61+tick*3.7)); // even areas get a varied texture, not stripes
      }
      if(float(n)==prev)dp=d; if(d<best){best=d;idx=float(n);}
    }
    if(dp<best*1.25+.006*uKeep)idx=prev;            // hold on to a character that still fits, so nothing jitters
    body=mix(.42,1.12,smoothstep(0.,.80,l));
  }else if(uOrder==0){
    idx=clamp(floor((pow(min(l,1.),.82)+(h2(cell+9.)-.5)*.07*step(.12,l))*(uN-1.)+.35),1.,uN-1.);
    body=mix(.36,1.10,smoothstep(0.,.85,l));
  }else{
    float ro=uGrid.y-1.-cell.y;                     // whole numbers below: on some cards mod(6.,6.) is 6
    idx=uOrder==1?1.+floor(h2(cell+floor(uT*.35+h2(cell)*9.))*(uN-1.)):float(1+(int(cell.x)+int(ro)*7)%max(1,int(uN)-1));
    body=mix(.06,1.18,pow(min(l,1.),.9));
  }
  float fl=h2(cell+31.);                            // shimmer
  if(l>.08&&uOrder<2&&!(uOrder==0&&uShape>.5)&&h2(cell+floor(uT*(3.+4.*fl)+fl*20.))<uFlick*.30)
    idx=uOrder==0?clamp(idx+floor(fl*5.)-2.,1.,uN-1.):1.+floor(h2(cell-floor(uT*8.))*(uN-1.));
  if(uStorm>.05&&h2(cell+tk)<uStorm*.4) idx=1.+floor(h2(cell-tk)*(uN-1.));
  o=vec4(c/max(l,.001)*body,idx/255.);
}
