/*
 * USA retail Mayhem camera data research.
 *
 * Read-only C reconstruction of the observed MIPS paths, NOT the output
 * of PSXRecomp. The original routines do not include the defensive
 * bounds checks below. No game binaries or preset data are embedded.
 *
 * cc -std=c11 -Wall -Wextra -Werror -O2 camera_retail_trace.c -o camera_retail_trace
 * ./camera_retail_trace SLUS_009.63 Mayhem.bin Nitro.bin
 *
 * Use the SHA-256 in prepare_recomp.py to verify the input before using
 * the fixed addresses. The CLI additionally validates known instructions,
 * exact RLE record boundaries and dump consistency.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>

enum {
    EXE_SIZE=974848, HDR=2048, RAM=0x200000,
    DATA=0x885c0, TABLE=0x891dc, COUNT=76, RECORD=156,
    CAMERA=0x99df0, VIEW_PTR=0x883c8, VIEW=0x88360, PROJECTION=0x99f80
};
static uint16_t u16(const uint8_t *p) {
    return (uint16_t)(p[0] | ((uint16_t)p[1]<<8));
}
static uint32_t u32(const uint8_t *p) {
    return (uint32_t)u16(p) | ((uint32_t)u16(p+2)<<16);
}
static int32_t s32(const uint8_t *p) {
    uint32_t v=u32(p);
    return v<=INT32_MAX ? (int32_t)v : -1-(int32_t)(UINT32_MAX-v);
}
static int32_t s16(const uint8_t *p) {
    uint16_t v=u16(p);
    return v<=INT16_MAX ? (int32_t)v : (int32_t)v-65536;
}
static int32_t sar9(int32_t v) {
    return v>=0 ? v/512 : (int32_t)(-((-(int64_t)v+511)/512));
}
static int32_t sar16(int32_t v) {
    return v>=0 ? v/65536 : (int32_t)(-((-(int64_t)v+65535)/65536));
}

/* 80016B00: tag bit 7 = literal bytes; cleared = zero run.
 * The low seven bits count output bytes. The original caller asks for
 * precisely 0x9C bytes, via 80016B8C (indexed 16-bit source offsets).
 */
static int decode(const uint8_t *src,size_t size,uint8_t out[RECORD],size_t *used) {
    size_t in=0,n=0;
    while(n<RECORD) {
        if(in>=size) return 0;
        unsigned tag=src[in++], count=tag&127;
        if(!count || count>RECORD-n) return 0;
        if(tag&128) {
            if(count>size-in) return 0;
            memcpy(out+n,src+in,count); in+=count;
        } else memset(out+n,0,count);
        n+=count;
    }
    *used=in;
    return 1;
}
static uint8_t *read_file(const char *path,size_t *size) {
    FILE *f=fopen(path,"rb");
    if(!f) return NULL;
    if(fseek(f,0,SEEK_END)!=0) { fclose(f); return NULL; }
    long n=ftell(f);
    if(n<0 || n>8*1024*1024 || fseek(f,0,SEEK_SET)!=0) { fclose(f); return NULL; }
    uint8_t *b=malloc((size_t)n);
    if(!b || fread(b,1,(size_t)n,f)!=(size_t)n) { free(b); fclose(f); return NULL; }
    fclose(f); *size=(size_t)n;
    return b;
}
static const uint8_t *exe_at(const uint8_t *exe,unsigned a) {
    return exe+HDR+a-0x10000;
}
/* 80071084: quarter-wave 16.16 sine table, 1024 coarse steps.
 * 80070960/800709E0 refine it using the lower six bits of a 16-bit turn.
 * These equivalents avoid implementation-defined signed right shifts.
 */
