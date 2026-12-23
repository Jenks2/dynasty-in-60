// Dynasty in 60 procedural b-roll. usage: broll SCENE FRAME0 FRAME1 STEP > rgb24
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#define W 1080
#define H 1920
#define FPS 30
#define DUR 5.f
#define PI 3.14159265f
typedef struct{float x,y,z;}V;
static inline V v3(float x,float y,float z){V a={x,y,z};return a;}
static inline V add(V a,V b){return v3(a.x+b.x,a.y+b.y,a.z+b.z);}
static inline V sub(V a,V b){return v3(a.x-b.x,a.y-b.y,a.z-b.z);}
static inline V mul(V a,float s){return v3(a.x*s,a.y*s,a.z*s);}
static inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static inline V nrm(V a){return mul(a,1.f/sqrtf(dot(a,a)+1e-12f));}
static inline float cl(float x,float a,float b){return x<a?a:x>b?b:x;}
static inline float ss(float a,float b,float x){x=cl((x-a)/(b-a),0,1);return x*x*(3-2*x);}
static inline float mx(float a,float b,float t){return a+(b-a)*t;}
static inline float fr(float x){return x-floorf(x);}
static inline float h1(int n){unsigned x=(unsigned)n*374761393u+668265263u;x=(x^(x>>13))*1274126177u;x^=x>>16;return (x&0xffffff)/16777216.f;}
static inline float h2(int a,int b){return h1(a*7919+b*104729);}
static inline float vn(float x,float y){int i=floorf(x),j=floorf(y);x-=i;y-=j;x=x*x*(3-2*x);y=y*y*(3-2*y);
 return mx(mx(h2(i,j),h2(i+1,j),x),mx(h2(i,j+1),h2(i+1,j+1),x),y);}
static float fbm(float x,float y){float s=0,a=.5;for(int i=0;i<4;i++){s+=a*vn(x,y);float t=x*1.6f+y*1.2f;y=-x*1.2f+y*1.6f+7;x=t+3;a*=.5f;}return s;}
static inline float seg(float px,float py,float ax,float ay,float bx,float by){px-=ax;py-=ay;bx-=ax;by-=ay;float h=cl((px*bx+py*by)/(bx*bx+by*by),0,1);px-=h*bx;py-=h*by;return sqrtf(px*px+py*py);}
static inline float box(float x,float y,float hw,float hh,float r){x=fabsf(x)-hw+r;y=fabsf(y)-hh+r;float ax=x>0?x:0,ay=y>0?y:0;return sqrtf(ax*ax+ay*ay)+fminf(fmaxf(x,y),0)-r;}
#define RED(k) v3(1.0f*(k),.010f*(k),.012f*(k))
static float T,PH; // time, phase 0..2pi

/* ---------- football ---------- */
#define BA .95f
#define BB .525f
static float ballsd(V p,int det){ // axis x
 float rho=sqrtf(p.y*p.y+p.z*p.z),x=fabsf(p.x);
 float d=(BA*BA-BB*BB)/(2*BB),R=BB+d;
 float s;{float q=rho+d; float L=sqrtf(x*x+q*q); s=L-R; if(rho*0+x*d-(rho+d)*0>BA*q && 1){float a=x-BA;s=sqrtf(a*a+rho*rho);} }
 s-=.05f;
 if(det&&s<.08f){
  float phi=atan2f(p.z,p.y),a=phi*rho;
  float sm=fabsf(fr(phi/(PI/2)+.5f)-.5f)*(PI/2)*rho; // seams
  s+=.012f*expf(-sm*sm/.00012f)*ss(1.,.9,x);
  // laces
  float lz=1e3; 
  if(fabsf(phi)<1&&x<.5f){ float b=fabsf(fr(p.x/.098f+.5f)-.5f)*.098f; float cr=fmaxf(b-.017f,fabsf(a)-.115f); if(x>.40f)cr=1; float ln=fmaxf(fabsf(fabsf(a)-.028f)-.012f,x-.41f); lz=fminf(cr,ln);}
  s-=.026f*ss(.012f,-.008f,lz);
  if(det>1&&lz>.01f){ // pebble
   float u=p.x*150+2.2f*vn(p.x*30,phi*17),v=phi*78+2.2f*vn(p.x*29+40,phi*17);float c1=(cosf(u)+cosf(u*.5f+v*.866f)+cosf(u*.5f-v*.866f))/3;s-=.0021f*ss(-.4f,.5f,c1)*ss(.90f,.62f,x);}
 }
 return s;}
typedef struct{V c;float a;}CA;
static V rot(V p,const float*m){return v3(m[0]*p.x+m[1]*p.y+m[2]*p.z,m[3]*p.x+m[4]*p.y+m[5]*p.z,m[6]*p.x+m[7]*p.y+m[8]*p.z);}
static V rott(V p,const float*m){return v3(m[0]*p.x+m[3]*p.y+m[6]*p.z,m[1]*p.x+m[4]*p.y+m[7]*p.z,m[2]*p.x+m[5]*p.y+m[8]*p.z);}
// m: rows = local axes in world
static void frame(V ax,float spin,float*m){ax=nrm(ax);V up=fabsf(ax.y)>.95?v3(0,0,1):v3(0,1,0);V b=nrm(sub(up,mul(ax,dot(up,ax))));V c=v3(ax.y*b.z-ax.z*b.y,ax.z*b.x-ax.x*b.z,ax.x*b.y-ax.y*b.x);
 float s=sinf(spin),k=cosf(spin);V y=add(mul(b,k),mul(c,s)),z=add(mul(b,-s),mul(c,k));
 float t[9]={ax.x,ax.y,ax.z,y.x,y.y,y.z,z.x,z.y,z.z};memcpy(m,t,sizeof t);}
