#include "storage_bridge.h"
#include "flash_layout.h"
#include <string.h>
static void rd(void *ctx,uint32_t a,uint8_t *p,unsigned n){
 TrV3Storage *b=ctx;
#if !defined(TR_V3_STANDALONE) || defined(TR_V3_VERIFIED_FLASH_LAYOUT)
 if(b->base&&a>=b->base&&a-b->base<=sizeof b->image&&n<=sizeof b->image-(a-b->base)){memcpy(p,b->image+a-b->base,n);return;}
#endif
 if(!tr_v3_flash_range(a,n)||!b->io.read(b->io.ctx,a,p,n)){memset(p,255,n);b->failed=true;}
}
static void wr(void *ctx,uint32_t a,const uint8_t *p){
 TrV3Storage *b=ctx;
#if defined(TR_V3_STANDALONE) && !defined(TR_V3_VERIFIED_FLASH_LAYOUT)
 (void)a;(void)p;b->failed=true;
#else
 if(!b->base||a<b->base||a-b->base>sizeof b->image-8){b->failed=true;return;}
 memcpy(b->image+a-b->base,p,8);
#endif
}
bool tr_v3_storage_init(TrV3Storage *b,const TrNorIO *io){
 if(!b||!io||!io->read)return false;
 memset(b,0,sizeof *b);b->io=*io;
 b->store=(TrStorage){.ctx=b,.read=rd,.write8=wr,.rx_addr={TR_V3_SETTINGS_A,TR_V3_SETTINGS_B},.user_addr={TR_V3_USERS_A,TR_V3_USERS_B}};
 return true;
}
bool tr_v3_storage_save(TrV3Storage *b,TrState *s,bool users){
#if defined(TR_V3_STANDALONE) && !defined(TR_V3_VERIFIED_FLASH_LAYOUT)
 (void)b;(void)s;(void)users;return false;
#else
 if(!b||!s||!b->io.erase||!b->io.program||b->base||s->user_count>TR_USER_MAX)return false;
 TrStorage old=b->store;
 b->base=users?old.user_addr[old.user_bank^1u]:old.rx_addr[old.store_bank^1u];
 b->failed=false;memset(b->image,255,sizeof b->image);
 bool ok=users?tr_storage_user_save(&b->store,s):tr_storage_store_save(&b->store,s);
 unsigned n=users?32u+24u*s->user_count:64u;
 ok=ok&&!b->failed&&tr_v3_nor_commit(&b->io,b->base,b->image,n);
 b->base=0;if(!ok)b->store=old;
 return ok;
#endif
}
