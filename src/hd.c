#include "game_state.h"
#include "psx_gpu.h"
#include "vid.h"
#include "vid_shadow.h"
#include "vid_reflection.h"
#include "vid_brdf.h"
#include <math.h>
#include "vid_psx_sampling.h"
#include <stdlib.h>
#include <string.h>

#include "hd.h"

#define HD_CASCADE_SIZE 2048
#define HD_LAMP_SIZE 256
#define HD_HEADLIGHT_SIZE 256

uint32 hd_clock_steps(HD_CLOCK *clock, uint64 field, uint32 interval)
{
    uint32 fields = interval ? interval : 1;
    if (clock->fields != fields || field < clock->cursor)
    {
        clock->fields = fields;
        clock->cursor = field;
        clock->advance = 0;
        return 1;
    }

    clock->advance = fields;
    uint64 pending = (field - clock->cursor) / fields;
    // discard suspension debt and keep the fractional field remainder
    if (pending > 8)
    {
        clock->cursor += (pending - 1) * fields;
        return 1;
    }
    return pending > 3 ? 3 : (uint32)pending;
}

float hd_clock_phase(const HD_CLOCK *clock)
{
    uint64 field;
    float fraction = xport_frame_fract(&field);
    if (field < clock->cursor || field - clock->cursor >= clock->fields)
        return 1.0f;
    return ((float)(field - clock->cursor) + fraction) / clock->fields;
}

static const char ui_vertex[] = "layout(location=0) in vec4 pos;layout(location=1) in vec2 uv;layout(location=2) in vec4 color;"
                                "layout(location=3) in vec4 needle;layout(location=4) in vec4 bounds;layout(location=5) in uvec4 tex;layout(location=6) in uvec2 window;"
                                "uniform vec4 uDraw[2];out vec2 vUV;out vec4 vColor;out float vDepth;out vec2 vFog;"
                                "flat out uvec4 info;flat out uvec2 tw;flat out vec4 clipBox;out vec2 pixel;"
                                "void main(){pixel=pos.xy;if(pos.w>0.){float a=pos.w==1.?uDraw[1].y:uDraw[1].z;"
                                "float c=cos(a),s=sin(a);pixel+=mat2(c,s,-s,c)*needle.xy/16.;}gl_Position=vec4((pixel-uDraw[0].xy)*uDraw[0].zw,0.,1.);if(pos.z==2.)gl_Position.x/=1.-uDraw[1].x;else gl_Position.x+=pos.z*uDraw[1].x;"
                                "vUV=uv;vColor=color/255.;vDepth=0.;vFog=vec2(0);info=tex;tw=window;clipBox=bounds;}";

#define HD_VRAM_GLSL \
    VID_PSX_SAMPLING_GLSL \
    "uint vidPsxWord(ivec2 p){uvec4 c=uvec4(round(texelFetch(uTex,p,0)*vec4(31,31,31,1)));" \
    "return (c.r<<11u)|(c.g<<6u)|(c.b<<1u)|c.a;}"

static const char ui_fragment[] = HD_VRAM_GLSL "flat in uvec4 info;flat in uvec2 tw;flat in vec4 clipBox;in vec2 pixel;"
                                               "void main(){if(any(lessThan(pixel,clipBox.xy))||any(greaterThanEqual(pixel,clipBox.zw)))discard;"
                                               "if((info.z&32u)!=0u){ivec2 p=ivec2(floor(vUV));int x=p.x*3;"
                                               "ivec2 a=ivec2(x/2,p.y);uint pair=vidPsxWord(a)|(vidPsxWord(a+ivec2(1,0))<<16u);"
                                               "pair>>=uint((x&1)*8);outColor=vec4(vec3(uvec3(pair,pair>>8u,pair>>16u)&255u)/255.,1.);return;}"
                                               "vec3 rgb=vColor.rgb;"
                                               "if((info.z&64u)!=0u){uint word;vec4 c=vidPsxSample(vUV,info.x,info.y,ivec4(0,0,ivec2(tw)),0u,info.w,true,false,word);"
                                               "if(c.a==0.)discard;rgb=c.rgb*((info.z&1u)!=0u?vec3(1.):rgb*(255./128.));}"
                                               "else if((info.z&4u)!=0u){uint w=tw.x|(tw.y<<16u);ivec2 m=ivec2(w&31u,(w>>5u)&31u)*8;"
                                               "ivec2 o=ivec2((w>>10u)&31u,(w>>15u)&31u)*8;"
                                               "ivec2 p=((ivec2(floor(vUV))&255)&(~m))|(o&m);"
                                               "vec4 c=vidPsxColor(vidPsxDecode(info.x,info.y,p),info.w,false);if(c.a==0.)discard;"
                                               "rgb=c.rgb*((info.z&1u)!=0u?vec3(1.):rgb*(255./128.));}"
                                               "outColor=vec4(min(rgb,vec3(1.)),vColor.a);}";

typedef enum
{
    HD_UI,
    HD_COURSE,
    HD_REAR,
    HD_PREVIEW_BODY,
    HD_PREVIEW_FLOOR
} HD_PASS;

typedef struct
{
    HD_PASS pass;
    uint32 index, first, count, blend, mask;
    sint32 backdrop;
} HD_RANGE;

static struct
{
    VID_SHADER *shader;
    VID_TEXTURE *vram;
    VID_TARGET *target;
    VID_MATERIAL *materials[4][4];
    VID_GEOMETRY *mesh;
    HD_RANGE *ranges;
    uint32 capacity, used, range_capacity, count, version;
    PSX_RECT page;

    struct
    {
        uintptr start, end;
        sint32 edge, filtered, replaced;
    } anchors[16];

    uint32 anchor_count;

    struct
    {
        const uint8 *packet;
        uint32 slot;
        sint32 x, y;
        float previous, angle;
        sint16 local[8];
    } needles[2];

    uint32 needle_count, last_needles;
    sint32 active, dirty, recording, backdrop;
} hd;

static void hd_preview_free(void);

void hd_free(void)
{
    race_pause_release();
    hd_preview_free();
    gpu_set_draw_observer(NULL, NULL);
    for (uint32 i = 0; i < 4; ++i)
    {
        for (uint32 j = 0; j < 4; ++j)
        {
            if (hd.materials[i][j])
                vid_mat_free(hd.materials[i][j]);
        }
    }
    hd_course_release();
    if (hd.target)
        vid_target_free(hd.target);
    if (hd.mesh)
        vid_mesh_free(hd.mesh);
    if (hd.shader)
        vid_shader_free(hd.shader);
    if (hd.vram)
        vid_tex_free(hd.vram);
    free(hd.ranges);
    memset(&hd, 0, sizeof(hd));
}

static void hd_resources(void)
{
    if (!hd.shader)
    {
        hd.shader = vid_shader_create(ui_vertex, ui_fragment);
        hd.vram = vid_tex_create_fmt(GPU_VRAM_WIDTH, GPU_VRAM_HEIGHT, VID_RGBA5551);
        hd.target = vid_target_create_masked();
        if (!hd.shader || !hd.vram || !hd.target)
            game_failure("HD resources", 0);
        hd.version = gpu_vram_version() - 1;
    }
    uint32 version = gpu_vram_version();
    if (version != hd.version)
    {
        memcpy(vid_tex_data(hd.vram), VRAM, sizeof(VRAM));
        vid_tex_commit(hd.vram);
        hd.version = version;
    }
}

#define HD_LIGHT_GLSL \
    "uniform vec4 uDraw[72];" \
    "vec4 projectLight(vec3 world){vec4 p=vec4(world,1.);" \
    "return vec4(dot(uDraw[6],p),dot(uDraw[7],p),dot(uDraw[8],p),dot(uDraw[9],p));}"

static const char world_vertex[] = HD_LIGHT_GLSL "layout(location=0) in vec4 pos;layout(location=1) in vec2 uv;layout(location=2) in vec4 color;"
                                                 "layout(location=3) in vec4 normal;layout(location=4) in vec4 origin;"
                                                 "layout(location=5) in uvec4 tex;layout(location=6) in uvec2 region;"
                                                 "out vec2 vUV;out vec4 vColor;out float vDepth;out vec2 vFog;"
                                                 "flat out uvec4 info;flat out uvec2 bounds;out vec3 world;out vec3 surfaceNormal;out vec2 reflectUV;"
                                                 "void main(){world=pos.xyz+origin.xyz;info=tex;reflectUV=vec2(0);surfaceNormal=vec3(0);"
                                                 "if((tex.z&16u)!=0u){vec4 q=vec4(pos.xyz,1);"
                                                 "int bone=(tex.z&64u)!=0u?int(tex.w):11;world=vec3(dot(uDraw[bone],q),dot(uDraw[bone+1],q),dot(uDraw[bone+2],q));"
                                                 "if((tex.z&64u)!=0u){info.x=uint(uDraw[14].w);info.w=0u;}if(info.y==194u||info.y==195u){info.z=(info.z&~32u)|256u;if(uDraw[15].w>0.)info.y^=1u;}info.y+=uint(uDraw[14].x);vec3 n=vec3(dot(uDraw[bone].xyz,normal.xyz),dot(uDraw[bone+1].xyz,normal.xyz),dot(uDraw[bone+2].xyz,normal.xyz));"
                                                 "surfaceNormal=n;reflectUV=64.+vec2(dot(uDraw[0].xyz,n),-dot(uDraw[1].xyz,n))*uDraw[14].y;}"
                                                 "if((tex.z&128u)!=0u){vec2 right=uDraw[0].xz;"
                                                 "if(uDraw[10].w>0.&&uDraw[10].y==0.)right=vec2(uDraw[7].y,-uDraw[6].y);"
                                                 "world.xz+=normalize(right)*origin.w;}"
                                                 "vec3 p=world-uDraw[3].xyz;"
                                                 "vec3 eye=vec3(dot(uDraw[0].xyz,p),dot(uDraw[1].xyz,p),dot(uDraw[2].xyz,p));"
                                                 "vec4 proj=uDraw[4];float z=eye.z;float n=uDraw[3].w;float f=262144.;"
                                                 "gl_Position=vec4(eye.xy*proj.xy+proj.zw*z,((f+n)*z-2.*n*f)/(f-n),z);"
                                                 "if(uDraw[10].w>0.)gl_Position=projectLight(world);"
                                                 "else if((tex.z&2048u)!=0u)gl_Position.z-=.04*n+2.e-7*z;"
                                                 "vUV=uv+vec2(.5);vColor=color/255.;vDepth=z;vFog=vec2(0);bounds=region;}";

static const char shadow_fragment[] = HD_VRAM_GLSL "flat in uvec4 info;void main(){if((info.z&4u)!=0u&&vidPsxDecode(info.x,info.y,ivec2(floor(vUV))&255)==0u)discard;"
                                                   "outColor=vec4(0);}";

// filter the window mask with the same texel centers and bounds as the body texture
#define HD_GLASS_GLSL \
    "float pane(ivec2 p){uint x=uint(p.x);uint index=(vidPsxWord(ivec2(int((info.x&15u)*64u+(x>>2u)),int((info.x&16u)*16u)+p.y))>>((x&3u)*4u))&15u;" \
    "return float((info.w>>index)&1u);}" \
    "float glassCoverage(){if(info.w==0u)return 0.;ivec2 lo=ivec2(bounds&255u),hi=lo+ivec2(bounds>>8u);" \
    "vec2 uv=vUV-.5;ivec2 p=ivec2(floor(uv)),a=clamp(p,lo,hi),b=clamp(p+1,lo,hi);vec2 f=fract(uv);" \
    "return mix(mix(pane(a),pane(ivec2(b.x,a.y)),f.x),mix(pane(ivec2(a.x,b.y)),pane(b),f.x),f.y);}"

#define HD_ALBEDO_GLSL \
    "if((info.z&4u)!=0u){ivec2 lo=ivec2(bounds&255u);ivec2 size=ivec2(bounds>>8u)+1;" \
    "uint nearest;vec4 c=vidPsxSample(vUV-vec2(lo),info.x,info.y,ivec4(lo,size),0u,(info.z&16u)!=0u?0u:info.w,true,false,nearest);" \
    "if(c.a==0.)discard;rgb=c.rgb*((info.z&1u)!=0u?vec3(1.):rgb*(255./128.));}"

// averaging four half-texel shifts of the 1:2:1 tent gives a separable 1:3:3:1 kernel
#define HD_NEAR_TENT_GLSL \
    "float nearTent4(vec3 q,float layer,vec2 texel,vec2 slope){" \
    "vec2 a=.5*texel,b=vec2(a.x,-a.y);" \
    "vec3 da=vec3(a,dot(slope,a)),db=vec3(b,dot(slope,b));" \
    "return .25*(vidShadowTent3Array(uAux0,q-da,layer,texel,slope)+" \
    "vidShadowTent3Array(uAux0,q+da,layer,texel,slope)+" \
    "vidShadowTent3Array(uAux0,q-db,layer,texel,slope)+" \
    "vidShadowTent3Array(uAux0,q+db,layer,texel,slope));}"