static CA ball(float px,float py,V pos,float sc,const float*m,float expo){ // cam at origin looking +z, f=1.6
 CA o={{0,0,0},0};V rd=nrm(v3(px,py,1.6f));float b=dot(rd,pos),c=dot(pos,pos)-sc*sc*1.12f,D=b*b-c;if(D<0)return o;D=sqrtf(D);
 float t=(b-D)/1.f;V ro=mul(rot(mul(pos,-1),m),1/sc),ld=rot(rd,m);t/=sc;float te=(b+D)/sc;float md=1e3;int hit=0;
 for(int i=0;i<70&&t<te;i++){float d=ballsd(add(ro,mul(ld,t)),1);if(d<md)md=d;if(d<.0012f){hit=1;break;}t+=d*.85f;}
 float pxs=2.2f/H*t/1.6f;float cov=hit?1:ss(pxs*1.2f,0,md);if(cov<=0)return o;
 V p=add(ro,mul(ld,t));float e=.0022f;
 float d0=ballsd(p,2);V n=nrm(v3(ballsd(add(p,v3(e,0,0)),2)-d0,ballsd(add(p,v3(0,e,0)),2)-d0,ballsd(add(p,v3(0,0,e)),2)-d0));
 float rho=sqrtf(p.y*p.y+p.z*p.z),phi=atan2f(p.z,p.y),a=phi*rho,x=fabsf(p.x);
 V alb=v3(.30f,.085f,.035f);float g=vn(p.x*9,phi*7);alb=mul(alb,.75f+.5f*g);float white=0;
 if(fabsf(phi)<1&&x<.5f){float bb=fabsf(fr(p.x/.098f+.5f)-.5f)*.098f;float cr=fmaxf(bb-.017f,fabsf(a)-.115f);if(x>.40f)cr=1;float ln=fmaxf(fabsf(fabsf(a)-.028f)-.012f,x-.41f);white=ss(.007f,-.002f,fminf(cr,ln));}
 float st=ss(.045f,.037f,fabsf(x-.66f))*ss(PI/2+.02f,PI/2-.02f,fabsf(phi));
 white=fmaxf(white,st*.92f);
 alb=v3(mx(alb.x,.85f,white),mx(alb.y,.83f,white),mx(alb.z,.8f,white));
 V N=rott(n,m),vw=mul(rd,-1);
 V L1=nrm(v3(-.45f,.8f,-.65f)),L2=nrm(v3(.9f,.15f,.45f)),L3=nrm(v3(-.9f,-.1f,.5f));
 float dl=fmaxf(dot(N,L1),0),ao=.55f+.45f*N.y;
 V hf=nrm(add(L1,vw));float sp=powf(fmaxf(dot(N,hf),0),38)*.55f+powf(fmaxf(dot(N,hf),0),8)*.10f;
 float r2=fmaxf(dot(N,L2),0),r3=fmaxf(dot(N,L3),0),fre=powf(1-fmaxf(dot(N,vw),0),2.5f);
 V col=mul(alb,dl*1.75f+.07f*ao);col=add(col,mul(v3(1,.95f,.9f),sp));
 col=add(col,v3((r2*1.3f+r3*.9f)*(alb.x*1.6f+.1f)+fre*(r2+r3+.25f)*1.8f,fre*.05f*(r2+r3),fre*.04f*(r2+r3)));
 o.c=mul(col,expo);o.a=cov;return o;}

/* ---------- stadium set ---------- */
// px in [-.5625,.5625], py [-1,1] up
static V stadium(float px,float py,float hor,float dolly,float beam,float bright){
 V c=v3(.004f,.004f,.005f);
 float fx=cosf(PH)*.18f,fy=sinf(PH)*.18f;
 float fog=fbm(px*3+fx+dolly*.2f,py*3.2f+fy),fog2=fbm(px*6-fy+9,py*5+fx+4);
 if(py>hor){
  float y=py-hor;
  float smoke=fbm(px*2.2f-fx,py*2.f+fy+20);c=add(c,mul(v3(.030f,.028f,.030f),smoke*smoke*2.2f));
  // bowl: rows of crowd
  float rim=.30f+.55f*px*px; float bowl=ss(rim+.004f,rim-.004f,y);
  if(bowl>0){float v=y/rim; V b=v3(.012f,.010f,.011f);
   float row=v*26;int ri=floorf(row);float cx=(px*(1.f+.35f*(1-v)))*150;int ci=floorf(cx);
   float r=h2(ri,ci+500);float dx=fr(cx)-.5f,dy=fr(row)-.5f;float dt=expf(-(dx*dx+dy*dy)*14);
   float aisle=ss(.04f,.08f,fabsf(fr(px*7+.5f)-.5f));
   b=add(b,mul(r>.72f?v3(.30f,.02f,.018f):v3(.055f,.045f,.047f),dt*r*aisle*(.4f+.6f*v)));
   // phone flashes
   float tw=h2(ci,ri+77);if(tw>.985f){float k=powf(fmaxf(0,sinf(PH*(1+(int)(r*4))+tw*4000)),24);b=add(b,mul(v3(1,.95f,.9f),dt*k*1.3f));}
   float led=expf(-powf((v-.52f)/.018f,2));b=add(b,RED(led*(.55f+.25f*sinf(px*30-PH*2))));
   float top=expf(-powf((v-.985f)/.012f,2));b=add(b,mul(v3(.5f,.48f,.46f),top*.25f));
   c=add(mul(c,1-bowl),mul(b,bowl));}
 }else{
  float z=.16f/(hor-py+.0025f),x=px*z*1.0f;float wz=z+dolly;float aa=z*z*.0075f+.004f;
  float turf=vn(x*160,wz*70)*.6f+vn(x*420,wz*160)*.4f;turf=mx(turf,.5f,ss(.6f,2.f,z));
  float stripe=(fr(wz*.5f)<.5f)?1:.72f;float lt=expf(-z*.22f)*(1.f-.45f*fabsf(px));
  V t=mul(v3(.036f,.038f,.037f),(turf*1.7f+.12f)*stripe*(.35f+lt));
  float wear=.62f+.55f*turf;
  float yl=fabsf(fr(wz+.5f)-.5f);float ln=ss(.022f+aa,.022f-aa*.3f,yl)*ss(5.2f,1.f,z);
  float hx=fabsf(fabsf(x)-.33f);float hz=fabsf(fr(wz*5+.5f)-.5f)/5;ln=fmaxf(ln,ss(.03f+aa*.4f,.03f-aa*.4f,hx)*ss(.010f+aa,.010f-aa*.3f,hz)*ss(4.f,.6f,z));
  t=add(t,mul(v3(.50f,.49f,.48f),ln*wear*(.25f+lt*.75f)));
  t=add(t,RED(.20f*ss(.35f,3.f,z)*(.5f+fog)));
  c=t;}
 // red fog bank hugging horizon
 float dy=(py-hor-.03f);float bank=expf(-dy*dy/(dy>0?.030f:.012f))*ss(.28f,.78f,fog*.65f+fog2*.45f);
 c=add(c,RED(bank*.95f*bright));c=add(c,v3(.10f*bank*bank,.012f*bank*bank,.01f*bank*bank));
 // lamps + beams
 for(int s=-1;s<=1;s+=2){
  float lx=s*.475f,ly=.62f;float ux=(px-lx),uy=(py-ly);float sk=uy-s*ux*-.28f; float gx=ux/.030f,gy=sk/.030f;
  int ix=floorf(gx+2.5f),iy=floorf(gy+2);
  float fl=.92f+.08f*sinf(PH*3+s);
  if(ix>=0&&ix<5&&iy>=0&&iy<4){float a=fr(gx+2.5f)-.5f,b=fr(gy+2)-.5f;float d=a*a+b*b;c=add(c,mul(v3(1.5f,1.45f,1.4f),expf(-d*16)*fl*bright));}
  float dg=sqrtf(ux*ux+sk*sk*1.3f);c=add(c,mul(v3(1,.96f,.93f),(.022f/(dg*dg*3+.035f)*.35f+.05f*expf(-dg*5))*fl*bright));
  c=add(c,mul(v3(.9f,.85f,.82f),.09f*expf(-fabsf(uy)*60)*expf(-fabsf(ux)*4.f)*bright));
  // mast
  float ms=fabsf(ux-s*.03f);if(py<ly-.06f&&py>hor+.2f)c=add(c,mul(v3(.05f,.05f,.05f),ss(.004f,.001f,ms)));
  if(beam>0)for(int k=0;k<3;k++){float an=-PI/2 - s*(.30f+.25f*k)+.20f*sinf(PH*(k==1?2:1)+k*2.1f+s*.9f);float dx=cosf(an),dyy=sinf(an);float al=ux*dx+uy*dyy,cr=fabsf(-ux*dyy+uy*dx);
    if(al>0){float w=.012f+al*.085f;float bm=expf(-cr*cr/(w*w))*expf(-al*1.05f)*(.65f+.7f*fog2);c=add(c,mul(k==1?v3(1.f,.22f,.19f):v3(.95f,.92f,.9f),bm*beam*.20f));}}
 }
 return c;}
