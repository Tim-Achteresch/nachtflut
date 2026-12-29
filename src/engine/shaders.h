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
 vec4 atmo;     // x klarer Himmel, y Schnee, z Staub
 vec4 roomLo[12],roomHi[12];
 vec4 lightPos[MAXL]; // w Radius
 vec4 lightCol[MAXL];
};
const float PI=3.14159265;
// Wie weit ein Punkt im Innenraum liegt (0 aussen, 1 innen), weicher Uebergang an Tueren
float indoor(vec3 p){float r=0.;for(int i=0;i<12;i++){vec3 a=p-roomLo[i].xyz,b=roomHi[i].xyz-p;float m=min(min(min(a.x,b.x),min(a.z,b.z)),min(a.y+.3,b.y));r=max(r,smoothstep(-.02,.10,m));}return r;}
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
 if(post.w>0.){float oc=d.y>0.?fbm2(d.xz/(d.y+.25)*1.1+t*.008):.5;vec3 dc=mix(vec3(.62,.64,.65),vec3(.30,.335,.38),pow(y,.6))*(.72+.55*oc)+vec3(.9,.8,.62)*(pow(m,6.)*.22+pow(m,40.)*.25);
  float cu=d.y>0.?smoothstep(.50,.78,fbm2(d.xz/(d.y+.16)*.75+t*.006+3.)):0.;vec3 bl=mix(vec3(.62,.76,.92),vec3(.11,.27,.62),pow(y,.55));bl=mix(bl,mix(vec3(1.05,.72,.40),vec3(.46,.45,.46),pow(y,.45)),atmo.z);
  bl=mix(bl,mix(vec3(1.0,.98,.95),vec3(.95,.74,.55),atmo.z)*(.75+.35*vn2(d.xz*7.)),cu*.8);bl+=moonCol.rgb*(pow(m,220.)*.6+pow(m,9.)*.055)*(1.-.6*cu);if(disc)bl+=moonCol.rgb*smoothstep(.9994,.9997,m)*4.*(1.-cu);dc=mix(dc,bl,atmo.x);c=mix(c,dc,post.w);}
 c+=moonCol.w*vec3(.5,.6,.8)*(.25+.75*cl)*(.4+.6*vn2(d.xz*3.+floor(t)));
 return c;}
)";

