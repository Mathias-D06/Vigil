#version 300 es
precision highp float;
precision highp int;
// PASS 4: the only full-resolution pass. It just looks things up, so it stays fast at 4K and beyond.
out vec4 o;
uniform sampler2D uCells, uAtlas, uGlowTex, uTex;
uniform vec2 uPx, uGrid, uCellPx, uOff;
uniform float uT, uGlow, uBack, uAmt, uFx;
uniform int uBraille, uFinish;       // finish: 1 CRT, 2 fringe, 3 fluted, 4 thermal, 5 oil film, 6 blueprint
float lum(vec3 c){return max(c.r,max(c.g,c.b));}
float hash(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
float rstep(float hi,float lo,float x){return 1.-smoothstep(lo,hi,x);} // falls from 1 to 0: smoothstep needs its smaller edge first
vec3 glyph(vec2 f){
  vec2 cell=floor(f/uCellPx), in_=clamp(f-cell*uCellPx,vec2(0),uCellPx-1e-4); // bent finishes can round just outside the cell
  if(cell.x<0.||cell.y<0.||cell.x>=uGrid.x||cell.y>=uGrid.y)return vec3(0);
  vec4 c=texelFetch(uCells,ivec2(cell),0); int n=int(c.a*255.+.5); if(n==0)return vec3(0);
  if(uBraille==1){
    vec2 k=in_/uCellPx*vec2(2,4); ivec2 q=clamp(ivec2(k),ivec2(0),ivec2(1,3)); if((n>>(q.y*2+q.x)&1)==0)return vec3(0);
    vec2 d=(k-vec2(q)-.5)*vec2(uCellPx.x*.5,uCellPx.y*.25); float R=min(uCellPx.x*.5,uCellPx.y*.25)*.47;
    return c.rgb*rstep(R+.55,R-.55,length(d));
  }
  ivec2 i=clamp(ivec2(in_),ivec2(0),ivec2(uCellPx)-1); return c.rgb*texelFetch(uAtlas,ivec2(n*int(uCellPx.x)+i.x,i.y),0).r;
}
void main(){
  vec2 px=gl_FragCoord.xy, uv=px/uPx, n=uv*2.-1.; float shade=1.; vec3 add=vec3(0);
  if(uFinish==1){                                   // CRT: curved tube
    n*=1.+uAmt*vec2(.035,.05)*(n.yx*n.yx); px=(n*.5+.5)*uPx;
    vec2 e=1.-smoothstep(vec2(1.)-6./uPx,vec2(1.),abs(n)); shade=e.x*e.y;
  }
  if(uFinish==3){                                   // fluted glass: each rib is a small lens
    float w=uPx.x/44., t=fract(px.x/w)-.5; px.x+=w*uAmt*(t*abs(t)*5.2-t*.6);
    shade=mix(1.,.72+.42*cos(t*3.14159),uAmt*.8); add=vec3(.045,.05,.055)*uAmt*rstep(.10,.0,abs(t+.36));
  }
  vec2 f=px-uOff; vec3 col;
  if(uFinish==2){vec2 d=n*uAmt*uCellPx.x*.55;col=vec3(glyph(f-d).r,glyph(f).g,glyph(f+d).b);}
  else col=glyph(f);
  if(uFx>.5){
    vec2 g=(f/uCellPx)/uGrid;
    if(uBack>0.)col+=textureLod(uTex,g,0.).rgb*uBack*.55*(1.-.5*lum(col));
    col+=texture(uGlowTex,g).rgb*uGlow;
  }
  vec3 hi=max(col-.62,0.); col=min(col,.62)+.38*(1.-exp(-hi/.38));  // soft highlight roll-off instead of clipping
  float L=clamp(lum(col),0.,1.);
  if(uFinish==4){                                   // thermal camera
    float t=clamp(L*1.12,0.,1.); vec3 h=vec3(smoothstep(.12,.55,t),smoothstep(.42,.95,t),smoothstep(.0,.22,t)*.75-smoothstep(.35,.6,t)*.62+smoothstep(.85,1.,t)*.8);
    col=mix(col,h,uAmt);
  }
  if(uFinish==5){vec3 h=.55+.45*cos(6.2832*(L*.75+uv.x*.9+uv.y*.6+uT*.035+vec3(0,.33,.67)));col=mix(col,h*L*1.2,uAmt);}
  if(uFinish==6){                                   // blueprint
    float w=uCellPx.x*8.; vec2 q=abs(fract(gl_FragCoord.xy/w)-.5)*w; float ln=rstep(1.2,.2,min(w*.5-q.x,w*.5-q.y));
    col=mix(col,mix(vec3(.025,.115,.27)+ln*.045,vec3(.86,.95,1.),clamp(L*1.1,0.,1.)),uAmt);
  }
  col=col*shade+add;
  if(uFinish==1){
    float per=max(3.,floor(uPx.y/320.)); col*=1.-uAmt*.42*(.5+.5*cos(gl_FragCoord.y/per*6.2832));
    int w=int(gl_FragCoord.x)%3; vec3 m=vec3(w==0?1.2:.86,w==1?1.2:.86,w==2?1.2:.86); col*=mix(vec3(1),m,uAmt*.7);
    col*=(1.+uAmt*.35)*(1.-uAmt*.5*pow(length(n)*.72,3.));
    col*=1.+uAmt*.07*rstep(.12,.0,abs(fract(uv.y+uT*.07)-.5));
  }
  vec2 z=gl_FragCoord.xy+fract(uT*7.13)*vec2(61.7,97.3);             // a hair of noise hides banding in the dark glow
  o=vec4(col+vec3(.006,.010,.012)*shade+(hash(z)+hash(z+19.7)-1.)/255.,1);
}