static V embers(float px,float py,float amt){V c={0,0,0};
 for(int L=0;L<3;L++){float s=5+L*4;int n=1+L%2,per=5+2*L;float y=py*s*.5f-T/DUR*per;int iy=(int)floorf(y)%per;if(iy<0)iy+=per;float x=px*s+.35f*sinf(PH*n+iy*2.3f);int k=iy;float rx=h2(k,floorf(x)+L*91),ry=h2(k+300,floorf(x)+L*57);
  if(rx>.72f){float dx=fr(x)-.2f-.6f*ry,dy=(fr(y)-.5f)*2;float d=dx*dx+dy*dy;c=add(c,v3(1.f*expf(-d*900)*1.2f+.35f*expf(-d*90),.22f*expf(-d*900),.08f*expf(-d*900)));}}
 return mul(c,amt);}

static V sceneA(float px,float py){V c=stadium(px,py,-.30f,T/DUR*2.f,1.f,1.f);return add(c,embers(px,py,.55f));}

static float M[9];static V BP;static float BS;
static V sceneB(float px,float py){
 float fx=cosf(PH)*.2f,fy=sinf(PH)*.2f;float f=fbm(px*2.6f+fx,py*2.2f+fy),g=fbm(px*5-fy+5,py*4.5f+fx);
 float cy=py+.02f;float r=sqrtf(px*px+cy*cy);
 V c=v3(.005f,.005f,.006f);float fog=ss(.25f,.8f,f*.6f+g*.5f);
 c=add(c,RED(fog*(.50f*expf(-r*r*3.2f)+.06f)));c=add(c,mul(v3(.05f,.048f,.05f),fog*ss(-.2f,1,py)*.6f));
 // radial light rays
 float an=atan2f(cy,px);float ry=vn(cosf(an)*5+20,sinf(an)*5+20+.6f*sinf(PH))*vn(cosf(an)*11+50+.6f*cosf(PH),sinf(an)*11+50);c=add(c,RED(ry*.42f*expf(-r*1.6f)*ss(.1f,.45f,r)));
 // ring echoing the logo
 float rg=fabsf(r-.50f);float seam=.55f+.45f*sinf(an*2-PH*2);c=add(c,RED((ss(.0065f,.003f,rg)*1.1f+.10f*expf(-rg*22))*seam));
 V a={0,0,0};float al=0;for(int s=0;s<2;s++){CA b=ball(px+(s-.5f)*.00052f,py+(s-.5f)*.0005f,BP,BS,M,1.f);a=add(a,mul(b.c,b.a*.5f));al+=b.a*.5f;}
 c=add(mul(c,1-al),a);return add(c,embers(px,py,.8f));}

static V sceneC(float px,float py){
 float an=.42f;float u=px*cosf(an)+py*sinf(an),v=-px*sinf(an)+py*cosf(an);
 float f=fbm(u*1.6f+cosf(PH)*.3f,v*4+sinf(PH)*.3f);V c=v3(.006f,.004f,.005f);c=add(c,RED(.22f*f*f*ss(.95f,.0f,fabsf(v))));
 float boost=1+1.4f*expf(-powf((T-2.5f)/.45f,2));
 for(int L=0;L<4;L++){float N=9+L*9.f;float vv=v*N+L*3.3f;for(int o=-1;o<=1;o++){int k=floorf(vv)+o;float r=h2(k,L*31+3),r2=h2(k,L*17+9),r3=h2(k,L*13+5);if(r<.30f)continue;
   float d=(vv-(k+.2f+.6f*r2))/N;int n=(int)(2+L+r3*3);float len=.35f+.9f*r2;float P=3.2f;float s=fr((u+1.6f)/P-n*T/DUR+r)*P; // s: distance behind... head at s->0
   float q=P-s; // distance from head backwards
   float hd=ss(0,.02f,q)*expf(-q/len*2.2f);float w=(.0016f+.0042f*r3*(L<2?1.6f:.7f));float tp=sqrtf(ss(0,.16f,q));float core=expf(-d*d/(w*w*(.05f+.95f*tp))),gl=expf(-fabsf(d)/(w*(.6f+4.f*tp)))*tp*tp;
   float I=hd*(.35f+.75f*r)*boost;float hot=expf(-q*9);
   c=add(c,v3(I*(core*1.3f+gl*.42f),I*(core*(.10f+.75f*hot)+gl*.018f),I*(core*(.08f+.7f*hot)+gl*.015f)));}}
 // shockwave wipe
 float sw=(T-2.05f)/.9f;if(sw>0&&sw<1){float x=u-mx(-1.5f,1.5f,sw);float e=sinf(sw*PI);float b=expf(-x*x/.0011f)*1.5f+(x<0?expf(x*3.8f)*.45f:expf(-x*14)*.4f);float br=.75f+.5f*vn(v*24,T*30);c=add(c,v3(b*e*br,(expf(-x*x/.0006f)*1.1f+.03f*b)*e*br,(expf(-x*x/.0006f)*1.0f+.025f*b)*e*br));}
 return add(c,embers(px,py,.5f));}

static float noiseLine(float x,float seed){ // x periodic scroll w/ sin sums
 return .5f+.17f*sinf(x*2.1f-PH+seed)+.11f*sinf(x*4.7f+PH+seed*2)+.06f*sinf(x*9.1f-2*PH+seed*3);}
