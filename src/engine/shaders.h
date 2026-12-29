// GLSL-Quelltexte. COMMON wird jedem Shader vorangestellt.
#pragma once
namespace glsl {
static const char* COMMON = R"(#version 450 core
#define MAXL 40
layout(std140,binding=0) uniform Frame{
 mat4 view,proj,viewProj,invViewProj,moonVP,flashVP;
 vec4 camPos;   // w Zeit
 vec4 moonDir;  // zum Mond, w Morgenlicht 0..1
 vec4 moonCol;  // w Blitz
 vec4 ambCol;   // w Nebeldichte
 vec4 flashPos; // w Helligkeit
 vec4 flashDir;
 vec4 screen;   // Aufloesung, 1/Aufloesung
 vec4 misc;     // x Anzahl Lichter, y Strahlwinkel, z Schaden, w Bildnummer
 vec4 beamPos;
 vec4 post;     // x Ausblenden, y Betaeubung, z Entsaettigung
 vec4 lightPos[MAXL]; // w Radius
 vec4 lightCol[MAXL];
};
const float PI=3.14159265;
float h11(float p){p=fract(p*.1031);p*=p+33.33;p*=p+p;return fract(p);}
float h21(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
float h31(vec3 p){p=fract(p*.1031);p+=dot(p,p.zyx+31.32);return fract((p.x+p.y)*p.z);}
float vn3(vec3 p){vec3 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);
 return mix(mix(mix(h31(i),h31(i+vec3(1,0,0)),f.x),mix(h31(i+vec3(0,1,0)),h31(i+vec3(1,1,0)),f.x),f.y),
  mix(mix(h31(i+vec3(0,0,1)),h31(i+vec3(1,0,1)),f.x),mix(h31(i+vec3(0,1,1)),h31(i+vec3(1,1,1)),f.x),f.y),f.z);}
float vn2(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h21(i),h21(i+vec2(1,0)),f.x),mix(h21(i+vec2(0,1)),h21(i+vec2(1,1)),f.x),f.y);}
float fbm3(vec3 p){float s=0.,a=.5;for(int i=0;i<4;i++){s+=a*vn3(p);p=p*2.03+17.1;a*=.5;}return s;}
float fbm2(vec2 p){float s=0.,a=.5;for(int i=0;i<5;i++){s+=a*vn2(p);p=mat2(1.6,1.2,-1.2,1.6)*p+7.3;a*=.5;}return s;}
float ign(vec2 p){return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715))));}
vec3 worldAt(vec2 uv,float z){vec4 p=invViewProj*vec4(vec3(uv,z)*2.-1.,1.);return p.xyz/p.w;}
vec3 sky(vec3 d,bool disc){
 float y=max(d.y,0.),t=camPos.w,dawn=moonDir.w;
 vec3 c=mix(vec3(.022,.034,.048),vec3(.004,.007,.014),pow(y,.45));
 float east=max(dot(normalize(d.xz+1e-5),normalize(vec2(.55,.83))),0.);
 c+=dawn*(vec3(.95,.34,.10)*exp(-y*6.)*(.15+.85*east*east*east)+vec3(.07,.09,.13)*exp(-y*2.));
 float m=max(dot(d,moonDir.xyz),0.);
 float cl=0.;
 if(d.y>.02){vec2 q=d.xz/(d.y+.18)*1.4+t*.012;cl=smoothstep(.38,.8,fbm2(q));}
 if(disc){float md=smoothstep(.99955,.9997,m);c+=md*vec3(1.6,1.75,1.9)*(.7+.3*vn2(d.xy*90.))*(1.-cl*.85);
  vec3 q=d*150.,g=floor(q);float st=step(.994,h31(g))*smoothstep(.16,.03,length(fract(q)-.5));c+=st*(1.-cl)*.5*h31(g+3.)*smoothstep(.05,.3,d.y);}
 c+=vec3(.10,.125,.15)*(pow(m,24.)*.6+pow(m,5.)*.12)*(1.-.5*cl);
 c=mix(c,c*.55+vec3(.012,.016,.021)*(1.+5.*pow(m,8.)),cl);
 c+=moonCol.w*vec3(.5,.6,.8)*(.25+.75*cl)*(.4+.6*vn2(d.xz*3.+floor(t)));
 return c;}
)";