#define HD_WORLD_LIGHTING(paint) \
    VID_BRDF_GLSL "in vec3 surfaceNormal;" \
                  "float paintSpec(vec3 n,vec3 eye,vec3 l){return vidBrdfSpecular(vec3(.30,.04,1.),vec2(.12,.04),n,eye,l);}" HD_VRAM_GLSL HD_LIGHT_GLSL VID_SHADOW_SAMPLING_GLSL "uniform highp sampler2DArrayShadow uAux0,uAux2;" HD_NEAR_TENT_GLSL "float sunBias(vec2 slope,vec2 texel){return .000018+min(.002,dot(abs(slope),texel));}" \
                  "flat in uvec4 info;flat in uvec2 bounds;in vec3 world;in vec2 reflectUV;" HD_GLASS_GLSL "void main(){vec3 rgb=vColor.rgb;vec4 light=projectLight(world);" \
                  "vec2 shadowTexel=1./vec2(textureSize(uAux0,0).xy);vec3 q=light.xyz/max(light.w,.001)*.5+.5;" \
                  "vec2 gradient=vidShadowGradient(dFdx(q),dFdy(q));" \
                  "vec3 closeQ=vec3(dot(uDraw[32],vec4(world,1)),dot(uDraw[33],vec4(world,1)),light.z)*.5+.5;" \
                  "vec2 closeSlope=vidShadowGradient(dFdx(closeQ),dFdy(closeQ));" \
                  "if((info.z&512u)!=0u){float winding=dot(cross(uDraw[0].xyz,uDraw[1].xyz),uDraw[2].xyz)*uDraw[4].x*uDraw[4].y;if(gl_FrontFacing!=(winding>0.))discard;}vec3 N=normalize(cross(dFdx(world),dFdy(world)));" HD_ALBEDO_GLSL "vec3 base=rgb;if(uDraw[10].y!=0.)rgb*=.72+.28*smoothstep(.04,.44,max(rgb.r,max(rgb.g,rgb.b)));bool glossy=" paint "&&(info.z&32u)!=0u;vec3 highlight=vec3(0);float sunlight=1.;" \
                  "vec3 eye=vec3(0),normal=N;if(glossy){eye=normalize(uDraw[3].xyz-world);" \
                  "if(dot(surfaceNormal,surfaceNormal)>1.e-10)normal=normalize(surfaceNormal);" \
                  "if(dot(normal,eye)<0.)normal=-normal;}" \
                  "vec2 border=abs(q.xy*2.-1.);float edge=max(border.x,border.y);" \
                  "if(uDraw[10].y==0.&&q.z>0.&&q.z<1.&&edge<1.){float visible=1.;q.z-=sunBias(gradient,shadowTexel);" \
                  "vec2 dist=abs(closeQ.xy*2.-1.);float nearEdge=max(dist.x,dist.y);" \
                  "if(nearEdge>.95)visible=vidShadowTent3Array(uAux0,q,uDraw[10].x,shadowTexel,gradient);" \
                  "if(nearEdge<1.){closeQ.z-=sunBias(closeSlope,shadowTexel);" \
                  "float closeVis=nearTent4(closeQ,2.+uDraw[10].x,shadowTexel,closeSlope);" \
                  "visible=mix(closeVis,visible,smoothstep(.95,1.,nearEdge));}" \
                  "float shade=(1.-visible)*(1.-smoothstep(.95,1.,edge));sunlight=1.-shade;rgb*=1.-((info.z&1024u)!=0u?.575:.38)*shade;}" \
                  "if(glossy&&uDraw[10].y==0.){vec3 sun=normalize(vec3(-uDraw[15].y,1.,-uDraw[15].z));" \
                  "highlight=vec3(1.,.96,.88)*sunlight*paintSpec(normal,eye,sun);}" \
                  "float intensity=0.;for(int i=0;i<int(uDraw[15].x);++i){int k=34+i*4;" \
                  "vec4 w=vec4(world,1);vec4 source=uDraw[k+3];" \
                  "float z=dot(uDraw[k+2],w);vec4 clip=vec4(dot(uDraw[k],w),dot(uDraw[k+1],w),((23040.+48.)*z-2.*23040.*48.)/(23040.-48.),z);" \
                  "vec3 beamQ=clip.xyz/max(clip.w,1.)*.5+.5;" \
                  "vec2 slope=vidShadowGradient(dFdx(beamQ),dFdy(beamQ));" \
                  "if(clip.w>48.&&clip.w<23040.){vec2 cone=beamQ.xy*2.-1.;float beam=1.-smoothstep(.45,1.,length(cone));" \
                  "if(beam>0.){float fade=1.-smoothstep(2500.,23040.,clip.w);" \
                  "float cosine=abs(dot(N,normalize(source.xyz-world)));" \
                  "beamQ.z-=.00012;float v=vidShadowTent3Array(uAux2,beamQ,source.w,1./vec2(textureSize(uAux2,0).xy),slope);" \
                  "intensity+=beam*fade*v*(.75+cosine);}}}" \
                  "vec3 headlights=rgb*vec3(1.,.92,.76)*(intensity/(1.+.4*intensity));" \
                  "vec3 lamps=vec3(0),baked=vec3(0);for(int i=0;i<int(uDraw[10].z);++i){" \
                  "vec3 toLamp=uDraw[16+2*i].xyz-world;float d2=max(dot(toLamp,toLamp),1.);" \
                  "float att=max(0.,1.-d2/24000000.);float incidence=max(0.,toLamp.y*inversesqrt(d2));" \
                  "float h=max(toLamp.y,1.);vec3 lampQ=vec3(.5-.25*toLamp.xz/h,5120./5088.*(1.-32./h));" \
                  "vec2 slope=vidShadowGradient(dFdx(lampQ),dFdy(lampQ));" \
                  "float cone=1.-smoothstep(.35,.49,length(lampQ.xy-.5));" \
                  "float visibility=1.;if(i<4&&h>32.&&h<5120.&&cone>0.){lampQ.z-=.00025;" \
                  "visibility=vidShadowTent3Array(uAux0,lampQ,4.*uDraw[10].x+float(i),shadowTexel,slope);}" \
                  "vec4 tint=uDraw[17+2*i];vec3 radiance=tint.rgb*tint.a*att*att*cone;" \
                  "baked+=radiance*incidence;radiance*=visibility;lamps+=radiance*incidence;if(glossy&&incidence>0.&&cone*att>0.)" \
                  "highlight+=radiance*paintSpec(normal,eye,toLamp*inversesqrt(d2));}" \
                  "if((info.z&16u)!=0u)rgb*=1.+.65*lamps/(1.+lamps);" \
                  "else rgb*=(.24+lamps)/(.24+baked);rgb+=headlights;"

// the paired rear lamp palettes already include track tint and braking
#define HD_WORLD_OUTPUT \
    "if((info.z&256u)!=0u)rgb=base;vec3 fog=uDraw[5].xyz;float t=clamp((floor(vDepth/32.)-fog.x)/max(1.,fog.y-fog.x),0.,1.);" \
    "if((info.z&8u)==0u)rgb*=1.-fog.z*t*(2.-t);" \
    "outColor=vec4(clamp(rgb,0.,1.),vColor.a);}"

static const char capture_fragment[] = HD_WORLD_LIGHTING("false") HD_WORLD_OUTPUT;

static const char world_fragment[] = VID_CUBE_REFLECTION_GLSL "uniform highp samplerCube uAux1;" HD_WORLD_LIGHTING("true") "if(glossy){"
                                                                                                                           "float facing=dot(eye,normal);"
                                                                                                                           "vec3 reflected=vidCubeSurface(uAux1,reflect(-eye,normal),.22,2.,.5,facing,.04);"
                                                                                                                           "float shade=uDraw[10].y!=0.?1.:1.-sunlight;"
                                                                                                                           "float fresnel=vidCubeFresnel(facing,.04);float coat=mix(.085+.22*fresnel,.265+.36*fresnel,glassCoverage())+.065*clamp(uDraw[14].z,0.,1.);"
                                                                                                                           "float peak=max(reflected.r,max(reflected.g,reflected.b));"
                                                                                                                           "reflected*=mix(1.,2.8,shade)/(1.+1.8*shade*peak);"
                                                                                                                           "reflected=rgb+(1.-clamp(rgb,0.,1.))*reflected;"
                                                                                                                           "rgb=mix(rgb,reflected,coat);"
                                                                                                                           "rgb*=vidBrdfTransmission(1.,facing,.04,.25);"
                                                                                                                           "rgb+=(1.-clamp(rgb,0.,1.))*highlight/(1.+highlight);}" HD_WORLD_OUTPUT;

typedef struct
{
    uint32 first, count;
    float center[3], half[3];
} HD_SPAN;

typedef struct
{
    float position[3];
    QUATF rotation;
} HD_TRANSFORM;

typedef struct
{
    HD_TRANSFORM previous, current;
} HD_POSE;

typedef struct
{
    VID_GEOMETRY *mesh;
    const CAR_GEOMETRY *source;
    HD_POSE pose, wheels[4];
    float radii[4], widths[4];
    uint32 count, clut, active, wheel_mask, last_wheels, page, brake;
    float scale, nose, forward, lamp_height;
} HD_CAR;

typedef struct
{
    HD_POSE pose;
    float params[72][4], ray[2], reflection[ROSTER_CAPACITY];
    uint32 cars, owner;
    float capture_phase;
    uint8 selected[219 + 33];
    VID_TARGET *environment;
    VID_MATERIAL *surface;
    sint32 night, paused;
    uint32 mode;
    VID_INDEX *indices, *glow;
    uint32 count, glow_count;
    sint32 segment, view;
    SCENE_VIEW camera;
    COURSE_LIGHTING lighting;
    const uint32 *tag;
} HD_VIEW;

typedef struct
{
    float position[3], color[3];
    sint16 axis[3];
    uint16 radius;
} HD_LAMP;

static struct
{
    VID_SHADER *glow_shader;
    VID_MATERIAL *glow_material;
    VID_GEOMETRY *glow;
    uint32 lamp_first[219];
    VID_SHADER *sky_shader;
    VID_MATERIAL *sky_material[2];
    VID_GEOMETRY *sky;
    HD_RANGE *sky_ranges;
    uint32 sky_runs;
    VID_SHADER *smoke_shader;
    VID_MATERIAL *smoke_material;
    VID_GEOMETRY *smoke;
    uint32 live[4], smoke_count;
    WHEEL_EFFECT particles[4][32];
    HD_LAMP *lamps;
    uint32 lamp_count;
    sint32 night;
    VID_SHADER *shader;
    HD_CAR cars[ROSTER_CAPACITY];
    VID_SHADER *depth_shader, *capture_shader;
    VID_MATERIAL *capture_material, *depth_material;
    VID_TARGET *shadow, *headlights;
    VID_GEOMETRY *mesh;
    HD_SPAN segments[219], objects[33];
    VID_INDEX *casters;
    uint32 caster_offsets[219 + 33 + 1];
    HD_VIEW views[2], rear;
    sint32 had_rear, has_rear;
    uint32 vertices, count, segment_count;
} track;

void hd_course_release(void)
{
    if (track.casters)
        vid_index_free(track.casters);
    for (uint32 i = 0; i < 2; ++i)
    {
        if (track.views[i].surface)
            vid_mat_free(track.views[i].surface);
        if (track.views[i].environment)
            vid_target_free(track.views[i].environment);
        if (track.views[i].glow)
            vid_index_free(track.views[i].glow);
        if (track.views[i].indices)
            vid_index_free(track.views[i].indices);
    }
    for (uint32 i = 0; i < ROSTER_CAPACITY; ++i)
    {
        if (track.cars[i].mesh)
            vid_mesh_free(track.cars[i].mesh);
    }
    if (track.glow)
        vid_mesh_free(track.glow);
    if (track.glow_material)
        vid_mat_free(track.glow_material);
    if (track.glow_shader)
        vid_shader_free(track.glow_shader);
    if (track.sky)
        vid_mesh_free(track.sky);
    for (uint32 i = 0; i < 2; ++i)
        if (track.sky_material[i])
            vid_mat_free(track.sky_material[i]);
    if (track.sky_shader)
        vid_shader_free(track.sky_shader);
    if (track.smoke)
        vid_mesh_free(track.smoke);
    if (track.smoke_material)
        vid_mat_free(track.smoke_material);
    if (track.smoke_shader)
        vid_shader_free(track.smoke_shader);
    if (track.depth_material)
        vid_mat_free(track.depth_material);
    if (track.depth_shader)
        vid_shader_free(track.depth_shader);
    if (track.mesh)
        vid_mesh_free(track.mesh);
    if (track.capture_material)
        vid_mat_free(track.capture_material);
    if (track.capture_shader)
        vid_shader_free(track.capture_shader);
    if (track.shader)
        vid_shader_free(track.shader);
    if (track.headlights)
        vid_target_free(track.headlights);
    if (track.shadow)
        vid_target_free(track.shadow);
    free(track.sky_ranges);
    free(track.lamps);
    memset(&track, 0, sizeof(track));
}

static void hd_region(uint16 region[2], const uint32 uv[4], uint32 count)
{
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        uint32 low = 255, high = 0;
        for (uint32 j = 0; j < count; ++j)
        {
            uint32 value = uv[j] >> (axis * 8) & 255;
            if (low > value)
                low = value;
            if (high < value)
                high = value;
        }
        region[axis] = (uint16)(low | (high - low) << 8);
    }
}

static uint32 hd_face(VID_VERTEX16 *out, const COURSE_SEGMENT *segment, uint32 group, const uint32 *record)
{
    const COURSE_VERTEX *points = segment->meshes[0].vertices;
    uint32 a = record[0], b = record[1];
    uint32 indices[4] = {a & 511, a >> 9 & 511, a >> 18 & 511, b & 511};
    uint32 count = group & 1 ? 4 : 3;
    uint32 colors[4] = {2, 3, 4, 5};
    uint32 uv[4] = {0}, page = 0, clut = 0;
    uint16 region[2] = {0};
    if (group & 4)
    {
        if ((b >> 9 & 16383) >= course_track.attribute_count)
            game_failure("HD course attribute", b);
        const uint32 *source = course_track.attributes + (b >> 9 & 16383) * 8 + 1;
        page = source[1] >> 16;
        clut = source[0] >> 16;
        uv[0] = source[0];
        uv[1] = source[1];
        uv[2] = source[2];
        uv[3] = source[2] >> 16;
        hd_region(region, uv, count);
    }
    static const uint8 order[] = {0, 1, 3, 3, 1, 2};
    for (uint32 i = 0; i < (count == 4 ? 6u : 3u); ++i)
    {
        uint32 j = count == 4 ? order[i] : i;
        if (indices[j] >= segment->meshes[0].vertex_count)
            game_failure("HD course point", indices[j]);
        const COURSE_VERTEX *v = points + indices[j];
        uint32 color = record[group & 2 ? colors[j] : 2];
        const uint32 *center = segment->header.center;
        out[i] = (VID_VERTEX16){
            .pos = {v->x, v->y, v->z},
            .uv = {(uint8)uv[j], (uint8)(uv[j] >> 8)},
            .color = {(uint8)color, (uint8)(color >> 8), (uint8)(color >> 16), 255},
            .extra = {(sint32)(center[0] & 0xFFF00000u) / 256.f, (sint32)(center[1] & 0xFFF00000u) / 256.f, (sint32)(center[2] & 0xFFF00000u) / 256.f},
            .tex = {(uint16)page, (uint16)clut, (uint16)((a >> 31 << 9) | (group & 4) | (b >> 24 & 8) | (record[2] >> 24 & 1)), 0},
            .rect = {region[0], region[1]},
        };
    }
    return count == 4 ? 6 : 3;
}

static uint32 hd_billboard(VID_VERTEX16 *out, const COURSE_SEGMENT *segment, const uint32 *record)
{
    const uint32 *attribute = course_track.attributes + (record[1] >> 16) * 8;
    uint32 uv[4] = {attribute[1], attribute[2], attribute[3], attribute[3] >> 16};
    uint16 region[2];
    hd_region(region, uv, 4);
    static const uint8 order[] = {0, 1, 2, 2, 1, 3};
    uint32 color = record[3];
    for (uint32 i = 0; i < 6; ++i)
    {
        uint32 j = order[i];
        float offset = (record[2] & 65535) * (j & 1 ? .5f : -.5f);
        const uint32 *center = segment->header.center;
        out[i] = (VID_VERTEX16){
            .pos = {(sint16)record[0], (sint16)record[1], (sint16)(record[0] >> 16)},
            .extra = {(sint32)(center[0] & 0xFFF00000u) / 256.f, (sint32)(center[1] & 0xFFF00000u) / 256.f + (j < 2 ? record[2] >> 16 : 0), (sint32)(center[2] & 0xFFF00000u) / 256.f, offset},
            .uv = {(uint8)uv[j], (uint8)(uv[j] >> 8)},
            .tex = {(uint16)(attribute[2] >> 16), (uint16)(attribute[1] >> 16), 132},
            .rect = {region[0], region[1]},
            .color = {(uint8)color, (uint8)(color >> 8), (uint8)(color >> 16), 255},
        };
    }
    return 6;
}

