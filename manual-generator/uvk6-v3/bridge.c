#include "../../emulator/bridge.c"
/* Host-only V3 profile. No physical RF or GPIO. */
void manual_init(void){sim_init();tr_mic_configure(&s,8,4);}
int manual_menu(void){return rt.keys.menu;}
int manual_submenu(void){return rt.keys.submenu;}
