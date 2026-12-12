#include "render.h"
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

struct Shot {
    float time,travel,light;
    Camera cam;
    int w;
    vector<V> reflection;
    Shot(float t,int size):time(t),travel(.82f*t/8+.18f*smooth(t/8)),light(step(.3f,6.9f,t)),
        cam{{.85f*travel,2.16f+.014f*sinf(t*.88f),1.54f*travel},horizon+.006f*travel,.5f+.026f*travel,false},
        w(size),reflection(size*size){}
    V air(float u,float v,float d){
        float x=u+.5f-cam.center,y=v+horizon-cam.horiz;
        float dx=.99f-x,dy=y-.277f;
        float dist=sqrtf(dx*dx+dy*dy);
        float halo=(.39f+.61f*light)*(111*expf(-dist*11)+71*expf(-dist*42));
        float streak=expf(-sq((dy-.52f*dx)/(.008f+.069f*max(0.f,dx))))*expf(-abs(dx)*5);
        streak+=.31f*expf(-sq((dy-.78f*dx)/(.004f+.043f*max(0.f,dx))))*expf(-abs(dx)*7);
        float haze=light*step(.45f,.96f,x)*expf(-sq((y-.347f)*11))*19;
        return V{1,.688f,.376f}*((halo+streak*light*119+haze)*step(6,24,d));
    }
    V far(float u,float v){
        return panorama(u+.5f-cam.center,v+horizon-cam.horiz)+air(u,v,100);
    }
    void mirror(){
        Camera m=cam;
        m.eye.y=-m.eye.y;m.mirror=true;
        Buffer img(w,w);
        draw<false>(img,m);
        parallel(w,[&](int y){
            float v=(y+.5f)/w;
            if(v<m.horiz-.05f)return;
            for(int x=0;x<w;x++){
                float u=(x+.5f)/w;
                auto pix=img.data[y*w+x];
                reflection[y*w+x]=pix.id==-1?far(u,2*m.horiz-v):
                    shade(img,m,x,y,m.ray(u,v))+air(u,2*m.horiz-v,1/pix.inv);
            }
        });
    }
    V reflected(float u,float v)const{
        float x=clamp(u*w-.5f,0.f,w-1.01f),y=clamp(v*w-.5f,0.f,w-1.01f);
        int i=int(y)*w+int(x);
        return mix(mix(reflection[i],reflection[i+1],fract(x)),
                   mix(reflection[i+w],reflection[i+w+1],fract(x)),fract(y));
    }
    V water(float u,float v,V p,V ray){
        float t=time,x=p.x,z=p.z;
        float filter=step(45,10,z),fade=step(105,28,z);
        float n=noise(1.56f*x+.27f*t,4.2f*z+.93f*t)+
            noise(4*x-.75f*t,12.8f*z-1.8f*t)*.53f*filter;
        float wv=sin(18*z+3*x+t*3+2*noise(x*.8f,z*.55f-t*.26f));
        float dx=x-3.09f,dz=z-6.45f,r=sqrtf(dx*dx+dz*dz);
        float phase=34*r-8.7f*t+.35f*n+.55f*noise(x*1.5f,z*1.9f);
        float waves=step(.12f,.45f,r)*step(3.1f,.36f,r)*
            (.57f+.43f*cosf(5.9f*r-1.78f*t))*(sinf(phase)+.36f*sinf(phase*2));
        float du=.0032f*noise(x*2.2f+.24f*t,z*5-t*.76f)+.011f*waves*dx/max(r,.01f);
        float dv=(n*.009f+.0035f*wv+.033f*waves*dz/max(r,.01f))*fade;
        du*=fade;
        float shoreFade=step(4.5f,11,z);
        V a=reflected(u+du,v+dv);
        float mu=sat(-unit(ray).y+dv*.5f);
        float fresnel=.19f+.76f*powf(1-mu,3.4f);
        float sky=step(.6f,.98f,u)*step(.51f,.63f,v);
        V depth=mix(V{25,37,42},V{35,51,59},shoreFade);
        V surface=mix(depth,a,fresnel);
        surface+=V{1,.86f,.67f}*(sky*(.46f+.54f*light)*max(0.f,1-abs(v+dv*1.9f-.638f)*8)*103);
        surface+=white*(waves*12+step(.69f,1.12f,waves)*34+n*4.5f)*fade;
        // The dock and hull cut off both incident skylight and forward scatter.
        float across=dot(p-A,R),along=dot(p-A,D);
        float under=step(1.15f,.67f,abs(across))*step(-.4f,0,along)*step(9.1f,8.69f,along);
        float ca=sat((z-6.2f)/4.63f);
        float nearHull=step(.44f,0,abs(x-3.01f-.62f*ca)-.46f*sinf(pi*ca))*step(5.85f,6.3f,z)*step(11.08f,10.64f,z);
        float occlude=max(under,nearHull);
        surface=mix(surface,a*.53f,occlude*.85f);
        return surface*(1-.26f*occlude)+white*((n*2.8f+waves*5)*fade);
    }
    V smoke(V c,V ray,float depth){
        float z=chimney.z-cam.eye.z;
        if(z>depth)return c;
        V q=cam.eye+ray*z-chimney;
        if(q.x<-.75f||q.x>6||q.y<-.1f||q.y>4.5f)return c;
        float s=q.y*.66f+q.x*.44f;
        float f=fb(q.x*1.44f-time*.47f,q.y*1.57f-time*.41f,5,.59f);
        float x=q.x-.2f*q.y-.47f*q.y*q.y+.6f*f+.19f*sinf(q.y*4-time*1.67f);
        float w=.226f+s*.37f;
        float a=expf(-sq(x/max(.06f,w)))*step(.04f,.32f,q.y)*step(4.3f,.39f,s);
        float density=sat(.63f+f+.39f*fb(q.x*5-time,q.y*5-time*2,4));
        return mix(c,V{158,154,152}+white*(f*36+q.y*12),a*density);
    }
    vector<unsigned char> frame(int N){
        mirror();
        Buffer img(N,N);
        draw<false>(img,cam);
        vector<unsigned char> rgb(N*N*3);
        parallel(N,[&](int y){
            for(int x=0;x<N;x++){
                float u=(x+.5f)/N,v=(y+.5f)/N;
                V ray=cam.ray(u,v);
                Pixel px=img.data[y*N+x];
                float d=px.id<0?1e5f:1/px.inv;
                V c;
                if(ray.y<0&&cam.eye.y+d*ray.y<0){
                    V p=cam.eye-ray*(cam.eye.y/ray.y);
                    c=water(u,v,p,ray);
                }else if(px.id<0)c=far(u,v);
                else c=shade(img,cam,x,y,ray)+air(u,v,d);
                c=smoke(c,ray,d);
                float vig=1-.33f*(sq(u-.5f)+sq(v-.5f));
                c=mix(c,white*dot(c,V{.28f,.59f,.13f}),.105f);
                c+=V{1,2,5}*(1-step(6,100,c.y));
                c+=white*(1.9f*field[(x&1023)+((y&1023)<<10)]);
                auto encode=[&](float a){
                    a=(a*1.105f-5)*vig;
                    if(a>216)a=216+39*(1-expf((216-a)/39));
                    return (unsigned char)clamp(a+.5f,3.f,255.f);
                };
                int i=(y*N+x)*3;
                rgb[i]=encode(c.x);rgb[i+1]=encode(c.y);rgb[i+2]=encode(c.z);
            }
        });
        return rgb;
    }
};
int main(int argc,char** argv){
#ifdef _WIN32
    _setmode(_fileno(stdout),_O_BINARY);
#endif
    int width=argc>1?atoi(argv[1]):1600,start=argc>2?atoi(argv[2]):0,count=argc>3?atoi(argv[3]):1;
    if(width<128||width>8192||count<1)return 1;
    auto begin=chrono::steady_clock::now();
    auto seconds=[&]{return chrono::duration<double>(chrono::steady_clock::now()-begin).count();};
    for(float& f:field)f=rnd(-1,1);
    atmosphere();
    mesh.reserve(2800000);
    cabin();pier();landscape();
    auto fixed=mesh.size();
    unsigned state=seed;
    draw<true>(shadows,{});
    fprintf(stderr,"%zu static triangles in %.2fs\n",fixed,seconds());
    for(int i=start;i<start+count;i++){
        float t=i/24.f;
        seed=state;mesh.resize(fixed);canoe(t);
        Shot shot(t,width*2/3);
        auto pixels=shot.frame(width);
        printf("P6\n%d %d\n255\n",width,width);
        if(fwrite(pixels.data(),1,pixels.size(),stdout)!=pixels.size())return 2;
        if((i-start)%12==0||i==start+count-1)fprintf(stderr,"Frame %d, %.2fs elapsed\n",i,seconds());
    }
}