static void hd_add_lamp(const COURSE_SEGMENT *segment, const uint32 *r)
{
    HD_LAMP *light = &track.lamps[track.lamp_count++];
    light->axis[0] = (sint16)r[2];
    light->axis[1] = (sint16)r[3];
    light->axis[2] = (sint16)(r[2] >> 16);
    light->radius = (uint16)(r[1] >> 16);
    const sint16 offset[3] = {(sint16)r[0], (sint16)r[1], (sint16)(r[0] >> 16)};
    for (uint32 i = 0; i < 3; ++i)
    {
        light->position[i] = (sint32)(segment->header.center[i] & 0xFFF00000u) / 256.f + offset[i];
        light->color[i] = (uint8)(r[4] >> (8 * i)) / 255.f;
    }
}

static void hd_lamps(HD_VIEW *view)
{
    float(*p)[4] = view->params;
    float distances[8] = {0};
    uint32 count = 0;
    for (uint32 i = 0; i < track.lamp_count; ++i)
    {
        const HD_LAMP *light = track.lamps + i;
        float d = 0;
        for (uint32 j = 0; j < 3; ++j)
        {
            float delta = light->position[j] - p[3][j] - p[2][j] * 6500.f;
            d += delta * delta;
        }
        if (d >= 225000000.f)
            continue;
        uint32 at = 0;
        while (at < count && distances[at] <= d)
        {
            ++at;
        }
        if (at == 8)
            continue;
        if (count < 8)
            ++count;
        for (uint32 k = count - 1; k > at; --k)
        {
            distances[k] = distances[k - 1];
            memcpy(p[16 + 2 * k], p[14 + 2 * k], 8 * sizeof(float));
        }
        distances[at] = d;
        memcpy(p[16 + 2 * at], light->position, sizeof(light->position));
        memcpy(p[17 + 2 * at], light->color, sizeof(light->color));
        p[17 + 2 * at][3] = 1.f - d / 225000000.f;
    }
    p[10][2] = (float)count;
}

static uint32 hd_scenery(VID_VERTEX16 *out, const COURSE_OBJECT_LIST *list)
{
    static const uint8 stride[] = {3, 3, 5, 6, 6, 6, 8, 9};
    static const uint8 order[] = {0, 1, 3, 3, 1, 2};
    uint32 used = 0;
    for (uint32 i = 0; i < list->count; ++i)
    {
        const COURSE_OBJECT *object = list->objects + i;
        if ((uint32)object->variant >= course_track.group_count)
            game_failure("HD scenery group", i);
        const COURSE_GROUP *group = course_track.groups + object->variant;
        if (!group->count || !group->models[0])
            continue;
        const COURSE_MODEL *model = group->models[0];
        const COURSE_MESH *mesh = &model->mesh;
        MATRIXF basis;
        VECTORF angles = {-object->pitch * RAD12, object->yaw * RAD12, object->roll * RAD12};
        RotMatrixYXZf(&angles, &basis);
        float scale = ldexpf((float)object->radius, model->exponent - 32);
        for (uint32 g = 0; g < 8; ++g)
        {
            uint32 n = g & 1 ? 6 : 3;
            if (!out)
            {
                used += mesh->counts[g] * n;
                continue;
            }
            const uint32 *r = mesh->primitives[g];
            for (uint32 j = 0; j < mesh->counts[g]; ++j, r += stride[g])
            {
                uint32 uv[4] = {0};
                uint16 region[2] = {0};
                if (g & 4)
                {
                    uv[0] = r[3];
                    uv[1] = r[4];
                    uv[2] = r[5];
                    uv[3] = r[5] >> 16;
                    hd_region(region, uv, n == 6 ? 4 : 3);
                }
                for (uint32 k = 0; k < n; ++k)
                {
                    uint32 v = n == 6 ? order[k] : k;
                    uint32 id = (v == 3 ? r[1] : r[0] >> (10 * v)) & 1023;
                    if (id >= mesh->vertex_count)
                        game_failure("HD scenery point", id);
                    const COURSE_VERTEX *point = mesh->vertices + id;
                    uint32 color = r[v && (g & 2) ? 2 + v + (g & 4 ? 3 : 0) : 2];
                    VID_VERTEX16 *vertex = out + used++;
                    *vertex = (VID_VERTEX16){
                        .color = {(uint8)color, (uint8)(color >> 8), (uint8)(color >> 16), 255},
                        .uv = {(uint8)uv[v], (uint8)(uv[v] >> 8)},
                        .tex = {(uint16)(uv[1] >> 16), (uint16)(uv[0] >> 16), (uint16)((r[0] >> 31 << 9) | (g & 4) | ((r[1] >> 7) & 8) | (r[2] >> 24 & 1)), 0},
                        .rect = {region[0], region[1]},
                    };
                    for (uint32 axis = 0; axis < 3; ++axis)
                    {
                        const float *row = basis.m[axis];
                        float local = row[0] * point->x + row[1] * point->z + row[2] * point->y;
                        vertex->extra[axis] = (sint32)object->position[axis] / 256.f + local * scale * object->scale[axis] / 4096.f;
                    }
                }
            }
        }
        // keep only billboards authored in the same level as the solid mesh
        for (uint32 j = 0; j < mesh->counts[8]; ++j)
        {
            if (!out)
            {
                used += 6;
                continue;
            }
            const uint32 *r = mesh->primitives[8] + j * 7;
            const uint32 uv[4] = {r[4], r[5], r[6], r[6] >> 16};
            uint16 region[2];
            hd_region(region, uv, 4);
            const float x = (sint16)r[0], y = (sint16)(r[0] >> 16), z = (sint16)r[1];
            float center[3];
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                const float *row = basis.m[axis];
                float local = row[0] * x + row[1] * y + row[2] * z;
                center[axis] = (sint32)object->position[axis] / 256.f + local * scale * object->scale[axis] / 4096.f;
            }
            float half = (uint16)r[2] * scale * object->scale[0] / 8192.f;
            float height = (r[2] >> 16) * scale * object->scale[1] / 4096.f;
            static const uint8 corners[] = {0, 1, 2, 2, 1, 3};
            for (uint32 k = 0; k < 6; ++k)
            {
                uint32 v = corners[k];
                out[used++] = (VID_VERTEX16){
                    .extra = {center[0], center[1] + (v < 2 ? height : 0.f), center[2], v & 1 ? half : -half},
                    .color = {(uint8)r[3], (uint8)(r[3] >> 8), (uint8)(r[3] >> 16), 255},
                    .uv = {(uint8)uv[v], (uint8)(uv[v] >> 8)},
                    .tex = {(uint16)(r[5] >> 16), (uint16)(r[4] >> 16), (uint16)(132 | ((r[1] >> 16 & 1) << 3))},
                    .rect = {region[0], region[1]},
                };
            }
        }
    }
    return used;
}

static void hd_span_bounds(HD_SPAN *span, const VID_VERTEX16 *vertices)
{
    if (!span->count)
        return;
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        float low = 1.e15f, high = -1.e15f;
        for (uint32 i = span->first; i < span->first + span->count; ++i)
        {
            const VID_VERTEX16 *v = vertices + i;
            float x = v->pos[axis] + v->extra[axis];
            float extent = axis == 1 ? 0.f : fabsf(v->extra[3]);
            low = fminf(low, x - extent);
            high = fmaxf(high, x + extent);
        }
        span->center[axis] = .5f * (low + high);
        span->half[axis] = .5f * (high - low);
    }
}

static sint32 hd_intersects(const HD_SPAN *span, const float projection[4][4])
{
    for (uint32 i = 0; i < 3; ++i)
    {
        for (sint32 sign = -1; sign <= 1; sign += 2)
        {
            float support = projection[3][3] + sign * projection[i][3];
            for (uint32 axis = 0; axis < 3; ++axis)
            {
                float normal = projection[3][axis] + sign * projection[i][axis];
                // pad by one world unit before projecting into light space
                support += normal * span->center[axis] + fabsf(normal) * (span->half[axis] + 1.f);
            }
            if (support < 0.f)
                return 0;
        }
    }
    return 1;
}

static const char sky_fragment[] = HD_VRAM_GLSL "flat in uvec4 info;flat in uvec2 bounds;void main(){vec3 rgb=vColor.rgb;"
                                                "if(info.w==2u){ivec2 lo=ivec2(bounds&255u);ivec2 size=ivec2(bounds>>8u)+1;"
                                                "rgb*=vidPsxFilterAdditive(vUV-vec2(lo),info.x,info.y,ivec4(lo,size),0u,2u)*(255./128.);}"
                                                "else{" HD_ALBEDO_GLSL "}outColor=vec4(rgb,1.);}";

static void hd_sky_build(void)
{
    uint32 offsets[9] = {0}, total = 0, faces = 0;
    for (uint32 g = 0; g < 8; ++g)
    {
        offsets[g + 1] = offsets[g] + sky_mesh.counts[g] * sky_record_words[g];
        faces += sky_mesh.counts[g];
        total += sky_mesh.counts[g] * (g & 1 ? 6 : 3);
    }
    if (!total)
        return;
    track.sky_ranges = calloc(faces, sizeof(*track.sky_ranges));
    track.sky = vid_mesh_create_16(total);
    track.sky_shader = vid_shader_create(world_vertex, sky_fragment);
    if (!track.sky_ranges || !track.sky || !track.sky_shader)
        game_failure("HD sky", total);
    for (uint32 i = 0; i < 2; ++i)
    {
        track.sky_material[i] = vid_mat_create();
        if (!track.sky_material[i])
            game_failure("HD sky material", i);
        VID_MATERIAL_DATA *data = vid_mat_data(track.sky_material[i]);
        data->texture = hd.vram;
        data->shader = track.sky_shader;
        data->depth_test = data->depth_write = 0;
        data->blend = i ? VID_BLEND_SUBTRACT : VID_BLEND_NONE;
        vid_mat_commit(track.sky_material[i]);
    }
    static const uint8 order[] = {0, 1, 2, 2, 1, 3};
    VID_VERTEX16 *out = vid_mesh_data_16(track.sky);
    uint32 used = 0;
    // both packet pages are identical before projection, each bucket is linked in reverse
    for (uint32 layer = 0; layer < 2; ++layer)
        for (sint32 g = 7; g >= 0; --g)
            for (uint32 offset = offsets[g + 1]; offset > offsets[g];)
            {
                offset -= sky_record_words[g];
                const uint32 *r = sky_mesh.packets[0] + offset;
                if ((r[0] >> 24 & 1) != layer)
                    continue;
                uint32 count = 3 + (g & 1), step = 1 + (g >> 1 & 1) + (g >> 2);
                uint32 uv[4] = {0};
                uint16 region[2] = {0};
                if (g & 4)
                {
                    for (uint32 j = 0; j < count; ++j)
                        uv[j] = r[5 + j * step];
                    hd_region(region, uv, count);
                }
                uint32 flags = r[3] >> 24 & 7;
                uint32 cloud = (flags & 2) != 0;
                if (!track.sky_runs || track.sky_ranges[track.sky_runs - 1].blend != cloud)
                {
                    track.sky_ranges[track.sky_runs++] = (HD_RANGE){.first = used, .blend = cloud};
                }
                uint32 size = count == 4 ? 6 : 3;
                track.sky_ranges[track.sky_runs - 1].count += size;
                for (uint32 i = 0; i < size; ++i)
                {
                    uint32 j = order[i], index = r[j >> 1] >> ((j & 1) * 12) & 4095;
                    const MODEL_VECTOR *v = &sky_mesh.vertices[index];
                    uint32 c = r[3 + ((g & 2) ? j * step : 0)];
                    out[used++] = (VID_VERTEX16){
                        .pos = {v->v[0], v->v[1], v->v[2]},
                          .uv = {(uint8)uv[j], (uint8)(uv[j] >> 8)},
                          .color = {(uint8)c, (uint8)(c >> 8), (uint8)(c >> 16), 255},
                          .tex = {uv[1] >> 16, uv[0] >> 16, flags, cloud * 2},
                          .rect = {region[0], region[1]}
                    };
                }
            }
    vid_mesh_commit(track.sky);
}

static void hd_sky_draw(const HD_VIEW *view)
{
    float p[72][4] = {0};
    memcpy(p, view->params, 3 * sizeof(p[0]));
    p[3][3] = 1.f;
    memcpy(p[4], view->params[4], sizeof(p[4]));
    vid_uniforms(&p[0][0], 72);
    for (uint32 i = 0; i < track.sky_runs; ++i)
    {
        const HD_RANGE *range = &track.sky_ranges[i];
        vid_pass(track.sky_material[range->blend]);
        if (!vid_submit(track.sky, NULL, range->first, range->count))
            game_failure("HD sky draw", i);
    }
}

enum
{
    HD_GLOW_VERTICES = 54
};

static const char glow_vertex[] = "layout(location=0) in vec4 pos;layout(location=2) in vec4 color;layout(location=3) in vec4 normal;layout(location=4) in vec4 origin;"
                                  "uniform vec4 uDraw[6];out vec2 vUV;out vec4 vColor;out float vDepth;out vec2 vFog;"
                                  "void main(){vec3 p=origin.xyz-uDraw[3].xyz;vec3 eye=vec3(dot(uDraw[0].xyz,p),dot(uDraw[1].xyz,p),dot(uDraw[2].xyz,p));"
                                  "vec3 a=abs(eye);float hi=max(max(a.x,a.y),a.z);float lo=min(min(a.x,a.y),a.z);"
                                  "float dist=.5*(a.x+a.y+a.z+hi)-.25*lo;float facing=clamp(dot(-p,normal.xyz)/(4096.*max(dist,1.)),0.,1.);"
                                  "float h=uDraw[5].x;float z=eye.z;float n=uDraw[3].w;float f=262144.;"
                                  "float radius=min(1.,8.*h/max(z,1.))*origin.w*(.5+.5*facing);"
                                  "vec2 xy=pos.xy/4096.*(pos.z>0.?max(1.,radius/128.):radius);"
                                  "xy=mat2(facing,sqrt(max(0.,1.-facing*facing)),-sqrt(max(0.,1.-facing*facing)),facing)*xy;"
                                  "vec4 proj=uDraw[4];gl_Position=vec4((eye.xy+vec2(xy.x,-xy.y)*z/h)*proj.xy+proj.zw*z,((f+n)*z-2.*n*f)/(f-n),z);"
                                  "if(facing<=0.)gl_Position=vec4(0.,0.,2.,1.);"
                                  "vUV=vec2(0);vColor=color/255.;vDepth=z;vFog=vec2(0);}";
static const char glow_fragment[] = "void main(){outColor=vColor;}";

