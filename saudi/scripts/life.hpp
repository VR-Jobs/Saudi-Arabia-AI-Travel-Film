// Atmospheric layers rendered in camera space after the terrain pass.
// Fish have a driven spine, tail and fins. Near foliage moves faster than scenery.
void shoal(cairo_t* cr,float t,int count,float y0,bool large){
 for(int i=0;i<count;i++){
  float q=hash1(i*31+7),b=hash1(i*19+39),z=hash1(32*i+90);
  float x=(large?-280:310)+q*1450+t*(415+140*z),y=y0+(b-.5f)*136-66*sinf(t*1.7f+.0021f*x)+15*sinf(t*5+i);
  if(x>W+100)continue;
  float a=t*(15+4*z)+41*i, tail=sin(a),r=(large?31:15)*(1.32f-.65f*z);
  cairo_save(cr);cairo_translate(cr,x,y);cairo_rotate(cr,-.16f*cos(t*1.7f+.0021f*x)+.07*sin(a));
  cairo_scale(cr,r,r);
  auto g=cairo_pattern_create_linear(0,-.45,0,.42);
  cairo_pattern_add_color_stop_rgba(g,0,1,.84,.34,.94);
  cairo_pattern_add_color_stop_rgba(g,.41,1,.39,.08,.95);
  cairo_pattern_add_color_stop_rgba(g,1,.75,.12,.06,.91);
  cairo_set_source(cr,g);
  float w=.88f+.15f*tail;
  cairo_move_to(cr,1,-.04);cairo_curve_to(cr,.5,-.64,-.23,-.49,-w,-.07);
  cairo_line_to(cr,-w-.43,-.37+.2*tail);cairo_line_to(cr,-w-.26,.04);
  cairo_line_to(cr,-w-.43,.36+.2*tail);cairo_line_to(cr,-w,.08);
  cairo_curve_to(cr,-.24,.19,.42,.66,1,-.04);cairo_fill(cr);cairo_pattern_destroy(g);
  ellipse(cr,.58,-.085,.065,.067,0,{.05,.07,.09},.93);
  ellipse(cr,.06,.09,.22,.062,-.18*tail,{1,.81,.56},.75);
  cairo_restore(cr);
 }
}
void foreground(cairo_t* cr,float t,bool right,float reach){
 // Render near the lens on a small plate for large, soft defocus circles.
 int w=320,h=180;
 auto layer=cairo_image_surface_create(CAIRO_FORMAT_ARGB32,w,h);
 auto l=cairo_create(layer);
 if(right){cairo_translate(l,w,0);cairo_scale(l,-1,1);}
 cairo_translate(l,-85+reach,137);cairo_rotate(l,-.66+.08*sin(t*2.7));
 for(int i=0;i<31;i++){
  float u=i/31.f,x=118*u,y=-29*sin(u*2.26f),r=1.5f+2.9f*(1-u);
  for(int k:{-1,1}){
   float a=(1-u*.68)*k+.1*sin(4*t+u*7);
   float len=(42+hash1(i+9)*37)*(1-.5*u);
   float b=cos(a)*len,c=sin(a)*len;
   float f=hash1(i*13+5);
   cairo_set_source_rgba(l,.036+.18*f,.10+.17*f,.025+.045*f,.86);
   cairo_move_to(l,x,y);
   cairo_curve_to(l,x+.28*b,y+.36*c-r,x+.78*b,y+.8*c-r,x+b,y+c+12);
   cairo_curve_to(l,x+.66*b,y+.77*c+r,x+.33*b,y+.5*c+r,x,y);
   cairo_fill(l);
  }
 }
 cairo_destroy(l);cairo_save(cr);cairo_scale(cr,6,6);
 cairo_set_source_surface(cr,layer,0,0);cairo_pattern_set_filter(cairo_get_source(cr),CAIRO_FILTER_GAUSSIAN);
 cairo_paint_with_alpha(cr,.69);cairo_restore(cr);cairo_surface_destroy(layer);
}
void petal(cairo_t* cr,float x,float y,float r,float spin,float tilt){
 cairo_save(cr);cairo_translate(cr,x,y);cairo_rotate(cr,spin);cairo_scale(cr,r,r*(.11+.74*abs(cos(tilt))));
 auto g=cairo_pattern_create_linear(-.55,-.55,.54,.59);
 cairo_pattern_add_color_stop_rgba(g,0,1,.81,.84,.94);cairo_pattern_add_color_stop_rgba(g,.54,.98,.37,.53,.97);cairo_pattern_add_color_stop_rgba(g,1,.75,.07,.27,.94);
 cairo_set_source(cr,g);cairo_move_to(cr,-.04,.9);cairo_curve_to(cr,-.56,.47,-1.47,-.46,-.91,-.93);
 cairo_curve_to(cr,-.6,-1.2,-.4,-.8,-.03,-.89);cairo_curve_to(cr,.64,-1.22,1.54,-.71,.78,.25);
 cairo_curve_to(cr,.62,.51,.33,.78,-.04,.9);cairo_fill(cr);cairo_pattern_destroy(g);
 cairo_restore(cr);
}
void life(cairo_t* cr,int n,float t,float p){
 if(n==0||n==2||n==15||n==24||n==30||n==38){
  bool white=n==24;
  int count=n==0?5:white?10:7;
  float speed=n==0?325:white?665:505;
  for(int i=0;i<count;i++){
   float q=hash1(i+7),a=hash1(i+23);
   float x=(n==0?1090:white?1740:1520)-t*speed+(i-count*.5f)*(white?104:83)+q*56;
   float y=(n==0?349:white?406:357)+55*q+16*(i-count*.5f)+44*sin(.98*t+q+.1*i+n);
   if(n==38||n==15)y-=92;
   if(n==30)y+=88;
   float z=white?108+64*a:n==0?47+41*a:46+35*a;
   y+=ss(375,220,abs(x-960))*ss(390,224,y)*97;
   bird(cr,x,y,z,t*(n==0?6.4:10.3)+a*4+.45*i,.19+.24*cos(t*2+a),.11*sin(t*2+i),white,white?.97:.84);
  }
 }
 if(n==8||n==16||n==33||n==13||n==2||n==29){
  foreground(cr,t,n==16||n==2||n==33,n==16||n==8||n==29?14-117*p:108*p-109);
 }
 if(n==0||n==12||n==1){
  float speed=n==1?.91f:.48f;
  for(int k=0;k<650;k++){
   float b=hash1(17*k+37),z=hash1(k+610),u=frac(hash1(9*k+21)+speed*t*(.64f+z));
   float y=(n==1?.52f:.72f)+.17f*b-.24f*sin(PI*u)*z+.022*sin(t*6+k);
   float a=sin(PI*u)*pow(z,2.6f);
   ellipse(cr,W*(1-u),H*y,(n==1?10:5)*z+.51f,.55+z*1.45,.11*cos(u*4),{1,.79,.39},a*.72f);
  }
  if(n==0)flare(cr,1762-18*t,475+9*t,264,.23f+.13f*cos(t*2.1f));
 }
 if(n==22||n==23){
  if(n==22)shoal(cr,t,22,445,true);
  for(int i=0;i<47;i++){
   float a=hash1(i+39),q=hash1(51+i*97),z=hash1(6+13*i);
   float x=(i%2?.91f:.11f)*W+188*(q-.5)+27*sin(i+3*t),y=1150-1280*frac(a+t*(.26+.21*z));
   float r=2+16*z*z;
   cairo_arc(cr,x,y,r,0,2*PI);cairo_set_line_width(cr,1.25);cairo_set_source_rgba(cr,.64,.95,1,.30);cairo_stroke(cr);
   ellipse(cr,x-r*.39,y-r*.72,r*.31,r*.12,-.45,{.97,1,1},.77);
  }
 }
 if(n==27||n==28){
  for(int i=0;i<(n==27?21:7);i++){
   float z=hash1(19*i+13),q=hash1(i+142);
   float a=frac(hash1(18*i+16)+(.5f+.33f*q)*t);
   float x=hash1(i*21+88)*W+175*(a-.5f)+75*sin(t*3.5+i);
   float y=-120+1400*a;
   if(hash1(i*21+88)>.33&&hash1(i*21+88)<.68)x+=hash1(i*21+88)>.5?404:-404;
   petal(cr,x,y,8+z*z*32,6*t+9*i,5*t+13*i);
  }
 }
 if(n==35||n==36||n==40){
  for(int i=0;i<80;i++){
   float u=frac(hash1(i*16+53)+t*(.6f+.42f*hash1(i+88))),q=hash1(37*i+7);
   float x=(n==35?1660:n==36?1320:936)+330*(q-.5f)-240*u*u+22*sin(8*t+i);
   float y=(n==35?660:n==36?525:413)-u*(n==40?320:520);
   float k=sin(PI*u);
   float r=.7+2.2*hash1(i+1);
   ellipse(cr,x,y,r,r*1.75,-.4,{1,.65,.24},.78*k);flare(cr,x,y,r*5,.43*k,{1,.4,.05});
  }
 }
 if(n==18||n==6||n==7||n==4||n==5||n==26||n==39||n==10||n==41||n==34){
  for(int i=0;i<78;i++){
   float z=hash1(7*i+6),b=hash1(i+93),a=frac(hash1(i*113+4)+.24f*t*(1+.63f*z));
   float x=2040*a-60,y=b*H+41*cos(3*t+8*i)-132*t;
   float k=powf(max(0.f,sin(PI*a)),.67f)*(.48+.34*sin(5*t+i))*ss(.05f,.32f,abs(x/W-.5f));
   ellipse(cr,x,y,1+5*z*z,1+5*z*z,0,{1,.86,.52},k*.73f);if(z>.74f)flare(cr,x,y,23,.29*k);
  }
 }
 if(n==44){
  // Car lights travel in opposite lanes along a curved road at dusk.
  for(int i=0;i<25;i++){
   float u=frac(t*.57f+hash1(i+111)),q=(i%2?u:1-u);
   float x=1285+220*sin(2.68f*q)+22*(i%2),y=382+178*q;
   float k=sin(PI*u);
   flare(cr,x,y,23,.64*k,i%2?RGB{1,.38,.11}:RGB{.77,.94,1});
   ellipse(cr,x,y,6,2,sin(3*q),i%2?RGB{1,.32,.07}:RGB{1,1,1},.96*k);
  }
 }
 if(n==45||n==19){
  float q=ss(.06,.80,p);
  float x=1870-601*q,y=25+219*q;
  auto streak=cairo_pattern_create_linear(x,y,x+210,y-76);
  cairo_pattern_add_color_stop_rgba(streak,0,1,.92,.72,.93*sin(PI*q));cairo_pattern_add_color_stop_rgba(streak,1,1,.93,.79,0);
  cairo_move_to(cr,x,y);cairo_line_to(cr,x+210,y-76);cairo_set_source(cr,streak);cairo_set_line_width(cr,2.6);cairo_stroke(cr);
  cairo_pattern_destroy(streak);flare(cr,x,y,39,.85f*sin(PI*q));
 }
}