static const char* STATIC_VS = R"(
layout(location=0) in vec3 aP;layout(location=1) in vec3 aN;layout(location=2) in vec3 aC;layout(location=3) in float aM;
uniform mat4 uModel,uVP;uniform float uGlow;
out vec3 vW,vN,vC,vL,vLN;flat out int vM;flat out vec4 vI;
void main(){vec4 w=uModel*vec4(aP,1);vW=w.xyz;vN=mat3(uModel)*aN;vC=aC;vL=aP;vLN=aN;vM=int(aM+.5);vI=vec4(0,uGlow,0,0);gl_Position=uVP*w;}
)";
static const char* SKIN_VS = R"(
layout(location=0) in vec3 aP;layout(location=1) in vec3 aN;layout(location=2) in vec3 aC;layout(location=3) in float aM;
layout(location=4) in uvec4 aB;layout(location=5) in vec4 aW;
layout(std430,binding=1) readonly buffer Bones{vec4 b[];};
uniform mat4 uVP;uniform int uBase;
out vec3 vW,vN,vC,vL,vLN;flat out int vM;flat out vec4 vI;
void main(){int o=(gl_InstanceID+uBase)*40;vec4 r0=vec4(0),r1=vec4(0),r2=vec4(0);
 for(int k=0;k<4;k++){int j=o+int(aB[k])*3;r0+=b[j]*aW[k];r1+=b[j+1]*aW[k];r2+=b[j+2]*aW[k];}
 vec4 p=vec4(aP,1);vW=vec3(dot(r0,p),dot(r1,p),dot(r2,p));vN=vec3(dot(r0.xyz,aN),dot(r1.xyz,aN),dot(r2.xyz,aN));
 vC=aC;vL=aP;vLN=aN;vM=int(aM+.5);vI=b[o+39];gl_Position=uVP*vec4(vW,1);}
)";
static const char* DEPTH_FS = "void main(){}\n";

static const char* GBUF_FS = R"(
in vec3 vW,vN,vC,vL,vLN;flat in int vM;flat in vec4 vI; // vI: Zufallswert, Leuchten, Treffer, Aufloesen
layout(location=0) out vec4 oA;layout(location=1) out vec4 oN;layout(location=2) out vec3 oE;
uniform float uWorldPat;
vec2 planar(vec3 p,vec3 n){vec3 a=abs(n);return a.y>a.x&&a.y>a.z?p.xz:a.x>a.z?p.zy:p.xy;}
float tri(float x){return abs(fract(x)-.5)*2.;}
float puddle(vec2 p){return smoothstep(.47,.60,fbm2(p*.16+3.7)+.10*vn2(p*1.7));}
float height(int m,vec3 p,vec3 n){
 vec2 q=planar(p,n);
 if(m==0)return vn2(q*38.)*.0035+fbm2(q*5.)*.012;
 if(m==1){if(abs(n.y)>.6)return smoothstep(.2,.8,tri(q.x*1.9))*.02;return smoothstep(.22,.78,tri(q.x*3.4))*.034;}
 if(m==2)return fbm2(q*6.)*.010+vn2(q*45.)*.0018-.016*(1.-smoothstep(0.,.02,min(tri(q.x*.33+.5),tri(q.y*.4+.5))));
 if(m==3){vec2 b=q/vec2(.26,.085);b.x+=.5*mod(floor(b.y),2.);vec2 f=abs(fract(b)-.5);
  return .012*(1.-smoothstep(.41,.47,max(f.x*1.02,f.y*.95)))+vn2(q*30.)*.003+h21(floor(b))*.004;}
 if(m==4){vec2 b=q/vec2(1.6,.16);return .008*smoothstep(0.,.07,tri(b.y+.5))+vn2(q*vec2(6.,70.))*.002;}
 if(m==7)return fbm3(p*30.)*.006+vn3(p*130.)*.0010;
 if(m==8)return vn3(p*vec3(20,7,20)+vn3(p*9.)*2.)*.017+vn3(p*260.)*.0006;
 if(m==14)return tri(q.x*9.)*.004;
 return vn2(q*60.)*.0006;}
