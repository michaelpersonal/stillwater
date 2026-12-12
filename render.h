#pragma once
#include "buildings.h"
#include "distance.h"
struct Pixel {float inv=0;int id=-1;};
struct Buffer {
    int w,h;
    vector<Pixel> data;
    Buffer(int w,int h):w(w),h(h),data(w*h){}
};
constexpr int S=4096;
const V sun=unit(V{1,.416f,.29f}),su=unit(cross(sun,Y)),sv=cross(su,sun);
Buffer shadows(S,S);
V lightSpace(V p){
    p=p-V{-1,2.7f,18};
    return {(dot(p,su)/39+.5f)*S,(dot(p,sv)/21+.5f)*S,50+dot(p,sun)};
}
struct Camera {
    V eye;
    float horiz,center;
    bool mirror;
    V project(V p)const{
        V d=p-eye;
        return {center+F*d.x/d.z,horiz+(mirror?F:-F)*d.y/d.z,1/d.z};
    }
    V ray(float u,float v)const{return {(u-center)/F,(v-horiz)/(mirror?F:-F),1};}
};
// Rasterize reciprocal depth; the material is evaluated only for the
// winning triangle, at the perspective-correct world-space hit point.
template<bool shadow> void draw(Buffer& img,const Camera& cam){
    int width=img.w;
    auto proj=[&](V p){
        if constexpr(shadow)return lightSpace(p);
        V q=cam.project(p);
        return V{q.x*width,q.y*width,q.z};
    };
    for(int id=0;id<int(mesh.size());id++){
        const Tri& t=mesh[id];
        if constexpr(!shadow){
            if(cam.mirror&&max({t.a.y,t.b.y,t.c.y})<0)continue;
            if(min({t.a.z,t.b.z,t.c.z})<cam.eye.z+.12f)continue;
        }
        V a=proj(t.a),b=proj(t.b),c=proj(t.c);
        int y0=max(0,int(ceilf(min({a.y,b.y,c.y})-.5f))),y1=min(img.h-1,int(floorf(max({a.y,b.y,c.y})-.5f)));
        if(y0>y1)continue;
        int x0=max(0,int(ceilf(min({a.x,b.x,c.x})-.5f))),x1=min(width-1,int(floorf(max({a.x,b.x,c.x})-.5f)));
        if(x0>x1)continue;
        V e=b-a,f=c-a;
        float det=e.x*f.y-e.y*f.x;
        if(abs(det)<1e-8f)continue;
        float di=1/det;
        for(int y=y0;y<=y1;y++){
            float dy=y+.5f-a.y;
            for(int x=x0;x<=x1;x++){
                float dx=x+.5f-a.x;
                float u=(dx*f.y-dy*f.x)*di,v=(dy*e.x-dx*e.y)*di;
                if(u<-.00001f||v<-.00001f||u+v>1.00001f)continue;
                float iz=a.z+u*e.z+v*f.z;
                Pixel& p=img.data[y*width+x];
                if(iz>p.inv)p={iz,id};
            }
        }
    }
}
float shadowAt(V p,float l){
    V q=lightSpace(p);
    int x=int(q.x),y=int(q.y);
    if(x<2||y<2||x>=S-2||y>=S-2)return .84f;
    float bias=.014f+.025f*(1-abs(l)),s=0;
    for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)
        s+=sat((q.z+bias-shadows.data[(y+j)*S+x+i].inv)*96+.5f);
    return s/9;
}
float occlusion(const Buffer& buf,int x,int y,float depth){
    float o=0;
    const int disk[][2]={{-1,1},{1,-1},{-2,-1},{2,1},{-4,1},{4,-1},{-1,-4},{1,4},
                        {-7,6},{7,-6},{-6,-7},{6,7},{15,0},{-15,0},{0,15},{0,-15}};
    for(auto& d:disk){
        int i=x+d[0],j=y+d[1];
        if(i<0||j<0||i>=buf.w||j>=buf.h)continue;
        float inv=buf.data[i+j*buf.w].inv;
        if(inv==0)continue;
        float z=depth-1/inv;
        float r=(abs(d[0])+abs(d[1]))*depth/buf.w;
        o+=sat(z/r-.45f)*sat(1-z/(r*9+.32f));
    }
    return 1-o*.058f;
}
float texture(const Tri& t,V p,V n){
    float x=p.x+.48f*p.y,z=p.z+.81f*p.y;
    if(t.m==Rock||t.m==Soil){
        float f=fb(x*10,z*10,5,.71f);
        float a=noise(x*143,z*143);
        return clamp(1+.54f*f+.31f*a+.25f*noise(x*51,z*42),.31f,1.8f);
    }
    if(t.m==Wood||t.m==Bark||t.m==Shake||t.m==Paint){
        float l=dot(t.grain,p),u=dot(cross(t.grain,n),p);
        float w=u+.019f*fb(l*2,u*6,3)+.0026f*noise(l*14,u*35);
        float g=noise(w*177,l*6)+noise(w*356,l*19)*.54f;
        float a=fb(l*1.35f,w*37,4,.59f);
        float pattern=.18f*g+.4f*a+.12f*noise(l*91,u*241);
        if(t.m==Bark)pattern=pattern*1.32f-.29f*step(.44f,.62f,noise(w*63,l*2.2f));
        if(t.m==Paint)pattern*=.22f;
        return 1+pattern;
    }
    return 1;
}
V shade(const Buffer& buf,const Camera& cam,int x,int y,V ray){
    Pixel pix=buf.data[x+y*buf.w];
    float d=1/pix.inv;
    const Tri& t=mesh[pix.id];
    V p=cam.eye+ray*d,n=t.n;
    if(dot(n,ray)>0)n=-n;
    if(cam.mirror&&p.y<-.002f)return {14,21,22};
    if(t.m==Rock&&t.grain.z>1){
        V radial=unit(p-t.grain);
        V bumps={noise(p.x*39,p.z*35),noise(p.y*46,p.x*27),noise(p.z*43,p.y*41)};
        n=unit(mix(n,radial,.55f)+bumps*.23f);
    }
    float ao=cam.mirror?.82f:occlusion(buf,x,y,d);
    float l=dot(n,sun);
    float shadow=shadowAt(p,l);
    bool leaf=t.m==Grass||t.m==Needle;
    float diffuse=leaf?.32f+.72f*abs(l):sqrtf(sat(l));
    float ambient=leaf?.46f:.423f+.14f*n.y;
    V c=t.col*texture(t,p,n);
    if(p.z<14&&t.m==Wood&&p.x<2.7f){
        // Bleached and rain-stained exposed timber.
        float m=fb(p.x*1.4f,p.z*1.3f,4);
        c=mix(c,white*dot(c,V{.3f,.58f,.12f}),.42f+m*.23f)*(.92f+m*.21f);
    }
    if(t.m==Grass||t.m==Rock||t.m==Soil){
        float dappling=fb(p.x*.97f-p.y*2.14f,p.z*.86f-p.y*.63f,4,.61f);
        shadow*=.26f+.74f*step(-.34f,.21f,dappling);
    }
    float spec=0;
    V halfVec=unit(sun-unit(ray));
    float h=sat(dot(halfVec,n));
    if(t.m==Paint||t.m==Metal)spec=93*powf(h,21)+38*powf(1-sat(-dot(unit(ray),n)),4);
    if(t.m==Rock||t.m==Wood)spec=18*powf(h,9);
    if(t.m==Glass){
        float f=noise(p.x*6+p.z*8,p.y*2);
        c=mix(V{40,48,54},V{222,137,58},step(-.45f,.66f,f+.12f));
        return c*(.62f+.31f*noise(p.x*8+p.z*3,p.y));
    }
    V col=c*V{.89f,.96f,1.11f}*(ambient*ao)
        +(c*diffuse+white*spec)*V{1.06f,.885f,.699f}*(shadow*(.53f+.47f*ao));
    if(t.m==Paint)col+=V{21,3,5}+V{27,32,39}*sat(n.y);
    col=col*(.71f+.29f*step(.017f,.19f,p.y));
    float mist=.042f*step(10,23,d)+.34f*step(20,55,d);
    return mix(col,V{165,162,154},mist);
}
