#ifndef TR_V3_FLASH_LAYOUT_H
#define TR_V3_FLASH_LAYOUT_H
#include <stdint.h>
#include <stdbool.h>
#define TR_V3_SECTOR 4096u
/* Dedicated Triple bank-0 sectors; hardware ownership checked before writes. */
#define TR_V3_SETTINGS_A 0x00B000u
#define TR_V3_SETTINGS_B 0x00C000u
#define TR_V3_USERS_A 0x00D000u
#define TR_V3_USERS_B 0x00E000u
static inline bool tr_v3_flash_range(uint32_t a,uint32_t n){
 const uint32_t bases[]={TR_V3_SETTINGS_A,TR_V3_SETTINGS_B,TR_V3_USERS_A,TR_V3_USERS_B};
 if(!n||n>TR_V3_SECTOR)return false;
 for(unsigned i=0;i<4;i++)if(a>=bases[i]&&a-bases[i]<=TR_V3_SECTOR-n)return true;
 return false;
}
#endif