void main(){
 vec3 n=normalize(vN),ln=normalize(vLN),lp=vL,c=vC;int m=vM;
 float dist=length(vW-camPos.xyz),t=camPos.w,rough=.6,metal=0.;vec3 e=vec3(0);
 bool body=vI.x>0.;float stripe=0.,eye=0.;
 if(body){ // Kleidung aus der Ruhepose bestimmen, dadurch pixelgenaue Raender. vC.x: Art
  float sd=vI.x,ax=abs(lp.x),w=(fbm3(lp*22.+sd*50.)-.47)*.09;int k=int(vC.x+.5);
  bool shoe=lp.y<.115,pants=lp.y<1.+w*.4&&ax<.27&&!(lp.y>.8&&ax>.235)&&lp.y>.20+w*3.+.25*step(.8,sd),shirt=!pants&&lp.y<1.485+w*.3&&lp.y>.9&&ax<(k==1?.215:.315+.10*step(.4,fract(sd*7.)))+w;
  if(k==2)c=vec3(.34,.37,.36);else if(k==1)c=vec3(.17,.22,.21);else c=mix(vec3(.24,.29,.27),vec3(.33,.31,.28),fract(sd*5.));
  if(shoe){m=14;c=vec3(.028,.025,.022);}
  else if(pants){m=8;c=mix(vec3(.030,.038,.055),vec3(.075,.062,.048),step(.5,fract(sd*3.)));}
  else if(shirt){m=8;float o=fract(sd*11.);c=o<.3?vec3(.055,.075,.11):o<.55?vec3(.13,.12,.105):o<.75?vec3(.06,.075,.05):vec3(.15,.045,.035);
   if(sd>.62||k==1){if(ax<.20){c=vec3(.52,.135,.02);stripe=max(step(abs(lp.y-1.14),.022),step(abs(ax-.115),.016)*step(1.14,lp.y));c=mix(c,vec3(.42,.43,.38),stripe);}}}
  else {m=7;vec3 q=vec3(ax,lp.yz);eye=smoothstep(.0165,.0125,length(q-vec3(.031,1.671,-.084)));
   c=mix(c,vec3(.025,.008,.01),smoothstep(.028,.020,length(lp-vec3(0,1.596,-.085))));c*=1.-.6*smoothstep(.034,.018,length(q-vec3(.031,1.668,-.09)));
   if(k!=2&&sd<.8&&(lp.y>1.715+w||(lp.z>-.012+w&&lp.y>1.61+w))&&ax<.12){m=14;c=mix(vec3(.018,.014,.011),vec3(.07,.05,.03),fract(sd*13.))*(.5+vn3(lp*vec3(160,30,160)));}}}

 if(vI.w>0.&&vn3(lp*28.+vI.x*9.)<vI.w*1.05)discard;
 // Relief: Hoehenfunktion numerisch ableiten
 float fade=exp(-dist*(m==1?.03:.10));
 if(m!=6&&m!=10&&m!=11&&fade>.02){
  vec3 up=abs(ln.y)<.9?vec3(0,1,0):vec3(1,0,0),T=normalize(cross(up,ln)),B=cross(ln,T);float ep=(m==7||m==8)?.004:.006;
  float h0=height(m,lp,ln),hx=height(m,lp+T*ep,ln),hy=height(m,lp+B*ep,ln);
  vec3 g=(T*(hx-h0)+B*(hy-h0))/ep;vec3 pn=normalize(ln-g*fade*(m==7?.9:.8));
  // vom lokalen in den Weltraum: gleiche Drehung wie ln -> n, fuer Welt-Geometrie identisch
  vec3 v=cross(ln,n);float cs=dot(ln,n);n=cs>.9999?pn:cs<-.999?-pn:normalize(pn*cs+cross(v,pn)+v*dot(v,pn)/(1.+cs));}
 vec2 q=planar(lp,ln);
 float big=fbm3(lp*.55+c*9.),mid=fbm3(lp*2.7);
 if(m==0){c*=.75+.5*mid;float crack=smoothstep(.018,.0,abs(fbm2(q*.7+9.)-.5));c*=1.-.6*crack;
  float pd=puddle(vW.xz)*smoothstep(.8,.95,ln.y);rough=mix(.62-.25*big,.035,pd);c*=mix(1.,.35,pd);
  if(pd>.01&&dist<28.){vec2 rp=vW.xz*2.6;vec2 id=floor(rp),f=fract(rp)-.5;float h=h21(id),ph=fract(t*1.3+h),r=length(f+(.3*vec2(h,fract(h*7.))-.15));
   float w=sin((r-ph*.5)*50.)*exp(-abs(r-ph*.5)*26.)*(1.-ph);n=normalize(mix(n,normalize(vec3(0,1,0)+vec3(normalize(f+1e-4)*w*.22,0).xzy),pd));}
 }else if(m==1){float ru=smoothstep(.5,.72,big*.55+mid*.5+.12*smoothstep(.8,.1,fract(lp.y/2.6)));
  float drip=smoothstep(.55,.9,vn2(vec2(q.x*7.,q.y*.5)))*.35;c=mix(c*(.75+.35*mid)*(1.-drip),vec3(.115,.045,.018)*(.6+mid),ru);
  rough=mix(.36,.8,ru);metal=.25*(1.-ru);
 }else if(m==2){c*=.6+.7*mid;c*=1.-.45*smoothstep(.5,.85,vn2(vec2(q.x*2.3,q.y*.22)));rough=.72-.3*big;
 }else if(m==3){vec2 b=q/vec2(.26,.085);b.x+=.5*mod(floor(b.y),2.);vec2 f=abs(fract(b)-.5);float mo=smoothstep(.41,.47,max(f.x*1.02,f.y*.95));mo*=exp(-dist*.02);
  c=mix(c*(.55+.7*h21(floor(b)))*(.7+.6*mid),vec3(.09,.088,.08),mo);rough=.75;
 }else if(m==4){c*=(.6+.5*h11(floor(q.y/.16)))*(.7+.6*vn2(q*vec2(3.,45.)));rough=.7;
 }else if(m==5){float ru=smoothstep(.55,.75,mid);c=mix(c,vec3(.10,.045,.02),ru*.7);rough=mix(.42,.8,ru);metal=mix(.75,.1,ru);
 }else if(m==6){e=c*(1.+vI.y);c=vec3(0);rough=.4;
 }else if(m==7||m==8){float s=vI.x*37.;
  float vein=pow(1.-abs(fbm3(lp*6.5+s)*2.-.94),46.);float pulse=.55+.45*sin(t*2.6+s+lp.y*7.);
  if(m==7){c*=(.55+.75*fbm3(lp*15.+s))*mix(vec3(1),vec3(.75,.95,1.05),fract(s));c=mix(c,vec3(.05,.035,.04),smoothstep(.58,.75,fbm3(lp*7.+s))*.75);rough=.34;
   e+=vec3(.02,.62,.48)*vein*pulse*vI.y*.8+vec3(.15,1.,.8)*3.6*eye*vI.y;}
  else{c*=.5+.9*fbm3(lp*6.+s);if(stripe>.5)rough=.2;
   float torn=body?smoothstep(.64,.67,fbm3(lp*5.5+s*1.3))*(1.-stripe):0.;c=mix(c,vec3(.16,.19,.17),torn);e+=vec3(.02,.62,.48)*vein*pulse*torn*vI.y;rough=mix(.62,.35,torn);}
  if(body)c*=mix(.45,1.,smoothstep(0.,.6,lp.y+.2*mid));
 }else if(m==9){c*=.8+.4*mid;rough=.33+.25*mid;metal=.85;
 }else if(m==10){e=vec3(.15,1.,.8)*7.*vI.y;c=vec3(.02);
 }else if(m==11){vec2 w=vW.xz;float ep=.12;
  #define W(p) (fbm2(p*.35+vec2(t*.22,t*.13))*.9+fbm2(p*1.3-vec2(t*.4,-t*.2))*.16)
  float a=W(w);vec2 g=vec2(W(w+vec2(ep,0))-a,W(w+vec2(0,ep))-a)/ep;n=normalize(vec3(-g.x*.55,1,-g.y*.55)*vec3(exp(-dist*.012),1,exp(-dist*.012)));
  c=vec3(.004,.010,.012);rough=.07;float gl=smoothstep(.62,.8,fbm2(w*.22+t*.05))*smoothstep(.55,.9,vn2(w*3.+t*.3));e=vec3(.01,.30,.24)*gl*.55;
 }else if(m==12){vec2 id=floor(q/vec2(.55,.7));vec2 f=abs(fract(q/vec2(.55,.7))-.5);float fr=step(.43,max(f.x,f.y));
  float lit=step(.93,h21(id+floor(vW.xz*.05)));e=(1.-fr)*lit*vec3(.8,.5,.22)*.5;c=mix(vec3(.012),vec3(.05),fr);rough=mix(.12,.6,fr);
 }else if(m==13){float s=step(.5,fract((q.x+q.y)*2.2));c=mix(vec3(.02),vec3(.52,.33,.02),s)*(.5+.7*mid);rough=.5;
 }else if(m==14){rough=.55;c*=.7+.5*mid;}
 if(uWorldPat>.5&&m!=11&&m!=6){float wet=.55*smoothstep(.2,.9,ln.y)+.25;rough*=1.-.4*wet;c*=1.-.3*wet;}
 e+=vI.z*vec3(.012,.06,.05);
 oA=vec4(c,metal);oN=vec4(n,clamp(rough,.03,1.));oE=e;}
)";

