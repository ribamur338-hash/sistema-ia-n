/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The Asistente window: "ia ventana" (and "ia ventana lama", from the lama IA > Asistente).
 * The AI's own window, on the framebuffer, without the kernel's Inicio page. It takes the screen,
 * asks the same engine as the console, and gives the screen back. Console text is silenced while
 * it is open (S->silent) so nothing draws over it. */
/* nucleo2: the screen copy, the picture of Inicio and the text are the AI's own memory (ia.c, w_memory). */
#define W_SAVED (S->wsaved)
#define W_BYTES 0x10000u
#define W_TEXT (S->wtext)
#define IA_PICTURE_VA ((u64)S->wpicture)
#define W_S (V->width>=1600?2u:1u)
#define W_TH (30*W_S)
#define W_IH (36*W_S)
#define W_SH (24*W_S)
#define W_RH (18*W_S)
#define W_BG 0x07101bu
#define W_BAR 0x0b1f33u
#define W_LINE 0x19cfffu
#define W_TEXTC 0xe7edfau
#define W_ME_BOX 0x0b5a8fu
#define W_AI_BOX 0x16283bu
#define W_SOFT 0x9ab7c9u
#define W_BOX 0x041b2cu
#define W_CLOSE 0xc42b1cu
#define W_PW 12u
#define W_PH 18u
/* sa..sb: the text marked with the pointer (user, 2026-11-13: "el puntero tiene que poder marcar cualquier texto y
 * copiarlo"), as offsets in W_TEXT; drag while the button is held. tx..brows: where the bubble put its text. */
struct WinPtr {u32 x,y,on,buttons;u64 mx,my;u32 under[W_PW*W_PH];u32 sa,sb,sel,drag,tx,ty,bcols,bfirst,brows;};
#define WP (S->wptr)
#define W_MARK 0x19cfffu
static int w_marked(u32 i){struct WinPtr *p=WP;if(!p->sel)return 0;u32 a=p->sa<p->sb?p->sa:p->sb,b=p->sa<p->sb?p->sb:p->sa;return i>=a&&i<b;}
/* The offset in t[0..n) of the letter at (row,col) as the wrapping below lays it out (end of row if past it). */
static u32 w_index(const char *t,u32 n,u32 cols,u32 trow,u32 tcol){
 u32 row=0,col=0,res=~0u;
 for(u32 i=0;i<n;i++){u8 c=(u8)t[i];int nl=c=='\n';
  if(c==' '&&col){u32 l=1;for(u32 k=i+1;k<n&&t[k]!=' '&&t[k]!='\n';k++)l++;if(col+l>cols)nl=1;}
  if(nl){if(row==trow&&res==~0u)res=i;row++;col=0;if(row>trow)return res==~0u?i:res;continue;}
  if(col>=cols){row++;col=0;if(row>trow)return res==~0u?i:res;}
  if(row==trow){if(col==tcol)return i;if(col<tcol)res=i+1;}
  col++;}
 return res==~0u?n:res;
}
static void w_copy(u32 a,u32 b);   /* ia/copiar.h */
/* ---- The question in a task of its own (2026-12-24, user: "mientras lee, piensa o escribe no funciona nada mas") ----
 * The window goes on with its keys, mouse and voice, and can be left while the AI answers. Only the window draws: the
 * task leaves its text and its status here (wq_dirty, wq_st) and the window's loop paints them (w_pump).
 * wq_owner = 1: the window was left first, and the task gives the AI back when it ends (srv_tail, ia.c). */
#define WQ_PAGES 256u
static volatile u32 wq_busy,wq_owner,wq_dirty,wq_id,wq_st;static u32 wq_ca,wq_cb;static char wq_line[204],wq_status[160];static u8 *wq_stack;
static int w_in_ask(void){return wq_busy&&K->tarea_actual()==wq_id;}
static void wq_e9(const char *s){while(*s)__asm__ volatile("outb %0,$0xe9"::"a"(*s++));}   /* debug console, as ACCESO */
static u64 wq_lock(void){u64 f;__asm__ volatile("pushfq\npopq %0\ncli":"=r"(f)::"memory");return f;}
static void wq_unlock(u64 f){if(f&0x200)__asm__ volatile("sti":::"memory");}
static void w_save_conv(void);
static u32 w_pack(u32 c){return (((c>>16)&255)*((1u<<V->rs)-1)/255)<<V->rp|(((c>>8)&255)*((1u<<V->gs)-1)/255)<<V->gp|((c&255)*((1u<<V->bs)-1)/255)<<V->bp;}
static void w_px(u32 x,u32 y,u32 c){if(x>=V->width||y>=V->height)return;if(S->wtgt){S->wtgt[(u64)y*V->width+x]=c;return;}volatile u8 *p=(void *)(V->virt+(u64)y*V->pitch+(u64)x*(V->bpp/8));for(u32 i=0;i<V->bpp/8;i++)p[i]=(u8)(c>>(i*8));}
static u32 w_get(u32 x,u32 y){if(x>=V->width||y>=V->height)return 0;const volatile u8 *p=(void *)(V->virt+(u64)y*V->pitch+(u64)x*(V->bpp/8));u32 c=0;for(u32 i=0;i<V->bpp/8;i++)c|=(u32)p[i]<<(i*8);return c;}
static void w_rect(u32 x,u32 y,u32 w,u32 h,u32 rgb){
 if(x>=V->width||y>=V->height)return;if(w>V->width-x)w=V->width-x;if(h>V->height-y)h=V->height-y;u32 c=w_pack(rgb);
 for(u32 j=0;j<h;j++){if(S->wtgt||V->bpp==32){u32 *d=S->wtgt?S->wtgt+(u64)(y+j)*V->width+x:(u32 *)(V->virt+(u64)(y+j)*V->pitch+(u64)x*4);u64 n=w;__asm__ volatile("rep stosl":"+D"(d),"+c"(n):"a"(c):"memory");}else for(u32 i=0;i<w;i++)w_px(x+i,y+j,c);}
}
/* One opaque character cell: repainting never flickers. */
static void w_cell(u32 x,u32 y,u8 ch,u32 fg,u32 bg){u32 s=W_S;const volatile u8 *f=(const void *)(0xb000ull+(u32)ch*16);for(u32 r=0;r<16;r++){u8 bits=f[r];for(u32 k=0;k<8;k++){u32 c=bits&(128>>k)?fg:bg;for(u32 a=0;a<s;a++)for(u32 b=0;b<s;b++)w_px(x+k*s+b,y+r*s+a,c);}}}
static void w_cell16(u32 x,u32 y,const u16 *rows,u32 w,u32 fg,u32 bg){u32 s=W_S;for(u32 r=0;r<16;r++){u32 bits=rows[r];for(u32 k=0;k<w;k++){u32 c=bits&(0x8000u>>k)?fg:bg;for(u32 a=0;a<s;a++)for(u32 b=0;b<s;b++)w_px(x+k*s+b,y+r*s+a,c);}}}
/* max cells; a letter of two bytes (include/idioma.h) is drawn whole or not at all. */
static void w_str(u32 x,u32 y,const char *t,u32 rgb,u32 bg,u32 max){u32 f=w_pack(rgb),b=w_pack(bg),i=0;while(i<max&&*t){u16 rows[16];const char *o=t;u32 w=tecla_letra16(K,&t,rows);if(i+w/8>max){t=o;break;}w_cell16(x+i*8*W_S,y,rows,w,f,b);i+=w/8;}}
static u32 w_shape(u32 x,u32 y){if(y<12)return x>y?0:(x==0||x==y||y==11)?1:2;if(y<W_PH&&x>=3&&x<=6)return (x==3||x==6||y==W_PH-1)?1:2;return 0;}
static void w_ptr_hide(void){struct WinPtr *p=WP;if(!p->on)return;for(u32 j=0;j<W_PH;j++)for(u32 i=0;i<W_PW;i++)if(w_shape(i,j))w_px(p->x+i,p->y+j,p->under[j*W_PW+i]);p->on=0;}
static void w_ptr_show(void){struct WinPtr *p=WP;if(p->on)return;u32 black=w_pack(0),white=w_pack(0xffffff);for(u32 j=0;j<W_PH;j++)for(u32 i=0;i<W_PW;i++){u32 k=w_shape(i,j);if(k){p->under[j*W_PW+i]=w_get(p->x+i,p->y+j);w_px(p->x+i,p->y+j,k==1?black:white);}}p->on=1;}
/* The conversation as bubbles: yours on the left, the AI's on the right, each as wide as its text.
 * It is painted in memory and copied in one go, so nothing flickers while the answer grows. */
