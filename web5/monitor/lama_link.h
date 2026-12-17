/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Links lama options, Inicio's help and Inicio's box to modules without changing the kernel.
 * MONDAT.BIN runs once a second; when it sees the kernel has done one of these, it leaves the command
 * in the console's own line and presses Enter, so no other screen is ever drawn on the way. It writes
 * only the page flags, that line, the sentences it replaces and the key ring. Offsets: struct Lamas,
 * frame/src/lamas_native.h, and struct Ui81. The line and its length: frame/src/ui81_internal.h. */
#include "../frame/include/ui81.h"
#include "../frame/include/frame68.h"
#include "../frame/include/cursor69.h"
#include "../frame/include/e1000_43.h"
#include "../js/jsmapa.h"
#define LAMAS_OFFSET 3840u
#define LAMAS_MAGIC 0x31414d4cu
enum {LM_MAGIC=0,LM_VISIBLE=1,LM_SELECTED=2,LM_ANIMATING=5,LM_OPTION=8,LM_ACTION=12,LM_CONSOLE=13};
#define LAMA_IA 0u
#define LAMA_ARCHIVOS 1u
#define LAMA_APLICACIONES 3u
#define LAMA_SALIR 9u
#define KEY_ENTER 0x1cu
#define KEY_RELEASE 0x80u
#define CONSOLE_LENGTH ((volatile u32 *)0x61018)
#define CONSOLE_LINE ((volatile char *)0x61080)
#define LAMA_JUEGOS 8u
struct LamaSeen {u32 on,action,ia,requests,calm,scale,contrast,named,net,idle,k,ms,bt,rq,tb_seen,tb_btn,tb_x,tb_y;u64 tb_pk,tb_mv,tb_rx,tb_ry,tb_seq;u32 ev_seq,ev_btn,navgo;};
/* New names for lama options, asked for by the user on 2026-11-10. The names live in the kernel's
 * read-only text (frame/src/lamas_native.h, lama_options[10][12][24], VA 0x291ff0 in WEB9/WEB12):
 * once per boot each slot is checked against its old name and only then rewritten, with the
 * processor's write protection (CR0.WP) lifted for those few stores and interrupts closed. A kernel
 * with other names is left alone. Nothing on disk changes. */