static void hd_glow_build(void)
{
    if (!track.lamp_count)
        return;
    track.glow = vid_mesh_create_16(track.lamp_count * HD_GLOW_VERTICES);
    track.glow_shader = vid_shader_create(glow_vertex, glow_fragment);
    track.glow_material = vid_mat_create();
    if (!track.glow || !track.glow_shader || !track.glow_material)
        game_failure("HD glow", track.lamp_count);
    VID_MATERIAL_DATA *data = vid_mat_data(track.glow_material);
    data->shader = track.glow_shader;
    data->texture = hd.vram;
    data->blend = VID_BLEND_ADD;
    data->depth_test = 1;
    data->depth_write = 0;
    vid_mat_commit(track.glow_material);
    VID_VERTEX16 *out = vid_mesh_data_16(track.glow);
    // radial_draw links six inner quads and six outer triangles per emitter
    static const sint16 ring[12][2] = {
        {0,     4096 },
        {3547,  2048 },
        {3547,  -2048},
        {0,     -4096},
        {-3547, -2048},
        {-3547, 2048 },
        {-2048, 3547 },
        {2048,  3547 },
        {4096,  0    },
        {2048,  -3547},
        {-2048, -3547},
        {-4096, 0    },
    };
    for (uint32 i = 0; i < track.lamp_count; ++i)
    {
        const HD_LAMP *lamp = track.lamps + i;
        for (uint32 j = 0; j < 6; ++j)
        {
            uint32 next = (j + 1) % 6;
            uint32 order[] = {12, 6 + j, 6 + next, 6 + next, 6 + j, j, 6 + next, j, next};
            for (uint32 k = 0; k < 9; ++k)
            {
                uint32 id = order[k];
                float intensity = id == 12 ? 255.f : id < 6 ? 0.f : k < 6 ? 153.f : 128.f;
                *out++ = (VID_VERTEX16){
                    .pos = {id == 12 ? 0 : ring[id][0], id == 12 ? 0 : ring[id][1], id >= 6},
                      .color = {(uint8)(intensity * lamp->color[0]), (uint8)(intensity * lamp->color[1]), (uint8)(intensity * lamp->color[2]), 255},
                      .n = {lamp->axis[0], lamp->axis[1], lamp->axis[2]},
                      .extra = {lamp->position[0], lamp->position[1], lamp->position[2], lamp->radius}
                };
            }
        }
    }
    vid_mesh_commit(track.glow);
    vid_mesh_static(track.glow);
}

static const char smoke_vertex[] = "layout(location=0) in vec4 pos;layout(location=1) in vec2 uv;layout(location=3) in vec4 life;"
                                   "layout(location=4) in vec4 origin;layout(location=5) in uvec4 tex;"
                                   "uniform vec4 uDraw[6];out vec2 vUV;out vec4 vColor;out float vDepth;out vec2 vFog;flat out uvec4 info;"
                                   "void main(){float t=uDraw[5].x;float radius=mix(pos.z,pos.w,t);"
                                   "vec3 p=origin.xyz-uDraw[3].xyz;p.y+=t*origin.w;"
                                   "vec3 eye=vec3(dot(uDraw[0].xyz,p),dot(uDraw[1].xyz,p),dot(uDraw[2].xyz,p));"
                                   "vec4 proj=uDraw[4];float z=eye.z;float n=uDraw[3].w;float f=262144.;"
                                   "gl_Position=vec4((eye.xy+pos.xy*radius)*proj.xy+proj.zw*z,((f+n)*z-2.*n*f)/(f-n),z);"
                                   "vec3 a=abs(p);float hi=max(max(a.x,a.y),a.z);float lo=min(min(a.x,a.y),a.z);"
                                   "if(.5*(a.x+a.y+a.z+hi)-.25*lo>=32768.||radius*uDraw[5].y>=256.*z)gl_Position=vec4(0.,0.,2.,1.);"
                                   "vUV=uv+.5;info=tex;vColor=vec4(mix(life.x,life.y,t)/16384.);vDepth=z;vFog=vec2(0);}";
static const char smoke_fragment[] = HD_VRAM_GLSL "flat in uvec4 info;void main(){vec3 c=vidPsxFilterAdditive(vUV,info.x,info.y,ivec4(info.zw,16u,16u),0u,2u);"
                                                  "outColor=vec4(c*vColor.r,1.);}";

void hd_smoke_spawn(uint32 group, uint32 bit)
{
    track.live[group] &= ~(1u << bit);
}

static void hd_capture_smoke(sint32 reset)
{
    static const uint8 order[] = {0, 1, 2, 2, 1, 3};
    VID_VERTEX16 *out = vid_mesh_data_16(track.smoke);
    track.smoke_count = 0;
    for (uint32 g = 0; g < 4; ++g)
    {
        uint32 active = race_session.wheel_effect_mask[g];
        uint32 previous = reset ? 0 : track.live[g];
        track.live[g] = active;
        for (uint32 b = 0; b < 32; ++b)
        {
            uint32 flag = 1u << b;
            if (!((active | previous) & flag))
                continue;
            WHEEL_EFFECT *last = &track.particles[g][b];
            WHEEL_EFFECT end = race_session.wheel_effects[g][b];
            if (!(active & flag))
            {
                end = *last;
                end.lifetime = 0;
            }
            if (!(previous & flag))
                *last = end;
            // only height changes during a particle's lifetime
            for (uint32 i = 0; i < 6; ++i)
            {
                uint32 corner = order[i];
                out[track.smoke_count++] = (VID_VERTEX16){
                    .pos = {corner & 1 ? 1 : -1, corner & 2 ? -1 : 1, last->radius, end.radius},
                      .uv = {corner & 1 ? 15 : 0, corner & 2 ? 15 : 0},
                      .n = {last->lifetime, end.lifetime},
                      .extra = {(sint32)last->x / 256.f, (sint32)last->y / 256.f, (sint32)last->z / 256.f, (sint32)(end.y - last->y) / 256.f},
                      .tex = {end.uv_page >> 16, end.uv_clut >> 16, end.uv_clut & 255, end.uv_clut >> 8 & 255}
                };
            }
            *last = end;
        }
    }
    if (track.smoke_count)
        vid_mesh_commit_range(track.smoke, 0, track.smoke_count);
}

enum
{
    HD_PAVEMENT = 1,
    HD_SHOULDER,
    HD_CURB,
    HD_TUNNEL,
    HD_VERGE,
    HD_TUNNEL_ROAD,
    HD_GRID
};

static uint8 ground_palette[32768];
static TEXTURE_ENTRY asphalt[9];

void hd_course_textures(const TEXTURE_SET *textures)
{
    memset(asphalt, 0, sizeof(asphalt));
    memset(ground_palette, 0, sizeof(ground_palette));
    for (uint32 i = 0; i < textures->count; ++i)
    {
        const TEXTURE_ENTRY *entry = textures->entries + i;
        const char *name = entry->name;
        if (!entry->clut || entry->clut >= sizeof(ground_palette))
            continue;
        if (!strcmp(name, "1douro_t.tim"))
            ground_palette[entry->clut] = HD_TUNNEL_ROAD;
        else if (!strncmp(name, "1ton", 4))
            ground_palette[entry->clut] = HD_TUNNEL;
        else if (!strncmp(name, "1douro", 6))
        {
            ground_palette[entry->clut] = HD_PAVEMENT;
            if (!strcmp(name, "1douro.tim"))
                asphalt[1] = *entry;
            else if (name[6] >= '2' && name[6] <= '8' && !strcmp(name + 7, ".tim"))
                asphalt[name[6] - '0'] = *entry;
        }
        else if (!strcmp(name, "1s_s.tim"))
            ground_palette[entry->clut] = HD_SHOULDER;
        else if (!strncmp(name, "1way", 4) || !strcmp(name, "1check.tim"))
            ground_palette[entry->clut] = HD_GRID;
        else if (!strncmp(name, "1siba", 5) || !strncmp(name, "1jimen", 6))
            ground_palette[entry->clut] = HD_VERGE;
        else if (!strncmp(name, "1enseki", 7))
            ground_palette[entry->clut] = HD_CURB;
    }
}

static uint32 hd_ground(const VID_VERTEX16 *v)
{
    return (v->tex[2] & 132) == 4 && v->tex[1] < sizeof(ground_palette) ? ground_palette[v->tex[1]] : 0;
}

static void hd_asphalt_tile(VID_VERTEX16 *v)
{
    // only the courses with the complete shadow tile set use a shaded douro8
    if (!asphalt[4].clut)
        return;
    for (uint32 i = 4; i <= 8; ++i)
    {
        const TEXTURE_ENTRY *from = asphalt + i;
        const TEXTURE_ENTRY *to = asphalt + (i == 8 ? 2 : 1);
        if (!to->clut || from->clut != v->tex[1])
            continue;
        // tile 8 has the verge on the opposite edge of the 128 by 32 tile
        sint32 u = v->uv[0] - from->x;
        sint32 x = (v->rect[0] & 255) - from->x;
        if (i == 8)
        {
            u = 127 - u;
            x = 127 - x - (v->rect[0] >> 8);
        }
        sint32 dy = (to->y & 255) - (from->y & 255);
        v->uv[0] = (uint16)(to->x + u);
        v->uv[1] = (uint16)(v->uv[1] + dy);
        v->rect[0] = (uint16)((v->rect[0] & 0xFF00) | (to->x + x));
        v->rect[1] = (uint16)(v->rect[1] + dy);
        v->tex[0] = to->page;
        v->tex[1] = to->clut;
        return;
    }
}

static void hd_ground_light(VID_VERTEX16 *out)
{
    // estimate sunlit modulation from the upper fifth of each surface's green channel
    uint32 histogram[HD_TUNNEL][256] = {0}, samples[HD_TUNNEL] = {0};
    uint8 tint[HD_TUNNEL][256][3] = {0}, level[HD_TUNNEL] = {0};
    for (uint32 i = 0; i < track.vertices; ++i)
    {
        uint32 kind = hd_ground(out + i);
        if (kind == HD_PAVEMENT)
            hd_asphalt_tile(out + i);
        if (!kind || kind >= HD_TUNNEL || (out[i].tex[2] & 1))
            continue;
        uint8 *color = out[i].color;
        ++histogram[kind][color[1]];
        ++samples[kind];
        memcpy(tint[kind][color[1]], color, 3);
    }
    for (uint32 k = 1; k < HD_TUNNEL; ++k)
    {
        uint32 count = 0;
        for (sint32 value = 255; value >= 0; --value)
        {
            count += histogram[k][value];
            if (count > samples[k] / 5)
            {
                level[k] = (uint8)value;
                break;
            }
        }
    }
    for (uint32 i = 0; i < course_track.segment_count; ++i)
    {
        VID_VERTEX16 *start = out + track.segments[i].first;
        VID_VERTEX16 *end = start + track.segments[i].count;
        // tunnel panels also appear on open retaining walls and grandstands
        uint32 portal = 0, interior = 0, sunlit = 0;
        for (const VID_VERTEX16 *v = start; v < end; ++v)
        {
            uint32 kind = hd_ground(v);
            portal |= kind == HD_TUNNEL;
            interior |= kind == HD_TUNNEL_ROAD;
            sunlit |= kind == HD_PAVEMENT && v->color[1] >= level[HD_PAVEMENT];
        }
        if (interior || (portal && !sunlit))
            continue;
        for (VID_VERTEX16 *v = start; v < end; ++v)
        {
            uint32 kind = hd_ground(v);
            // outdoor asphalt in full shadow retains about 42.5% of its sunlit brightness
            if (kind && kind < HD_TUNNEL)
                v->tex[2] |= 1024;
            if (kind && kind < HD_TUNNEL && !(v->tex[2] & 1) && v->color[1] < level[kind])
                memcpy(v->color, tint[kind][level[kind]], 3);
        }
    }
}

static sint32 hd_road_overlay(const VID_VERTEX16 *v, const VID_VERTEX16 *start, const VID_VERTEX16 *end)
{
    // markings share a segment origin with the road, but sit slightly above it
    const sint16 *a = v[0].pos, *b = v[1].pos, *c = v[2].pos;
    float ux = b[0] - a[0], uy = b[1] - a[1], uz = b[2] - a[2];
    float vx = c[0] - a[0], vy = c[1] - a[1], vz = c[2] - a[2];
    float nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
    if (ny * ny <= nx * nx + nz * nz)
        return 0;
    // start grid textures are also used on upright panels
    if (hd_ground(v) == HD_GRID)
        return 1;
    float x = (a[0] + b[0] + c[0]) / 3.f;
    float y = (a[1] + b[1] + c[1]) / 3.f;
    float z = (a[2] + b[2] + c[2]) / 3.f;
    for (const VID_VERTEX16 *road = start; road < end; road += 3)
    {
        uint32 kind = hd_ground(road);
        if (kind != HD_PAVEMENT && kind != HD_TUNNEL_ROAD && kind != HD_GRID)
            continue;
        const sint16 *p = road[0].pos, *q = road[1].pos, *r = road[2].pos;
        float dx = q[0] - p[0], dz = q[2] - p[2], ex = r[0] - p[0], ez = r[2] - p[2];
        float det = dx * ez - dz * ex;
        if (det == 0.f)
            continue;
        float u = ((x - p[0]) * ez - (z - p[2]) * ex) / det;
        float w = (dx * (z - p[2]) - dz * (x - p[0])) / det;
        if (u < 0.f || w < 0.f || u + w > 1.f)
            continue;
        float height = p[1] + u * (q[1] - p[1]) + w * (r[1] - p[1]);
        if (fabsf(y - height) <= 24.f)
            return 1;
    }
    return 0;
}

static void hd_shadow_indices(VID_VERTEX16 *vertices)
{
    // keep the original mesh for camera and cube views, compact caster ranges once
    track.casters = vid_index_create(track.vertices);
    if (!track.casters)
        game_failure("HD caster index", track.vertices);
    uint32 *indices = vid_index_data(track.casters);
    uint32 count = 0;
    for (uint32 i = 0; i < track.segment_count + 33; ++i)
    {
        const HD_SPAN *span = i < track.segment_count ? track.segments + i : track.objects + (i - track.segment_count);
        for (uint32 j = span->first; j < span->first + span->count; j += 3)
        {
            uint32 kind = i < track.segment_count ? hd_ground(vertices + j) : 0;
            if (kind && kind != HD_TUNNEL && kind != HD_GRID)
                continue;
            if (i < track.segment_count && (kind == HD_GRID || !(vertices[j].tex[2] & 4)) && hd_road_overlay(vertices + j, vertices + span->first, vertices + span->first + span->count))
            {
                for (uint32 k = 0; k < 3; ++k)
                    vertices[j + k].tex[2] |= 2048;
                continue;
            }
            indices[count++] = j;
            indices[count++] = j + 1;
            indices[count++] = j + 2;
        }
        track.caster_offsets[i + 1] = count;
    }
    vid_index_commit(track.casters, count);
}

