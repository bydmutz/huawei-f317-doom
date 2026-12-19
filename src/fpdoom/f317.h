/* F317 128x64, software serial on GPIO 54,55,56,58. */
#define F317_PORT MEM4(0x8a000180)
static void f317_prepare(void) {
	const unsigned mask=0x5c0;
	APB_PWR_ON(0x800080);
	sys_wait_ms(2);
	MEM4(0x8a000184) |= mask;
	F317_PORT = (F317_PORT & ~mask) | 0x180;
	MEM4(0x8a000188) |= mask;
	sys_wait_ms(20);
}
static void f317_send(unsigned data, unsigned value) {
	unsigned port=(F317_PORT & ~0x5c0u) | (data ? 0x400 : 0);
	F317_PORT=port | 0x180;
	F317_PORT=port | 0x80;
	for(unsigned m=128;m;m>>=1) {
		unsigned v=port | ((value&m)?64:0);
		F317_PORT=v;
		F317_PORT=v | 128;
	}
	F317_PORT=port | 0x180;
}
static void f317_init(void) {
	static const unsigned char seq[]={0xa2,0xa0,0xc8,0x2f,0x26,0x81,0x11,0xf8,0,0xa4,0xa6,0x40};
	f317_send(0,0xac); f317_send(0,0); f317_send(0,0xae); f317_send(0,0xe2);
	sys_wait_ms(10);
	for(unsigned i=0;i<sizeof(seq);i++) {
		f317_send(0,seq[i]);
		if(i==3) sys_wait_ms(50);
	}
	for(unsigned y=0;y<8;y++){
		f317_send(0,0xb0+y); f317_send(0,0x10); f317_send(0,4);
		for(unsigned x=0;x<128;x++) f317_send(1,(y==0||y==7||x==0||x==127)?255:((x>>3^y)&1?0xaa:0x55));
	}
	f317_send(0,0xaf);
	sys_wait_ms(200);
}
static int bias, invert;
int f317_text;

void f317_adjust(int key) {

	if(key=='*' && bias>-28) bias-=4;
	if(key=='#' && bias<40) bias+=4;
	if(key=='0') invert^=255;
}
static void f317_refresh(uint8_t *s) {
	static const int8_t dither[16]={-15,1,-11,5,9,-7,13,-3,-9,7,-13,3,15,-1,11,-5};
	int threshold=23+bias, spread=12; int levels[16];
	for(unsigned j=0;j<16;j++) {
		int v=threshold+(dither[j]*spread>>4);
		levels[j]=v<1?1:v;
	}
	for(unsigned y=0;y<8;y++){
		f317_send(0,0xb0+y); f317_send(0,0x10); f317_send(0,4);
		for(unsigned x=0;x<128;x++) {
			unsigned col=0;
			for(unsigned b=0;b<8;b++) {
				unsigned r=y*8+b;
				uint8_t *p=s+r*128+x;
				int v=*p;
				if(!f317_text && x && x<127 && r && r<63) {
					int edge=4*v-p[-1]-p[1]-p[-128]-p[128];
					v+=edge/4;
				}
				if(v<(f317_text?64:levels[(b&3)*4+(x&3)])) col|=1u<<b;
			}
			f317_send(1,col^invert);
		}
	}
}
#undef F317_PORT
