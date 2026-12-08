// Vie de Chat - Game Boy Color
#include <gb/gb.h>
#include <gb/cgb.h>
#include <stdint.h>
#include <string.h>
#include <rand.h>
#include "gfx.h"

#define CH(c) (96+(c))
#define SRAM ((uint8_t*)0xA000)
#define FULL 25600u
#define DAY_FRAMES 3600u

enum {M_TITLE,M_PLAY,M_PAUSE,M_QUIZ,M_BILAN};
enum {A_NONE,A_EAT,A_DRINK,A_NAP,A_LITTER,A_CUDDLE,A_FILL,A_CLEAN,A_WIPE,A_OUCH};
enum {N_FAIM,N_SOIF,N_CALIN,N_LIT,N_DODO};
enum {SP_NONE,SP_CROQ,SP_EAU,SP_LIT,SP_SIESTE,SP_CALIN,SP_FCROQ,SP_FEAU,SP_CLEAN,SP_WIPE};
enum {PD_FCROQ,PD_FEAU,PD_CLEAN,PD_NEXT};
enum {FX_HEART,FX_Z,FX_SPARK,FX_SLASH};

typedef struct { uint16_t x,y; int8_t dir; uint8_t moving,act,hop,k; uint16_t t,dur; uint8_t tx,ty; } Chr;
typedef struct { uint8_t tx,ty; uint16_t t; } Pud;
typedef struct { uint8_t type,x,y,life; } Fx;

static Chr cat,girl;
static Pud pud[3];
static Fx fx[6];
static uint16_t needs[5];
static uint8_t stock[2],stock_lit;
static uint8_t gmode,who,day,joy,pressed,frame;
static uint16_t day_frames,score,best,cud;
static uint8_t score_f,sky_i;
static uint8_t meow_t,angry_t,call_t,chat_t;
static uint8_t g_scratch,g_why,g_amount,g_ok;
static uint8_t say_t,help_t,hint_cur;
static uint8_t st_repas,st_boire,st_calin,st_griffe,st_acc,st_ok,st_total;
static uint8_t bag[VETO_N],bag_n;
static uint8_t pw,oam,oam_prev;
static uint16_t qv[3];
static uint8_t nb[8],rowbuf[20],attbuf[20];
static uint8_t cbuf[576];
static struct { uint8_t kind,n,ans,sel,done,ok,h,m,pend,unit; uint16_t c[3]; const uint8_t *title,*text,*expl; } q;
static uint8_t bilan_stars;

// ------------------------------------------------------------ son
static const uint16_t *seq; static uint8_t seq_t;
static const uint16_t S_OK[]={1849,1899,1949,0}, S_NOPE[]={1424,1229,0}, S_MEOW[]={1796,1861,1914,1884,1830,1743,0},
  S_HOP[]={1736,1866,0}, S_DAY[]={1797,1849,1881,1881,0}, S_NAP[]={1849,1849,1797,1797,1714,1714,0}, S_CALL[]={1899,1937,0};
static void play(const uint16_t *s){ seq=s; seq_t=0; }
static void snd_update(void){
  uint16_t f;
  if(!seq) return;
  if(seq_t==0){
    f=*seq; if(!f){ seq=0; return; }
    seq++; NR10_REG=0; NR11_REG=0x80; NR12_REG=0xA2; NR13_REG=(uint8_t)f; NR14_REG=0x80|(uint8_t)(f>>8); seq_t=6;
  }
  seq_t--;
}
static void noise(uint8_t env,uint8_t poly){ NR41_REG=0; NR42_REG=env; NR43_REG=poly; NR44_REG=0x80; }

// ------------------------------------------------------------ texte
static uint8_t fmt_num(uint16_t v,uint8_t *b){
  uint8_t tmp[5],n=0,i;
  do { tmp[n++]=v%10; v/=10; } while(v);
  for(i=0;i<n;i++) b[i]=CH('0')+tmp[n-1-i];
  return n;
}
static void putt(uint8_t x,uint8_t y,uint8_t t){ if(pw) set_win_tile_xy(x,y,t); else set_bkg_tile_xy(x,y,t); }
static uint8_t print(uint8_t x,uint8_t y,const uint8_t *s){
  uint8_t x0=x,c,n,i;
  while((c=*s++)){
    if(c==1){ x=x0; y++; }
    else if(c<6){ n=fmt_num(qv[c-2],nb); for(i=0;i<n;i++) putt(x++,y,nb[i]); }
    else putt(x++,y,c);
  }
  return x;
}
static uint8_t slen(const uint8_t *s){ uint8_t n=0; while(*s && *s!=1){ n++; s++; } return n; }
static void print_c(uint8_t y,const uint8_t *s){ print((20-slen(s))>>1,y,s); }
static void print_num(uint8_t x,uint8_t y,uint16_t v,uint8_t w){
  uint8_t n=fmt_num(v,nb),i;
  for(i=0;i<w;i++) putt(x+i,y,(i<w-n)?T_SP:nb[i-(w-n)]);
}
static void clear_row(uint8_t y){ fill_bkg_rect(0,y,20,1,T_SP); }
static void say(const uint8_t *s){
  if(help_t) return;
  clear_row(17); pw=0; print(0,17,s); say_t=150;
}
static void help(const uint8_t *a,const uint8_t *b){
  clear_row(16); clear_row(17); pw=0; print(0,16,a); print(0,17,b); help_t=250; say_t=0; hint_cur=0xFF;
}