#define LAMA_OPTIONS_VA 0x291ff0ull
struct LamaName {u8 lama,option;char old[12],now[24];};
static const struct LamaName LAMA_NAMES[]={
 {3,1,"Juegos","Calculadora"},{3,2,"Utilidades","Editor de texto"},
 {8,0,"Biblioteca","Damas"},{8,1,"Emuladores","Ajedrez"},
};
#define LAMA_NAME_COUNT (sizeof(LAMA_NAMES)/sizeof(LAMA_NAMES[0]))
static volatile char *lama_slot(u32 lama,u32 option){return (volatile char *)(LAMA_OPTIONS_VA+(u64)lama*12*24+(u64)option*24);}
static int slot_is(u32 lama,u32 option,const char *t){volatile char *s=lama_slot(lama,option);u32 i=0;for(;t[i];i++)if(s[i]!=t[i])return 0;for(;i<24;i++)if(s[i])return 0;return 1;}
/* The browser bar's "+  X" (kernel rodata, the same in WEB9..WEB13) becomes "-+ X": the "-" minimizes (NAV.BIN), far from the X. */
#define BAR_TEXT_VA 0x276909ull
static void bar_rename(void){
 volatile char *s=(volatile char *)BAR_TEXT_VA;const char *old="+  X",*now="-+ X";for(u32 i=0;i<5;i++)if(s[i]!=old[i])return;
 u64 flags,cr0;__asm__ volatile("pushfq\npopq %0\ncli\nmovq %%cr0,%1":"=r"(flags),"=r"(cr0)::"memory");
 __asm__ volatile("movq %0,%%cr0"::"r"(cr0&~(1ull<<16)):"memory");for(u32 i=0;i<4;i++)s[i]=now[i];
 __asm__ volatile("movq %0,%%cr0\npushq %1\npopfq"::"r"(cr0),"r"(flags):"memory","cc");
}
/* Internet > Navegar says so while the browser is minimized: it brings that same browser back. */
static void nav_label(int minimized){
 static const char NAVEGAR[]="Navegar",VOLVER[]="Volver al navegador";
 const char *want=minimized?VOLVER:NAVEGAR,*other=minimized?NAVEGAR:VOLVER;
 if(slot_is(2,1,want)||!slot_is(2,1,other))return;
 volatile char *s=lama_slot(2,1);u64 flags,cr0;__asm__ volatile("pushfq\npopq %0\ncli\nmovq %%cr0,%1":"=r"(flags),"=r"(cr0)::"memory");
 __asm__ volatile("movq %0,%%cr0"::"r"(cr0&~(1ull<<16)):"memory");u32 i=0;for(;want[i];i++)s[i]=want[i];for(;i<24;i++)s[i]=0;
 __asm__ volatile("movq %0,%%cr0\npushq %1\npopfq"::"r"(cr0),"r"(flags):"memory","cc");
}
static void lama_rename(void){
 /* All or nothing: the table must be the one these offsets were read from. */
 if(!slot_is(3,0,"Programas"))return;
 for(u32 k=0;k<LAMA_NAME_COUNT;k++){const struct LamaName *n=&LAMA_NAMES[k];if(!slot_is(n->lama,n->option,n->old))return;}
 u64 flags,cr0;__asm__ volatile("pushfq\npopq %0\ncli\nmovq %%cr0,%1":"=r"(flags),"=r"(cr0)::"memory");
 __asm__ volatile("movq %0,%%cr0"::"r"(cr0&~(1ull<<16)):"memory");
 for(u32 k=0;k<LAMA_NAME_COUNT;k++){const struct LamaName *n=&LAMA_NAMES[k];volatile char *s=lama_slot(n->lama,n->option);for(u32 i=0;i<24;i++)s[i]=n->now[i];}
 __asm__ volatile("movq %0,%%cr0\npushq %1\npopfq"::"r"(cr0),"r"(flags):"memory","cc");
}
#define CALM_SECONDS 5u
_Static_assert(IA_PICTURE_VA+IA_PICTURE_BYTES==BIG_KVA+BIG_BYTES,"the picture closes the shared region");
/* The kernel's browser slot (frame/src/browser_state.h): owner at +24. */
#define BROW_OWNER ((volatile u32 *)(*(volatile u64 *)0x9598ull?*(volatile u64 *)0x9598ull+24:0))
static void lama_run(volatile struct Ui81 *u,volatile u32 *m,const char *line){
 /* A minimized browser would take the Enter typed here: parked until the lamas or Inicio come back. */
 {volatile struct NavShared *s=(void *)JS_KVA(JS_NAV_OFF);volatile u32 *o=BROW_OWNER;
  if(o&&*o&&s->magic==NAV_MAGIC&&s->minimized&&!s->parked){s->owner=*o;*o=0;s->parked=1;}}
 u->home=0;if(m[LM_MAGIC]==LAMAS_MAGIC){m[LM_VISIBLE]=0;m[LM_CONSOLE]=1;}
 u32 n=0;for(;line[n];n++)CONSOLE_LINE[n]=line[n];CONSOLE_LINE[n]=0;*CONSOLE_LENGTH=n;
 volatile u32 *head=(void *)0x6101c,*tail=(void *)0x61020;volatile u8 *ring=(void *)0x61100;*tail=*head;
 ring[*head]=KEY_ENTER;*head=(*head+1)&63;ring[*head]=KEY_ENTER|KEY_RELEASE;*head=(*head+1)&63;
}
/* The kernel's help is this fixed sentence. */
static int help_asked(const volatile char *r){const char *t="Cuenta tu objetivo.";for(u32 i=0;t[i];i++)if(r[i]!=t[i])return 0;return 1;}
static int picture_take(u32 state){
 const volatile struct Frame68Info *f=(const void *)SYSAI_FRAME68_ADDRESS;if(!f->ready||(u64)f->pitch*f->height>IA_PICTURE_BYTES)return 0;
 const u8 *from=(const void *)f->virt;u8 *to=(void *)IA_PICTURE_VA;u64 c=(u64)f->pitch*f->height;__asm__ volatile("rep movsb":"+D"(to),"+S"(from),"+c"(c)::"memory");
 *(volatile u32 *)IA_PICTURE_STATE_VA=state;return 1;
}
/* Inicio is photographed once it has been quiet for a few seconds, and again if its look changes. */
static void picture_watch(volatile struct Ui81 *u,struct LamaSeen *seen){
 volatile u32 *state=(volatile u32 *)IA_PICTURE_STATE_VA;
 if(u->scale!=seen->scale||u->contrast!=seen->contrast){seen->scale=u->scale;seen->contrast=u->contrast;*state=PICTURE_NONE;seen->calm=0;}
 if(*state==PICTURE_CLEAN)return;
 if(!u->home||u->length||u->pending){seen->calm=0;return;}
 if(++seen->calm>=CALM_SECONDS)picture_take(PICTURE_CLEAN);
}
/* A request sent from the Inicio box goes to the AI: the kernel counts it and keeps the text. */
static int inicio_watch(volatile struct Ui81 *u,volatile u32 *m,struct LamaSeen *seen){
 if(u->home&&help_asked(u->response)){u->response[0]=0;lama_run(u,m,"ayuda inicio");return 1;}
 if(u->requests==seen->requests)return 0;seen->requests=u->requests;u32 n=u->length;if(!u->home||!n||n>=IA_QUESTION_BYTES)return 0;
 /* Asked before the quiet photograph: this one has the text in it, and the window cleans it. */
 if(*(volatile u32 *)IA_PICTURE_STATE_VA!=PICTURE_CLEAN&&!picture_take(PICTURE_DIRTY))return 0;
 volatile char *q=(volatile char *)IA_QUESTION_VA;for(u32 i=0;i<n;i++)q[i]=u->input[i];q[n]=0;u->length=0;u->caret=0;u->input[0]=0;u->response[0]=0;
 lama_run(u,m,"ia ventana inicio");return 1;
}
/* The AI loads once per boot, the first time this runs. "ia auto" is the line IA.MOD knows to run
 * quietly inside the frame service; it takes the model from ia.cfg, or the default one. */
