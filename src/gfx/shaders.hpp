#pragma once
#define GLSL_HEAD "#version 300 es\nprecision highp float; precision highp int; precision highp sampler2DShadow;\n"

static const char* VS_MESH = R"(
layout(location=0) in vec3 aP; layout(location=1) in vec4 aN; layout(location=2) in vec4 aC;
layout(location=3) in vec4 iA; layout(location=4) in vec4 iB; layout(location=5) in vec4 iC; layout(location=6) in vec4 iT; layout(location=7) in vec4 iF;
uniform mat4 uVP; uniform float uTime;
#ifndef SHADOW
uniform mat4 uSVP; out vec3 vW; out vec3 vN; out vec4 vC; out vec4 vF; out vec4 vS;
#endif
void main(){
  vec3 w = vec3(dot(iA,vec4(aP,1.)), dot(iB,vec4(aP,1.)), dot(iC,vec4(aP,1.)));
  float s = max(aN.w,0.);
  if (s > 0.) { float t = uTime*1.7 + w.x*.35 + w.z*.28; w.xz += vec2(sin(t)+.4*sin(t*2.3), cos(t*.8)*.6) * s * .22; }
#ifdef WATER
  w.y += sin(uTime*1.3 + w.x*.9 + w.z*.5)*.05;
#endif
  gl_Position = uVP * vec4(w,1.);
#ifndef SHADOW
  vW = w; vC = vec4(aC.rgb*iT.rgb*2., aC.a); vF = iF;
  vN = vec3(dot(iA.xyz,aN.xyz), dot(iB.xyz,aN.xyz), dot(iC.xyz,aN.xyz));
  vS = uSVP * vec4(w,1.);
#endif
})";
static const char* FS_SHADOW = R"(void main(){})";

