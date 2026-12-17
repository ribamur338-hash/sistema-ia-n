/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#include <stdint.h>
#include "net45_stack.h"
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef uint64_t u64;typedef void (*Output)(unsigned);
#define VA 0x50000000ull
#define MAGIC 0x3842464941535953ull
#include "../include/frame68.h"
#include "../include/ui81.h"
#define S ((volatile struct Frame68Info *)SYSAI_FRAME68_ADDRESS)
_Static_assert(sizeof(struct Frame68Info)<=432,"video state before mode info");
static volatile struct Ui81 *u81(void){return (void *)*(volatile u64 *)UI81_POINTER;}
#include "../include/ui82.h"
#include "../include/ui83.h"
#include "../include/tools85.h"
#include "../include/permissions86.h"
#include "../include/conditions100.h"
static u32 lamas_active(void){volatile struct Ui81 *u=u81();if(!u)return 0;const volatile u32 *m=(void *)((u64)u+3840);return m[0]==0x31414d4c&&m[1];}
static u32 home81(void){volatile struct Ui81 *u=u81();return u&&u->magic==UI81_MAGIC&&u->home;}
static u16 word(u64 a){return *(volatile u16 *)a;}
static u32 dword(u64 a){return *(volatile u32 *)a;}
static u8 byte(u64 a){return *(volatile u8 *)a;}
__attribute__((minsize,noinline)) static void zero(void *p,u32 n){volatile u8 *b=p;while(n--)*b++=0;}
static u64 allocate(void){u64 p=((u64(*)(void))*(volatile u64 *)0x6158)();if(p>=0x200000){((int(*)(u64))*(volatile u64 *)0x6160)(p);return 0;}return p;}
static void release(u64 p){if(p)((int(*)(u64))*(volatile u64 *)0x6160)(p);}
static u32 pack(u32 c){return (((c>>16)&255)*((1u<<S->rs)-1)/255)<<S->rp|(((c>>8)&255)*((1u<<S->gs)-1)/255)<<S->gp|((c&255)*((1u<<S->bs)-1)/255)<<S->bp;}
__attribute__((minsize,noinline)) static void store68(u32 x,u32 y,u32 color){if(x>=S->width||y>=S->height)return;if(S->render_target){((u32 *)S->render_target)[(u64)y*S->width+x]=color;return;}volatile u8 *p=(void *)(S->virt+(u64)y*S->pitch+(u64)x*(S->bpp/8));if(S->bpp==32&&!((u64)p&3)){*(volatile u32 *)p=color;return;}for(u32 i=0;i<S->bpp/8;i++)p[i]=(u8)(color>>(i*8));}
__attribute__((minsize,noinline)) static u32 load68(u32 x,u32 y){if(x>=S->width||y>=S->height)return 0;if(S->render_target)return ((const u32 *)S->render_target)[(u64)y*S->width+x];const volatile u8 *p=(void *)(S->virt+(u64)y*S->pitch+(u64)x*(S->bpp/8));if(S->bpp==32&&!((u64)p&3))return *(const volatile u32 *)p;u32 color=0;for(u32 i=0;i<S->bpp/8;i++)color|=(u32)p[i]<<(i*8);return color;}
#include "cursor69_internal.h"
#include "compositor71_internal.h"
#include "dispatch74_internal.h"
#include "gfx75_internal.h"
static void raw(u32 x,u32 y,u32 color){if(!background71(x,y,color)&&!background69(x,y,color))store68(x,y,color);S->pixels++;}
__attribute__((used,noinline)) static int pixel68_impl(u32 x,u32 y,u32 rgb){if(!S->ready||x>=S->width||y>=S->height){S->rejected++;return 0;}raw(x,y,pack(rgb));return 1;}
__attribute__((naked)) static int pixel68_api(u32 x __attribute__((unused)),u32 y __attribute__((unused)),u32 rgb __attribute__((unused))){__asm__(N45_GATE("pixel68_impl"));}
__attribute__((used,noinline)) static int rect68_impl(u32 x,u32 y,u32 w,u32 h,u32 rgb){if(!S->ready||x>=S->width||y>=S->height||!w||!h){S->rejected++;return 0;}if(w>S->width-x)w=S->width-x;if(h>S->height-y)h=S->height-y;u32 color=pack(rgb);for(u32 j=0;j<h;j++)for(u32 i=0;i<w;i++)raw(x+i,y+j,color);return 1;}
__attribute__((naked)) static int rect68_api(u32 x __attribute__((unused)),u32 y __attribute__((unused)),u32 w __attribute__((unused)),u32 h __attribute__((unused)),u32 rgb __attribute__((unused))){__asm__(N45_GATE("rect68_impl"));}
static void glyph(u32 x,u32 y,u8 ch,u32 foreground,u32 background){u32 fg=pack(foreground),bg=pack(background);for(u32 row=0;row<16;row++){u8 bits=byte(0xb000+(u32)ch*16+row);for(u32 col=0;col<8;col++)raw(x+col,y+row,bits&(128>>col)?fg:bg);}}
/* The console fills the screen (user, 2026-11-13: "que ocupe toda la pagina") with letters as small as one page of
 * text allows (frame68.h con68_*: "la letra ha de ser mas reducida para que quepan todos los comandos"). */