static V sceneD(float px,float py){
 // tilted screen wall
 float ry=.20f*sinf(PH),rx=-.10f+.03f*cosf(PH);
 V c=v3(.005f,.005f,.006f);float f=fbm(px*2.4f+cosf(PH)*.2f,py*2+sinf(PH)*.2f);c=add(c,RED(.16f*f*f*(1.1f-py*.3f)));
 // back grid of dots
 {float a=fr(px*22)-.5f,b=fr(py*22-T/DUR*2)-.5f;c=add(c,RED(.20f*expf(-(a*a+b*b)*120)*(.4f+f)));}
 V rd=v3(px,py,2.2f);V n=v3(sinf(ry)*cosf(rx),sinf(rx),cosf(ry)*cosf(rx));float t=2.2f*n.z/dot(rd,n);V p=mul(rd,t);p.z-=2.2f;
 V ax=v3(cosf(ry),0,-sinf(ry));V ay=v3(-sinf(ry)*sinf(rx),cosf(rx),-cosf(ry)*sinf(rx));float x=dot(p,ax),y=dot(p,ay);
 const float aa=.0014f;
 struct{float cx,cy,w,h;}P[5]={{0,.42f,.485f,.24f},{-.2475f,-.06f,.2375f,.21f},{.2475f,-.06f,.2375f,.21f},{-.2475f,-.52f,.2375f,.21f},{.2475f,-.52f,.2375f,.21f}};
 for(int i=0;i<5;i++){float X=x-P[i].cx,Y=y-P[i].cy,w=P[i].w,h=P[i].h;float d=box(X,Y,w,h,.018f);
  c=add(c,RED(.10f*expf(-fmaxf(d,0)*26)*(d>0)));
  if(d<aa){float in=ss(aa,-aa,d);V b=v3(.013f,.011f,.013f);b=add(b,RED(.035f*ss(-h,h,Y)));
   float bd=fabsf(d+.002f);b=add(b,RED(ss(.0030f,.0012f,bd)*.75f+.10f*expf(-bd*70)));
   // header bar
   b=add(b,RED(ss(aa,-aa,box(X+w*.62f,Y-h+.030f,w*.28f,.0055f,.005f))*.95f));
   b=add(b,mul(v3(.5f,.5f,.5f),ss(aa,-aa,box(X-w*.80f,Y-h+.030f,w*.09f,.0035f,.003f))*.5f));
   float gy=fabsf(fr((Y+h)/.07f+.5f)-.5f)*.07f;if(Y<h-.05f&&Y>-h+.03f&&fabsf(X)<w-.03f&&i!=3)b=add(b,mul(v3(.07f,.06f,.065f),ss(.0016f,.0004f,gy)));
   if(i==0){float lx=X/w;if(fabsf(lx)<.94f){for(int k=1;k>=0;k--){float sd=k?2.2f:0;float base=-h+.05f;float amp=(2*h-.13f)*(k?.75f:1);float fy=base+amp*(noiseLine(X*4.6f,sd)+(k?0:.10f*lx));float e=.002f;float fy2=base+amp*(noiseLine((X+e)*4.6f,sd)+(k?0:.10f*(X+e)/w));float sl=(fy2-fy)/e;float dl=fabsf(Y-fy)/sqrtf(1+sl*sl);
      if(k){b=add(b,mul(v3(.45f,.45f,.46f),ss(.0032f,.0014f,dl)));}
      else{if(Y<fy&&Y>base-.02f)b=add(b,RED(.30f*ss(-.30f,0,Y-fy)));b=add(b,v3(1.25f*ss(.0062f,.0030f,dl)+.5f*expf(-dl*60),.16f*ss(.0045f,.001f,dl)+.02f*expf(-dl*60),.13f*ss(.0045f,.001f,dl)));
       for(int q=-3;q<=3;q++){float qx=q*.135f;float qy=base+amp*(noiseLine(qx*4.6f,0)+.10f*qx/w);float r=sqrtf((X-qx)*(X-qx)+(Y-qy)*(Y-qy));b=add(b,mul(v3(1.1f,1.05f,1.f),ss(.0095f,.0075f,r)));b=add(b,RED(.5f*expf(-r*55)));}}}}}
   else if(i==1||i==2){int nb=6;float g=(2*w-.06f)/nb;float q=(X+w-.03f)/g;int k=floorf(q);if(k>=0&&k<nb){float hh=(.30f+.50f*(k+1)/nb*(i==1?1:.55f)+.17f*sinf(PH*(1+k%2)+k*1.7f+i*2)+(i==2?.14f*h1(k+4):0));hh=cl(hh,.08f,1)*(2*h-.13f);float bx=(fr(q)-.5f)*g;float by=Y-(-h+.035f);float db=box(bx,by-hh*.5f,g*.31f,hh*.5f,.005f);float m=ss(aa,-aa,db);int wh=(i==1)?(k==5):(k==2);float gr=.35f+.65f*cl(by/hh,0,1);
      b=add(mul(b,1-m),mul(wh?v3(.92f,.9f,.88f):v3(.95f,.045f,.035f),m*gr));b=add(b,RED(.10f*expf(-fmaxf(db,0)*60)));}}
   else if(i==3){float r=sqrtf(X*X+(Y+.012f)*(Y+.012f));float th=fr(atan2f(X,Y+.012f)/(2*PI)+1);float val=.68f+.16f*sinf(PH);float rg=fabsf(r-.118f)-.020f;float m=ss(aa,-aa,rg);float on=ss(val+.003f,val-.003f,th);b=add(b,mul(v3(.10f,.09f,.10f),m*(1-on)));b=add(b,RED(m*on*(.5f+.6f*th/val)));b=add(b,RED(.12f*expf(-fmaxf(rg,0)*50)));
     // football icon in ring
     float bx=(X*.8f+(Y+.012f)*.6f),by=(-X*.6f+(Y+.012f)*.8f);float dd=.05f,R=.095f;float vs=sqrtf(bx*bx+(fabsf(by)+R-.036f)*(fabsf(by)+R-.036f))-R;(void)dd;b=add(b,mul(v3(.9f,.88f,.86f),ss(aa,-aa,vs)*(1-ss(.0035f,.0015f,fabsf(by))*ss(.036f,.034f,fabsf(bx))*1.f)*(1-ss(.0032f,.0016f,fabsf(fr(bx/.015f)-.5f)*.015f)*ss(.032f,.030f,fabsf(bx))*ss(.012f,.010f,fabsf(by)))));}
   else{for(int k=0;k<5;k++){float yy=h-.085f-k*.068f;float len=(.88f-.13f*k+.09f*sinf(PH*(1+k%2)+k*1.3f))*(2*w-.10f);float bg=ss(aa,-aa,box(X+.0f,Y-yy,w-.05f,.013f,.012f));b=add(b,mul(v3(.05f,.045f,.05f),bg));float fg=ss(aa,-aa,box(X+w-.05f-len*.5f,Y-yy,len*.5f,.013f,.012f));V cc=k==0?v3(.92f,.9f,.88f):RED(1.05f-.14f*k);b=add(mul(b,1-fg),mul(cc,fg*(.55f+.45f*cl((X+w)/(2*w),0,1))));}}
   // moving scan sheen
   float sh=fr((x+y*.35f)*.4f-T/DUR+.5f);b=add(b,mul(v3(.10f,.06f,.06f),expf(-powf((sh-.5f)/.045f,2))));
   c=add(mul(c,1-in),mul(b,in));}}
 return add(c,embers(px,py,.45f));}