static int64_t sar64(int64_t x,unsigned n) {
    int64_t d=INT64_C(1)<<n;
    return x>=0 ? x/d : -((-x+d-1)/d);
}
static int32_t sine_coarse(const uint8_t *exe,int32_t a) {
    unsigned angle=(unsigned)a&1023, i=angle&255;
    if(angle&256) i=256-i;
    int32_t v=s32(exe_at(exe,0x97080+4*i));
    return angle&512 ? -v : v;
}
static int32_t trig16(const uint8_t *exe,int32_t angle,int cosine) {
    int32_t n=(int32_t)sar64(angle,6), r=(int32_t)((unsigned)angle&63);
    int32_t k=((3*r*65*32-r)*33*2)/512;
    int32_t v=sine_coarse(exe,n+(cosine?256:0));
    int32_t derivative=sine_coarse(exe,n+(cosine?0:256));
    if(cosine) derivative=-derivative;
    return v+(int32_t)sar64(sar64(derivative,2)*k,21);
}
static int32_t mul16(int32_t a,int32_t b) {
    return (int32_t)sar64((int64_t)a*b+32768,16);
}
/* 80018D94: generate an aim point at a nominal radius of 12800
 * renderer units, using yaw/pitch from the high half of angle channels.
 * The divide uses a fixed positive denominator, 100 in 16.16.
 */
static void calculate_aim(const uint8_t *exe,const uint8_t *state,int32_t aim[3]) {
    int32_t yaw=s16(state+0x4a), pitch=s16(state+0x62);
    const int32_t radius=100*65536;
    int32_t y=mul16(radius,trig16(exe,pitch,0));
    int32_t horizontal=mul16(radius,trig16(exe,pitch,1));
    int32_t scale=(int32_t)((int64_t)horizontal*65536/radius);
    int32_t x=mul16(mul16(radius,trig16(exe,yaw,0)),scale);
    int32_t z=mul16(mul16(radius,trig16(exe,yaw,1)),scale);
    const int32_t delta[3]={x,y,z};
    for(unsigned j=0;j<3;j++) {
        uint32_t sum=u32(state+j*24)+(uint32_t)delta[j];
        int64_t signed_sum=sum<=INT32_MAX ? (int64_t)sum : (int64_t)sum-INT64_C(4294967296);
        int64_t v=sar64(signed_sum,9);
        unsigned half=(unsigned)v&65535;
        aim[j]=half<32768 ? (int32_t)half : (int32_t)half-65536;
    }
}
static int extract(const uint8_t *exe,uint8_t out[COUNT][RECORD]) {
    const uint8_t *index=exe_at(exe,TABLE),*data=exe_at(exe,DATA);
    for(unsigned i=0;i<COUNT;i++) {
        unsigned lo=u16(index+2*i),hi=i+1<COUNT ? u16(index+2*i+2) : TABLE-DATA;
        if(lo>=hi || hi>TABLE-DATA) return 0;
        size_t used=0;
        if(!decode(data+lo,hi-lo,out[i],&used)) return 0;
        size_t tail=hi-lo-used;
        /* 75 exact boundaries, final record has one zero alignment byte. */
        if((i+1<COUNT && tail) || (i+1==COUNT && (tail!=1 || data[lo+used]!=0))) return 0;
    }
    return 1;
}
/* 80048B60 updates 16 held counters per controller. 80014D84
 * constructs each player's held mask via 8003B834(counter lookup).
 * Indices 0 / 1 = SELECT / START from default raw masks 1 / 8.
 * This captures the mapping, not proof that a hook consumes input safely.
 */