static u32 w_wrap(const char *t,u32 n,u32 cols,u32 *longest,s32 x,s32 y,u32 fg,u32 bg,s32 top,s32 bottom,int draw){
 u32 s=W_S,row=0,col=0,most=0,f=draw?w_pack(fg):0,b=draw?w_pack(bg):0;
 for(u32 i=0;i<n;){
  u8 c=(u8)t[i];int newline=c=='\n';
  /* A Cyrillic or Chinese letter is two or three bytes and one or two cells (include/teclado.h). */
  u32 len=1,wc=1,gw=8;u16 rows[16];
  if((c>=1&&c<=8)||c==TECLA_HAN){const char *p=t+i;gw=tecla_letra16(K,&p,rows);len=(u32)(p-(t+i));if(i+len>n)len=n-i;wc=gw/8;}
  if(c==' '&&col){u32 w=1;for(u32 k=i+1;k<n&&t[k]!=' '&&t[k]!='\n';k++)w++;if(col+w>cols)newline=1;}
  if(newline){if(col>most)most=col;row++;col=0;i++;continue;}
  if(col+wc>cols&&col){if(col>most)most=col;row++;col=0;}
  if(draw){s32 py=y+(s32)(row*W_RH);if(py>=top&&py+(s32)(16*s)<=bottom){int m=w_marked((u32)(t-W_TEXT)+i);u32 fc=m?w_pack(0):f,bc=m?w_pack(W_MARK):b,px=(u32)(x+(s32)(col*8*s));
   if(len>1)w_cell16(px,(u32)py,rows,gw,fc,bc);else w_cell(px,(u32)py,c,fc,bc);}}
  col+=wc;i+=len;
 }
 if(col>most)most=col;if(longest)*longest=most;return row+1;
}
/* Rectangle with its corners cut, clipped to the rows [top,bottom). */
static void w_round(s32 x,s32 y,u32 w,u32 h,u32 color,s32 top,s32 bottom){
 u32 s=W_S;for(u32 j=0;j<h;j++){s32 py=y+(s32)j;if(py<top||py>=bottom)continue;u32 d=j<h-1-j?j:h-1-j,in=d<s?4*s:d<2*s?2*s:d<4*s?s:0;w_rect((u32)(x+(s32)in),(u32)py,w-2*in,1,color);}
}
/* The next message at i: yours runs to a blank line, the AI's to the next one of yours. */
static u32 w_message(u32 i,u32 *from,u32 *to,int *mine){
 const char *T=W_TEXT;u32 n=S->wlen;while(i<n&&T[i]=='\n')i++;if(i>=n)return 0;
 *mine=T[i]=='>'&&i+1<n&&T[i+1]==' ';*from=*mine?i+2:i;u32 e=*from;
 for(;e<n;e++){if(T[e]!='\n'||e+1>=n||T[e+1]!='\n')continue;if(*mine||(e+3<n&&T[e+2]=='>'&&T[e+3]==' '))break;}
 *to=e;while(*to>*from&&T[*to-1]=='\n')(*to)--;return e;
}
/* ---- The Inicio scene ----
 * MONDAT.BIN left a picture of the Inicio page at W_SAVED. It is shown unchanged, with the question
 * written in the page's own box and the conversation in a see-through bubble from under the clock
 * down to "Que quieres hacer", with a scroll bar. Positions: the page's 1536-wide design, ui82. */