static const char* FULL_VS = R"(
out vec2 uv;void main(){uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(uv*2.-1.,0,1);}
)";

static const char* SSAO_FS = R"(
in vec2 uv;out float o;layout(binding=0) uniform sampler2D tN;layout(binding=1) uniform sampler2D tD;
void main(){float z=texture(tD,uv).r;if(z>=1.){o=1.;return;}
 vec3 p=worldAt(uv,z),n=texture(tN,uv).xyz;float d=length(p-camPos.xyz),R=.55,s=0.,a0=ign(gl_FragCoord.xy)*6.283;
 vec3 T=normalize(abs(n.y)<.9?cross(n,vec3(0,1,0)):cross(n,vec3(1,0,0))),B=cross(n,T);
 for(int i=0;i<14;i++){float f=(float(i)+.5)/14.,a=a0+float(i)*2.39996,r=sqrt(f);vec3 h=T*cos(a)*r+B*sin(a)*r+n*sqrt(1.-f*.96);
  vec3 q=p+n*.02+h*R*(.15+.85*f);vec4 c=viewProj*vec4(q,1);vec3 k=c.xyz/c.w*.5+.5;if(any(lessThan(k.xy,vec2(0)))||any(greaterThan(k.xy,vec2(1))))continue;
  vec3 w=worldAt(k.xy,texture(tD,k.xy).r);float dq=length(q-camPos.xyz),dw=length(w-camPos.xyz);
  s+=step(dw+.02,dq)*smoothstep(1.4,.3,dq-dw);}
 o=mix(1.-s/14.,1.,smoothstep(40.,70.,d));o*=o;}
)";
static const char* BLUR_FS = R"(
in vec2 uv;out vec4 o;layout(binding=0) uniform sampler2D t;layout(binding=1) uniform sampler2D tD;
void main(){vec2 px=1./vec2(textureSize(t,0));float z0=length(worldAt(uv,texture(tD,uv).r)-camPos.xyz),w=0.;vec4 s=vec4(0);
 for(int y=-2;y<=2;y++)for(int x=-2;x<=2;x++){vec2 u=uv+vec2(x,y)*px;float z=length(worldAt(u,texture(tD,u).r)-camPos.xyz);float k=exp(-abs(z-z0)/(z0*.06+.05)*2.)+1e-4;s+=texture(t,u)*k;w+=k;}
 o=s/w;}
)";

