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
 uint8_t image[TR_USER_BANK_SIZE];
} TrV3Storage;
bool tr_v3_storage_init(TrV3Storage *,const TrNorIO *);
bool tr_v3_storage_save(TrV3Storage *,TrState *,bool users);
#endif