static const char* FS_MESH = R"(
in vec3 vW; in vec3 vN; in vec4 vC; in vec4 vF; in vec4 vS; out vec4 o;
uniform sampler2DShadow uShadow; uniform sampler2D uGround;
uniform vec3 uEye, uSunDir, uSun, uAmbSky, uAmbGround, uFog, uFocus; uniform vec4 uFogP; uniform float uFade, uIcon, uTime, uGroundHalf, uTexel;
float bayer(vec2 p){ ivec2 i = ivec2(p)&3; int m[16] = int[16](0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5); return (float(m[i.y*4+i.x])+.5)/16.; }
float hash(vec2 p){ return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453); }
float noise(vec2 p){ vec2 i=floor(p), f=fract(p); f=f*f*(3.-2.*f); return mix(mix(hash(i),hash(i+vec2(1,0)),f.x), mix(hash(i+vec2(0,1)),hash(i+vec2(1,1)),f.x), f.y); }
float shadowAt(vec3 n){
  vec3 c = vS.xyz/vS.w*.5+.5; vec2 e = abs(c.xy-.5)*2.; float edge = max(e.x,e.y);
  if (edge > 1. || c.z > 1.) return 1.;
  c.z -= .0011 + .0016*(1.-max(dot(n,uSunDir),0.));
  float s = 0.; const vec2 k[5] = vec2[5](vec2(0,0),vec2(-1.1,.5),vec2(.5,1.1),vec2(1.1,-.5),vec2(-.5,-1.1));
  for (int i=0;i<5;i++) s += texture(uShadow, vec3(c.xy + k[i]*uTexel, c.z));
  return mix(s*.2, 1., smoothstep(.85,1.,edge));
}
void main(){
  vec3 n = normalize(vN); vec3 c = vC.rgb; float glow = vC.a;
#if !defined(TERRAIN) && !defined(WATER)
  if (uFade > 0. && vW.y > uFocus.y - .55) {
    vec3 d = uFocus - uEye; float L = length(d); d /= L; vec3 q = vW - uEye; float t = dot(q,d);
    if (t < L - 1.6) { float r = length(q - d*t); if (smoothstep(.5,2.3,r) + (1.-uFade) < bayer(gl_FragCoord.xy)) discard; }
  }
#endif
#ifdef TERRAIN
  vec4 g = texture(uGround, vW.xz/(2.*uGroundHalf)+.5);
  float big = noise(vW.xz*.09), mid = noise(vW.xz*.55);
  c = mix(c, c*vec3(1.16,1.09,.80), smoothstep(.42,.7,big)*.75);
  c *= .955 + .09*step(.5,mid);
  float wob = (noise(vW.xz*1.7)-.5)*.10;
  float path = smoothstep(.49,.53,g.r+wob), rim = smoothstep(.36,.40,g.r+wob)*(1.-path);
  vec3 sand = mix(vec3(.93,.77,.49), vec3(.86,.67,.40), smoothstep(.45,.62,noise(vW.xz*.7))*.55 + .25*step(.72,noise(vW.xz*3.1)));
  c = mix(c, vec3(.60,.50,.26), rim*.75); c = mix(c, sand, path);
  float pl = smoothstep(.49,.52,g.g);
  if (pl > 0.) { // round cobbles for the plaza
    vec2 u = vW.xz*.62; u.x += .5*step(1.,mod(floor(u.y),2.))+.0; vec2 f = abs(fract(u)-.5); float gap = smoothstep(.40,.46,max(f.x,f.y)+.12*length(f));
    vec3 st = mix(vec3(.80,.71,.56), vec3(.69,.60,.48), hash(floor(u))); c = mix(c, mix(st, vec3(.55,.47,.36), gap), pl);
  }
  c = mix(c, vec3(.80,.69,.46), smoothstep(.42,.60,g.b));
#endif
  vec3 al = pow(c, vec3(2.2));
  float ndl = clamp(dot(n,uSunDir)*.88+.12, 0., 1.), sh = uIcon > .5 ? 1. : shadowAt(n);
  vec3 amb = mix(uAmbGround, uAmbSky, n.y*.5+.5);
  vec3 v = normalize(uEye - vW); float rim2 = pow(1.-max(dot(n,v),0.), 3.);
  vec3 lit = al*(uSun*ndl*sh + amb) + uAmbSky*rim2*.055*(.3+.7*sh);
#ifdef WATER
  float gB = texture(uGround, vW.xz/(2.*uGroundHalf)+.5).b;
  float wv = noise(vW.xz*vec2(.9,1.5)+vec2(uTime*.7,uTime*.35)), w2 = noise(vW.xz*1.9-vec2(uTime*.5,0.));
  vec3 wc = mix(vec3(.10,.55,.66), vec3(.05,.38,.58), smoothstep(.7,1.,gB));
  wc = mix(wc, vec3(.75,.97,1.), smoothstep(.60,.64,wv*.6+w2*.4));
  wc = mix(wc, vec3(.95,1.,1.), smoothstep(.66,.60,gB+.05*sin(uTime*2.+vW.x+vW.z))*.9);
  lit = wc*(uSun*.42*sh+amb*.75); glow = 0.;
#endif
  float g2 = clamp(glow*(1.+vF.g*2.),0.,1.);
  lit = mix(lit, al*(1.7+vF.g*1.6), g2);
  lit = mix(lit, vec3(1.35,1.3,1.25), vF.r);
  if (uIcon < .5) { float d = length(vW-uEye); float f = smoothstep(uFogP.x,uFogP.y,d)*uFogP.z; lit = mix(lit, uFog, f); }
  lit = mix(lit, 1.-exp(-lit*1.25), smoothstep(.55,1.4,max(lit.r,max(lit.g,lit.b))));
  o = vec4(pow(lit, vec3(1./2.2)), uIcon > .5 ? 1. : g2*.85);
#ifdef WATER
  o.a = 0.;
#endif
})";

static const char* VS_FULL = R"(out vec2 vU; void main(){ vec2 p = vec2((gl_VertexID<<1)&2, gl_VertexID&2); vU = p; gl_Position = vec4(p*2.-1., .9999, 1.); })";
static const char* FS_SKY = R"(
in vec2 vU; out vec4 o; uniform vec3 uFwd, uRight, uUp, uTop, uLow, uSunDir, uSunC;
void main(){ vec2 p = vU*2.-1.; vec3 d = normalize(uFwd + uRight*p.x + uUp*p.y);
  float h = clamp(d.y*1.5+.06,0.,1.); vec3 c = mix(uLow,uTop,pow(h,.62));
  float s = max(dot(d,uSunDir),0.); c += uSunC*(pow(s,350.)*.8 + pow(s,9.)*.13); o = vec4(c,0.); })";

static const char* VS_FX = R"(
layout(location=0) in vec3 aP; layout(location=1) in vec4 aC; layout(location=2) in vec2 aU; uniform mat4 uVP; out vec4 vC; out vec2 vU;
void main(){ gl_Position = uVP*vec4(aP,1.); vC = aC; vU = aU; })";
static const char* FS_FX = R"(in vec4 vC; in vec2 vU; out vec4 o; void main(){ float r = length(vU); float a = vC.a*(1.-smoothstep(.0,1.,r)); o = vec4(vC.rgb*a, a); })";