static void ia_boot(struct LamaSeen *seen){
 if(seen->ia)return;seen->ia=1;
 const volatile struct PackHeader *h=(const void *)(BIG_KVA+BIG_PACK);const volatile struct PackEntry *e=(const void *)(BIG_KVA+BIG_PACK+64);
 if(h->magic!=BIG_MAGIC||h->count>32)return;
 for(u32 i=0;i<h->count;i++){const char *n="IA.MOD";u32 k=0;while(n[k]&&e[i].name[k]==n[k])k++;if(n[k]||e[i].name[k])continue;
  ((u64(*)(const char *))(BIG_MOD_KVA+e[i].offset))("ia auto");return;}
}
/* The network card after a restart without power cut. The RAM outlives the restart, and with it the
 * driver's notes on the card (struct Info, frame/include/e1000_43.h), so the kernel does not start it again:
 * - stopped by SALIR.MOD before the restart: state 3;
 * - left running: its notes point at memory maps the new boot no longer has, the driver sees the card
 *   "not live" (state 4, error 9), and then refuses both to stop it (not live) and to start it (still
 *   holding memory, error 12). Seen on the HP on 2026-11-11; only a power cut cleared it.
 * Once per boot, the first time Inicio is up: those old notes are dropped (they describe the previous boot,
 * nothing of this one), the kernel's own "net init" runs and F1 brings Inicio back.
 * "Once per boot" is a mark in the AI status page, which every boot reloads from disk (zeros): MONDAT's own
 * page outlives the restart too. */
#define NIC ((volatile struct Info *)SYSAI_E1000_ADDRESS)
#define NIC_STOPPED 3u
#define NET_BOOT ((volatile u32 *)(IA_STATUS_VA+0xF10ull))
#define NET_BOOT_DONE 0x544f4f42u /* "BOOT" */
/* The card may still read and write memory on its own (PCI bus master) towards the pages of the previous boot:
 * that goes off first, as a clean stop does, and the driver's init turns it on again over its new buffers. */
static void nic_forget(volatile struct Info *n){
 u32 a=0x80000000u|(n->bdf<<8)|4;uint16_t c;
 __asm__ volatile("outl %0,%1"::"a"(a),"d"((uint16_t)0xcf8));__asm__ volatile("inw %1,%0":"=a"(c):"d"((uint16_t)0xcfc));
 __asm__ volatile("outl %0,%1"::"a"(a),"d"((uint16_t)0xcf8));__asm__ volatile("outw %0,%1"::"a"((uint16_t)(c&~4u)),"d"((uint16_t)0xcfc));
 /* Its four DMA buffers go back to the kernel's allocator (0x8b050, as the driver's release() does): they are
  * still counted as taken, and the new init needs its own. */
 u64 give=*(volatile u64 *)0x8b050;
 for(u32 i=0;i<4;i++){if(n->handle[i]&&give)((u32(*)(u64))give)(n->handle[i]);n->handle[i]=0;n->pa[i]=0;}
 n->pins=0;n->pt=0;n->error=0;n->state=3;
}
static int net_watch(volatile struct Ui81 *u,volatile u32 *m,struct LamaSeen *seen){
 if(*NET_BOOT==NET_BOOT_DONE||u->magic!=UI81_MAGIC||!u->home)return 0;*NET_BOOT=NET_BOOT_DONE;seen->net=1;
 volatile struct Info *n=NIC;if(n->magic!=SYSAI_E1000_MAGIC)return 0;
 if(n->state==4&&n->error==9)nic_forget(n);
 if(n->state!=NIC_STOPPED)return 0;
 lama_run(u,m,"net init");
 volatile u32 *head=(void *)0x6101c;volatile u8 *ring=(void *)0x61100;ring[*head]=0x3b;*head=(*head+1)&63;ring[*head]=0xbb;*head=(*head+1)&63;
 return 1;
}
/* Ten minutes on Inicio with nobody at the keyboard or the mouse (user's choice, 2026-11-10): the AI
 * studies its own queue, "ia autonomo inicio" (ia/autonomo.h). Esc there brings Inicio back. Only on
 * Inicio itself, with no lama open and no AI window running (IA_SILENT_VA). Any key, a move of the
 * mouse or a letter in the box starts the count again. */