static u32 sc_x(u32 v){return v*V->width/1536;}
static u32 sc_y(u32 v){u32 vh=V->width*2/3,m=V->height>vh?(V->height-vh)/2:0;return m+v*V->width/1536;}
static const u8 *sc_saved(u32 x,u32 y){return (const u8 *)IA_PICTURE_VA+(u64)y*V->pitch+(u64)x*(V->bpp/8);}
static void sc_restore(u32 x,u32 y,u32 w,u32 h){u32 bytes=V->bpp/8;for(u32 j=0;j<h&&y+j<V->height;j++){u8 *d=(void *)(V->virt+(u64)(y+j)*V->pitch+(u64)x*bytes);const u8 *q=sc_saved(x,y+j);u64 n=(u64)w*bytes;__asm__ volatile("rep movsb":"+D"(d),"+S"(q),"+c"(n)::"memory");}}
/* Paints over a strip of the picture with the pixel just beside it, row by row. */
static void sc_erase(u32 x0,u32 x1,u32 from_x,u32 y,u32 h){u32 bytes=V->bpp/8;for(u32 j=0;j<h&&y+j<V->height;j++){const u8 *c=sc_saved(from_x,y+j);for(u32 x=x0;x<x1;x++){u8 *d=(u8 *)sc_saved(x,y+j);for(u32 b=0;b<bytes;b++)d[b]=c[b];}}}
static void sc_glyph(u32 x,u32 y,u8 ch,u32 c){u32 s=W_S;const volatile u8 *f=(const void *)(0xb000ull+(u32)ch*16);for(u32 r=0;r<16;r++){u8 bits=f[r];for(u32 k=0;k<8;k++)if(bits&(128>>k))for(u32 a=0;a<s;a++)for(u32 b=0;b<s;b++)w_px(x+k*s+b,y+r*s+a,c);}}
static void sc_glyph16(u32 x,u32 y,const u16 *rows,u32 w,u32 c){u32 s=W_S;for(u32 r=0;r<16;r++){u32 bits=rows[r];for(u32 k=0;k<w;k++)if(bits&(0x8000u>>k))for(u32 a=0;a<s;a++)for(u32 b=0;b<s;b++)w_px(x+k*s+b,y+r*s+a,c);}}
/* The letter at t[i]: its bytes and cells (a Cyrillic or Chinese one is two or three bytes, include/teclado.h). */
static u32 w_letter(const char *t,u32 i,u32 n,u32 *cells,u16 rows[16],u32 *gw){u8 c=(u8)t[i];*cells=1;*gw=8;
 if(!((c>=1&&c<=8)||c==TECLA_HAN))return 1;const char *p=t+i;*gw=tecla_letra16(K,&p,rows);u32 len=(u32)(p-(t+i));if(i+len>n)len=n-i;*cells=*gw/8;return len;}
static void sc_string(u32 x,u32 y,const char *t,u32 n,u32 rgb){u32 c=w_pack(rgb),s=W_S;const char *e=t;while((u32)(e-t)<n&&*e)e++;
 for(u32 i=0;t<e;){u16 rows[16];u32 w=tecla_letra16(K,&t,rows);for(u32 r=0;r<16;r++){u32 bits=rows[r];for(u32 k=0;k<w;k++)if(bits&(0x8000u>>k))for(u32 a=0;a<s;a++)for(u32 bb=0;bb<s;bb++)w_px(x+(i*8+k)*s+bb,y+r*s+a,c);}i+=w/8;}}
/* The box text of the picture and whatever the old assistant had written under it are taken out. */
static void sc_clean(void){
 u32 s=W_S,y=sc_y(660)-10*s;sc_erase(sc_x(422)-2,sc_x(1150),sc_x(1150)+2,y,22*s);
 sc_erase(sc_x(234),sc_x(1302),sc_x(232),sc_y(780),24*s);
}
/* Where a typed line starts showing so its end fits in cols cells, and how many cells it shows from there (a Cyrillic
 * letter is two bytes and one cell, include/teclado.h). */
static u32 w_from(const char *q,u32 cols,u32 *cells){const char *t=q;u32 c=tecla_ancho16(K,q)/8;while(c+1>cols&&*t){u16 r[16];c-=tecla_letra16(K,&t,r)/8;}*cells=c;return (u32)(t-q);}
static void sc_input(const char *q,u32 n){
 u32 s=W_S,x=sc_x(422),y=sc_y(660)-8*s,cols=(sc_x(1150)-x)/(8*s)-1,shown,from=w_from(q,cols,&shown);w_ptr_hide();
 sc_restore(x-2,y-5*s,(cols+1)*8*s+4,26*s);
 /* With text in it the page's "Escribe..." goes: each row fades from one side of it to the other. */
 if(n&&V->bpp==32){u32 w=sc_x(342),t=(shown+1)*8*s;if(t>w)w=t;u32 x1=x+w;if(x1>sc_x(1150))x1=sc_x(1150);u32 rp=V->rp,gp=V->gp,bp=V->bp,span=x1-x+8;
  for(u32 j=0;j<26*s;j++){u32 yy=y-5*s+j,a=*(const u32 *)sc_saved(x-4,yy),b=*(const u32 *)sc_saved(x1+4,yy);for(u32 i=0;i<x1-x+2;i++){u32 l=i+4,m=span-l,c=((((a>>rp)&255)*m+((b>>rp)&255)*l)/span)<<rp|(((a>>gp)&255)*m+((b>>gp)&255)*l)/span<<gp|(((a>>bp)&255)*m+((b>>bp)&255)*l)/span<<bp;w_px(x-1+i,yy,c);}}}
 sc_string(x,y,q+from,n-from,0xffffffu);w_rect(x+shown*8*s,y+14*s,8*s,2*s,W_LINE);w_ptr_show();
}
/* The bubble keeps to the right of the page's logo, as big as its text needs and growing downward.
 * Tab or its + button widen it over the logo, only because the user asks. */