// ------------------------------------------------------------ décor dynamique
static void bkg_put(uint8_t x,uint8_t y,uint8_t w,uint8_t h,const uint8_t *t,const uint8_t *a){
  set_bkg_tiles(x,y,w,h,t); VBK_REG=1; set_bkg_tiles(x,y,w,h,a); VBK_REG=0;
}
static void draw_bowl(uint8_t k,uint8_t lv){
  if(k) bkg_put(16,14,2,2,eau_vt+lv*4,eau_va+lv*4); else bkg_put(2,14,2,2,croq_vt+lv*4,croq_va+lv*4);
}
static uint8_t vis(uint8_t s){ return s==0?0:(s<3?1:2); }
static void draw_litter(void){ bkg_put(14,6,4,1,lit_vt+stock_lit*4,lit_va+stock_lit*4); }
static void pud_remove(uint8_t i){
  uint16_t o;
  if(!pud[i].t) return;
  o=(uint16_t)pud[i].ty*20+pud[i].tx; bkg_put(pud[i].tx,pud[i].ty,2,1,room_map+o,room_attr+o); pud[i].t=0;
}
static void pud_add(uint8_t px,uint8_t py){
  uint8_t i,s=0,tx,ty,n,k,ok; uint16_t o;
  for(i=0;i<3;i++) if(!pud[i].t){ s=i; break; }
  pud_remove(s);
  tx=px>>3; if(tx<2) tx=2; tx--; if(tx>17) tx=17;
  ty=py>>3; if(ty<8) ty=8; if(ty>15) ty=15;
  for(n=0;n<8;n++){
    k=8+((ty-8+n)&7); o=(uint16_t)k*20+tx; ok=((room_attr[o]&7)==2)&&((room_attr[o+1]&7)==2);
    for(i=0;i<3;i++) if(pud[i].t && pud[i].ty==k && (uint8_t)(pud[i].tx+1-tx)<3) ok=0;
    if(ok){ pud[s].tx=tx; pud[s].ty=k; pud[s].t=2400; bkg_put(tx,k,2,1,puddle_t,puddle_a); return; }
  }
}
static void draw_gauges(void){
  uint8_t i,j,v,f,p,k;
  if(day>=3) return;
  for(i=0;i<5;i++){
    v=needs[i]>>8; f=(uint8_t)(((uint16_t)v*24)/100); p=v>50?4:(v>=25?7:0);
    rowbuf[i*4]=(v<25 && (frame&16))?T_BANG:T_ICON0+i; attbuf[i*4]=0;
    for(j=0;j<3;j++){ k=f>(j<<3)?f-(j<<3):0; if(k>8) k=8; rowbuf[i*4+1+j]=T_BAR0+k; attbuf[i*4+1+j]=p; }
  }
  bkg_put(0,0,20,1,rowbuf,attbuf);
}
static void draw_hud1(void){
  uint16_t m=420+(day_frames*7)/30; uint8_t h=m/60,mm=m%60;
  pw=0; print_num(8,1,h,2); putt(10,1,CH('h')); putt(11,1,CH('0')+mm/10); putt(12,1,CH('0')+mm%10);
  print_num(16,1,score,4);
}
static void draw_room(void){
  uint8_t i;
  bkg_put(0,0,20,18,room_map,room_attr);
  for(i=0;i<3;i++) pud[i].t=0;
  draw_bowl(0,vis(stock[0])); draw_bowl(1,vis(stock[1])); draw_litter();
  pw=0; print(0,1,T_JOUR); print_num(5,1,day,2); putt(15,1,T_HEART);
  if(day>=3) print(0,0,T_OBSERVE);
  draw_gauges(); draw_hud1(); hint_cur=0xFF;
}

// ------------------------------------------------------------ sprites
static void spr(uint8_t x,uint8_t y,uint8_t tile,uint8_t prop){
  if(oam>=40) return;
  set_sprite_tile(oam,tile); set_sprite_prop(oam,prop); move_sprite(oam,x,y); oam++;
}
static void draw_parts(uint8_t s,uint8_t n,uint8_t x,uint8_t y,uint8_t flip){
  const Part *p=parts+s;
  while(n--){
    spr((flip?(uint8_t)(x+16-p->dx):(uint8_t)(x+p->dx))+8,(uint8_t)(y+p->dy)+16,p->tile,p->prop|(flip?S_FLIPX:0));
    p++;
  }
}
static void oam_end(void){ uint8_t i; for(i=oam;i<oam_prev;i++) move_sprite(i,0,0); oam_prev=oam; oam=0; }
static void fx_add(uint8_t type,uint8_t x,uint8_t y,uint8_t life){
  uint8_t i;
  for(i=0;i<6;i++) if(!fx[i].life){ fx[i].type=type; fx[i].x=x; fx[i].y=y; fx[i].life=life; return; }
}
static const uint8_t fx_s[4]={X_HEART_S,X_Z_S,X_SPARK_S,X_SLASH_S};
static const uint8_t icon_s[5]={X_ICROQ_S,X_IEAU_S,X_HEART_S,X_ILIT_S,X_IDODO_S};
static uint8_t hop_off(uint8_t h){ return (uint8_t)((uint16_t)h*(20-h)/12); }

