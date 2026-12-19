/* SC6530C playback, derived from B310E-OS audio and pcm register notes.
 * Copyright (c) 2026 B310E-OS contributors. GPL-2.0-or-later.
 * No headset GPIO, recording or DSP. 8 kHz signed mono to both DACs. */
#include "../fpdoom/syscode.h"
#include <string.h>
#define REG(a) (*(volatile uint32_t *)(a))
#define VB(o) REG(0x82003000u+(o))
#define DP REG(0x8a00200cu)
#define CH(n,o) REG(0x20101000u+64u*(n)+(o))
#define MASK (1u<<20)
extern void (*volatile f317_audio_irq)(void);
static volatile int running,muted,volume=8;
static volatile unsigned blocks,fx_count,fault,done;
static int powered;
static int16_t pcm[160] __attribute__((aligned(32)));
static int8_t pool[84000];
static struct clip {const int8_t *p;unsigned len;} clips[NUMSFX];
static volatile struct clip voice[2];
static unsigned nextvoice;
void I_SetSfxVolume(int v){volume=v<0?0:v>15?15:v;}
static void codec(unsigned offset,unsigned mask,unsigned value){
    unsigned a=0x82001a00u+offset;
    adi_write(a,(adi_read(a)&~mask)|(value&mask));
}
static void audio_off(void){
    if(!powered)return;
    set_cpsr_c(0xdf);
    running=0;
    REG(0x8000000c)=MASK;
    DP|=0xc000; VB(0x18)=0;
    for(int ch=2;ch<=3;ch++){CH(ch,8)=0;CH(ch,12)=0x1f000000;}
    REG(0x20102038)=0;REG(0x2010203c)=0;
    f317_audio_irq=0;
    codec(0x44,0xa8,0);codec(0x84,0xfc,0);codec(0x7c,255,0);
    codec(0x74,0xc0,0);codec(0,5,0);REG(0x8a002000)&=~5u;
    codec(0xac,24,0);codec(0x40,0xfa,0);
    adi_write(0x82001164,adi_read(0x82001164)|0x1f0);
    adi_write(0x82001444,7);REG(0x8b0000a4)=1u<<28;
    powered=0;
}
void I_ShutdownSound(void){audio_off();}
static void arm_pcm(void){
    clean_invalidate_dcache_range(pcm,pcm+160);
    done=0;
    for(unsigned n=2;n<=3;n++){
        CH(n,8)=0;CH(n,12)=0x1f000012;
        CH(n,16)=(uint32_t)pcm;CH(n,20)=0x82003000u+(3-n)*4;
        CH(n,24)=0x50300140;CH(n,28)=320;CH(n,8)=0x3001;
    }
}
static void refill(void){
    for(unsigned n=2;n<=3;n++){
        unsigned s=CH(n,12);
        if(s&0x1000)fault=2;
        if(s&0x200){done|=1u<<n;CH(n,12)=0x1f000000;}
    }
    if(fault){REG(0x8000000c)=MASK;VB(0x18)=0;DP|=0xc000;return;}
    if(done!=12)return;
    unsigned k=blocks++;
    static const int8_t wave[16]={0,18,34,44,48,44,34,18,0,-18,-34,-44,-48,-44,-34,-18};
    for(unsigned i=0;i<160;i++){
        int v=0;
        if((k>=4&&k<12)||(k>=18&&k<26))v=wave[(k<12?i:2*i)&15];
        else if(k>=28)for(int j=0;j<2;j++)if(voice[j].len){
            v+=*voice[j].p++;voice[j].len--;
        }
        pcm[i]=muted?0:v*volume*2;
    }
    arm_pcm();
}
void f317_audio_status(void){
    if(fault&&powered)audio_off();
    FILE *f=fopen("audio.txt","wb");
    if(f){fprintf(f,"active=%d blocks=%u fx_count=%u error=%u muted=%d volume=%d\n",
                  running,blocks,fx_count,fault,muted,volume);fclose(f);}
}
void pocket_mute(int on){static int previous;if(on){previous=muted;muted=1;}else muted=previous;}
void f317_toggle_sound(void){muted=!muted;f317_audio_status();}
static void load_fx(void){
    static const unsigned ids[]={sfx_pistol,sfx_shotgn,sfx_itemup,sfx_swtchn,sfx_doropn,
        sfx_plpain,sfx_dorcls,sfx_swtchx,sfx_sgcock,sfx_wpnup,sfx_oof,sfx_punch,sfx_posit1,sfx_barexp};
    unsigned used=0;
    for(unsigned i=0;i<sizeof(ids)/sizeof(*ids);i++){
        unsigned id=ids[i];char name[10];
        snprintf(name,sizeof name,"DS%s",S_sfx[id].name);
        int n=W_CheckNumForName(name);
        if(n<0)continue;
        int len=W_LumpLength(n);
        if(len<10||len>65536)continue;
        unsigned char *p=malloc(len);if(!p)break;
        W_ReadLump(n,p);
        unsigned rate=p[2]+256u*p[3],size=p[4]+256u*p[5]+65536u*p[6]+16777216u*p[7];
        if(p[0]==3&&size<64000&&size<=(unsigned)len-8&&rate>=8000&&rate<=44100){
            unsigned start=used,step=(rate<<16)/8000u;
            for(unsigned pos=0;(pos>>16)<size&&used<sizeof pool;pos+=step)
                pool[used++]=(int)p[8+(pos>>16)]-128;
            clips[id].p=pool+start;clips[id].len=used-start;
        }
        free(p);
        if(used==sizeof pool)break;
    }
}
int I_StartSound(int id,int vol,int sep,int pitch,int priority){
    if(!running||fault||id<=0||id>=NUMSFX)return 0;
    if(id==sfx_chgun)id=sfx_pistol; if(id==sfx_posit2||id==sfx_posit3)id=sfx_posit1;
    if(!clips[id].len)return 0;
    set_cpsr_c(0xdf);
    unsigned i=nextvoice++&1;
    voice[i]=clips[id];fx_count++;
    set_cpsr_c(0x5f);
    return id;
}
void I_InitSound(void){
    if(sys_data.chip_id!=0x6530c000||sys_data.lcd_id!=0x7565)return;
    load_fx();
    fault=1;f317_audio_status();
    REG(0x20500060)=1;
    if((CH(2,8)&1)||(CH(3,8)&1)||REG(0x20102038)||REG(0x2010203c))return;
    REG(0x8000000c)=MASK;
    REG(0x8b0000a0)=1u<<28;adi_write(0x82001440,4);
    REG(0x8b000060)=0x240000;adi_write(0x82001450,1);
    sys_wait_ms(1);
    REG(0x8b000064)=0x240000;adi_write(0x82001454,1);
    REG(0x8b0001c4)|=0x764;DP|=0xc000;VB(0x18)=0;
    powered=1;
    codec(0x44,0xa8,0);codec(0x40,10,10);
    static const unsigned supplies[]={256,16,32,64,128};
    for(unsigned i=0;i<5;i++){
        adi_write(0x82001164,adi_read(0x82001164)&~supplies[i]);
        if(i<4)codec(0x40,128u>>i,128u>>i);
    }
    adi_write(0x82001a14,0);codec(0x48,192,64);codec(0x4c,63,40);
    sys_wait_ms(5);codec(0xac,24,24);
    adi_write(0x82001440,1);adi_write(0x82001440,2);
    REG(0x8a002010)=256;REG(0x8a002014)=8;REG(0x8a002000)|=5;
    codec(0,5,5);codec(0x74,192,192);codec(0x78,255,0);
    codec(0x80,192,0);codec(0x98,240,0);
    adi_write(0x82001290,adi_read(0x82001290)&~1u);
    codec(0x94,255,0);codec(0x7c,255,0x33);codec(0x84,252,16);
    codec(0x88,240,48);codec(0x8c,128,128);codec(0x9c,255,0x70);
    VB(0x10)=(VB(0x10)&~0xff00u)|0x9f00;
    VB(0x3c)&=~3u;VB(0x40)&=~3u;VB(0x48)&=~1024u;
    VB(0x78)&=~2048u;VB(0x7c)&=~2048u;
    for(int bank=0;bank<2;bank++){
        VB(0x18)=1024+512*bank;
        for(int i=0;i<160;i++){VB(0)=0;VB(4)=0;}
    }
    VB(0x18)=0;DP=(DP&~15u)|10;
    REG(0x20102038)=4;REG(0x2010203c)=3;
    fault=0;arm_pcm();VB(0x18)=0xe000;
    unsigned start=sys_timer_ms();
    while(blocks<3 && !fault && sys_timer_ms()-start<150)refill();
    if(blocks<3||fault){fault=3;audio_off();f317_audio_status();return;}
    codec(0x44,0xa8,0x88);
    DP=(DP&~0xc000u)|0x8000;
    f317_audio_irq=refill;running=1;
    REG(0x80000008)=MASK;set_cpsr_c(0x5f);
    sys_wait_ms(650);
    if(blocks<26||blocks>100){fault=4;audio_off();}
    f317_audio_status();
}