static void sc_measure(u32 cols,u32 *total,u32 *longest){
 const char *T=W_TEXT;u32 n=S->wlen,row=0,col=0,most=0;
 for(u32 i=0;i<n;){u8 c=(u8)T[i];int nl=c=='\n';u32 wc,gw;u16 rr[16];u32 len=w_letter(T,i,n,&wc,rr,&gw);
  if(c==' '&&col){u32 l=1;for(u32 k=i+1;k<n&&T[k]!=' '&&T[k]!='\n';k++)l++;if(col+l>cols)nl=1;}
  if(nl){if(col>most)most=col;row++;col=0;i++;continue;}if(col+wc>cols&&col){if(col>most)most=col;row++;col=0;}col+=wc;i+=len;}
 if(col>most)most=col;
 /* The blank lines at the end of the text take no room. */
 u32 e=n;while(e&&T[e-1]=='\n'){e--;if(row)row--;}
 *total=row+1;*longest=most;
}
/* How far a row d pixels from the top or bottom edge starts, on a corner arc of radius r. */
static u32 sc_inset(u32 d,u32 r){if(d>=r)return 0;u32 k=r-d,in=0;while(in<r&&(r-in)*(r-in)+k*k>r*r)in++;return in;}
static void sc_panel(void){
 if(!S->wlen)return; /* The bubble exists only once there is a question. */
 if(S->whide){w_ptr_hide();sc_restore(sc_x(234),sc_y(96),sc_x(1510)-sc_x(234),sc_y(512)-sc_y(96));w_ptr_show();return;}
 u32 s=W_S,W=V->width,ax0=S->wbig?sc_x(234):sc_x(940),ax1=sc_x(1510),ay0=sc_y(96),ay1=sc_y(512),pad=10*s,bar=12*s,full0=sc_x(234);
 u32 cols=(ax1-ax0-2*pad-bar)/(8*s),most_rows=(ay1-ay0-2*pad-16*s)/W_RH-1,total,longest,radius=16*s;
 if(!S->wback&&V->bpp==32)S->wback=raw_alloc((u64)W*V->height*4);if(!S->wback)return;
 sc_measure(cols,&total,&longest);u32 st=0;while(S->wstat[st])st++;if(st>longest)longest=st;if(longest<28)longest=28;if(longest>cols)longest=cols;if(st>longest)st=longest;
 u32 rows=total<most_rows?total:most_rows,x0=ax0,y0=ay0,w=longest*8*s+2*pad+bar,h=(rows+1)*W_RH+2*pad+16*s;
 w_ptr_hide();S->wtgt=S->wback;
 /* The whole area back from the picture first: a bubble that shrinks leaves nothing behind. */
 for(u32 j=ay0;j<ay1;j++){const u32 *q=(const u32 *)sc_saved(full0,j);u32 *d=S->wback+(u64)j*W+full0;u64 c=ax1-full0;__asm__ volatile("rep movsl":"+D"(d),"+S"(q),"+c"(c)::"memory");}
 /* See-through: 30 % of the panel colour over the picture, rounded corners, a thin light edge. */
 u32 rp=V->rp,gp=V->gp,bp=V->bp,edge=w_pack(W_LINE);
 for(u32 j=0;j<h;j++){const u32 *q=(const u32 *)sc_saved(x0,y0+j);u32 *d=S->wback+(u64)(y0+j)*W+x0;u32 dy=j<h-1-j?j:h-1-j,in=sc_inset(dy,radius),in2=sc_inset(dy+1,radius);
  for(u32 i=0;i<w;i++){u32 c=q[i],dx=i<w-1-i?i:w-1-i;if(dx<in){d[i]=c;continue;}if(dy<s||dx<in2+s){d[i]=edge;continue;}
   u32 r=(((c>>rp)&255)*7+0x07*3)/10,g=(((c>>gp)&255)*7+0x15*3)/10,b=(((c>>bp)&255)*7+0x2b*3)/10;d[i]=(r<<rp)|(g<<gp)|(b<<bp);}}
 /* The last rows that fit, or further back after the arrows. */
 const char *T=W_TEXT;u32 n=S->wlen,white=w_pack(0xffffffu),me=w_pack(W_LINE),tx=x0+pad,ty=y0+pad+16*s;
 {u32 most=total>rows?total-rows:0;if(S->wscroll>most)S->wscroll=most;
  u32 first=total>rows?total-rows-S->wscroll:0,row=0,col=0,fg=white,bol=1;
  for(u32 i=0;i<n;){u8 c=(u8)T[i];if(bol){fg=c=='>'?me:white;bol=0;}int nl=c=='\n';u32 wc,gw;u16 rr[16];u32 len=w_letter(T,i,n,&wc,rr,&gw);
   if(c==' '&&col){u32 l=1;for(u32 k=i+1;k<n&&T[k]!=' '&&T[k]!='\n';k++)l++;if(col+l>cols)nl=1;}
   if(nl){row++;col=0;bol=c=='\n';i++;continue;}if(col+wc>cols&&col){row++;col=0;}
   if(row>=first&&row-first<rows){u32 gx=tx+col*8*s,gy=ty+(row-first)*W_RH;int m=w_marked(i);if(m)w_rect(gx,gy,gw*s,16*s,W_MARK);
    if(len>1)sc_glyph16(gx,gy,rr,gw,m?0:fg);else sc_glyph(gx,gy,c,m?0:fg);}col+=wc;i+=len;}
  {struct WinPtr *wp=WP;wp->tx=tx;wp->ty=ty;wp->bcols=cols;wp->bfirst=first;wp->brows=rows;}}
 S->wtotal=total;S->wrows=rows;
 sc_string(tx,y0+h-pad-14*s,S->wstat,st,0xb9d3e6u);
 /* Minimize, maximize and close, as a window has them; the scroll bar when the text does not fit. */
 u32 bs=18*s,bx=x0+w-3*bs-radius/2,by=y0+4*s;
 {u32 c=0xe7edfau,mx=bx+bs/2,my=by+bs/2;w_rect(mx-4*s,my,8*s,s,c);
  mx+=bs;w_rect(mx-4*s,my-4*s,8*s,s,c);w_rect(mx-4*s,my+3*s,8*s,s,c);w_rect(mx-4*s,my-4*s,s,8*s,c);w_rect(mx+3*s,my-4*s,s,8*s,c);
  mx+=bs;for(u32 i=0;i<8*s;i++){w_rect(mx-4*s+i,my-4*s+i,s,s,c);w_rect(mx+3*s-i,my-4*s+i,s,s,c);}}
 S->wbx=bx;S->wby=by;S->wbs=bs;S->wx1=x0+w;S->wy0=y0;S->wy1=y0+h;
 {u32 sx=x0+w-bar,sy=y0+pad+bs+4*s,bh=h-2*pad-bs-4*s-radius/2,th=total>rows?bh*rows/total:bh;if(th<16*s)th=16*s;if(th>bh)th=bh;u32 at=sy+(total>rows?(u32)((u64)(bh-th)*(total-rows-S->wscroll)/(total-rows)):0);
  w_rect(sx,sy,bar-4*s,bh,0x24384cu);w_rect(sx,at,bar-4*s,th,W_LINE);}
 S->wtgt=0;
 for(u32 j=ay0;j<ay1;j++){u32 *d=(void *)(V->virt+(u64)j*V->pitch+(u64)full0*4);const u32 *q=S->wback+(u64)j*W+full0;u64 c=ax1-full0;__asm__ volatile("rep movsl":"+D"(d),"+S"(q),"+c"(c)::"memory");}
 w_ptr_show();__asm__ volatile("sfence":::"memory");S->drawn=tsc();
}
static void sc_status(const char *t){t=idioma_tr(K,t);u32 k=0;for(;k+1<sizeof(S->wstat)&&t[k];k++)S->wstat[k]=t[k];S->wstat[k]=0;sc_panel();}
static void w_paint_text(void){
 if(w_in_ask()){wq_dirty=1;return;}
 if(S->wmode){sc_panel();return;}
 u32 s=W_S,W=V->width,H=V->height;s32 top=(s32)(W_TH+s),bottom=(s32)(H-W_IH-W_SH);if(bottom<=top)return;
 const char *T=W_TEXT;u32 cols=(W-64*s)/(8*s)*3/4,padx=12*s,pady=8*s,gap=10*s;if(cols<16)cols=16;
 if(!S->wback&&V->bpp==32)S->wback=raw_alloc((u64)W*H*4);
 w_ptr_hide();S->wtgt=S->wback;w_rect(0,(u32)top,W,(u32)(bottom-top),W_BG);
 /* Height of everything, then the newest at the bottom unless the arrows went back. */
 u32 total=gap,i=0,from,to;int mine;
 while(S->wlen){i=w_message(i,&from,&to,&mine);if(!i)break;total+=w_wrap(T+from,to-from,cols,0,0,0,0,0,0,0,0)*W_RH+2*pady+gap;if(i>=S->wlen)break;}
 s32 view=bottom-top,y=top+(s32)gap;if((s32)total>view){s32 back=(s32)total-view,up=(s32)(S->wscroll*W_RH);if(up>back){up=back;S->wscroll=(u32)back/W_RH;}y=top-back+up+(s32)gap;}
 for(i=0;S->wlen;){
  i=w_message(i,&from,&to,&mine);if(!i)break;
  u32 most=0,rows=w_wrap(T+from,to-from,cols,&most,0,0,0,0,0,0,0);if(most<4)most=4;
  u32 w=most*8*s+2*padx,h=rows*W_RH+2*pady;s32 x=mine?(s32)(16*s):(s32)(W-16*s-w);u32 fill=mine?W_ME_BOX:W_AI_BOX,ink=mine?0xffffffu:W_TEXTC;
  if(y+(s32)h>top&&y<bottom){w_round(x,y,w,h,fill,top,bottom);w_wrap(T+from,to-from,cols,0,x+(s32)padx,y+(s32)pady,ink,fill,top,bottom,1);}
  y+=(s32)(h+gap);if(i>=S->wlen)break;
 }
 S->wtgt=0;
 if(S->wback)for(s32 j=top;j<bottom;j++){u32 *d=(void *)(V->virt+(u64)j*V->pitch);const u32 *q=S->wback+(u64)j*W;u64 c=W;__asm__ volatile("rep movsl":"+D"(d),"+S"(q),"+c"(c)::"memory");}
 w_ptr_show();__asm__ volatile("sfence":::"memory");S->drawn=tsc();
}
static void win_byte(u32 b){
 char *T=W_TEXT;
 if(S->wlen+4>=W_BYTES){u64 lf=wq_lock();wq_cb=0;WP->sel=0;WP->drag=0;u32 cut=S->wlen/2;while(cut<S->wlen&&T[cut]!=' '&&T[cut]!='\n')cut++;u32 k=S->wlen-cut;for(u32 i=0;i<k;i++)T[i]=T[cut+i];S->wlen=k;wq_unlock(lf);}
 T[S->wlen++]=(char)b;
 if(w_in_ask()){wq_dirty=1;return;}
 if(S->sink==TO_WINDOW&&S->tsc_hz&&tsc()-S->drawn>S->tsc_hz/2)w_paint_text();
}
static void win_text(const char *t){while(*t)win_byte((u8)*t++);}
static void w_status(const char *t){
 if(w_in_ask()){u32 k=0;wq_st=0;for(;k+1<sizeof(wq_status)&&t[k];k++)wq_status[k]=t[k];wq_status[k]=0;wq_st=1;return;}
 if(S->wmode){sc_status(t);return;}t=idioma_tr(K,t);u32 s=W_S,y=V->height-W_SH;w_ptr_hide();w_rect(0,y,V->width,W_SH,W_BAR);w_str(14*s,y+(W_SH-16*s)/2,t,W_SOFT,W_BAR,(V->width-28*s)/(8*s));w_ptr_show();}
