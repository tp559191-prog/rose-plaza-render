/* 3D cinematic blocky renderer for "endless train" Hindi story short.
   Outputs raw RGB24 frames (360x640, 24 fps) to stdout.
   Compile: cc -O3 -o /data/data/com.termux/files/usr/tmp/opencode/render3d_train src/render3d_train.c -lm */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#define W 360
#define H 640
#define FPS 24
#define MAXB 1200
#define NEAR 0.25f
typedef struct { float x,y,z; } V3;
typedef struct { float x,y,z,sx,sy,sz,yaw,r,g,b,em; } Box;
static unsigned char *fb; static float *izb; static int nb; static Box boxes[MAXB]; static float focal;
static V3 sub(V3 a,V3 b){return (V3){a.x-b.x,a.y-b.y,a.z-b.z};}
static V3 cross(V3 a,V3 b){return (V3){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V3 normv(V3 a){float l=sqrtf(dot(a,a))+1e-8f;return (V3){a.x/l,a.y/l,a.z/l};}
static void add_box(float x,float y,float z,float sx,float sy,float sz,float yaw,float r,float g,float b,float em){ if(nb>=MAXB) return; boxes[nb++]=(Box){x,y,z,sx,sy,sz,yaw,r,g,b,em}; }
static void rgb(float *r,float *g,float *b,int hex){*r=((hex>>16)&255)/255.f;*g=((hex>>8)&255)/255.f;*b=(hex&255)/255.f;}
static V3 campos,fwdv,rightv,upv; static float fog_density,fog_r,fog_g,fog_b,key_r,key_g,key_b,amb_r,amb_g,amb_b; static V3 keydir;
static void camera(V3 pos,V3 target,float fovy){campos=pos; fwdv=normv(sub(target,pos)); rightv=normv(cross(fwdv,(V3){0,1,0})); upv=cross(rightv,fwdv); focal=(H*0.5f)/tanf(fovy*0.5f);} 
typedef struct { float x,y,z; } P3;
static void quad(P3 *v,int n,float r,float g,float b){
    P3 cl[12]; int cnt=0;
    for(int i=0;i<n;i++){P3 a=v[i],c=v[(i+1)%n]; int ain=a.z>=NEAR, cin=c.z>=NEAR; if(ain) cl[cnt++]=a; if(ain!=cin){float t=(NEAR-a.z)/(c.z-a.z); cl[cnt++]=(P3){a.x+t*(c.x-a.x),a.y+t*(c.y-a.y),NEAR};}}
    if(cnt<3) return;
    P3 out[12]; for(int i=0;i<cnt;i++){out[i].x=cl[i].x/cl[i].z; out[i].y=cl[i].y/cl[i].z; out[i].z=1.f/cl[i].z;}
    for(int i=1;i<cnt-1;i++){
        P3 A={out[0].x*focal+W*0.5f,H*0.5f-out[0].y*focal,out[0].z};
        P3 B={out[i].x*focal+W*0.5f,H*0.5f-out[i].y*focal,out[i].z};
        P3 C={out[i+1].x*focal+W*0.5f,H*0.5f-out[i+1].y*focal,out[i+1].z};
        float ax=A.x,ay=A.y,az=A.z,bx=B.x,by=B.y,bz=B.z,cx=C.x,cy=C.y,cz=C.z;
        float area=(bx-ax)*(cy-ay)-(by-ay)*(cx-ax); if(fabsf(area)<0.01f) continue; float inv=1.f/area;
        int x0=(int)fmaxf(0,floorf(fminf(ax,fminf(bx,cx)))), x1=(int)fminf(W-1,ceilf(fmaxf(ax,fmaxf(bx,cx))));
        int y0=(int)fmaxf(0,floorf(fminf(ay,fminf(by,cy)))), y1=(int)fminf(H-1,ceilf(fmaxf(ay,fmaxf(by,cy))));
        unsigned char R=(unsigned char)fminf(255.f,fmaxf(0.f,r*255.f)), G=(unsigned char)fminf(255.f,fmaxf(0.f,g*255.f)), BL=(unsigned char)fminf(255.f,fmaxf(0.f,b*255.f));
        for(int y=y0;y<=y1;y++) for(int x=x0;x<=x1;x++){
            float px=x+0.5f,py=y+0.5f; float w0=((bx-px)*(cy-py)-(by-py)*(cx-px))*inv; float w1=((cx-px)*(ay-py)-(cy-py)*(ax-px))*inv; float w2=1.f-w0-w1;
            if(w0<0||w1<0||w2<0) continue; float z=w0*az+w1*bz+w2*cz; int idx=y*W+x; if(z>izb[idx]){izb[idx]=z; fb[idx*3]=R; fb[idx*3+1]=G; fb[idx*3+2]=BL;}
        }
    }
}
static void draw_box(Box *bx){
    float c=cosf(bx->yaw), s=sinf(bx->yaw); float hx=bx->sx*0.5f,hy=bx->sy*0.5f,hz=bx->sz*0.5f; V3 p[8];
    for(int i=0;i<8;i++){float lx=(i&1)?hx:-hx, ly=(i&2)?hy:-hy, lz=(i&4)?hz:-hz; p[i]=(V3){bx->x+lx*c+lz*s, bx->y+ly, bx->z-lx*s+lz*c};}
    static const int faces[6][4]={{4,5,7,6},{1,0,2,3},{5,1,3,7},{0,4,6,2},{6,7,3,2},{0,1,5,4}};
    for(int f=0;f<6;f++){
        V3 a=p[faces[f][0]], b=p[faces[f][1]], cc=p[faces[f][2]]; V3 n=normv(cross(sub(b,a), sub(cc,a)));
        V3 wn=cross(sub(b,a), sub(cc,a)); if(dot(wn, sub(campos,a))<=0.f) continue;
        float diff=fmaxf(0.f,dot(n,keydir)); float shade=(n.y>0?amb_r:amb_r*0.72f)+key_r*diff;
        V3 fc=sub((V3){(a.x+b.x+cc.x+p[faces[f][3]].x)*0.25f,(a.y+b.y+cc.y+p[faces[f][3]].y)*0.25f,(a.z+b.z+cc.z+p[faces[f][3]].z)*0.25f}, campos);
        float dist=sqrtf(dot(fc,fc))+1e-6f; float fog=1.f-expf(-fog_density*fmaxf(0.f,dist-5.f)); if(fog>0.88f) fog=0.88f;
        float lit=bx->em>0.5f?1.15f:shade;
        P3 v[4]; for(int k=0;k<4;k++){V3 tc=(V3){dot(sub(p[faces[f][k]],campos),rightv), dot(sub(p[faces[f][k]],campos),upv), dot(sub(p[faces[f][k]],campos),fwdv)}; v[k]=(P3){tc.x,tc.y,tc.z};}
        quad(v,4, bx->r*lit*(1-fog)+fog_r*fog, bx->g*lit*(1-fog)+fog_g*fog, bx->b*lit*(1-fog)+fog_b*fog);
    }
}
static void add_char(float x,float z,float yaw,float scale,int torso,int hair,int skin,int legs,float phase,int pose,int red){
    float tr,tg,tb,hr,hg,hb,sr,sg,sb,lr,lg,lb; rgb(&tr,&tg,&tb,torso); rgb(&hr,&hg,&hb,hair); rgb(&sr,&sg,&sb,skin); rgb(&lr,&lg,&lb,legs);
    (void)red;
    float bob = pose==1 ? 0.12f*fabsf(sinf(phase*6.f)) : 0.f; float y=bob; if(pose==2) y=-1.0f;
    float sw = pose==1 ? 0.45f*sinf(phase*6.f) : 0.f; float leglen = pose==2?1.2f:1.6f;
    add_box(x,0.02f,z,3.0f*scale,0.02f,2.0f*scale,yaw,0.05f,0.05f,0.07f,0.f);
    add_box(x-0.5f*scale,(y+leglen*0.5f)*scale,z+sw*scale,0.7f*scale,leglen*scale,0.8f*scale,yaw,lr,lg,lb,0.f);
    add_box(x+0.5f*scale,(y+leglen*0.5f)*scale,z-sw*scale,0.7f*scale,leglen*scale,0.8f*scale,yaw,lr,lg,lb,0.f);
    float ty=(y+leglen+1.05f)*scale; add_box(x,ty,z,1.9f*scale,2.1f*scale,1.1f*scale,yaw,tr,tg,tb,0.f);
    float armY=(y+leglen+1.0f + (pose==3?0.8f:0.f))*scale; float az=pose==2?0.8f*scale:-sw*0.7f*scale;
    add_box(x-1.35f*scale,armY,z+az,0.6f*scale,1.8f*scale,0.65f*scale,yaw,tr,tg,tb,0.f);
    add_box(x+1.35f*scale,armY,z+az,0.6f*scale,1.8f*scale,0.65f*scale,yaw,tr,tg,tb,0.f);
    float hy2=(y+leglen+2.1f+0.9f)*scale;
    add_box(x,hy2,z,1.55f*scale,1.6f*scale,1.45f*scale,yaw,sr,sg,sb,0.f);
    add_box(x,hy2+0.85f*scale,z,1.65f*scale,0.35f*scale,1.55f*scale,yaw,hr,hg,hb,0.f);
    float c2=cosf(yaw), s2=sinf(yaw), ez=0.74f*scale;
    add_box(x-0.34f*scale*c2+ez*s2,hy2+0.12f*scale,z+0.34f*scale*s2+ez*c2,0.2f*scale,0.22f*scale,0.08f*scale,yaw,0.08f,0.08f,0.10f,0.f);
    add_box(x+0.34f*scale*c2+ez*s2,hy2+0.12f*scale,z-0.34f*scale*s2+ez*c2,0.2f*scale,0.22f*scale,0.08f*scale,yaw,0.08f,0.08f,0.10f,0.f);
    add_box(x+ez*s2,hy2-0.32f*scale,z+ez*c2,0.4f*scale,0.1f*scale,0.08f*scale,yaw,0.42f,0.22f,0.22f,0.f);
}
static void add_train_car(float cx, float cz, float roofY, int detached, float drop, int redTheme){
    float baseY = roofY - 3.2f + (detached? -drop : 0.f);
    float rr=redTheme?0.55f:0.30f, rg=redTheme?0.18f:0.34f, rb=redTheme?0.18f:0.42f;
    float wr=redTheme?0.42f:0.22f, wg=redTheme?0.16f:0.24f, wb=redTheme?0.16f:0.30f;
    /* body */
    add_box(cx, baseY+1.6f, cz, 7.5f, 3.2f, 4.2f, 0.f, rr,rg,rb,0.f);
    add_box(cx, baseY+3.3f, cz, 7.6f, 0.25f, 4.3f, 0.f, wr,wg,wb,0.f);
    /* wheels */
    for(int sx=-1;sx<=1;sx+=2) for(int sz=-1;sz<=1;sz+=2)
        add_box(cx+sx*2.6f, baseY-0.2f, cz+sz*1.6f, 1.0f, 1.0f, 0.5f, 0.f, 0.18f,0.18f,0.20f,0.f);
    /* roof platform (city stands here) */
    add_box(cx, roofY+0.2f, cz, 8.2f, 0.4f, 4.8f, 0.f, 0.36f,0.36f,0.40f,0.f);
    /* little railing posts */
    for(int sx=-3;sx<=3;sx+=3) for(int sz=-1;sz<=1;sz+=2)
        add_box(cx+sx, roofY+0.9f, cz+sz*2.2f, 0.18f, 1.2f, 0.18f, 0.f, 0.25f,0.25f,0.28f,0.f);
}
static void sky_grad(float tr,float tg,float tb,float br,float bg,float bb,int stars){
    for(int y=0;y<H;y++){ float u=(float)y/(float)H; unsigned char R=(unsigned char)((tr*(1-u)+br*u)*255.f); unsigned char G=(unsigned char)((tg*(1-u)+bg*u)*255.f); unsigned char B=(unsigned char)((tb*(1-u)+bb*u)*255.f);
        for(int x=0;x<W;x++){int i=(y*W+x)*3; fb[i]=R; fb[i+1]=G; fb[i+2]=B;}
    }
    if(stars) for(int k=0;k<80;k++){int x=(k*131+17)%W, y=(k*73+9)%(H/2); int i=(y*W+x)*3; fb[i]=240; fb[i+1]=235; fb[i+2]=210;}
}
static void add_cloud(float x,float y,float z,float s){
    add_box(x,y,z,4.5f*s,1.2f*s,2.4f*s,0.f,0.92f,0.93f,0.96f,0.f);
    add_box(x+1.8f*s,y+0.6f*s,z,2.8f*s,1.0f*s,2.0f*s,0.f,0.95f,0.96f,0.98f,0.f);
    add_box(x-2.0f*s,y+0.3f*s,z+0.3f,2.4f*s,0.9f*s,1.8f*s,0.f,0.90f,0.92f,0.95f,0.f);
}
static void build_scene(float t){
    nb=0;
    int night = (t>=100.0f);
    float sr,sg,sb,mr,mg,mb; /* sky top, horizon */
    if (t < 64.8f){ rgb(&sr,&sg,&sb,0x4a6fa5); rgb(&mr,&mg,&mb,0x9bb8d8); fog_r=0.72f; fog_g=0.80f; fog_b=0.90f; fog_density=0.006f; keydir=normv((V3){0.5f,0.9f,0.6f}); key_r=0.95f; key_g=0.92f; key_b=0.84f; amb_r=0.52f; amb_g=0.58f; amb_b=0.68f; }
    else if (t < 100.0f){ rgb(&sr,&sg,&sb,0xd0703a); rgb(&mr,&mg,&mb,0xf2c48a); fog_r=0.95f; fog_g=0.72f; fog_b=0.55f; fog_density=0.007f; keydir=normv((V3){0.8f,0.25f,0.5f}); key_r=1.0f; key_g=0.70f; key_b=0.45f; amb_r=0.55f; amb_g=0.42f; amb_b=0.45f; }
    else { rgb(&sr,&sg,&sb,0x1a1830); rgb(&mr,&mg,&mb,0x3a2a4a); fog_r=0.22f; fog_g=0.20f; fog_b=0.32f; fog_density=0.010f; keydir=normv((V3){0.3f,0.7f,0.5f}); key_r=0.55f; key_g=0.52f; key_b=0.70f; amb_r=0.30f; amb_g=0.30f; amb_b=0.45f; }
    sky_grad(sr,sg,sb,mr,mg,mb, night);
    /* sun/moon */
    if(t<100.0f) add_box(18.f, 22.f, -55.f, 6.f,6.f,1.f,0.f,1.0f,0.82f,0.45f,1.f);
    else add_box(-12.f, 24.f, -55.f, 3.5f,3.5f,1.f,0.f,0.95f,0.94f,0.85f,1.f);
    /* clouds below/around */
    float drift = fmodf(t*0.8f, 40.f);
    for(int k=-4;k<=6;k++){ add_cloud(k*18.f - drift, -6.f + (k&1)*1.5f, -18.f - (k&1)*6.f, 1.4f + 0.2f*(k&2)); }
    for(int k=-2;k<=4;k++){ add_cloud(k*22.f - drift*0.6f, -10.f, -35.f, 2.0f); }

    /* tracks */
    for(int i=-20;i<30;i++){ float z = -i*6.f; add_box(-2.2f,-7.0f,z,0.5f,0.4f,5.8f,0.f,0.45f,0.45f,0.48f,0.f); add_box(2.2f,-7.0f,z,0.5f,0.4f,5.8f,0.f,0.45f,0.45f,0.48f,0.f);
        add_box(0.f,-7.2f,z,5.2f,0.2f,1.2f,0.f,0.36f,0.28f,0.22f,0.f); }
    /* our train cars (moving feel by static world; camera moves) */
    float roofY = 0.0f;
    /* front cars receding into fog */
    add_train_car(0, -52, roofY, 0,0,0);
    add_train_car(0, -40, roofY, 0,0,0);
    add_train_car(0, -28, roofY, 0,0,0);
    add_train_car(0, -16, roofY, 0,0,0);
    /* mid cars with people */
    add_train_car(0, -4, roofY, 0,0,0);
    add_train_car(0, 8, roofY, 0,0,0);
    /* last car (Kabir's) - may detach at end */
    float drop = (t>130.2f) ? fminf(18.f, (t-130.2f)*6.f) : 0.f;
    int detached = (t>130.2f);
    add_train_car(0, 20, roofY, detached, drop, 0);

    /* crowd on roofs (small blocky figures) */
    for(int car=0; car<5; car++){
        float cz = -40 + car*12.f;
        for(int i=0;i<5;i++){
            float x = -2.5f + i*1.3f; float z = cz -1.5f + (i%2)*1.2f;
            int pose = 0;
            add_char(x, z, 0.f, 0.55f, (i%2)?0x3b6ea5:0x4a8a6a, 0x3a2a22, 0xd9a27a, 0x3c4657, t+i, pose, 0);
        }
    }

    /* key characters on last cars */
    if (t < 64.8f) {
        /* Kabir (last) and Dadaji (ahead) */
        add_char(0.0f, 19.5f, 3.14f, 0.75f, 0x2f7d8c, 0x3a2a22, 0xd9a27a, 0x3c4657, t, 0, 0); /* Kabir looks back */
        add_char(0.0f, 16.8f, 3.14f, 0.78f, 0x7a4a9a, 0xe6e2da, 0xc79370, 0x4a3a50, t, 0, 0); /* Dadaji */
        /* small houses/props on roof */
        add_box(-2.5f,1.2f,8.0f,1.6f,1.6f,1.4f,0.f,0.65f,0.55f,0.45f,0.f);
        add_box(2.5f,1.0f,-4.0f,1.2f,1.2f,1.2f,0.f,0.55f,0.45f,0.38f,0.f);
    } else if (t < 81.3f) {
        /* whistle not blown: people waiting */
        add_char(0.0f, 19.5f, 3.14f, 0.75f, 0x2f7d8c, 0x3a2a22, 0xd9a27a, 0x3c4657, t, 0, 0);
        add_char(0.0f, 16.8f, 3.14f, 0.78f, 0x7a4a9a, 0xe6e2da, 0xc79370, 0x4a3a50, t, 0, 0);
        add_box(-2.5f,1.2f,8.0f,1.6f,1.6f,1.4f,0.f,0.65f,0.55f,0.45f,0.f);
    } else if (t < 96.5f) {
        /* Kabir runs over people toward front */
        float u=(t-81.3f)/(96.5f-81.3f); float kz = 19.5f - u*28.f;
        add_char(0.0f, kz, 0.0f, 0.75f, 0x2f7d8c, 0x3a2a22, 0xd9a27a, 0x3c4657, t, 1, 0);
        add_char(0.0f, 16.8f, 3.14f, 0.78f, 0x7a4a9a, 0xe6e2da, 0xc79370, 0x4a3a50, t, 0, 0);
        /* wedding/teacher markers */
        add_char(-1.8f, 8.0f, 0.3f, 0.55f, 0xf2c230, 0x4a2c1d, 0xf0d0b0, 0x2b3a67, t, 3, 0);
        add_char(1.8f, 2.0f, -0.2f, 0.55f, 0x3b7a4a, 0xd97b32, 0x8a5a3a, 0x2e3a32, t, 0, 0);
    } else if (t < 100.5f) {
        add_char(0.0f, 19.5f, 3.14f, 0.75f, 0x2f7d8c, 0x3a2a22, 0xd9a27a, 0x3c4657, t, 0, 0);
        add_char(0.0f, 16.8f, 3.14f, 0.78f, 0x7a4a9a, 0xe6e2da, 0xc79370, 0x4a3a50, t, 0, 0);
    } else {
        /* second red train appears to the side */
        float approach = fminf(1.f, (t-100.5f)/6.f);
        float rx = 10.5f - 3.5f*approach; /* slides closer */
        for(int cidx=-4;cidx<4;cidx++){ float cz=-40 + cidx*12.f; add_train_car(rx, cz, roofY, (t>130.2f && cidx==3), (t>130.2f)?fminf(18.f,(t-130.2f)*6.f):0.f, 1); }
        /* red crowd */
        for(int car=0; car<5; car++){ float cz=-40+car*12.f; for(int i=0;i<5;i++){ float x=rx-2.2f+i*1.1f; float z=cz-1.2f+(i%2)*1.1f; add_char(x,z,0.f,0.52f,0xc23a3a,0x2a1a1a,0xd9a27a,0x3a2a2a,t+i,0,1);} }
        /* red girl at front */
        add_char(rx, -16.f, 3.14f, 0.75f, 0xd94a4a, 0x2a1a1a, 0xf0d0b0, 0x5a2a2a, t, 0, 1);
        /* Kabir on our side looking at her */
        float kz = (t<120.4f) ? 0.0f : 6.0f;
        add_char(2.2f, kz, 1.2f, 0.75f, 0x2f7d8c, 0x3a2a22, 0xd9a27a, 0x3c4657, t, 0, 0);
        /* dadaji still behind on our train */
        add_char(0.0f, 16.8f, 3.14f, 0.78f, 0x7a4a9a, 0xe6e2da, 0xc79370, 0x4a3a50, t, 0, 0);
        /* falling marker sparks at detach */
        if (t>130.2f){ add_box(0.f, roofY-2.f-drop*0.5f, 20.f, 2.f,0.6f,2.f,0.f,1.0f,0.6f,0.2f,1.f); add_box(rx, roofY-2.f-drop*0.5f, -4.f, 2.f,0.6f,2.f,0.f,1.0f,0.4f,0.2f,1.f); }
    }
}
static void camera_for(float t){
    /* cinematic: wide establishing, close-ups, tracking run, reveal */
    if (t < 10.9f) {
        float u=t/10.9f; camera((V3){14.f-4.f*u, 12.f-2.f*u, 36.f-10.f*u}, (V3){0.f, 2.5f, 6.f}, 0.75f);
    } else if (t < 20.8f) {
        float u=(t-10.9f)/9.9f; camera((V3){-8.f+2.f*u, 7.f, 28.f-4.f*u}, (V3){0.f, 3.0f, 18.f}, 0.70f);
    } else if (t < 30.4f) {
        float u=(t-20.8f)/9.6f; camera((V3){6.f-u*2.f, 5.5f, 24.f-u*3.f}, (V3){0.f, 3.2f, 18.f}, 0.75f);
    } else if (t < 41.6f) {
        float u=(t-30.4f)/11.2f; camera((V3){3.5f-u, 4.2f, 22.f-u*2.f}, (V3){0.f, 3.4f, 18.5f}, 0.85f); /* close Dadaji/Kabir */
    } else if (t < 54.0f) {
        float u=(t-41.6f)/12.4f; camera((V3){-5.f+u*2.f, 6.0f, 10.f+u*4.f}, (V3){0.f, 3.0f, 10.f}, 0.80f);
    } else if (t < 64.8f) {
        float u=(t-54.0f)/10.8f; camera((V3){10.f-u*3.f, 9.0f-u*2.f, -5.f+u*8.f}, (V3){0.f, 2.5f, -10.f}, 0.75f); /* front driver/fog */
    } else if (t < 73.5f) {
        float u=(t-64.8f)/8.7f; camera((V3){4.f, 5.0f, 26.f-u*3.f}, (V3){0.f, 3.3f, 18.5f}, 0.85f); /* tense close */
    } else if (t < 81.3f) {
        float u=(t-73.5f)/7.8f; camera((V3){-3.5f, 3.8f, 22.f-u}, (V3){0.f, 3.5f, 18.0f}, 0.90f);
    } else if (t < 96.5f) {
        float u=(t-81.3f)/15.2f; float kz = 19.5f - u*28.f; camera((V3){5.f, 5.5f, kz+10.f}, (V3){0.5f, 3.2f, kz}, 0.80f); /* track run */
    } else if (t < 100.5f) {
        float u=(t-96.5f)/4.0f; camera((V3){2.5f, 4.0f, 24.f-u*2.f}, (V3){0.f, 3.4f, 18.5f}, 0.90f);
    } else if (t < 111.5f) {
        float u=(t-100.5f)/11.0f; camera((V3){-10.f+u*2.f, 7.5f, 2.f-u*6.f}, (V3){4.f, 3.2f, -6.f}, 0.75f); /* reveal other train */
    } else if (t < 123.6f) {
        float u=(t-111.5f)/12.1f; camera((V3){-2.f+u, 4.2f, -10.f+u*6.f}, (V3){3.5f, 3.3f, -8.f+u*4.f}, 0.85f); /* faceoff */
    } else if (t < 130.2f) {
        float u=(t-123.6f)/6.6f; camera((V3){4.f-u, 5.0f, 10.f+u*6.f}, (V3){1.5f, 3.0f, 6.f}, 0.80f);
    } else {
        float u=fminf(1.f,(t-130.2f)/9.0f); camera((V3){12.f+u*4.f, 10.f+u*6.f, 22.f+u*8.f}, (V3){2.f, 1.5f-u, 8.f}, 0.70f); /* pull back as cars fall */
    }
}

int main(int argc,char **argv){
    int max_frames=(argc>1)?atoi(argv[1]):999999;
    float total=139.5f;
    fb=malloc(W*H*3); izb=malloc(W*H*sizeof(float));
    int nframes=(int)(total*FPS);
    for(int fidx=0; fidx<nframes && fidx<max_frames; fidx++){
        float t=(float)fidx/FPS;
        camera_for(t);
        build_scene(t);
        for(int i=0;i<W*H;i++) izb[i]=-1e30f;
        for(int i=0;i<nb;i++) draw_box(&boxes[i]);
        /* vignette */
        for(int y=0;y<H;y++) for(int x=0;x<W;x++){
            float nx=(x-W*0.5f)/(W*0.5f), ny=(y-H*0.55f)/(H*0.5f);
            float v=1.f - 0.35f*(nx*nx + ny*ny);
            if(v<0.55f) v=0.55f; if(v>1.f) v=1.f;
            int i=(y*W+x)*3; fb[i]=(unsigned char)(fb[i]*v); fb[i+1]=(unsigned char)(fb[i+1]*v); fb[i+2]=(unsigned char)(fb[i+2]*v);
        }
        fwrite(fb,1,W*H*3,stdout); if(fflush(stdout)!=0) break;
    }
    return 0;
}
