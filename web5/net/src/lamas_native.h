/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Approved vertical-panel artwork, encoded separately from the kernel.
 * Read-only resource pages; no heap, file writes, or fabricated app launches.
 */
struct Lamas {u32 magic,visible,selected,old,phase,animating,last_tick,frames,option,buttons,ready,full_draws,action,console;u32 queued,defer_action,error,clock_kind;u64 frequency,start,deadline,last_present;u32 progress,presented,dropped,max_gap_us;u64 cache;u32 completed_us,sequence;u64 next_deadline;u32 clock_method,frame_index;u64 sample_time;u32 last_frames,last_dropped;};
_Static_assert(sizeof(struct Ui82)<=1792,"panel state must not overlap Ui82");
_Static_assert(sizeof(struct Lamas)<=256,"panel state fits existing UI page");
#define LM ((volatile struct Lamas *)((u64)u81()+3840))
#define LA ((const u8 *)0x402000ull)
static void desktop81(u32 show);
static void lamas_open_console(void);
static void monitor_open(void);
static void browser_open(void);
static const char lama_names[10][22]={"IA","Archivos","Internet","Aplicaciones","Herramientas","Configuración","Red","Multimedia","Juegos","Salir"};
static const u8 lama_counts[10]={3,3,12,3,3,3,3,3,2,3};
static const uint16_t lama_edges[11]={0,34,69,111,145,175,206,236,267,298,336};
static const char lama_options[10][12][24]={
 {"Asistente","Investigación","Automatización"},
 {"Explorar","Organizar","Buscar"},
 {"Buscar","Navegar","Marcadores","Historial","Descargas","Extensiones","Correo web","Vídeos","Compras","Mapas","Servicios online","Configuración"},
 {"Programas","Juegos","Utilidades"},
 {"Consola","Monitor CPU/RAM","Diagnóstico"},
 {"Sistema","Dispositivos","Personalización"},
 {"Conexiones","Dispositivos","Seguridad"},
 {"Imágenes","Vídeo","Audio"},
 {"Biblioteca","Emuladores"},
 {"Volver a Inicio","Reiniciar","Apagar"}
};
static u32 lama_left(u32 i){return lama_edges[i]*S->width/336;}
#pragma clang attribute push (__attribute__((minsize)), apply_to=function)
#define LAMA_W 670u
#define LAMA_H 449u
static u32 lama_rgb(u32 x,u32 y){u32 bit=(y*LAMA_W+x)*6,at=80704+(bit>>3),index=(((u32)LA[at]|((u32)LA[at+1]<<8))>>(bit&7))&63;return ((const u32 *)(LA+64))[((y>>5)*21+(x>>5))*64+index];}
static u32 lama_pixel(u32 x,u32 y,u32 dim){
 u32 sx=x*(LAMA_W-1)*256/(S->width-1),sy=y*(LAMA_H-1)*256/(S->height-1),ix=sx>>8,iy=sy>>8,nx=ix+1<LAMA_W?ix+1:ix,ny=iy+1<LAMA_H?iy+1:iy;
 u32 c=mix82(mix82(lama_rgb(ix,iy),lama_rgb(nx,iy),sx&255),mix82(lama_rgb(ix,ny),lama_rgb(nx,ny),sx&255),sy&255);if(dim)c=mix82(0,c,140);return pack(c);
}
static int lama_prepare(void){
 if(*(const u64 *)LA!=0x32415441444d414cull||*(const u32 *)(LA+8)!=306328||*(const u32 *)(LA+12)!=LAMA_W||*(const u32 *)(LA+16)!=LAMA_H||*(const u32 *)(LA+32)!=80704)return 0;LM->ready=1;return 1;
}
static u32 lama_font(void){return S->width>=2560?2:S->width>=1600?1:0;}
static void lama_text(u32 x,u32 y,u32 width,const char *s,u32 font,u32 color){u32 end=x+width;while(*s){u8 c=code81(&s);u32 advance=font82_glyph[font][c].advance;if(x+advance>end)break;glyph82(x,y,c,font,color);x+=advance;}}
static void lama_labels(u32 id){
 static const u8 title_top[10]={42,46,48,48,53,57,60,61,65,66};
 u32 l=lama_left(id)+4,right=lama_left(id+1)-4,font=lama_font(),y=title_top[id]*S->height/449,row=font==2?28:font==1?22:18,head=S->height*16/449+2;
 for(u32 yy=y;yy<y+head;yy++)for(u32 x=l;x<right;x++)store68(x,yy,pack(0x071a27));
 lama_text(l,y+(head>row?(head-row)/2:0),right-l,lama_names[id],font,0xd2f4ff);
 y=S->height*74/100;for(u32 yy=y-2;yy<S->height*85/100;yy++)for(u32 x=l;x<right;x++)store68(x,yy,pack(0x06121c));
 for(u32 i=0;i<lama_counts[id]&&i<3;i++)lama_text(l,y+i*row,right-l,lama_options[id][i],font,0xc2dce9);
}
static void lama_base(u32 x0,u32 x1){for(u32 y=0;y<S->height;y++)for(u32 x=x0;x<x1;x++)store68(x,y,lama_pixel(x,y,0));for(u32 i=0;i<10;i++)if(lama_left(i)<x1&&lama_left(i+1)>x0)lama_labels(i);if(x0==0&&x1==S->width){u32 top=S->height*94/100;for(u32 y=top;y<S->height;y++)for(u32 x=0;x<S->width;x++)store68(x,y,pack(0x031724));circle82(24,(int32_t)(top+(S->height-top)/2),10,0x20cfff,255,0);text82(44,top+(S->height-top)/2-10,"SYSTEM AI",1,0xd2f4ff);text82(S->width-190,top+(S->height-top)/2-8,"F1 Inicio | F4 Lamas",0,0xc2dce9);}}
#pragma clang attribute pop
static void lama_border(u32 x0,u32 x1,u32 y0,u32 y1,u32 color){
 for(u32 x=x0;x<x1;x++){put82((int32_t)x,(int32_t)y0,color);put82((int32_t)x,(int32_t)y1,color);}
 for(u32 y=y0;y<y1;y++){put82((int32_t)x0,(int32_t)y,color);put82((int32_t)(x1-1),(int32_t)y,color);}
}
static void lama_card(u32 id,u32 phase){
 u32 left=lama_left(id),right=lama_left(id+1),width=right-left,top=S->height/40,bottom=S->height*85/100;
 for(u32 y=top;y<bottom;y++)for(u32 x=left;x<right;x++)store68(x,y,pack(0x07101b));
 u32 openness=phase<=6?6-phase:phase-6,span=width*openness/6;if(span<2)span=2;u32 x0=left+(width-span)/2,x1=x0+span;
 for(u32 y=top;y<bottom;y++)for(u32 x=x0;x<x1;x++){
  u32 sx=left+(x-x0)*width/span;store68(x,y,phase>6&&y>S->height*9/100?pack(0x041b2c):lama_pixel(sx,y,0));
 }
 if(phase>6){lama_border(x0,x1,top,bottom,0x19cfff);if(phase<11)return;
  lama_text(x0+4,S->height*12/100,x1-x0-8,lama_names[id],lama_font(),0x8cecff);
  u32 row=S->height*52/1000,y0=S->height*18/100;
  for(u32 i=0;i<lama_counts[id];i++){u32 y=y0+i*row;if(y+row>=bottom)break;
   if(i==LM->option){for(u32 yy=y-3;yy<y+21&&yy<bottom;yy++)for(u32 xx=x0+2;xx+2<x1;xx++)store68(xx,yy,pack(0x064f70));}
   lama_text(x0+4,y,x1-x0-8,lama_options[id][i],lama_font(),i==LM->option?0xffffff:0xc2dce9);
  }
 }
}
static const int16_t lama_cosine[257]={32767,32765,32757,32745,32728,32705,32678,32646,32609,32567,32521,32469,32412,32351,32285,32213,32137,32057,31971,31880,31785,31685,31580,31470,31356,31237,31113,30985,30852,30714,30571,30424,30273,30117,29956,29791,29621,29447,29268,29085,28898,28706,28510,28310,28105,27896,27683,27466,27245,27019,26790,26556,26319,26077,25832,25582,25329,25072,24811,24547,24279,24007,23731,23452,23170,22884,22594,22301,22005,21705,21403,21096,20787,20475,20159,19841,19519,19195,18868,18537,18204,17869,17530,17189,16846,16499,16151,15800,15446,15090,14732,14372,14010,13645,13279,12910,12539,12167,11793,11417,11039,10659,10278,9896,9512,9126,8739,8351,7962,7571,7179,6786,6393,5998,5602,5205,4808,4410,4011,3612,3212,2811,2410,2009,1608,1206,804,402,0,-402,-804,-1206,-1608,-2009,-2410,-2811,-3212,-3612,-4011,-4410,-4808,-5205,-5602,-5998,-6393,-6786,-7179,-7571,-7962,-8351,-8739,-9126,-9512,-9896,-10278,-10659,-11039,-11417,-11793,-12167,-12539,-12910,-13279,-13645,-14010,-14372,-14732,-15090,-15446,-15800,-16151,-16499,-16846,-17189,-17530,-17869,-18204,-18537,-18868,-19195,-19519,-19841,-20159,-20475,-20787,-21096,-21403,-21705,-22005,-22301,-22594,-22884,-23170,-23452,-23731,-24007,-24279,-24547,-24811,-25072,-25329,-25582,-25832,-26077,-26319,-26556,-26790,-27019,-27245,-27466,-27683,-27896,-28105,-28310,-28510,-28706,-28898,-29085,-29268,-29447,-29621,-29791,-29956,-30117,-30273,-30424,-30571,-30714,-30852,-30985,-31113,-31237,-31356,-31470,-31580,-31685,-31785,-31880,-31971,-32057,-32137,-32213,-32285,-32351,-32412,-32469,-32521,-32567,-32609,-32646,-32678,-32705,-32728,-32745,-32757,-32765,-32767};
#include "lamas_motion.h"
static void lamas_draw(void){
 if(!S->ready)return;hide69();if(!lama_prepare()){show69();return;}lama_clock();
 if(lama_cache_prepare()){volatile struct LamaCache *c=lama_cache();frame_blit(0,0,S->width,S->height,(const u32 *)c->front,S->width);lama_refresh(LM->selected);u32 left=lama_left(LM->selected),top=S->height/40;frame_blit(left,top,lama_left(LM->selected+1)-left,S->height*85/100-top,(const u32 *)c->back+(u64)top*S->width+left,S->width);}
 else{LM->error=1;lama_base(0,S->width);lama_card(LM->selected,12);}LM->full_draws++;show69();__asm__ volatile("sfence":::"memory");
}
static void lama_select(u32 id){
 if(id>=10)return;if(LM->animating){LM->queued=id;return;}if(id==LM->selected)return;
 LM->old=LM->selected;LM->selected=id;LM->option=0;LM->queued=10;LM->defer_action=0;
 if(u82()->reduce_motion||!LM->cache||!lama_clock()){LM->phase=12;LM->progress=65536;LM->animating=0;LAMA_POLL=0;lamas_draw();return;}
 lama_refresh(id);LM->start=lama_tsc();LM->deadline=LM->start+LM->frequency*2;LM->animating=1;LM->progress=0;LM->phase=0;LM->presented=LM->dropped=LM->max_gap_us=LM->frame_index=0;LM->last_present=0;LM->sequence++;lama_present(0,LM->start);LM->next_deadline=LM->start+LM->frequency/60;LAMA_POLL=1;
}
static void lama_action(void){
 u32 id=LM->selected,opt=LM->option;LM->action++;
 if(id==0||(id==9&&opt==0)){desktop81(0);return;}
 if(id==2&&(opt==0||opt==1)){browser_open();return;}
 if(id==4){if(opt==1)monitor_open();else lamas_open_console();return;}
 hide69();u32 y=S->height*89/100;
 for(u32 yy=y-3;yy<y+23;yy++)for(u32 x=0;x<S->width;x++)store68(x,yy,pack(0x07101b));
 text82(18,y,"Módulo pendiente. Herramientas abre la consola; F1 vuelve a Inicio.",0,0xb9deef);show69();
}
static u32 lamas_key(u32 key){
 if(!lamas_active())return 0;u32 target=LM->queued<10?LM->queued:LM->selected;
 if(key==9||key==257)lama_select((target+1)%10);
 else if(key==256)lama_select((target+9)%10);
 else if(key==261||key==262){LM->option=key==261?(LM->option?LM->option-1:lama_counts[LM->selected]-1):(LM->option+1)%lama_counts[LM->selected];if(!LM->animating)lama_static();}
 else if(key==13){if(LM->animating)LM->defer_action=1;else lama_action();}else if(key==27)desktop81(0);return 1;
}
static void lamas_tick(void){
 if(!lamas_active()||!LM->ready){LAMA_POLL=0;return;}u32 buttons=*(volatile u32 *)0x6141c,down=(buttons&1)&&!(LM->buttons&1);LM->buttons=buttons;
 if(down&&C69->mouse_ready){u32 x=C69->x,y=C69->y;if(y<S->height*85/100)for(u32 i=0;i<10;i++)if(x>=lama_left(i)&&x<lama_left(i+1)){
  if(i!=LM->selected)lama_select(i);else if(y>=S->height*18/100){u32 row=(y-S->height*18/100)/(S->height*52/1000);if(row<lama_counts[i]){LM->option=row;if(LM->animating)LM->defer_action=1;else lama_action();}}break;
 }}
 if(!LM->animating){LAMA_POLL=0;return;}u64 now=lama_tsc(),elapsed=now-LM->start,duration=LM->frequency*2;
 if(elapsed>=duration){lama_refresh(LM->selected);lama_present(65536,LM->deadline);LM->last_frames=LM->presented;LM->last_dropped=LM->dropped;LM->animating=0;LM->completed_us=(u32)((lama_tsc()-LM->start)*1000000/LM->frequency);LAMA_POLL=0;u32 queued=LM->queued;LM->queued=10;if(queued<10&&queued!=LM->selected){lama_select(queued);return;}if(LM->defer_action){LM->defer_action=0;lama_action();}return;}
 u32 frame=(u32)(elapsed*60/LM->frequency);if(frame!=LM->frame_index){if(frame>LM->frame_index+1)LM->dropped+=frame-LM->frame_index-1;LM->frame_index=frame;lama_present(lama_progress(elapsed,duration),now);}
 LM->next_deadline=LM->start+(u64)(frame+1)*LM->frequency/60;now=lama_tsc();LAMA_POLL=LM->next_deadline>now&&LM->next_deadline-now>LM->frequency/100?2:1;
}