static void w_input(const char *q,u32 n){
 if(S->wmode){sc_input(q,n);return;}
 u32 s=W_S,y=V->height-W_IH-W_SH,cols=(V->width-44*s)/(8*s),shown,from=w_from(q,cols,&shown);(void)n;w_ptr_hide();
 w_rect(0,y,V->width,W_IH,W_BG);w_round((s32)(12*s),(s32)(y+3*s),V->width-24*s,W_IH-6*s,W_LINE,(s32)y,(s32)(y+W_IH));w_round((s32)(13*s),(s32)(y+4*s),V->width-26*s,W_IH-8*s,W_BOX,(s32)y,(s32)(y+W_IH));
 u32 ty=y+(W_IH-16*s)/2;w_str(22*s,ty,q+from,W_TEXTC,W_BOX,cols);w_rect(22*s+shown*8*s,ty+13*s,8*s,2*s,W_LINE);w_ptr_show();
}
/* 2026-12-18: "-" in the Asistente of the lamas: the window goes away with its conversation and what was being
 * typed kept ("ia.minimizada"), and comes back the same from their footer or the same option. */
static u32 w_lama,w_guardada,w_qn;static char w_q[204];
static void w_frame(void){
 if(S->wmode)return;
 u32 s=W_S,W=V->width;char t[140];u32 k=fmt_s(t,0,idioma_tr(K,"Asistente"));if(any_loaded()){const char *mn=S->loaded?S->name:S->code_name;k=fmt_s(t,k,"  -  ");for(u32 i=0;i<95&&mn[i];i++)t[k++]=mn[i];}t[k]=0;
 w_ptr_hide();w_rect(0,0,W,V->height,W_BG);w_rect(0,0,W,W_TH,W_BAR);w_rect(0,W_TH-s,W,s,W_LINE);
 w_str(14*s,(W_TH-16*s)/2,t,W_LINE,W_BAR,(W-120*s)/(8*s));w_rect(W-44*s,0,44*s,W_TH-s,W_CLOSE);if(w_lama)w_rect(W-72*s,W_TH/2,12*s,2*s,0xffffffu);w_cell(W-26*s,(W_TH-16*s)/2,'X',w_pack(0xffffff),w_pack(W_CLOSE));w_ptr_show();
}
/* Spanish layout, as the console's: scan code to code page 437. */
static const u8 W_KEY[2][0x36]={
 {0,0,'1','2','3','4','5','6','7','8','9','0','\'',0xa8,0,0,'q','w','e','r','t','y','u','i','o','p','`','+',0,0,'a','s','d','f','g','h','j','k','l',0xa4,0,0xa7,0,0x87,'z','x','c','v','b','n','m',',','.','-'},
 {0,0,'!','"',0xfa,'$','%','&','/','(',')','=','?',0xad,0,0,'Q','W','E','R','T','Y','U','I','O','P','^','*',0,0,'A','S','D','F','G','H','J','K','L',0xa5,0,0xa6,0,0x80,'Z','X','C','V','B','N','M',';',':','_'}};