static void report_pad(const uint8_t *b) {
    int32_t slot=s16(b+0x9cc7c);
    uint32_t select_count=0;
    if(slot>=0 && slot<8) select_count=u32(b+0x9e580+64*(unsigned)slot);
    printf("  player-one pad slot=%" PRId32 " SELECT held-count=%" PRIu32
           " mapped word=0x%08" PRIx32 "\n",slot,select_count,u32(b+0x9ace0));
}
static int report_ram(const char *path,const uint8_t *exe,const uint8_t *presets) {
    size_t n; uint8_t *b=read_file(path,&n);
    if(!b || (n!=RAM && n!=4*RAM)) { free(b); return 0; }
    for(size_t j=RAM;j<n;j++) if(b[j]) { free(b); return 0; }
    if(memcmp(b+DATA,exe_at(exe,DATA),TABLE-DATA+COUNT*2) ||
       u32(b+VIEW_PTR)!=0x80088360) { free(b); return 0; }
    unsigned current=b[CAMERA+2], destination=b[CAMERA+3];
    if(current>=COUNT || destination>=COUNT) { free(b); return 0; }
    /* 8001B86C passes CAMERA+0xAC to 80018D94.
     * 80018E84..80018EB0 converts fixed-point position to renderer shorts.
     * 80018ED8..80018EE8 adds 300 to the signed high half of the
     * projection channel, then calls the GTE H setter.
     */
    int32_t p[3],aim[3]; int matches=1, descriptor_match=1;
    for(unsigned j=0;j<3;j++) {
        const uint8_t *channel=b+CAMERA+0xac+j*24;
        p[j]=s16(b+VIEW+0x24+2*j);
        aim[j]=s16(b+VIEW+0x2c+2*j);
        if(sar9(s32(channel))!=p[j]) matches=0;
        const uint8_t *descriptor=presets+current*RECORD+j*24;
        if(descriptor[4]!=0 || s32(descriptor)!=s32(channel)) descriptor_match=0;
    }
    int32_t expected_aim[3];
    calculate_aim(exe,b+CAMERA+0xac,expected_aim);
    for(unsigned j=0;j<3;j++) if(aim[j]!=expected_aim[j]) matches=0;
    printf("  yaw=%" PRId32 " pitch=%" PRId32 " (signed 16-bit turn units); reconstructed AIM %" PRId32 " %" PRId32 " %" PRId32 "\n",
           s16(b+CAMERA+0xac+0x4a),s16(b+CAMERA+0xac+0x62),expected_aim[0],expected_aim[1],expected_aim[2]);
    int32_t h=s32(b+PROJECTION);
    if(sar16(s32(b+CAMERA+0xac+0x78))+300!=h) matches=0;
    printf("%s: current=%u destination=%u mode=%" PRId32 " transition_remaining=%" PRId32 " transition_total=%" PRId32 "\n",
           path,current,destination,s32(b+CAMERA+0x15c),s32(b+CAMERA+0x1b0),s32(b+CAMERA+0x1b4));
    printf("  CAM %" PRId32 " %" PRId32 " %" PRId32 " AIM %" PRId32 " %" PRId32 " %" PRId32 " H%" PRId32 "\n",p[0],p[1],p[2],aim[0],aim[1],aim[2],h);
    printf("  position/aim/projection conversion: %s; all 3 raw position channels equal static descriptor %u: %s\n",
           matches?"PASS":"FAIL",current,descriptor_match?"YES":"NO");
    report_pad(b);
    free(b); return matches;
}
static int self_test(void) {
    uint8_t sample[]={0x82,0xaa,0xbb,0x7f,27}, out[RECORD];
    size_t used=0;
    if(!decode(sample,sizeof(sample),out,&used) || used!=sizeof(sample) || out[0]!=0xaa || out[1]!=0xbb) return 0;
    for(unsigned i=2;i<RECORD;i++) if(out[i]) return 0;
    if(decode(sample,sizeof(sample)-1,out,&used) || sar9(-1842239)!=-3599 || sar16(-1)!=-1) return 0;
    return 1;
}
int main(int argc,char **argv) {
    if(!self_test()) { fputs("self-test failed\n",stderr); return 1; }
    if(argc<2) { puts("decoder/fixed-point self-test passed; supply original USA EXE and optional RAM dumps"); return 0; }
    size_t n; uint8_t *exe=read_file(argv[1],&n);
    if(!exe || n!=EXE_SIZE || memcmp(exe,"PS-X EXE",8) ||
       u32(exe_at(exe,0x16b00))!=0x18c00020 ||
       u32(exe_at(exe,0x16bb0))!=0x2406009c ||
       u32(exe_at(exe,0x18e8c))!=0x00021243 ||
       u32(exe_at(exe,0x8e338))!=1 ||
       u32(exe_at(exe,0x8e33c))!=8) {
        fputs("unexpected executable identity/layout\n",stderr); free(exe); return 1;
    }
    uint8_t presets[COUNT][RECORD];
    if(trig16(exe,0,0)!=0 || trig16(exe,0,1)!=65536 || trig16(exe,16384,0)!=65536 || trig16(exe,-16384,0)!=-65536 || trig16(exe,32768,1)!=-65536 || !extract(exe,presets)) { fputs("invalid descriptor boundaries\n",stderr); free(exe); return 1; }
    printf("%d records x %d decoded bytes; contiguous source boundaries validated.\n",COUNT,RECORD);
    for(int i=2;i<argc;i++) if(!report_ram(argv[i],exe,&presets[0][0])) { free(exe); return 1; }
    free(exe); return 0;
}