static void hd_track_build(void)
{
    uint32 total = 0, lamps = 0;
    track.segment_count = course_track.segment_count;
    for (uint32 i = 0; i < course_track.segment_count; ++i)
    {
        const COURSE_MESH *mesh = course_track.segments[i].meshes;
        total += 6 * mesh->counts[8];
        lamps += mesh->counts[9];
        for (uint32 g = 0; g < 8; ++g)
        {
            total += mesh->counts[g] * (g & 1 ? 6 : 3);
        }
    }
    for (uint32 i = 0; i < 33; ++i)
    {
        total += hd_scenery(NULL, course_track.objects + i);
    }
    if (lamps)
    {
        track.lamps = calloc(lamps, sizeof(HD_LAMP));
        if (!track.lamps)
            game_failure("HD lamps", lamps);
    }
    track.mesh = vid_mesh_create_16(total);
    track.shader = vid_shader_create(world_vertex, world_fragment);
    track.capture_shader = vid_shader_create(world_vertex, capture_fragment);
    track.capture_material = vid_mat_create();
    track.depth_shader = vid_shader_create(world_vertex, shadow_fragment);
    track.depth_material = vid_mat_create();
    track.shadow = vid_target_create_depth_array(track.night ? HD_LAMP_SIZE : HD_CASCADE_SIZE, track.night ? 8 : 4);
    if (track.night)
    {
        track.headlights = vid_target_create_depth_array(HD_HEADLIGHT_SIZE, ROSTER_CAPACITY);
        if (!track.headlights)
            game_failure("HD headlights", total);
    }
    if (!track.mesh || !track.capture_shader || !track.shader || !track.capture_material || !track.depth_shader || !track.depth_material || !track.shadow)
        game_failure("HD track", total);
    VID_MATERIAL_DATA *data = vid_mat_data(track.capture_material);
    data->texture = hd.vram;
    data->shader = track.capture_shader;
    data->aux[0] = vid_target_texture(track.shadow);
    data->aux_filter[0] = VID_FILTER_LINEAR;
    data->aux[2] = vid_target_texture(track.night ? track.headlights : track.shadow);
    data->aux_filter[2] = VID_FILTER_LINEAR;
    data->depth_test = data->depth_write = 1;
    vid_mat_commit(track.capture_material);
    data = vid_mat_data(track.depth_material);
    data->texture = hd.vram;
    data->shader = track.depth_shader;
    data->depth_test = data->depth_write = 1;
    vid_mat_commit(track.depth_material);
    track.smoke = vid_mesh_create_16(4 * 32 * 6);
    track.smoke_shader = vid_shader_create(smoke_vertex, smoke_fragment);
    track.smoke_material = vid_mat_create();
    if (!track.smoke || !track.smoke_shader || !track.smoke_material)
        game_failure("HD wheel effects", 0);
    data = vid_mat_data(track.smoke_material);
    data->texture = hd.vram;
    data->shader = track.smoke_shader;
    data->depth_test = 1;
    data->depth_write = 0;
    data->blend = VID_BLEND_ADD;
    vid_mat_commit(track.smoke_material);
    VID_VERTEX16 *out = vid_mesh_data_16(track.mesh);
    for (uint32 i = 0; i < course_track.segment_count; ++i)
    {
        const COURSE_SEGMENT *segment = course_track.segments + i;
        const COURSE_MESH *mesh = segment->meshes;
        track.segments[i].first = track.vertices;
        for (uint32 g = 0; g < 8; ++g)
        {
            const uint32 *record = mesh->primitives[g];
            for (uint32 j = 0; j < mesh->counts[g]; ++j)
            {
                track.vertices += hd_face(out + track.vertices, segment, g, record);
                record += course_primitive_strides[g] / 4;
            }
        }
        for (uint32 j = 0; j < mesh->counts[8]; ++j)
        {
            const uint32 *r = mesh->primitives[8] + j * 4;
            if ((r[1] >> 16) >= course_track.attribute_count)
                game_failure("HD billboard", i);
            track.vertices += hd_billboard(out + track.vertices, segment, r);
        }
        track.lamp_first[i] = track.lamp_count;
        for (uint32 j = 0; j < mesh->counts[9]; ++j)
        {
            hd_add_lamp(segment, mesh->primitives[9] + j * 5);
        }
        track.segments[i].count = track.vertices - track.segments[i].first;
        hd_span_bounds(track.segments + i, out);
    }
    if (!track.night)
        hd_ground_light(out);
    for (uint32 i = 0; i < 33; ++i)
    {
        track.objects[i].first = track.vertices;
        track.objects[i].count = hd_scenery(out + track.vertices, course_track.objects + i);
        track.vertices += track.objects[i].count;
        hd_span_bounds(track.objects + i, out);
    }
    hd_shadow_indices(out);
    vid_mesh_commit(track.mesh);
    vid_mesh_static(track.mesh);
}

static void hd_wheel_mesh(VID_VERTEX16 *out)
{
    for (uint32 w = 0; w < 4; ++w)
    {
        for (uint32 f = 0; f < 31; ++f)
        {
            static const uint8 order[] = {0, 1, 3, 3, 1, 2};
            uint32 uv[4];
            uint16 rect[2];
            for (uint32 j = 0; j < 4; ++j)
            {
                uv[j] = wheel_faces[f][j * 2 + 1] >> 16;
            }
            hd_region(rect, uv, 4);
            for (uint32 i = 0; i < 6; ++i)
            {
                uint32 j = order[i];
                uint32 xy = wheel_faces[f][j * 2];
                *out++ = (VID_VERTEX16){
                    .pos = {(sint16)xy, (sint16)(xy >> 16), (sint16)wheel_faces[f][j * 2 + 1]},
                    .uv = {(uint8)uv[j], (uint8)(uv[j] >> 8)},
                    .tex = {0, 0, 93, (uint16)(60 + w * 3)},
                    .color = {128, 128, 128, 255},
                    .rect = {rect[0], rect[1]},
                };
            }
        }
    }
}

static uint16 glass_masks[32][16];

void hd_car_texture(const CAR_TEXTURE *image, uint32 page)
{
    // the first paint variant keeps the original glass ramp before track tinting
    uint16 *masks = glass_masks[page & 31];
    for (uint32 row = 0; row < 16; ++row)
    {
        uint16 mask = 0;
        for (uint32 i = 0; i < 16; ++i)
        {
            uint32 word = image->palettes[8 * row + i / 2] >> (16 * (i & 1));
            uint32 red = word & 31, green = word >> 5 & 31, blue = word >> 10 & 31;
            // skip paint indices and neutral trim sharing the window polygons
            if (!(image->tint_masks[16 + row] & (1u << i)) && red < green && green <= blue && blue <= 14)
                mask |= 1u << i;
        }
        masks[row] = mask;
    }
}

static void hd_car_build(HD_CAR *car, const CAR_GEOMETRY *model)
{
    // use the full mesh for every camera, reflection and shadow pass
    const CAR_MESH *mesh = &model->levels[0];
    uint32 count = 0;
    for (uint32 g = 0; g < 8; ++g)
    {
        count += mesh->count[g] * (g & 1 ? 6 : 3);
    }
    car->mesh = vid_mesh_create_16(count + 4 * 31 * 6);
    if (!car->mesh)
        game_failure("HD car mesh", count);
    car->count = count + 4 * 31 * 6;
    car->scale = ldexpf(1.f, mesh->exponent - 20);
    // the steering axle is the first pair of wheels
    car->forward = model->wheel[0][2] < model->wheel[2][2] ? -1.f : 1.f;
    car->nose = (sint16)(car->forward > 0 ? mesh->upper.z : mesh->lower.z) * car->scale;
    float low = (float)mesh->upper.v[1], high = (float)mesh->lower.v[1];
    // equal-depth car layers follow the original ordering table's last-in-first-out order
    VID_VERTEX16 *out = vid_mesh_data_16(car->mesh) + count;
    for (uint32 g = 0; g < 8; ++g)
    {
        const uint32 *r = mesh->records[g];
        for (uint32 f = 0; f < mesh->count[g]; ++f, r += face_words[g])
        {
            uint32 ix[] = {r[0] & 511, r[0] >> 9 & 511, r[0] >> 18 & 511, r[1] & 511};
            uint32 ni[] = {r[1] >> 9 & 1023, r[1] >> 19 & 1023, r[2] & 1023, r[2] >> 10 & 1023};
            uint32 uv[4] = {0}, page = 0, clut = 0;
            uint16 rect[2] = {0};
            if (g & 4)
            {
                page = r[5] >> 16;
                clut = r[4] >> 16;
                uv[0] = r[4];
                uv[1] = r[5];
                uv[2] = r[6];
                uv[3] = r[6] >> 16;
                hd_region(rect, uv, 3 + (g & 1));
            }
            static const uint8 order[] = {0, 1, 3, 3, 1, 2};
            uint32 size = g & 1 ? 6 : 3;
            out -= size;
            for (uint32 i = 0; i < size; ++i)
            {
                uint32 j = g & 1 ? order[i] : i;
                if (ix[j] >= mesh->vertex_count)
                    game_failure("HD vehicle point", ix[j]);
                const MODEL_VECTOR *v = mesh->vertices + ix[j];
                static const MODEL_VECTOR zero = {0};
                const MODEL_VECTOR *n = ni[j] < mesh->normal_count ? mesh->normals + ni[j] : &zero;
                uint32 color = r[(g & 2) && j ? (g & 4 ? 6 : 3) + j : 3];
                // use the front light palette only on the nose of the model
                if ((clut == 192 || clut == 193) && v->v[2] * car->forward * car->scale > .75f * fabsf(car->nose))
                {
                    low = fminf(low, v->v[1]);
                    high = fmaxf(high, v->v[1]);
                }
                uint32 flags = 24 | (g & 4) | (r[3] >> 24 & 1) | (r[0] >> 23 & 32);
                out[i] = (VID_VERTEX16){
                    .pos = {v->v[0], v->v[1], v->v[2]},
                    .n = {n->v[0], n->v[1], n->v[2]},
                    .color = {(uint8)color, (uint8)(color >> 8), (uint8)(color >> 16), 255},
                    .uv = {(uint8)uv[j], (uint8)(uv[j] >> 8)},
                    .tex = {(uint16)page, (uint16)clut, (uint16)flags},
                    .rect = {rect[0], rect[1]},
                };
            }
            // glass shares paint palettes, so select reflective faces spanning the cabin sides
            if ((out->tex[2] & 36) == 36 && clut != 194 && clut != 195)
            {
                float roof = mesh->upper.v[1];
                float length = fmaxf(fabsf(mesh->lower.v[2]), fabsf(mesh->upper.v[2]));
                float bottom = roof, top = 0.f, extent = 0.f;
                for (uint32 i = 0; i < size; ++i)
                {
                    bottom = fminf(bottom, out[i].pos[1]);
                    top = fmaxf(top, out[i].pos[1]);
                    extent = fmaxf(extent, fabsf(out[i].pos[2]));
                }
                if (bottom > .4f * roof && top > .78f * roof && top - bottom > .12f * roof && extent < .88f * length)
                {
                    uint32 row = (clut >> 6) * 4 + (clut & 63);
                    if (row < 16)
                    {
                        for (uint32 i = 0; i < size; ++i)
                            out[i].tex[3] = glass_masks[page & 31][row];
                    }
                }
            }
        }
    }
    car->lamp_height = high > low ? .5f * (low + high) * car->scale : 130.f;
    hd_wheel_mesh(out + count);
    vid_mesh_commit(car->mesh);
    vid_mesh_static(car->mesh);
}

static sint32 hd_capture_pose(HD_POSE *pose, const ROTATION *rotation, const uint32 *position, sint32 reset)
{
    MATRIXF matrix = {0};
    pose->previous = pose->current;
    for (uint32 i = 0; i < 3; ++i)
    {
        for (uint32 j = 0; j < 3; ++j)
        {
            matrix.m[i][j] = rotation->v[i * 3 + j] / 4096.f;
        }
        pose->current.position[i] = (sint32)position[i] / 256.f;
        if (fabsf(pose->current.position[i] - pose->previous.position[i]) > 4096.f)
            reset = 1;
    }
    MatrixQuatf(&matrix, &pose->current.rotation);
    if (reset)
        pose->previous = pose->current;
    return reset;
}

static void hd_pose_rows(float rows[3][4], const HD_POSE *pose, float phase, float scale)
{
    MATRIXF matrix;
    QUATF rotation;
    SlerpQuatf(&pose->previous.rotation, &pose->current.rotation, phase, &rotation);
    QuatMatrixf(&rotation, &matrix);
    for (uint32 i = 0; i < 3; ++i)
    {
        for (uint32 j = 0; j < 3; ++j)
        {
            rows[i][j] = matrix.m[i][j] * scale;
        }
        rows[i][3] = pose->previous.position[i] + (pose->current.position[i] - pose->previous.position[i]) * phase;
    }
}

static void hd_race_wheels(HD_CAR *car, const RACE_VEHICLE *vehicle, const MODEL_POSE *body)
{
    for (uint32 w = 0; w < 4; ++w)
    {
        const DISPLAY_WHEEL *wheel = &vehicle->wheels[w];
        sint32 side = (w & 1) ? -1 : 1;
        sint32 yaw = side * 1024 - (w < 2 ? (sint16)vehicle->dynamics.steering : 0);
        sint32 camber = (sint16)vehicle->dynamics.parameters.camber[w >> 1];
        sint32 roll = side * (sint16)vehicle->dynamics.wheels[w].rotation;
        float sx = angle_sin(yaw) / 4096.f, cx = angle_cos(yaw) / 4096.f;
        float sy = angle_sin(camber) / 4096.f, cy = angle_cos(camber) / 4096.f;
        float sz = angle_sin(roll) / 4096.f, cz = angle_cos(roll) / 4096.f;
        // the original wheel basis is yaw, negative camber and spin
        float local[3][3] = {
            {cx * cz - sx * sy * sz,  -cx * sz - sx * sy * cz, sx * cy},
            {cy * sz,                 cy * cz,                 sy     },
            {-sx * cz - cx * sy * sz, sx * sz - cx * sy * cz,  cx * cy},
        };
        HD_POSE *pose = &car->wheels[w];
        pose->previous = pose->current;
        MATRIXF rotation = {0};
        for (uint32 i = 0; i < 3; ++i)
        {
            float position = car->pose.current.position[i];
            for (uint32 j = 0; j < 3; ++j)
            {
                float axis = body->rotation.v[i * 3 + j] / 4096.f;
                position += axis * (sint16)wheel->offset[j] / 16.f;
                for (uint32 k = 0; k < 3; ++k)
                {
                    rotation.m[i][k] += axis * local[j][k];
                }
            }
            pose->current.position[i] = position;
        }
        MatrixQuatf(&rotation, &pose->current.rotation);
        if (!(car->last_wheels & (1u << w)))
            pose->previous = pose->current;
        car->radii[w] = wheel->radius / 65536.f;
        car->widths[w] = wheel->scale / 4096.f;
        car->wheel_mask |= 1u << w;
    }
}