static u8 w_accent(u8 c){switch(c){case 'a':return 0xa0;case 'e':return 0x82;case 'i':return 0xa1;case 'o':return 0xa2;case 'u':return 0xa3;case 'A':return 'A';case 'E':return 0x90;default:return c;}}
static void w_screen(int restore){u32 pitch=V->pitch,h=V->height;for(u32 j=0;j<h;j++){u8 *fb=(void *)(V->virt+(u64)j*pitch),*m=W_SAVED+(u64)j*pitch;u64 n=pitch;if(restore){__asm__ volatile("rep movsb":"+D"(fb),"+S"(m),"+c"(n)::"memory");}else{__asm__ volatile("rep movsb":"+D"(m),"+S"(fb),"+c"(n)::"memory");}}}
/* The letter under the pointer, as an offset in W_TEXT; ~0 outside the text. Same layout as the painting. */
static u32 w_hit(u32 px,u32 py){
 struct WinPtr *wp=WP;u32 s=W_S;const char *T=W_TEXT;
 if(S->wmode){if(S->whide||!wp->bcols||px<wp->tx||py<wp->ty)return ~0u;u32 r=(py-wp->ty)/W_RH;if(r>=wp->brows)return ~0u;return w_index(T,S->wlen,wp->bcols,wp->bfirst+r,(px-wp->tx)/(8*s));}
 u32 W=V->width,H=V->height;s32 top=(s32)(W_TH+s),bottom=(s32)(H-W_IH-W_SH);if((s32)py<top||(s32)py>=bottom)return ~0u;
 u32 cols=(W-64*s)/(8*s)*3/4,padx=12*s,pady=8*s,gap=10*s;if(cols<16)cols=16;
 u32 total=gap,i=0,from,to;int mine;
 while(S->wlen){i=w_message(i,&from,&to,&mine);if(!i)break;total+=w_wrap(T+from,to-from,cols,0,0,0,0,0,0,0,0)*W_RH+2*pady+gap;if(i>=S->wlen)break;}
 s32 view=bottom-top,y=top+(s32)gap;if((s32)total>view){s32 back=(s32)total-view,up=(s32)(S->wscroll*W_RH);if(up>back)up=back;y=top-back+up+(s32)gap;}
 for(i=0;S->wlen;){
  i=w_message(i,&from,&to,&mine);if(!i)break;
  u32 most=0,rows=w_wrap(T+from,to-from,cols,&most,0,0,0,0,0,0,0);if(most<4)most=4;
  u32 w=most*8*s+2*padx,h=rows*W_RH+2*pady;s32 x=mine?(s32)(16*s):(s32)(W-16*s-w);
  if((s32)py>=y&&(s32)py<y+(s32)h&&(s32)px>=x&&(s32)px<x+(s32)w){s32 ry=(s32)py-y-(s32)pady,rx=(s32)px-x-(s32)padx;if(ry<0)ry=0;if(rx<0)rx=0;u32 r=(u32)ry/W_RH;if(r>=rows)r=rows-1;return from+w_index(T+from,to-from,cols,r,(u32)rx/(8*s));}
  y+=(s32)(h+gap);if(i>=S->wlen)break;
 }
 return ~0u;
}
static int w_mouse(void){
 struct WinPtr *p=WP;if(!MOUSE||!MOUSE->ready)return 0;s32 dx=MOUSE->x-(s32)p->x,dy=MOUSE->y-(s32)p->y;
 if(dx||dy){s32 nx=MOUSE->x,ny=MOUSE->y;if(nx<0)nx=0;if(ny<0)ny=0;if(nx>=(s32)V->width)nx=(s32)V->width-1;if(ny>=(s32)V->height)ny=(s32)V->height-1;w_ptr_hide();p->x=(u32)nx;p->y=(u32)ny;w_ptr_show();}
 u32 b=MOUSE->buttons,down=b&~p->buttons&1,up=p->buttons&~b&1;p->buttons=b;
 /* Marking: press on the text, drag, let go; what is marked goes to Portapapeles.txt. */
 if(down){u32 h=w_hit(p->x,p->y);if(h!=~0u){int had=p->sel;p->sa=p->sb=h;p->drag=1;p->sel=0;if(had)w_paint_text();return 0;}else if(p->sel){p->sel=0;w_paint_text();}}
 if(p->drag&&(b&1)&&(dx||dy)){u32 h=w_hit(p->x,p->y);if(h!=~0u&&h!=p->sb){p->sb=h;p->sel=p->sa!=p->sb;w_paint_text();}}
 if(p->drag&&up){p->drag=0;if(p->sel){u32 x=p->sa<p->sb?p->sa:p->sb,y=p->sa<p->sb?p->sb:p->sa;w_copy(x,y);}}
 if(S->wmode){if(down&&S->wlen&&!S->whide){u32 s=W_S;
  if(p->x>=S->wbx&&p->x<S->wbx+3*S->wbs&&p->y>=S->wby&&p->y<S->wby+S->wbs){u32 which=(p->x-S->wbx)/S->wbs;if(which==2)return 1;if(which==1){S->wbig=!S->wbig;S->wscroll=0;}else S->whide=1;sc_panel();}
  /* A click on the bubble's bar moves one page: above the middle back, below it forward. */
  else if(S->wtotal>S->wrows&&p->x>=S->wx1-14*s&&p->x<S->wx1&&p->y>=S->wy0&&p->y<S->wy1){if(p->y<(S->wy0+S->wy1)/2)S->wscroll+=S->wrows;else S->wscroll=S->wscroll>S->wrows?S->wscroll-S->wrows:0;sc_panel();}}
  return 0;}
 if(down&&w_lama&&p->y<W_TH&&p->x>=V->width-88*W_S&&p->x<V->width-44*W_S){w_guardada=1;return 1;}
 return down&&p->y<W_TH&&p->x>=V->width-44*W_S;
}
static void w_ready(void){
 if(wq_busy){w_status(wq_status);return;}
 char m[160];u32 k=0;
 if(!any_loaded())k=fmt_s(m,k,"Las IAs est\xa0n apagadas: enciende una con su bot\xa2n en Inicio. Esc cierra.");
 else if(S->last_gen||S->last_read){k=fmt(m,k,S->last_gen/100);m[k++]=',';k=fmt(m,k,S->last_gen/10%10);k=fmt_s(m,k," palabras/s; pregunta le\xa1" "da en ");k=fmt(m,k,S->last_read/100);m[k++]=',';k=fmt(m,k,S->last_read/10%10);k=fmt_s(m,k,S->wmode?" s. Esc cierra.":" s. Flechas: subir y bajar. Esc cierra.");}
 else k=fmt_s(m,k,"Escribe tu pregunta y pulsa Intro. Esc cierra.");
 m[k]=0;w_status(m);
}
/* While Chinese is being composed, its characters to choose in the status line (include/teclado.h). */
static void w_cands(const char *q,u32 n){static u32 shown;char c[80];if(tecla_candidatos(K,q,n,c,sizeof(c))){w_status(c);shown=1;}else if(shown){shown=0;w_ready();}}
/* The task: the question on a stack of its own, and the AI given back if the window is no longer there. */
static void run_bg(void (*fn)(void),u64 top);static void srv_tail(void);
__attribute__((used,noinline,force_align_arg_pointer)) static void wq_run(void){ask(wq_line,TO_WINDOW);win_text("\n\n");S->sink=TO_CONSOLE;w_save_conv();}
static void wq_task(void *arg){
 (void)arg;wq_id=K->tarea_actual();wq_e9("[ia: pregunta]\n");run_bg(wq_run,(u64)wq_stack+WQ_PAGES*4096ull);
 u64 f=wq_lock();u32 mine=wq_owner;wq_owner=0;wq_busy=0;wq_dirty=1;SRV.respondiendo=0;wq_unlock(f);
 /* A program it was asked to open, with nobody there to see it any more: not opened over something else. */
 wq_e9(mine?"[ia: contestada sin ventana]\n":"[ia: contestada]\n");
 if(mine){if(!SRV.burbuja&&!w_guardada)S->after[0]=0;srv_tail();}
}
static int wq_start(const char *q){
 if(!KAPI_HAS(K,tarea_fin))return 0;if(!wq_stack)wq_stack=K->alloc(WQ_PAGES);if(!wq_stack)return 0;
 u32 k=0;for(;k<sizeof(wq_line)-1&&q[k];k++)wq_line[k]=q[k];wq_line[k]=0;
 k=fmt_s(wq_status,0,"La IA est\xa0 pensando... (Esc la detiene)");wq_status[k]=0;
 SRV.parar=0;wq_owner=0;wq_id=~0u;wq_ca=wq_cb=0;wq_st=wq_dirty=1;SRV.respondiendo=1;wq_busy=1;
 if(K->tarea(wq_task,0,16)>=0)return 1;
 wq_busy=0;wq_st=0;SRV.respondiendo=0;return 0;
}
/* What the task left to show, twice a second at most while it writes. */
static void w_pump(void){
 if(wq_st){wq_st=0;w_status(wq_status);}
 if(wq_dirty&&(!wq_busy||tsc()-S->drawn>S->tsc_hz/2)){wq_dirty=0;w_paint_text();}
}
/* Asks; the answer comes while the window goes on. With no task to be had, as before: any key stops it. */
static void w_ask(char *q){
 S->whide=0;
 win_byte('>');win_byte(' ');win_text(q);win_text("\n\n");w_input("",0);w_paint_text();
 if(wq_start(q))return;
 w_status("La IA est\xa0 pensando... una tecla la detiene");S->sink=TO_WINDOW;
 /* The engine turns the typed text to UTF-8 and answers through win_byte. */
 ask(q,TO_WINDOW);win_text("\n\n");S->sink=TO_CONSOLE;w_paint_text();w_ready();w_save_conv();scan_drop();
}
enum {WIN_CONSOLE,WIN_LAMA,WIN_INICIO};
static void after_launch(void); /* ia/herramientas.h */
/* The voice mode (2026-12-21, include/acceso.h): what a blind user says while the bubble is open on Inicio. A question
 * goes to the AI like one typed; "adiós" closes the bubble. ACCESO.MOD does the system's orders itself. */