// ------------------------------------------------------------ règles
static uint8_t dist8(uint8_t ax,uint8_t ay,uint8_t bx,uint8_t by){
  uint8_t dx=ax>bx?ax-bx:bx-ax,dy=ay>by?ay-by:by-ay;
  if(dx>120||dy>120) return 255;
  return dx>dy?dx+(dy>>1):dy+(dx>>1);
}
static uint8_t blocked(uint8_t x,uint8_t y){
  return x<10||x>150||y<54||y>124||(x<76&&y<60)||(x>106&&y<68);
}
static uint8_t cat_signal(void){   // 1 = non, 2 = oui
  if(cat.act) return 0;
  if(angry_t||needs[N_FAIM]<(25u<<8)||needs[N_CALIN]>(70u<<8)||cud>=1080) return 1;
  if(needs[N_CALIN]<(45u<<8)) return 2;
  return 0;
}
static uint8_t cat_spot(void){
  uint8_t x=cat.x>>8,y=cat.y>>8;
  if(x<80&&y<66) return SP_SIESTE;
  if(dist8(x,y,24,118)<28) return SP_CROQ;
  if(dist8(x,y,144,118)<28) return SP_EAU;
  if(dist8(x,y,128,70)<22) return SP_LIT;
  return SP_NONE;
}
static uint8_t gs_i;
static uint8_t girl_spot(void){
  uint8_t gx=girl.x>>8,gy=girl.y>>8,b=SP_NONE,bd=255,d,i;
  if(!cat.act){ d=dist8(gx,gy,cat.x>>8,cat.y>>8); if(d<22){ bd=d; b=SP_CALIN; } }
  if(stock[0]<4){ d=dist8(gx,gy,24,118); if(d<28&&d<bd){ bd=d; b=SP_FCROQ; } }
  if(stock[1]<4){ d=dist8(gx,gy,144,118); if(d<28&&d<bd){ bd=d; b=SP_FEAU; } }
  if(stock_lit){ d=dist8(gx,gy,128,72); if(d<26&&d<bd){ bd=d; b=SP_CLEAN; } }
  for(i=0;i<3;i++) if(pud[i].t){
    d=dist8(gx,gy,(pud[i].tx<<3)+8,(pud[i].ty<<3)+4); if(d<18&&d<bd){ bd=d; b=SP_WIPE; gs_i=i; }
  }
  return b;
}
static void start_act(Chr *c,uint8_t a,uint16_t dur,uint8_t tx,uint8_t ty,int8_t dir){
  c->act=a; c->dur=dur; c->t=0; c->tx=tx; c->ty=ty; c->dir=dir; c->moving=0;
}
static void gain(uint8_t i,uint16_t v){ needs[i]=(needs[i]>FULL-v)?FULL:needs[i]+v; }
static void lose(uint8_t i,uint16_t v){ needs[i]=(needs[i]<v)?0:needs[i]-v; }