static void hd_capture_cars(sint32 reset)
{
    for (uint32 i = 0; i < ROSTER_CAPACITY; ++i)
    {
        HD_CAR *car = track.cars + i;
        const RACE_VEHICLE *vehicle = race_session.vehicles + i;
        const CAR_GEOMETRY *model = race_session.models[i];
        sint32 active = i < (uint32)race_roster.active_count && model && (vehicle->flags & 1);
        if (!active)
        {
            car->active = 0;
            continue;
        }
        if (!car->mesh || car->source != model)
        {
            if (car->mesh)
                vid_mesh_free(car->mesh);
            hd_car_build(car, model);
            car->source = model;
            car->active = 0;
        }
        const MODEL_POSE *pose = &race_session.visibility[i].pose;
        sint32 cut = hd_capture_pose(&car->pose, &pose->rotation, pose->position, reset || !car->active);
        car->last_wheels = cut ? 0 : car->wheel_mask;
        car->wheel_mask = 0;
        car->page = vehicle->tpage;
        car->brake = vehicle->dynamics.brake != 0;
        car->active = 1;
        hd_race_wheels(car, vehicle, pose);
        // row +8 carries the open-air track tint, independent of wheel contact
        car->clut = race_roster.cars[i].clut + 8 * 64;
    }
}

static void hd_wheel_pose(HD_CAR *car, uint32 wheel, float radius, float width)
{
    car->radii[wheel] = radius;
    car->widths[wheel] = width;
    ROTATION rotation = geometry_workspace.wheel_rotation;
    if (width > 0)
    {
        for (uint32 i = 2; i < 9; i += 3)
        {
            rotation.v[i] = (sint16)(rotation.v[i] / width);
        }
    }
    hd_capture_pose(&car->wheels[wheel], &rotation, geometry_workspace.wheel_position, !(car->last_wheels & (1u << wheel)));
    car->wheel_mask |= 1u << wheel;
}

static void hd_sun(float *ray, const char *name)
{
    // estimated from road modulation and tree placement in COURSE.DAT
    float angle = 205.f, slope = 1.f;
    if (strstr(name, "testline") || strstr(name, "HSR"))
    {
        // fit the continuous treeline as well as the foreground trees
        angle = 318.f;
        slope = 1.7f;
    }
    else if (strstr(name, "test_in2") || strstr(name, "DF_"))
        angle = 120.f;
    else if (strstr(name, "circuit") || strstr(name, "short") || strstr(name, "gv"))
        angle = 160.f;
    else if (strstr(name, "autumn") || strstr(name, "mini"))
        angle = 355.f;
    angle *= 0.01745329252f;
    ray[0] = slope * cosf(angle);
    ray[1] = slope * sinf(angle);
}

static void hd_light(HD_VIEW *view, uint32 layer, float phase)
{
    float(*p)[4] = view->params;
    hd_pose_rows(p, &view->pose, phase, 1.f);
    for (uint32 i = 0; i < 3; ++i)
    {
        p[3][i] = p[i][3];
    }
    p[10][0] = (float)layer;
    p[10][1] = (float)view->night;
    if (view->night)
    {
        hd_lamps(view);
        uint32 count = 0;
        for (uint32 slot = 0; slot < ROSTER_CAPACITY; ++slot)
        {
            const HD_CAR *car = track.cars + slot;
            if (!car->active)
                continue;
            float(*beam)[4] = p + 34 + 4 * count++;
            float axes[3][4];
            hd_pose_rows(axes, &car->pose, phase, 1.f);
            // aim two percent below the body axis, rotating both projection rows
            const float slope = .02f, cosine = 1.f / sqrtf(1.f + slope * slope);
            for (uint32 i = 0; i < 3; ++i)
            {
                beam[3][i] = axes[i][3] + axes[i][2] * (car->nose + car->forward * 8.f) + axes[i][1] * car->lamp_height;
                beam[0][i] = axes[i][0] * 1.65f;
                float forward = axes[i][2] * car->forward;
                beam[2][i] = (forward - slope * axes[i][1]) * cosine;
                beam[1][i] = (axes[i][1] + slope * forward) * (4.f * cosine);
            }
            beam[3][3] = (float)slot;
            for (uint32 i = 0; i < 3; ++i)
            {
                beam[i][3] = -(beam[i][0] * beam[3][0] + beam[i][1] * beam[3][1] + beam[i][2] * beam[3][2]);
            }
        }
        p[15][0] = (float)count;
    }
    else
    {
        p[15][1] = view->ray[0];
        p[15][2] = view->ray[1];
        // project along the sun ray onto XZ, with positive Y toward the light
        for (uint32 i = 0; i < 2; ++i)
        {
            uint32 axis = i * 2;
            float center = p[3][axis] + view->ray[i] * p[3][1];
            // snap each projection to whole shadow texels
            const float half_size = HD_CASCADE_SIZE * .5f;
            for (uint32 layer = 0; layer < 2; ++layer)
            {
                float radius = (layer ? 24.f : 192.f) * 256.f;
                float offset = (layer ? 12.f : 120.f) * 256.f;
                float *row = p[(layer ? 32 : 6) + i];
                row[axis] = 1.f / radius;
                row[1] = view->ray[i] / radius;
                row[3] = -floorf((center + p[2][axis] * offset) * half_size / radius + .5f) / half_size;
            }
        }
        p[8][1] = -1.f / 32768.f;
        p[8][3] = p[3][1] / 32768.f;
        p[9][3] = 1.f;
    }
}

static void hd_mirror_rows(float p[][4])
{
    for (uint32 i = 0; i < 4; ++i)
    {
        p[1][i] = -p[1][i];
    }
}

static void hd_draw_car(const HD_CAR *car, uint32 slot, float p[][4], float phase, float reflection, sint32 mirror)
{
    hd_pose_rows(&p[11], &car->pose, phase, car->scale);
    if (mirror)
        hd_mirror_rows(p + 11);
    p[14][0] = (float)car->clut;
    p[15][3] = (float)car->brake;
    p[14][1] = 1.f / (car->scale * 64.f);
    p[14][2] = reflection;
    p[14][3] = (float)car->page;
    // rows 60..71 are four rigid wheel transforms in the same draw as the body
    for (uint32 w = 0; w < 4; ++w)
    {
        float(*rows)[4] = p + 60 + 3 * w;
        if (!(car->wheel_mask & (1u << w)))
        {
            memset(rows, 0, 3 * sizeof(*rows));
            continue;
        }
        hd_pose_rows(rows, &car->wheels[w], phase, car->radii[w]);
        if (mirror)
            hd_mirror_rows(rows);
        for (uint32 row = 0; row < 3; ++row)
            rows[row][2] *= car->widths[w];
    }
    vid_uniforms(&p[0][0], 72);
    if (!vid_submit(car->mesh, NULL, 0, car->count))
        game_failure("HD car submit", slot);
}

static const char preview_fragment[] = HD_VRAM_GLSL HD_LIGHT_GLSL "flat in uvec4 info;flat in uvec2 bounds;in vec2 reflectUV;" HD_GLASS_GLSL "void main(){vec3 rgb=vColor.rgb;" HD_ALBEDO_GLSL "if((info.z&32u)!=0u&&uDraw[14].z>0.){vec2 coord=reflectUV+uDraw[16].zw-64.;uint word;"
                                                                  "vec4 env=vidPsxSample(coord,uint(uDraw[16].x),uint(uDraw[16].y),ivec4(0,0,256,256),3u,0u,true,true,word);"
                                                                  "rgb+=env.rgb*uDraw[14].z*(1.+.4*glassCoverage());}"
                                                                  "outColor=vec4(clamp(rgb,0.,1.),1.);}";

typedef struct
{
    HD_CAR car;
    HD_POSE camera;
    const uint32 *tag[2];
    float reflection[2], environment[4];
    sint16 x, y, distance;
    uint16 near_z;
} HD_PREVIEW;

static struct
{
    HD_PREVIEW *items;
    uint32 count, capacity, previous;
    VID_SHADER *shader;
    VID_MATERIAL *material;
} preview;

static void hd_preview_free(void)
{
    for (uint32 i = 0; i < preview.capacity; ++i)
    {
        if (preview.items[i].car.mesh)
            vid_mesh_free(preview.items[i].car.mesh);
    }
    free(preview.items);
    if (preview.material)
        vid_mat_free(preview.material);
    if (preview.shader)
        vid_shader_free(preview.shader);
    memset(&preview, 0, sizeof(preview));
}

void hd_preview_invalidate(const CAR_GEOMETRY *model)
{
    // a selection can replace the geometry in the same file buffer
    for (uint32 i = 0; i < preview.capacity; ++i)
    {
        if (preview.items[i].car.source == model)
            preview.items[i].car.source = NULL;
    }
}

sint32 hd_preview_capture(const CAR_GEOMETRY *model)
{
    if (!hd.recording || track.count)
        return 0;
    const GEOMETRY_WORKSPACE *g = &geometry_workspace;
    const uint32 *tag = (const uint32 *)g->draw_ordering + 1;
    if (g->winding)
    {
        // the floor reflection reuses the body and wheel poses
        if (!preview.count)
            game_failure("HD preview reflection", 0);
        preview.items[preview.count - 1].tag[1] = tag;
        return 1;
    }
    if (preview.count == preview.capacity)
    {
        uint32 capacity = preview.capacity ? preview.capacity * 2 : 2;
        HD_PREVIEW *items = realloc(preview.items, capacity * sizeof(*items));
        if (!items)
            game_failure("HD preview allocation", capacity);
        memset(items + preview.capacity, 0, (capacity - preview.capacity) * sizeof(*items));
        preview.items = items;
        preview.capacity = capacity;
    }
    HD_PREVIEW *item = &preview.items[preview.count++];
    HD_CAR *car = &item->car;
    sint32 reset = preview.count > preview.previous || car->source != model || item->distance != g->view.distance;
    if (car->source != model)
    {
        if (car->mesh)
            vid_mesh_free(car->mesh);
        hd_car_build(car, model);
        car->source = model;
    }
    hd_capture_pose(&item->camera, &g->view.inverse, g->view.position, reset);
    hd_capture_pose(&car->pose, &g->object.rotation, g->object.position, reset);
    car->clut = g->palette_bias >> 16;
    car->last_wheels = reset ? 0 : car->wheel_mask;
    car->wheel_mask = 0;
    item->x = g->view.center_x;
    item->y = g->view.center_y;
    item->distance = g->view.distance;
    item->near_z = g->view.near_z;
    item->tag[0] = tag;
    item->tag[1] = NULL;
    item->reflection[0] = item->reflection[1] = 0;
    item->environment[0] = (float)(g->reflection_texture >> 16);
    item->environment[1] = (float)(g->reflection_texture & 65535);
    item->environment[2] = g->reflection_x;
    item->environment[3] = g->reflection_y;
    return 1;
}

void hd_preview_light(void)
{
    if (geometry_workspace.reflection_mask)
        preview.items[preview.count - 1].reflection[geometry_workspace.winding != 0] = (geometry_workspace.reflection_color[0] & 255) / 128.f;
}

sint32 hd_preview_wheel(uint32 wheel, sint32 radius, sint32 scale)
{
    if (!hd.recording || !preview.count)
        return 0;
    if (!geometry_workspace.winding)
    {
        HD_CAR *car = &preview.items[preview.count - 1].car;
        car->page = geometry_workspace.wheel_page;
        hd_wheel_pose(car, wheel, radius / 65536.f, scale / 4096.f);
    }
    return 1;
}

static void hd_preview_draw(uint32 index, uint32 mirror, VID_RECT viewport, float phase)
{
    if (!preview.shader)
    {
        preview.shader = vid_shader_create(world_vertex, preview_fragment);
        preview.material = vid_mat_create();
        if (!preview.material || !preview.shader)
            game_failure("HD preview resources", index);
        VID_MATERIAL_DATA *data = vid_mat_data(preview.material);
        data->texture = hd.vram;
        data->shader = preview.shader;
        data->depth_test = data->depth_write = 1;
        vid_mat_commit(preview.material);
    }
    const HD_PREVIEW *item = &preview.items[index];
    float p[72][4] = {0};
    hd_pose_rows(p, &item->camera, phase, 1.f);
    for (uint32 i = 0; i < 3; ++i)
    {
        p[3][i] = p[i][3];
    }
    p[3][3] = item->near_z;
    p[4][0] = 2.f * item->distance / hd.page.w;
    p[4][1] = 2.f * item->distance / hd.page.h;
    p[4][2] = 2.f * item->x / hd.page.w - 1.f;
    p[4][3] = 1.f - 2.f * item->y / hd.page.h;
    memcpy(p[16], item->environment, sizeof(item->environment));
    vid_viewport(viewport);
    vid_pass(preview.material);
    hd_draw_car(&item->car, index, p, phase, item->reflection[mirror], mirror);
}

static void hd_draw_cars(HD_VIEW *view, float phase, sint32 depth)
{
    float(*p)[4] = view->params;
    for (uint32 i = 0; i < ROSTER_CAPACITY; ++i)
    {
        const HD_CAR *car = &track.cars[i];
        if (!car->active || (!depth && !(view->cars & (1u << i))) || (depth && view->night && depth == (sint32)i + 1))
            continue;
        hd_draw_car(car, i, p, phase, view->reflection[i], 0);
    }
}

static void hd_level_ranges(const float projection[4][4], const uint8 *selected)
{
    VID_INDEX *indices = selected ? NULL : track.casters;
    uint32 start = 0, count = 0;
    for (uint32 i = 0; i < track.segment_count + 33; ++i)
    {
        const HD_SPAN *span = i < track.segment_count ? track.segments + i : track.objects + (i - track.segment_count);
        if (!span->count || (selected && !selected[i]) || !hd_intersects(span, projection))
            continue;
        uint32 first = indices ? track.caster_offsets[i] : span->first;
        uint32 size = indices ? track.caster_offsets[i + 1] - first : span->count;
        if (first != start + count)
        {
            if (count && !vid_submit(track.mesh, indices, start, count))
                game_failure("HD level range", i);
            count = 0;
            start = first;
        }
        count += size;
    }
    if (count && !vid_submit(track.mesh, indices, start, count))
        game_failure("HD level draw", count);
}

static void hd_shadow_layer(HD_VIEW *view, uint32 layer, float phase, VID_TARGET **active)
{
    sint32 beam = view->night && layer < ROSTER_CAPACITY;
    VID_TARGET *target = beam ? track.headlights : track.shadow;
    uint32 slice = view->night && !beam ? layer - ROSTER_CAPACITY : layer;
    if (*active && *active != target && (!vid_end() || !vid_begin(0, 0, 0)))
        game_failure("HD shadow target switch", layer);
    if (*active != target ? !vid_target_select_depth_layer(target, slice) : !vid_target_next_part(slice))
        game_failure("HD shadow layer", layer);
    *active = target;
    sint32 size = beam ? HD_HEADLIGHT_SIZE : view->night ? HD_LAMP_SIZE : HD_CASCADE_SIZE;
    vid_viewport((VID_RECT){0, 0, size, size});
    vid_uniforms(&view->params[0][0], 72);
    vid_pass(track.depth_material);
    hd_level_ranges(view->params + 6, NULL);
    hd_draw_cars(view, phase, layer + 1);
}