#define IDLE_SECONDS 600u
static int idle_reset(struct LamaSeen *seen,u32 cause){volatile struct IaIdle *d=(void *)IA_IDLE_VA;if(seen->idle&&cause<IDLE_CAUSES)d->cause[cause]++;seen->idle=0;d->count=0;return 0;}
static int idle_watch(volatile struct Ui81 *u,volatile u32 *m,struct LamaSeen *seen){
 volatile struct IaIdle *d=(void *)IA_IDLE_VA;
 if(u->magic!=UI81_MAGIC||!u->home)return idle_reset(seen,IDLE_NOT_HOME);
 if(u->length)return idle_reset(seen,IDLE_TEXT);
 if(m[LM_MAGIC]==LAMAS_MAGIC&&m[LM_VISIBLE])return idle_reset(seen,IDLE_LAMAS);
 if(*(volatile u32 *)IA_SILENT_VA)return idle_reset(seen,IDLE_AI_WINDOW);
 /* Each source of activity on its own, so "ia reposo" can tell which one keeps moving. */
 u32 keys=*(volatile u32 *)0x6101c,mouse=(u32)*(volatile u64 *)0x61448*31u^(u32)*(volatile u64 *)0x61450,buttons=*(volatile u32 *)0x6141c,req=u->requests;
 u32 cause=keys!=seen->k?IDLE_KEYS:mouse!=seen->ms?IDLE_MOUSE:buttons!=seen->bt?IDLE_BUTTONS:req!=seen->rq?IDLE_REQUESTS:IDLE_CAUSES;
 seen->k=keys;seen->ms=mouse;seen->bt=buttons;seen->rq=req;
 if(cause!=IDLE_CAUSES)return idle_reset(seen,cause);
 ++seen->idle;d->count=seen->idle;if(seen->idle>d->longest)d->longest=seen->idle;
 if(seen->idle<IDLE_SECONDS)return 0;
 seen->idle=0;d->count=0;d->started++;lama_run(u,m,"ia autonomo inicio");return 1;
}
/* The minimized browser on the lamas' bottom bar, between "SYSTEM AI" and "F1 Inicio | F4 Lamas" (the user's
 * photo, 2026-11-11). The kernel draws that bar (lama_base: from 94% of the height down) and ignores clicks on
 * it, and MONDAT runs once a second, so a click is told after the fact, with the pointer now on the button:
 *  - the left button held down now;
 *  - PS/2 (the HP's mouse): a press among the driver's last 32 reports (mouse66 keeps them at 0x61468; MONDAT
 *    keeps its count above 32 so the ring rolls instead of stopping full) with almost no movement after it;
 *  - USB and PS/2: two or more reports in the last second and no movement in them (button reports carry none;
 *    a pointer pushed against an edge does, so the edges no longer fool it).
 * The first version wanted the pointer still for a whole second and missed a normal move-and-click (the HP,
 * 2026-11-11). Then Internet > Volver al navegador and Enter: the kernel's browser_open brings the same browser
 * back. */