// ------------------------------------------------------------ fenêtre : défis, bilan, pause
static void win_base(void){ VBK_REG=1; fill_win_rect(0,0,20,18,0); VBK_REG=0; fill_win_rect(0,0,20,18,T_BACK); pw=1; }
static void win_open(void){ HIDE_SPRITES; move_win(7,0); SHOW_WIN; }
static void win_close(void){ HIDE_WIN; SHOW_SPRITES; pw=0; }
static void cplot(uint8_t x,uint8_t y,uint8_t c){
  uint8_t *p=cbuf+((uint16_t)((y>>3)*6+(x>>3))<<4)+((y&7)<<1); uint8_t m=0x80>>(x&7);
  if(c&1) *p|=m; else *p&=~m;
  p++;
  if(c&2) *p|=m; else *p&=~m;
}
static void hand(uint8_t idx,uint8_t len,uint8_t c){
  int16_t s=sin_t[idx],co=sin_t[(idx+36)%144]; uint8_t t,x,y;
  for(t=0;t<=len;t++){
    x=24+(int8_t)((s*t)/127); y=24-(int8_t)((co*t)/127);
    cplot(x,y,c); cplot(x-1,y,c); cplot(x,y-1,c); cplot(x-1,y-1,c);
  }
}
static void clock_draw(void){
  uint8_t i,j;
  memcpy(cbuf,clock_face,576);
  hand((q.m/5)*12,19,2); hand((q.h%12)*12+q.m/5,11,3);
  VBK_REG=1; set_bkg_data(128,36,cbuf); fill_win_rect(7,4,6,6,0x08); VBK_REG=0;
  for(j=0;j<6;j++) for(i=0;i<6;i++) set_win_tile_xy(7+i,4+j,128+j*6+i);
}
static void choice_text(uint8_t i){
  uint8_t n; const uint8_t *u;
  if(q.kind==2){ u=i?C_FAUX:C_VRAI; n=0; while(*u) nb[n++]=*u++; }
  else if(q.kind==1){
    n=fmt_num(q.c[i]/60,nb); nb[n++]=CH('h'); nb[n++]=CH('0')+(q.c[i]%60)/10; nb[n++]=CH('0')+(q.c[i]%60)%10;
  } else { n=fmt_num(q.c[i],nb); u=q.unit?U_ML:U_G; while(*u) nb[n++]=*u++; }
  nb[n]=0;
}
static void choices_draw(void){
  uint8_t i,x0,w,p;
  for(i=0;i<q.n;i++){
    if(q.n==3){ x0=i*7; w=6; } else { x0=1+i*10; w=8; }
    if(q.done) p=(i==q.ans)?4:((i==q.sel)?5:0); else p=(i==q.sel)?5:0;
    VBK_REG=1; fill_win_rect(x0,13,w,3,p); VBK_REG=0;
    fill_win_rect(x0,13,w,3,T_SP);
    choice_text(i); print(x0+((w-slen(nb))>>1),14,nb);
  }
}
static void quiz_open(uint8_t pend){
  q.pend=pend; q.done=0; q.sel=(q.n==3)?1:0;
  win_base();
  fill_win_rect(1,1,18,1,T_SP); print_c(1,q.title);
  fill_win_rect(1,3,18,9,T_SP); print(1,3,q.text);
  if(q.kind==1) clock_draw();
  choices_draw();
  fill_win_rect(0,17,20,1,T_SP); print_c(17,F_VALIDER);
  win_open(); gmode=M_QUIZ; play(S_HOP);
}
static void num_choices(uint16_t ans,uint16_t s0,uint16_t s1,uint16_t s2,uint16_t s3){
  uint16_t set[3],v,d,sp[4]; uint8_t n=1,g=0,i,p;
  sp[0]=s0; sp[1]=s1; sp[2]=s2; sp[3]=s3; set[0]=ans;
  while(n<3&&g<40){
    g++; d=sp[rand()&3]; v=((rand()&1)||ans<=d)?ans+d:ans-d;
    for(i=0;i<n;i++) if(set[i]==v) break;
    if(i==n) set[n++]=v;
  }
  while(n<3){ set[n]=ans+7*n; n++; }
  p=rand()%3; q.ans=p; q.c[p]=ans; q.c[(p+1)%3]=set[1]; q.c[(p+2)%3]=set[2]; q.n=3; q.kind=0;
  qv[2]=ans;
}
static uint8_t ri(uint8_t a,uint8_t b){ return a+rand()%(b-a+1); }
static uint8_t lvl(void){ return day<=2?1:(day<=4?2:3); }
static const uint8_t PP2[4]={5,10,15,20},PP3[4]={12,15,25,30};
static const uint16_t SAC[3]={200,300,500};
static void quiz_croq(void){
  uint8_t L=lvl(); uint16_t p,n,a;
  q.title=D_CROQ; q.unit=0;
  if(L>=2&&(rand()%3)==0){
    p=SAC[rand()%3]; n=(L==2)?ri(2,9)*10:ri(5,19)*5; a=p-n;
    qv[0]=p; qv[1]=n; q.text=Q_SAC; q.expl=E_SUB; num_choices(a,10,20,5,10);
  } else {
    if(L==1){ p=(rand()&1)?5:10; n=ri(2,5); } else if(L==2){ p=PP2[rand()&3]; n=ri(3,6); } else { p=PP3[rand()&3]; n=ri(3,7); }
    a=p*n; qv[0]=p; qv[1]=n; q.text=Q_CROQ; q.expl=E_MUL; num_choices(a,p,p*2,5,10);
  }
}
static void quiz_eau(void){
  uint8_t L=lvl(); uint16_t c,r,a;
  q.title=D_EAU; q.unit=1;
  if(L>=2&&(rand()%3)==0){
    c=(L==2)?50:(60+10*(rand()%3)); r=ri(2,7); a=c*r;
    qv[0]=c; qv[1]=r; q.text=Q_JOURS; q.expl=E_MUL; num_choices(a,c,c*2,10,20);
  } else {
    if(L==1){ c=100; r=ri(1,9)*10; }
    else if(L==2){ c=(rand()&1)?200:250; r=(uint16_t)ri(1,(uint8_t)(c/25-1))*25; }
    else { c=500; r=(uint16_t)ri(11,48)*10+(rand()&1)*5; }
    a=c-r; qv[0]=c; qv[1]=r; q.text=Q_BOL; q.expl=E_SUB;
    if(L==1) num_choices(a,10,20,30,10); else num_choices(a,10,25,50,100);
  }
}
static void quiz_heure(void){
  static const uint8_t M2[4]={0,15,30,45};
  uint8_t L=lvl(),h=ri(1,12),m,i,n=1,s,k,j; uint16_t cand[4],set[3],ans;
  m=(L==1)?((rand()&1)?0:30):((L==2)?M2[rand()&3]:ri(0,11)*5);
  ans=(uint16_t)h*60+m;
  cand[0]=(uint16_t)(m?m/5:12)*60+(h%12)*5; cand[1]=(uint16_t)(h%12+1)*60+m;
  cand[2]=(uint16_t)h*60+(m+30)%60; cand[3]=(uint16_t)h*60+(m+15)%60;
  set[0]=ans; s=rand()&3;
  for(k=0;k<4&&n<3;k++){
    uint16_t v=cand[(s+k)&3];
    for(j=0;j<n;j++) if(set[j]==v) break;
    if(j==n) set[n++]=v;
  }
  while(n<3){ set[n]=(uint16_t)((h+4+n)%12+1)*60+m; n++; }
  i=rand()%3; q.ans=i; q.c[i]=ans; q.c[(i+1)%3]=set[1]; q.c[(i+2)%3]=set[2];
  q.n=3; q.kind=1; q.h=h; q.m=m; q.title=D_HEURE; q.text=Q_HEURE;
  qv[0]=h; qv[1]=m; q.expl=m?E_HEURE:E_PILE;
}
static void quiz_veto(void){
  uint8_t i,j,t;
  if(!bag_n){
    for(i=0;i<VETO_N;i++) bag[i]=i;
    for(i=VETO_N-1;i>0;i--){ j=rand()%(i+1); t=bag[i]; bag[i]=bag[j]; bag[j]=t; }
    bag_n=VETO_N;
  }
  i=bag[--bag_n];
  q.kind=2; q.n=2; q.title=D_VETO; q.text=veto_q[i]; q.expl=veto_e[i]; q.ans=veto_a[i]?0:1;
}
static void bilan_open(void){
  const uint8_t *tip;
  bilan_stars=3;
  if(st_griffe||st_acc) bilan_stars--;
  if(st_total&&(uint8_t)(st_ok*5)<(uint8_t)(st_total*3)) bilan_stars--;
  tip=st_griffe?B_T1:(st_acc?B_T2:((st_total&&st_ok<st_total)?B_T3:B_T4));
  score+=bilan_stars*5;
  win_base();
  fill_win_rect(1,1,18,1,T_SP); qv[0]=day; print(3,1,B_FIN); print_num(15,1,day,2);
  fill_win_rect(1,3,18,13,T_SP);
  putt(8,4,bilan_stars>=1?T_STAR:T_STAR0); putt(10,4,bilan_stars>=2?T_STAR:T_STAR0); putt(12,4,bilan_stars>=3?T_STAR:T_STAR0);
  print(2,6,B_REPAS); print_num(15,6,st_repas,2);
  print(2,7,B_BOIRE); print_num(15,7,st_boire,2);
  print(2,8,B_CALIN); print_num(15,8,st_calin,2);
  print(2,9,B_GRIFFE); print_num(15,9,st_griffe,2);
  print(2,10,B_ACC); print_num(15,10,st_acc,2);
  print(2,11,B_DEFI); print_num(12,11,st_ok,2); putt(14,11,CH('/')); print_num(15,11,st_total,2);
  print(1,13,(day==2)?B_DEMAIN:tip);
  fill_win_rect(0,17,20,1,T_SP); print_c(17,B_VETO);
  win_open(); gmode=M_BILAN; play(S_DAY);
}
static void pause_open(void){
  win_base(); fill_win_rect(1,4,18,10,T_SP);
  print_c(5,P_PAUSE); print(2,7,P_1); print(2,9,P_2); print(2,11,P_3);
  win_open(); gmode=M_PAUSE;
}
static void save_best(void){
  if(score<=best) return;
  best=score; ENABLE_RAM; SRAM[0]='V'; SRAM[1]='C'; SRAM[2]=(uint8_t)best; SRAM[3]=(uint8_t)(best>>8); DISABLE_RAM;
}