/* touchdown */
typedef struct{float x,y,r,w,h,sh;V c;}CF;static CF cf[420];static int ncf;
static float flash;static int ballfront;
static V sceneE(float px,float py){
 float z=1+.05f*T/DUR;px/=z;py=(py+.1f)/z-.1f;
 V c=stadium(px,py,-.50f,0,.55f,1.f+flash*.5f);
 // burst rays behind uprights
 float cx=px,cy=py-.22f,r=sqrtf(cx*cx+cy*cy),an=atan2f(cy,cx);
 float ry=ss(.35f,.75f,vn(cosf(an)*6+20+T*.25f,sinf(an)*6+20))*.6f+ss(.4f,.8f,vn(cosf(an)*13+50,sinf(an)*13+50-T*.3f))*.5f;float on=ss(.85f,1.15f,T);
 c=add(c,RED(on*ry*(.36f+.5f*flash)*expf(-r*1.25f)));c=add(c,v3(on*.30f*expf(-r*r*7),on*.018f*expf(-r*r*7),on*.015f*expf(-r*r*7)));
 c=add(c,mul(v3(1,.75f,.68f),flash*.85f*expf(-r*3.2f)));
 float rr=(T-1.0f)*1.1f;if(rr>0){float q=fabsf(r-rr);c=add(c,RED(.9f*expf(-q*q/.0006f)*expf(-rr*2.2f)));}
 CA b=ball(px,py,BP,BS,M,1.15f);
 if(!ballfront&&b.a>0)c=add(mul(c,1-b.a),mul(b.c,b.a));
 // goalpost
 const float bx=.30f,by=-.16f,top=.80f,rad=.0125f;
 float S[4][5]={{0,-.53f,0,by,.019f},{-bx,by,bx,by,rad*1.15f},{-bx,by,-bx,top,rad},{bx,by,bx,top,rad}};
 for(int i=0;i<4;i++){float d=seg(px,py,S[i][0],S[i][1],S[i][2],S[i][3]);float R=S[i][4];
  float gl=expf(-fmaxf(d-R,0)*48);c=add(c,v3(.10f*gl,.045f*gl,.008f*gl));
  float m=ss(R+.0011f,R-.0011f,d);if(m>0){float k=(i==1)?(py-by)/R:(px-S[i][0])/R;k=cl(k,-1,1);float nz=sqrtf(1-k*k*.98f);float side=(i==1)?k:-k*(px<0||i==0?1.f:-1.f);
   float df=.16f+.75f*fmaxf(0,.55f*side+.75f*nz);float spc=powf(fmaxf(0,.45f*side+.89f*nz),40);float rim=powf(1-nz,2.f);
   V g=v3(.95f*df+spc*.8f+rim*.9f,.60f*df+spc*.75f+rim*.05f,.045f*df+spc*.5f+rim*.03f);
   if(i==0){float pad=ss(-.30f,-.305f,py);g=add(mul(g,1-pad),mul(RED(df),pad));}
   c=add(mul(c,1-m),mul(g,m));}}
 if(ballfront&&b.a>0)c=add(mul(c,1-b.a),mul(b.c,b.a));
 return add(c,embers(px,py,.4f));}
static void confetti(void){ncf=0;float t=T-1.0f;if(t<0)return;
 for(int i=0;i<420;i++){float a=h1(i*5+1),b=h1(i*5+2),c=h1(i*5+3),d=h1(i*5+4),e=h1(i*5+5);
  float dep=.55f+1.0f*c*c; // size
  float side=(i&1)?1:-1;float x0=side*.62f,y0=-.45f;float vx=-side*(.25f+1.35f*a),vy=1.7f+2.1f*b;float dr=2.1f;float k=(1-expf(-dr*t))/dr;
  float x=x0+vx*k+.05f*sinf(t*(1.5f+2*d)+e*6)*fminf(t,1),y=y0+vy*k-(.20f+.12f*d)*t*ss(.2f,1.4f,t);
  if(i>=260){x=(a-.5f)*1.3f+.05f*sinf(t*2+e*6);y=1.15f+b*1.3f-(.42f+.2f*d)*t;}
  if(y<-1.1f||y>1.1f)continue;
  CF*q=&cf[ncf++];q->x=x;q->y=y;q->r=e*6.28f+t*(d-.5f)*7;float fl=cosf(t*(5+6*a)+e*9);q->w=.0125f*dep;q->h=.0075f*dep*(.18f+.82f*fabsf(fl));q->sh=.45f+.65f*fabsf(fl);
  q->c=e<.5f?v3(.95f,.04f,.035f):e<.82f?v3(.9f,.88f,.86f):v3(.95f,.62f,.10f);}}

/* ---------- text + cards (scenes F-J) ---------- */
static float GL[6][512][512];
static float glyph(int g,float x,float y){float u=(x+1)*256-.5f,v=(1-y)*256-.5f;u=cl(u,0,510);v=cl(v,0,510);int i=u,j=v;u-=i;v-=j;return mx(mx(GL[g][j][i],GL[g][j][i+1],u),mx(GL[g][j+1][i],GL[g][j+1][i+1],u),v);}
static V over(V c,V k,float a){return add(mul(c,1-a),mul(k,a));}
static V backdrop(float px,float py,V tint,float k){float f=fbm(px*2.4f+cosf(PH)*.2f,py*2+sinf(PH)*.2f),g=fbm(px*5-sinf(PH)*.2f+5,py*4.5f+cosf(PH)*.2f);float fog=ss(.25f,.8f,f*.6f+g*.5f);float r2=px*px+py*py;
 V c=v3(.005f,.005f,.006f);c=add(c,mul(tint,fog*k*(.42f*expf(-r2*2.6f)+.07f)));return add(c,mul(v3(.04f,.038f,.04f),fog*ss(-.2f,1,py)*.5f));}
static float iconball(float x,float y){float c=.8f,s=.6f;float bx=x*c+y*s,by=-x*s+y*c;float R=1.9f*.05f;return sqrtf(bx*bx+(fabsf(by)+R-.036f)*(fabsf(by)+R-.036f))-R;}
static float star(float x,float y,float r){float a=fr((atan2f(x,y))/(2*PI/5)+.5f)-.5f;a=fabsf(a)*2*PI/5;float q=sqrtf(x*x+y*y);float X=q*cosf(a),Y=q*sinf(a);
 float ax=r,ay=0,bx=r*.42f*cosf(PI/5),by=r*.42f*sinf(PI/5);float ex=bx-ax,ey=by-ay;return ((X-ax)*-ey+(Y-ay)*ex)/-sqrtf(ex*ex+ey*ey);}