static const char* STATIC_VS = R"(
layout(location=0) in vec3 aP;layout(location=1) in vec3 aN;layout(location=2) in vec3 aC;layout(location=3) in float aM;
uniform mat4 uModel,uVP;uniform float uGlow;
out vec3 vW,vN,vC,vL,vLN;flat out int vM;flat out vec4 vI;
void main(){vec4 w=uModel*vec4(aP,1);vW=w.xyz;vN=mat3(uModel)*aN;vC=aC;vL=aP;vLN=aN;vM=int(aM+.5);vI=vec4(0,uGlow,0,aM-floor(aM+.5));gl_Position=uVP*w;}
)";
static const char* PROP_VS = R"(
layout(location=0) in vec3 aP;layout(location=1) in vec3 aN;layout(location=2) in vec2 aU;
uniform mat4 uModel,uVP;out vec3 vW,vN;out vec2 vU;
void main(){vec4 w=uModel*vec4(aP,1);vW=w.xyz;vN=mat3(uModel)*aN;vU=aU;gl_Position=uVP*w;}
)";
static const char* PROPDEPTH_FS = R"(
in vec2 vU;uniform vec4 uMat;layout(binding=0) uniform sampler2D tD;void main(){if(uMat.z>.5&&texture(tD,vU).a<.45)discard;}
)";
#define NFL_TANGENT "vec3 bump(vec3 n,vec3 p,vec2 u,vec3 t){t.xy=t.xy*2.-1.;t.z=sqrt(max(1.-dot(t.xy,t.xy),0.));vec3 a=dFdx(p),b=dFdy(p);vec2 c=dFdx(u),d=dFdy(u);vec3 q=cross(b,n),r=cross(n,a),T=q*c.x+r*d.x,B=q*c.y+r*d.y;float m=1./sqrt(max(max(dot(T,T),dot(B,B)),1e-20));return normalize(T*m*t.x-B*m*t.y+n*max(t.z,.05));}\n"
static const char* PROP_FS = NFL_TANGENT R"(
in vec3 vW,vN;in vec2 vU;uniform vec3 uTint;uniform vec4 uMat;
layout(binding=0) uniform sampler2D tD;layout(binding=1) uniform sampler2D tN;layout(binding=2) uniform sampler2D tM;
layout(location=0) out vec4 oA;layout(location=1) out vec4 oN;layout(location=2) out vec3 oE;
void main(){vec4 c=texture(tD,vU);if(uMat.z>.5&&c.a<.45)discard;vec3 n=normalize(vN);if(!gl_FrontFacing)n=-n;n=bump(n,vW,vU,texture(tN,vU).xyz);vec3 m=uMat.w>.5?texture(tM,vU).xyz:vec3(1);
 vec3 a=c.rgb*uTint*mix(.6,1.,m.r);float od=1.-indoor(vW),wet=od*(1.-post.w*.5)*smoothstep(.1,.9,n.y)*(1.-max(atmo.x,atmo.y));a*=1.-.35*wet;a=mix(a,vec3(.74,.79,.86),atmo.y*od*smoothstep(.35,.7,n.y+.3*(vn3(vW*9.)-.5))*.9);oA=vec4(a,m.b*uMat.x);oN=vec4(n,clamp(m.g*uMat.y*(1.-.45*wet),.05,1.));oE=vec3(0);}
)";
static const char* CHAR_VS = R"(
layout(location=0) in vec3 aP;layout(location=1) in vec3 aN;layout(location=2) in vec2 aU;layout(location=4) in uvec4 aB;layout(location=5) in vec4 aW;
layout(std430,binding=1) readonly buffer Bones{vec4 b[];};
uniform mat4 uVP;uniform int uBase;uniform float uPuff;
out vec3 vW,vN,vL;out vec2 vU;flat out vec4 vI,vJ;
void main(){int o=(gl_InstanceID+uBase)*122;vec4 r0=vec4(0),r1=vec4(0),r2=vec4(0);
 for(int k=0;k<4;k++){int j=o+int(aB[k])*3;r0+=b[j]*aW[k];r1+=b[j+1]*aW[k];r2+=b[j+2]*aW[k];}
 vec4 p=vec4(aP+aN*uPuff,1);vW=vec3(dot(r0,p),dot(r1,p),dot(r2,p));vN=vec3(dot(r0.xyz,aN),dot(r1.xyz,aN),dot(r2.xyz,aN));vL=aP;vU=aU;vI=b[o+120];vJ=b[o+121];gl_Position=uVP*vec4(vW,1);}
)";
// Infizierte: graue, schmutzige Haut, eingefallene Augen, verkrustetes Blut, Wunden, zerschlissene Kleidung
static const char* CHAR_FS = NFL_TANGENT R"(
in vec3 vW,vN,vL;in vec2 vU;flat in vec4 vI,vJ; // vI: Zufall, Treffer, Aufloesen, Blutmenge; vJ: Kleidungston rgb
uniform int uKind;uniform vec3 uMouth,uEye;
layout(binding=0) uniform sampler2D tD;layout(binding=1) uniform sampler2D tN;
layout(location=0) out vec4 oA;layout(location=1) out vec4 oN;layout(location=2) out vec3 oE;
void main(){
 vec4 t=texture(tD,vU);float s=vI.x*37.,dist=length(vW-camPos.xyz);vec3 lp=vL,c=t.rgb,e=vec3(0);float rough=.6,metal=0.;
 if(vI.z>0.&&vn3(lp*28.+s)<vI.z*1.05)discard;
 vec3 n=normalize(vN);if(!gl_FrontFacing)n=-n;float ax=abs(lp.x);
 if(uKind==1)n=bump(n,vW,vU,texture(tN,vU).xyz);
 float l=dot(c,vec3(.3,.59,.11)),n1=fbm3(lp*7.+s),n2=fbm3(lp*23.+s*1.7),n3=vn3(lp*110.);
 float mud=smoothstep(.40,.72,fbm3(lp*4.3+s*.7)*.75+n2*.35+.16*smoothstep(.75,.0,lp.y));
 vec3 mudC=vec3(.115,.085,.055)*(.6+.7*n2),blood=mix(vec3(.060,.006,.005),vec3(.018,.004,.004),n2),q=vec3(ax,lp.yz);
 float hd=0.; // Hoehe fuer kleine Vertiefungen
 if(vJ.w<-.5){ // gesunde Menschen
  if(uKind==0){c*=vec3(1.02,.96,.92)*(.86+.18*n1)*mix(vec3(1.05,1.03,1.),vec3(.30,.205,.155),vI.w);rough=.46;hd+=n3*.0005;}else if(uKind==1){c=mix(c,vec3(l),.55)*vJ.rgb*(1.05+.25*n1);rough=.82;hd+=n3*.0005;}else if(uKind==2){if(t.a<.42)discard;c*=.75+.4*vn3(vec3(lp.xz*420.,lp.y*30.));rough=.62;}else if(uKind==3)rough=.12;else rough=.4;
 }else if(uKind==0){
  vec3 g=vec3(l)*vec3(1.10,1.0,.86);c=mix(c,g,.72)*(.40+.52*n1);c=mix(c,c*vec3(.72,.80,.70),smoothstep(.45,.7,vn3(lp*9.+s*2.)));c=mix(c,c*vec3(.75,.58,.66),smoothstep(.55,.75,fbm3(lp*12.+s*3.))*.8);
  float vein=pow(1.-abs(fbm3(lp*9.+s)*2.-.94),40.);c=mix(c,vec3(.07,.075,.09),vein*.55);
  float de=length((q-vec3(uEye.x,uEye.y-.004,uEye.z))*vec3(1.,1.15,.8));c*=1.-.72*smoothstep(.034,.013,de);c=mix(c,vec3(.13,.02,.018),.55*smoothstep(.0215,.014,de));
  c=mix(c,c*.35,smoothstep(.42,.62,n2)*.5);float cr=1.-abs(2.*fbm3(lp*vec3(70.,120.,70.)+s)-.95);cr=smoothstep(.70,1.,cr)*smoothstep(7.,2.,dist);c*=1.-.30*cr;hd-=cr*.0005;c=mix(c,mudC*.8,mud*.72);rough=mix(.52,.8,mud);
  // Wunden: rohes Fleisch mit dunklem Rand
  float w=fbm3(lp*5.2+s*1.3+3.),wo=smoothstep(.655,.685,w),ri=smoothstep(.60,.655,w)*(1.-wo);c=mix(c,vec3(.075,.018,.014),ri*.85);c=mix(c,mix(vec3(.13,.014,.011),vec3(.045,.006,.006),n2*1.2),wo);rough=mix(rough,.28,wo);hd-=wo*.004;
  // Mund, Kinn und Hals blutverschmiert, Haende ebenso
  float dm=length((lp-uMouth)*vec3(1.,.72,.7)),b=smoothstep(.075,.025,dm+(n2-.5)*.07+(n1-.45)*.05)*vI.w;b=max(b,smoothstep(.60,.74,ax+(n2-.5)*.55+(n1-.5)*.35-.03)*smoothstep(.35,.6,vI.w)*step(.9,lp.y));
  float run=smoothstep(.030,.0,abs(lp.x+.012*sin(s)+.008*sin(lp.y*60.)))*step(lp.y,uMouth.y)*step(uMouth.y-.22,lp.y)*step(lp.z,0.);b=max(b,run*vI.w*.9*smoothstep(.3,.5,n2+.1));
  c=mix(c,blood,clamp(b,0.,1.)*.92);rough=mix(rough,.24,clamp(b,0.,1.)*.8);hd+=n3*.0009+n2*.0022;
 }else if(uKind==1){
  c=mix(c,vec3(l),.62)*vJ.rgb*.92;c*=.60+.80*n1;c=mix(c,mudC*1.25,mud*.62);c=mix(c,vec3(.23,.205,.18)*(.55+.7*n2),.50*smoothstep(.42,.66,fbm3(lp*vec3(5.,2.6,5.)+s*2.7)));c*=1.-.45*smoothstep(.62,.80,fbm3(lp*vec3(16.,5.,16.)+s));c=mix(c,vec3(.17,.14,.10)*(.5+n2),smoothstep(.5,.0,lp.y+.18*n1)*.65);
  float w=fbm3(lp*6.1+s*2.1),tear=smoothstep(.668,.678,w),edge=smoothstep(.630,.668,w);c*=1.-.6*edge*(1.-tear);vec3 fl=mix(vec3(.10,.085,.068)*(.5+n2),vec3(.085,.012,.010),smoothstep(.70,.74,w));c=mix(c,fl,tear);hd-=tear*.006;
  float ch=length((lp-vec3(uMouth.x,uMouth.y-.24,uMouth.z+.02))*vec3(1.,.62,.5)),b=smoothstep(.22,.05,ch+(n1-.45)*.32+(n2-.5)*.16)*vI.w;b=max(b,smoothstep(.60,.64,fbm3(lp*4.+s*4.))*vI.w*.9);c=mix(c,blood*1.15,clamp(b,0.,1.)*.88);
  rough=mix(.86,.42,clamp(b,0.,1.));hd+=n3*.0007+n2*.003;
 }else if(uKind==2){if(t.a<.42+.35*smoothstep(.45,.7,n1)*step(dist,14.))discard;c=mix(c,vec3(l)*vec3(1.05,.95,.8),.55)*(.30+.45*n1);c=mix(c,mudC*.7,mud*.4);c*=.72+.6*vn3(vec3(lp.xz*420.,lp.y*30.));rough=.84;
 }else if(uKind==3){float cw=length(vU-.5);c=mix(c,vec3(.55,.52,.44),.45)*mix(1.,.55,n1);c=mix(c,vec3(.30,.05,.03),smoothstep(.40,.65,n2)*.5);rough=.16;e=vec3(.030,.030,.024)*(1.-post.w)*vJ.w;
 }else if(uKind==4){c=c*vec3(.62,.50,.30)*(.5+.6*n1);c=mix(c,blood,smoothstep(.40,.6,n2)*.8*vI.w);rough=.3;
 }else if(uKind==5){ // Jackenaermel: grob gewebter Stoff
  float we=sin(lp.y*2600.+lp.x*1100.)*sin(lp.z*2600.-lp.x*900.);c=vJ.rgb*.15*(.75+.5*n1)*(1.+.10*we);c=mix(c,mudC*.6,mud*.35);rough=.88;hd+=we*.00012+n2*.0028+n1*.006;
 }else if(uKind==6){int gl=int(vJ.w+.5);c=gl==0?vec3(.024,.024,.026):gl==1?vec3(.115,.058,.028):gl==2?vec3(.060,.068,.038):gl==3?vec3(.23,.175,.11):gl==4?vec3(.13,.135,.14):vec3(.26,.06,.03);c*=.7+.7*n2;float se=abs(fract(lp.x*31.+lp.y*22.)-.5);c*=mix(1.,.6,smoothstep(.06,.0,se));rough=.58+.2*n2;hd+=n3*.0003+n2*.0016;
 }else{c=c*vec3(.86,.80,.76)*(.75+.35*n1)*mix(vec3(1.05,1.03,1.),vec3(.30,.205,.155),vI.w);c=mix(c,mudC*.8,mud*.35);rough=.48;hd+=n3*.0002;}
 if((uKind<3||uKind>4)&&dist<9.){vec3 dx=dFdx(vW),dy=dFdy(vW),r1=cross(dy,n),r2=cross(n,dx);float det=dot(dx,r1);vec3 gr=sign(det)*(dFdx(hd)*r1+dFdy(hd)*r2);n=normalize(abs(det)*n-gr*smoothstep(9.,4.,dist)*.8);}
 float wet=(1.-post.w)*(1.-indoor(vW));rough*=1.-(uKind==2?.05:.14)*wet;c*=1.-.2*wet;e+=vI.y*vec3(.05,.012,.008);
 oA=vec4(max(c,vec3(0)),metal);oN=vec4(n,clamp(rough,.05,1.));oE=e;}
)";
static const char* DEPTH_FS = "void main(){}\n";

