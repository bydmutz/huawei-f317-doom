#include "syscode.h"
struct sys_data sys_data={.chip_id=0x6530c000,.lcd_id=0x7565};
void (*volatile f317_audio_irq)(void);
static unsigned ticks;
uint32_t sys_timer_ms(void){return ticks++;}
void sys_wait_us(uint32_t a){}
void set_cpsr_c(uint32_t a){}
void *memcpy(void *d,const void *s,unsigned n){for(unsigned i=0;i<n;i++)((char*)d)[i]=((char*)s)[i];return d;}
int memcmp(const void *d,const void *s,unsigned n){for(unsigned i=0;i<n;i++)if(((char*)d)[i]!=((char*)s)[i])return 1;return 0;}