// kind 0 red card, 1 white card, 2 rookie. Card half size .19 x .27
static CA card(float px,float py,V pos,float yaw,float pitch,float sc,int kind){CA o={{0,0,0},0};
 float cy=cosf(yaw),sy=sinf(yaw),cp=cosf(pitch),sp=sinf(pitch);V ax=v3(cy,0,-sy),ay=v3(-sy*sp,cp,-cy*sp),n=v3(sy*cp,sp,cy*cp);
 V rd=v3(px,py,2.2f);float dn=dot(rd,n);if(fabsf(dn)<.02f)return o;float t=dot(pos,n)/dn;if(t<=0)return o;V p=sub(mul(rd,t),pos);float x=dot(p,ax)/sc,y=dot(p,ay)/sc;int back=dn<0;if(back)x=-x;
 const float w=.19f,h=.27f;float aa=.0012f*fmaxf(1,.35f*fabsf(2.2f/dn)*t);float d=box(x,y,w,h,.02f);if(d>aa)return o;o.a=ss(aa,-aa,d);
 V c;int red=kind!=1;V main=red?v3(.62f,.012f,.014f):v3(.70f,.68f,.66f);V ink=red?v3(.92f,.9f,.88f):v3(.03f,.028f,.03f);
 if(back){c=v3(.018f,.015f,.017f);float q=sqrtf(x*x+y*y);c=over(c,RED(.95f),ss(aa,-aa,fabsf(q-.12f)-.009f));float st=fabsf(fr((x+y)*16)-.5f);c=add(c,RED(.10f*ss(.12f,.05f,st)*ss(.13f,.16f,q)));float ib=iconball(x*.62f,y*.62f)/.62f;float U=x*.8f+y*.6f,W2=fabsf(-x*.6f+y*.8f);float ln=fmaxf(ss(.004f,.002f,W2)*ss(.034f,.031f,fabsf(U)),ss(.0034f,.0018f,fabsf(fr(U/.0145f+.5f)-.5f)*.0145f)*ss(.032f,.030f,fabsf(U))*ss(.0145f,.012f,W2));c=over(c,v3(.92f,.9f,.88f),ss(aa,-aa,ib)*(1-ln));}
 else{ // front: photo window
  c=mul(main,.75f+.5f*(y+h)/(2*h));float wy=y-.045f;float dw=box(x,wy,w-.022f,.185f,.012f);
  V bg=add(v3(.022f,.018f,.020f),RED(.42f*expf(-(x*x+(wy-.02f)*(wy-.02f))*26)));float ray=vn(cosf(atan2f(wy,x))*7+20,sinf(atan2f(wy,x))*7+20);bg=add(bg,RED(.22f*ss(.5f,.8f,ray)));
  // anonymous player silhouette: helmet, shoulders
  float hx=x,hy=wy-.040f;float hd=sqrtf(hx*hx*1.18f+hy*hy*.92f)-.070f;float nk=box(x,wy+.04f,.045f,.05f,.01f);float shd=box(x,wy+.150f+x*x*1.1f,.150f,.115f,.060f);float sil=fminf(hd,fminf(nk,shd));
  float rim=ss(-.016f,0,sil);V sc2=add(v3(.012f,.011f,.013f),mul(red?v3(1.f,.08f,.06f):v3(.9f,.86f,.84f),rim*.55f*(.35f+.65f*ss(-.12f,.10f,wy+fabsf(x)*.6f))));
  bg=over(bg,sc2,ss(aa,-aa,sil));
  // facemask bars + helmet stripe
  if(hd<0){for(int k=0;k<3;k++){float m=fabsf(hy+.010f+k*.016f+hx*hx*3.f)-.0024f;if(fabsf(hx)<.046f)bg=over(bg,v3(.55f,.53f,.52f),ss(aa,-aa,m)*.8f);}bg=over(bg,RED(.9f),ss(aa,-aa,fabsf(hx)-.007f)*ss(.012f,.016f,hy)*.9f);}
  c=over(c,bg,ss(aa,-aa,dw));c=over(c,ink,ss(aa,-aa,fabsf(dw)-.0022f)*.8f);
  if(kind==2){float g=glyph(5,x/.165f,(y+.205f)/.165f)*.165f;c=over(c,ink,ss(aa,-aa,g));float s1=star(x+.140f,y-.198f,.026f);c=over(c,v3(1.f,.62f,.10f),ss(aa,-aa,s1));}
  else{c=over(c,ink,ss(aa,-aa,box(x,y+.190f,.105f,.011f,.006f)));c=over(c,ink,ss(aa,-aa,box(x,y+.226f,.065f,.006f,.005f))*.6f);}
 }
 float edge=ss(-.0075f,-.004f,d);c=over(c,red?v3(1.1f,.10f,.08f):v3(1.1f,1.05f,1.f),edge*.8f);
 float N=fabsf(cy);float lit=.45f+.75f*N;float sh=(x*.8f+y*.45f)/.35f+sy*2.6f;c=mul(c,lit);c=add(c,mul(v3(.55f,.42f,.40f),.42f*expf(-sh*sh*7)));
 o.c=c;return o;}
static float ease(float a,float b,float t){return ss(a,b,t);}

static float arrowarc(float px,float py,float R,float a0,float len,float wd,float sq){ // arc from a0 ccw by len, head at end
 float X=px,Y=py/sq;float r=sqrtf(X*X+Y*Y);float a=atan2f(Y,X)-a0;a-=2*PI*floorf(a/(2*PI));float d;
 if(a<len)d=fabsf(r-R)-wd*(.35f+.65f*a/len);else {float e=a-len<PI-len*.5f?len+.17f:0;d=hypotf(r*cosf(a)-R*cosf(e),r*sinf(a)-R*sinf(e))-(e>0?0:wd*.35f);}float he=.17f;float q=(a-len)/he;if(q>=0&&q<=1)d=fminf(d,fabsf(r-R)-wd*2.6f*(1-q));return d*fminf(1,sq*1.3f);}
static V sceneF(float px,float py){V c=backdrop(px,py,RED(1.f),1.f);
 float th=PI*(ease(.5f,1.7f,T)+ease(3.f,4.2f,T));float mv=sinf(cl((T-.5f)/1.2f,0,1)*PI)+sinf(cl((T-3.f)/1.2f,0,1)*PI);
 // pinstripes field of light
 float an=atan2f(py,px),r=sqrtf(px*px+py*py);c=add(c,RED((.10f+.35f*mv)*vn(cosf(an)*9+30,sinf(an)*9+30)*expf(-r*1.7f)*ss(.05f,.4f,r)));
 float rt=-th*1.f+.15f;for(int k=0;k<2;k++){float d=arrowarc(px,py,.485f,rt+k*PI+.35f,2.15f,.013f,1.12f);V col=k?v3(.92f,.9f,.88f):RED(1.15f);c=over(c,col,ss(.0012f,-.0012f,d));c=add(c,mul(k?v3(.5f,.45f,.44f):RED(1),(.13f+.2f*mv)*expf(-fmaxf(d,0)*38)));}
 CA a[2];float z[2];for(int k=0;k<2;k++){float q=th+k*PI;V p=v3(-cosf(q)*.262f*1.42f,.012f*sinf(PH*2+k*2),3.15f-sinf(q)*.95f);z[k]=p.z;a[k]=card(px,py,p,.16f*(k?-1:1)*cosf(th)+sinf(q)*.55f,.03f*sinf(PH),1.30f,k);}
 int f=z[0]<z[1]?0:1;c=over(c,a[!f].c,a[!f].a);c=over(c,a[f].c,a[f].a);return add(c,embers(px,py,.6f));}