static const char* LIGHT_FS = R"(
in vec2 uv;out vec4 o;
layout(binding=0) uniform sampler2D tA;layout(binding=1) uniform sampler2D tN;layout(binding=2) uniform sampler2D tE;layout(binding=3) uniform sampler2D tD;
layout(binding=4) uniform sampler2D tAO;layout(binding=5) uniform sampler2DShadow tMoon;layout(binding=6) uniform sampler2DShadow tFlash;
vec3 brdf(vec3 n,vec3 v,vec3 l,vec3 c,float me,float ro){
 vec3 h=normalize(v+l);float nl=max(dot(n,l),0.),nv=max(dot(n,v),1e-3),nh=max(dot(n,h),0.),vh=max(dot(v,h),0.),a=max(ro*ro,.004),a2=a*a;
 float d=nh*nh*(a2-1.)+1.;float D=a2/(PI*d*d),k=(ro+1.)*(ro+1.)/8.,G=1./((nl*(1.-k)+k)*(nv*(1.-k)+k)*4.);
 vec3 F0=mix(vec3(.04),c,me),F=F0+(1.-F0)*pow(1.-vh,5.);
 return ((1.-F)*(1.-me)*c/PI+min(D*G,60.)*F)*nl;}
float pcf(sampler2DShadow s,vec3 p,float r){float a=ign(gl_FragCoord.xy)*6.283,x=0.;for(int i=0;i<12;i++){float f=sqrt((float(i)+.5)/12.),g=a+float(i)*2.39996;x+=texture(s,p+vec3(cos(g),sin(g),0)*f*r);}return x/12.;}
void main(){
 float z=texture(tD,uv).r;vec3 p=worldAt(uv,z),V=p-camPos.xyz;float dist=length(V);V/=dist;
 if(z>=1.){o=vec4(sky(V,true),1);return;}
 vec4 A=texture(tA,uv),N=texture(tN,uv);vec3 n=normalize(N.xyz),c=A.rgb,v=-V;float ro=N.w,me=A.a,ao=texture(tAO,uv).r;
 vec3 r=texture(tE,uv).rgb;
 // Himmelslicht
 vec3 amb=mix(vec3(.35,.30,.26),vec3(1.),n.y*.5+.5)*ambCol.rgb;r+=amb*c*(1.-me*.6)*ao;
 vec3 F=vec3(.04)+(max(vec3(1.-ro),vec3(.04))-.04)*pow(1.-max(dot(n,v),0.),5.);
 if(ro>.28)r+=sky(reflect(V,n)*vec3(1,1,1),false)*mix(F,c,me)*ao*(1.-ro)*.9;
 // Mond
 vec4 s=moonVP*vec4(p+n*.05,1);vec3 k=s.xyz*.5+.5;float sh=1.;if(all(greaterThan(k,vec3(0)))&&all(lessThan(k,vec3(1))))sh=pcf(tMoon,k-vec3(0,0,.0006),.0007);
 r+=brdf(n,v,moonDir.xyz,c,me,ro)*(moonCol.rgb+moonCol.w*vec3(3,3.6,4.6))*sh*mix(ao,1.,.5);
 // Taschenlampe
 if(flashPos.w>0.){vec3 L=flashPos.xyz-p;float d=length(L);L/=d;float cs=dot(-L,flashDir.xyz);
  if(cs>.8&&d<60.){vec4 f=flashVP*vec4(p+n*.03,1);vec3 q=f.xyz/f.w*.5+.5;float fs=pcf(tFlash,q-vec3(0,0,.0004),.0022);
   float ring=smoothstep(.855,.965,cs)*(.55+.45*smoothstep(.97,.998,cs))*(.92+.08*sin(acos(min(cs,1.))*90.));
   r+=brdf(n,v,L,c,me,ro)*vec3(1.,.93,.80)*flashPos.w*ring*fs*mix(.25,1.,clamp(d/3.5,0.,1.))/(1.+d*d*.06);}}
 // Lampen
 int nl=int(misc.x);for(int i=0;i<nl;i++){vec3 L=lightPos[i].xyz-p;float d=length(L),R=lightPos[i].w;if(d>R)continue;L/=d;float w=1.-pow(d/R,4.);w=w*w/(d*d+.4);
  r+=brdf(n,v,L,c,me,ro)*lightCol[i].rgb*w*mix(ao,1.,.4);}
 o=vec4(r,1);}
)";