static const char* FS_BLOOM = R"(in vec2 vU; out vec4 o; uniform sampler2D uT; uniform vec2 uPx;
void main(){ vec3 s = vec3(0); for(int y=0;y<2;y++)for(int x=0;x<2;x++){ vec4 t = texture(uT, vU+(vec2(x,y)-.5)*2.*uPx); float l = max(t.r,max(t.g,t.b)); s += t.rgb*(t.a + smoothstep(.93,1.05,l)*.18); } o = vec4(s*.25,1.); })";
static const char* FS_BLUR = R"(in vec2 vU; out vec4 o; uniform sampler2D uT; uniform vec2 uPx;
void main(){ vec3 s = texture(uT,vU).rgb*.227; s += (texture(uT,vU+uPx*1.385).rgb+texture(uT,vU-uPx*1.385).rgb)*.316; s += (texture(uT,vU+uPx*3.231).rgb+texture(uT,vU-uPx*3.231).rgb)*.0703; o = vec4(s,1.); })";
static const char* FS_POST = R"(in vec2 vU; out vec4 o; uniform sampler2D uT, uB; uniform float uHurt, uCalm, uTime;
void main(){ vec3 c = texture(uT,vU).rgb; vec3 b = texture(uB,vU).rgb; c = 1.-(1.-c)*(1.-clamp(b*1.15,0.,1.));
  float l = dot(c,vec3(.3,.59,.11)); c = mix(vec3(l),c,1.03); c = mix(c, c*c*(3.-2.*c), .22);
  vec2 q = vU-.5; float v = dot(q,q); c *= 1.-v*.32; c = mix(c, vec3(.93,.16,.18), clamp(uHurt,0.,1.)*smoothstep(.12,.55,v));
  c = mix(c, vec3(.09,.12,.22)*(.6+.4*l), uCalm); o = vec4(c,1.); })";

static const char* VS_UI = R"(
layout(location=0) in vec4 aP; layout(location=1) in vec4 aC; layout(location=2) in vec4 aD; layout(location=3) in vec4 aK; layout(location=4) in float aM; uniform vec2 uS;
out vec2 vU; out vec4 vC, vD; flat out vec4 vK; flat out float vM;
void main(){ gl_Position = vec4(aP.x*uS.x-1., 1.-aP.y*uS.y, 0., 1.); vU = aP.zw; vC = aC; vD = aD; vK = aK; vM = aM; })";
static const char* FS_UI = R"(
in vec2 vU; in vec4 vC, vD; flat in vec4 vK; flat in float vM; out vec4 o; uniform sampler2D uFont, uIcons;
float box(vec2 p, vec2 b, float r){ vec2 q = abs(p)-b+r; return length(max(q,0.))+min(max(q.x,q.y),0.)-r; }
vec4 over(vec4 a, vec4 b){ return a + b*(1.-a.a); }
void main(){
  int m = int(vM+.5);
  if (m == 0) { float d = box(vU,vK.xy,vK.z), w = length(dFdx(vU))*.75; vec4 f = vec4(vC.rgb,1.)*vC.a, e = vec4(vD.rgb,1.)*vD.a;
    vec4 c = vK.w > 0. ? mix(f, e, smoothstep(-w,w,d+vK.w)) : f; o = c*(1.-smoothstep(-w,w,d)); }
  else if (m == 1) { float s = texture(uFont,vU).r, w = max(fwidth(s)*.8,.004); float f = smoothstep(.5-w,.5+w,s); vec4 c = vec4(vC.rgb,1.)*vC.a*f;
    if (vK.x > 0.) { float t = .5-vK.x; float e = smoothstep(t-w-vK.y,t+w+vK.y,s); c = over(c, vec4(vD.rgb,1.)*vD.a*e); } o = c; }
  else if (m == 2) { vec4 t = texture(uIcons,vU); o = t*vec4(vC.rgb*vC.a,vC.a); }
  else if (m == 3) { float d = box(vU,vK.xy,vK.z); float a = 1.-smoothstep(-vK.w,vK.w,d); o = vec4(vC.rgb,1.)*vC.a*a*a; }
  else if (m == 4) { float r = length(vU), w = length(dFdx(vU))*.75; float a = smoothstep(vK.x-vK.y-w,vK.x-vK.y+w,r)*(1.-smoothstep(vK.x-w,vK.x+w,r));
    float t = fract((atan(vU.x,-vU.y))/6.2831853 - vK.z); o = vec4(vC.rgb,1.)*vC.a*a*step(t,vK.w); }
  else o = vec4(vC.rgb,1.)*vC.a;
})";
