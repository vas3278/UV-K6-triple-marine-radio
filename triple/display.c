#include "display.h"
static const uint16_t tr_ctcss_values[50] = {
     670,  693,  719,  744,  770,  797,  825,  854,  885,  915,
     948,  974, 1000, 1035, 1072, 1109, 1148, 1188, 1230, 1273,
    1318, 1365, 1413, 1462, 1514, 1567, 1598, 1622, 1655, 1679,
    1713, 1738, 1773, 1799, 1835, 1862, 1899, 1928, 1966, 1995,
    2035, 2065, 2107, 2181, 2257, 2291, 2336, 2418, 2503, 2541
};

static const uint16_t tr_dcs_values[104] = {
    0x0013, 0x0015, 0x0016, 0x0019, 0x001A, 0x001E, 0x0023, 0x0027,
    0x0029, 0x002B, 0x002C, 0x0035, 0x0039, 0x003A, 0x003B, 0x003C,
    0x004C, 0x004D, 0x004E, 0x0052, 0x0055, 0x0059, 0x005A, 0x005C,
    0x0063, 0x0065, 0x006A, 0x006D, 0x006E, 0x0072, 0x0075, 0x007A,
    0x007C, 0x0085, 0x008A, 0x0093, 0x0095, 0x0096, 0x00A3, 0x00A4,
    0x00A5, 0x00A6, 0x00A9, 0x00AA, 0x00AD, 0x00B1, 0x00B3, 0x00B5,
    0x00B6, 0x00B9, 0x00BC, 0x00C6, 0x00C9, 0x00CD, 0x00D5, 0x00D9,
    0x00DA, 0x00E3, 0x00E6, 0x00E9, 0x00EE, 0x00F4, 0x00F5, 0x00F9,
    0x0109, 0x010A, 0x010B, 0x0113, 0x0119, 0x011A, 0x0125, 0x0126,
    0x012A, 0x012C, 0x012D, 0x0132, 0x0134, 0x0135, 0x0136, 0x0143,
    0x0146, 0x014E, 0x0153, 0x0156, 0x015A, 0x0166, 0x0175, 0x0186,
    0x018A, 0x0194, 0x0197, 0x0199, 0x019A, 0x01AC, 0x01B2, 0x01B4,
    0x01C3, 0x01CA, 0x01D3, 0x01D9, 0x01DA, 0x01DC, 0x01E3, 0x01EC,
};