static const char* GBUF_FS = R"(
in vec3 vW,vN,vC,vL,vLN;flat in int vM;flat in vec4 vI; // vI: Zufallswert, Leuchten, Treffer, Aufloesen
layout(location=0) out vec4 oA;layout(location=1) out vec4 oN;layout(location=2) out vec3 oE;
uniform float uWorldPat;layout(binding=8) uniform sampler2DArray tArrD;layout(binding=9) uniform sampler2DArray tArrN;layout(binding=10) uniform sampler2DArray tArrM;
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
 // Fotografierte Oberflaechen: eben projiziert, Farbe c gibt den Grundton vor
 int L=m<=5?m:m==23?4:m>=15&&m<=24?m-9:m==25?3:m>=31&&m<=45?m-15:-1;float ao=1.;vec3 tx=vec3(0);
 if(L>=0){const float SZ[31]=float[31](3.2,2.2,3.2,2.0,2.2,1.9,2.6,2.4,1.9,2.4,2.2,1.8,2.8,3.0,2.0,3.2,3.,2.,2.4,2.2,3.2,3.6,2.4,2.4,1.8,2.6,1.6,5.,2.,2.2,2.6);vec3 a=abs(ln),U,B;vec2 q;if(a.y>a.x&&a.y>a.z){q=lp.xz;U=vec3(1,0,0);B=vec3(0,0,1);}else if(a.x>a.z){q=lp.zy;U=vec3(0,0,1);B=vec3(0,1,0);}else{q=lp.xy;U=vec3(1,0,0);B=vec3(0,1,0);}
    vec2 u=vec2(q.x,-q.y)/SZ[L];float la=float(L);tx=texture(tArrD,vec3(u,la)).rgb;vec3 tn=vec3(texture(tArrN,vec3(u,la)).xy*2.-1.,0);tn.z=sqrt(max(1.-dot(tn.xy,tn.xy),0.));vec3 ar=texture(tArrM,vec3(u,la)).xyz;ao=ar.r;rough=ar.g;
  // zweite, gedrehte Abtastung gegen sichtbare Wiederholung auf grossen Flaechen
  if(m==0||m==21||m==2||m==31||m==33||m==42){vec2 v2=mat2(.8,.6,-.6,.8)*u*.37+.31;float k=smoothstep(.35,.65,fbm2(q*.21));tx=mix(tx,texture(tArrD,vec3(v2,la)).rgb,k*.65);}
  vec3 pn=normalize(ln*max(tn.z,.2)+(U*tn.x+B*tn.y)*1.15);vec3 v=cross(ln,n);float cs=dot(ln,n);n=cs>.9999?pn:cs<-.999?-pn:normalize(pn*cs+cross(v,pn)+v*dot(v,pn)/(1.+cs));
  if(m==23)tx=vec3(dot(tx,vec3(.333)))*1.9+.05;
  if(m<15){vec3 mean=textureLod(tArrD,vec3(u,la),9.).rgb;c*=mix(vec3(dot(tx,vec3(.333))/max(dot(mean,vec3(.333)),.02)),tx/max(mean,vec3(.02)),.6);}else c*=tx;c*=mix(.55,1.,ao);}


 // Relief: Hoehenfunktion numerisch ableiten
 float fade=exp(-dist*(m==1?.03:.10));
 if(L<0&&m<46&&m!=30&&m!=6&&m!=10&&m!=11&&m!=26&&m!=28&&m!=29&&fade>.02){
  vec3 up=abs(ln.y)<.9?vec3(0,1,0):vec3(1,0,0),T=normalize(cross(up,ln)),B=cross(ln,T);float ep=(m==7||m==8)?.004:.006;
  float h0=height(m,lp,ln),hx=height(m,lp+T*ep,ln),hy=height(m,lp+B*ep,ln);
  vec3 g=(T*(hx-h0)+B*(hy-h0))/ep;vec3 pn=normalize(ln-g*fade*(m==7?.9:.8));
  // vom lokalen in den Weltraum: gleiche Drehung wie ln -> n, fuer Welt-Geometrie identisch
  vec3 v=cross(ln,n);float cs=dot(ln,n);n=cs>.9999?pn:cs<-.999?-pn:normalize(pn*cs+cross(v,pn)+v*dot(v,pn)/(1.+cs));}
 vec2 q=planar(lp,ln);
 float big=fbm3(lp*.55+c*9.),mid=fbm3(lp*2.7);
 if(m==0||m==28||m==31){if(m==28){float wa=smoothstep(.35,.6,fbm2(q*3.));c=vec3(.42,.41,.37)*(.7+.5*mid);rough=.7;if(wa>.55)discard;}c*=.8+.4*mid;
  float pd=puddle(vW.xz)*smoothstep(.8,.95,ln.y);pd*=(1.-indoor(vW))*(1.-max(atmo.x,atmo.y));rough=mix(rough*mix(.72,.95,post.w),.035,pd);c*=mix(1.,.35,pd);
  if(pd>.01&&dist<28.){vec2 rp=vW.xz*2.6;vec2 id=floor(rp),f=fract(rp)-.5;float h=h21(id),ph=fract(t*1.3+h),r=length(f+(.3*vec2(h,fract(h*7.))-.15));
   float w=sin((r-ph*.5)*50.)*exp(-abs(r-ph*.5)*26.)*(1.-ph);n=normalize(mix(n,normalize(vec3(0,1,0)+vec3(normalize(f+1e-4)*w*.22,0).xzy),pd));}
 }else if(m==1){float ru=smoothstep(.5,.72,big*.55+mid*.5+.12*smoothstep(.8,.1,fract(lp.y/2.6)));float drip=smoothstep(.55,.9,vn2(vec2(q.x*7.,q.y*.5)))*.35;c=mix(c*(1.-drip),vec3(.115,.045,.018)*(.5+dot(tx,vec3(.8))),ru*.8);rough=mix(rough*.75,.85,ru);metal=.2*(1.-ru);
 }else if(m==2){c*=.65+.6*mid;c*=1.-.45*smoothstep(.5,.85,vn2(vec2(q.x*2.3,q.y*.22)));
 }else if(m==3||m==4){c*=.7+.5*mid;
 }else if(m==5){metal=.35;c*=.8+.4*mid;
 }else if(m>=15&&m<=25){if(m==18||m==15||m==22||m==25)c*=(.62+.6*mid)*(1.-.4*smoothstep(.5,.9,vn2(vec2(q.x*2.1,q.y*.25))));else c*=.75+.45*mid;if(m==20)metal=.3;
 }else if(m>=32&&m<=45){c*=.72+.5*mid;if(m>=34&&m<=36||m==40||m==44||m==45)c*=1.-.35*smoothstep(.5,.9,vn2(vec2(q.x*2.1,q.y*.22)));if(m==41)metal=.45;if(m==40)c*=1.35;
 }else if(m==46){float d=.8*smoothstep(.40,1.05,fbm3(lp*vec3(3.,5.,3.))+.45*smoothstep(.9,.1,lp.y));if(c.b<.045&&c.g>.05){float k=fbm3(lp*1.5+2.),k2=fbm3(lp*1.9+17.);c=mix(c,vec3(.075,.050,.026),smoothstep(.50,.53,k));c=mix(c,vec3(.018,.022,.014),smoothstep(.56,.58,k2));}c=mix(c*(.85+.2*mid),vec3(.10,.085,.065),d*.55);float ru=smoothstep(.67,.79,fbm3(lp*4.3+9.));c=mix(c,vec3(.10,.035,.012),ru);rough=mix(mix(.22,.62,d),.9,ru);metal=.25*(1.-ru)*(1.-d);
 }else if(m==47){vec2 g=vec2(2.6,3.2),id=floor(q/g),f=fract(q/g);float w=step(.14,f.x)*step(f.x,.86)*step(.22,f.y)*step(f.y,.84)*step(abs(ln.y),.5);float h=h21(id+floor(c.xy*90.));float br=step(.80,h),mu=step(abs(f.x-.5),.02);vec3 wc=mix(vec3(.018,.024,.030),vec3(.004),br);c=mix(c*(.7+.5*mid)*(1.-.3*smoothstep(.4,.9,vn2(vec2(q.x*1.7,q.y*.15)))),wc,w*(1.-mu));rough=mix(.85,mix(.10,.8,br),w);float lit=step(.965,h21(id*1.7+floor(c.zx*70.)))*w*(1.-post.w);e=lit*vec3(.9,.55,.24)*.5;
 }else if(m==50){float fl=vn3(lp*520.);c*=.93+.14*fl;rough=.13+.04*fl;metal=.12;
 }else if(m==49){vec3 an=abs(ln);vec2 k=(an.y>an.x&&an.y>an.z?lp.xz:an.x>an.z?lp.zy:lp.xy)*95.;vec2 id=floor(k),f=fract(k);float w=step(2.,mod(id.x+id.y,4.));float th=w>.5?f.y:f.x,sh=.55+.45*sin(th*3.1416);float fa=smoothstep(14.,5.,dist);c=mix(vec3(.020,.021,.023),mix(vec3(.010),vec3(.050,.052,.056),w)*sh,fa);rough=mix(.30,mix(.22,.40,w),fa);metal=.15;
 }else if(m==48){c*=(.86+.18*vn3(lp*vec3(90.,140.,90.)))*(.78+.4*fbm3(lp*1.3));rough=.8;
 }else if(m==26){c=vec3(.105,.130,.128);rough=.07+.35*smoothstep(.45,.7,mid);c+=vec3(.05,.045,.035)*smoothstep(.45,.7,mid);
 }else if(m==27){c*=.85+.3*vn3(lp*40.);rough=.52+.12*vn3(lp*900.);float ed=step(.1,vI.w);c=mix(c,c*1.7+.008,ed*.5);
 }else if(m==6){e=c*(1.+vI.y);c=vec3(0);rough=.4;
 }else if(m==7||m==8){rough=.7;c*=.6+.6*mid;
 }else if(m==30){float g=fbm3(vec3(lp.x*90.,lp.y*130.,lp.z*5.)),f=vn3(vec3(lp.x*600.,lp.y*600.,lp.z*24.));c*=(.50+.85*g)*(.85+.3*f);c=mix(c,c*vec3(1.35,1.2,1.05),step(.1,vI.w)*.6);rough=.42+.2*f; // geoeltes Schaftholz
 }else if(m==29){c*=.7+.6*mid;rough=.10+.25*vn3(lp*6.);
 }else if(m==9){ // Waffenstahl: Phosphatierung, blanke Kanten, feine Kratzer
  float ed=step(.1,vI.w),we=ed*smoothstep(.30,.62,fbm3(lp*38.+5.)),sc=smoothstep(.985,1.,vn3(lp*vec3(900,900,60)))*.5+smoothstep(.80,.86,vn3(vec3(lp.x*300.,lp.y*420.,lp.z*22.)))*.22;
  c*=.80+.35*vn3(lp*55.);c=mix(c,vec3(.30,.295,.285),clamp(we*.62+sc*.35,0.,.8));metal=mix(.72,.95,we);rough=mix(.40+.14*fbm3(lp*70.),.26,we);
 }else if(m==10){e=vec3(.15,1.,.8)*7.*vI.y;c=vec3(.02);
 }else if(m==11){vec2 w=vW.xz;float ep=.12;
  #define W(p) (fbm2(p*.35+vec2(t*.22,t*.13))*.9+fbm2(p*1.3-vec2(t*.4,-t*.2))*.16)
  float a=W(w);vec2 g=vec2(W(w+vec2(ep,0))-a,W(w+vec2(0,ep))-a)/ep;float wf=mix(.55,.26,post.w)*exp(-dist*.028);n=normalize(vec3(-g.x*wf,1,-g.y*wf));
  c=mix(vec3(.004,.010,.012),vec3(.020,.045,.050),post.w);rough=.07+.20*(1.-exp(-dist*.02));float gl=smoothstep(.62,.8,fbm2(w*.22+t*.05))*smoothstep(.55,.9,vn2(w*3.+t*.3));e=vec3(.01,.30,.24)*gl*.55;
 }else if(m==12){vec2 id=floor(q/vec2(.55,.7));vec2 f=abs(fract(q/vec2(.55,.7))-.5);float fr=step(.43,max(f.x,f.y));
  float lit=step(.93,h21(id+floor(vW.xz*.05)))*(1.-post.w);e=(1.-fr)*lit*vec3(.8,.5,.22)*.5;c=mix(vec3(.012),vec3(.05),fr);rough=mix(.12,.6,fr);
 }else if(m==13){float s=step(.5,fract((q.x+q.y)*2.2));c=mix(vec3(.02),vec3(.52,.33,.02),s)*(.5+.7*mid);rough=.5;
 }else if(m==14){rough=.55;c*=.7+.5*mid;}
 if(uWorldPat>.5&&m!=11&&m!=6){float wet=(.55*smoothstep(.2,.9,ln.y)+.25)*(1.-indoor(vW+ln*.12))*(1.-.65*post.w)*(1.-max(atmo.x,atmo.y));rough*=1.-.4*wet;c*=1.-.3*wet;}
 if(uWorldPat>.5&&atmo.y>0.&&m!=11&&m!=6){float sn=smoothstep(.45,.75,n.y+.35*(fbm3(vW*1.7)-.5))*(1.-indoor(vW+ln*.12));sn=max(sn,.55*smoothstep(.62,.72,fbm3(vW*.9))*(1.-indoor(vW+ln*.12))*step(abs(ln.y),.5));sn*=.72+.28*smoothstep(.3,.5,fbm2(vW.xz*.35));c=mix(c,vec3(.74,.79,.86)*(.86+.14*vn3(vW*40.)),sn*atmo.y);rough=mix(rough,.72,sn);metal*=1.-sn;}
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
 vec4 A=texture(tA,uv),N=texture(tN,uv);vec3 n=normalize(N.xyz),c=A.rgb,v=-V;float ro=N.w,me=A.a,ao=texture(tAO,uv).r,ind=indoor(p+n*.06),sky0=mix(1.,mix(.16,.30,post.w),ind);
 vec3 r=texture(tE,uv).rgb;
 // Himmelslicht
 vec3 amb=mix(vec3(.35,.30,.26),vec3(1.),n.y*.5+.5)*ambCol.rgb;r+=amb*c*(1.-me*.6)*ao*sky0+c*vec3(.021,.024,.030)*ind*(1.-post.w)*ao;
 vec3 F=vec3(.04)+(max(vec3(1.-ro),vec3(.04))-.04)*pow(1.-max(dot(n,v),0.),5.);
 if(ro>.10)r+=smoothstep(.10,.42,ro)*sky(reflect(V,n)*vec3(1,1,1),false)*mix(F,c,me)*ao*(1.-ro)*.9*sky0;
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
 const int N=32;float j=fract(ign(gl_FragCoord.xy)+misc.w*.618),T=1.,prev=0.;vec3 S=vec3(0);float t=camPos.w;
 float pm=hg(dot(V,moonDir.xyz),.55);vec2 rt[8];int rn=0;for(int i=0;i<12&&rn<8;i++){if(roomLo[i].w<.5)break;vec3 iv=1./(abs(V)+1e-5)*mix(vec3(-1),vec3(1),greaterThanEqual(V,vec3(0))),a=(roomLo[i].xyz-camPos.xyz)*iv,b=(roomHi[i].xyz-camPos.xyz)*iv,lo=min(a,b),hi=max(a,b);float n=max(max(lo.x,lo.y),max(lo.z,0.)),f=min(hi.x,min(hi.y,hi.z));if(f>n)rt[rn++]=vec2(n,f);}int nl=int(misc.x);int li[12],ln=0;for(int a=0;a<nl&&ln<12;a++){vec3 q=lightPos[a].xyz-camPos.xyz;float h=clamp(dot(q,V),0.,D);vec3 e=q-V*h;if(dot(e,e)<lightPos[a].w*lightPos[a].w)li[ln++]=a;}
 for(int i=0;i<N;i++){float f=(float(i)+j)/float(N);float d=D*f*f*.75+D*f*.25;float dd=d-prev;prev=d;vec3 x=camPos.xyz+V*d;
  float den=ambCol.w*exp(-max(x.y,0.)*.16)*(.35+1.3*vn3(x*.16+vec3(t*.18,0,t*.11)));
  float ind=0.;for(int k=0;k<rn;k++)if(d>rt[k].x&&d<rt[k].y)ind=1.;vec3 L=ambCol.rgb*mix(.27,.05,ind);
  vec4 s=moonVP*vec4(x,1);vec3 k=s.xyz*.5+.5;float sh=1.;if(all(greaterThan(k,vec3(0)))&&all(lessThan(k,vec3(1))))sh=texture(tMoon,k-vec3(0,0,.001));
  L+=(moonCol.rgb*1.5+moonCol.w*vec3(1,1.2,1.5))*pm*sh;
  if(flashPos.w>0.){vec3 q=x-flashPos.xyz;float l=length(q);q/=max(l,.01);float cs=dot(q,flashDir.xyz);if(cs>.86&&l<45.){vec4 g=flashVP*vec4(x,1);vec3 u=g.xyz/g.w*.5+.5;
   L+=vec3(1.,.93,.8)*flashPos.w*smoothstep(.88,.97,cs)*texture(tFlash,u-vec3(0,0,.0005))*.016/(1.+l*l*.06);}}
  for(int k=0;k<ln;k++){int a=li[k];vec3 q=lightPos[a].xyz-x;float l2=dot(q,q),R=lightPos[a].w;if(l2>R*R)continue;float w=1.-l2/(R*R);L+=lightCol[a].rgb*w*w*.05/(l2+.6);}
  float a=exp(-den*dd);S+=T*L*(1.-a)*1.0;T*=a;}
 o=vec4(S,T);}
)";

