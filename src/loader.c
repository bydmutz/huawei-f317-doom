#include "common.h"
#define MEM_REMAP (MEM4(0x205000e0) & 1)
#define SMC_INIT_BUF 0x40009c00
#include "init_sc6530.h"
void entry_main(uint32_t load_addr){
    unsigned base=load_addr&0xf0000000;
    if((base!=0 && base!=0x30000000)||MEM4(0x205003fc)!=0x6530c000)for(;;);
    MEM4(0x8b0000a0)=0x80040; /* match keypad clock setup in sdboot */
    sc6530_init_freq();
    extern unsigned _start[];
    unsigned off=(unsigned)sc6530_init_smc_asm-(unsigned)_start;
    unsigned len=(unsigned)sc6530_init_smc_asm_end-(unsigned)sc6530_init_smc_asm;
    for(unsigned i=0;i<len;i+=4)MEM4(SMC_INIT_BUF+i)=MEM4(load_addr+off+i);
    ((void(*)(void))SMC_INIT_BUF)();
    sc6530_init_adi();
    unsigned ram=base+0x04000000;
    volatile unsigned *dst=(volatile unsigned*)ram;
    const volatile unsigned *src=(const volatile unsigned*)(base+0x311000);
    for(unsigned i=0;i<CORE_WORDS;i++)dst[i]=src[i];
    __asm__ volatile("mov r0,#0\n mcr p15,0,r0,c7,c5,0":::"r0","memory");
    ((void(*)(void))ram)();
    for(;;);
}


