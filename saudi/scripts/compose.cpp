// Adapted from the Yunnan project, VR-Jobs/GPT6.3Astra-AI-WenLv, e88ff3e.
#include <stdexcept>
#include <cairo.h>
#include <cstdint>
#include <cairo-ft.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <algorithm>
#include <atomic>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
using namespace std;
constexpr int W=1920,H=1080;
constexpr float PI=3.14159265359f;
using byte4=unsigned int;
struct RGB{
 float r,g,b;
 RGB operator+(RGB x)const{return {r+x.r,g+x.g,b+x.b};}
 RGB operator-(RGB x)const{return {r-x.r,g-x.g,b-x.b};}
 RGB operator*(float x)const{return {r*x,g*x,b*x};}
};
inline float sat(float a){return min(1.f,max(0.f,a));}
inline float ss(float a,float b,float v){float u=sat((v-a)/(b-a));return u*u*(3-2*u);}
template<class T> inline T mix(T a,T b,float k){return a+(b-a)*k;}
inline float sq(float x){return x*x;}
inline float frac(float x){return x-floorf(x);}
inline float hash1(unsigned x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;return (x&65535u)*(1.f/65536);}
inline float hash2(int x,int y){return hash1(x*0x7ac9f15du+y*0x3954097du);}
float lattice[256][256];
inline float noise(float u,float v){
 int i=floorf(u),j=floorf(v);float fx=u-i,fy=v-j;fx=fx*fx*(3-2*fx);fy=fy*fy*(3-2*fy);
 const float *a=lattice[j&255], *b=lattice[(j+1)&255];
 return mix(mix(a[i&255],a[(i+1)&255],fx),mix(b[i&255],b[(i+1)&255],fx),fy);
}
inline float fb(float u,float v){
 return noise(u,v)*.54f+noise(-v*2.08f,u*2.08f)*.26f+noise(u*4.26f,v*4.26f)*.14f+noise(-v*8.64f,u*8.64f)*.06f;
}
inline byte4 pack(RGB c){
 auto ch=[](float x){return (unsigned)clamp(x+.5f,0.f,255.f);};
 return 0xff000000u|(ch(c.r)<<16)|(ch(c.g)<<8)|ch(c.b);
}
inline RGB unpack(byte4 i){return {(float)((i>>16)&255),(float)((i>>8)&255),(float)(i&255)};}
struct Picture{
 int w,h;vector<RGB> p;
 Picture(string id){
  string name="assets/"+id+".png";
  auto im=cairo_image_surface_create_from_png(name.c_str());
  if(cairo_surface_status(im)){cerr<<"Plate missing: "<<name;exit(1);}
  w=cairo_image_surface_get_width(im);h=cairo_image_surface_get_height(im);
  auto *data=(byte4*)cairo_image_surface_get_data(im);
  if(w<16||h<9||(9LL*w!=16LL*h && (w<800||std::abs(9LL*w-16LL*h)>16)))throw runtime_error(name+": expect 16:9");
  p.resize(w*h);
  for(long i=0;i<w*h;i++)p[i]=unpack(data[i]);
  cairo_surface_destroy(im);
 }
 inline RGB sample(float u,float v)const{
  float x=clamp(u*(w-1),0.f,float(w-1)), y=clamp(v*(h-1),0.f,float(h-1));
  int i=min(int(x),w-2),j=min(int(y),h-2);float x1=x-i,y1=y-j;const RGB *k=&p[j*w+i];
  return mix(mix(k[0],k[1],x1),mix(k[w],k[w+1],x1),y1);
 }
};
struct Shot {int start,end,kind,dark;string id,en,fx;float crest;bool subtle=false;float tx=.5f,ty=.224f,ax=.5f,ay=.5f;bool ink=false;string accent="none";};
vector<Shot> shots;
FT_Library engine;
FT_Face enface;
cairo_font_face_t *din;
void setup(){
 for(int y=0;y<256;y++)for(int x=0;x<256;x++)lattice[y][x]=hash2(x,y);
 ifstream file("shots.tsv");string row;
 while(getline(file,row)){
  if(row.empty())continue;
  stringstream line(row);Shot s;string frame,crest;
  getline(line,frame,'\t');getline(line,s.id,'\t');getline(line,crest,'\t');getline(line,s.en,'\t');getline(line,s.fx,'\t');
  string d,k;getline(line,d,'\t');getline(line,k,'\t');s.dark=stoi(d);s.kind=stoi(k);
  string mode,cx,cy;
  if(getline(line,mode,'\t')){
   getline(line,cx,'\t');getline(line,cy,'\t');
   s.subtle=mode=="subtle";s.tx=stof(cx);s.ty=stof(cy);
   string ink,ax,ay;
   if(getline(line,ink,'\t')){
    getline(line,s.accent,'\t');getline(line,ax,'\t');getline(line,ay,'\t');
    s.ink=stoi(ink)!=0;s.ax=stof(ax);s.ay=stof(ay);
   }
  }
  s.start=stoi(frame);s.crest=stof(crest);s.end=0;
  if(!shots.empty())shots.back().end=s.start;

  shots.push_back(s);
 }
 if(shots.size()!=47)exit(2);
 ifstream count("frames.txt");count>>shots.back().end;
 if(FT_Init_FreeType(&engine)||FT_New_Face(engine,getenv("EN_FONT"),0,&enface)){cerr<<"Missing typeface\n";exit(3);}
 din=cairo_ft_font_face_create_for_ft_face(enface,FT_LOAD_NO_HINTING);
}
void lineText(cairo_t *cr,const string& text,cairo_font_face_t *face,double size,double space,double cx,double cy,bool dark){
 cairo_set_font_face(cr,face);cairo_set_font_size(cr,size);
 double x=0,lo=1e6,hi=-1e6,y0=1e6,y1=-1e6;vector<pair<double,string>> chars;
 for(size_t i=0;i<text.size();){
  unsigned char b=text[i];int len=b<128?1:b<224?2:b<240?3:4;string c=text.substr(i,len);i+=len;
  cairo_text_extents_t e;cairo_text_extents(cr,c.c_str(),&e);
  if(c!=" "){
   lo=min(lo,x+e.x_bearing);hi=max(hi,x+e.x_bearing+e.width);y0=min(y0,e.y_bearing);y1=max(y1,e.y_bearing+e.height);
   chars.emplace_back(x,c);
  }
  x+=c==" "?size*.235:e.x_advance+space;
 }
 double available=2*(min(cx,W-cx)-W*.06);
 if(hi-lo>available){double k=(available-2)/(hi-lo);lineText(cr,text,face,size*k,space*k,cx,cy,dark);return;}
 const double base=cy-(y0+y1)/2;
 for(int k=3;k>=0;k--){
  for(auto &c:chars){
   cairo_move_to(cr,cx+c.first-(hi+lo)/2,base+(k?2.4:0.));cairo_text_path(cr,c.second.c_str());
  }
  if(k){double bg=dark?.98:.01;cairo_set_source_rgba(cr,bg,bg,bg,(dark?.21:.275)*(4-k)/2.0);cairo_set_line_join(cr,CAIRO_LINE_JOIN_ROUND);cairo_set_line_width(cr,k*2.75);cairo_stroke(cr);}
  else{double f=dark?.065:.997;cairo_set_source_rgb(cr,f,f,dark?.055:.987);cairo_fill(cr);}
 }
}
mutex typelock;
void captions(cairo_t *cr,int j,int frame){
 lock_guard<mutex> lock(typelock);
 auto &s=shots[j];bool hero=s.kind==2, ch=s.kind==1;double x=W*s.tx;
 float settle=(j>0 && j+1<shots.size() && s.end-s.start>=45)?(1-ss(0,7,frame-s.start)):0;
 cairo_save(cr);cairo_translate(cr,0,settle*17);
 bool dark=s.dark && !(s.ink && frame-s.start<7);
 lineText(cr,s.en,din,hero?116:ch?88:78,hero?5:ch?2.4:1.8,x,H*s.ty,dark);
 cairo_restore(cr);
}
void ellipse(cairo_t *cr,float x,float y,float a,float b,float rotation,RGB c,float alpha){
 cairo_save(cr);cairo_translate(cr,x,y);cairo_rotate(cr,rotation);cairo_scale(cr,a,b);cairo_arc(cr,0,0,1,0,PI*2);
 cairo_set_source_rgba(cr,c.r,c.g,c.b,alpha);cairo_fill(cr);cairo_restore(cr);
}
void flare(cairo_t *cr,float x,float y,float r,float a,RGB color={1,.84f,.52f}){
 auto g=cairo_pattern_create_radial(x,y,0,x,y,r);
 for(int k=0;k<=6;k++)cairo_pattern_add_color_stop_rgba(g,k/6.,color.r,color.g,color.b,a*pow(1-k/6.,3));
 cairo_set_source(cr,g);cairo_rectangle(cr,x-r,y-r,2*r,2*r);cairo_fill(cr);cairo_pattern_destroy(g);
}
// An articulated gull in local body axes. Near and far wings have a wrist delay.
void bird(cairo_t *cr,float x,float y,float span,float phase,float bank,float pitch,bool day,float alpha){
 cairo_save(cr);cairo_translate(cr,x,y);cairo_rotate(cr,pitch);cairo_scale(cr,span*.5f,span*.5f);
 auto shade=[&](float l){if(day)cairo_set_source_rgba(cr,l,l*.985,.91*l,alpha);else cairo_set_source_rgba(cr,.054,.061,.094,alpha);};
 auto wing=[&](int side){
  float shoulder=sin(phase)*.91f+.085f,hand=sin(phase-.73)*1.01f+.06f;
  auto proj=[&](float a){return sin(a)*cos(bank)+side*cos(a)*sin(bank);};
  float yw=-.47f*proj(shoulder),yt=yw-.58f*proj(hand);
  float xw=-.15f+side*.13f*cos(shoulder),xt=.33f+side*.27f*cos(hand)+.14f*cos(phase);
  shade((side==1?.91f:.75f)+.08f*cos(phase));
  cairo_move_to(cr,-.11,-.012);
  cairo_curve_to(cr,-.14,yw*.56,xw-.08,yw*.83,xw,yw);
  cairo_curve_to(cr,xw+.12,yw+(yt-yw)*.22,xt-.25,yt+.055,xt,yt);
  cairo_curve_to(cr,xt-.14,yt+.075,xw+.24,yw+.08,xw+.23,yw+.104);
  cairo_line_to(cr,.115,.066);cairo_close_path(cr);cairo_fill(cr);
  if(day){
   shade(.42);cairo_move_to(cr,xt,yt);cairo_line_to(cr,xt-.13,yt+(yw-yt)*.18+.035);cairo_line_to(cr,xt-.07,yt+(yw-yt)*.165+.052);cairo_fill(cr);
  }
 };
 wing(-1);
 shade(.99);
 cairo_move_to(cr,-.362,-.03);cairo_line_to(cr,-.26,-.059);
 cairo_curve_to(cr,-.255,-.134,-.177,-.131,-.149,-.086);
 cairo_curve_to(cr,.01,-.121,.15,-.037,.21,-.016);cairo_line_to(cr,.367,-.066);cairo_line_to(cr,.343,.071);cairo_line_to(cr,.207,.038);
 cairo_curve_to(cr,.044,.084,-.05,.108,-.195,.014);cairo_close_path(cr);cairo_fill(cr);wing(1);
 cairo_restore(cr);
}
void air(cairo_t *cr,const string& fx,float t){
 if(fx=="gulls")for(int i=0;i<7;i++){
  float phase=t*(9+hash1(i)*3)+i*1.53;
  bird(cr,1050-272*t+(i-3)*87,566+65*hash1(i+20)+20*sin(t*2+i),28+32*hash1(i+30),phase,.47,.06,true,.96);
 }
 if(fx=="snow"||fx=="sparks"||fx=="flower"){
  bool fire=fx=="sparks", bloom=fx=="flower";
  for(int i=0;i<(bloom?17:150);i++){
   float a=hash1(41*i+7),z=hash1(73*i+12),b=hash1(17*i+4);
   float x=frac(a+t*.054)*2120-100+25*sin(t*4+i),y=frac(b+t*(fire?-.35:.22)*(.4+z))*1100;
   if(y<426&&x>300&&x<1620)continue;
   float r=(.45+z*z)*(bloom?12:3);
   RGB c=fire?RGB{1,.51,.12}:bloom?RGB{1,.65,.66}:RGB{1,1,.98};
   if(fire)flare(cr,x,y,5*r,.29,c);
   ellipse(cr,x,y,r,r*(.23+.54*abs(sin(t*3+i))),t*3+i,c,.66);
  }
 }
}
// Never use the measured crest to choose a crop. Full is the default.
constexpr float MAX_INSET=.008f;
struct Camera{
 float margin=0;
 Camera(int idx,int frame){
  const auto &s=shots[idx];
  if(!s.subtle)return;
  bool last=idx==int(shots.size())-1;
  float t=(last?frame-s.end:frame-s.start)/30.f;
  float u=(frame-s.start)/float(s.end-s.start-1);
  float k=(idx==0||last)?.5f+.5f*tanhf(t*.55f):ss(0.f,1.f,idx%4<2?u:1-u);
  margin=MAX_INSET*k;
 }
 float u(float x)const{return x*(1-2*margin)+margin;}
 float v(float y)const{return u(y);}
};
void audit(){
 ofstream out("framing.csv");
 out<<"shot,asset,mode,frames,left_max,top_max,right_max,bottom_max,area_min,worst_frame\n";
 for(int i=0;i<int(shots.size());++i){
  const auto &s=shots[i];float l=0,t=0,r=0,b=0,area=1;int worst=s.start;
  for(int f=s.start;f<s.end;++f){
   Camera c(i,f);
   float x=c.u(0),y=c.v(0),w=c.u(1)-x,h=c.v(1)-y;
   if(!(x>=0 && y>=0 && x+w<=1.000001f && y+h<=1.000001f &&
        x<=(MAX_INSET+1e-6f) && y<=(MAX_INSET+1e-6f) && 1-x-w<=(MAX_INSET+1e-6f) && 1-y-h<=(MAX_INSET+1e-6f) &&
        w*h>=sq(1-2*MAX_INSET)-1e-6f && fabs(w-h)<.00001f &&
        (s.subtle || w*h==1))) throw runtime_error(s.id+": unsafe framing");
   l=max(l,x);t=max(t,y);r=max(r,1-c.u(1));b=max(b,1-c.v(1));
   if(w*h<area){area=w*h;worst=f;}
  }
  out<<i+1<<","<<s.id<<","<<(s.subtle?"subtle":"full")<<","<<s.end-s.start<<","<<l<<","<<t<<","<<r<<","<<b<<","<<area<<","<<worst<<"\n";
 }
 out.close();if(!out)throw runtime_error("Cannot save framing.csv");
}
inline RGB steam(RGB c,float x,float y,float t){
 if(y>.82f)return c;
 float h=fb(x*5.5f+18,y*4.2f+t*.62f);
 float w=fb(17*x+h*3.1f-.9f*t,y*6+t*2.85f);
 float a=(ss(.46f,.9f,w)*.34f+ss(.66f,.9f,h)*.084f)*ss(.8f,.42f,y)*ss(-.13f,.47f,y);
 return mix(c,RGB{249,235,215},a*(.38f+.66f*ss(.06,.27,abs(x-.5f))));
}
#include "space.hpp"
#include "life.hpp"
void render(int idx,int f,Picture* im,byte4 *pixels,Space* space){
 auto &s=shots[idx];
 float t=(idx==int(shots.size())-1?f-s.end:f-s.start)/30.f,p=(f-s.start)/float(s.end-s.start-1);
 Camera cam(idx,f);
 vector<UVZ> surfaceMap;
 int fixed=0;
 if(space){surfaceMap.assign(W*H,{0,0,-1});space->draw(surfaceMap,t,p);}
 int n=space?space->id:0;
 bool close=n==1||n==3||n==5||n==7||n==9||n==14||n==18||n==23||n==28||n==32||n==34||n==37||n==41;
 float focus=close?mix(.12f,.81f,ss(0.f,.55f,p)):.32f;
 float defocus=close?.88f*ss(.42f,0.f,p):0;

 vector<float> xs(W);
 for(int i=0;i<W;i++)xs[i]=cam.u((i+.5)/W);
 bool coast=s.fx=="coast",pour=s.accent=="pour",fire=s.fx=="sparks";
 bool fog=s.fx=="mist", heat=s.fx=="steam",glint=s.fx=="glint",lamp=s.fx=="light",water=s.fx=="water",falls=s.fx=="drops";
 for(int h=0;h<H;h++){
  float y=(h+.5f)/H, v=cam.v(y);
  for(int w=0;w<W;w++){
   float x=(w+.5f)/W,u=xs[w];float vv=v;
   float dp=.5f;
   if(space){
    auto q=surfaceMap[h*W+w];
    if(q.d>=0){u=q.u;vv=q.v;dp=q.d;}
    else{
     if(++fixed>24)throw runtime_error("Mesh coverage in "+s.id);
     auto near=surfaceMap[h*W+clamp(w+(w? -1:1),0,W-1)];
     if(near.d>=0){u=near.u;vv=near.v;dp=near.d;}
    }
    if(n==24&&vv>.75f)vv+=.004f*ss(.75f,.88f,vv)*ss(1,.94f,vv)*sin(vv*110-8*t+x*21);
    if(n==37){
      float r=sqrtf(sq(u-.716f)+sq(4.65f*(vv-.669f)));
      float m=ss(.42f,.34f,sqrtf(sq(u-.52f)+sq(4.15f*(vv-.671f))));
      vv+=m*(.008f*sinf(r*73-26*t)+.005f*sinf(32*u+71*vv+14*t));
      float stream=ss(.045f,.012f,abs(u-(.714f+.125f*sq(1.f-vv/.65f))))*ss(.68f,.57f,vv);
      vv-=.039f*stream*ss(0,.14f,vv)*sin(42*vv-33*t);
    }
    if(n==21&&vv>.27f&&vv<.77f)vv+=.006f*ss(.27,.4,vv)*ss(.77,.57,vv)*sin(6*t+21*x+vv*34);
   }
   RGB c=im?im->sample(u,vv):unpack(pixels[h*W+w]);
   if(space&&close) c=mix(c,space->blur(u,vv),defocus*ss(.12f,.55f,abs(dp-focus)));
   if(n==21){
    float swell=.435f+sq(x-.5f)*.78f+.02f*sin(6*t+5*x)+.008f*sin(28*x+t);
    float foam=ss(.028f,.003f,abs(y-swell))*ss(.31f,.75f,noise(81*x,121*y-4*t));
    c=mix(c,RGB{249,255,245},.70f*foam);
   }
   if(n==22||n==23){
    float beams=noise(x*23.f+y*8.f+1.9f*t,t*.59f);
    c=c+RGB{24,51,48}*(ss(.51f,.95f,beams)*ss(.75f,.02f,y)*ss(.24f,.76f,x));
   }
   if(s.fx=="wind" && y>.29f && y<.69f){
    float l=noise(9*x+2.7f*t,42*y+t*.65f)*noise(20*x+t*6,75*y+t);
    float m=s.crest+sq(x-.5f)*.51f-y;
    c=mix(c,RGB{255,199,123},.26f*ss(.16f,.89f,l)*ss(-.08,.02,m)*ss(.13,.01,m));
   }
   if(s.fx=="reef"){
    float q=noise(7*x+1.1f*t,14*y+.95f*t);
    float ca=noise(21*x+q*2+t,32*y+q*1.4f-t);
    c=c+RGB{33,51,56}*(ss(.74f,.99f,ca)*ss(.32,.68,y)+.18f*sq(sinf(x*24+q*.69f+y*5-t)));
   }
   if(fog&&y>.33f){
    float fl=noise(x*8.0f+t*1.24f,y*18.4f+t*.34f), a=noise(x*4+t*.36f+fl*.74f,y*8+t*.16f);
    float l=.43f*ss(.23f,.84f,.45f*fl+.55f*a)*ss(.34f,.59f,y)*ss(1.13,.62,y);
    c=mix(c,RGB{243,230,214},l);
   }
   if(lamp&&y>.41f)c=mix(c,c*(.93f+.11f*p)+RGB{54,32,10}*(ss(160,251,c.r)*noise(83*x+t*2,y*22-t*3)),ss(.41,.50,y));
   if(coast && y<.6f && c.b>c.r*.7f && y<s.crest-.04f+sq(x-.5f)*.85f){
     float ca=noise(42*x+t,230*y-t*5.6f);
     float cb=noise(61*x-t*1.65f,148*y+9*x+t*5.2f);
     c=c*(.87f+.26f*ca)+RGB{160,144,96}*(ss(.68f,1.f,.5f*(ca+cb))*(.20f+.8f*ss(.67f,.97f,x)));
   }
   if(water && y>s.ay){
    float n=noise(x*48-3.4*t,y*314+t*9);
    c=c+RGB{61,48,30}*(ss(.48f,.99f,n)*ss(130,232,c.r));
   }
   if(falls&&y>.485f){
    float a=noise(113*x,25*y-13*t);
    c=c*(1+.37f*(a-.5f)*ss(100,240,c.r));
   }
   if(heat)c=steam(c,x,y,t);
   if(glint){
    float l=ss(152,254,max(c.r,c.g)),d=x+.115f*y-.21f-p*.63f;
    c=c+RGB{25,23,19}*(l*ss(.162f,.005f,abs(d)));
   }
   if(pour && abs(x-s.ax)<.09f && y<s.ay){
    float w=sin(117*y-47*t+9*x);
    float a=ss(140.f,242.f,c.r)*ss(.09f,.01f,abs(x-s.ax));
    c=c+RGB{21,18,15}*(a*w);
   }
   if(fire){
    float b=.85f+.25f*noise(t*11,x*3.1f)+.07f*sinf(21*t+9*x);
    c=c*(1.f+(b-1.f)*ss(68,195,c.r));
   }
   if(s.ink&&f-s.start<=8 && im){
    RGB a=im->sample(min(1.f,u+.00165f),vv)-c;
    RGB b=im->sample(u,min(1.f,vv+.00294f))-c;
    float edge=ss(21,135,abs(.25f*a.r+.58f*a.g+.17f*a.b)+abs(.25f*b.r+.58f*b.g+.17f*b.b));
    RGB ink=mix(RGB{6,24,47},RGB{255,229,167},edge);
    c=mix(ink,c,ss(5,8,f-s.start));
   }
   float vign=1-.095f*(sq(x-.5f)+sq(y-.45f));
   float grain=1.85f*(hash2(w+f*11,h+f*197)-.5f);
   c=c*vign+RGB{grain,grain,grain};
   pixels[h*W+w]=pack(c);
  }
 }
 auto surface=cairo_image_surface_create_for_data((unsigned char*)pixels,CAIRO_FORMAT_RGB24,W,H,4*W);
 auto cr=cairo_create(surface);
 air(cr,s.fx,t);
 life(cr,n,t,p);
 if(s.id=="s45"){
  for(int j=0;j<114;j++){
   float x=hash1(j+15),y=hash1(j+251)*.412f;
   if(fabs(x-.5f)<.24f || y>.31f && fabs(x-.5f)<.37f)continue;
   float pulse=.5f+.5f*sin(3.3f*t+64.f*hash1(j+144));
   ellipse(cr,x*W,y*H,1.1f+pulse,.85f+pulse,0,RGB{1,.93,.72},.6f*pulse);
  }
 }
 if(s.id=="s43"){
  float a=sin(PI*p);
  flare(cr,.817*W,.369*H,69,.30f*a,RGB{.9f,.94f,1.f});
  flare(cr,.937*W,.353*H,61,.26f*a,RGB{.9f,.94f,1.f});
 }

 if(s.fx=="wind"||s.fx=="reef"){
  bool sea=s.fx=="reef";
  for(int k=0;k<(sea?84:500);++k){
   float a=hash1(k+91),b=hash1(k+16),q=hash1(k+865);
   float u=frac(b+t*(sea?.033f:.32f)*(.4f+a));
   float x=sea?a:1.f-u;
   float y=sea?1.f-u:s.crest+sq(x-.5f)*.53f-.077f*q*q+.008f*sin(17*t+33*a);
   float v=sea?2.f:1.f;
   ellipse(cr,x*W,y*H,v*(.35f+1.2f*a),v*(.35f+.5f*a),0,sea?RGB{.8,1,1}:RGB{1,.8,.41},.48f*sin(PI*u)*q);
  }
 }
 if(s.accent=="flock"){
  for(int k=0;k<11;k++){
   float u=hash1(k+99);
   float x=505-215*t+(k-5)*59+28*u;
   float y=324+(k-5)*14+93*hash1(k+6)-11*t+9*sin(t*1.4f+2*k);
   bird(cr,x,y,22+u*22,t*(9+3*u)+k*1.3f,.28,.07,true,.93);
  }
 }
 if(pour){
  for(int k=0;k<4;k++){
   float a=frac(t*1.8f+k*.25f);
   float u=s.ax, v=s.ay;
   cairo_save(cr);cairo_translate(cr,u*W,v*H);cairo_scale(cr,1.,.21);
   cairo_arc(cr,0,0,a*258+.1,.4,PI*1.68);
   cairo_set_source_rgba(cr,1.,.96,.82,.42f*sin(PI*a));cairo_set_line_width(cr,4.);cairo_stroke(cr);cairo_restore(cr);
  }
 }
 if(s.accent=="boil"){
  for(int k=0;k<52;k++){
   float a=frac(t*(1.38f+hash1(k+44)*2.52f)+hash1(k+77));
   float x=W*(s.ax-.34f+hash1(3*k+6)*.68f),y=H*(s.ay-.09f+hash1(91*k+1)*.18f)-a*20;
   float r=(4+12*hash1(k+9))*sqrt(a);
   cairo_arc(cr,x,y,r,3.8f,5.7f);cairo_set_line_width(cr,1.6);cairo_set_source_rgba(cr,1.,.88,.65,.71f*sin(a*PI));cairo_stroke(cr);
  }
 }
 if(s.accent=="distant")for(int k=0;k<6;k++)
  bird(cr,1780-t*149-55*k,501-14*k+24*sin(k*1.9f)+10*t,30+12*hash1(k),9.6f*t+k,.24,.04,false,.89);
 if(s.accent=="rice"||s.accent=="salt"||s.accent=="toss"){
  bool salt=s.accent=="salt",pan=s.accent=="toss";
  for(int k=0;k<(salt?41:19);k++){
   float z=hash1(42*k+13),a=hash1(72*k+19);
   float u=frac(t*(.78f+.31f*z)+hash1(k+9));
   float x=W*s.ax-163+326*a+75*u;
   float y=H*s.ay+(pan? -1250*u+1170*u*u : -650+650*u*u);
   float alpha=ss(0,.16,u)*ss(.9,.65,u)*.88f;
   ellipse(cr,x,y,3+z*6,salt?2+z*5:2+z*2.8f,k+t*5,pan?RGB{1,.76,.27}:RGB{1,.95,.81},alpha);
  }
 }
 if(s.accent=="flare"){
  float a=sin(p*PI),x=W*s.ax,y=H*s.ay;
  flare(cr,x,y,77,.65f*a);
  for(int k=0;k<4;k++)ellipse(cr,x,y,(k%2?18:41)*a+.01f,1.45,k*PI*.25+.15,RGB{1,.94,.72},.7f*a);
 }
 // Short lens glints bridge changes of scale and light.
 for(int cut:{330,630,765,945,1200,1515}){
   float k=(f-cut+.5f)/5.f;
   if(fabs(k)<1){
    float a=sq(cos(k*PI/2));
    bool cool=cut==765||cut==1515;
    RGB tone=cool?RGB{.33f,.85f,1}:RGB{1,.59f,.19f};
    float at=W*(.5f+.59f*k);
    flare(cr,at,H*.52f,1015,.41f*a,tone);
    cairo_save(cr);cairo_translate(cr,at,550);cairo_rotate(cr,.48);cairo_scale(cr,.22,1.5);
    flare(cr,0,0,800,.38f*a,tone);cairo_restore(cr);
   }
 }
 captions(cr,idx,f);
 cairo_destroy(cr);cairo_surface_destroy(surface);
}
int main(){
 setup();
 audit();
 for(int i=0;i<(int)shots.size();i++){
  auto &s=shots[i];
  if(getenv("KSA_PROOF")&&string(getenv("KSA_PROOF")).find(s.id)==string::npos)continue;
  auto im=make_unique<Picture>(s.id);
  auto stage=make_unique<Space>(s.id,*im);
  if(getenv("KSA_PROOF")){
   vector<byte4> out(W*H);
   for(int frame:{s.start,(s.start+s.end)/2,s.end-1}){
    render(i,frame,im.get(),out.data(),stage.get());fwrite(out.data(),4,W*H,stdout);
   }
   continue;
  }
  for(int k=s.start;k<s.end;k+=4){
   vector<thread> jobs;vector<vector<byte4>> buf(min(4,s.end-k),vector<byte4>(W*H));
   for(int n=0;n<(int)buf.size();n++)jobs.emplace_back([&,n](){render(i,k+n,im.get(),buf[n].data(),stage.get());});
   for(int n=0;n<(int)buf.size();n++){jobs[n].join();if(fwrite(buf[n].data(),4,W*H,stdout)!=W*H)return 4;}
  }
 }
}
