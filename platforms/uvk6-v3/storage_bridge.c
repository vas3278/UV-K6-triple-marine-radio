#include "storage_bridge.h"
#include "flash_layout.h"
#include <string.h>
/* An erased sector can be claimed. A nonempty foreign sector is never erased.
 * The ownership tag is outside both record formats and verified before data.
 * An interrupted claim/erase that destroys the tag fails closed. */
static const uint8_t tag[16]={'T','R','I','P','L','E','-','V','3','-','N','O','R',1,0x53,0xa7};
static const uint32_t bases[4]={TR_V3_SETTINGS_A,TR_V3_SETTINGS_B,TR_V3_USERS_A,TR_V3_USERS_B};
static unsigned bank_at(uint32_t a){for(unsigned i=0;i<4;i++)if(a>=bases[i]&&a-bases[i]<TR_V3_SECTOR)return i;return 4;}
static bool is_owned(TrV3Storage *b,unsigned i){
 uint8_t t[sizeof tag];return b->io.read(b->io.ctx,bases[i]+TR_V3_SECTOR-sizeof tag,t,sizeof t)&&!memcmp(t,tag,sizeof t);
}
static bool blank(TrV3Storage *b,uint32_t a){
 uint8_t t[32];
 for(unsigned off=0;off<TR_V3_SECTOR;off+=sizeof t){
  if(!b->io.read(b->io.ctx,a+off,t,sizeof t))return false;
  for(unsigned j=0;j<sizeof t;j++)if(t[j]!=255u)return false;
 }
 return true;
}
static bool program(TrV3Storage *b,uint32_t a,const uint8_t *p,unsigned n){
 uint8_t check[32];
 if(n>sizeof check||!tr_v3_flash_range(a,n)||n>256u-a%256u)return false;
 return b->io.program(b->io.ctx,a,p,n)&&b->io.read(b->io.ctx,a,check,n)&&!memcmp(p,check,n);
}
static bool program_span(TrV3Storage *b,uint32_t a,const uint8_t *p,unsigned n){
 while(n){unsigned k=n>32u?32u:n;unsigned left=256u-a%256u;if(k>left)k=left;if(!program(b,a,p,k))return false;a+=k;p+=k;n-=k;}return true;
}
static bool prepare(TrV3Storage *b,unsigned i){
 uint32_t a=bases[i];
 if(is_owned(b,i)){
  b->owned&=(uint8_t)~(1u<<i);
  if(!b->io.erase(b->io.ctx,a)||!blank(b,a))return false;
 }else if(!blank(b,a)){
  if(!(b->available&(1u<<i))||!b->io.erase(b->io.ctx,a)||!blank(b,a))return false;
 }
 if(!program(b,a+TR_V3_SECTOR-sizeof tag,tag,sizeof tag))return false;
 b->owned|=1u<<i;return true;
}
static void rd(void *ctx,uint32_t a,uint8_t *p,unsigned n){
 TrV3Storage *b=ctx;unsigned i=bank_at(a);
 if(i>=4||!tr_v3_flash_range(a,n)||!(b->owned&(1u<<i))){memset(p,255,n);return;}
 if(!b->io.read(b->io.ctx,a,p,n)){memset(p,255,n);b->failed=true;}
}
static void wr(void *ctx,uint32_t a,const uint8_t *p){TrV3Storage *b=ctx;(void)a;(void)p;b->failed=true;}
bool tr_v3_storage_init(TrV3Storage *b,const TrNorIO *io){
 if(!b||!io||!io->read)return false;
 memset(b,0,sizeof *b);b->io=*io;
 for(unsigned i=0;i<4;i++){
  if(is_owned(b,i)){b->owned|=1u<<i;b->available|=1u<<i;}
  else if(blank(b,bases[i]))b->available|=1u<<i;
 }
 b->store=(TrStorage){.ctx=b,.read=rd,.write8=wr,.rx_addr={TR_V3_SETTINGS_A,TR_V3_SETTINGS_B},.user_addr={TR_V3_USERS_A,TR_V3_USERS_B}};
 return true;
}
_Static_assert(TR_USER_BANK_SIZE<=TR_V3_SECTOR-sizeof tag,"user bank overlaps owner tag");
bool tr_v3_storage_save(TrV3Storage *b,TrState *s,bool users){
 if(!b||!s||!b->io.erase||!b->io.program||s->user_count>TR_USER_MAX)return false;
 unsigned bank=(users?b->store.user_bank:b->store.store_bank)^1u;
 unsigned offset=users?2u:0u;
 unsigned i=bank+offset;
 /* On first use there is no committed active record to protect. Prefer
  * the alternate blank bank if the nominal destination contains foreign data. */
 if(!(b->available&(1u<<i))){
  if((users?b->store.user_seq:b->store.store_seq)!=0u)return false;
  bank^=1u;i=bank+offset;
  if(!(b->available&(1u<<i)))return false;
 }
 uint32_t a=bases[i];
 if(!prepare(b,i))return false;
 if(users){
  uint8_t h[32]={0},rec[24];tr_store_put(h,4,0x37525355u);tr_store_put(h+4,4,b->store.user_seq+1u);h[8]=s->user_count;
  for(unsigned j=0;j<TR_COUNT;j++)h[9+j]=s->slot[j].mode==TR_MEMORY?s->slot[j].user_index:255;
  uint32_t crc=tr_user_crc_add(~0u,h+4,24);
  for(unsigned j=0;j<h[8];j++){tr_user_encode(rec,&s->users[j]);crc=tr_user_crc_add(crc,rec,24);if(!program_span(b,a+32+j*24,rec,24))return false;}
  tr_store_put(h+28,4,~crc);
  if(!program_span(b,a+8,h+8,24)||!program(b,a,h,8))return false;
  b->store.user_bank=bank;b->store.user_seq++;
 }else{
  uint8_t rec[64];tr_store_encode(rec,s,b->store.store_seq+1u);
  if(!program_span(b,a+8,rec+8,56)||!program(b,a,rec,8))return false;
  b->store.store_bank=bank;b->store.store_seq++;
 }
 return true;
}

/* Boot repair is intentionally limited to sectors already owned or fully erased.
 * Unknown nonempty sectors are not evidence of ownership. Never erase them.
 * Both settings and channels are restored independently; the last valid bank
 * is retained until the new bank has been programmed and verified. */
bool tr_v3_storage_recover(TrV3Storage *b,TrState *s){
 if(!b||!s||!b->io.erase||!b->io.program)return false;
 uint8_t rec[64],hdr[32];unsigned valid=0;
 for(unsigned i=0;i<2;i++){
  rd(b,bases[i],rec,sizeof rec);
  if(tr_store_decode(rec,s))valid|=1u<<i;
 }
 tr_storage_store_load(&b->store,s);
 for(unsigned i=0;i<2;i++)if(tr_storage_user_check(&b->store,i,hdr))valid|=4u<<i;
 tr_storage_user_load(&b->store,s);
 if(b->failed)return false;
 bool ok=true;
 for(unsigned kind=0;kind<2;kind++){
  unsigned pair=(valid>>(2*kind))&3u;
  if(pair==3)continue;
  unsigned attempts=pair?1:2;
  for(unsigned j=0;j<attempts;j++){
   if(!tr_v3_storage_save(b,s,kind!=0)){ok=false;break;}
  }
 }
 return ok;
}