struct Ps2Event {u64 seq;int32_t dx,dy,wheel;u32 buttons;};
struct Ps2State {u64 magic;u32 version,ready,id,length,index,buttons,head,tail,count;u32 errors,sync,overflow,dropped;u64 packets;int64_t x,y,wheel;u32 stage;u8 packet[4];struct Ps2Event queue[32];};
_Static_assert(__builtin_offsetof(struct Ps2State,packets)==0x40&&__builtin_offsetof(struct Ps2State,x)==0x48&&__builtin_offsetof(struct Ps2State,queue)==0x68&&sizeof(struct Ps2Event)==24,"frame/src/mouse66.c");
#define PS2 ((volatile struct Ps2State *)0x61400)
#define TB_SLACK 6u
static u64 tb_abs(int64_t v){return v<0?0-(u64)v:(u64)v;}
/* A press in the PS/2 reports since the last pass, with at most TB_SLACK of movement after it. */
static int tb_ps2(struct LamaSeen *seen,int fresh){
 volatile struct Ps2State *p=PS2;if(p->magic!=0x36364553554f4dull||!p->length)return 0;
 u32 h=p->head&31;u64 newest=p->queue[(h-1)&31].seq,after=0;int click=0;
 for(u32 k=1;k<=32&&!fresh;k++){volatile struct Ps2Event *e=&p->queue[(h-k)&31];u64 q=e->seq;if(!q||q<=seen->tb_seq||q>newest)break;
  volatile struct Ps2Event *o=&p->queue[(h-k-1)&31];u32 before=k<32&&o->seq==q-1?o->buttons:seen->tb_btn;
  if((e->buttons&1)&&!(before&1)){click=after<=TB_SLACK;break;}
  after+=tb_abs(e->dx)+tb_abs(e->dy);}
 if(newest>seen->tb_seq){seen->tb_seq=newest;seen->tb_btn=p->queue[(h-1)&31].buttons;}
 /* The driver stops filling at exactly 32 and only its diagnostic reads the ring: above 32 it keeps rolling. */
 if(p->ready&&p->count<=32)p->count=33;
 return click;
}
#include "../disco/estado.h"
#include "../frame/include/compositor71.h"
/* The USB mouse (the HP's): the kernel keeps its last 12 reports for the compositor (0x9e00), each numbered.
 * A press among those since the last pass, with little movement after it, is a click. MONDAT runs once a
 * second and the button is seldom down just then (user, 2026-11-12: F1, F4 and the bar's buttons did nothing). */