// ------------------------------------------------------------ états
static void title_open(void){
  uint8_t i;
  gmode=M_TITLE; HIDE_WIN; SHOW_SPRITES; pw=0;
  bkg_put(0,0,20,18,title_map,title_attr);
  VBK_REG=1; fill_bkg_rect(0,5,20,1,0); VBK_REG=0; fill_bkg_rect(0,5,20,1,T_SP); print_c(5,I_SUB);
  print(0,16,I_START);
  if(best){ print(3,17,I_REC); print_num(12,17,best,5); }
  for(i=0;i<6;i++) fx[i].life=0;
}
static void new_game(void){
  uint8_t i;
  initrand(((uint16_t)DIV_REG<<8)|frame);
  day=1; day_frames=0; score=0; score_f=0; who=0; sky_i=0xFF;
  needs[0]=72u<<8; needs[1]=66u<<8; needs[2]=60u<<8; needs[3]=82u<<8; needs[4]=74u<<8;
  stock[0]=3; stock[1]=3; stock_lit=0; cud=0; meow_t=angry_t=call_t=chat_t=0; say_t=help_t=0;
  memset(&cat,0,sizeof(cat)); memset(&girl,0,sizeof(girl));
  cat.x=92u<<8; cat.y=100u<<8; cat.dir=-1; girl.x=60u<<8; girl.y=96u<<8; girl.dir=1;
  st_repas=st_boire=st_calin=st_griffe=st_acc=st_ok=st_total=0; bag_n=0;
  for(i=0;i<6;i++) fx[i].life=0;
  draw_room(); gmode=M_PLAY; play(S_OK);
}
static void next_day(void){
  day++; day_frames=0; st_repas=st_boire=st_calin=st_griffe=st_acc=st_ok=st_total=0;
  if(day>=3){ VBK_REG=1; fill_bkg_rect(0,0,20,1,0); VBK_REG=0; pw=0; print(0,0,T_OBSERVE); if(day==3) help(H_JAUGE1,H_JAUGE2); else say(S_NOUVJOUR); }
  else say(S_NOUVJOUR);
  pw=0; print_num(5,1,day,2); save_best();
}
static void after_quiz(void){
  uint8_t k;
  win_close(); gmode=M_PLAY;
  switch(q.pend){
    case PD_FCROQ: case PD_FEAU:
      k=(q.pend==PD_FEAU); start_act(&girl,A_FILL,96,k?144:24,124,k?-1:1); girl.k=k;
      g_ok=q.ok; g_amount=q.ok?4:(stock[k]<3?stock[k]+1:4); draw_bowl(k,3); break;
    case PD_CLEAN:
      start_act(&girl,A_CLEAN,96,122,72,1); g_ok=q.ok; g_amount=q.ok?0:stock_lit-1; break;
    default: next_day(); break;
  }
}
static void quiz_update(void){
  if(!q.done){
    if((pressed&J_LEFT)&&q.sel){ q.sel--; choices_draw(); play(S_HOP); }
    if((pressed&J_RIGHT)&&q.sel+1<q.n){ q.sel++; choices_draw(); play(S_HOP); }
    if(pressed&J_A){
      q.done=1; q.ok=(q.sel==q.ans); st_total++;
      if(q.ok){ st_ok++; score+=5; play(S_OK); } else play(S_NOPE);
      fill_win_rect(1,1,18,1,T_SP); print_c(1,q.ok?D_BRAVO:D_RATE);
      print(1,(q.kind==1)?10:9,q.expl);
      choices_draw();
      fill_win_rect(0,17,20,1,T_SP); print_c(17,F_CONT);
    }
  } else if(pressed&J_A) after_quiz();
}

