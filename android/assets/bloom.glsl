#version 300 es
precision highp float;
// PASS 3: glow. Shrinks the picture step by step, then builds it back up, which gives a wide and smooth falloff
out vec4 o;
uniform sampler2D uTex, uAdd;
uniform vec2 uSize, uPix;            // target size, one source pixel
uniform float uUp, uKeepW, uAddW;
void main(){
  vec2 u=gl_FragCoord.xy/uSize, h=uPix; vec3 c;
  if(uUp<.5){
    c=texture(uTex,u).rgb*4.+texture(uTex,u+h*vec2(1,1)).rgb+texture(uTex,u+h*vec2(-1,1)).rgb+texture(uTex,u+h*vec2(1,-1)).rgb+texture(uTex,u+h*vec2(-1,-1)).rgb;
    c/=8.;
  }else{
    c=(texture(uTex,u+h*vec2(1,.0)).rgb+texture(uTex,u-h*vec2(1,.0)).rgb+texture(uTex,u+h*vec2(0,1)).rgb+texture(uTex,u-h*vec2(0,1)).rgb)*2.
      +texture(uTex,u+h).rgb+texture(uTex,u-h).rgb+texture(uTex,u+h*vec2(-1,1)).rgb+texture(uTex,u+h*vec2(1,-1)).rgb;
    c=c/12.*uAddW+texture(uAdd,u).rgb*uKeepW;
  }
  o=vec4(c,1);
}