static V stock(float px,float py,int up){V tint=up?v3(.015f,.95f,.16f):RED(1.f);if(!up)py=-py;
 float gp=up?py:-py;V c=backdrop(px,gp,tint,up?.22f:.45f);
 // grid
 float gx=fabsf(fr(px*8+.5f)-.5f)/8,gy=fabsf(fr((py*8)-T/DUR*(-4)+.5f)-.5f)/8;(void)gy;float g2=fabsf(fr(py*8+.5f)-.5f)/8;float gm=ss(.0016f,.0004f,gx)+ss(.0016f,.0004f,g2);c=add(c,mul(tint,.045f*gm*expf(-(px*px+py*py)*1.5f)));
 // rising chevrons
 for(int k=0;k<3;k++){float cx=px-(k-1)*.36f;float y=py*2.5f-T/DUR*(3+k%2*2)+k*.37f;float id=fr(y)-.5f;float d=fabsf(id*.4f+fabsf(cx)*.62f-.03f);if(fabsf(cx)<.075f)c=add(c,mul(tint,.13f*ss(.012f,.008f,d)*ss(1.f,.5f,fabsf(py))));}
 // bars behind
 int nb=9;float q=(px+.50f)/1.0f*nb;int bi=floorf(q);if(bi>=0&&bi<nb){int hi=up?bi:nb-1-bi;float hh=(.10f+.085f*hi+.05f*sinf(hi*2.3f))*ease(.1f+bi*.13f,.6f+bi*.13f,T);float bx=(fr(q)-.5f)/nb;float d=box(bx,gp-(-.62f+hh*.5f),.036f,hh*.5f,.006f);float m=ss(.0012f,-.0012f,d);float gr=.08f+.34f*cl((gp+.62f)/fmaxf(hh,.01f),0,1);c=over(c,add(mul(tint,gr),v3(.01f,.01f,.01f)),m*.85f);c=add(c,mul(tint,.04f*expf(-fmaxf(d,0)*40)));}
 // zigzag arrow
 static const float P[6][2]={{-.47f,-.44f},{-.24f,-.06f},{-.08f,-.23f},{.13f,.19f},{.23f,.07f},{.40f,.50f}};float L[6]={0};for(int i=1;i<6;i++)L[i]=L[i-1]+hypotf(P[i][0]-P[i-1][0],P[i][1]-P[i-1][1]);
 float pr=ease(.15f,1.55f,T);pr=pr*L[5];float d=1e3f,tx=P[0][0],ty=P[0][1],dx=1,dy=1;for(int i=1;i<6;i++){if(L[i-1]>=pr)break;float f=fminf(1,(pr-L[i-1])/(L[i]-L[i-1]));float ex=mx(P[i-1][0],P[i][0],f),ey=mx(P[i-1][1],P[i][1],f);d=fminf(d,seg(px,py,P[i-1][0],P[i-1][1],ex,ey));tx=ex;ty=ey;dx=P[i][0]-P[i-1][0];dy=P[i][1]-P[i-1][1];}
 float dl=hypotf(dx,dy);dx/=dl;dy/=dl;float pulse=T>1.55f?expf(-(T-1.55f)*3):0;float R=.026f;float u=(px-tx)*dx+(py-ty)*dy,v=-(px-tx)*dy+(py-ty)*dx;float hs=1+.25f*pulse+.03f*sinf(PH*4);float hd=fmaxf(-u-.03f,(fabsf(v)*.86f+u*.52f)-.075f*hs);
 float dd=fminf(d-R,hd);float m=ss(.0013f,-.0013f,dd);c=add(c,mul(tint,(.40f+.5f*pulse)*expf(-fmaxf(dd,0)*16)+.25f*expf(-fmaxf(dd,0)*60)));
 float bev=ss(0,-.016f,dd);float hi=ss(-.004f,-.010f,dd)*ss(-.018f,-.011f,dd);V body=add(mul(tint,.55f+.5f*bev),v3(.05f*bev,.03f*bev,.04f*bev));body=add(body,mul(v3(1,1,1),.35f*hi+.25f*pulse));c=over(c,body,m);
 float rr=(T-1.5f)*1.0f;if(rr>0){float rd=hypotf(px-tx,py-ty);float k=fabsf(rd-rr);c=add(c,mul(tint,.9f*expf(-k*k/.0005f)*expf(-rr*2.6f)));}
 V e=embers(px,gp,.5f);if(up)e=v3(e.y*.6f,e.x*.8f,e.z+e.x*.12f);return add(c,e);}

static V sceneI(float px,float py){V c=backdrop(px,py,RED(1.f),.55f);
 float hor=-.52f;
 if(py<hor+.0f){float z=.16f/(hor-py+.004f);float x=px*z;float dz=z-.62f;float gl=expf(-(x*x*16.f+dz*dz*13.f));V f=mul(v3(.03f,.028f,.03f),.6f+.8f*vn(px*200,py*500));f=add(f,mul(v3(.50f,.42f,.40f),gl*.42f));f=add(f,RED(.14f*expf(-(x*x*3.f+dz*dz*2.f))));float ring=fabsf(sqrtf(x*x+dz*dz)-.27f);f=add(f,RED(1.1f*ss(.010f,.005f,ring)+.22f*expf(-ring*26)));c=f;}
 float bank=(py-hor);c=add(c,RED(.34f*expf(-bank*bank*60)*(.4f+fbm(px*4+cosf(PH)*.3f,py*5+sinf(PH)*.3f))));
 // main spotlight cone + side beams
 float w=.05f+(1.05f-py)*.27f;float cone=expf(-powf(px/w,4))*ss(hor-.35f,hor+.1f,py);float hz=.7f+.5f*fbm(px*5+cosf(PH)*.3f,py*3-sinf(PH)*.3f);c=add(c,mul(v3(.80f,.74f,.72f),cone*.17f*hz*(.6f+.4f*ss(-.5f,1,py))));
 for(int s=-1;s<=1;s+=2){float an=-PI/2+s*(-.42f-.10f*sinf(PH+s));float ux=px-s*-.0f-s*.55f,uy=py-1.05f;an=-PI/2-s*(.42f+.12f*sinf(PH+s));float dx=cosf(an),dy=sinf(an),al=ux*dx+uy*dy,cr=-ux*dy+uy*dx;if(al>0){float bw=.015f+al*.06f;c=add(c,RED(.35f*expf(-cr*cr/(bw*bw))*expf(-al*.9f)*hz));}}
 CA a=card(px,py,v3(0,.10f+.02f*sinf(PH*2),2.2f),PH-.45f,.05f,1.62f,2);
 float hd=box(px,py-.10f,.30f*fabsf(cosf(PH-.45f)),.43f,.03f);c=add(c,RED(.28f*expf(-fmaxf(hd,0)*9)));c=over(c,a.c,a.a);return add(c,embers(px,py,.7f));}

