#version 300 es
precision highp float;
out vec4 o;
uniform sampler2D uTex, uAtlas;
uniform vec2 uPx, uGrid, uCellPx, uOff, uSub;
uniform float uN, uT, uStorm, uGlow;
uniform int uOrder;   // 0 by brightness, 1 random, 2 in reading order, 3 braille
uniform int uFinish;  // 0 none, 1 CRT, 2 fringe, 3 fluted, 4 thermal, 5 oil film, 6 blueprint
uniform float uLod, uFx; // mip level that holds one cell, glow on or off
uniform float uAmt, uEdge, uCon, uBri, uShadow, uCover, uBack, uFlick;
float h2(vec2 p){p=fract(p*vec2(123.34,456.21));p+=dot(p,p+45.32);return fract(p.x*p.y);}
float lum(vec3 c){return max(c.r,max(c.g,c.b));}
vec3 tone(vec3 c){ // brightness, contrast, hidden shadows
  float l=lum(c), t=clamp((l-.42)*uCon+.42+uBri*smoothstep(0.,.12,l),0.,1.);
  t*=smoothstep(uShadow-.02,uShadow+.10,l+.02*step(uShadow,.001));
  return c*(t/max(l,.002));
}
vec3 T(vec2 c){return tone(textureLod(uTex,(c+.5)/uGrid,uLod).rgb);}
float bayer(vec2 p){ // 4 x 4 ordered dither
  ivec2 q=ivec2(mod(p,4.)); int m[16]=int[16](0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5);
  return (float(m[q.y*4+q.x])+.5)/16.;
}
vec3 glyph(vec2 f){   // colour of one screen pixel, drawn as part of a character
  vec2 cell=floor(f/uCellPx), in_=f-cell*uCellPx, s=cell; float tk=floor(uT*11.);
  if(uStorm>.01){                                   // horizontal tears
    float b=h2(vec2(floor(cell.y/3.),tk)), b2=h2(vec2(cell.y,tk+3.));
    s.x+=floor(((b>.62?(b-.8)*90.:0.)+(b2>.85?(b2-.92)*160.:0.))*uStorm);
  }
  if(h2(cell*1.7+5.)>uCover)return vec3(0);
  if(uOrder==3){                                    // braille: eight dithered dots per cell
    vec2 k=in_/uCellPx*vec2(2,4), q=floor(k), g=cell*vec2(2,4)+q;
    vec3 c=tone(texelFetch(uTex,ivec2(clamp(s*vec2(2,4)+q,vec2(0),uGrid*uSub-1.)),0).rgb); float l=lum(c);
    float th=bayer(g)*.86+.05+(h2(g+floor(uT*6.))-.5)*uFlick*.35;
    vec2 d=(k-q-.5)*vec2(uCellPx.x*.5,uCellPx.y*.25); float R=min(uCellPx.x*.5,uCellPx.y*.25)*.46;
    return c/max(l,.001)*mix(.45,1.1,l)*step(th,pow(l,.85))*smoothstep(R+.6,R-.6,length(d));
  }
  vec3 c=T(s); float ab=floor(uStorm*3.5+.5);
  if(ab>0.){c.r=T(s-vec2(ab,0)).r;c.b=T(s+vec2(ab,0)).b;}
  float l=lum(c), idx, body;
  if(uOrder==0){
    idx=min(uN-1.,floor((pow(l,.82)+(h2(cell+9.)-.5)*.09*step(.12,l))*(uN-1.)+.35));
    if(uEdge>.5){                                   // outlines use / \ | -
      float gx=lum(T(s+vec2(1,0)))-lum(T(s-vec2(1,0))), gy=(lum(T(s+vec2(0,1)))-lum(T(s-vec2(0,1))))*uCellPx.x/uCellPx.y;
      if(length(vec2(gx,gy))>.30&&l>.10&&l<.62)
        idx=uN+mod(floor(mod(atan(gx,-gy)+3.14159,3.14159)/3.14159*4.+.5),4.);
    }
    body=mix(.34,1.08,smoothstep(0.,.85,l));
  }else{
    float ro=uGrid.y-1.-cell.y;
    idx=uOrder==1?1.+floor(h2(cell+floor(uT*.35+h2(cell)*9.))*(uN-1.)):1.+mod(cell.x+ro*7.,uN-1.);
    body=mix(.05,1.15,pow(l,.9));
  }
  float fl=h2(cell+31.);                            // shimmer
  if(l>.08&&uOrder<2&&h2(cell+floor(uT*(3.+4.*fl)+fl*20.))<uFlick*.30) idx=uOrder==0?clamp(idx+floor(fl*5.)-2.,1.,uN-1.):1.+floor(h2(cell-floor(uT*8.))*(uN-1.));
  if(uStorm>.05&&l>.05&&h2(cell+tk)<uStorm*.4) idx=1.+floor(h2(cell-tk)*(uN-1.));
  if(l<.028)return vec3(0);
  ivec2 at=ivec2(int(clamp(idx,0.,uN+3.))*int(uCellPx.x)+int(in_.x),int(in_.y));
  return c/max(l,.001)*body*texelFetch(uAtlas,at,0).r;
}
void main(){
  vec2 px=gl_FragCoord.xy, uv=px/uPx, n=uv*2.-1.; float shade=1.; vec3 add=vec3(0);
  if(uFinish==1){                                   // CRT: curved tube
    n*=1.+uAmt*vec2(.035,.05)*(n.yx*n.yx); px=(n*.5+.5)*uPx;
    vec2 e=smoothstep(vec2(1.),vec2(1.)-6./uPx,abs(n)); shade=e.x*e.y;
  }
  if(uFinish==3){                                   // fluted glass: each rib is a small lens
    float w=uPx.x/44., t=fract(px.x/w)-.5; px.x+=w*uAmt*(t*abs(t)*5.2-t*.6);
    shade=mix(1.,.72+.42*cos(t*3.14159),uAmt*.8); add=vec3(.045,.05,.055)*uAmt*smoothstep(.10,.0,abs(t+.36));
  }
  vec2 f=px-uOff; vec3 col;
  if(uFinish==2){vec2 d=n*uAmt*uCellPx.x*.55;col=vec3(glyph(f-d).r,glyph(f).g,glyph(f+d).b);}
  else col=glyph(f);
  vec2 g=(f/uCellPx)/uGrid;
  if(uFx>.5){
    vec3 bl=textureLod(uTex,g,uLod+2.).rgb*.45+textureLod(uTex,g,uLod+3.5).rgb*.35+textureLod(uTex,g,uLod+5.).rgb*.3;
    col+=tone(textureLod(uTex,g,uLod+1.).rgb)*uBack*.55*(1.-.5*lum(col));  // soft picture behind the characters
    col+=bl*uGlow;
  }
  float L=clamp(lum(col),0.,1.3);
  if(uFinish==4){                                   // thermal camera
    float t=clamp(L*1.05,0.,1.); vec3 h=vec3(smoothstep(.12,.55,t),smoothstep(.42,.95,t),smoothstep(.0,.22,t)*.75-smoothstep(.35,.6,t)*.62+smoothstep(.85,1.,t)*.8);
    col=mix(col,h,uAmt);
  }
  if(uFinish==5){                                   // oil film: colour drifts with brightness and place
    vec3 h=.55+.45*cos(6.2832*(L*.75+uv.x*.9+uv.y*.6+uT*.035+vec3(0,.33,.67)));
    col=mix(col,h*L*1.15,uAmt);
  }
  if(uFinish==6){                                   // blueprint
    vec2 q=abs(fract(gl_FragCoord.xy/uCellPx.x/8.)-.5)*uCellPx.x*8.; float ln=smoothstep(1.2,.2,min(uCellPx.x*4.-q.x,uCellPx.x*4.-q.y));
    col=mix(col,mix(vec3(.025,.115,.27)+ln*.045,vec3(.86,.95,1.),clamp(L*1.05,0.,1.)),uAmt);
  }
  col=col*shade+add;
  if(uFinish==1){
    float per=max(3.,floor(uPx.y/320.)); col*=1.-uAmt*.42*(.5+.5*cos(gl_FragCoord.y/per*6.2832));
    vec3 m=vec3(.86);m[int(mod(gl_FragCoord.x,3.))]=1.2; col*=mix(vec3(1),m,uAmt*.7);
    col*=(1.+uAmt*.35)*(1.-uAmt*.5*pow(length(n)*.72,3.));
    col*=1.+uAmt*.07*smoothstep(.12,.0,abs(fract(uv.y+uT*.07)-.5));
  }
  o=vec4(col+vec3(.006,.010,.012)*shade,1);
}