static const char* FOG_FS = R"(
in vec2 uv;out vec4 o;layout(binding=0) uniform sampler2D tD;layout(binding=1) uniform sampler2DShadow tMoon;layout(binding=2) uniform sampler2DShadow tFlash;
float hg(float c,float g){return (1.-g*g)/(4.*PI*pow(1.+g*g-2.*g*c,1.5));}
void main(){vec3 p=worldAt(uv,texture(tD,uv).r),V=p-camPos.xyz;float D=min(length(V),110.);V=normalize(V);
 const int N=36;float j=fract(ign(gl_FragCoord.xy)+misc.w*.618),T=1.,prev=0.;vec3 S=vec3(0);float t=camPos.w;
 float pm=hg(dot(V,moonDir.xyz),.55);int nl=int(misc.x);
 for(int i=0;i<N;i++){float f=(float(i)+j)/float(N);float d=D*f*f*.75+D*f*.25;float dd=d-prev;prev=d;vec3 x=camPos.xyz+V*d;
  float den=ambCol.w*exp(-max(x.y,0.)*.16)*(.35+1.3*vn3(x*.16+vec3(t*.18,0,t*.11)));
  vec3 L=ambCol.rgb*.27;
  vec4 s=moonVP*vec4(x,1);vec3 k=s.xyz*.5+.5;float sh=1.;if(all(greaterThan(k,vec3(0)))&&all(lessThan(k,vec3(1))))sh=texture(tMoon,k-vec3(0,0,.001));
  L+=(moonCol.rgb*1.5+moonCol.w*vec3(1,1.2,1.5))*pm*sh;
  if(flashPos.w>0.){vec3 q=x-flashPos.xyz;float l=length(q);q/=max(l,.01);float cs=dot(q,flashDir.xyz);if(cs>.86&&l<45.){vec4 g=flashVP*vec4(x,1);vec3 u=g.xyz/g.w*.5+.5;
   L+=vec3(1.,.93,.8)*flashPos.w*smoothstep(.88,.97,cs)*texture(tFlash,u-vec3(0,0,.0005))*.016/(1.+l*l*.06);}}
  for(int a=0;a<nl;a++){vec3 q=lightPos[a].xyz-x;float l2=dot(q,q),R=lightPos[a].w;if(l2>R*R)continue;float w=1.-l2/(R*R);L+=lightCol[a].rgb*w*w*.05/(l2+.6);}
  float a=exp(-den*dd);S+=T*L*(1.-a)*1.0;T*=a;}
 o=vec4(S,T);}
)";