__attribute__((minsize,noinline)) static u32 F16(void){return con68_f16(S->width,S->height);}
__attribute__((minsize,noinline)) static u32 CC(void){return con68_cols(S->width,S->height);}
__attribute__((minsize,noinline)) static u32 CN(void){return CC()*con68_rows(S->width,S->height);}
__attribute__((minsize,noinline)) static u32 ccx(u32 c){return S->console_x+c*8*F16()/16;}
__attribute__((minsize,noinline)) static u32 ccy(u32 r){return S->console_y+r*F16();}
__attribute__((minsize,noinline)) static void cell(u32 n){if(home81()||lamas_active())return;u32 C=CC(),c=n%C,r=n/C,x0=ccx(c),x1=ccx(c+1),y0=ccy(r),y1=ccy(r+1),w=x1-x0,h=y1-y0;
 u8 ch=((volatile u8 *)S->shadow)[n];u32 fg=pack(0xdbe7f3),bg=pack(0x101820);
 for(u32 y=0;y<h;y++){u8 bits=byte(0xb000+(u32)ch*16+y*16/h);for(u32 x=0;x<w;x++)raw(x0+x,y0+y,bits&(128>>(x*8/w))?fg:bg);}}
__attribute__((minsize,noinline)) static void cursor(void){if(home81()||lamas_active())return;u32 C=CC(),c=S->cursor%C,r=S->cursor/C,x0=ccx(c),y0=ccy(r),h=F16(),t=h/8<2?2:h/8;rect68_impl(x0,y0+h-t,ccx(c+1)-x0,t,0xffca28);}
__attribute__((minsize)) static void clear_console(void){if(!S->ready)return;for(u32 i=0;i<4096;i++)((volatile u8 *)S->shadow)[i]=' ';S->cursor=0;if(home81()||lamas_active())return;rect68_impl(0,S->console_y,S->width,S->height-S->console_y,0x101820);cursor();}
__attribute__((minsize)) static void putchar68(u8 ch){
 if(!S->ready)return;cell(S->cursor);u32 n=S->cursor,C=CC(),N=CN();volatile u8 *sh=(volatile u8 *)S->shadow;
 if(ch=='\n')n=(n/C+1)*C;else if(ch=='\r')n-=n%C;else if(ch==8){if(n){n--;sh[n]=' ';cell(n);}}else if(ch>=32){sh[n]=ch;cell(n);n++;}
 if(n>=N){for(u32 i=0;i<N-C;i++)sh[i]=sh[i+C];for(u32 i=N-C;i<N;i++)sh[i]=' ';for(u32 i=0;i<N;i++)cell(i);n=N-C;}
 S->cursor=n;cursor();
}
__attribute__((minsize)) static void demo(void){if(!S->ready)return;rect68_impl(0,0,S->width,S->console_y,0x0b1528);const char *title="SYSTEM AI 1.00 - APLICACIONES";for(u32 i=0;title[i];i++)glyph(24+i*8,8,(u8)title[i],0xdbe7f3,0x0b1528);
 /* The three test rectangles went: the console now takes the screen (2026-11-13). */
 S->test_pass=pixel68_api(S->width-1,0,0xffca28)&&!pixel68_api(S->width,0,0xffffff)&&!pixel68_api(0,S->height,0xffffff);
}
#include "frame_present.h"
_Static_assert(sizeof(struct Frame68Info)<=400,"presentation hint at 9590 stays separate");
static int fail(u32 e){S->error=e;for(u32 i=0;i<16;i++){release(S->pt[i]);S->pt[i]=0;}release(S->shadow);S->shadow=0;return 0;}
static int init(void){
 if(S->magic==MAGIC&&S->ready)return 1;zero((void *)W71,512);W71->magic=MAGIC71;W71->version=COMPOSITOR_VERSION72;zero((void *)C69,256);zero((void *)SAVE69,CURSOR69_WIDTH*CURSOR69_HEIGHT*4);zero((void *)S,512);S->magic=MAGIC;S->version=1;*(volatile u64 *)0x95e8=(u64)validate75;
 if(*(volatile u64 *)0x9300!=0x0042463836454256ull||dword(0x9308)!=1)return fail(1);
 u64 m=0x9600;u32 attrs=word(m);S->mode=word(0x931c);S->width=word(m+18);S->height=word(m+20);S->bpp=byte(m+25);u32 v3=word(0x9004)>=0x300;
 S->pitch=word(m+(v3?50:16));u64 c=m+(v3?54:31);S->rs=byte(c);S->rp=byte(c+1);S->gs=byte(c+2);S->gp=byte(c+3);S->bs=byte(c+4);S->bp=byte(c+5);S->physical=dword(m+40);S->bytes=(u64)S->pitch*S->height;
 if((attrs&0x91)!=0x91||byte(m+24)!=1||byte(m+27)!=6||S->width<640||S->width>3840||S->height<480||S->height>2160||(S->bpp!=16&&S->bpp!=24&&S->bpp!=32)||S->pitch<S->width*(S->bpp/8)||!S->bytes||S->bytes>0x2000000||S->bytes>(u64)word(0x9012)*65536||S->physical<0x1000000||S->physical+S->bytes>0x100000000ull)return fail(2);
 u32 sizes[3]={S->rs,S->gs,S->bs},positions[3]={S->rp,S->gp,S->bp},mask=0;
 for(u32 i=0;i<3;i++){if(!sizes[i]||sizes[i]>8||positions[i]+sizes[i]>S->bpp)return fail(2);u32 bits=((1u<<sizes[i])-1)<<positions[i];if(mask&bits)return fail(2);mask|=bits;}
 u64 first=S->physical&~4095ull,length=(S->physical+S->bytes+4095)&~4095ull;
 u32 count=word(0x5004);if(!count||count>128||word(0x5006)!=1)return fail(3);
 for(u32 i=0;i<count;i++){const volatile u64 *e=(void *)(0x5010ull+i*24);u32 type=dword((u64)e+16),enabled=dword((u64)e+20)&1;u64 end=e[0]+e[1];if(end<e[0])return fail(3);if(enabled&&type==1&&e[0]<length&&first<end)return fail(3);}
 if(dword(0x610c)!=1||dword(0xd00c)!=1)return fail(4);
 u64 pd=*(volatile u64 *)0xd020;if(!pd||pd>=0x200000)return fail(4);
 u32 pages=(u32)((length-first)/4096);S->pt_count=(pages+511)/512;if(!S->pt_count||S->pt_count>16)return fail(4);
 for(u32 i=0;i<S->pt_count;i++)if(((volatile u64 *)pd)[128+i])return fail(5);
 S->shadow=allocate();if(!S->shadow)return fail(4);zero((void *)S->shadow,4096);
 for(u32 i=0;i<S->pt_count;i++){S->pt[i]=allocate();if(!S->pt[i])return fail(4);zero((void *)S->pt[i],4096);}
 S->pat_wc=frame_wc();
 for(u32 i=0;i<pages;i++)((volatile u64 *)S->pt[i/512])[i%512]=(first+(u64)i*4096)|0x800000000000001bull|(S->pat_wc?0x80ull:0);
 /* Publish only complete supervisor mappings. All callers hold IF=0. */
 for(u32 i=0;i<S->pt_count;i++){*(volatile u8 *)(0x10000+(S->pt[i]>>12))=3;((volatile u64 *)pd)[128+i]=S->pt[i]|3;}
 *(volatile u8 *)(0x10000+(S->shadow>>12))=3;
 for(u32 i=0;i<=S->pt_count;i++){u64 p=i==S->pt_count?S->shadow:S->pt[i];*(volatile u64 *)(0x4000+(p>>12)*8)|=0x8000000000000000ull;__asm__ volatile("invlpg (%0)"::"r"(p):"memory");}
 *(volatile u64 *)(0x4000+0xb*8)=(*(volatile u64 *)(0x4000+0xb*8)&~2ull)|0x8000000000000000ull;__asm__ volatile("invlpg (%0)"::"r"(0xb000ull):"memory");
 for(u32 i=0;i<pages;i++){u64 a=VA+(u64)i*4096;__asm__ volatile("invlpg (%0)"::"r"(a):"memory");}
 S->virt=VA+(S->physical&4095);S->console_x=(S->width-CC()*8*F16()/16)/2;S->console_y=S->height-con68_rows(S->width,S->height)*F16();if(S->console_y>32)S->console_y=(S->console_y+32)/2;S->pixel_api=(u64)pixel68_api;S->rect_api=(u64)rect68_api;S->ready=1;S->error=0;demo();clear_console();return 1;
}
__attribute__((minsize,noinline)) static void text(Output o,const char *p){while(*p)o(*p++);}
__attribute__((minsize,noinline)) static void number(Output o,u64 v){char s[24];u32 n=0;do{s[n++]='0'+v%10;v/=10;}while(v);while(n)o(s[--n]);}
static void info(Output o){if(!o)return;text(o,"VIDEO VBE state=");text(o,S->ready?"ready":"unavailable");text(o," error=");number(o,S->error);text(o," resolution=");number(o,S->width);o('x');number(o,S->height);text(o," depth=");number(o,S->bpp);text(o," pitch=");number(o,S->pitch);text(o," pat-wc=");number(o,S->pat_wc);text(o," rgb-bits=");number(o,S->rs+S->gs+S->bs);text(o," edid=");number(o,dword(0x934c));text(o," preferred=");number(o,dword(0x9344));o('x');number(o,dword(0x9348));text(o,"\nphysical=");number(o,S->physical);text(o," bytes=");number(o,S->bytes);text(o," pixel-check=");number(o,S->test_pass);text(o,"\n");}
static void status69(Output o){if(!o)return;text(o,"CURSOR state=");text(o,S->ready?C69->enabled?"on":"off":"unavailable");text(o," visible=");number(o,C69->visible);text(o," x=");number(o,C69->x);text(o," y=");number(o,C69->y);text(o," mouse=");number(o,C69->mouse_ready);text(o," moves=");number(o,C69->moves);text(o," background-updates=");number(o,C69->background_updates);text(o,"\n");}
#include "compositor71_draw.h"
#include "demo74_status.h"
#include "gfx75_status.h"
#pragma clang attribute push (__attribute__((minsize)), apply_to=function)
#include "ui81_internal.h"
#pragma clang attribute pop
#include "monitor_native.h"
#include "browser_native.h"
#include "browser_draw.h"
#include "usb_hid_native.h"
static void pc_run(u64 op){((u64(*)(u64))0x485000ull)(op);}
__attribute__((used,noinline)) static u32 frame68_impl(u32 op,u64 arg){
 if(op==28)return (u32)monitor_query(arg);if(op==29)return (u32)monitor_publish(arg);
 if(op==0){init();init69();W71->pointer_x=C69->x;W71->pointer_y=C69->y;ui81_init();monitor_init();browser_init();pc_run(0);return 0;}if(op==14)return validate75((void *)arg);if(op==13){if(!lamas_active())*(volatile u32 *)0x9590=0;usb_hid_poll();ui81_service();monitor_service();pc_run(1);browser_service();service75();return 0;}service69();service71();
 if(op==25){start76((const char *)arg,0);return 0;}if(op==26){stop76((u32)arg);return 0;}if(op==15){status75((Output)arg);return 0;}if(op==16||op>=18){start75(op==16?0:op-17);status75((Output)arg);return 0;}if(op==17){stop75();status75((Output)arg);return 0;}
 if(op==12){if(browser_key((u32)arg))return 1;if(ui81_key((u32)arg))return 1;return key73((u32)arg);}
 if(op==1)putchar68((u8)arg);else if(op==2)clear_console();else if(op==3)info((Output)arg);else if(op==4){demo();if(arg){text((Output)arg,"VBE visual test: background + 3 rectangles\n");info((Output)arg);}}
 else if(op==9){open71();status71((Output)arg);status72((Output)arg);}else if(op==10){close71();status71((Output)arg);status72((Output)arg);}else if(op==11){status71((Output)arg);status72((Output)arg);}
 else if(op==6)status69((Output)arg);else if(op==7){hide69();C69->enabled=0;status69((Output)arg);}else if(op==8){if(S->ready){C69->enabled=1;show69();}status69((Output)arg);}
 return 0;
}
__attribute__((naked,section(".text.entry"))) void frame68_run(u32 op __attribute__((unused)),u64 arg __attribute__((unused))){__asm__(N45_GATE("frame68_impl"));}




