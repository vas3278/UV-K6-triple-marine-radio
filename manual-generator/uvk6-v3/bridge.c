#include "../../emulator/bridge.c"
/* Host-only V3 profile. No physical RF or GPIO. */
void manual_init(void){sim_init();tr_mic_configure(&s,8,4);}
int manual_menu(void){return rt.keys.menu;}
int manual_submenu(void){return rt.keys.submenu;}
int manual_editor(void){return rt.keys.channel_open;}
int manual_item(void){return rt.keys.channel_editor.item;}
int manual_users(void){return s.user_count;}
int manual_rx(void){TrDisplayView v;tr_runtime_view(&rt,&s,us/1000,4,&v);return v.rx;}
void manual_fixture(void){
 /* Distinct marine simplex channels for synthetic RX and virtual TX only. */
 for(unsigned i=0;i<3;i++){tr_select(&s,i);tr_channel_select(&s,6+i*2);}
 tr_select(&s,0);
}