static const char* COMP_FS = R"(
in vec2 uv;out vec4 o;layout(binding=0) uniform sampler2D tH;layout(binding=1) uniform sampler2D tN;layout(binding=2) uniform sampler2D tD;layout(binding=3) uniform sampler2D tF;layout(binding=4) uniform sampler2D tA;
void main(){
 vec3 c=texture(tH,uv).rgb;float z=texture(tD,uv).r;vec3 p=worldAt(uv,z),V=p-camPos.xyz;float dist=length(V);V/=dist;vec4 N=texture(tN,uv);
 if(z<1.&&N.w<=.28){ // Spiegelung im Bildraum
  vec3 n=normalize(N.xyz),R=reflect(V,n);R.y=abs(R.y);float F=.03+.97*pow(1.-max(dot(n,-V),0.),5.);vec3 rc=sky(R,false);
  float st=.18,l=st*(.3+ign(gl_FragCoord.xy));float hit=0.;vec2 hu=vec2(0);
  for(int i=0;i<44;i++){vec3 q=p+n*.03+R*l;vec4 s=viewProj*vec4(q,1);if(s.w<.05)break;vec3 k=s.xyz/s.w*.5+.5;if(any(lessThan(k.xy,vec2(0)))||any(greaterThan(k.xy,vec2(1))))break;
   float w=length(worldAt(k.xy,texture(tD,k.xy).r)-camPos.xyz),dq=length(q-camPos.xyz);
   if(w<dq&&dq-w<st*1.6+.1){float a=l-st,b=l;for(int j=0;j<5;j++){float m=(a+b)*.5;vec4 g=viewProj*vec4(p+n*.03+R*m,1);vec2 u=g.xy/g.w*.5+.5;if(length(worldAt(u,texture(tD,u).r)-camPos.xyz)<length(p+n*.03+R*m-camPos.xyz))b=m;else a=m;hu=u;}
    hit=1.;break;}
   st*=1.085;l+=st;}
  if(hit>0.){vec2 e=smoothstep(vec2(0),vec2(.12),hu)*smoothstep(vec2(0),vec2(.12),1.-hu);rc=mix(rc,min(texture(tH,hu).rgb,vec3(12)),e.x*e.y);}
  c+=rc*F*(1.-smoothstep(.12,.28,N.w));}
 vec2 fp=1./vec2(textureSize(tF,0));vec4 f=(texture(tF,uv+fp*vec2(.5,.5))+texture(tF,uv+fp*vec2(-.5,.5))+texture(tF,uv+fp*vec2(.5,-.5))+texture(tF,uv-fp*.5))*.25;
 if(z>=1.)f.a=mix(f.a,1.,smoothstep(.02,.35,V.y));
 c=c*f.a+f.rgb;
 // Leuchtturmstrahl: kuerzester Abstand zwischen Blickstrahl und Lichtstrahl, analytisch
 for(int i=0;i<2;i++){float an=misc.y+float(i)*PI;vec3 B=vec3(cos(an),-.03,sin(an)),w=camPos.xyz-beamPos.xyz;float b=dot(V,B),d=dot(V,w),e=dot(B,w),den=max(1.-b*b,1e-3);
  float tb=max((e-b*d)/den,0.),tv=max(tb*b-d,0.);float gap=length(camPos.xyz+V*tv-beamPos.xyz-B*tb),wd=.5+tb*.045;
  float I=exp(-gap*gap/(wd*wd))/(wd)*exp(-tb*.012)*step(tv,dist+(z>=1.?1e4:0.));c+=vec3(1.,.9,.68)*I*beamPos.w;}
 o=vec4(c,1);}
)";

static const char* RAIN_VS = R"(
out vec2 vU;out float vA;
void main(){int id=gl_VertexID/6,k=gl_VertexID%6;vec2 q=vec2(k==1||k==2||k==4,k==2||k==4||k==5);float i=float(id);
 vec3 h=vec3(h11(i*1.13+.7),h11(i*2.71+1.9),h11(i*3.37+4.1)),box=vec3(22,14,22);vec3 vel=vec3(2.2,-17.-4.*h.x,1.);
 vec3 p=h*box+vel*camPos.w;p=mod(p-camPos.xyz+box*.5,box)-box*.5+camPos.xyz;vec3 d=normalize(vel),s=normalize(cross(d,p-camPos.xyz));float L=length(p-camPos.xyz);
 p+=d*(q.y-.5)*.55+s*(q.x-.5)*(.006+L*.0007);vU=q;
 float a=.035+moonCol.w*.12;vec3 f=p-flashPos.xyz;float fl=length(f);a+=flashPos.w*.045*smoothstep(.88,.97,dot(f/fl,flashDir.xyz))/(1.+fl*fl*.05);
 for(int j=0;j<int(misc.x);j++){vec3 r=lightPos[j].xyz-p;a+=dot(lightCol[j].rgb,vec3(.012))/(dot(r,r)+1.)*step(dot(r,r),lightPos[j].w*lightPos[j].w);}
 vA=min(a,.8)*smoothstep(.4,1.5,L)*smoothstep(11.,7.,L);gl_Position=p.y<0.?vec4(2,2,2,1):viewProj*vec4(p,1);}
)";
static const char* RAIN_FS = R"(
in vec2 vU;in float vA;out vec4 o;void main(){float a=vA*sin(vU.x*PI)*sin(vU.y*PI);o=vec4(vec3(.62,.72,.80)*a*.7,a*.12);}
)";
static const char* PART_VS = R"(
layout(location=0) in vec3 aP;layout(location=1) in vec4 aC;layout(location=2) in vec3 aU;out vec4 vC;out vec3 vU;
void main(){vC=aC;vU=aU;gl_Position=viewProj*vec4(aP,1);}
)";
static const char* PART_FS = R"(
in vec4 vC;in vec3 vU;out vec4 o; // vU.z: 0 weich, 1 Rauch, 2 Streifen
void main(){vec2 q=vU.xy*2.-1.;float r=length(q),a=smoothstep(1.,.0,r);if(vU.z>1.5)a=(1.-q.y*q.y)*(1.-q.x*q.x);else if(vU.z>.5)a*=smoothstep(.25,.75,fbm2(q*1.7+vC.xy*9.+7.)+.25*(1.-r));else a*=a;
 o=vC*a;}
)";