static void scratch(void){
  uint8_t gx=girl.x>>8,gy=girl.y>>8;
  st_griffe++; cat.act=A_NONE; angry_t=108; cat.hop=20;
  girl.act=A_OUCH; girl.t=0; girl.dur=66; girl.tx=gx; girl.ty=gy;
  if(g_why) help(H_FAIM1,H_FAIM2); else help(H_PREV1,H_PREV2);
  noise(0xC2,0x21); score=score>10?score-10:0; lose(N_CALIN,12u<<8);
  fx_add(FX_SLASH,(uint8_t)((gx+(cat.x>>8))>>1)-4,gy-28,30);
}
static void cat_action(void){
  uint8_t s,x=cat.x>>8;
  if(cat.act) return;
  s=cat_spot();
  switch(s){
    case SP_CROQ:
      if(girl.act==A_FILL&&girl.k==0){ say(S_VITE); return; }
      if(!stock[0]){ play(S_NOPE); help(H_CROQ1,H_REMP2); return; }
      stock[0]--; draw_bowl(0,vis(stock[0])); start_act(&cat,A_EAT,108,44,124,-1); break;
    case SP_EAU:
      if(girl.act==A_FILL&&girl.k==1){ say(S_VITE); return; }
      if(!stock[1]){ play(S_NOPE); help(H_EAU1,H_REMP2); return; }
      stock[1]--; draw_bowl(1,vis(stock[1])); start_act(&cat,A_DRINK,108,117,124,1); break;
    case SP_SIESTE:
      if(x<20) x=20; if(x>60) x=60;
      start_act(&cat,A_NAP,180,x,44,1); play(S_NAP); say(S_DORT); break;
    case SP_LIT:
      if(girl.act==A_CLEAN){ say(S_OCCUPE); return; }
      if(stock_lit>=3){ play(S_NOPE); help(H_SALE1,H_SALE2); return; }
      start_act(&cat,A_LITTER,120,128,60,-1); break;
    default: cat.hop=20; play(S_HOP); break;
  }
}
static void girl_action(void){
  uint8_t s,cx,gx=girl.x>>8; int8_t side;
  if(girl.act) return;
  s=girl_spot();
  switch(s){
    case SP_CALIN:
      cx=cat.x>>8; side=(gx<cx)?-1:1; g_scratch=0xFF; g_why=needs[N_FAIM]<(25u<<8);
      if(cat_signal()==1) g_scratch=g_why?27:30+rand()%36;
      cx=(uint8_t)(cx+side*16); if(cx<10) cx=10; if(cx>150) cx=150;
      start_act(&girl,A_CUDDLE,120,cx,(cat.y>>8)+1,-side);
      start_act(&cat,A_CUDDLE,120,cat.x>>8,cat.y>>8,side);
      cud+=540; call_t=0; noise(0x57,0x6C); say(S_RONRON); break;
    case SP_FCROQ:
      if(cat.act==A_EAT){ say(S_MANGE); play(S_NOPE); return; }
      quiz_croq(); quiz_open(PD_FCROQ); break;
    case SP_FEAU:
      if(cat.act==A_DRINK){ say(S_BOIT); play(S_NOPE); return; }
      quiz_eau(); quiz_open(PD_FEAU); break;
    case SP_CLEAN:
      if(cat.act==A_LITTER){ say(S_DEDANS); play(S_NOPE); return; }
      quiz_heure(); quiz_open(PD_CLEAN); break;
    case SP_WIPE:
      start_act(&girl,A_WIPE,54,(pud[gs_i].tx<<3)+20,(pud[gs_i].ty<<3)+8,-1); girl.k=gs_i; break;
    default: girl.hop=20; play(S_HOP); break;
  }
}
static void step_act(Chr *c){
  uint16_t tx=(uint16_t)c->tx<<8,ty=(uint16_t)c->ty<<8;
  c->t++;
  if(tx>c->x) c->x+=(tx-c->x)>>2; else c->x-=(c->x-tx)>>2;
  if(ty>c->y) c->y+=(ty-c->y)>>2; else c->y-=(c->y-ty)>>2;
}
static void move_chr(Chr *c,int8_t dx,int8_t dy,uint8_t sp){
  uint16_t n;
  c->moving=(dx||dy);
  if(dx&&dy) sp=(uint8_t)(((uint16_t)sp*181)>>8);
  if(dx){ n=dx>0?c->x+sp:c->x-sp; if(!blocked(n>>8,c->y>>8)) c->x=n; c->dir=dx; }
  if(dy){ n=dy>0?c->y+sp:c->y-sp; if(!blocked(c->x>>8,n>>8)) c->y=n; }
}
static const uint8_t DEC[5]={19,22,17,14,12};
static const uint8_t * const HINT[10]={L_SAUTER,L_MANGER,L_BOIRE,L_LITIERE,L_SIESTE,L_CALIN,L_REMPLIR,L_REMPLIR,L_NETTOYER,L_ESSUYER};

