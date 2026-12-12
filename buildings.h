#pragma once
#include "shore.h"
const V timber{125,83,52},cedar{161,112,72},dark{51,35,25},slate{76,69,64};
V chimney;
void cabin(){
    V u=dir(.73f),v=cross(u,Y);
    auto at=[&](float x,float y,float z){return V{-3.15f,0,19.9f}+u*x+Y*y+v*z;};
    auto block=[&](float x,float y,float z,float w,float h,float d,V c,Mat m=Wood){
        box(at(x,y,z),u*(w*.5f),Y*(h*.5f),v*(d*.5f),c,m);
    };
    block(0,1.01f,2,4.55f,.46f,6.5f,dark,Rock);
    block(0,2.49f,2.8f,4.51f,2.65f,5.49f,dark);
    for(int j=0;j<13;j++){
        float y=1.36f+j*.204f;
        for(float k:{-1.f,1.f}){
            rod(at(2.28f*k,y-.095f,-rnd(.22f,.36f)),at(2.28f*k,y-.095f,5.84f),.126f,.119f,timber*rnd(.78f,1.08f),Wood,12,.047f);
            float z=k<0?0:5.6f;
            rod(at(-2.57f,y,z),at(2.59f,y,z),.116f,.122f,timber*rnd(.79f,1.18f),Wood,12,.055f);
        }
    }
    for(int j=0;j<26;j++){
        float x=(j-12.5f)*.18f,h=2.46f-abs(x)*.94f;
        block(x,3.89f+h*.5f,0,.18f,h,.155f,timber*rnd(.7f,1.05f));
    }
    auto window=[&](V o,V axis,V out,float w,float h){
        auto frame=[&](float x,float y,float z,float a,float b,float d,V c,Mat m=Wood){
            box(o+axis*x+Y*y+out*z,axis*a,Y*b,out*d,c,m);
        };
        frame(0,0,0,w+.067f,h+.063f,.05f,dark);
        frame(0,0,.061f,w,h,.016f,V{167,111,59},Glass);
        for(int k:{-1,1}){
            frame(k*w,0,.077f,.046f,h+.08f,.052f,cedar);
            frame(0,k*h,.082f,w+.11f,.053f,.073f,cedar);
            frame(0,k*h*.36f,.098f,w,.016f,.021f,timber);
        }
        frame(0,0,.103f,.021f,h,.02f,timber);
    };
    window(at(-1.35f,2.48f,-.106f),u,-v,.38f,.56f);
    window(at(1.34f,2.48f,-.106f),u,-v,.38f,.56f);
    window(at(0,4.58f,-.075f),u,-v,.32f,.41f);
    for(float z:{1.13f,4.45f})window(at(-2.39f,2.43f,z),v,-u,.45f,.57f);
    block(0,2.26f,-.14f,1.08f,2.14f,.08f,dark);
    for(int i=0;i<7;i++)block((i-3)*.129f,2.26f,-.191f,.124f,2.024f,.08f,timber*rnd(.62f,.92f));
    block(.32f,2.18f,-.254f,.072f,.154f,.055f,V{194,142,69},Metal);
    // Shakes overlap in courses, with staggered widths and irregular butt edges.
    auto roof=[&](V ridge,V down,V along,float span,int rows){
        V normal=unit(cross(down,along));
        if(normal.y<0)normal=-normal;
        float slope=len(down);
        V e=unit(down);
        box(ridge+down*.5f-normal*.075f,down*.5f,along*span,normal*.069f,dark);
        for(int j=0;j<rows;j++){
            float x=-span;
            while(x<span-.002f){
                float w=min(span-x,rnd(.17f,.34f));
                float l=slope/rows;
                V a=ridge+down*(float(j)/rows)+along*x;
                V lip=e*(l+rnd(.012f,.042f))+normal*.032f;
                V col=slate*rnd(.68f,1.23f);
                quad(a,a+along*w,a+along*w+lip,a+lip,col,Shake,e);
                quad(a+lip,a+lip+along*w,a+lip+along*w-normal*.031f,a+lip-normal*.031f,dark,Wood,along);
                x+=w;
            }
        }
        for(float k:{-1.f,1.f}){
            V a=ridge+along*((span+.025f)*k)-normal*.037f;
            beam(a,a+down,.069f,cedar,along,.095f);
            beam(a-normal*.11f,a+down-normal*.11f,.045f,timber,along,.044f);
        }
    };
    for(float k:{-1.f,1.f})roof(at(0,6.36f,2.78f),u*(k*2.83f)-Y*2.73f,v,3.39f,17);
    beam(at(0,6.38f,-.7f),at(0,6.38f,6.25f),.076f,slate);
    roof(at(0,3.92f,-.06f),-v*1.78f-Y*.51f,u,2.57f,9);
    for(int i=0;i<12;i++)block(0,1.24f,-i*.14f,4.8f,.11f,.137f,cedar*rnd(.86f,1));
    block(0,1.117f,-1.56f,4.86f,.18f,.14f,timber);
    block(0,3.37f,-1.64f,5.02f,.15f,.13f,timber);
    for(float k:{-1.f,1.f}){
        for(float x:{.68f,2.26f}){
            block(k*x,1.99f,-1.49f,.14f,2.92f,.15f,cedar);
            beam(at(k*x,2.99f,-1.49f),at(k*(x-.34f),3.35f,-1.49f),.045f,cedar,v);
        }
        for(float y:{1.4f,2.04f}){
            block(1.47f*k,y,-1.49f,1.56f,.079f,.11f,cedar);
            block(2.26f*k,y,-.79f,.11f,.079f,1.44f,cedar);
        }
        for(int i=1;i<=9;i++){
            block((.68f+.157f*i)*k,1.72f,-1.49f,.043f,.62f,.043f,timber);
            block(2.26f*k,1.72f,-1.49f+.145f*i,.043f,.62f,.043f,timber);
        }
    }
    for(int i=0;i<5;i++)block(0,1.129f-i*.153f,-1.77f-i*.258f,1.48f,.09f,.274f,cedar);
    for(float k:{-1.f,1.f})beam(at(.58f*k,1.04f,-1.56f),at(.58f*k,.33f,-2.9f),.093f,timber,u);
    // Fieldstone flue.
    block(-2.55f,3.91f,2.53f,.81f,6.21f,.91f,V{52,46,41},Rock);
    for(int j=0;j<33;j++)for(int k=0;k<4;k++)for(int i=0;i<3;i++){
        float a=k*pi*.5f;
        V p=at(-2.55f,.99f+j*.18f,2.53f)+dir(.73f+a)*.425f+dir(.73f+a+pi*.5f)*((i-1)*.317f+rnd(-.04f,.04f));
        stone(p,V{.199f,.12f,.204f},V{123,113,101}*rnd(.67f,1.15f),6);
    }
    block(-2.55f,7.01f,2.53f,1.22f,.117f,1.27f,slate,Rock);
    constexpr float flueY=7.14f,flueHeight=.182f;
    block(-2.55f,flueY,2.53f,.56f,flueHeight,.56f,dark,Metal);
    chimney=at(-2.55f,flueY+flueHeight*.5f,2.53f);
}
const V A{-.63f,.302f,4.89f},B{3.07f,.302f,12.77f},D=unit(B-A),R=cross(Y,D);
void rope(V a,V b,float slack,float r){
    V last=a;
    for(int i=1;i<=21;i++){
        float t=i/21.f;
        V p=mix(a,b,t)-Y*(slack*4*t*(1-t));
        rod(last,p,r,r,V{161,131,86}*rnd(.74f,1.18f),Wood,5);last=p;
    }
}
void pier(){
    V gray{146,119,94};
    for(float k:{-1.f,1.f}){
        V offset=R*(k*.648f)-Y*.121f;
        beam(A+offset,B+offset,.071f,timber,Y,.09f);
        V last;
        for(int j=0;j<=4;j++){
            V p=mix(A,B,(.16f+2.09f*j)/len(B-A))+R*(k*.832f);
            V top=p+Y*rnd(.31f,.55f)+randv()*.018f;
            rod(p-Y*.68f,top,.073f,.063f,gray*rnd(.67f,.98f),Bark,11,.09f);
            if(j>=4)rope(last,top-Y*.077f,.237f,.012f);
            if(j==0||j>=3)for(int h=0;h<4;h++)
                rod(top-Y*(.068f+h*.019f),top-Y*(.085f+h*.019f),.073f,.073f,V{159,136,93},Wood,12);
            last=top-Y*.076f;
        }
    }
    for(int i=0;i<54;i++){
        V o=mix(A,B,(i+.5f)/54)+Y*rnd(-.008f,.008f)+R*rnd(-.019f,.019f);
        float w=rnd(.793f,.822f),l=rnd(.073f,.0775f);
        V col=gray*rnd(.73f,1.16f);
        box(o,R*w,Y*.035f,D*l,col);
        for(float k:{-1.f,1.f}){
            V a=o+R*(k*.65f)+Y*.035f;
            rod(a,a+Y*.003f,.011f,.009f,slate,Metal,8);
            for(int j=0;j<3;j++){
                V p=o+R*(k*w)+D*rnd(-l,l)+Y*.0356f;
                tri(p-D*.002f,p+D*rnd(.002f,.006f),p-R*(k*rnd(.02f,.26f)),dark);
            }
        }
    }
}
void canoe(float t){
    V nose{2.993f+.061f*sinf(1.51f*t),.018f*sinf(2.26f*t),6.19f+.056f*cosf(1.37f*t)};
    V tail{3.63f,.012f*cosf(2.14f*t),10.85f};
    V axis=unit(tail-nose),right=cross(Y,axis);
    float roll=.04f*sinf(1.84f*t+.76f);
    auto hull=[&](float a,float k,float h){
        float f=sin(pi*a),r=powf(max(.0f,f),.79f)*.559f;
        float y=-.131f+.494f*h+.248f*powf(1-f,3)*h;
        float w=k*r*(.43f+.57f*sqrtf(h));
        return mix(nose,tail,a)+Y*(y+w*roll)+right*(w-y*roll)+axis*((a-.5f)*(h-1)*.64f);
    };
    for(float k:{-1.f,1.f}){
        for(int j=0;j<64;j++){
            float a=j/64.f,b=(j+1)/64.f;
            for(int i=0;i<8;i++){
                float h=i/8.f,g=(i+1)/8.f;
                for(float side:{.935f,1.f}){
                    float s=k*side;
                    V col=side==1?V{149,29,23}:timber*.7f;
                    quad(hull(a,s,h),hull(b,s,h),hull(b,s,g),hull(a,s,g),col*(.74f+.25f*h),side==1?Paint:Wood,axis);
                }
            }
            rod(hull(a,k,1),hull(b,k,1),.024f,.024f,cedar,Wood,8);
            rod(hull(a,k,.913f),hull(b,k,.913f),.009f,.009f,dark,Wood,5);
        }
        for(int j=1;j<20;j++)for(int i=0;i<5;i++)
            rod(hull(j*.05f,k*.916f,i*.195f),hull(j*.05f,k*.916f,(i+1)*.195f),.014f,.014f,cedar*.86f,Wood,5);
    }
    box((nose+tail)*.5f+Y*.029f,right*.28f,Y*.018f,axis*1.55f,dark);
    for(float a:{.235f,.50f,.772f}){
        V p=hull(a,-.926f,.871f),q=hull(a,.926f,.871f);
        beam(p,q,a==.5f?.031f:.106f,cedar,Y,.022f);
    }
    for(float a:{0.f,1.f}){
        float b=mix(a,.5f,.16f);
        tri(hull(a,0,1),hull(b,1,1),hull(b,-1,1),timber,Wood,axis);
    }
    rope(hull(.984f,0,1),mix(A,B,6.43f/len(B-A))+R*.832f+Y*.215f,.108f,.011f);
}