static int tb_usb(struct LamaSeen *seen,int fresh){
 volatile struct Compositor71 *w=W71;if(w->magic!=MAGIC71)return 0;
 u32 idx[12],n=0,newest=0;
 for(u32 i=0;i<12;i++){u32 q=w->events[i].sequence;if(q>newest)newest=q;if(q&&q>seen->ev_seq){u32 k=n++;while(k&&w->events[idx[k-1]].sequence>q){idx[k]=idx[k-1];k--;}idx[k]=i;}}
 /* Counted again from zero after a restart: start over from what is there now. */
 if(newest<seen->ev_seq){seen->ev_seq=newest;seen->ev_btn=0;return 0;}
 int click=0;u64 after=0;u32 prev=seen->ev_btn;
 for(u32 k=0;k<n;k++){volatile struct Event71 *e=&w->events[idx[k]];
  if((e->buttons&1)&&!(prev&1)){click=1;after=0;}else if(click)after+=tb_abs(e->dx)+tb_abs(e->dy);
  prev=e->buttons;seen->ev_seq=e->sequence;}
 seen->ev_btn=prev;
 return !fresh&&click&&after<=TB_SLACK;
}
#define TB_X 180u
#define TB_W 232u
static void tb_put(volatile struct Frame68Info *f,u32 x,u32 y,u32 rgb){
 if(x>=f->width||y>=f->height)return;
 u32 c=(((rgb>>16)&255)*((1u<<f->rs)-1)/255)<<f->rp|(((rgb>>8)&255)*((1u<<f->gs)-1)/255)<<f->gp|((rgb&255)*((1u<<f->bs)-1)/255)<<f->bp;
 volatile u8 *p=(volatile u8 *)(f->virt+(u64)y*f->pitch+(u64)x*(f->bpp/8));for(u32 i=0;i<f->bpp/8;i++)p[i]=(u8)(c>>(i*8));
}
/* Also "SYSTEM AI" and "F1 Inicio" (both go to Inicio, as F1 does on the lamas) and "F4 Lamas" (already here). */
static void tb_key(u8 k){volatile u32 *head=(void *)0x6101c;volatile u8 *ring=(void *)0x61100;ring[*head]=k;*head=(*head+1)&63;ring[*head]=k|KEY_RELEASE;*head=(*head+1)&63;}
/* One button of the bar, in the lamas' colours; text in the kernel's 8x16 font. */
static void tb_button(volatile struct Frame68Info *f,u32 x0,u32 w,u32 y0,u32 h,const volatile char *t){
 for(u32 y=y0;y<y0+h;y++)for(u32 x=x0;x<x0+w;x++){int edge=y==y0||y==y0+h-1||x==x0||x==x0+w-1;tb_put(f,x,y,edge?0x20cfffu:0x12324fu);}
 const volatile u8 *font=(const volatile u8 *)0xb000;u32 ty=y0+(h>16?(h-16)/2:0);
 for(u32 i=0;t[i];i++)for(u32 r=0;r<16;r++){u8 bits=font[(u32)(u8)t[i]*16+r];for(u32 b=0;b<8;b++)if(bits&(128>>b))tb_put(f,x0+16+i*8+b,ty+r,0xe8f6ffu);}
}
static u32 tb_len(const volatile char *t){u32 n=0;while(t[n]&&n<15)n++;return n;}
static void lama_run(volatile struct Ui81 *u,volatile u32 *m,const char *line);
static int taskbar_watch(volatile struct Ui81 *u,volatile u32 *m,struct LamaSeen *seen,int minimized,int usb){
 volatile struct Frame68Info *f=(void *)SYSAI_FRAME68_ADDRESS;const volatile struct Cursor69Info *c=(const void *)SYSAI_CURSOR69_ADDRESS;
 u64 pk=*(volatile u64 *)0x61440,rx=*(volatile u64 *)0x61448,ry=*(volatile u64 *)0x61450;int fresh=!seen->tb_seen;
 u64 dpk=pk-seen->tb_pk,moved=tb_abs((int64_t)(rx-seen->tb_rx))+tb_abs((int64_t)(ry-seen->tb_ry));
 seen->tb_pk=pk;seen->tb_rx=rx;seen->tb_ry=ry;seen->tb_seen=1;
 /* Press and release are two reports with no movement; a nudge of the pointer is never one. */
 int click=tb_ps2(seen,fresh)||usb||(dpk>=2&&!moved)||(*(volatile u32 *)0x6141c&1);
 if(!f->ready||f->bpp<16||m[LM_MAGIC]!=LAMAS_MAGIC||!m[LM_VISIBLE])return 0;
 u32 W=f->width,H=f->height,top=H*94/100,bar=H-top,y0=top+bar/6,h=bar-2*(bar/6);
 if(minimized)tb_button(f,TB_X,TB_W,y0,h,"Navegador minimizado");
 /* The programs put away with their work (disco/estado.h), after the browser, up to "F1 Inicio". */
 u32 bx[SLOTS],bw[SLOTS],at=TB_X+(minimized?TB_W+8:0);
 for(u32 i=0;i<SLOTS;i++){bw[i]=0;if(!slot_live(i))continue;u32 w=tb_len(slot_head(i)->name)*8+32;if(at+w>W-204)continue;bx[i]=at;bw[i]=w;tb_button(f,at,w,y0,h,slot_head(i)->name);at+=w+8;}
 if(fresh||!c->mouse_ready||c->y<top||!click)return 0;
 u32 x=c->x;
 if(minimized&&x>=TB_X&&x<TB_X+TB_W&&c->y>=y0&&c->y<y0+h){m[LM_SELECTED]=2;m[LM_OPTION]=1;tb_key(KEY_ENTER);return 1;}
 for(u32 i=0;i<SLOTS;i++)if(bw[i]&&x>=bx[i]&&x<bx[i]+bw[i]&&c->y>=y0&&c->y<y0+h){char l[24];u32 k=0;for(;k<23&&slot_head(i)->line[k];k++)l[k]=slot_head(i)->line[k];l[k]=0;
  /* From the lamas, as Aplicaciones does: the program goes back to them when put away. */
  if(k+5<23){l[k++]=' ';l[k++]='l';l[k++]='a';l[k++]='m';l[k++]='a';l[k]=0;}lama_run(u,m,l);return 1;}
 /* lama_base draws "SYSTEM AI" from x=14 (its circle) and "F1 Inicio | F4 Lamas" from W-190. */
 if(x<160||(x>=W-196&&x<W-110)){tb_key(0x3b);return 1;}
 return 0;
}
/* The bar under the browser while it shows the kernel's home picture (NAV paints it on pages): the same bar,
 * painted here over the picture, and its clicks. 1 when it acted. */
