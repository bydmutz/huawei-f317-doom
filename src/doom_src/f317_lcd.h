/* Native 128 x 64 intermission. No framebuffer scaling or original artwork. */
typedef unsigned char Pixel;
static void lcd_rect(Pixel *d,int x,int y,int w,int h,int color){
    for(int j=0;j<h;j++)memset(d+128*(y+j)+x,color,w);
}
static void lcd_text(Pixel *d,int x,int y,const char *s,int ink){
    while(*s && x<=123){
        unsigned c=(unsigned char)*s++;
        if(c>='a'&&c<='z')c-=32;
        static const Pixel pct[]={99,19,8,100,99},colon[]={0,54,54,0,0},
          dash[]={8,8,8,8,8},dot[]={0,96,96,0,0},comma[]={0,64,32,0,0},
          bang[]={0,0,95,0,0},quote[]={0,0,3,0,0},question[]={2,1,81,9,6};
        const Pixel *g=c>='A'&&c<='Z'?font[c-'A']:c>='0'&&c<='9'?digits[c-'0']:
          c=='%'?pct:c==':'?colon:c=='-'?dash:c=='.'?dot:c==','?comma:
          c=='!'?bang:c==39?quote:c=='?'?question:NULL;
        if(g&&x>=0)for(int k=0;k<5;k++)for(int b=0;b<7;b++)
            if(g[k]&(1<<b))d[(y+b)*128+x+k]=ink;
        x+=6;
    }
}
static void lcd_center(Pixel *d,int y,const char *s,int ink){
    int n=strlen(s);
    lcd_text(d,n>21?1:64-n*3,y,s,ink);
}
static void lcd_head(Pixel *d,const char *s){
    memset(d,127,8192);
    lcd_rect(d,0,0,128,11,0);lcd_center(d,2,s,127);
}
static void lcd_foot(Pixel *d,const char *s){
    lcd_rect(d,0,53,128,1,0);lcd_center(d,56,s,0);
}
static char *lcd_num(char *p,unsigned v,int width){
    char a[11];int n=0;
    do{a[n++]='0'+v%10;v/=10;}while(v);
    while(n<width)a[n++]='0';
    while(n)*p++=a[--n];
    *p=0;return p;
}
static void lcd_stats(Pixel *d,int map,int kills,int items,int secret,int seconds,int ready){
    char title[]="E1M1 COMPLETADO",txt[24]="TIEMPO ";
    title[3]='0'+map;lcd_head(d,title);
    int values[]={kills,items,secret};
    const char *labels[]={"ENEMIGOS","OBJETOS","SECRETOS"};
    for(int i=0;i<3;i++){
        int y=13+i*10,v=values[i];
        lcd_text(d,2,y,labels[i],0);
        lcd_rect(d,56,y,39,7,0);lcd_rect(d,57,y+1,37,5,127);
        if(v>=0){
            char pct[6];char *e=lcd_num(pct,v>999?999:v,1);*e++='%';*e=0;
            lcd_text(d,126-6*strlen(pct),y,pct,0);
            lcd_rect(d,58,y+2,((v>100?100:v)*35+50)/100,3,0);
        }else lcd_text(d,108,y,"--",0);
    }
    if(seconds<0)lcd_center(d,44,"TIEMPO --:--",0);
    else{
        char *p=lcd_num(txt+7,seconds/60,2);*p++=':';lcd_num(p,seconds%60,2);
        lcd_center(d,44,txt,0);
    }
    lcd_foot(d,ready?"OK CONTINUAR":"OK VER RESULTADOS");
}
static void lcd_next(Pixel *d,int map){
    static const char *names[]={"HANGAR","PLANTA NUCLEAR","REFINERIA","CONTROL CENTRAL",
        "LABORATORIO","CENTRO DE PROCESO","ESTACION CENTRAL","ANOMALIA DE FOBOS","BASE MILITAR"};
    char id[]="E1M1";id[3]='0'+map;
    lcd_head(d,"SIGUIENTE NIVEL");
    lcd_center(d,14,id,0);lcd_center(d,25,(map>=1&&map<=9)?names[map-1]:"EPISODIO UNO",0);
    for(int i=1;i<=9;i++){
        int x=6+(i-1)*13;
        char s[]="1";s[0]='0'+i;
        if(i==map)lcd_rect(d,x,36,11,13,0);
        lcd_text(d,x+3,39,s,i==map?127:0);
    }
    lcd_foot(d,"OK CONTINUAR");
}
static void lcd_story(Pixel *d,const char *src,int elapsed){
    lcd_head(d,"FIN DEL EPISODIO");
    if(!src||!*src){lcd_center(d,28,"EPISODIO COMPLETADO",0);}
    else{
        int page=0,row=0,pos=0;
        while(src[pos]){
            while(src[pos] && (unsigned char)src[pos]<=32)pos++;
            if(!src[pos])break;
            int n=0,space=0;
            while(src[pos+n]&&n<21&&src[pos+n]!='\n'){
                if(src[pos+n]==' ')space=n;
                n++;
            }
            if(n==21&&src[pos+n]&&src[pos+n]!=' '&&src[pos+n]!='\n'&&space)n=space;
            if(row==4){if(pos>elapsed)break;row=0;page=pos;lcd_rect(d,0,11,128,42,127);}
            char line[22];memcpy(line,src+pos,n);line[n]=0;
            lcd_text(d,1,13+10*row,line,0);row++;pos+=n;
        }
        (void)page;
    }
    lcd_foot(d,"DER MENU");
}