#include "../../include/acceso.h"
static struct Acceso *w_acceso(void){struct Acceso *a=0;LET_IN(a=(struct Acceso *)K->find("acceso"));return a&&a->magic==ACCESO_MAGIC?a:0;}
static void win_run(u32 from){
 u32 bur=SRV.burbuja;SRV.burbuja=0;
 if(!w_memory()){text("IA: sin pantalla grafica o sin memoria\n");return;}
 wq_e9(wq_busy?"[ia: ventana vuelve]\n":"[ia: ventana]\n");S->silent=1;S->wbig=0;S->whide=0;S->wstat[0]=0;u32 back=from==WIN_LAMA&&w_guardada;w_lama=from==WIN_LAMA;w_guardada=0;LET_IN(K->publish("ia.minimizada",0));if(!back&&!bur&&!wq_busy)S->wlen=0;S->wscroll=0;if(!wq_busy&&!bur)S->last_gen=S->last_read=0;
 struct WinPtr *p=WP;memset(p,0,sizeof(*p));p->x=MOUSE&&MOUSE->ready?(u32)MOUSE->x:V->width/2;p->y=MOUSE&&MOUSE->ready?(u32)MOUSE->y:V->height/2;p->buttons=MOUSE?MOUSE->buttons:0;
 scan_drop();S->wtecla=0;tecla_nueva();
 /* From Inicio the screen is the picture: the interface has just drawn it with its box empty. */
 S->wmode=from==WIN_INICIO;
 w_screen(0);
 if(S->wmode)move(S->wpicture,S->wsaved,(u64)V->pitch*V->height);
 w_frame();w_input("",0);w_status("");
 calibrate();w_frame();w_input("",0);w_paint_text();w_ready();
 char q[204];u32 n=0,shift=0,dead=0,busy=wq_busy,pend=0;q[0]=0;if(back||bur){n=w_qn;move(q,w_q,sizeof(q));w_input(q,n);}u8 fkey=0;u64 seen=0;u32 away=0;
 /* Sent from the Inicio box: the question is already asked. */
 if(from==WIN_INICIO&&any_loaded()&&!wq_busy&&SRV.pregunta[0]){n=0;u32 k=0;for(;k<200&&SRV.pregunta[k];k++)q[k]=SRV.pregunta[k];q[k]=0;SRV.pregunta[0]=0;if(k)w_ask(q);q[0]=0;busy=wq_busy;}
 for(;;){
  /* The AI asked to open a program (abrir_programa): the window closes so it can open. */
  if(S->after[0]&&!wq_busy)break;
  (void)seen;
  w_pump();
  if(busy&&!wq_busy){busy=0;w_pump();w_ready();if(wq_cb){u32 ca=wq_ca,cb=wq_cb;wq_cb=0;w_copy(ca,cb);}
   if(S->after[0])break;
   if(pend&&n&&any_loaded()){pend=0;S->wscroll=0;w_ask(q);busy=wq_busy;n=0;q[0]=0;}}
  int leave=w_mouse(),closing=0;
  /* Closed with its X: the answer is not wanted any more. */
  if(leave&&wq_busy&&!w_guardada)SRV.parar=1;
  {struct Acceso *ac=w_acceso();closing=ac&&ac->version>=3&&ac->cerrando;}
  if(S->wmode){struct Acceso *ac=w_acceso();
   if(ac&&ac->cerrar){ac->cerrar=0;leave=1;if(closing)away=1;else if(wq_busy)SRV.parar=1;}
   else if(ac&&ac->nuevo&&any_loaded()&&!wq_busy){u32 k=0;for(;k<200&&ac->pregunta[k];k++)q[k]=ac->pregunta[k];q[k]=0;ac->nuevo=0;S->wscroll=0;w_ask(q);busy=wq_busy;n=0;q[0]=0;continue;}}
  for(int kk;(kk=scan_next())>=0;){
   u8 k=(u8)kk;
   if(k==0x2a||k==0x36){shift=1;continue;}if(k==0xaa||k==0xb6){shift=0;continue;}if(k>=0x80||k==0xe0)continue;
   /* Esc while it answers stops the answer; then, or closing to open something else, the window. */
   if(k==0x01){if(wq_busy&&!SRV.parar&&!closing){SRV.parar=1;pend=0;w_status("Deteniendo la respuesta...");continue;}leave=1;break;}
   /* The function keys belong to the system: on Inicio they close the bubble and go on. */
   if(S->wmode&&((k>=0x3b&&k<=0x44)||k==0x57||k==0x58)){fkey=k;away=1;leave=1;break;}
   if(k==0x0f&&S->wmode){S->wbig=!S->wbig;S->wscroll=0;sc_panel();continue;}
   if(k==0x48||k==0x50){if(k==0x48)S->wscroll+=3;else S->wscroll=S->wscroll>3?S->wscroll-3:0;w_paint_text();continue;}
   if(k==0x0e){pend=0;if(n){u32 at=n;tecla_borra(q,&n,&at);q[n]=0;w_input(q,n);w_cands(q,n);}continue;}
   if(k==0x28){dead=1;continue;}
   if(k==0x1c){
    /* Chinese being composed: Enter keeps its letters (include/teclado.h). */
    if(tecla_intro()){w_input(q,n);w_ready();continue;}
    if(!n||!any_loaded())continue;q[n]=0;
    if(wq_busy){pend=1;w_status("Te contesto en cuanto acabe con la anterior.");continue;}
    S->wscroll=0;w_ask(q);busy=wq_busy;n=0;q[0]=0;break;
   }
   u8 c=k==0x39?' ':k<0x36?W_KEY[shift][k]:0;if(!c)continue;pend=0;if(dead){c=w_accent(c);dead=0;}
   /* In Russian the Latin keys write Cyrillic (include/teclado.h). */
   {u32 at=n;if(tecla_escribe(K,q,&n,&at,201,c)){q[n]=0;w_input(q,n);w_cands(q,n);}}
  }
  if(leave)break;
  LET_IN(__asm__ volatile("hlt"));
 }
 /* Left to go somewhere else while it answers: Inicio opens the bubble again when the user is back. */
 if(S->wmode&&away&&wq_busy)SRV.burbuja=1;
 if(w_guardada||SRV.burbuja){w_qn=n;q[n]=0;move(w_q,q,sizeof(q));}if(w_guardada)LET_IN(K->publish("ia.minimizada",1));w_lama=0;
 w_screen(1);S->wmode=0;S->silent=0;keys_forget();
 /* Which function key closed it (set 1): the caller acts on it (F4 opens the lamas). A program the AI was
  * asked to open opens now (ia/herramientas.h, after_launch). */
 S->wtecla=fkey;wq_e9(wq_busy?"[ia: ventana fuera, sigue contestando]\n":"[ia: ventana fuera]\n");
 if(!wq_busy&&!SRV.burbuja)after_launch();
}
