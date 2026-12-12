#pragma once
#include "geometry.h"
// The far field is an angular panorama. Render it once at subpixel resolution;
// both the direct and mirrored cameras sample the same radiance.
constexpr int P=2800, PW=3500, PH=1540;
constexpr float horizon=.462f,F=.929f;
vector<V> vista(PW*PH);
V panorama(float x,float y){
    float u=clamp((x+.125f)*P,0.f,PW-1.01f),v=clamp((y+.07f)*P,0.f,PH-1.01f);
    int i=int(u)+int(v)*PW;
    return mix(mix(vista[i],vista[i+1],fract(u)),mix(vista[i+PW],vista[i+PW+1],fract(u)),fract(v));
}
float ridge(float x,float z){
    float u=x+z*(.095f+.067f*noise(x*8,2))+.0056f*fb(38*x,15*z,5);
    static const float knots[][2]={{-.2f,.16f},{.21f,.244f},{.38f,.174f},{.473f,.208f},
        {.497f,.191f},{.563f,.223f},{.638f,.189f},{.663f,.201f},{.693f,.186f},
        {.786f,.236f},{.813f,.228f},{.906f,.167f},{.946f,.186f},{1.023f,.141f},{1.21f,.188f}};
    int j=1;while(j<14&&knots[j][0]<u)j++;
    float peak=mix(knots[j-1][1],knots[j][1],sat((u-knots[j-1][0])/(knots[j][0]-knots[j-1][0])));
    float h=peak-.245f*z+.011f*fb(24*u,9*z,7,.56f);
    float w=.012f;
    for(int i=0;i<5;i++){
        float f=1/w;
        h+=w*(.46f-abs(noise(u*f+23,z*f*.078f)))*(.24f+z*.84f);
        w*=.51f;
    }
    return h;
}
void atmosphere(){
    parallel(PH,[](int j){
        float y=float(j)/P-.07f;
        for(int i=0;i<PW;i++){
            float x=float(i)/P-.125f;
            float c=fb(x*5,y*14,7,.54f)*.14f+fb(x*7,y*48,6)*.067f;
            float light=expf(-sq((x-1)*1.96f)-sq((y-.285f)*5));
            V sky=mix(V{163,183,211},V{255,232,205},sat(y*2.66f+.075f+x*.1f));
            float clouds=step(-.04f,.059f,c+.012f);
            sky=mix(sky,V{163,160,167}+V{51,39,27}*(y*2.3f-c*4),clouds*.81f);
            sky+=V{42,26,11}*light+white*(c*97+fb(x*50,y*180)*2.3f);
            vista[i+j*PW]=sky;
        }
    });
    // Back to front height-field scan conversion. Tangent slopes give the
    // alternating warm faces and blue gullies of the granite massif.
    const int slices=920;
    vector<float> heights(slices*PW);
    parallel(slices,[&](int j){
        for(int i=0;i<PW;i++)heights[j*PW+i]=ridge(float(i)/P-.125f,j/float(slices));
    });
    parallel(PW,[&](int i){
        float x=float(i)/P-.125f;
        for(int j=1;j<slices-1;j++){
            int idx=i+j*PW;
            float h=heights[idx],h2=heights[idx+PW];
            if(h<h2)continue;
            float dx=(heights[idx+1]-heights[idx-1])*P*.5f;
            float dz=(heights[idx+PW]-heights[idx-PW])*slices*1.61f;
            V n=unit(V{-dx,1,-dz});
            float l=sat(dot(n,V{.89f,.47f,-.22f}));
            float d=j/float(slices);
            float strata=fb(x*99,(h+x*.37f)*206,4);
            float snowy=step(.20f,.257f,h+strata*.036f+noise(86*x,d*26)*.022f)*step(.41f,.75f,n.y);
            V stone=V{60,66,80}+V{67,46,32}*l+white*(strata*26+11*n.y);
            stone=mix(stone,V{184,182,185}+V{56,45,35}*l,snowy);
            V col=mix(stone,V{186,175,170},.22f+.44f*step(.22f,.055f,h));
            col+=V{38,24,12}*step(.69f,1.04f,x);
            int a=int(P*(horizon+.07f-h)),b=int(P*(horizon+.07f-h2));
            for(int k=max(0,a);k<=min(PH-1,b);k++)vista[i+k*PW]=col;
        }
    });
    // Successive headlands; the crowns stay individually visible at the waterline.
    for(int k=0;k<6;k++){
        float q=k*.2f;
        auto slope=[&](float x){
            float h=.081f-.012f*k+(.2f+.14f*q)*abs(x-.772f-.052f*noise(k*3,8));
            h+=fb(x*8,k*7.3f,6)*.037f;
            return max(.009f,h*(1-q*.41f));
        };
        V base=mix(V{116,118,116},V{32,42,41},q);
        for(int i=0;i<PW;i++){
            float x=float(i)/P-.125f;
            float h=slope(x);
            for(int j=int((horizon+.07f-h)*P);j<PH;j++){
                if(j<0)continue;
                float y=horizon+.07f-float(j)/P;
                float n=fb(x*244,y*37,4)+.65f*fb(x*45,y*33,4);
                float mist=(1-step(0,h,y))*.22f+.17f*step(.72f,1.11f,x);
                vista[j*PW+i]=mix(base+white*(n*25),V{194,170,145},mist);
            }
        }
        for(int r=0;r<2400;r++){
            float x=rnd(-.12f,1.12f);
            int i=int((x+.125f)*P),b=int((horizon+.07f-slope(x)+rnd(0,.019f))*P);
            int h=int(rnd(.009f,.021f)*(1+q*1.46f)*P);
            V c=base*rnd(.79f,1.12f)+V{36,25,15}*step(.73f,1.1f,x);
            for(int j=0;j<h;j++){
                int w=int(rnd(.03f,.14f)*j);
                for(int o=-w;o<=w;o++){
                    int p=(b-h+j)*PW+i+o;
                    if(p>=0&&p<int(vista.size())&&rnd()<.92f)
                        vista[p]=mix(c+white*rnd(-9,9),vista[p],step(.64f,1.f,float(j)/h));
                }
            }
        }
    }
}