static void play_update(void){
  uint8_t i,a,cx,cy,gx,gy,m16; int8_t dx=0,dy=0; uint16_t sum,mn; Chr *me;
  if(pressed&J_START){ save_best(); pause_open(); return; }
  if(pressed&J_SELECT){ who^=1; call_t=0; play(S_HOP); hint_cur=0xFF; say(who?S_FILLE:S_CHAT); }
  if(pressed&J_A){ if(who) girl_action(); else cat_action(); if(gmode!=M_PLAY) return; }
  if(pressed&J_B){
    if(who){ if(!girl.act){ say(S_VIENS); call_t=210; play(S_CALL); } }
    else if(!cat.act){
      meow_t=36; play(S_MEOW);
      if(!chat_t&&!girl.act){ chat_t=150; say(!stock[0]?S_QCROQ:(!stock[1]?S_QEAU:(stock_lit>=3?S_QLIT:S_OUI))); }
      else say(S_MIAOU);
    }
  }
  // temps
  day_frames++;
  if(day_frames>=DAY_FRAMES){ bilan_open(); return; }
  if((frame&3)==0){
    m16=16+((day-1)*5>>2); if(m16>32) m16=32;
    for(i=0;i<5;i++) lose(i,((uint16_t)DEC[i]*m16)>>4);
    if(!needs[N_LIT]&&cat.act!=A_LITTER){
      pud_add(cat.x>>8,cat.y>>8); needs[N_LIT]=55u<<8; score=score>15?score-15:0; st_acc++;
      play(S_NOPE); help(S_FLAQUE,H_SALE2+0); help_t=150;
    }
  }
  if(frame==0||frame==60||frame==120||frame==180){
    sum=0; mn=FULL;
    for(i=0;i<5;i++){ sum+=needs[i]>>8; if(needs[i]<mn) mn=needs[i]; }
    a=sum/5; a=(mn>(25u<<8))?a*2:(a*3)/5; score_f+=a;
    while(score_f>=100){ score++; score_f-=100; }
    draw_hud1();
    i=day_frames/225; if(i>15) i=15;
    if(i!=sky_i){ sky_i=i; set_bkg_palette_entry(7,1,sky_t[i]); }
  }
  if((frame&15)==8) draw_gauges();
  if(meow_t) meow_t--;
  if(angry_t) angry_t--;
  if(chat_t) chat_t--;
  if(cud) cud--;
  if(cat.hop) cat.hop--;
  if(girl.hop) girl.hop--;
  // chat
  cx=cat.x>>8; cy=cat.y>>8; gx=girl.x>>8; gy=girl.y>>8;
  if(cat.act){
    step_act(&cat); a=cat.act;
    if(a==A_EAT) gain(N_FAIM,109);
    else if(a==A_DRINK) gain(N_SOIF,109);
    else if(a==A_CUDDLE) gain(N_CALIN,107);
    else if(a==A_LITTER) gain(N_LIT,298);
    else if(a==A_NAP) gain(N_DODO,97);
    if((cat.t&15)==1){
      if(a==A_EAT||a==A_DRINK||a==A_LITTER) noise(0x81,0x53);
      if(a==A_CUDDLE) fx_add(FX_HEART,cx-8+(rand()&15),cy-40,40);
      if(a==A_NAP&&cat.t>24) fx_add(FX_Z,cx-12,cy-26,48);
    }
    if(cat.t>=cat.dur){
      if(a==A_EAT){ lose(N_LIT,6u<<8); score+=3; st_repas++; }
      else if(a==A_DRINK){ lose(N_LIT,8u<<8); score+=3; st_boire++; }
      else if(a==A_NAP){ score+=4; cat.y=62u<<8; }
      else if(a==A_LITTER){
        stock_lit++; needs[N_LIT]=FULL; score+=3; cat.y=70u<<8; draw_litter();
        if(stock_lit>=3) help(H_LIT1,H_LIT2);
      }
      cat.act=A_NONE;
    }
  }
  // maîtresse
  if(girl.act){
    step_act(&girl); a=girl.act;
    if(a==A_CUDDLE&&g_scratch!=0xFF&&girl.t>=g_scratch) scratch();
    else {
      if((girl.t&7)==1){
        if(a==A_FILL&&girl.t>16) fx_add(FX_SPARK,gx-12+(rand()&15),gy-52,20);
        if(a==A_CLEAN) fx_add(FX_SPARK,112+(rand()&31),40+(rand()&7),20);
        if(a==A_WIPE) fx_add(FX_SPARK,(pud[girl.k].tx<<3)+(rand()&15),(pud[girl.k].ty<<3)-8,16);
      }
      if(girl.t>=girl.dur){
        if(a==A_FILL){ stock[girl.k]=g_amount; draw_bowl(girl.k,vis(g_amount)); score+=2; play(S_OK); say(g_ok?S_VOILA:S_PASASSEZ); help_t=0; }
        else if(a==A_CLEAN){ stock_lit=g_amount; draw_litter(); score+=2; play(S_OK); help_t=0; hint_cur=0xFF; say(g_amount?S_RESTE:S_PROPRE); }
        else if(a==A_WIPE){ pud_remove(girl.k); score+=3; play(S_OK); }
        else if(a==A_CUDDLE){ score+=4; st_calin++; }
        girl.act=A_NONE;
      }
    }
  }
  // déplacement
  cat.moving=0; girl.moving=0; me=who?&girl:&cat;
  if(!me->act){
    if(joy&J_LEFT) dx=-1; else if(joy&J_RIGHT) dx=1;
    if(joy&J_UP) dy=-1; else if(joy&J_DOWN) dy=1;
    if(dx||dy) move_chr(me,dx,dy,160);
  }
  if(who&&call_t&&!cat.act){
    call_t--;
    if(dist8(cx,cy,gx,gy)>24) move_chr(&cat,gx>cx+2?1:(gx+2<cx?-1:0),gy>cy+2?1:(gy+2<cy?-1:0),140); else call_t=0;
  }
  // barre d'état
  for(i=0;i<3;i++) if(pud[i].t&&pud[i].t>1) pud[i].t--; else if(pud[i].t==1&&!(girl.act==A_WIPE&&girl.k==i)) pud_remove(i);
  if(help_t){ help_t--; if(!help_t){ clear_row(17); hint_cur=0xFF; } }
  else {
    if(say_t){ say_t--; if(!say_t) clear_row(17); }
    a=me->act?hint_cur:(who?girl_spot():cat_spot());
    if(a!=hint_cur&&a<10){
      hint_cur=a; clear_row(16); pw=0;
      print(print(0,16,T_HINT_A),16,HINT[a]); print(print(11,16,T_HINT_B),16,who?L_APPELER:L_MIAOU);
    }
  }
}

