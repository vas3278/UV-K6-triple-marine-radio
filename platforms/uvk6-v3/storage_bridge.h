#ifndef TR_V3_STORAGE_BRIDGE_H
#define TR_V3_STORAGE_BRIDGE_H
#include "nor_store.h"
#include "../../triple/storage.h"
#include "../../triple/user_store.h"
typedef struct {
 TrStorage store;
 TrNorIO io;
 uint32_t base;
 bool failed;
#if !defined(TR_V3_STANDALONE) || defined(TR_V3_VERIFIED_FLASH_LAYOUT)
 uint8_t image[TR_USER_BANK_SIZE];
#endif
} TrV3Storage;
bool tr_v3_storage_init(TrV3Storage *,const TrNorIO *);
bool tr_v3_storage_save(TrV3Storage *,TrState *,bool users);
#endif
