/* SPDX-License-Identifier: GPL-2.0-or-later */
/* ADC sequencing informed by B310E OS (Flee-Time), see NOTICE.md. */
/* F317 ST7565R icon page. Physical columns, including offset 4. */
static void battery_icon(unsigned count){
    static const unsigned char order[]={127,130,131,129,128};
    f317_send(0,0xb8);f317_send(0,0x10);f317_send(0,0);
    for(unsigned x=0;x<132;x++){
        unsigned val=0;
        for(unsigned i=0;i<5;i++) if(x==order[i] && i<count) val=1;
        f317_send(1,val);
    }
}
#define ADC_BASE 0x82001680u
static void battery_init(void){
    adi_write(0x82001040,1);
    adi_write(0x82001040,2);
    adi_write(0x820010e0,0x20);
    adi_write(0x820010e0,0x10);
    adi_write(0x820010e4,0x10);
    adi_write(0x820010a0,8);
    sys_wait_ms(1);
    adi_write(0x820010b0,8);
    adi_write_or(ADC_BASE,1);
    adi_write(ADC_BASE+0x48,0xe0);
    for(unsigned i=0;i<4;i++){
        unsigned a=ADC_BASE+0x28+4*i;
        adi_write(a,(adi_read(a)&~15u)|0x40|((i&1)*2+(i>>1)));
    }
    eic_enable();
}
static unsigned sample_battery(void){
    unsigned raw=9999;
    adi_write_or(ADC_BASE,1);
    adi_write_or(ADC_BASE+0x54,1);
    adi_write(ADC_BASE+4,adi_read(ADC_BASE+4)&~15u);
    adi_write_or(ADC_BASE+4,5);
    adi_write_or(ADC_BASE+4,16);
    adi_write_or(ADC_BASE+4,32);
    adi_write_or(ADC_BASE,2);
    for(unsigned n=0;n<30000;n++){
        if(adi_read(ADC_BASE+0x5c)&1){raw=adi_read(ADC_BASE+0x4c)&1023;break;}
    }
    adi_write_or(ADC_BASE+0x54,1023);
    adi_write(ADC_BASE,adi_read(ADC_BASE)&~3u);
    return raw;
}
/* Preliminary voltage bands, not a charge percentage. */
static int estimate_bars(unsigned raw,int last){
    static const unsigned threshold[]={3300,3500,3650,3840};
    if(raw<550||raw>1000)return -1;
    unsigned mv=(raw*439+50)/100;
    if(last<0){
        last=0;
        while(last<4 && mv>=threshold[last])++last;
    }else{
        while(last<4 && mv>=threshold[last]+35)++last;
        while(last>0 && mv+35<threshold[last-1])--last;
    }
    return last;
}
static __attribute__((noinline)) void battery_tick(void){
    static unsigned next,filtered,retried;
    static int bars=-1,shown=-1,usb=-1;
    unsigned now=sys_timer_ms();
    if(usb>=0 && (int)(now-next)<0)return;
    next=now+1000;
    int power=!!(eic_read()&4);
    if(usb!=power){
        usb=power;filtered=0;bars=-1;
        battery_icon(0);shown=0;
        return;
    }
    if(power)return;
    unsigned raw=sample_battery();
    if(raw==9999 && !retried){ retried=1; battery_init(); raw=sample_battery(); }
    if((eic_read()&4)||estimate_bars(raw,-1)<0){bars=-1;filtered=0;}
    else{
        filtered=filtered?(3*filtered+raw+2)/4:raw;
        bars=estimate_bars(filtered,bars);
    }
    if(shown!=bars+1){shown=bars+1;battery_icon(shown);}
}