static void hd_shadows(float phase)
{
    if (!track.count)
        return;
    if (!vid_begin(0, 0, 0))
        game_failure("HD shadow target", 0);
    VID_TARGET *active = NULL;
    for (uint32 i = 0; i < track.count; ++i)
    {
        HD_VIEW *view = &track.views[i];
        hd_light(view, i, phase);
        float(*p)[4] = view->params;
        p[10][3] = 1.f;
        float projection[4][4];
        memcpy(projection, p[6], sizeof(projection));
        if (!view->night)
        {
            hd_shadow_layer(view, i, phase, &active);
            memcpy(p[6], p[32], 2 * sizeof(*p));
            hd_shadow_layer(view, 2 + i, phase, &active);
        }
        else if (!i)
        {
            // both views sample the same car poses and beam projections
            for (uint32 j = 0; j < (uint32)p[15][0]; ++j)
            {
                // recover the clip depth row from the forward row and fixed headlight planes
                const float(*beam)[4] = p + 34 + 4 * j;
                memcpy(p[6], beam, 2 * sizeof(*p));
                memcpy(p[9], beam[2], sizeof(*p));
                for (uint32 k = 0; k < 4; ++k)
                    p[8][k] = p[9][k] * (23040.f + 48.f) / (23040.f - 48.f);
                p[8][3] -= 2.f * 23040.f * 48.f / (23040.f - 48.f);
                hd_shadow_layer(view, (uint32)beam[3][3], phase, &active);
            }
        }
        for (uint32 j = 0; j < 4 && j < (uint32)p[10][2]; ++j)
        {
            // downward spotlight with the same clip planes used for sampling
            const float *lamp = p[16 + 2 * j];
            memset(p[6], 0, sizeof(projection));
            p[6][0] = p[7][2] = .5f;
            p[6][3] = -.5f * lamp[0];
            p[7][3] = -.5f * lamp[2];
            p[8][1] = -5152.f / 5088.f;
            p[8][3] = -p[8][1] * lamp[1] - 2.f * 5120.f * 32.f / 5088.f;
            p[9][1] = -1.f;
            p[9][3] = lamp[1];
            hd_shadow_layer(view, ROSTER_CAPACITY + 4 * i + j, phase, &active);
        }
        memcpy(p[6], projection, sizeof(projection));
        p[10][3] = 0.f;
    }
    if (!active)
        vid_cancel();
    else if (!vid_end())
        game_failure("HD shadow completion", 0);
}

void hd_car_visible(uint32 slot, uint32 reflection)
{
    if (hd_course_active())
    {
        HD_VIEW *view = geometry_workspace.winding ? &track.rear : &track.views[track.count - 1];
        view->cars |= 1u << slot;
        view->reflection[slot] = (reflection & 255) / 128.f;
    }
}

void hd_race_view(sint32 index)
{
    if (!hd.recording)
        return;
    if (!track.mesh)
    {
        const char *course = race_course_name_get(race_session.course);
        track.night = strstr(course, "highway") || strstr(course, "shortway") || strstr(course, "outbahn");
        hd_resources();
        hd_track_build();
        hd_sky_build();
        hd_glow_build();
    }
    if (track.count >= 2)
        game_failure("HD view", index);
    HD_VIEW *view = &track.views[track.count++];
    const RACE_CAMERA *camera = race_session.view_camera;
    const char *name = race_course_name_get(race_session.course);
    uint32 mode = (uint8)camera->mode | ((uint8)camera->sequence << 8) | ((uint8)camera->rear << 16) | ((uint32)(uint8)camera->follow << 24);
    sint32 reset = !view->indices || view->mode != mode || view->view != index || view->paused != race_session.paused || !view->camera.width;
    if (track.count == 1)
    {
        if (reset)
            track.had_rear = 0;
        hd_capture_cars(reset);
        hd_capture_smoke(reset);
    }
    view->owner = camera->car ? camera->car->slot : ROSTER_CAPACITY;
    if (!view->surface)
    {
        view->environment = vid_target_create_cube(128);
        view->surface = vid_mat_create();
        if (!view->environment || !view->surface)
            game_failure("HD environment", index);
        VID_MATERIAL_DATA *data = vid_mat_data(view->surface);
        data->texture = hd.vram;
        data->shader = track.shader;
        data->aux[0] = vid_target_texture(track.shadow);
        data->aux[1] = vid_target_texture(view->environment);
        data->aux_filter[0] = VID_FILTER_LINEAR;
        data->aux[2] = vid_target_texture(track.night ? track.headlights : track.shadow);
        data->aux_filter[2] = VID_FILTER_LINEAR;
        data->aux_filter[1] = VID_FILTER_TRILINEAR;
        vid_tex_set_mip_levels(data->aux[1], 4);
        data->depth_test = data->depth_write = 1;
        vid_mat_commit(view->surface);
    }
    view->night = track.night;
    hd_sun(view->ray, name);
    view->mode = mode;
    view->paused = race_session.paused;
    view->cars = 0;
    memset(view->params, 0, sizeof(view->params));
    hd_capture_pose(&view->pose, &camera->pose.inverse, camera->pose.position, reset);
    view->camera = camera->pose;
    view->lighting = *course_entry(race_session.course);
    view->view = index;
    view->tag = (const uint32 *)render_layers.race_course.current + render_layers.race_course.count - 1;
    if (view->indices && view->segment == camera->segment)
        return;
    if (!view->indices)
        view->indices = vid_index_create(track.vertices);
    if (!view->indices || (uint32)camera->segment >= course_track.segment_count)
        game_failure("HD visible segments", camera->segment);
    if (track.glow && !view->glow)
    {
        view->glow = vid_index_create(track.lamp_count * HD_GLOW_VERTICES);
        if (!view->glow)
            game_failure("HD glow indices", index);
    }
    uint32 *glow = view->glow ? vid_index_data(view->glow) : NULL;
    view->glow_count = 0;
    view->segment = camera->segment;
    const COURSE_SEGMENT *origin = course_track.segments + view->segment;
    uint32 *indices = vid_index_data(view->indices);
    uint32 mask = 0;
    memset(view->selected, 0, sizeof(view->selected));
    uint8 visible[219];
    uint32 count = 0;
    // extend the authored visibility by one more hop without expanding recursively
    for (uint32 step = 0, limit = 1; step < limit; ++step)
    {
        const COURSE_SEGMENT *from = step ? course_track.segments + visible[step - 1] : origin;
        for (uint32 i = 0; i < from->visible_count; ++i)
        {
            uint32 id = from->visible[i] & 16383;
            if (id >= track.segment_count || id >= sizeof(visible))
                game_failure("HD segment", id);
            if (!view->selected[id])
            {
                visible[count++] = (uint8)id;
                view->selected[id] = 1;
            }
        }
        if (!step)
            limit = count + 1;
    }
    view->count = 0;
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 id = visible[i];
        mask |= course_track.segments[id].header.flags;
        uint32 size = course_track.segments[id].meshes[0].counts[9] * HD_GLOW_VERTICES;
        for (uint32 j = 0; j < size; ++j)
            glow[view->glow_count++] = track.lamp_first[id] * HD_GLOW_VERTICES + j;
        HD_SPAN span = track.segments[id];
        for (uint32 j = 0; j < span.count; ++j)
        {
            indices[view->count++] = span.first + j;
        }
    }
    for (uint32 i = 0; i < 33; ++i, mask >>= 1)
    {
        if (i != 32 && !(mask & 1))
            continue;
        view->selected[track.segment_count + i] = 1;
        HD_SPAN span = track.objects[i];
        for (uint32 j = 0; j < span.count; ++j)
        {
            indices[view->count++] = span.first + j;
        }
    }
    vid_index_commit(view->indices, view->count);
    if (view->glow_count)
        vid_index_commit(view->glow, view->glow_count);
}

sint32 hd_course_active(void)
{
    return hd.recording && track.count != 0;
}

void hd_rear_view(const SCENE_VIEW *camera)
{
    if (!hd_course_active())
        return;
    HD_VIEW *rear = &track.rear;
    // remove the reflection before quaternion interpolation
    ROTATION rotation = camera->inverse;
    for (uint32 i = 6; i < 9; ++i)
    {
        rotation.v[i] = -rotation.v[i];
    }
    hd_capture_pose(&rear->pose, &rotation, camera->position, !track.had_rear);
    rear->camera = *camera;
    rear->cars = 0;
    rear->tag = (const uint32 *)render_layers.race_secondary.current + render_layers.race_secondary.count - 3;
    track.has_rear = 1;
}

static void hd_fog(HD_VIEW *view)
{
    float(*params)[4] = view->params;
    params[5][0] = (float)(view->lighting.depth_start * 131 >> 6);
    params[5][1] = (float)(view->lighting.depth_end * 131 >> 6);
    params[5][2] = view->lighting.camera_flags & 128 ? view->lighting.depth_strength / 4096.f : 0.f;
}

static sint32 hd_environment_face(void *context, const VID_CUBE_FACE *face)
{
    HD_VIEW *cube = context;
    float(*p)[4] = cube->params;
    for (uint32 row = 0; row < 3; ++row)
        memcpy(p[row], face->rotation[row], sizeof(face->rotation[row]));
    if (track.sky)
        hd_sky_draw(cube);
    vid_uniforms(&p[0][0], 72);
    vid_pass(track.capture_material);
    // test each span against the four side planes of this 90 degree face
    float planes[4][4] = {0};
    for (uint32 row = 0; row < 3; ++row)
    {
        float *plane = planes[row == 2 ? 3 : row];
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            plane[axis] = p[row][axis];
            plane[3] -= plane[axis] * p[3][axis];
        }
    }
    hd_level_ranges(planes, cube->selected);
    for (uint32 i = 0; i < ROSTER_CAPACITY; ++i)
    {
        const HD_CAR *car = &track.cars[i];
        if (!car->active || i == cube->owner)
            continue;
        const CAR_MESH *mesh = &car->source->levels[0];
        HD_SPAN bounds = {0};
        float radius = 0.f;
        for (uint32 axis = 0; axis < 3; ++axis)
        {
            float a = car->pose.previous.position[axis];
            bounds.center[axis] = a + cube->capture_phase * (car->pose.current.position[axis] - a);
            radius += fmaxf(fabsf((float)mesh->lower.v[axis]), fabsf((float)mesh->upper.v[axis])) * car->scale;
        }
        bounds.half[0] = bounds.half[1] = bounds.half[2] = radius;
        if (hd_intersects(&bounds, planes))
            hd_draw_car(car, i, p, cube->capture_phase, 0.f, 0);
    }
    return 1;
}

static void hd_environments(float phase)
{
    // the main view gets its background plane from the ordering table
    uint32 sky = sky_mesh.materials[0];
    float clear[3] = {(sky & 255) / 255.f, ((sky >> 8) & 255) / 255.f, ((sky >> 16) & 255) / 255.f};
    for (uint32 i = 0; i < track.count; ++i)
    {
        HD_VIEW *view = &track.views[i];
        // each viewport captures its own visible spans and shadow layers
        HD_VIEW cube = {0};
        cube.owner = view->owner;
        cube.capture_phase = phase;
        memcpy(cube.params, view->params, sizeof(cube.params));
        memcpy(cube.selected, view->selected, sizeof(cube.selected));
        cube.lighting = view->lighting;
        hd_fog(&cube);
        float(*p)[4] = cube.params;
        if (view->owner < ROSTER_CAPACITY && track.cars[view->owner].active)
        {
            const HD_CAR *owner = &track.cars[view->owner];
            float axes[3][4];
            hd_pose_rows(axes, &owner->pose, phase, 1.f);
            float height = (sint16)owner->source->levels[0].upper.v[1] * owner->scale * .8f;
            for (uint32 axis = 0; axis < 3; ++axis)
                p[3][axis] = axes[axis][3] + axes[axis][1] * height;
        }
        p[3][3] = 8.f;
        p[4][0] = 1.f;
        p[4][1] = -1.f;
        // repeated presents inherit the main camera's off-centre projection
        p[4][2] = p[4][3] = 0.f;
        // the capture shader omits reflective overlays to prevent feedback
        if (!vid_cube_capture(view->environment, clear, hd_environment_face, &cube))
            game_failure("HD cubemap capture", i);
    }
}

static void hd_course_draw(HD_VIEW *view, VID_RECT rect, float phase)
{
    sint32 height = rect.h;
    if (view->view)
    {
        rect.y = view->view == 1 ? height / 2 : 0;
        rect.h = view->view == 1 ? height - rect.y : height / 2;
    }
    const SCENE_VIEW *camera = &view->camera;
    float(*params)[4] = view->params;
    params[3][3] = camera->near_z;
    params[4][1] = 2.f * camera->distance / camera->height;
    params[4][0] = params[4][1] * rect.h / rect.w;
    params[4][3] = 1.f - 2.f * camera->center_y / camera->height;
    hd_fog(view);
    vid_viewport(rect);
    if (view != &track.rear && track.sky)
        hd_sky_draw(view);
    vid_uniforms(&params[0][0], 72);
    vid_pass(view == &track.rear ? track.views[0].surface : view->surface);
    if (view->count && !vid_submit(track.mesh, view->indices, 0, view->count))
        game_failure("HD course draw", view->count);
    hd_draw_cars(view, phase, 0);
    if (view->glow_count || (track.smoke_count && view != &track.rear))
    {
        float rows[6][4];
        memcpy(rows, params, 5 * sizeof(rows[0]));
        rows[5][0] = phase;
        rows[5][1] = camera->distance;
        rows[5][2] = rows[5][3] = 0;
        if (view->glow_count)
        {
            rows[5][0] = camera->distance;
            vid_uniforms(&rows[0][0], 6);
            vid_pass(track.glow_material);
            if (!vid_submit(track.glow, view->glow, 0, view->glow_count))
                game_failure("HD glow draw", view->glow_count);
            rows[5][0] = phase;
        }
        if (!track.smoke_count)
            return;
        vid_uniforms(&rows[0][0], 6);
        vid_pass(track.smoke_material);
        if (!vid_submit(track.smoke, NULL, 0, track.smoke_count))
            game_failure("HD smoke draw", track.smoke_count);
    }
}

static void hd_rear_draw(VID_RECT viewport, float phase)
{
    HD_VIEW *view = &track.views[0], *rear = &track.rear;
    const SCENE_VIEW *camera = &rear->camera;
    // share static visibility and shadow layers with the cockpit
    rear->indices = view->indices;
    rear->count = view->count;
    rear->lighting = view->lighting;
    memcpy(rear->params, view->params, sizeof(rear->params));
    float(*p)[4] = rear->params;
    hd_pose_rows(p, &rear->pose, phase, 1.f);
    for (uint32 i = 0; i < 3; ++i)
    {
        p[3][i] = p[i][3];
        p[2][i] = -p[2][i];
    }
    sint32 x = (105 * viewport.w + hd.page.w / 2) / hd.page.w;
    sint32 y = (14 * viewport.h + hd.page.h / 2) / hd.page.h;
    sint32 right = ((105 + camera->width) * viewport.w + hd.page.w / 2) / hd.page.w;
    sint32 bottom = ((14 + camera->height) * viewport.h + hd.page.h / 2) / hd.page.h;
    if (right > x && bottom > y)
    {
        VID_RECT rect = {viewport.x + x, viewport.y + y, right - x, bottom - y};
        vid_viewport(rect);
        if (!vid_clear_depth())
            game_failure("HD rear depth", 0);
        hd_course_draw(rear, rect, phase);
    }
    rear->indices = NULL;
}

