// Single-view reconstruction. Backproject the depth lattice to camera space,
// translate around the focus plane, then rasterize with z testing.
// Coordinates around the image gate settle back to the original film edges.
struct Move { float x,y,push,lift; };
static constexpr Move moves[]={
 {108,-22,.19,15},{-73,18,.12,-9},{-100,40,.11,11},{27,46,-.15,-14},{108,-15,.065,8},{75,-23,-.048,6},
 {-115,-26,.115,15},{-80,15,.145,8},{-98,42,.125,18},{65,-19,.095,10},{34,78,.135,13},{-106,-7,.053,10},
 {-143,20,.122,12},{-114,37,.1,17},{82,14,-.051,-8},{-92,-23,-.1,13},{-125,37,.09,16},{63,42,.12,-6},
 {146,3,.14,-9},{71,-45,-.092,-9},{82,89,-.095,0},{54,-83,.16,5},{-96,38,.12,16},{101,-20,.019,9},
 {103,41,-.097,9},{-73,38,.085,9},{48,68,-.1,8},{106,7,.084,-8},{-62,18,.08,5},{-91,32,.11,8},
 {-125,-38,.14,13},{97,20,-.09,-13},{-44,23,.092,5},{-128,45,.126,11},{-71,24,.091,8},{91,-24,.088,12},
 {-91,-9,.074,-10},{15,-15,.084,6},{-85,46,.115,11},{71,33,.084,-9},{-82,-12,.085,9},{94,14,.081,6},
 {-118,33,-.115,-10},{129,19,.105,7},{-88,29,.087,9},{0,-56,.18,4}
};
struct UVZ{float u,v,d;};
struct Vertex{float x,y,d,u,v;};
struct Space{
 static constexpr int NX=240,NY=135,S=NX+1;
 int id; vector<float> z; vector<RGB> soft;
 Space(string name, Picture& im):id(stoi(name.substr(1))),z(S*(NY+1)),soft(320*180){
  vector<unsigned char> data(784*448);
  ifstream in("depth/"+name+".bin",ios::binary);
  if(!in.read((char*)data.data(),data.size()))throw runtime_error("Depth map missing");
  for(int j=0;j<=NY;++j)for(int i=0;i<=NX;++i){
   int x=round(i*783.f/NX),y=round(j*447.f/NY);
   float sum=0;
   for(int b=-1;b<=1;b++)for(int a=-1;a<=1;a++)
    sum+=data[clamp(y+2*b,0,447)*784+clamp(x+2*a,0,783)];
   z[j*S+i]=sum/(255*9);
  }
  auto raw=z;
  // Blend the depth prior only, never the source texture.
  for(int n=0;n<7;n++){
   auto next=z;
   for(int j=1;j<NY;j++)for(int i=1;i<NX;i++){
    int k=j*S+i;next[k]=.25f*z[k]+.1875f*(z[k-1]+z[k+1]+z[k-S]+z[k+S]);
   }
   z.swap(next);
  }
  for(int k=0;k<z.size();k++)z[k]=mix(z[k],raw[k],id==23?.64f:.10f);
  for(int y=0;y<180;y++)for(int x=0;x<320;x++){
   RGB v={0,0,0};
   for(int j=-2;j<=2;j++)for(int i=-2;i<=2;i++)
    v=v+im.sample((x+.5f+i*.36f)/320,(y+.5f+j*.36f)/180);
   soft[y*320+x]=v*.04f;
  }
 }
 RGB blur(float x,float y)const{
  x=clamp(x*320-.5f,0.f,318.999f);y=clamp(y*180-.5f,0.f,178.999f);
  int i=x,j=y;auto q=soft.data()+j*320+i;return mix(mix(q[0],q[1],x-i),mix(q[320],q[321],x-i),y-j);
 }
 void draw(vector<UVZ>& buf,float t,float p)const{
  Move m=moves[id];float k=.56f*p+.44f*p*p*(3-2*p)-.5f;
  if(id==0)k=.59f*tanh(t*.475f);
  const float arc=(id?sin(PI*p):cos(t*.78f))*m.lift;
  vector<Vertex> verts(S*(NY+1));
  const float lens=1680.f;
  for(int j=0;j<=NY;j++)for(int i=0;i<=NX;i++){
   float u=float(i)/NX,v=float(j)/NY,d=z[j*S+i];
   float Z=1.f/(.32f+1.05f*d),X=(u-.5f)*W*Z/lens,Y=(v-.5f)*H*Z/lens;
   float tx=k*m.x,ty=k*m.y+arc;
   float zc=Z-k*m.push;
   float xp=(lens*X+tx)/zc-.55f*tx,yp=(lens*Y+ty)/zc-.55f*ty;
   if(id==23){
    // A travelling swim stroke from the near shoulder to the flipper tip.
    float fin=ss(.51f,.78f,v)*ss(.44f,.6f,u)*ss(.87f,.74f,u)*ss(.58f,.77f,d);
    yp+=fin*31*sin(4.9f*t+v*2);xp+=fin*12*cos(t*5.4f);
   }
   if(id==14||id==34||id==13){
    float a=sin(4.8f*t+6*u+v*7)*d;
    xp+=9*a;yp+=5*a;
   }
   if(id==43){xp+=55*k*ss(.33f,.87f,d);yp+=12*k*d;}
   if(id==45){yp-=60*k*ss(.37f,.1f,d); }
   if(id!=23 && id!=43 && id!=37){
    xp+=.30f*tx;
    yp+=.28f*ty;
   }
   float gx=ss(0,.235f,min(u,1-u)),gy=ss(0,.235f,min(v,1-v));
   // Off-axis compensation fades to zero normal displacement on each of the four borders.
   float x=mix(u*W,xp+W*.5f,gx),y=mix(v*H,yp+H*.5f,gy);
   if(x<-.001f||x>W+.001f||y<-.001f||y>H+.001f)throw runtime_error("Camera crossed frame boundary");
   verts[j*S+i]={x,y,d,u,v};
  }
  auto tri=[&](Vertex a,Vertex b,Vertex c){
   float ax=b.x-a.x,ay=b.y-a.y,bx=c.x-a.x,by=c.y-a.y;
   float det=ax*by-bx*ay;if(det<.00001f)return;
   float inv=1.f/det;
   int x0=max(0,int(min({a.x,b.x,c.x}))),x1=min(W-1,int(max({a.x,b.x,c.x})));
   int y0=max(0,int(min({a.y,b.y,c.y}))),y1=min(H-1,int(max({a.y,b.y,c.y})));
   for(int y=y0;y<=y1;y++){
    float dy=y+.5f-a.y;
    for(int x=x0;x<=x1;x++){
     float dx=x+.5f-a.x;
     float r=(dx*by-dy*bx)*inv,q=(dy*ax-dx*ay)*inv;
     if(r<-.0005f||q<-.0005f||r+q>1.0005f)continue;
     float z=sat(a.d+r*(b.d-a.d)+q*(c.d-a.d));
     auto &target=buf[y*W+x];
     if(z+.00001f>=target.d)target={a.u+r*(b.u-a.u)+q*(c.u-a.u),a.v+r*(b.v-a.v)+q*(c.v-a.v),z};
    }
   }
  };
  for(int j=0;j<NY;j++)for(int i=0;i<NX;i++){const Vertex *v=&verts[j*S+i];tri(v[0],v[1],v[S]);tri(v[S],v[1],v[S+1]);}
 }
};