#include <string.h>
/* 3x5 glyphs, rows encoded MSB-left. Lowercase m and Cyrillic glyphs use internal tokens. */
static const struct {char c; uint8_t r[5];} glyphs[]={
{'0',{7,5,5,5,7}},{'1',{2,6,2,2,7}},{'2',{7,1,7,4,7}},{'3',{7,1,7,1,7}},{'4',{5,5,7,1,1}},{'5',{7,4,7,1,7}},{'6',{7,4,7,5,7}},{'7',{7,1,2,2,2}},{'8',{7,5,7,5,7}},{'9',{7,5,7,1,7}},
{'A',{2,5,7,5,5}},{'B',{6,5,6,5,6}},{'C',{7,4,4,4,7}},{'M',{5,7,5,5,5}},{'O',{7,5,5,5,7}},{'P',{6,5,6,4,4}},{'E',{7,4,6,4,7}},{'h',{5,5,7,1,1}},{'p',{7,5,5,5,5}},{'v',{6,5,6,5,6}},
{'H',{5,5,7,5,5}},{'D',{6,5,5,5,6}},{'N',{5,7,5,7,5}},{'W',{5,5,7,7,5}},{'I',{7,2,2,2,7}},{'G',{7,4,5,5,7}},{'R',{6,5,6,5,5}},{'X',{5,5,2,5,5}},{'T',{7,2,2,2,2}},{'S',{7,4,7,1,7}},{'Q',{7,5,5,7,1}},{'L',{4,4,4,4,7}},{'K',{5,5,6,5,5}},{'Z',{7,1,2,4,7}},{'V',{5,5,5,5,2}},{'Y',{5,5,2,2,2}},{'U',{5,5,5,5,7}},{'F',{7,4,6,4,4}},{'m',{0,7,7,5,5}},{'.',{0,0,0,0,2}},{'/',{1,1,2,4,4}},{'+',{0,2,7,2,0}},{'-',{0,0,7,0,0}}};
static void pixel(uint8_t *b[8],unsigned x,unsigned y){if(x<128&&y<64)b[y/8][x]|=(uint8_t)(1u<<(y%8));}
/* Compact 4x6 face: distinct diagonal N, central V of M, and W. */
static void text(uint8_t *b[8],unsigned x,unsigned y,const char *s,unsigned scale){
 for(;*s;s++,x+=(scale==1?5:4*scale)){
  for(unsigned g=0;g<sizeof glyphs/sizeof *glyphs;g++)if(glyphs[g].c==*s){
   if(scale==1){
    static const uint8_t m[]={9,15,15,9,9,9},n[]={9,13,13,11,11,9},w[]={9,9,9,15,15,6};
    for(unsigned r=0;r<6;r++){unsigned z=glyphs[g].r[r*5/6];unsigned bits=((z&4)<<1)|((z&2)?6:0)|(z&1);
     if(*s=='M')bits=m[r];else if(*s=='N')bits=n[r];else if(*s=='W')bits=w[r];
     for(unsigned k=0;k<4;k++)if(bits&(8u>>k))pixel(b,x+k,y+r);
    }
   }else{
    for(unsigned r=0;r<5;r++)for(unsigned k=0;k<3;k++)if(glyphs[g].r[r]&(4u>>k))for(unsigned dy=0;dy<scale;dy++)for(unsigned dx=0;dx<scale;dx++)pixel(b,x+k*scale+dx,y+r*scale+dy);
   }
   break;
  }
 }
}
static void digits(char *s,unsigned n,unsigned width){s[width]=0;while(width){s[--width]=(char)('0'+n%10);n/=10;}}
static void render(uint8_t *b[8],const TrDisplayView *v){
 for(unsigned page=0;page<8;page++){memset(b[page],0,128);} unsigned count=0; for(unsigned i=0;i<3;i++)count+=v->row[i].enabled;
 char status[]="0/3";status[0]=(char)('0'+count);text(b,1,1,status,1);text(b,60,1,v->syl?"SYL":"AUTO",1);
 char sql[]="SQL0";sql[3]=(char)('0'+(v->row[0].sql_level>9?9:v->row[0].sql_level));(void)sql;if(v->notice)text(b,30,1,v->notice==1?"SAVED":"ERR",1);else if(v->locked)text(b,30,1,"LOCK",1);else text(b,27,1,v->power==TR_HIGH?"HIGH":v->power==TR_MID?"MID":"LOW",1);
 if(!v->menu&&!v->channel_open&&!v->channel_list&&!v->notice&&!v->locked){
  unsigned i=v->selected;for(unsigned j=0;j<3;j++)if(v->row[j].tone_pending&&v->row[j].signal){i=j;break;}
  const TrDisplayRow *r=&v->row[i];if(r->received_type){
   char code[7];bool ok=false;
   if(r->received_type==1&&r->received_code<50){unsigned n=tr_ctcss_values[r->received_code];digits(code,n/10,3);code[3]='.';code[4]='0'+n%10;code[5]=0;ok=true;}
   else if(r->received_type>=2&&r->received_type<=3&&r->received_code<104){unsigned n=tr_dcs_values[r->received_code];code[0]='D';code[1]='0'+((n>>6)&7);code[2]='0'+((n>>3)&7);code[3]='0'+(n&7);code[4]=r->received_type==2?'N':'I';code[5]=0;ok=true;}
   if(ok){memset(b[0]+82,0,31);text(b,83,1,code,1);}
  }
 }
 for(unsigned x=114;x<126;x++){pixel(b,x,1);pixel(b,x,6);}for(unsigned y=1;y<=6;y++){pixel(b,114,y);pixel(b,125,y);}pixel(b,126,3);pixel(b,126,4);for(unsigned x=116;x<116+(v->battery>4?4:v->battery)*2u;x++)for(unsigned y=3;y<5;y++)pixel(b,x,y);
 if(v->channel_open){
  const TrChannelEditor *e=&v->channel_editor;
  static const char *names[]={"NAME","RX FREQ","TX FREQ","MOD","RX CODE","TX CODE","ROGER","SAVE"};
  static const char *mods[]={"FMN","FMW","AM"},*types[]={"OFF","CTCSS","DCS-N","DCS-I"},*roger[]={"OFF","ROGER 1","ROGER 2"};
  char buf[16],idx[5];const char *name=names[e->item],*value=buf;
  text(b,(128-strlen(name)*8)/2,11,name,2);
  if(e->item<=2){
   char raw[9];if(e->stage)memcpy(raw,e->field,9);else if(!e->item){memset(raw,' ',8);memcpy(raw,e->draft.name,strlen(e->draft.name));raw[8]=0;}else digits(raw,(e->item==1?e->draft.rx_hz:e->draft.tx_hz)/10,8);
   if(e->stage==2)raw[e->pos]=e->symbol;
   for(unsigned i=0;i<8;i++){unsigned x=7+i*12+(e->item&&i>=3?9:0);char ch[2]={raw[i],0};text(b,x,27,ch,3);
    if(e->stage&&i==e->pos){if(e->stage==1){for(unsigned k=0;k<10;k++)pixel(b,x+k,43);}else for(unsigned y=25;y<44;y++)for(unsigned k=0;k<11;k++)b[y/8][x+k]^=(uint8_t)(1u<<(y%8));}}
   if(e->item)text(b,43,27,".",3);
   if(e->item==2){int32_t shift=tr_ce_shift(e);uint32_t mag=shift<0?(uint32_t)(-shift):(uint32_t)shift;buf[0]=shift<0?'-':'+';digits(buf+1,mag/1000,6);buf[7]='K';buf[8]=0;text(b,42,47,shift?buf:"SIMPLEX",1);}
  }else{
   if(e->item==3)value=mods[e->stage?e->value:e->draft.mod];
   else if(e->item==6)value=roger[e->stage?e->value:e->draft.roger];
   else if(e->item==7)value=e->stage&&!e->value?"NO":"YES";
   else{unsigned type=e->stage?e->type:e->item==4?e->draft.rx_type:e->draft.tx_type;unsigned code=e->stage?e->code:e->item==4?e->draft.rx_code:e->draft.tx_code;value=types[type];if(type&&(e->stage==2||!e->stage)){if(type==1&&code<50){unsigned hz=tr_ctcss_values[code];digits(buf,hz/10,3);buf[3]='.';buf[4]='0'+hz%10;buf[5]=0;value=buf[0]=='0'?buf+1:buf;}
   else if(type>=2&&type<=3&&code<104){unsigned n=tr_dcs_values[code];buf[0]='D';buf[1]='0'+((n>>6)&7);buf[2]='0'+((n>>3)&7);buf[3]='0'+(n&7);buf[4]=type==2?'N':'I';buf[5]=0;value=buf;}
   else { value="ERR"; }
   text(b,2,47,types[type],1);
   }}
   unsigned len=strlen(value);text(b,(128-len*12)/2,27,value,3);
   if(e->stage)for(unsigned y=25;y<44;y++)for(unsigned x=5;x<123;x++)b[y/8][x]^=(uint8_t)(1u<<(y%8));
  }
  idx[0]='1'+e->item;idx[1]='/';idx[2]='8';idx[3]=0;text(b,2,57,idx,1);text(b,25,57,e->stage?"M OK EXIT":"UP/DN M EDIT EXIT",1);return;
 }
 if(v->channel_list){
  const char *name=v->channel_cursor?v->list_name:"NEW";
  const char *title=v->channel_delete?"DELETE?":v->channel_cursor?"EDIT CHANNEL":"CREATE";
  text(b,(128-strlen(title)*8)/2,11,title,2);
  unsigned len=strlen(name);text(b,(128-len*12)/2,29,name,3);
  char idx[6];digits(idx,v->channel_cursor,2);idx[2]='/';digits(idx+3,v->user_count,2);text(b,2,57,idx,1);
  text(b,32,57,v->channel_delete?"M YES EXIT NO":"M OPEN * DEL EXIT",1);return;
 }
 if(v->diagnostic&&!v->menu&&!v->edit){
  unsigned i=v->tx>=0?(unsigned)v->tx:v->rx>=0?(unsigned)v->rx:v->selected;
  if(i>=3)i=v->selected;
  const TrDisplayRow *r=&v->row[i];char num[12];
  for(unsigned y=8;y<64;y++)pixel(b,19,y);
  for(unsigned j=0;j<3;j++){
   const TrDisplayRow *q=&v->row[j];unsigned y=8+j*18;
   char label[6]={(char)('1'+j),0};text(b,1,y+1,label,1);
   if(q->mode==TR_MEMORY){memcpy(label,q->name,3);label[3]=0;}
   else if(q->mode==TR_DIRECT)strcpy(label,"pv");
   else {label[0]=q->mode==TR_MARINE?'M':q->mode==TR_RIVER?'P':'A';digits(label+1,q->channel,q->channel>99?3:2);}
   text(b,1,y+8,label,1);
   if(q->enabled&&q->signal&&(v->rx==(int)j||v->menu_blink))for(unsigned h=0;h<((unsigned)q->strength+6u)/7u&&h<15u;h++)pixel(b,17,y+16-h);
   if(v->tx==(int)j)text(b,7,y+1,"TX",1);
   else if(v->rx==(int)j)text(b,7,y+1,"RX",1);
   else if(!q->enabled)text(b,4,y+1,"OFF",1);
   else if(q->tone_pending&&q->signal)text(b,8,y+1,"C",1);
   else if(j==v->selected)for(unsigned x=6;x<15;x++)pixel(b,x,y+3);
   if((v->tx==(int)j&&v->menu_blink)||v->rx==(int)j)for(unsigned yy=y;yy<y+17;yy++)for(unsigned x=0;x<19;x++)b[yy/8][x]^=(uint8_t)(1u<<(yy%8));
   for(unsigned x=0;x<19;x++)pixel(b,x,y+17);
  }
  const char *mode=r->mode==TR_DIRECT?"pv":r->mode==TR_MARINE?"MOP":r->mode==TR_RIVER?"PEh":"ABI";
  digits(num,r->hz/1000000,3);num[3]='.';digits(num+4,(r->hz%1000000)/10,5);
  char heading[12];strcpy(heading,mode);
  if(r->mode==TR_MEMORY){memcpy(heading,r->name,9);heading[8]=0;}else if(r->mode!=TR_DIRECT){unsigned w=r->channel>999?4:r->channel>99?3:2;unsigned l=strlen(heading);heading[l++]=' ';digits(heading+l,r->channel,w);}
  unsigned len=strlen(heading),sc=len<=6?4:3;
  text(b,20+(108-len*4*sc)/2,9,heading,sc);
  bool duplex=r->tx_hz&&r->tx_hz!=r->hz;
  if(duplex){
   text(b,21,30,"RX",1);text(b,36,28,num,2);
   digits(num,r->tx_hz/1000000,3);num[3]='.';digits(num+4,(r->tx_hz%1000000)/10,5);
   text(b,21,43,"TX",1);text(b,36,41,num,2);
  }else{
   text(b,20,30,num,3);
   text(b,55,47,r->mod==TR_AM||!r->tx_hz?"RX ONLY":"SIMPLEX",1);
  }
  for(unsigned x=20;x<128;x++)pixel(b,x,55);
  text(b,21,57,r->mod==TR_AM?"AM":r->mod==TR_FMW?"FMW":"FMN",1);
  char sql[]="S0";sql[1]='0'+r->sql_level;text(b,41,57,sql,1);
  if(r->mode==TR_MEMORY){
   for(unsigned k=0;k<2;k++){
    unsigned type=k?r->tx_type:r->rx_type,code=k?r->tx_code:r->rx_code;
    char css[8];css[0]=k?'T':'R';
    if(type==1&&code<50){unsigned n=tr_ctcss_values[code];digits(css+1,n/10,3);css[4]='.';css[5]='0'+n%10;css[6]=0;if(css[1]=='0')memmove(css+1,css+2,5);}
    else if(type>=2&&type<=3&&code<104){unsigned n=tr_dcs_values[code];css[1]='0'+((n>>6)&7);css[2]='0'+((n>>3)&7);css[3]='0'+(n&7);css[4]=type==2?'N':'I';css[5]=0;}
    else strcpy(css+1,"OFF");
    text(b,k?94:61,57,css,1);
   }
  }
  return;
 }
 if(v->menu){
  const char *names[]={"SQL DEFAULT","SQL TYPE","FREQ STEP","AUTO TIME","SYL TIME","TX TIMEOUT","TX POWER","CALIBRATE","CHANNELS","UART"};
  const char *times[]={"SETTLE","WINDOW","HANG","ZERO TIME"};
  const char *norms[]={"RSSI GAIN","RSSI OFFSET","NOISE GAIN","NOISE OFFSET","GLITCH GAIN","GLITCH OFFSET","VOICE GAIN","VOICE OFFSET"};
  const char *name=names[v->menu-1],*value=0;char buf[16],idx[8];int32_t n=0;unsigned width=1;
  bool timing=v->menu==4||v->menu==5,syl=v->menu==5;
  if(v->submenu && timing){name=times[v->submenu-1];unsigned values[]={syl?v->syl_settle_ms:v->settle_ms,syl?v->syl_window_ms:v->window_ms,syl?v->syl_hang_ms:v->auto_hang_ms,syl?v->syl_zero_s:v->auto_zero_s};n=values[v->submenu-1];width=4;}
  else if(v->submenu&&v->menu==8){name=norms[v->norm_item];n=v->norm_item%2?v->norm_offset[v->norm_item/2]:v->norm_gain[v->norm_item/2];width=4;}
  else if(v->menu==10&&v->submenu){name=v->submenu==1?"TELEMETRY":"BAUD RATE";n=v->submenu==1?v->telemetry:v->baud_index;}
  else if(timing||v->menu>=8)value="OPEN";
  else if(v->menu==1)n=v->sql_default;
  else if(v->menu==2)n=v->syl;
  else if(v->menu==3){static const uint32_t steps[]={2500,5000,6250,10000,12500,25000,50000,100000};while(n<7&&steps[n]!=v->step_hz)n++;width=6;}
  else if(v->menu==6){n=v->tot_s;width=3;}
  else if(v->menu==7)n=v->default_power;
  if(v->menu_edit)n=v->menu_value;
  if(v->menu==10&&v->submenu){if(v->submenu==1)value=n?"ON":"OFF";else n=tr_uart_baud((unsigned)n);}
  if(!v->submenu&&v->menu==2)value=n?"SYL":"AUTO";
  if(!v->submenu&&v->menu==7)value=n==2?"HIGH":n==1?"MID":"LOW";
  if(!v->submenu&&v->menu==3){static const uint32_t steps[]={2500,5000,6250,10000,12500,25000,50000,100000};n=steps[n>=0&&n<8?n:0];}
  if(!value){unsigned neg=n<0;unsigned mag=neg?-n:n;
   width=1;for(unsigned z=mag;z>=10;z/=10)width++;if(neg)buf[0]='-';digits(buf+neg,mag,width);value=buf;}
  unsigned len=strlen(name);text(b,(128-len*8)/2,12,name,2);
  len=strlen(value);unsigned scale=len<=8?3:2;unsigned x=(128-len*4*scale)/2;
  if(!v->menu_edit||!v->menu_blink)text(b,x,29,value,scale);
  if(v->menu_edit){for(unsigned x0=8;x0<120;x0++){pixel(b,x0,25);pixel(b,x0,46);}for(unsigned y=25;y<=46;y++){pixel(b,8,y);pixel(b,119,y);}}
  if(v->submenu&&timing)text(b,104,48,v->submenu==4?"S":"MS",1);
  digits(idx,v->submenu?v->submenu:v->menu,2);idx[2]='/';digits(idx+3,v->submenu?(v->menu==10?2:timing?4:8):10,2);
  text(b,2,57,idx,1);text(b,30,57,v->menu_edit?"M OK EXIT CANCEL":"UP/DN M EDIT EXIT",1);
  return;
 }
 for(unsigned i=0;i<3;i++){
 const TrDisplayRow *r=&v->row[i];unsigned y=8+i*18;char slot[]={(char)('A'+i),0};text(b,2,y+4,slot,2);char num[12];
 if(r->mode==TR_MEMORY){text(b,11,y+4,r->name,2);}
 else if(r->mode==TR_DIRECT){text(b,11,y+1,r->mod==TR_AM?"AM":r->mod==TR_FMW?"FMW":"FMN",1);if(r->hz&&r->hz<1000000000u){digits(num,r->hz/1000000,3);num[3]='.';digits(num+4,(r->hz%1000000)/10,5);text(b,11,y+7,num,2);}else text(b,11,y+7,"---",2);}
 else {text(b,11,y+4,r->mode==TR_RIVER?"PEh":r->mode==TR_AVIA?"ABI":"MOP",2);if(r->channel&&r->channel<=9999)digits(num,r->channel,r->channel>999?4:r->channel>99?3:2);else strcpy(num,"--");text(b,36,y+2,num,r->channel>999?2:3);}

 char level[]="S0";level[1]='0'+r->sql_level;text(b,116,y+2,level,1);
 bool tx=v->tx==(int)i,rx=r->enabled&&v->rx==(int)i;
 if(r->enabled&&r->signal&&!rx&&!tx&&v->menu_blink){text(b,85,y+2,r->tone_pending?"C":"SIG",1);for(unsigned k=0;k<4;k++)if(r->strength>k*25u)for(unsigned h=0;h<2+k;h++)pixel(b,99+k*2,y+6-h);}
 if(tx)text(b,87,y+10,"TX",1);else if(rx){text(b,87,y+10,"RX",1);if(r->signal)for(unsigned k=0;k<4;k++)if(r->strength>k*25u)for(unsigned h=0;h<2+k;h++)pixel(b,103+k*3,y+14-h);}else {if(!r->enabled)text(b,87,y+2,"OFF",1);if(r->age>=0&&r->age<60){char age[]="RX 00m";age[3]=(char)('0'+r->age/10);age[4]=(char)('0'+r->age%10);text(b,85,y+10,age,1);}}
 if(v->edit&&v->selected==i){
  for(unsigned yy=y+1;yy<y+17;yy++)for(unsigned x=1;x<127;x++)b[yy/8][x]&=(uint8_t)~(1u<<(yy%8));
  text(b,3,y+2,v->edit==2?"FREQ":"CH",1);
  unsigned n=v->n>8?8:v->n;digits(num,v->digits,n);num[n]='-';num[n+1]=0;text(b,3,y+7,num,2);text(b,85,y+2,"M OK",1);text(b,85,y+10,"EXIT",1);
 }
 if(v->selected==i){for(unsigned x=0;x<128;x++){pixel(b,x,y);pixel(b,x,y+17);}for(unsigned yy=y;yy<y+18;yy++){pixel(b,0,yy);pixel(b,127,yy);}}
 if((tx&&v->menu_blink)||rx)for(unsigned yy=y;yy<y+18;yy++)for(unsigned x=0;x<128;x++)b[yy/8][x]^=(uint8_t)(1u<<(yy%8));
 }
}
void tr_display(uint8_t b[8][128],const TrDisplayView *v){uint8_t *pages[8];for(unsigned i=0;i<8;i++)pages[i]=b[i];render(pages,v);}
void tr_display_split(uint8_t status[128],uint8_t frame[7][128],const TrDisplayView *v){uint8_t *pages[8]={status};for(unsigned i=1;i<8;i++)pages[i]=frame[i-1];render(pages,v);}
void tr_display_view(TrDisplayView *v,const TrState *s,const TrSquelch q[3],uint32_t now,int rx,int tx,unsigned battery){
 memset(v,0,sizeof *v);v->telemetry=s->telemetry;v->baud_index=s->baud_index;v->selected=s->selected;v->sql_default=s->sql_level;v->auto_zero_s=s->auto_zero_s;v->syl_zero_s=s->syl_zero_s;v->syl=s->syl;v->power=s->power;v->rx=rx;v->tx=tx;v->battery=battery>4?4:battery;
 for(unsigned i=0;i<3;i++){const TrSlot *a=&s->slot[i];TrDisplayRow *r=&v->row[i];r->mode=a->mode;r->mod=tr_mod(a);if(a->mode==TR_MEMORY){memcpy(r->name,a->user.name,9);r->rx_type=a->user.rx_type;r->rx_code=a->user.rx_code;r->tx_type=a->user.tx_type;r->tx_code=a->user.tx_code;r->roger=a->user.roger;}r->channel=a->mode<3&&a->channel[a->mode]<s->plans[a->mode].count?s->plans[a->mode].entries[a->channel[a->mode]].number:0;r->hz=a->profile[a->mode].rx_hz;r->tx_hz=a->profile[a->mode].tx_hz;r->sql_level=a->sql;r->enabled=a->rx_enabled;r->age=tr_sq_age(&q[i],now);r->signal=q[i].signal&&now-q[i].last_signal_ms<3000u;r->strength=q[i].strength;}
}
