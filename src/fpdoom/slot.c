#include "common.h"
#include <string.h>
#define FIRST 0x360000u
#define SPAN 0x30000u
#define LIMIT 0x2c000u
#define MAGIC 0x33534644u
typedef struct { unsigned tag,seq,len,crc; } Slot;
#ifdef SIM
#define BASE 0
extern int program(unsigned off,const void *src,unsigned size);
extern int erase(unsigned off,unsigned size);
#else
#include "syscode.h"
#include "sfc.h"
#define BASE ((unsigned)&sys_data & 0xf0000000u)
static void *fail_env[5];
static void fail(void){__builtin_longjmp(fail_env,1);}
static void wait_done(void){
 unsigned start=sys_timer_ms();
 while(!(SFC_BASE->status&1))if(sys_timer_ms()-start>500)fail();
}
#include "nor_ops.inc"
static int program(unsigned off,const void *src,unsigned n){
 if(off<FIRST||off>=FIRST+2*SPAN||n>FIRST+2*SPAN-off)return 0;
 sfc_write(0,off,src,n);sfc_spiread(0);return 1;
}
static int erase(unsigned off,unsigned n){
 if((off!=FIRST&&off!=FIRST+SPAN)||n>SPAN)return 0;
 sfc_init();
 for(unsigned i=0;i<n;i+=4096){sfc_erase(0,off+i,0x20,3);sfc_spiread(0);}
 return 1;
}
#endif
static unsigned crc(const unsigned char *p,unsigned n,unsigned seq){
 unsigned c=~seq;
 while(n--){c^=*p++;for(unsigned j=0;j<8;j++)c=(c>>1)^((0u-(c&1))&0xedb88320u);}
 return ~c;
}
static int valid(const Slot *h){
 if(h->tag!=MAGIC||h->len<52||h->len>LIMIT)return 0;
 const unsigned char *p=(const unsigned char*)(h+1);
 return p[h->len-1]==0x1d&&p[40]<=4&&p[41]==1&&p[42]>=1&&p[42]<=9&&crc(p,h->len,h->seq)==h->crc;
}
static const Slot *latest(void){
 const Slot *a=(const Slot*)(BASE+FIRST),*b=(const Slot*)(BASE+FIRST+SPAN);
 if(!valid(a))return valid(b)?b:0;
 return valid(b)&&(int)(b->seq-a->seq)>0?b:a;
}
unsigned slot_read(void *dst){
 const Slot *s=latest();
 if(!s)return 0;
 if(dst)memcpy(dst,s+1,s->len);
 return s->len;
}
static int commit(const unsigned char *src,unsigned n){
 if(n<52||n>LIMIT||src[n-1]!=0x1d||src[40]>4||src[41]!=1||!src[42]||src[42]>9)return 0;
 const Slot *prev=latest();
 unsigned off=(unsigned)prev==BASE+FIRST?FIRST+SPAN:FIRST;
 const Slot *next=(const Slot*)(BASE+off);
 Slot h={MAGIC,prev?prev->seq+1:1,n,0};
 h.crc=crc(src,n,h.seq);
 if(!erase(off,n+sizeof h)||!program(off+sizeof h,src,n))return 0;
 if(memcmp(next+1,src,n))return 0;
 return program(off,&h,sizeof h)&&valid(next);
}
int slot_write(const unsigned char *src,unsigned n){
#ifdef SIM
 return commit(src,n);
#else
 if(sys_data.chip_id!=0x6530c000||sys_data.lcd_id!=0x7565)return 0;
 extern void (*volatile f317_audio_irq)(void);
 set_cpsr_c(0xdf);
 int ok=0;
 if(!__builtin_setjmp(fail_env))ok=commit(src,n);
 else {sfc_spiread(0);ok=0;}
 if(f317_audio_irq)set_cpsr_c(0x5f);
 return ok;
#endif
}