static const char* COMP_FS = R"(
in vec2 uv;out vec4 o;layout(binding=0) uniform sampler2D tH;layout(binding=1) uniform sampler2D tN;layout(binding=2) uniform sampler2D tD;layout(binding=3) uniform sampler2D tF;layout(binding=4) uniform sampler2D tA;
void main(){
 vec3 c=texture(tH,uv).rgb;float z=texture(tD,uv).r;vec3 p=worldAt(uv,z),V=p-camPos.xyz;float dist=length(V);V/=dist;vec4 N=texture(tN,uv);
 if(z<1.&&N.w<=.42){ // Spiegelung im Bildraum
  vec3 n=normalize(N.xyz),R=reflect(V,n);R.y=abs(R.y);float F=.03+.97*pow(1.-max(dot(normalize(n+vec3(0,max(n.y,0.)*1.5,0)),-V),0.),5.);vec3 rc=sky(R,false);if(p.z<44.&&atmo.x<.1)rc*=mix(.30,1.,smoothstep(.10,.42,R.y));
  float st=.18,l=st*(.3+ign(gl_FragCoord.xy));float hit=0.;vec2 hu=vec2(0);
  for(int i=0;i<44;i++){vec3 q=p+n*.03+R*l;vec4 s=viewProj*vec4(q,1);if(s.w<.05)break;vec3 k=s.xyz/s.w*.5+.5;if(any(lessThan(k.xy,vec2(0)))||any(greaterThan(k.xy,vec2(1))))break;
   float w=length(worldAt(k.xy,texture(tD,k.xy).r)-camPos.xyz),dq=length(q-camPos.xyz);
   if(w<dq&&dq-w<st*1.6+.1){float a=l-st,b=l;for(int j=0;j<5;j++){float m=(a+b)*.5;vec4 g=viewProj*vec4(p+n*.03+R*m,1);vec2 u=g.xy/g.w*.5+.5;if(length(worldAt(u,texture(tD,u).r)-camPos.xyz)<length(p+n*.03+R*m-camPos.xyz))b=m;else a=m;hu=u;}
    hit=1.;break;}
   st*=1.085;l+=st;}
  if(hit>0.){vec2 e=smoothstep(vec2(0),vec2(.12),hu)*smoothstep(vec2(0),vec2(.12),1.-hu);rc=mix(rc,min(texture(tH,hu).rgb,vec3(12)),e.x*e.y);}
  c+=rc*F*(1.-smoothstep(.10,.42,N.w));}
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
 vec3 h=vec3(h11(i*1.13+.7),h11(i*2.71+1.9),h11(i*3.37+4.1)),box=vec3(22,14,22);vec3 vel=vec3(2.2,-17.-4.*h.x,1.);if(atmo.y>.5)vel=vec3(1.4+h.x,-1.5-.9*h.y,.6*h.z);
 vec3 p=h*box+vel*camPos.w;p=mod(p-camPos.xyz+box*.5,box)-box*.5+camPos.xyz;vec3 d=normalize(vel),s=normalize(cross(d,p-camPos.xyz));float L=length(p-camPos.xyz);
 if(atmo.y>.5){vec3 u2=normalize(cross(s,p-camPos.xyz));float z2=.018+.022*h.z+L*.0012;p+=vec3(sin(camPos.w*1.3+i),0,cos(camPos.w+i*2.))*.15+u2*(q.y-.5)*z2+s*(q.x-.5)*z2;}else p+=d*(q.y-.5)*.55+s*(q.x-.5)*(.006+L*.0007);vU=q;
 float a=.035+moonCol.w*.12;vec3 f=p-flashPos.xyz;float fl=length(f);a+=flashPos.w*.045*smoothstep(.88,.97,dot(f/fl,flashDir.xyz))/(1.+fl*fl*.05);
 for(int j=0;j<int(misc.x);j++){vec3 r=lightPos[j].xyz-p;a+=dot(lightCol[j].rgb,vec3(.012))/(dot(r,r)+1.)*step(dot(r,r),lightPos[j].w*lightPos[j].w);}
 a+=post.w*.10;if(atmo.y>.5)a=a*2.+.35;if(indoor(p)>.5)a=0.;vA=min(a,.8)*smoothstep(.4,1.5,L)*smoothstep(11.,7.,L);gl_Position=p.y<0.?vec4(2,2,2,1):viewProj*vec4(p,1);}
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
layout(location=0) in vec2 aP;layout(location=1) in vec2 aU;layout(location=2) in vec4 aC;layout(location=3) in vec4 aK;layout(location=4) in vec2 aL;layout(location=5) in vec3 aQ;out vec2 vU,vL,vP;out vec4 vC;flat out vec4 vK;flat out vec3 vQ;uniform vec2 uSize;
void main(){vU=aU;vC=aC;vK=aK;vL=aL;vQ=aQ;vP=aP;gl_Position=vec4(aP.x/uSize.x*2.-1.,1.-aP.y/uSize.y*2.,0,1);}
)";
static const char* UI_FS = R"(
in vec2 vU,vL,vP;in vec4 vC;flat in vec4 vK;flat in vec3 vQ;out vec4 o;layout(binding=0) uniform sampler2D t;layout(binding=1) uniform sampler2D tI;
// vK: halbe Breite, halbe Hoehe, Eckradius, Rand (>0 Strichstaerke, <0 weicher Schatten). vK.x=0: Schrift oder Flaeche. vQ: Kreisausschnitt
void main(){vec4 c=vC;if(vK.x<=0.){if(vU.x>=0.)c.a*=texture(t,vU).r;}else{if(vU.x>=0.)c*=vec4(texture(tI,vU).rgb,1.);
 vec2 q=abs(vL)-vK.xy+vK.z;float d=length(max(q,0.))+min(max(q.x,q.y),0.)-vK.z;if(vK.w>0.)d=abs(d+vK.w*.5)-vK.w*.5;
 if(vK.w<0.){float s=clamp(.5-d/(-2.*vK.w),0.,1.);c.a*=s*s*(3.-2.*s);}else c.a*=clamp(.5-d,0.,1.);}
 if(vQ.z>0.)c.a*=clamp(.5-(length(vP-vQ.xy)-vQ.z),0.,1.);o=c;}
)";
}
