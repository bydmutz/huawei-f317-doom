/* Separate surface map at LCD resolution. Keep original rendering for mode 8. */

static unsigned char surface[56][128], colmap[321], rowmap[241];
static int f317_ready, oldw, oldh;
void f317_begin_view(void) {
    f317_ready=0;
    if(2!=2 || viewwidth<1 || viewwidth>320 || viewheight<1 || viewheight>240) return;
    if(oldw!=viewwidth || oldh!=viewheight) {
        oldw=viewwidth; oldh=viewheight;
        for(int i=0;i<=oldw;i++) colmap[i]=(128*i+oldw/2)/oldw;
        for(int i=0;i<=oldh;i++) rowmap[i]=(56*i+oldh/2)/oldh;
    }
    memset(surface,0,sizeof surface);
    f317_ready=1;
}
void f317_column(int x,int top,int bottom,int tag) {
    if(!f317_ready || (unsigned)x>=(unsigned)oldw || bottom<top || bottom<0 || top>=oldh) return;
    int x0=colmap[x], x1=colmap[x+1];
    if(x0==x1) return;
    int y0=rowmap[top<0?0:top], y1=rowmap[bottom>=oldh?oldh:bottom+1];
    if(y1==y0 && tag>=11 && y0<56) y1++;
    for(int y=y0;y<y1;y++) for(int j=x0;j<x1;j++) surface[y][j]=tag;
}
static void f317_number(unsigned char *dst,int n) {
    static const unsigned char digits[10][3]={
        {31,17,31},{18,31,16},{29,21,23},{21,21,31},{7,4,31},
        {23,21,29},{31,21,29},{1,1,31},{31,21,31},{23,21,31}};
    if(n<0)n=0;
    for(int k=2;k>=0;k--,n/=10) {
        if(k!=2&&!n)break;
        for(int x=0;x<3;x++)for(int y=0;y<5;y++)
            if(digits[n%10][x]&(1<<y))dst[y*128+k*5+x]=127;
    }
}
static void f317_draw(unsigned char *out) {
    for(int y=0;y<56;y++) for(int x=0;x<128;x++){
        int t=surface[y][x], l=x?surface[y][x-1]:t, u=y?surface[y-1][x]:t;
        int r=x<127?surface[y][x+1]:t, d=y<55?surface[y+1][x]:t;
        int edge=t!=l||t!=u||t!=r||t!=d;
        int black=0;
        if(t==11||t==13) black=1;
        else if(l==11||r==11||u==11||d==11||l==13||r==13||u==13||d==13) black=0;
        else if(t==12) black=edge||((x+y)%5==0);
        else if(t==14) black=edge||((x&1)==0);
        else if(t==15) black=edge;
        else if(t==10) black=edge||((x+y)&7)<2;
        else if(t) black=(t!=l||t!=u||!r||!d) ||
            ((t%3==1) && !(x&7) && !(y&3));
        out[y*128+x]=black?0:127;
    }
    for(int k=-3;k<=3;k++)if(k<-1||k>1){
        out[28*128+64+k]^=127;out[(28+k)*128+64]^=127;
    }
    memset(out+56*128,0,8*128);
    player_t *p=&players[consoleplayer];
    int ammo=weaponinfo[p->readyweapon].ammo;
    unsigned char *bar=out+58*128;
    for(int i=0;i<5;i++){bar[4+i+256]=127;bar[6+i*128]=127;}
    f317_number(bar+11,p->health);
    for(int i=0;i<3;i++)for(int y=0;y<5;y++)bar[99+i*3+128*y]=127;
    if((unsigned)ammo<NUMAMMO)f317_number(bar+110,p->ammo[ammo]);
}
