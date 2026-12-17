/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#include "../include/utc482.h"
#include "ui82_assets.h"
static void voice81(void);
static void action81(u32 action);
static void ui82_input(void);
static u32 ticks82(void){return (u32)*(volatile u64 *)0xc500;}
static u32 x82(u32 x){return x*S->width/1536;}
static u32 vh82(void){return S->width*2/3;}
static u32 margin82(void){return S->height>vh82()?(S->height-vh82())/2:0;}
static u32 y82(u32 y){return margin82()+y*S->width/1536;}
static u32 sample82(u32 x,u32 y){u32 bit=(y*BG82_W+x)*6,byte=bit>>3,n=((u32)bg82_index[byte]|((u32)bg82_index[byte+1]<<8))>>(bit&7);return bg82_palette[((y>>5)*24+(x>>5))*64+(n&63)];}
static u32 mix82(u32 a,u32 b,u32 alpha){
 u32 r=(((a>>16)&255)*(255-alpha)+((b>>16)&255)*alpha)/255;
 u32 g=(((a>>8)&255)*(255-alpha)+((b>>8)&255)*alpha)/255;
 u32 blue=((a&255)*(255-alpha)+(b&255)*alpha)/255;return (r<<16)|(g<<8)|blue;
}
static u32 bg82(u32 x,u32 y){
 if(u81()->contrast)return 0;u32 m=margin82(),h=vh82();y=y<=m?0:y-m;if(y>=h)y=h-1;
 u32 sx=x*(BG82_W-1)*256/(S->width-1),sy=y*(BG82_H-1)*256/(h-1),ix=sx>>8,iy=sy>>8,nx=ix+1<BG82_W?ix+1:ix,ny=iy+1<BG82_H?iy+1:iy;
 return mix82(mix82(sample82(ix,iy),sample82(nx,iy),sx&255),mix82(sample82(ix,ny),sample82(nx,ny),sx&255),sy&255);
}
static u32 unpack82(u32 c){return (((c>>S->rp)&((1u<<S->rs)-1))*255/((1u<<S->rs)-1)<<16)|(((c>>S->gp)&((1u<<S->gs)-1))*255/((1u<<S->gs)-1)<<8)|(((c>>S->bp)&((1u<<S->bs)-1))*255/((1u<<S->bs)-1));}
static void put82(int32_t x,int32_t y,u32 rgb){if(x>=0&&y>=0&&(u32)x<S->width&&(u32)y<S->height)store68((u32)x,(u32)y,pack(rgb));}
static void alpha82(int32_t x,int32_t y,u32 color,u32 alpha){if(x>=0&&y>=0&&(u32)x<S->width&&(u32)y<S->height)put82(x,y,mix82(unpack82(load68(x,y)),color,alpha));}
static void restore82(u32 x,u32 y,u32 w,u32 h){
 if(x>=S->width||y>=S->height)return;if(w>S->width-x)w=S->width-x;if(h>S->height-y)h=S->height-y;
 for(u32 j=y;j<y+h;j++)for(u32 i=x;i<x+w;i++)store68(i,j,pack(bg82(i,j)));
}
static u32 width82(const char *s,u32 font){u32 w=0;while(*s)w+=font82_glyph[font][code81(&s)].advance;return w;}
static void glyph82(int32_t x,int32_t y,u8 c,u32 font,u32 color){
 const struct Glyph82 *g=&font82_glyph[font][c];for(u32 j=0;j<g->h;j++)for(u32 i=0;i<g->w;i++){
  u32 n=j*g->w+i;u8 a=font82_alpha[g->offset+n/2];a=(n&1)?a&15:a>>4;if(a)alpha82(x+g->dx+(int32_t)i,y+g->dy+(int32_t)j,color,a*17);
 }
}
static void text82(u32 x,u32 y,const char *s,u32 font,u32 color){while(*s){u8 c=code81(&s);if(x+font82_glyph[font][c].advance>=S->width)break;glyph82((int32_t)x,(int32_t)y,c,font,color);x+=font82_glyph[font][c].advance;}}
static void center82(u32 y,const char *s,u32 font,u32 color){u32 w=width82(s,font);text82(w<S->width?(S->width-w)/2:4,y,s,font,color);}
static void line82(int32_t x0,int32_t y0,int32_t x1,int32_t y1,u32 color,u32 alpha){
 int32_t dx=x1>x0?x1-x0:x0-x1,dy=y1>y0?y0-y1:y1-y0,sx=x0<x1?1:-1,sy=y0<y1?1:-1,err=dx+dy;
 for(u32 n=0;n<8192;n++){alpha82(x0,y0,color,alpha);if(x0==x1&&y0==y1)break;int32_t e=2*err;if(e>=dy){err+=dy;x0+=sx;}if(e<=dx){err+=dx;y0+=sy;}}
}
static void circle82(int32_t cx,int32_t cy,int32_t r,u32 color,u32 alpha,u32 filled){
 for(int32_t y=-r-1;y<=r+1;y++)for(int32_t x=-r-1;x<=r+1;x++){int32_t d=x*x+y*y;if(d<=r*r&&(filled||d>=(r-2)*(r-2)))alpha82(cx+x,cy+y,color,alpha);}
}
static u32 font_input82(void){return u81()->scale==3?2:1;}
static u32 bar_x82(void){return x82(234);}
static u32 bar_y82(void){return y82(610);}
static u32 bar_w82(void){return x82(1302)-bar_x82();}
static u32 bar_h82(void){return x82(105);}
static u32 text_x82(void){return bar_x82()+x82(190);}
static u32 text_right82(void){return bar_x82()+bar_w82()-x82(155);}
static u32 text_first82(void){
 volatile struct Ui81 *u=u81();u32 font=font_input82(),width=0,first=u->caret;
 while(first&&width+font82_glyph[font][(u8)u->input[first-1]].advance<text_right82()-text_x82()-8){first--;width+=font82_glyph[font][(u8)u->input[first]].advance;}
 return first;
}
static void mic82(int32_t cx,int32_t cy,u32 color){
 int32_t s=S->width>=800?1:0,r=s?4:3;circle82(cx,cy-6,r,color,255,0);
 line82(cx-r,cy-6,cx-r,cy+2,color,255);line82(cx+r,cy-6,cx+r,cy+2,color,255);
 line82(cx-r,cy+2,cx+r,cy+2,color,255);line82(cx-r-4,cy-1,cx-r-4,cy+5,color,255);line82(cx+r+4,cy-1,cx+r+4,cy+5,color,255);
 line82(cx-r-4,cy+5,cx,cy+9,color,255);line82(cx,cy+9,cx+r+4,cy+5,color,255);line82(cx,cy+9,cx,cy+14,color,255);line82(cx-5,cy+14,cx+5,cy+14,color,255);
}
static void ui82_input(void){
 volatile struct Ui81 *u=u81();volatile struct Ui82 *e=u82();u32 bx=bar_x82(),by=bar_y82(),w=bar_w82(),h=bar_h82(),r=h/2;
 if(e->anchor>u->length)e->anchor=u->caret;if(u->caret>u->length)u->caret=u->length;
 restore82(bx-12,by-12,w+24,h+24);
 for(u32 y=0;y<h;y++)for(u32 x=0;x<w;x++){
  int32_t dx=x<r?(int32_t)(r-x):x>=w-r?(int32_t)(x-(w-r)):0,dy=(int32_t)y-(int32_t)r;
  u32 d=(u32)(dx*dx+dy*dy);if(d>r*r)continue;
  u32 border=d>(r-2)*(r-2)||y<2||y>=h-2;
  u32 tint=u->contrast?0:mix82(0x124472,0xc8a8c6,x*255/w);
  u32 color=border?mix82(0x35daff,0xdde9ff,x*255/w):tint;
  put82((int32_t)(bx+x),(int32_t)(by+y),mix82(bg82(bx+x,by+y),color,border?(u->focus==0?220:140):u->contrast?255:94));
 }
 int32_t cy=(int32_t)(by+h/2),mx=(int32_t)(bx+x82(96)),sx=(int32_t)(bx+w-x82(90)),radius=(int32_t)x82(56);
 circle82(mx,cy,radius+5,0x15caff,u->focus==1?70:20,1);circle82(mx,cy,radius,u->provider&2?0x189dff:0x52667e,195,1);circle82(mx,cy,radius,0x6feaff,240,0);mic82(mx,cy,0x031d3a);
 circle82(sx,cy,radius,u->focus==7?0x4083b7:0x506587,145,1);circle82(sx,cy,radius,0xd5d9ff,u->focus==7?220:70,0);
 for(int32_t t=0;t<2;t++){line82(sx-3+t,cy-9,sx+6+t,cy,0xffffff,255);line82(sx+6+t,cy,sx-3+t,cy+9,0xffffff,255);}
 u32 font=font_input82(),x=text_x82(),y=by+(h-font82_sizes[font])/2-2,first=text_first82(),lo=e->anchor<u->caret?e->anchor:u->caret,hi=e->anchor>u->caret?e->anchor:u->caret;
 e->scroll_start=first;e->visible_end=first;
 if(!u->length)text82(x,y,"Escribe o habla tu petición...",font,0xc4d7ed);
 for(u32 i=first;i<u->length;i++){
  u32 a=font82_glyph[font][(u8)u->input[i]].advance;if(x+a>=text_right82())break;
  if(i>=lo&&i<hi)for(u32 yy=y;yy<y+font82_sizes[font]+4;yy++)for(u32 xx=x;xx<x+a;xx++)alpha82((int32_t)xx,(int32_t)yy,0x1776cc,210);
  glyph82((int32_t)x,(int32_t)y,(u8)u->input[i],font,0xffffff);x+=a;e->visible_end=i+1;
 }
 if(!u->focus&&lo==hi){x=text_x82();for(u32 i=first;i<u->caret;i++)x+=font82_glyph[font][(u8)u->input[i]].advance;line82((int32_t)x,(int32_t)y,(int32_t)x,(int32_t)y+font82_sizes[font]+2,0xeeffff,255);}
}
static u32 state82(void){
 volatile struct Ui81 *u=u81();volatile struct Ui82 *e=u82();if(e->audio_active)return 3;if(u->listening&&e->mic_ready)return 1;
 if(u->pending||u->browsing||u->listening)return 2;if((int32_t)(e->reply_until-ticks82())>0)return 3;return 0;
}
static const int16_t sin82[64]={0,100,200,297,392,483,569,650,724,792,851,903,946,980,1004,1019,1024,1019,1004,980,946,903,851,792,724,650,569,483,392,297,200,100,0,-100,-200,-297,-392,-483,-569,-650,-724,-792,-851,-903,-946,-980,-1004,-1019,-1024,-1019,-1004,-980,-946,-903,-851,-792,-724,-650,-569,-483,-392,-297,-200,-100};
static void orb82(u32 state,u32 phase){
#ifdef SYSAI_INICIO_IA
 if(((volatile struct Ui81Ai *)((u64)u81()+UI81_AI))->active)return;
#endif
 int32_t cx=(int32_t)x82(771),cy=(int32_t)y82(270),r=(int32_t)x82(147);restore82((u32)(cx-r-12),(u32)(cy-r-12),(u32)(2*r+24),(u32)(2*r+24));
 if(!state)return;u32 color=state==1?0x38ddff:state==2?0xbb84ff:0xff8cff;
 for(u32 a=0;a<64;a++){int32_t x=cx+sin82[(a+16)&63]*(r+3)/1024,y=cy+sin82[a]*(r+3)/1024;u32 alpha=70+((a+phase)&15)*10;circle82(x,y,1,color,alpha,1);}
 for(int32_t x=-r;x<r;x++){u32 a=((u32)(x+r)*64/(u32)(2*r)+phase)&63;int32_t y=cy+sin82[a]*(r/5)/1024;alpha82(cx+x,y,color,160);alpha82(cx+x,y+1,color,70);}
}
static void status82(void){
 volatile struct Ui81 *u=u81();volatile struct Ui82 *e=u82();u32 y=y82(751),h=x82(140);restore82(bar_x82(),y,bar_w82(),h);
 u32 state=state82(),font=u->scale==3?1:0;const char *label=state==1?"Escuchando...":state==2?(u->listening?"Preparando voz...":"Procesando..."):state==3?(e->audio_active?"Respuesta hablada...":"Respuesta lista"):"Listo para ayudarte";
 center82(y,label,1,state==1?0x36ddff:state==2?0xc5abff:state==3?0xffa1ff:0xd5e6ff);
 u32 x=bar_x82()+8,row=0,pos=0,line_h=font82_sizes[font]+4;const char *s=(const char *)u->response+u->response_offset;
 while(*s&&row<3){u8 c=code81(&s);u32 a=font82_glyph[font][c].advance;if(x+a>bar_x82()+bar_w82()-12){x=bar_x82()+8;row++;if(row>=3)break;}glyph82((int32_t)x,(int32_t)(y+27+row*line_h),c,font,0xe7edfa);x+=a;pos++;}
 (void)pos;
}
static void footer82(void){
 volatile struct Ui81 *u=u81();u32 y=S->height-48;restore82(0,y,S->width,48);
 for(u32 j=y;j<S->height;j++)for(u32 x=0;x<S->width;x++)alpha82((int32_t)x,(int32_t)j,0x04102a,65);
 text82(20,y+11,"Accesibilidad",0,u->focus>=4&&u->focus<=6?0x60e7ff:0xffffff);
 text82(S->width<1000?140:170,y+11,u->listening?(u82()->mic_ready?"Escuchando":"Preparando voz"):u->provider&2?"Voz disponible":"Voz no disponible",0,0xd4e7ff);
 text82(S->width-260,y+11,"Leer F3",0,u->focus==2?0x60e7ff:0xffffff);text82(S->width-175,y+11,"Escritorio F4",0,u->focus==3?0x60e7ff:0xffffff);text82(S->width-62,y+11,"Ayuda",0,u->focus==6?0x60e7ff:0xffffff);hint86();
}
static void menu82(void){
 if(!u82()->menu)return;u32 x=16,y=S->height-224,w=260;for(u32 j=0;j<172;j++)for(u32 i=0;i<w;i++)put82((int32_t)(x+i),(int32_t)(y+j),mix82(bg82(x+i,y+j),0x071a32,232));
 const char *labels[4]={"F5  Tamano de texto","F6  Alto contraste","F7  Ayuda","F8  Menos animacion"};
 for(u32 i=0;i<4;i++)text82(x+12,y+12+i*38,labels[i],0,u82()->menu_index==i?0x62eaff:0xffffff);
}
static void clock82(u32 force){
 volatile struct Ui82 *e=u82();volatile struct Utc482Info *n=(void *)SYSAI_UTC482_ADDRESS;u32 now=ticks82();
 if(!force&&now-e->clock_tick<500)return;e->clock_tick=now;
 if(n->magic!=SYSAI_UTC482_MAGIC||!n->refresh_api)return;
 if(!((int(*)(void))n->refresh_api)()){e->clock_valid=0;return;}
 if(!force&&e->clock_valid&&e->clock_hour==n->value.hour&&e->clock_minute==n->value.minute)return;
 e->clock_valid=1;e->clock_hour=n->value.hour;e->clock_minute=n->value.minute;e->clock_day=n->value.day;e->clock_month=n->value.month;e->clock_year=n->value.year;
 u32 x=S->width-150;restore82(x,margin82()+12,150,83);char s[20];s[0]='0'+e->clock_hour/10;s[1]='0'+e->clock_hour%10;s[2]=':';s[3]='0'+e->clock_minute/10;s[4]='0'+e->clock_minute%10;s[5]=0;text82(x,margin82()+12,s,3,0xffffff);
 s[0]='0'+e->clock_day/10;s[1]='0'+e->clock_day%10;s[2]='/';s[3]='0'+e->clock_month/10;s[4]='0'+e->clock_month%10;s[5]='/';s[6]='0'+e->clock_year/1000%10;s[7]='0'+e->clock_year/100%10;s[8]='0'+e->clock_year/10%10;s[9]='0'+e->clock_year%10;s[10]=0;text82(x,margin82()+55,s,0,0xffffff);text82(x+98,margin82()+58,"UTC",0,0xd6e2f7);
}
static void draw82(void){
 if(!home81()||!S->ready)return;volatile struct Ui81 *u=u81();volatile struct Ui82 *e=u82();hide69();
 u32 full=!e->initialized||e->last_scale!=u->scale||e->last_contrast!=u->contrast;
 if(!e->initialized){e->anchor=u->caret;}
 if(full){restore82(0,0,S->width,S->height);e->full_draws++;text82(32,margin82()+10,"SYSTEM",S->width<800?2:3,0xffffff);text82(32+width82("SYSTEM ",S->width<800?2:3),margin82()+10,"AI",S->width<800?2:3,0x12b7ff);text82(32,margin82()+53,"Tu sistema, tu asistente",1,0xd3e1f7);
  u32 f=S->width<800?3:4,w=width82("SYSTEM AI",f),x=(S->width-w)/2;text82(x,y82(439),"SYSTEM",f,0xffffff);text82(x+width82("SYSTEM ",f),y82(439),"AI",f,0x08b8ff);center82(y82(524),"¿Qué quieres hacer?",S->width<800?2:3,0xffffff);clock82(1);
 }
 u32 state=state82();e->observed_states|=1u<<state;if(state!=e->drawn_state){orb82(state,e->phase++);e->drawn_state=state;e->last_anim=ticks82();}
 e->initialized=1;e->last_scale=u->scale;e->last_contrast=u->contrast;ui82_input();status82();footer82();menu82();
#ifdef SYSAI_INICIO_IA
 ((u64(*)(u64,u64))EXT_VA)(7,0);
#endif
 e->dirty_draws++;show69();
}
#ifdef SYSAI_INICIO_IA
/* Called directly by IA.MOD between words: the conversation panel (INICIO.BIN) and the status line. */
static void ai_draw82(void){if(!home81())return;hide69();((u64(*)(u64,u64))EXT_VA)(7,0);status82();show69();}
#endif
static void input_draw82(void){if(!home81())return;hide69();ui82_input();show69();u82()->dirty_draws++;}
static u32 index82(u32 x){
 volatile struct Ui81 *u=u81();volatile struct Ui82 *e=u82();if(x<text_x82())return e->scroll_start?e->scroll_start-1:0;if(x>text_right82())return e->visible_end<u->length?e->visible_end+1:u->length;
 u32 px=text_x82(),font=font_input82();for(u32 i=e->scroll_start;i<u->length;i++){u32 a=font82_glyph[font][(u8)u->input[i]].advance;if(x<px+a/2)return i;px+=a;if(px>=text_right82())return i+1;}return u->length;
}
static void delete_selection82(void){
 volatile struct Ui81 *u=u81();volatile struct Ui82 *e=u82();u32 lo=e->anchor<u->caret?e->anchor:u->caret,hi=e->anchor>u->caret?e->anchor:u->caret;
 if(hi>u->length)hi=u->length;if(lo>hi)lo=hi;for(u32 i=lo;i+hi-lo<=u->length;i++)u->input[i]=u->input[i+hi-lo];u->length-=hi-lo;u->caret=lo;e->anchor=lo;
}
static u32 key82(u32 key){
 if(!home81())return 0;volatile struct Ui81 *u=u81();volatile struct Ui82 *e=u82();u32 shift=*(volatile u8 *)0x6100c&3;
 if(key==519){e->reduce_motion^=1;draw82();return 1;}
 if(e->menu){if(key==27){e->menu=0;e->initialized=0;draw82();return 1;}if(key==9||key==262||key==261){e->menu_index=(e->menu_index+(key==261?3:1))&3;draw82();return 1;}if(key==13){u32 id=e->menu_index;e->menu=0;e->initialized=0;if(id==3){e->reduce_motion^=1;draw82();}else ui81_key(516+id);return 1;}}
 if(key==13&&u->focus==7){ui81_submit(1);return 1;}
 if(key==256||key==257||key==258||key==259){
  u32 selected=e->anchor!=u->caret;
  if(!shift&&selected&&(key==256||key==257))u->caret=key==256?(e->anchor<u->caret?e->anchor:u->caret):(e->anchor>u->caret?e->anchor:u->caret);
  else if(key==256&&u->caret)u->caret--;else if(key==257&&u->caret<u->length)u->caret++;else if(key==258)u->caret=0;else if(key==259)u->caret=u->length;
  if(!shift)e->anchor=u->caret;input_draw82();return 1;
 }
 if(key==8||key==260){
  if(e->anchor!=u->caret)delete_selection82();else if(key==8&&u->caret){e->anchor=u->caret-1;delete_selection82();}else if(key==260&&u->caret<u->length){e->anchor=u->caret+1;delete_selection82();}input_draw82();return 1;
 }
 if((key>=32&&key<=126)||(key>=128&&key<=255)){if(e->anchor!=u->caret)delete_selection82();e->anchor=u->caret<u->length||u->length<127?u->caret+1:u->caret;}
 if(key==27)e->anchor=0;return 0;
}
static void mouse82(void){
 if(!home81()||!C69->mouse_ready)return;volatile struct Ui81 *u=u81();volatile struct Ui82 *e=u82();u32 buttons=*(volatile u32 *)0x6141c,x=C69->x,y=C69->y,down=(buttons&1)&&!(u->mouse_buttons&1),up=!(buttons&1)&&(u->mouse_buttons&1);
 if(down){
  if(e->menu){u32 top=S->height-224;if(x>=16&&x<276&&y>=top&&y<top+172){e->menu_index=(y-top)/38;if(e->menu_index>3)e->menu_index=3;key82(13);}else{e->menu=0;e->initialized=0;draw82();}}
  else if(y>=bar_y82()&&y<bar_y82()+bar_h82()&&x>=bar_x82()&&x<bar_x82()+bar_w82()){
   if(x<text_x82()-12){u->focus=1;voice81();}
   else if(x>text_right82()+8){u->focus=7;ui81_submit(1);}
   else {u->focus=0;u32 i=index82(x);u->caret=i;if(e->last_click&&ticks82()-e->last_click<30&&i==e->last_index){u32 lo=i,hi=i;while(lo&&u->input[lo-1]!=' ')lo--;while(hi<u->length&&u->input[hi]!=' ')hi++;e->anchor=lo;u->caret=hi;e->dragging=0;}else{e->anchor=i;e->dragging=1;}e->last_click=ticks82();e->last_index=i;input_draw82();}
  }else if(y>S->height-48){if(x<150){e->menu=1;e->menu_index=0;draw82();}else if(x<x82(600)){u->focus=1;voice81();}else if(x>S->width-75)ui81_key(518);else if(x>S->width-190)ui81_key(515);else if(x>S->width-275)ui81_key(514);}
 }
 if(e->dragging&&(buttons&1)){u32 i=index82(x);if(i!=u->caret){u->caret=i;input_draw82();}}
 if(up)e->dragging=0;u->mouse_buttons=buttons;
}
static void tick82(void){
 if(!home81())return;volatile struct Ui82 *e=u82();u32 now=ticks82(),state=state82();e->observed_states|=1u<<state;mouse82();
 if(state!=e->drawn_state||((state&&!e->reduce_motion)&&now-e->last_anim>=12)){
  hide69();orb82(state,e->phase++);if(state!=e->drawn_state){status82();footer82();menu82();}show69();if(state&&!e->reduce_motion)e->animation_frames++;e->last_anim=now;e->drawn_state=state;
 }
 if(now-e->clock_tick>=500){hide69();clock82(0);show69();}
}
