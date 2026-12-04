#include "bsp_startup.h"
#define CRM 0x40023800u
static uint32_t rd(const bsp_mmio *m,uint32_t a){return m->read(m->ctx,a);}
static void wr(const bsp_mmio *m,uint32_t a,uint32_t v){m->write(m->ctx,a,v);}
static uint32_t locked(const bsp_mmio *m,uint32_t a){uint32_t x=rd(m,a);return (x&0x10000u)?x&0xffffu:0;}
bsp_result bsp_startup_prepare(const bsp_mmio *m,const bsp_cpu_identity *cpu,bsp_identity *id){
 if(!m||!m->read||!m->write||!cpu||!id)return BSP_IO;
 *id=(bsp_identity){.pid=cpu->pid,.series=cpu->series,.flash_kib=cpu->flash_kib,.ipsr=cpu->ipsr,.control=cpu->control};
 bsp_result e=bsp_guard(id);if(e!=BSP_OK)return e;
 /* Caller has masked IRQ before entry; ICTR bounds all implemented banks. */
 unsigned banks=(rd(m,0xe000e004u)&15u)+1u;
 if(banks>8)return BSP_CONTEXT;
 wr(m,0xe000e010u,0);wr(m,0xe000e014u,0);wr(m,0xe000e018u,0);
 for(unsigned i=0;i<banks;i++){wr(m,0xe000e180u+4*i,0xffffffffu);wr(m,0xe000e280u+4*i,0xffffffffu);}
 wr(m,0xe000ed04u,0x0a000000u);
 wr(m,0xe000ed08u,0x08002800u);
 wr(m,0xe000ed10u,rd(m,0xe000ed10u)&~6u);
 if(bsp_mmio_stop_masters(m))return BSP_IO;
 id->lexten=rd(m,CRM+0x70)&1u;
 if(id->lexten)return BSP_LEXT;
 wr(m,CRM+0x30,rd(m,CRM+0x30)|0x27u);
 if((rd(m,CRM+0x30)&0x27u)!=0x27u)return BSP_IO;
 id->locks_a=locked(m,0x4002001cu);id->locks_b=locked(m,0x4002041cu);
 id->locks_c=locked(m,0x4002081cu);id->locks_f=locked(m,0x4002141cu);
 return bsp_guard(id);
}