static int nav_bar(volatile struct Ui81 *u,volatile struct NavShared *s,int usb){
 volatile struct Frame68Info *f=(void *)SYSAI_FRAME68_ADDRESS;const volatile struct Cursor69Info *c=(const void *)SYSAI_CURSOR69_ADDRESS;
 if(!f->ready||f->bpp<16)return 0;u32 W=f->width,y0=f->height-58,h=28;
 for(u32 y=y0;y<y0+h;y++)for(u32 x=0;x<W;x++)tb_put(f,x,y,0x0b1a2au);
 {const volatile u8 *font=(const volatile u8 *)0xb000;const char *t="SYSTEM AI";for(u32 i=0;t[i];i++)for(u32 r=0;r<16;r++){u8 bits=font[(u32)(u8)t[i]*16+r];for(u32 b=0;b<8;b++)if(bits&(128>>b))tb_put(f,12+i*8+b,y0+6+r,0xe8f6ffu);}
  t="F1 Inicio | F4 Lamas";for(u32 i=0;t[i];i++)for(u32 r=0;r<16;r++){u8 bits=font[(u32)(u8)t[i]*16+r];for(u32 b=0;b<8;b++)if(bits&(128>>b))tb_put(f,W-190+i*8+b,y0+6+r,0xe8f6ffu);}}
 u32 bx[NAV_PROGS],bw[NAV_PROGS],at=120;
 for(u32 i=0;i<s->progs&&i<NAV_PROGS;i++){u32 n=0;while(n<15&&s->prog[i][n])n++;bw[i]=n*8+24;bx[i]=at;tb_button(f,at,bw[i],y0+3,h-6,s->prog[i]);at+=bw[i]+6;}
 if(!usb||!c->mouse_ready||c->y<y0||c->y>=y0+h)return 0;
 u32 x=c->x;
 if(x>=W-190){if(x<W-106){s->minimized=1;nav_label(1);u->home=1;}else s->go_lamas=NAV_MIN;return 1;}
 for(u32 i=0;i<s->progs&&i<NAV_PROGS;i++)if(x>=bx[i]&&x<bx[i]+bw[i]){s->run=s->slot[i]+1;s->go_lamas=NAV_MIN;return 1;}
 return 0;
}
static void lama_watch(u64 page){
 struct LamaSeen *seen=(void *)(page+4096-sizeof(struct LamaSeen));ia_boot(seen);
 /* Every pass, not once: MONDAT's page outlives a restart, the kernel's texts do not. Both do nothing once done. */
 seen->named=1;lama_rename();bar_rename();
 u64 ui=*(volatile u64 *)UI81_POINTER;if(!ui)return;volatile u32 *m=(void *)(ui+LAMAS_OFFSET);
 volatile struct Ui81 *u=(void *)ui;
 /* The X of the browser's last tab (NAV.BIN, js/jsmapa.h): F1 closes it the kernel's way, then once Inicio is
  * back F4 opens the lamas. */
 {volatile struct NavShared *s=(void *)JS_KVA(JS_NAV_OFF);volatile u32 *head=(void *)0x6101c;volatile u8 *ring=(void *)0x61100;
  volatile u32 *o=BROW_OWNER;int shown=u->magic==UI81_MAGIC&&(u->home||(m[LM_MAGIC]==LAMAS_MAGIC&&m[LM_VISIBLE]));
  if(s->magic==NAV_MAGIC&&s->parked&&shown&&o){if(!*o)*o=s->owner;s->parked=0;}
  /* Back on screen through Internet > Navegar: no longer minimized. */
  if(s->magic==NAV_MAGIC&&s->minimized&&!s->parked&&o&&*o&&u->magic==UI81_MAGIC&&!shown)s->minimized=0;
  nav_label(s->magic==NAV_MAGIC&&s->minimized);
  /* One look at the USB mouse's reports per pass, shared by both bars. */
  int usb=tb_usb(seen,!seen->tb_seen);
  if(s->magic==NAV_MAGIC&&s->on_home&&!s->minimized&&o&&*o&&u->magic==UI81_MAGIC&&!shown&&nav_bar(u,s,usb))return;
  if(!s->parked&&taskbar_watch(u,m,seen,s->magic==NAV_MAGIC&&s->minimized,usb))return;
  /* The bar under the browser: the programs put away, and a signature of the list so NAV repaints when it changes. */
  if(s->magic==NAV_MAGIC){u32 n=0,sig=0;for(u32 i=0;i<SLOTS&&n<NAV_PROGS;i++){if(!slot_live(i))continue;volatile struct SlotHead *h=slot_head(i);u32 k=0;for(;k<15&&h->name[k];k++){s->prog[n][k]=h->name[k];sig=sig*31+(u8)h->name[k];}s->prog[n][k]=0;s->slot[n]=i;n++;sig=sig*31+i+1;}
   if(n!=s->progs||sig!=s->sig){s->progs=n;s->sig=sig?sig:1;}}
  /* "Inicio" in that bar: hidden and alive, as the "-", but to Inicio instead of the lamas. */
  if(s->magic==NAV_MAGIC&&s->go_lamas==NAV_HOME&&u->magic==UI81_MAGIC){s->go_lamas=0;s->minimized=1;nav_label(1);u->home=1;return;}
  /* A program of that bar: once the lamas are up, it opens from them. */
  if(s->magic==NAV_MAGIC&&s->run&&!s->go_lamas&&m[LM_MAGIC]==LAMAS_MAGIC&&m[LM_VISIBLE]){u32 i=s->run-1;s->run=0;if(slot_live(i)){char l[32];u32 k=0;for(;k<23&&slot_head(i)->line[k];k++)l[k]=slot_head(i)->line[k];l[k++]=' ';l[k++]='l';l[k++]='a';l[k++]='m';l[k++]='a';l[k]=0;lama_run(u,m,l);return;}}
  if(s->magic==NAV_MAGIC&&s->go_lamas==NAV_MIN&&u->magic==UI81_MAGIC){s->go_lamas=0;s->minimized=1;nav_label(1);u->home=1;ring[*head]=0x3e;*head=(*head+1)&63;ring[*head]=0x3e|KEY_RELEASE;*head=(*head+1)&63;return;}
  if(s->magic==NAV_MAGIC&&s->go_lamas==NAV_CLOSE){s->go_lamas=NAV_LAMAS;ring[*head]=0x3b;*head=(*head+1)&63;ring[*head]=0x3b|KEY_RELEASE;*head=(*head+1)&63;return;}
  if(s->magic==NAV_MAGIC&&s->go_lamas==NAV_LAMAS&&u->magic==UI81_MAGIC&&u->home&&!(m[LM_MAGIC]==LAMAS_MAGIC&&m[LM_VISIBLE])){
   s->go_lamas=0;ring[*head]=0x3e;*head=(*head+1)&63;ring[*head]=0x3e|KEY_RELEASE;*head=(*head+1)&63;return;}}
 /* "navegador" from the AI (ia/herramientas.h abrir_programa): the browser opens from Internet > Navegar, as a
  * person does: F1 to Inicio, F4 to the lamas, then the Internet lama and Enter (kernel browser_open, which also
  * brings back a minimized browser). One step a second, at most 8. */
 if(seen->navgo){seen->navgo--;
  if(m[LM_MAGIC]==LAMAS_MAGIC&&m[LM_VISIBLE]){seen->navgo=0;m[LM_SELECTED]=2;m[LM_OPTION]=0;tb_key(KEY_ENTER);return;}
  if(u->magic==UI81_MAGIC&&u->home){tb_key(0x3e);return;}
  tb_key(0x3b);return;}
 {volatile struct RunLine *r=(void *)RUN_LINE_VA;if(r->magic==RUN_LINE_MAGIC){char l[RUN_LINE_BYTES];u32 i=0;for(;i<RUN_LINE_BYTES-1&&r->line[i];i++)l[i]=r->line[i];l[i]=0;r->magic=0;
   {const char *nv="navegador";u32 k=0;while(nv[k]&&l[k]==nv[k])k++;if(!nv[k]&&!l[k]){seen->navgo=8;return;}}
   if(i)lama_run(u,m,l);return;}}
 if(net_watch(u,m,seen))return;
 if(idle_watch(u,m,seen))return;
 if(u->magic==UI81_MAGIC){if(inicio_watch(u,m,seen))return;picture_watch(u,seen);}
 if(m[LM_MAGIC]!=LAMAS_MAGIC)return;
 if(!seen->on){seen->on=1;seen->action=m[LM_ACTION];return;}
 if(m[LM_ACTION]==seen->action)return;seen->action=m[LM_ACTION];
 u32 id=m[LM_SELECTED],opt=m[LM_OPTION];
 /* IA > Asistente: the kernel has already gone to Inicio. */
 if(id==LAMA_IA&&opt==0){lama_run(u,m,"ia ventana lama");return;}
 /* IA > Investigacion: the user's topics; IA > Automatizacion: the AI's own queue. */
 if(id==LAMA_IA&&opt==1){lama_run(u,m,"ia investigacion lama");return;}
 if(id==LAMA_IA&&opt==2){lama_run(u,m,"ia autonomo lama");return;}
 if(!m[LM_VISIBLE]||m[LM_ANIMATING])return;
 if(id==LAMA_ARCHIVOS&&opt==0)lama_run(u,m,"archivos lama");
 else if(id==LAMA_APLICACIONES&&opt==1)lama_run(u,m,"calc lama");
 else if(id==LAMA_APLICACIONES&&opt==2)lama_run(u,m,"editor lama");
 else if(id==LAMA_JUEGOS&&opt==0)lama_run(u,m,"damas lama");
 else if(id==LAMA_JUEGOS&&opt==1)lama_run(u,m,"ajedrez lama");
 else if(id==LAMA_SALIR&&opt==1)lama_run(u,m,"salir reiniciar");
 else if(id==LAMA_SALIR&&opt==2)lama_run(u,m,"salir apagar");
}
