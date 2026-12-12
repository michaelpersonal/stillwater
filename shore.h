#pragma once
#include "geometry.h"
float bank(float z){
    return -2.7f+5.4f*step(8,16.8f,z)-2.55f*step(18,25,z)
        +11.2f*step(25,40,z)-15*step(41,50,z)+.5f*noise(z*.6f,98);
}
float shore(float x,float z){
    return max(bank(z)-x,5.06f-z-.46f*(x+.62f))+.42f*fb(x*1.7f,z*1.6f,4,.58f);
}
float height(float x,float z){
    float d=shore(x,z);
    return .078f+.76f*(1-expf(-max(0.f,d)*.47f))+.041f*d+
        min(0.f,d)*.31f+.18f*fb(x*1.03f,z*.89f)+.44f*step(23,39,z)*fb(x*.42f,z*.34f)+
        step(3,17,d)*step(20,43,z)*4.f;
}
V ground(float x,float z){return {x,height(x,z),z};}
void stone(V p,V r,V color,int n=8){
    V last[18],ring[18];
    float off=rnd(0,tau);
    V slant=randv()*.29f;
    for(int j=0;j<=4;j++){
        float y=j*.5f-1;
        for(int i=0;i<n;i++){
            float a=off+(i+rnd(-.21f,.21f))*tau/n;
            V q=dir(a)*powf(max(0.f,1-y*y),.39f)*rnd(.89f,1.08f);
            ring[i]=p+r*(q+Y*(y+dot(slant,q)+rnd(-.09f,.09f)));
        }
        if(j)for(int i=0;i<n;i++){
            int k=(i+1)%n;
            quad(last[i],last[k],ring[k],ring[i],color*rnd(.93f,1.05f),Rock,p);
        }
        copy(ring,ring+n,last);
    }
}
void tuft(V p,float s,bool shrub){
    V c=mix(V{64,74,36},V{153,127,73},rnd(0,.85f))*rnd(.63f,1.15f);
    if(shrub)c=V{76,82,39}*rnd(.64f,1.3f);
    int n=shrub?12:(p.z<9?43:21);
    for(int j=0;j<n;j++){
        V d=dir(rnd(0,tau)),w=cross(Y,d)*s;
        V a=p+d*rnd(0,.43f*s),b=a+Y*rnd(.42f*s,s)+d*rnd(.1f*s,.55f*s);
        V t=b+d*rnd(.04f*s,.48f*s)+Y*rnd(-.31f*s,.28f*s);
        V col=c*rnd(.6f,1.28f);
        if(!shrub){
            w=w*rnd(.005f,.024f);
            V mid=mix(a,b,.68f)+Y*s*.11f;
            quad(a-w,a+w,mid+w*.65f,mid-w*.65f,col*.65f,Grass);
            tri(mid-w*.65f,mid+w*.65f,t,col,Grass);
            if(j%14==0)tri(mid,mid+w*1.4f,b+Y*s*.31f,V{195,162,91},Grass);
        }else{
            tri(a-w*.016f,a+w*.016f,t,V{82,59,30});
            for(int k=0;k<11;k++){
                V base=mix(a,t,rnd(.25f,1));
                V tip=base+(randv()+Y*.32f)*s*.155f;
                V width=randv()*s*.035f;
                quad(base,mix(base,tip,.6f)+width,tip,mix(base,tip,.45f)-width,col*rnd(.65f,1.3f),Grass);
            }
        }
    }
}
// Open-grown pines: crooked leaders, uneven whorls, and fans of small needle sprays.
void pine(V p,float h,float radius,float fullness=1){
    bool close=p.z<26||h>11;
    V lean=dir(rnd(0,tau))*h*rnd(.005f,.049f), bark={81,58,41};
    V top=p+Y*h+lean;
    rod(p-Y*.34f,top,radius,.013f,bark,Bark,close?17:7,.11f);
    if(close)for(int j=0;j<9;j++){
        V d=dir(j*.7f);
        rod(p+Y*radius,p+d*radius*2.3f-Y*.14f,radius*.74f,.035f,bark,Bark,6);
    }
    float base=rnd(.13f,.47f);
    if(p.z<16)base=.48f;
    V color=mix(V{39,65,42},V{79,88,47},rnd())*rnd(.69f,1.13f);
    int count=close?104:73;
    for(int i=0;i<count;i++){
        float u=(i+rnd())/count,a=i*2.4f+rnd(-.5f,.5f);
        V o=mix(p,top,u),d=dir(a),w=cross(Y,d);
        float l=h*rnd(.076f,.185f)*powf(1-u,.67f)*fullness;
        bool dry=u<base;
        if(dry){
            if(rnd()>.29f)continue;
            l*=rnd(.12f,.63f);
        }
        V joint=o+(d-Y*rnd(-.19f,.36f))*l*.56f;
        V end=joint+(d+Y*rnd(-.23f,.65f))*l*.47f;
        float r=radius*rnd(.055f,.137f)*(1.1f-u);
        if(close){
            rod(o,joint,r,r*.56f,bark,Bark,4);
            rod(joint,end,r*.56f,.004f,bark,Bark,3);
        }else tri(o+Y*r,o-Y*r,end,bark);
        if(dry)continue;
        V tint=color*rnd(.7f,1.24f);
        int m=close?13:7;
        for(int j=0;j<m;j++){
            float t=(j+rnd())/m;
            V b=t<.55f?mix(o,joint,t/.55f):mix(joint,end,(t-.55f)/.45f);
            V tip=b+(w*((j&1)?1.f:-1.f)*(1-t)*rnd(.15f,.54f)+d*.19f+Y*rnd(-.09f,.17f))*l;
            float s=(.021f*h+l)*rnd(.058f,.123f);
            V col=tint*rnd(.73f,1.2f);
            tri(b,tip+w*s,tip-w*s+Y*s,col*.75f,Needle);
            for(int k=0;k<(close?23:8);k++){
                V v=tip+randv()*s;
                V e=v+(randv()+Y*.84f)*s*rnd(.45f,1.4f);
                V width=randv()*s*(close?.20f:.46f);
                tri(v-width,v+width,e,col*rnd(.71f,1.35f),Needle);
            }
        }
    }
    for(int i=0;i<60;i++){
        V a=top+randv()*.014f*h-Y*rnd(0,.047f*h);
        V b=top+randv()*.005f*h;
        tri(top-Y*h*.061f,a,mix(a,b,.4f),color,Needle);
    }
}
void landscape(){
    for(float z=1.85f;z<49;){
        float s=z<10?.08f:z<23?.14f:.29f;
        for(float x=-min(21.f,z*.75f);x<max(5.f,bank(z)+2);x+=s){
            V a=ground(x,z);
            if(a.y<-.54f)continue;
            quad(a,ground(x+s,z),ground(x+s,z+s),ground(x,z+s),V{102,86,60},Soil);
        }
        z+=s;
    }
    V granite{117,109,100};
    for(int i=0;i<14500;i++){
        float z=rnd(2.9f,39),x=rnd(-12,11);
        if(i<4700){z=rnd(3,23);x=bank(z)+rnd(-.84f,.61f);}
        else if(i<7900){z=rnd(3,9);x=rnd(-3,3);}
        if(x<-.61f*z||x>.63f*z)continue;
        V p=ground(x,z);
        if(p.y<-.29f)continue;
        float s=.014f+powf(rnd(),4)*.204f;
        if(i%34==0)s*=2.15f;
        if(abs(x+.58f-(z-5)*.45f)<.68f && z<6)s*=.22f;
        stone(p-Y*s*.25f,V{s,s*rnd(.48f,1.23f),s*rnd(.66f,1.51f)},granite*rnd(.48f,1.28f),s>.18f?9:5);
    }
    for(int i=0;i<24300;i++){
        float z=i<9500?rnd(3,12):rnd(9,33),x=rnd(-.62f*z,min(.62f*z,bank(z)+4));
        V p=ground(x,z);
        if(p.y<.145f||x>bank(z)+.8f&&z>6)continue;
        if(z<5.5f&&abs(x+.58f-(z-5)*.46f)<.77f+.12f*noise(x*4,z*4))continue;
        float cluster=fb(x*1.8f,z*1.8f,3);
        if(cluster<-.24f)continue;
        bool bush=i%18==0;
        float s=rnd(.06f,.235f)*(.76f+cluster)*(bush?1.68f:1);
        if(z<6)s*=.74f;
        tuft(p-Y*.039f,s,bush);
    }
    for(int i=0;i<120;i++){
        float z=rnd(25,47),x=rnd(-16,bank(z)-.5f);
        if(z<30&&x>-2.9f)continue;
        float h=rnd(3,10)*(x>3?.54f:1.f);
        pine(ground(x,z),h,h*.016f);
    }
    for(int i=0;i<13;i++){
        float z=rnd(15,26),x=rnd(-13,-8.25f);
        pine(ground(x,z),rnd(7,15),rnd(.1f,.24f));
    }
    pine(ground(-1.06f,25),9.f,.164f);
    pine(ground(-4.5f,27),12.24f,.23f);
    pine(ground(-6.61f,14.75f),11.4f,.247f,1.34f);
    // Fine grass, low brush and gravel along the walk down to the jetty.
    for(int i=0;i<2300;i++){
        float z=rnd(2.92f,5.36f),x=rnd(-2.7f,2.8f);
        V p=ground(x,z);
        if(p.y<.093f)continue;
        float margin=abs(x+.62f+(4.95f-z)*.14f+.09f*noise(x*3,z*3));
        if(margin<.52f||i%5==0){
            float r=rnd(.005f,.043f);
            stone(p,{r,r*.63f,r},granite*rnd(.45f,1.34f),5);
        }else{
            float s=rnd(.11f,.34f)*(.79f+.51f*noise(3*x,z*2));
            tuft(p-Y*.026f,s,i%9==0);
        }
    }
    for(int i=0;i<155;i++){
        float z=rnd(10,19),x=rnd(-8,bank(z));
        if(x>-2.9f&&x<.2f&&z>15)continue;
        V p=ground(x,z);
        if(p.y>.35f)tuft(p,rnd(.16f,.53f),true);
    }
}