static V sceneJ(float px,float py){int s=T;if(s>4)s=4;float t=T-s;V c=backdrop(px,py,RED(1.f),.75f+.6f*expf(-t*5));
 float r=sqrtf(px*px+py*py),th=fr(atan2f(px,py)/(2*PI)+1);
 // swept half of the backdrop, film-leader style
 float sw=ss(t+.0015f,t-.0015f,th);if(r<.44f)c=add(c,RED(.10f*sw+.45f*sw*expf(-(t-th)*9)));
 float R=.46f;float d=fabsf(r-R)-.013f;c=over(c,v3(.10f,.09f,.095f),ss(.0012f,-.0012f,d));c=over(c,RED(1.1f),ss(.0012f,-.0012f,d)*sw);c=add(c,RED(.18f*expf(-fmaxf(d,0)*28)*(.25f+.75f*sw)));
 float tk=fabsf(fr(th*60+.5f)-.5f)/60*2*PI*r;int maj=((int)floorf(th*60+.5f))%5==0;float tl=maj?.030f:.016f;if(r>.492f&&r<.492f+tl)c=add(c,mul(maj?v3(.8f,.78f,.76f):v3(.35f,.33f,.33f),ss(.0028f,.0012f,tk)));
 {float hx=sinf(t*2*PI)*R,hy=cosf(t*2*PI)*R;float q=hypotf(px-hx,py-hy);c=add(c,v3(1.4f*expf(-q*q*5000)+.5f*expf(-q*26),1.2f*expf(-q*q*5000),1.1f*expf(-q*q*5000)));}
 float rr=.30f+t*1.5f;float k=fabsf(r-rr);c=add(c,RED(.8f*expf(-k*k/.0008f)*expf(-t*4.5f)));
 float sc=.33f*(1+.38f*expf(-t*11));float g=glyph(s,px/sc,py/sc)*sc;float dp=.012f;for(int i=5;i>0;i--){float e=glyph(s,(px-dp*i/5)/sc,(py+dp*i/5)/sc)*sc;c=over(c,RED(.42f-.05f*i),ss(.0012f,-.0012f,e));}
 c=add(c,RED((.30f+.6f*expf(-t*7))*expf(-fmaxf(g,0)*15)));V face=mul(v3(.98f,.95f,.93f),.62f+.38f*ss(-.28f,.28f,py));float bev=ss(-.010f,-.002f,g);face=add(face,mul(v3(.5f,.1f,.08f),bev*.5f));c=over(c,face,ss(.0012f,-.0012f,g));
 return add(c,embers(px,py,.6f));}

int main(int ac,char**av){char s=av[1][0];int f0=atoi(av[2]),f1=atoi(av[3]),st=atoi(av[4]);static float buf[H][W][3];static unsigned char out[H][W][3];
 if(s>'E'){FILE*g=fopen(ac>5?av[5]:"glyphs.bin","rb");if(!g||fread(GL,1,sizeof GL,g)!=sizeof GL){fprintf(stderr,"run glyphs.py first\n");return 1;}fclose(g);}
 for(int f=f0;f<f1;f+=st){T=(float)f/FPS;PH=2*PI*T/DUR;flash=0;
  if(s=='B'){frame(v3(.80f+.10f*cosf(PH),.50f+.12f*sinf(PH),-.38f+.22f*sinf(PH)),-.3f-PH*2,M);BP=v3(0,.02f*sinf(PH*2),3.55f-.12f*cosf(PH));BS=.90f;}
  if(s=='E'){float k=T/1.0f;float u=cl(k,0,2.2f);BP=v3(mx(-.18f,.0f,fminf(u,1.4f)),-1.15f+2.05f*u-.62f*u*u,2.2f+4.6f*u);BS=.42f;ballfront=T<1.0f;BS*=ss(1.75f,1.25f,T);if(T>1.7f)BP.z=-50;frame(v3(.25f,cosf(T*11),sinf(T*11)),.6f,M);flash=T<1?0:expf(-(T-1)*3.2f);confetti();}
  #pragma omp parallel for schedule(dynamic,16)
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){float px=(x+.5f-W*.5f)/(H*.5f),py=-(y+.5f-H*.5f)/(H*.5f);V c=s=='A'?sceneA(px,py):s=='B'?sceneB(px,py):s=='C'?sceneC(px,py):s=='D'?sceneD(px,py):s=='F'?sceneF(px,py):s=='G'?stock(px,py,1):s=='H'?stock(px,py,0):s=='I'?sceneI(px,py):s=='J'?sceneJ(px,py):sceneE(px,py);buf[y][x][0]=c.x;buf[y][x][1]=c.y;buf[y][x][2]=c.z;}
  if(s=='E')for(int i=0;i<ncf;i++){CF*q=&cf[i];float R=(q->w+q->h)*1.1f;int x0=(q->x-R)*H/2+W/2,x1=(q->x+R)*H/2+W/2+1,y0=H/2-(q->y+R)*H/2,y1=H/2-(q->y-R)*H/2+1;float cs=cosf(q->r),sn=sinf(q->r);
   for(int y=y0<0?0:y0;y<=y1&&y<H;y++)for(int x=x0<0?0:x0;x<=x1&&x<W;x++){float px=(x+.5f-W*.5f)/(H*.5f)-q->x,py=-(y+.5f-H*.5f)/(H*.5f)-q->y;float a=px*cs+py*sn,b=-px*sn+py*cs;float m=ss(.0011f,-.0011f,fmaxf(fabsf(a)-q->w,fabsf(b)-q->h));if(m>0){V k=mul(q->c,q->sh);buf[y][x][0]=mx(buf[y][x][0],k.x,m);buf[y][x][1]=mx(buf[y][x][1],k.y,m);buf[y][x][2]=mx(buf[y][x][2],k.z,m);}}}
  #pragma omp parallel for
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){float px=(x-W*.5f)/(H*.5f),py=(y-H*.5f)/(H*.5f);float vg=1-.38f*cl(px*px*1.3f+py*py*.75f,0,1);float gr=(h2(x+f*131,y+f*977)-.5f)*.010f;
   for(int k=0;k<3;k++){float c=buf[y][x][k]*vg;c=1-expf(-fmaxf(c,0)*1.45f);c=powf(c,1/1.6f);c=mx(c,c*c*(3-2*c),.55f);out[y][x][k]=cl((c+gr)*255.f+.5f,0,255);}}
  fwrite(out,1,sizeof out,stdout);}
 return 0;}