static VID_MATERIAL *hd_material(uint32 blend, uint32 mask)
{
    VID_MATERIAL **slot = &hd.materials[blend][mask];
    if (!*slot)
    {
        *slot = vid_mat_create();
        if (!*slot)
            game_failure("HD material", blend);
        VID_MATERIAL_DATA *data = vid_mat_data(*slot);
        data->texture = hd.vram;
        data->shader = hd.shader;
        data->blend = blend;
        data->mask = (mask & 2 ? VID_MASK_TEST_CLEAR : 0) | (mask & 1 ? VID_MASK_WRITE_SET : VID_MASK_WRITE_CLEAR);
        data->depth_write = data->depth_test = 0;
        vid_mat_commit(*slot);
    }
    return *slot;
}

static HD_RANGE *hd_range(HD_PASS pass, uint32 index)
{
    if (hd.count == hd.range_capacity)
    {
        hd.range_capacity = hd.range_capacity ? hd.range_capacity * 2 : 256;
        HD_RANGE *ranges = realloc(hd.ranges, hd.range_capacity * sizeof(*ranges));
        if (!ranges)
            game_failure("HD ranges", hd.range_capacity);
        hd.ranges = ranges;
    }
    HD_RANGE *range = &hd.ranges[hd.count++];
    *range = (HD_RANGE){.pass = pass, .index = index, .first = hd.used, .backdrop = hd.backdrop};
    return range;
}

static VID_VERTEX16 *hd_reserve(uint32 count, uint32 blend, uint32 mask)
{
    if (hd.used + count > hd.capacity)
    {
        hd.capacity = hd.capacity ? hd.capacity * 2 : 8192;
        VID_GEOMETRY *mesh = vid_mesh_create_16(hd.capacity);
        if (!mesh)
            game_failure("HD vertices", hd.capacity);
        if (hd.mesh)
        {
            memcpy(vid_mesh_data_16(mesh), vid_mesh_data_16(hd.mesh), hd.used * sizeof(VID_VERTEX16));
            vid_mesh_free(hd.mesh);
        }
        hd.mesh = mesh;
    }
    const HD_RANGE *last = hd.count ? hd.ranges + hd.count - 1 : NULL;
    if (!last || last->pass != HD_UI || last->blend != blend || last->mask != mask || last->backdrop != hd.backdrop)
    {
        HD_RANGE *range = hd_range(HD_UI, 0);
        range->blend = blend;
        range->mask = mask;
    }
    hd.ranges[hd.count - 1].count += count;
    VID_VERTEX16 *vertices = vid_mesh_data_16(hd.mesh) + hd.used;
    hd.used += count;
    return vertices;
}

static void hd_packet_span(const uint8 *start, const uint8 *end, sint32 edge, sint32 filtered, sint32 replaced)
{
    if (!hd.recording || start == end)
        return;
    if (hd.anchor_count >= sizeof(hd.anchors) / sizeof(hd.anchors[0]))
        game_failure("HD packet spans", hd.anchor_count);
    hd.anchors[hd.anchor_count].start = (uintptr)start;
    hd.anchors[hd.anchor_count].end = (uintptr)end;
    hd.anchors[hd.anchor_count].edge = edge;
    hd.anchors[hd.anchor_count].filtered = filtered;
    hd.anchors[hd.anchor_count++].replaced = replaced;
}

void hd_preview_platform(const uint8 *start)
{
    hd_packet_span(start, race_frame.cursor, 2, 0, 0);
}

void hd_hud_edge(const uint8 *start, sint32 edge)
{
    if (hd_course_active())
        hd_packet_span(start, race_frame.cursor, edge, 0, 0);
}

void hd_background_tiles(const uint8 *start, const uint8 *end)
{
    hd_packet_span(start, end, 0, 1, 0);
}

void hd_replaced_packets(const uint8 *start)
{
    if (hd_course_active())
        hd_packet_span(start, race_frame.cursor, 0, 0, 1);
}

void hd_needle(const uint8 *packet, uint32 slot, sint32 x, sint32 y, float rpm, float maximum)
{
    if (!hd.recording)
        return;
    uint32 index = hd.needle_count++;
    if (index >= 2)
        game_failure("HD instrument count", index);
    float angle = (1399.f + 2298.f * rpm / maximum) * (6.28318530718f / 4096.f);
    hd.needles[index].previous = index < hd.last_needles && hd.needles[index].slot == slot ? hd.needles[index].angle : angle;
    hd.needles[index].angle = angle;
    hd.needles[index].slot = slot;
    hd.needles[index].packet = packet;
    hd.needles[index].x = x + 36;
    hd.needles[index].y = y + 36;
    for (uint32 j = 0; j < 4; ++j)
        memcpy(hd.needles[index].local + 2 * j, packet + 8 + 8 * j, 4);
}

static void hd_observe(void *context, const GpuDrawPrimitive *draw)
{
    static const uint8 order[] = {0, 1, 2, 2, 1, 3};
    static const uint8 blends[] = {VID_BLEND_ALPHA, VID_BLEND_ADD, VID_BLEND_SUBTRACT, VID_BLEND_ADD};
    if (!draw)
        return;
    sint32 edge = 0, filtered = 0;
    uint32 needle = 0, part = 0;
    if (hd.anchor_count || hd.needle_count)
    {
        uintptr source = (uintptr)gpu_draw_observer_source(&part);
        for (uint32 i = 0; i < hd.needle_count; ++i)
            if (source == (uintptr)hd.needles[i].packet && draw->count == 3 && part < 2)
                needle = i + 1;
        for (uint32 i = 0; i < hd.anchor_count; ++i)
        {
            if (source >= hd.anchors[i].start && source < hd.anchors[i].end)
            {
                if (hd.anchors[i].replaced)
                    return;
                edge = hd.anchors[i].edge;
                filtered = hd.anchors[i].filtered;
                break;
            }
        }
    }
    // the gpu splits each band into two triangles before observation
    if (!edge && !hd.backdrop && !(draw->flags & GPU_DRAW_TEXTURE))
    {
        uint32 sides = 0;
        for (uint32 i = 0; i < draw->count; ++i)
        {
            sint32 x = draw->vertex[i].x - hd.page.x;
            if (x == 0)
                sides |= 1;
            else if (x >= hd.page.w - 1 && x <= hd.page.w + 1)
                sides |= 2;
            else
                sides |= 4;
        }
        if (sides == 3)
            edge = 2;
    }
    uint32 count = draw->count == 3 ? 3 : 6;
    uint32 mode = draw->page >> 5 & 3;
    uint32 split = (draw->flags & GPU_DRAW_BLEND) && (draw->flags & GPU_DRAW_TEXTURE);
    for (uint32 pass = 0; pass <= split; ++pass)
    {
        uint32 semi = (draw->flags & GPU_DRAW_BLEND) && pass == split;
        VID_VERTEX16 *output = hd_reserve(count, semi ? blends[mode] : VID_BLEND_NONE, draw->mask & 3);
        for (uint32 i = 0; i < count; ++i)
        {
            uint32 j = order[i];
            const GpuDrawVertex *v = &draw->vertex[draw->count == 2 ? j & 1 : j];
            sint32 x = v->x, y = v->y;
            if (draw->count == 2)
            {
                sint32 dx = draw->vertex[1].x - draw->vertex[0].x;
                sint32 dy = draw->vertex[1].y - draw->vertex[0].y;
                if (abs(dx) >= abs(dy))
                {
                    x += (j & 1) == (dx >= 0);
                    y += j >> 1;
                }
                else
                {
                    y += (j & 1) == (dy >= 0);
                    x += j >> 1;
                }
            }
            output[i] = (VID_VERTEX16){
                .pos = {(sint16)x, (sint16)y, (sint16)edge},
                .uv = {(sint16)v->u, (sint16)v->v},
                .color = {(uint8)(v->rgb >> 16),
                        (uint8)(v->rgb >> 8),
                        (uint8)v->rgb,
                        (uint8)(semi && mode == 0   ? 128
                                  : semi && mode == 3 ? 64
                                                      : 255)},
                .tex = {draw->page, draw->clut, (uint16)(draw->flags | (filtered ? 64 : 0)), (uint16)(split ? pass + 1 : 0)},
                .rect = {(uint16)draw->texture_window, (uint16)(draw->texture_window >> 16)},
            };
            if (needle)
            {
                // retain the packet draw offset, replacing only the rounded rotation
                uint32 k = needle - 1;
                j += part;
                sint16 point[2];
                memcpy(point, hd.needles[k].packet + 8 + 8 * j, sizeof(point));
                output[i].pos[0] = (sint16)(x - point[0] + hd.needles[k].x);
                output[i].pos[1] = (sint16)(y - point[1] + hd.needles[k].y);
                output[i].pos[3] = (sint16)needle;
                memcpy(output[i].n, hd.needles[k].local + 2 * j, sizeof(point));
            }
            if (filtered)
            {
                output[i].rect[0] = draw->vertex[3].u;
                output[i].rect[1] = draw->vertex[3].v;
            }
            for (uint32 k = 0; k < 4; ++k)
            {
                output[i].extra[k] = (float)draw->clip[k];
            }
        }
    }
}

static void hd_layer(void *context, const uint32 *tag)
{
    if (tag == track.rear.tag && track.has_rear)
    {
        hd_range(HD_REAR, 0);
        track.rear.tag = NULL;
    }
    for (uint32 i = 0; i < preview.count; ++i)
    {
        for (uint32 mirror = 0; mirror < 2; ++mirror)
        {
            if (tag == preview.items[i].tag[mirror])
            {
                hd_range(mirror ? HD_PREVIEW_FLOOR : HD_PREVIEW_BODY, i);
                preview.items[i].tag[mirror] = NULL;
            }
        }
    }
    if (track.count && tag == (const uint32 *)render_layers.race_viewport.current + 1)
        hd.backdrop = 1;
    for (uint32 i = 0; i < track.count; ++i)
    {
        if (tag == track.views[i].tag)
        {
            hd.backdrop = 0;
            hd_range(HD_COURSE, i);
            track.views[i].tag = NULL;
            break;
        }
    }
}

void hd_begin_step(sint32 active)
{
    for (uint32 i = active ? track.count : 0; i < 2; ++i)
    {
        track.views[i].camera.width = 0;
    }
    track.had_rear = active && track.has_rear;
    track.has_rear = 0;
    track.rear.tag = NULL;
    preview.previous = active ? preview.count : 0;
    preview.count = 0;
    track.count = 0;
    hd.active = hd.recording = active;
    gpu_set_raster(!active);
    hd.last_needles = active ? hd.needle_count : 0;
    hd.needle_count = 0;
    hd.anchor_count = 0;
    hd.used = hd.count = 0;
    hd.backdrop = 0;
    hd.dirty = 1;
    if (active)
    {
        gpu_set_draw_observer(hd_observe, NULL);
        gpu_set_linked_tag_observer(hd_layer, NULL);
        gpu_observe_vram_fills(1);
    }
}

void hd_end_step(const FRAME_BUFFERS *buffers)
{
    hd.recording = 0;
    if (hd.active)
    {
        gpu_set_linked_tag_observer(NULL, NULL);
        gpu_observe_vram_fills(0);
        gpu_set_draw_observer(NULL, NULL);
        hd.page = buffers->canvases[buffers->draw].clip;
        if (buffers->screens[buffers->display].isrgb24)
        {
            // title artwork and selection patches are packed RGB24 uploads
            const PSX_RECT *r = &buffers->screens[buffers->display].disp;
            hd.used = hd.count = 0;
            hd.page = *r;
            GpuDrawPrimitive title = {
                .count = 4,
                .flags = 32,
                .clip = {r->x, r->y, r->x + r->w, r->y + r->h},
            };
            for (uint32 i = 0; i < 4; ++i)
            {
                sint32 x = (i & 1) * r->w, y = r->y + (i >> 1) * r->h;
                title.vertex[i] = (GpuDrawVertex){r->x + x, y, x, y, 0};
            }
            hd_observe(NULL, &title);
        }
    }
}

void hd_present(float phase)
{
    if (!hd.active)
    {
        gpu_present();
        return;
    }
    sint32 width, height;
    vid_resize(&width, &height);
    if (width <= 0 || height <= 0 || hd.page.w <= 0 || hd.page.h <= 0)
        return;
    hd_resources();
    if (hd.dirty && hd.used)
    {
        vid_mesh_commit_range(hd.mesh, 0, hd.used);
        hd.dirty = 0;
    }
    if (track.count && track.views[0].paused)
        phase = 1.f;
    hd_shadows(phase);
    hd_environments(phase);
    if (!vid_begin(0, 0, 0))
        return;
    if (!vid_target_select(hd.target))
    {
        vid_cancel();
        game_failure("HD target", 0);
    }
    VID_RECT viewport = vid_best_fit(width, height);
    VID_RECT ui = {0, viewport.y, width, viewport.h};
    vid_viewport(ui);
    float layout[8] = {hd.page.x + hd.page.w * 0.5f, hd.page.y + hd.page.h * 0.5f, 2.0f * viewport.w / (hd.page.w * width), -2.0f / hd.page.h, 1.f - (float)viewport.w / width};
    for (uint32 j = 0; j < hd.needle_count; ++j)
        layout[5 + j] = hd.needles[j].previous + phase * (hd.needles[j].angle - hd.needles[j].previous);
    for (uint32 i = 0; i < hd.count; ++i)
    {
        HD_RANGE *range = hd.ranges + i;
        if (range->pass == HD_PREVIEW_BODY || range->pass == HD_PREVIEW_FLOOR)
        {
            hd_preview_draw(range->index, range->pass == HD_PREVIEW_FLOOR, viewport, phase);
            continue;
        }
        if (range->pass == HD_REAR)
        {
            hd_rear_draw(viewport, phase);
            continue;
        }
        if (range->pass == HD_COURSE)
        {
            hd_course_draw(&track.views[range->index], (VID_RECT){0, 0, width, height}, phase);
            continue;
        }
        layout[2] = 2.f / hd.page.w * (range->backdrop ? 1.f : (float)viewport.w / width);
        vid_viewport(range->backdrop ? (VID_RECT){0, 0, width, height} : ui);
        vid_uniforms(layout, 2);
        vid_pass(hd_material(range->blend, range->mask));
        if (!vid_submit(hd.mesh, NULL, range->first, range->count))
        {
            vid_cancel();
            game_failure("HD submit", i);
        }
    }
    if (!vid_end())
        game_failure("HD present", 0);
}