static void draw_scene(void){
  uint8_t cx=cat.x>>8,cy=cat.y>>8,gx=girl.x>>8,gy=girl.y>>8,f,g,i,sig,k,lo; uint16_t v;
  Chr *me=who?&girl:&cat; uint8_t mx=who?gx:cx,my=who?gy:cy;
  // curseur
  if(!(me==&cat&&cat.act==A_NAP)) spr(mx-4+8,my-(who?42:34)+((frame>>4)&1)+16,parts[X_CURSOR_S].tile,parts[X_CURSOR_S].prop);
  // bulle de pensée
  if(!cat.act){
    lo=255; v=40u<<8;
    for(i=0;i<5;i++){ k=i==2?4:(i>2?i-1:i); k=(k==4)?N_CALIN:((k==2)?N_LIT:((k==3)?N_DODO:k)); if(needs[k]<v){ v=needs[k]; lo=k; } }
    if(lo!=255){
      k=cx+(cat.dir>0?3:-19); if(v<(20u<<8)) k+=(frame>>2)&1;
      draw_parts(icon_s[lo],1,k+4,cy-41,0); draw_parts(X_BUBBLE_S,X_BUBBLE_N,k,cy-44,0);
    }
  }
  for(i=0;i<6;i++) if(fx[i].life){
    fx[i].life--; if(fx[i].type!=FX_SLASH&&(frame&1)) fx[i].y--;
    draw_parts(fx_s[fx[i].type],1,fx[i].x,fx[i].y,0);
  }
  if(girl.act==A_FILL){ if(girl.k) draw_parts(X_BEAU_S,X_BEAU_N,gx-8,gy-43,0); else draw_parts(X_BCROQ_S,X_BCROQ_N,gx-8,gy-43,0); }
  // images
  sig=cat_signal();
  if(cat.act==A_NAP) f=cat.t>12?FC_SLEEP:FC_IDLE;
  else if(cat.act==A_EAT||cat.act==A_DRINK) f=(cat.t&8)?FC_EAT1:FC_EAT0;
  else if(cat.act==A_CUDDLE) f=FC_PURR;
  else if(cat.act==A_LITTER) f=FC_SQUINT;
  else if(meow_t) f=FC_MEOW;
  else if(sig==1) f=(frame&4)?FC_ANGRY1:FC_ANGRY0;
  else if(cat.moving) f=(frame&8)?FC_WALK1:FC_WALK0;
  else if(sig==2) f=((frame&127)<40)?FC_PURR:FC_HAPPY;
  else f=FC_IDLE;
  if(girl.act==A_FILL) g=FG_UP;
  else if(girl.act==A_OUCH) g=FG_OUCH;
  else if(girl.act) g=FG_PET;
  else if(girl.moving) g=(frame&8)?FG_WALK1:FG_WALK0;
  else g=FG_STAND;
  k=(girl.act==A_CLEAN||girl.act==A_WIPE)?((frame>>2)&1):0;
  if(gy>=cy&&cat.act!=A_NAP){
    draw_parts(girl_fs[g],girl_fn[g],gx-12+k,gy-31-hop_off(girl.hop),girl.dir<0);
    draw_parts(cat_fs[f],cat_fn[f],cx-12,cy-31-hop_off(cat.hop),cat.dir<0&&f!=FC_SLEEP);
  } else {
    draw_parts(cat_fs[f],cat_fn[f],cx-12,cy-31-hop_off(cat.hop),cat.dir<0&&f!=FC_SLEEP);
    draw_parts(girl_fs[g],girl_fn[g],gx-12+k,gy-31-hop_off(girl.hop),girl.dir<0);
  }
  oam_end();
}

void main(void){
  DISPLAY_OFF; cpu_fast();
  NR52_REG=0x80; NR50_REG=0x77; NR51_REG=0xFF;
  set_bkg_palette(0,8,bg_pal); set_sprite_palette(0,8,sp_pal);
  set_bkg_data(0,BG_N0,bg_tiles0); set_bkg_data(128,FONT_N,font_tiles);
#if BG_N1
  VBK_REG=1; set_bkg_data(0,BG_N1,bg_tiles1); VBK_REG=0;
#endif
#if SP_CELLS>64
  set_sprite_data(0,128,sp_tiles); VBK_REG=1; set_sprite_data(0,(SP_CELLS-64)*2,sp_tiles+2048); VBK_REG=0;
#else
  set_sprite_data(0,SP_CELLS*2,sp_tiles);
#endif
  ENABLE_RAM; best=(SRAM[0]=='V'&&SRAM[1]=='C')?(SRAM[2]|((uint16_t)SRAM[3]<<8)):0; DISABLE_RAM;
  SPRITES_8x16; SHOW_BKG; SHOW_SPRITES;
  title_open();
  DISPLAY_ON;
  while(1){
    uint8_t p;
    vsync();
    p=joy; joy=joypad(); pressed=joy&~p; frame++; if(frame>=240) frame=0;
    snd_update();
    switch(gmode){
      case M_TITLE:
        draw_parts(X_HEART_S,1,76,70-((frame>>3)&3),0);
        draw_parts(cat_fs[(frame&127)<40?FC_PURR:FC_HAPPY],cat_fn[FC_HAPPY],92,73,1);
        draw_parts(girl_fs[FG_STAND],girl_fn[FG_STAND],48,73,0);
        oam_end();
        if(pressed&(J_START|J_A)) new_game();
        break;
      case M_PLAY: play_update(); if(gmode==M_PLAY) draw_scene(); break;
      case M_PAUSE:
        if(pressed&(J_START|J_A)){ win_close(); gmode=M_PLAY; }
        else if(pressed&J_B){ save_best(); title_open(); }
        break;
      case M_QUIZ: quiz_update(); break;
      case M_BILAN: if(pressed&J_A){ quiz_veto(); quiz_open(PD_NEXT); } break;
    }
  }
}
