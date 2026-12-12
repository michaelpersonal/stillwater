#pragma once
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>
using namespace std;
constexpr float pi=3.14159265f, tau=2*pi;
struct V {
    float x=0,y=0,z=0;
    V operator+(V b) const{return {x+b.x,y+b.y,z+b.z};}
    V operator-(V b) const{return {x-b.x,y-b.y,z-b.z};}
    V operator-() const{return {-x,-y,-z};}
    V operator*(V b) const{return {x*b.x,y*b.y,z*b.z};}
    V operator*(float s) const{return {x*s,y*s,z*s};}
    V operator/(float s) const{return *this*(1/s);}
    V& operator+=(V b){return *this=*this+b;}
};
constexpr V X{1,0,0},Y{0,1,0},Z{0,0,1},white{1,1,1};
float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
float len(V v){return sqrtf(dot(v,v));}
V unit(V v){return v/max(1e-9f,len(v));}
float sat(float x){return clamp(x,0.f,1.f);}
float sq(float x){return x*x;}
float smooth(float t){t=sat(t);return t*t*(3-2*t);}
float step(float a,float b,float t){return smooth((t-a)/(b-a));}
float fract(float x){return x-floorf(x);}
template<class T>T mix(T a,T b,float q){return a+(b-a)*q;}
unsigned hash32(unsigned x){
    x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; return x^(x>>16);
}
unsigned seed=48121;
float rnd(float a=0,float b=1){return mix(a,b,(hash32(++seed)>>8)*(1.f/16777216));}
V randv(){return {rnd(-1,1),rnd(-1,1),rnd(-1,1)};}
V dir(float a){return {cosf(a),0,sinf(a)};}
float field[1024*1024];
float noise(float x,float y){
    int i=int(floorf(x)),j=int(floorf(y));
    float u=smooth(x-i),v=smooth(y-j);
    auto f=[](int x,int y){return field[(x&1023)+((y&1023)<<10)];};
    return mix(mix(f(i,j),f(i+1,j),u),mix(f(i,j+1),f(i+1,j+1),u),v);
}
float fb(float x,float y,int oct=5,float gain=.5f){
    float r=0,w=.54f;
    while(oct--){
        r+=noise(x,y)*w; w*=gain;
        float u=x*1.72f+y*1.1f+16.7f;
        y=y*1.72f-x*1.1f+7.3f;x=u;
    }
    return r;
}
template<typename F> void parallel(int n,F f){
    atomic<int> next{0};
    vector<thread> pool;
    for(unsigned i=0;i<clamp(thread::hardware_concurrency(),2u,12u);i++)
        pool.emplace_back([&]{for(;;){int j=next++;if(j>=n)break;f(j);}});
    for(auto& t:pool)t.join();
}
enum Mat {Plain,Rock,Soil,Wood,Bark,Grass,Needle,Shake,Glass,Metal,Paint,Glow};
struct Tri { V a,b,c,col,n,grain; Mat m; };
vector<Tri> mesh;
void tri(V a,V b,V c,V col,Mat m=Plain,V grain=X){
    mesh.push_back({a,b,c,col,unit(cross(b-a,c-a)),grain,m});
}
void quad(V a,V b,V c,V d,V col,Mat m=Plain,V grain=X){
    tri(a,b,c,col,m,grain);tri(c,d,a,col,m,grain);
}
// Half-axes. Grain runs along the longest axis unless explicitly set.
void box(V o,V a,V b,V c,V col,Mat m=Wood,V g={}){
    if(dot(g,g)<.01f)g=unit(len(a)>len(b)?(len(a)>len(c)?a:c):(len(b)>len(c)?b:c));
    for(int i=0;i<3;i++){
        for(float k:{-1.f,1.f}){
            V p=o+c*k;
            quad(p-a-b,p+a-b,p+a+b,p-a+b,col,m,g);
        }
        swap(a,b);swap(b,c);
    }
}
void rod(V a,V b,float r,float s,V col,Mat m=Wood,int count=8,float rough=0){
    V axis=unit(b-a),v=unit(cross(axis,abs(axis.y)>.85f?X:Y)),w=cross(axis,v);
    V p=v;
    for(int i=1;i<=count;i++){
        float t=i*tau/count;
        V q=(v*cosf(t)+w*sinf(t))*(i==count?1:1+rough*rnd(-1,1));
        quad(a+p*r,a+q*r,b+q*s,b+p*s,col,m,axis);
        if(count>=7){
            tri(a,a+q*r,a+p*r,col*.84f,m,v);
            tri(b,b+p*s,b+q*s,col*1.1f,m,v);
        }
        p=q;
    }
}
void beam(V a,V b,float r,V col,V normal=Y,float h=0){
    V d=unit(b-a),w=unit(cross(normal,d));
    box((a+b)*.5f,(b-a)*.5f,w*r,cross(d,w)*(h?h:r),col);
}
