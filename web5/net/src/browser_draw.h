/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#pragma clang attribute push (__attribute__((minsize)), apply_to=function)
static u32 browser_letters(u32 x,u32 y,u32 ox,u32 oy,const volatile char *s,u32 cap,u32 scale,u32 fg,u32 bg){if(x<ox||y<oy||y-oy>=16*scale)return bg;u32 col=(x-ox)/(8*scale);if(col>=cap)return bg;for(u32 i=0;i<=col;i++)if(!s[i])return bg;u8 c=(u8)s[col];return byte(0xb000+(u32)c*16+(y-oy)/scale)&(128>>(((x-ox)/scale)%8))?fg:bg;}
/* Read-only boot asset, independently hashed before entering the kernel. */
static u32 nautical_rgb(u32 x,u32 y){
 const u8 *a=(const u8 *)0x450000ull;u32 bit=(y*878+x)*3,at=54592+(bit>>3),n=(((u32)a[at]|((u32)a[at+1]<<8))>>(bit&7))&7;
 return ((const u32 *)(a+32))[((y>>4)*55+(x>>4))*8+n];
}
static u32 browser_pixel(u32 x,u32 y){
 volatile struct BrowserView *v=BROW?(void *)BROW->front:0;u32 home=!BROW||!BROW->valid||(v->flags&B_HOME),bar=v&&(v->flags&B_BAR),w=S->width,h=S->height,c=0x061323;
 if(home){
  u32 sx=x*877*256/(w-1),sy=54*256+y*438*256/(h-1);
  /* The screenshot toolbar is replaced by real, hideable controls. */

  u32 ix=sx>>8,iy=sy>>8,nx=ix<877?ix+1:ix,ny=iy<492?iy+1:iy;
  c=mix82(mix82(nautical_rgb(ix,iy),nautical_rgb(nx,iy),sx&255),mix82(nautical_rgb(ix,ny),nautical_rgb(nx,ny),sx&255),sy&255);
  u32 bx=w*344/1000,by=h*310/1000,bw=w*442/1000,bh=h*80/1000;
  if(v&&(v->flags&B_EDIT)&&x>=bx+32&&x<bx+bw-55&&y>=by+8&&y<by+bh-8){c=0x081d30;c=browser_letters(x,y,bx+32,by+(bh-16)/2,v->url,(bw-90)/8,1,0xf1dfad,c);}
 }
 else if(v){u32 y0=bar?150:42;if(y>=y0){u32 row=(y-y0)/27;if(row<28){u32 fg=v->style[row]==1?0x85c9f0:v->style[row]==2?0xe4c681:0xd0dde7;c=browser_letters(x,y,42,y0+row*27,v->line[row],96,1,fg,c);}}
 }
 if(bar&&v){
  if(y<136){c=0x071827;if(y==135)c=0xc6a15c;
   u32 tabw=(w-200)/4;for(u32 i=0;i<v->tabs;i++)if(x>=20+i*tabw&&x<20+(i+1)*tabw&&y<36){c=i==v->active?0x153850:0x0b2132;c=browser_letters(x,y,28+i*tabw,10,v->title[i],24,1,0xe4cb91,c);}
   c=browser_letters(x,y,w-90,10,"+  X",4,1,0xe8ca85,c);
   if(y>=44&&y<86){if(x<232){static const char controls[4][2]={"<",">","R","X"};u32 i=x/56;if(i<4)c=browser_letters(x,y,i*56+22,57,controls[i],1,1,0xd6ba79,c);}else if(x<w-240){c=(y==44||y==85||x==232||x==w-241)?0xc6a15c:0x0a2539;c=browser_letters(x,y,246,57,v->url,191,1,0xe5e6df,c);}else{c=browser_letters(x,y,w-220,57,"* Favoritos",11,1,0xd6ba79,c);c=browser_letters(x,y,w-100,57,"Voz",3,1,0x8094a7,c);}}
   c=browser_letters(x,y,24,104,"Inicio | Guardar favorito | Editar acceso | Cookies: sesion | F1: salir",70,1,0xabbed0,c);
  }
 }
 if(y>=h-30){c=0x06121d;if(y==h-30)c=0x9d824f;if(v)c=browser_letters(x,y,18,h-22,v->status,128,1,0xc0b08c,c);}
 return pack(c);
}
static void browser_paint(u32 x,u32 y,u32 w,u32 h){for(u32 yy=y;yy<y+h&&yy<S->height;yy++)for(u32 xx=x;xx<x+w&&xx<S->width;xx++)store68(xx,yy,browser_pixel(xx,yy));}
static void browser_damage(void){
 if(!BROW||!BROW->owner||!BROW->dirty||lamas_active()||home81())return;u32 dirty=BROW->dirty;volatile struct BrowserView *v=(void *)BROW->front;hide69();
 if(dirty&2)browser_paint(0,0,S->width,S->height);
 else{
  if(dirty&1)browser_paint(0,0,S->width,136);
  if((dirty&16)&&(v->flags&B_HOME))browser_paint(S->width*344/1000+32,S->height*310/1000+8,S->width*442/1000-87,S->height*80/1000-16);
  if(dirty&4)for(u32 i=BROW->url_first;i<=BROW->url_last&&i<192;i++){
   if((v->flags&B_BAR)&&246+i*8+8<S->width-240)browser_paint(246+i*8,57,8,16);
   if((v->flags&B_HOME)&&i<(S->width*442/1000-90)/8)browser_paint(S->width*344/1000+32+i*8,S->height*310/1000+(S->height*80/1000-16)/2,8,16);
  }
  if(dirty&8)browser_paint(0,S->height-30,S->width,30);
 }
 show69();BROW->dirty=0;__asm__ volatile("sfence":::"memory");
}
static u32 browser_key(u32 key){if(!BROW||!BROW->owner||lamas_active()||home81())return 0;u32 id=BROW->owner-1;if(key==512){stop76(id);desktop81(1);return 1;}struct Reply74 r=send74(KEY74,id,0,0,0,key,0,0);apply74(id,r);return r.handled;}
#pragma clang attribute pop