static const char* DOWN_FS = R"(
in vec2 uv;out vec3 o;layout(binding=0) uniform sampler2D t;uniform float uFirst;
void main(){vec2 p=1./vec2(textureSize(t,0));vec3 s=vec3(0);float w=0.;for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){vec3 c=min(texture(t,uv+vec2(x,y)*p*1.5).rgb,vec3(40));
  float k=(2.-abs(float(x)))*(2.-abs(float(y)));if(uFirst>.5){float l=max(c.r,max(c.g,c.b));k/=1.+l*.6;c*=smoothstep(.25,1.3,l);}s+=c*k;w+=k;}o=s/w;}
)";
static const char* UP_FS = R"(
in vec2 uv;out vec4 o;layout(binding=0) uniform sampler2D t;
void main(){vec2 p=1./vec2(textureSize(t,0));vec3 s=vec3(0);for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++)s+=texture(t,uv+vec2(x,y)*p).rgb*(2.-abs(float(x)))*(2.-abs(float(y)))/16.;o=vec4(s,1);}
)";
static const char* TONE_FS = R"(
in vec2 uv;out vec4 o;layout(binding=0) uniform sampler2D tH;layout(binding=1) uniform sampler2D tB;uniform float uExp;
vec3 aces(vec3 x){return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.);}
void main(){vec2 d=uv-.5;float r2=dot(d,d);vec2 ab=d*r2*(.008+.05*post.y);
 vec3 c=vec3(texture(tH,uv+ab).r,texture(tH,uv).g,texture(tH,uv-ab).b);c+=texture(tB,uv).rgb*(.10+.15*post.y);
 c*=uExp;c*=1.-r2*.95;float l=dot(c,vec3(.2126,.7152,.0722));c=mix(c,vec3(l),post.z);
 c=mix(c,vec3(l)*vec3(1.6,.10,.05)+vec3(.05,0,0),misc.z*smoothstep(.05,.45,r2));
 c=aces(c);c=pow(c,vec3(1./2.2));c+=(h21(gl_FragCoord.xy+fract(camPos.w)*91.)-.5)*.022;
 o=vec4(c*(1.-post.x),dot(c,vec3(.299,.587,.114)));}
)";
static const char* FXAA_FS = R"(
in vec2 uv;out vec4 o;layout(binding=0) uniform sampler2D t;
float L(vec2 u){return dot(texture(t,u).rgb,vec3(.299,.587,.114));}
void main(){vec2 p=1./vec2(textureSize(t,0));vec3 c=texture(t,uv).rgb;float m=dot(c,vec3(.299,.587,.114)),nw=L(uv+vec2(-1,-1)*p),ne=L(uv+vec2(1,-1)*p),sw=L(uv+vec2(-1,1)*p),se=L(uv+vec2(1,1)*p);
 float lo=min(m,min(min(nw,ne),min(sw,se))),hi=max(m,max(max(nw,ne),max(sw,se)));if(hi-lo<max(.035,hi*.11)){o=vec4(c,1);return;}
 vec2 d=vec2(-((nw+ne)-(sw+se)),(nw+sw)-(ne+se));float r=max((nw+ne+sw+se)*.03125,.0078);d=clamp(d/(min(abs(d.x),abs(d.y))+r),-8.,8.)*p;
 vec3 a=.5*(texture(t,uv+d*(1./3.-.5)).rgb+texture(t,uv+d*(2./3.-.5)).rgb),b=a*.5+.25*(texture(t,uv-d*.5).rgb+texture(t,uv+d*.5).rgb);float lb=dot(b,vec3(.299,.587,.114));
 o=vec4(lb<lo||lb>hi?a:b,1);}
)";
static const char* UI_VS = R"(
layout(location=0) in vec2 aP;layout(location=1) in vec2 aU;layout(location=2) in vec4 aC;out vec2 vU;out vec4 vC;uniform vec2 uSize;
void main(){vU=aU;vC=aC;gl_Position=vec4(aP.x/uSize.x*2.-1.,1.-aP.y/uSize.y*2.,0,1);}
)";
static const char* UI_FS = R"(
in vec2 vU;in vec4 vC;out vec4 o;layout(binding=0) uniform sampler2D t;void main(){float a=vU.x<0.?1.:texture(t,vU).r;o=vec4(vC.rgb,vC.a*a);}
)";
}
