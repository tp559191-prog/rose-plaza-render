/* Pure C software 3D rasterizer for the blocky Hindi story video.
   Outputs raw RGB24 frames (270x480, 24 fps) to stdout; ffmpeg upscales, burns Hindi captions and mixes audio.
   Compile: cc -O3 -o /data/data/com.termux/files/usr/tmp/opencode/render3d src/render3d.c -lm */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

#define W 270
#define H 480
#define FPS 24
#define MAXB 900
#define NEAR 0.25f

typedef struct { float x, y, z; } V3;
typedef struct { float x, y, z, sx, sy, sz, yaw, r, g, b, em; } Box;
static unsigned char *fb;
static float *izb;
static int nb;
static Box boxes[MAXB];
static float focal;

static V3 sub(V3 a, V3 b) { return (V3){a.x-b.x, a.y-b.y, a.z-b.z}; }
static V3 cross(V3 a, V3 b) { return (V3){a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x}; }
static float dot(V3 a, V3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
static V3 norm(V3 a) { float l = sqrtf(dot(a,a)) + 1e-8f; return (V3){a.x/l, a.y/l, a.z/l}; }
static void add_box(float x, float y, float z, float sx, float sy, float sz, float yaw, float r, float g, float b, float em) {
    if (nb >= MAXB) return;
    boxes[nb++] = (Box){x,y,z,sx,sy,sz,yaw,r,g,b,em};
}
static void rgb(float *r, float *g, float *b, int hex) {
    *r = ((hex>>16)&255)/255.f; *g = ((hex>>8)&255)/255.f; *b = (hex&255)/255.f;
}

static V3 campos, fwd, right, upv;
static float fog_density;
static float fog_r, fog_g, fog_b;
static V3 keydir;
static float key_r, key_g, key_b, amb_r, amb_g, amb_b;

static void camera(V3 pos, V3 target, float fovy) {
    campos = pos;
    fwd = norm(sub(target, pos));
    right = norm(cross(fwd, (V3){0,1,0}));
    upv = cross(right, fwd);
    focal = (H*0.5f) / tanf(fovy * 0.5f);
}
static V3 to_cam(V3 p) {
    V3 d = sub(p, campos);
    return (V3){dot(d,right), dot(d,upv), dot(d,fwd)};
}

typedef struct { float x, y, z; } P3; /* camera space */

static void tri(P3 a, P3 b, P3 c, float r, float g, float bl) {
    float ax=a.x/a.z, ay=a.y/a.z, az=1.f/a.z;
    float bx=b.x/b.z, by=b.y/b.z, bz=1.f/b.z;
    float cx=c.x/c.z, cy=c.y/c.z, cz=1.f/c.z;
    float sx[3] = {W*0.5f + ax*focal, W*0.5f + bx*focal, W*0.5f + cx*focal};
    float sy[3] = {H*0.5f - ay*focal, H*0.5f - by*focal, H*0.5f - cy*focal};
    float sz[3] = {az, bz, cz};
    float area = (sx[1]-sx[0])*(sy[2]-sy[0]) - (sy[1]-sy[0])*(sx[2]-sx[0]);
    if (fabsf(area) < 0.01f) return;
    float inv = 1.f/area;
    int x0 = (int)fmaxf(0, floorf(fminf(sx[0],fminf(sx[1],sx[2]))));
    int x1 = (int)fminf(W-1, ceilf(fmaxf(sx[0],fmaxf(sx[1],sx[2]))));
    int y0 = (int)fmaxf(0, floorf(fminf(sy[0],fminf(sy[1],sy[2]))));
    int y1 = (int)fminf(H-1, ceilf(fmaxf(sy[0],fmaxf(sy[1],sy[2]))));
    unsigned char R = (unsigned char)fminf(255.f, fmaxf(0.f, r*255.f));
    unsigned char G = (unsigned char)fminf(255.f, fmaxf(0.f, g*255.f));
    unsigned char B = (unsigned char)fminf(255.f, fmaxf(0.f, bl*255.f));
    for (int y=y0; y<=y1; y++) for (int x=x0; x<=x1; x++) {
        float px = x+0.5f, py = y+0.5f;
        float w0 = ((sx[1]-px)*(sy[2]-py) - (sy[1]-py)*(sx[2]-px))*inv;
        float w1 = ((sx[2]-px)*(sy[0]-py) - (sy[2]-py)*(sx[0]-px))*inv;
        float w2 = 1.f - w0 - w1;
        if (w0 < 0 || w1 < 0 || w2 < 0) continue;
        float z = w0*sz[0] + w1*sz[1] + w2*sz[2];
        int idx = y*W + x;
        if (z > izb[idx]) {
            izb[idx] = z;
            fb[idx*3] = R; fb[idx*3+1] = G; fb[idx*3+2] = B;
        }
    }
}

static void quad(P3 *v, int n, float r, float g, float b) {
    P3 cl[12], out[12];
    int cnt = n;
    memcpy(cl, v, n*sizeof(P3));
    /* clip against camera-space z >= NEAR */
    cnt = 0;
    for (int i=0; i<n; i++) {
        P3 a = v[i], c = v[(i+1)%n];
        int ain = a.z >= NEAR, cin = c.z >= NEAR;
        if (ain) cl[cnt++] = a;
        if (ain != cin) {
            float t = (NEAR - a.z)/(c.z - a.z);
            cl[cnt++] = (P3){a.x+t*(c.x-a.x), a.y+t*(c.y-a.y), NEAR};
        }
    }
    if (cnt < 3) return;
    /* project clipped polygon into screen coords stored in out as pseudo camera space with z already divided */
    for (int i=0; i<cnt; i++) {
        out[i].x = cl[i].x / cl[i].z;
        out[i].y = cl[i].y / cl[i].z;
        out[i].z = 1.f / cl[i].z;
    }
    /* fan triangles using a local tri2 that takes already-projected coords */
    for (int i=1; i<cnt-1; i++) {
        P3 A = {out[0].x*focal + W*0.5f, H*0.5f - out[0].y*focal, out[0].z};
        P3 B = {out[i].x*focal + W*0.5f, H*0.5f - out[i].y*focal, out[i].z};
        P3 C = {out[i+1].x*focal + W*0.5f, H*0.5f - out[i+1].y*focal, out[i+1].z};
        /* direct screen-space triangle raster */
        float ax=A.x, ay=A.y, az=A.z, bx=B.x, by=B.y, bz=B.z, cx=C.x, cy=C.y, cz=C.z;
        float area = (bx-ax)*(cy-ay) - (by-ay)*(cx-ax);
        if (fabsf(area) < 0.01f) continue;
        float inv = 1.f/area;
        int x0=(int)fmaxf(0,floorf(fminf(ax,fminf(bx,cx)))), x1=(int)fminf(W-1,ceilf(fmaxf(ax,fmaxf(bx,cx))));
        int y0=(int)fmaxf(0,floorf(fminf(ay,fminf(by,cy)))), y1=(int)fminf(H-1,ceilf(fmaxf(ay,fmaxf(by,cy))));
        unsigned char R=(unsigned char)fminf(255.f,fmaxf(0.f,r*255.f)), G=(unsigned char)fminf(255.f,fmaxf(0.f,g*255.f)), BL=(unsigned char)fminf(255.f,fmaxf(0.f,b*255.f));
        for (int y=y0; y<=y1; y++) for (int x=x0; x<=x1; x++) {
            float px=x+0.5f, py=y+0.5f;
            float w0=((bx-px)*(cy-py)-(by-py)*(cx-px))*inv;
            float w1=((cx-px)*(ay-py)-(cy-py)*(ax-px))*inv;
            float w2=1.f-w0-w1;
            if (w0<0||w1<0||w2<0) continue;
            float z=w0*az+w1*bz+w2*cz;
            int idx=y*W+x;
            if (z>izb[idx]) { izb[idx]=z; fb[idx*3]=R; fb[idx*3+1]=G; fb[idx*3+2]=BL; }
        }
    }
    (void)out;
}

static void draw_box(Box *bx) {
    float c = cosf(bx->yaw), s = sinf(bx->yaw);
    float hx=bx->sx*0.5f, hy=bx->sy*0.5f, hz=bx->sz*0.5f;
    V3 p[8];
    for (int i=0; i<8; i++) {
        float lx = (i&1)?hx:-hx, ly=(i&2)?hy:-hy, lz=(i&4)?hz:-hz;
        p[i] = (V3){bx->x + lx*c + lz*s, bx->y + ly, bx->z - lx*s + lz*c};
    }
    static const int faces[6][4] = {{4,5,7,6},{1,0,2,3},{5,1,3,7},{0,4,6,2},{6,7,3,2},{0,1,5,4}};
    for (int f=0; f<6; f++) {
        V3 a=p[faces[f][0]], b=p[faces[f][1]], cc=p[faces[f][2]];
        V3 n = norm(cross(sub(b,a), sub(cc,a)));
        float diff = fmaxf(0.f, dot(n, keydir));
        float shade = (n.y>0 ? amb_r : amb_r*0.72f) + key_r*diff;
        V3 fc = sub((V3){(a.x+b.x+cc.x+p[faces[f][3]].x)*0.25f,
                          (a.y+b.y+cc.y+p[faces[f][3]].y)*0.25f,
                          (a.z+b.z+cc.z+p[faces[f][3]].z)*0.25f}, campos);
        float dist = sqrtf(dot(fc,fc)) + 1e-6f;
        float fog = 1.f - expf(-fog_density * fmaxf(0.f, dist-6.f));
        if (fog > 0.85f) fog = 0.85f;
        float lit = bx->em > 0.5f ? 1.12f : shade;
        float R = bx->r*lit*(1-fog) + fog_r*fog;
        float G = bx->g*lit*(1-fog) + fog_g*fog;
        float B = bx->b*lit*(1-fog) + fog_b*fog;
        P3 v[4];
        for (int k=0; k<4; k++) { V3 tc = to_cam(p[faces[f][k]]); v[k] = (P3){tc.x, tc.y, tc.z}; }
        /* backface cull in camera space: keep faces whose normal points toward camera */
        V3 na = sub(p[faces[f][1]], p[faces[f][0]]), nb2 = sub(p[faces[f][2]], p[faces[f][0]]);
        V3 wn = cross(na, nb2);
        if (dot(wn, sub(campos, p[faces[f][0]])) <= 0.f) continue;
        quad(v, 4, R, G, B);
    }
}

/* Blocky character: torso, head, hair, eyes, limbs. pose: 0 rest, 1 walk, 2 kneel/dig, 3 cheer */
static void add_char(float x, float z, float yaw, float scale, int torso, int hair, int skin, int legs, float phase, int pose) {
    float tr, tg, tb, hr, hg, hb, sr, sg, sb, lr, lg, lb;
    rgb(&tr,&tg,&tb,torso); rgb(&hr,&hg,&hb,hair); rgb(&sr,&sg,&sb,skin); rgb(&lr,&lg,&lb,legs);
    float bob = pose==1 ? 0.12f*fabsf(sinf(phase*6.f)) : 0.f;
    float y = bob;
    if (pose==2) y = -1.2f;
    float sw = pose==1 ? 0.55f*sinf(phase*6.f) : 0.f;
    float leglen = pose==2 ? 1.3f : 1.7f;
    /* shadow */
    add_box(x, 0.02f, z, 3.2f*scale, 0.02f, 2.2f*scale, yaw, 0.12f, 0.10f, 0.15f, 0.f);
    /* legs */
    add_box(x - 0.55f*scale, (y+leglen*0.5f)*scale, z + sw*scale, 0.75f*scale, leglen*scale, 0.85f*scale, yaw, lr,lg,lb,0.f);
    add_box(x + 0.55f*scale, (y+leglen*0.5f)*scale, z - sw*scale, 0.75f*scale, leglen*scale, 0.85f*scale, yaw, lr,lg,lb,0.f);
    /* torso */
    float ty = (y + leglen + 1.15f)*scale;
    add_box(x, ty, z, 2.1f*scale, 2.3f*scale, 1.25f*scale, yaw, tr,tg,tb,0.f);
    /* arms */
    float armY = (y + leglen + 1.1f + (pose==3?0.9f:0.f))*scale;
    float az = pose==2 ? 0.9f*scale : -sw*0.8f*scale;
    add_box(x - 1.45f*scale, armY, z + az, 0.65f*scale, 2.0f*scale, 0.7f*scale, yaw, tr,tg,tb,0.f);
    add_box(x + 1.45f*scale, armY, z + az, 0.65f*scale, 2.0f*scale, 0.7f*scale, yaw, tr,tg,tb,0.f);
    /* head + hair */
    float hy = (y + leglen + 2.3f + 0.95f)*scale;
    add_box(x, hy, z, 1.7f*scale, 1.75f*scale, 1.6f*scale, yaw, sr,sg,sb,0.f);
    add_box(x, hy + 0.92f*scale, z, 1.8f*scale, 0.4f*scale, 1.7f*scale, yaw, hr,hg,hb,0.f);
    /* eyes on +Z face (toward default camera) */
    float c=cosf(yaw), s=sinf(yaw), ez=0.82f*scale;
    add_box(x - 0.38f*scale*c + ez*s, hy+0.15f*scale, z + 0.38f*scale*s + ez*c, 0.22f*scale, 0.24f*scale, 0.08f*scale, yaw, 0.08f,0.08f,0.10f,0.f);
    add_box(x + 0.38f*scale*c + ez*s, hy+0.15f*scale, z - 0.38f*scale*s + ez*c, 0.22f*scale, 0.24f*scale, 0.08f*scale, yaw, 0.08f,0.08f,0.10f,0.f);
    /* mouth */
    add_box(x + ez*s, hy-0.35f*scale, z + ez*c, 0.45f*scale, 0.12f*scale, 0.08f*scale, yaw, 0.42f,0.22f,0.22f,0.f);
}

static void add_house(float x, float z, float w, float h, int wall, int roof, int night) {
    float wr,wg,wb,rr,rg,rb; rgb(&wr,&wg,&wb,wall); rgb(&rr,&rg,&rb,roof);
    add_box(x, h*0.5f, z, w, h, 5.f, 0.f, wr,wg,wb,0.f);
    add_box(x, h+0.9f, z, w*0.9f, 1.8f, 5.4f, 0.f, rr,rg,rb,0.f);
    add_box(x, h+2.3f, z, w*0.6f, 1.0f, 4.4f, 0.f, rr,rg,rb,0.f);
    for (int k=-1; k<=1; k+=2) {
        if (night || ((int)(x*7+k*13)&3)==0)
            add_box(x+k*w*0.24f, h*0.62f, z+2.55f, 1.1f, 1.4f, 0.1f, 0.f, 1.0f, 0.82f, 0.42f, 1.f);
    }
}

static void sky(float top_r, float top_g, float top_b, float bot_r, float bot_g, float bot_b, int night) {
    for (int y=0; y<H; y++) {
        float u = (float)y / (float)H;
        unsigned char R=(unsigned char)((top_r*(1-u)+bot_r*u)*255.f);
        unsigned char G=(unsigned char)((top_g*(1-u)+bot_g*u)*255.f);
        unsigned char B=(unsigned char)((top_b*(1-u)+bot_b*u)*255.f);
        for (int x=0; x<W; x++) { int i=(y*W+x)*3; fb[i]=R; fb[i+1]=G; fb[i+2]=B; }
    }
    if (night) for (int k=0; k<45; k++) {
        int x=(k*97+13)%W, y=(k*53+7)%(H/2);
        int i=(y*W+x)*3; fb[i]=235; fb[i+1]=230; fb[i+2]=200;
    }
}

static void build_scene(float t) {
    nb = 0;
    int night = (t >= 48.79f && t < 123.20f);
    int gold = (t >= 119.7f && t < 123.20f);
    int coda = (t >= 123.20f);
    float sr,sg,sb, gr,gg,gb, fr,fg,fb;
    if (!night && !coda) { rgb(&sr,&sg,&sb,0x6fa8dc); rgb(&fr,&fg,&fb,0xc4d2ec); rgb(&gr,&gg,&gb,0xb9b1a0); fog_density=0.006f; }
    else if (night) { rgb(&sr,&sg,&sb,0x241b33); rgb(&fr,&fg,&fb,0x2a203d); rgb(&gr,&gg,&gb,0x3b3147); fog_density=0.010f; }
    else { rgb(&sr,&sg,&sb,0xdba474); rgb(&fr,&fg,&fb,0xe8c59d); rgb(&gr,&gg,&gb,0xc2a88b); fog_density=0.007f; }
    sky(sr,sg,sb, fr,fg,fb, night);
    fog_r=fr; fog_g=fg; fog_b=fb;
    keydir = norm((V3){0.45f, 0.85f, 0.65f});
    if (night) { key_r=0.85f; key_g=0.68f; key_b=0.52f; amb_r=0.34f; amb_g=0.30f; amb_b=0.42f; }
    else if (coda) { key_r=0.95f; key_g=0.78f; key_b=0.58f; amb_r=0.55f; amb_g=0.52f; amb_b=0.50f; }
    else { key_r=0.95f; key_g=0.94f; key_b=0.88f; amb_r=0.52f; amb_g=0.58f; amb_b=0.66f; }

    /* ground tiles */
    for (int gx=-4; gx<=4; gx++) for (int gz=-6; gz<=2; gz++) {
        float shade = ((gx+gz)&1) ? 0.96f : 1.04f;
        add_box(gx*8.f, -0.25f, gz*8.f-14.f, 8.f, 0.5f, 8.f, 0.f, gr*shade, gg*shade, gb*shade, 0.f);
    }
    /* town houses in the background */
    int wall = night?0x50445c:(coda?0xe6d7c4:0xe3dacb), roof = night?0x7d3c3c:0x8c4a3c;
    float hz = -38.f;
    add_house(-26, hz, 10, 10, wall, roof, night);
    add_house(-12, hz-3, 9, 8, wall, roof, night);
    add_house(12, hz-2, 10, 11, wall, roof, night);
    add_house(27, hz, 9, 9, wall, roof, night);
    /* fire bowls at night */
    if (night) for (int k=-1; k<=1; k+=2) {
        add_box(k*11.f, 1.2f, -10.f, 1.6f, 2.4f, 1.6f, 0.f, 0.35f,0.30f,0.28f,0.f);
        add_box(k*11.f, 2.9f, -10.f, 1.1f, 1.6f, 1.1f, 0.f, 1.0f,0.55f,0.18f,1.f);
    }

    if (t < 8.82f) {
        /* premise: kids with backpacks, Nib empty-handed */
        add_char(-3.f, 0.f, 0.2f, 1.0f, 0x2f7d8c, 0x3a2a22, 0xd9a27a, 0x3c4657, t, 0);
        add_char(3.2f, -1.f, -0.2f, 1.0f, 0xa63d3d, 0x241c1a, 0xb98562, 0x2b2b33, t, 0);
        add_box(3.2f, 3.0f, -2.1f, 1.6f, 2.0f, 0.9f, 0.f, 0.76f,0.23f,0.23f,0.f);
        add_char(-8.f, -4.f, 0.3f, 0.9f, 0xf2c230, 0x4a2c1d, 0xf0d0b0, 0x2b3a67, t, 0);
        add_box(-8.f, 2.7f, -5.f, 1.5f, 1.8f, 0.9f, 0.f, 0.35f,0.55f,0.35f,0.f);
    } else if (t < 21.49f) {
        /* rule sign + glowing crumb in Nib's pocket */
        add_box(0.f, 9.f, -14.f, 9.f, 5.f, 0.6f, 0.f, 0.25f,0.26f,0.30f,0.f);
        add_box(0.f, 9.f, -13.6f, 8.f, 4.f, 0.2f, 0.f, 0.92f,0.88f,0.78f,0.f);
        add_char(0.f, 0.f, 0.f, 1.25f, 0x2f7d8c, 0x3a2a22, 0xd9a27a, 0x3c4657, t, 0);
        add_box(0.f, 3.0f, 0.9f, 0.65f, 0.55f, 0.25f, 0.f, 1.0f,0.82f,0.36f,1.f);
    } else if (t < 43.27f) {
        /* Nib vs Bram with three bags */
        add_char(-3.5f, 0.f, 0.15f, 1.1f, 0x2f7d8c, 0x3a2a22, 0xd9a27a, 0x3c4657, t, 0);
        add_char(3.5f, -1.f, -0.15f, 1.1f, 0xa63d3d, 0x241c1a, 0xb98562, 0x2b2b33, t, 0);
        add_box(1.8f, 2.8f, -2.4f, 1.4f, 2.0f, 1.0f, 0.f, 0.76f,0.23f,0.23f,0.f);
        add_box(3.8f, 2.8f, -2.4f, 1.4f, 2.0f, 1.0f, 0.f, 0.48f,0.17f,0.17f,0.f);
        add_box(5.8f, 2.8f, -2.4f, 1.4f, 2.0f, 1.0f, 0.f, 0.62f,0.42f,0.23f,0.f);
    } else if (t < 48.79f) {
        /* Dadi in the kitchen */
        add_box(0.f, 0.1f, -12.f, 30.f, 0.2f, 24.f, 0.f, 0.65f,0.53f,0.40f,0.f);
        add_box(0.f, 7.f, -12.f, 30.f, 14.f, 0.6f, 0.f, 0.85f,0.78f,0.70f,0.f);
        add_box(0.f, 2.8f, -4.f, 8.f, 0.5f, 3.f, 0.f, 0.48f,0.31f,0.22f,0.f);
        add_char(0.f, -7.f, 0.f, 1.15f, 0x7a4a9a, 0xe6e2da, 0xc79370, 0x4a3a50, t, 0);
    } else if (t < 60.32f) {
        /* Dig Night: square glows, crowd with bags */
        add_box(0.f, 0.05f, -6.f, 18.f, 0.1f, 12.f, 0.f, 1.0f,0.76f,0.35f,1.f);
        add_char(-7.f, -2.f, 0.2f, 1.0f, 0xa63d3d, 0x241c1a, 0xb98562, 0x2b2b33, t, 0);
        add_char(0.f, 1.f, 0.f, 1.0f, 0x2f7d8c, 0x3a2a22, 0xd9a27a, 0x3c4657, t, 0);
        add_char(7.f, -2.f, -0.2f, 1.0f, 0xf2c230, 0x4a2c1d, 0xf0d0b0, 0x2b3a67, t, 0);
        add_box(-7.f, 2.8f, -3.f, 1.5f, 1.9f, 1.f, 0.f, 0.76f,0.23f,0.23f,0.f);
        add_box(0.f, 2.8f, -0.2f, 1.5f, 1.9f, 1.f, 0.f, 0.55f,0.30f,0.24f,0.f);
        add_box(7.f, 2.8f, -3.f, 1.5f, 1.9f, 1.f, 0.f, 0.23f,0.48f,0.29f,0.f);
    } else if (t < 72.99f) {
        /* Bram and others dig and fail */
        add_char(-2.f, 0.f, 0.1f, 1.1f, 0xa63d3d, 0x241c1a, 0xb98562, 0x2b2b33, t, 2);
        add_char(5.f, -3.f, -0.2f, 1.0f, 0xf2c230, 0x4a2c1d, 0xf0d0b0, 0x2b3a67, t, 2);
        add_box(-2.f, 0.3f, 2.f, 2.f, 0.6f, 1.6f, 0.f, 0.42f,0.33f,0.27f,0.f);
        add_box(-2.f, 2.9f, -1.4f, 1.6f, 2.0f, 1.f, 0.f, 0.76f,0.23f,0.23f,0.f);
    } else if (t < 84.18f) {
        /* Nib's pocket glows */
        add_char(0.f, 0.f, 0.f, 1.35f, 0x2f7d8c, 0x3a2a22, 0xd9a27a, 0x3c4657, t, 0);
        add_box(0.f, 3.1f, 1.1f, 0.9f, 0.7f, 0.3f, 0.f, 1.0f,0.85f,0.38f,1.f);
        add_box(0.f, 3.1f, 1.25f, 2.4f, 2.0f, 0.1f, 0.f, 1.0f,0.78f,0.32f,1.f);
    } else if (t < 91.05f) {
        /* reframe: Nib + Dadi's memory */
        add_char(-2.5f, 0.f, 0.1f, 1.15f, 0x2f7d8c, 0x3a2a22, 0xd9a27a, 0x3c4657, t, 0);
        add_char(4.f, -3.f, -0.1f, 1.0f, 0x7a4a9a, 0xe6e2da, 0xc79370, 0x4a3a50, t, 0);
        add_box(1.f, 6.f, -6.f, 3.f, 3.f, 0.5f, 0.f, 1.0f,0.85f,0.38f,1.f);
    } else if (t < 103.17f) {
        /* the run past the well and broken cart */
        float u = (t-91.05f)/(103.17f-91.05f);
        float nx = -9.f + 18.f*u;
        add_box(-8.f, 1.5f, -4.f, 3.f, 3.f, 3.f, 0.f, 0.55f,0.53f,0.50f,0.f);
        add_box(-8.f, 3.1f, -4.f, 2.f, 0.3f, 2.f, 0.f, 0.12f,0.11f,0.15f,0.f);
        add_box(8.f, 1.0f, -6.f, 3.6f, 0.6f, 2.f, 0.f, 0.48f,0.31f,0.22f,0.f);
        add_char(nx, 0.f, 1.57f, 1.05f, 0x2f7d8c, 0x3a2a22, 0xd9a27a, 0x3c4657, t, 1);
        add_box(nx, 3.1f, 0.9f, 0.6f, 0.5f, 0.25f, 0.f, 1.0f,0.85f,0.38f,1.f);
        add_char(nx-7.f, -2.f, 1.0f, 1.0f, 0xa63d3d, 0x241c1a, 0xb98562, 0x2b2b33, t, 1);
    } else if (t < 123.20f) {
        /* dig + treasure door opens */
        float open = gold ? fminf(1.f, (t-119.7f)/2.5f) : 0.f;
        add_box(0.f, 0.2f, -6.f, 2.f, 0.4f, 2.f, 0.f, 0.42f,0.28f,0.18f,0.f);
        add_box(0.f, 1.6f, -10.f, 8.f, 3.2f, 1.f, 0.f, 0.35f,0.22f,0.16f,0.f);
        add_box(0.f, 4.f + open*1.5f, -10.4f, 7.f*open + 0.2f, 7.f + open*3.f, 0.6f, 0.f, 1.0f,0.85f,0.40f,1.f);
        if (open > 0.1f) add_box(0.f, 0.1f, -4.f, 18.f, 0.1f, 16.f, 0.f, 1.0f,0.78f,0.35f,1.f);
        add_char(-3.5f, 0.f, 0.25f, 1.05f, 0x2f7d8c, 0x3a2a22, 0xd9a27a, 0x3c4657, t, 2);
        add_char(5.f, -1.f, -0.3f, 1.0f, 0xa63d3d, 0x241c1a, 0xb98562, 0x2b2b33, t, 0);
    } else {
        /* coda: late afternoon, happy crowd */
        add_char(0.f, 0.f, 0.f, 1.15f, 0x2f7d8c, 0x3a2a22, 0xd9a27a, 0x3c4657, t, 3);
        add_char(4.5f, -2.f, -0.2f, 1.05f, 0xa63d3d, 0x241c1a, 0xb98562, 0x2b2b33, t, 3);
        add_char(-5.f, -2.f, 0.2f, 1.0f, 0xf2c230, 0x4a2c1d, 0xf0d0b0, 0x2b3a67, t, 3);
        add_char(8.f, -6.f, -0.1f, 0.95f, 0x3b7a4a, 0xd97b32, 0x8a5a3a, 0x2e3a32, t, 3);
    }
}

/* Camera recipes cycling every ~3.2 s inside each phase, with push-in */
static void camera_for(float t, float *nx) {
    float phase_start = 0.f;
    if (t>=8.82f) phase_start=8.82f;
    if (t>=21.49f) phase_start=21.49f;
    if (t>=43.27f) phase_start=43.27f;
    if (t>=48.79f) phase_start=48.79f;
    if (t>=60.32f) phase_start=60.32f;
    if (t>=72.99f) phase_start=72.99f;
    if (t>=84.18f) phase_start=84.18f;
    if (t>=91.05f) phase_start=91.05f;
    if (t>=103.17f) phase_start=103.17f;
    if (t>=123.20f) phase_start=123.20f;
    float local = t - phase_start;
    int shot = (int)(local / 3.2f);
    float u = fmodf(local, 3.2f) / 3.2f;
    int recipe = shot % 4;
    float dist, hy, ty, xoff=0.f, targetx=0.f;
    if (recipe==0) { dist=26.f-5.f*u; hy=11.f-1.f*u; ty=4.2f; }        /* wide push */
    else if (recipe==1) { dist=16.f-3.f*u; hy=6.5f; ty=4.4f; xoff=2.5f; } /* medium three-quarter */
    else if (recipe==2) { dist=10.5f-1.2f*u; hy=5.4f; ty=4.7f; }       /* close-up */
    else { dist=19.f-3.f*u; hy=3.2f; ty=4.5f; xoff=-3.f; }             /* low angle */
    if (t>=43.27f && t<48.79f) { dist=16.f-2.f*u; hy=6.f; ty=4.f; targetx=0.f; }
    if (t>=91.05f && t<103.17f) { float run=(t-91.05f)/(103.17f-91.05f); targetx=-9.f+18.f*run; xoff=0.f; dist=17.f; hy=6.5f; ty=4.3f; }
    if (t>=103.17f && t<123.20f) { targetx=-1.f; xoff=-1.f; dist=15.f-3.f*u; hy=5.5f; ty=4.2f; }
    if (t>=8.82f && t<21.49f) { dist=12.f-1.5f*u; hy=5.8f; ty=4.5f; }
    camera((V3){targetx+xoff, hy, dist}, (V3){targetx, ty, 0.f}, 0.82f);
    *nx = xoff;
}

int main(int argc, char **argv) {
    int max_frames = (argc > 1) ? atoi(argv[1]) : 999999;
    float total = 137.93f;
    fb = malloc(W*H*3); izb = malloc(W*H*sizeof(float));
    int nframes = (int)(total * FPS);
    for (int f=0; f<nframes && f<max_frames; f++) {
        float t = (float)f / FPS;
        float dummy; camera_for(t, &dummy);
        build_scene(t);
        for (int i=0; i<W*H; i++) izb[i] = -1e30f;
        for (int i=0; i<nb; i++) draw_box(&boxes[i]);
        fwrite(fb, 1, W*H*3, stdout);
        if (fflush(stdout) != 0) break;
    }
    return 0;
}
