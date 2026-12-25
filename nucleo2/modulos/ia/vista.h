/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The AI looks at pictures (2026-12-21, user: an AI that sees images, "distancias, colores, entornos").
 * A model with an eye (Qwen3.5) has a second file next to it on the data disk: NAME.ojo beside NAME.gguf (the GGUF
 * "mmproj"), read the first time a picture is asked about. The picture is resized as the model was trained
 * (sides that are multiples of 32, bicubic), cut into pieces of 16x16 pixels, looked at by the eye (ojo.h), and its
 * vectors take the place of <|image_pad|> in the next question (feed).
 * ia mira ARCHIVO [pregunta] | ia mira pantalla [pregunta] */
#include "ojo.h"
/* JPEG, PNG and GIF: the browser's decoders (pack entry MOTOR, web5/js/imagen.c), loaded for a moment in a region of
 * their own as IMAGENES.MOD does, so IA.MOD carries no second copy. */
#define WR_BYTES 0x8000000ull
#define WR_DATA 0x7400000ull
#define WR_CODE 0x7600000ull
#define IMG_MAGIC 0x31474d49u
struct ImgJob {u32 magic,len;const u8 *data;u64 top,end;void (*yield)(void);u32 w,h;u32 *px;u32 frames,pad2;u16 delay[48];};
static u8 *motor_img(void){
 const struct BootInfo *b=K->boot_info();if(!b->pack)return 0;const u8 *p=(const u8 *)b->pack;u32 count=*(const u32 *)(p+16),bytes=0;const u8 *m=0;
 for(u32 i=0;i<count&&!m;i++){const char *n=(const char *)(p+64+i*20);if(same_n(n,"MOTOR",5)&&!n[5]){bytes=*(const u32 *)(p+64+i*20+16);m=p+*(const u32 *)(p+64+i*20+12);}}
 if(!m||bytes<64||*(const u64 *)m!=0x31544f4d324e534aull)return 0;
 u32 code=*(const u32 *)(m+8),data=*(const u32 *)(m+12),bss=*(const u32 *)(m+16),nrel=*(const u32 *)(m+20);
 if(64ull+code+data+nrel*4ull>bytes||code>0x200000||data+bss>0x100000)return 0;
 u8 *R=K->alloc(WR_BYTES/4096);if(!R)return 0;
 move(R+WR_CODE,m+64,code);move(R+WR_DATA,m+64+code,data);zero(R+WR_DATA+data,bss);
 const u32 *rel=(const u32 *)(m+64+code+data);
 for(u32 i=0;i<nrel;i++){u32 off=rel[i];if((off>=WR_DATA&&off+8<=WR_DATA+data)||(off>=WR_CODE&&off+8<=WR_CODE+code))*(u64 *)(R+off)+=(u64)R;}
 return R;
}
static int ia_decodifica(const u8 *d,u32 len,u8 *mem,u64 bytes,u32 *w,u32 *h,u32 **px){
 u8 *R=motor_img();if(!R){text("IA: falta el motor de imagenes (MOTOR)\n");return 0;}
 static struct ImgJob job;zero(&job,sizeof job);job.magic=IMG_MAGIC;job.len=len;job.data=d;job.top=(u64)mem;job.end=(u64)mem+bytes;job.frames=1;
 u32 r=((u32 (*)(struct ImgJob *))(R+WR_CODE+24))(&job);K->free(R,WR_BYTES/4096);
 if(!r||!job.px||!job.w||!job.h)return 0;*w=job.w;*h=job.h;*px=job.px;return 1;
}
/* Up to 1024 pieces (512x512 pixels, 256 vectors for the model): the eye's time grows with the square of this. */
#define VISTA_PIEZAS 1024u
#define VISTA_MIN_PX 65536u
static struct Ojo OJO;static int ojo_ok;static float *vista_vec,*vista_pix;static u32 vista_n,vista_gh,vista_gw,vista_pad=~0u;
/* The training (2026-12-21, user: "una pantalla en ia para que yo entrene la ia con imagenes", entrena.h): each picture
 * it is taught has its right description, IA/Vision/NOMBRE.txt, and its print, IA/Vision/NOMBRE.huella (the mean of
 * its eye vectors, of length 1). Looking at a picture, the descriptions of the two most alike that were taught go
 * with the question (vista_hint); vista_skip leaves one out (the practice must not see its own answer). */
static float *vista_huella;static char vista_hint[1700];static const char *vista_skip;
static const char *v_base(const char *n){const char *b=n;for(;*n;n++)if(*n=='/')b=n+1;return b;}
static u32 v_read(struct Disk *d,const char *name,u8 *o,u32 cap){u32 k=dir_find(name);if(k==DISCO_NADA||!DIR[k].bytes)return 0;u64 n=DIR[k].bytes;if(n>cap)n=cap;if(!blk(d,BUF,DIR[k].lba,(u32)((n+511)/512),0))return 0;memcpy(o,BUF,n);return (u32)n;}
static void v_ficha(char *o,const char *base,const char *ext){u32 k=fmt_s(o,0,"IA/Vision/");for(u32 i=0;base[i]&&k<80;i++)o[k++]=base[i];k=fmt_s(o,k,ext);o[k]=0;}
/* The right description: NOMBRE.jpg.txt as F3 keeps it, or NOMBRE.txt without the picture's extension (the batches
 * sent by the service, 2026-12-22). Returns whether it exists. */
static int v_desc(char *o,const char *base){
 v_ficha(o,base,".txt");if(dir_find(o)!=DISCO_NADA)return 1;
 u32 e=m_len(base);while(e&&base[e-1]!='.')e--;if(e<2)return 0;
 char b[96];if(e-1>=sizeof(b))return 0;memcpy(b,base,e-1);b[e-1]=0;v_ficha(o,b,".txt");return dir_find(o)!=DISCO_NADA;}
/* The rules it found by practising (ojo_reglas.h); vista_cand: one more, on trial, in turn vista_turno. */
static char vista_reg[2400];static u32 vista_regn;static const char *vista_cand;static u32 vista_turno;
static u32 eo_mezcla(char *reg,u32 n,const char *cand,u32 tries);
static void vista_reglas(struct Disk *d){vista_regn=v_read(d,"IA/Vision/reglas.txt",(u8 *)vista_reg,2000);while(vista_regn&&vista_reg[vista_regn-1]!='\n')vista_regn--;vista_reg[vista_regn]=0;}
static void vista_hints(void){
 vista_hint[0]=0;struct Disk d;if(!disk_open(&d))return;u32 P=OJO.proj;float best[2]={0.80f,0.80f};char bn[2][96];bn[0][0]=bn[1][0]=0;
 const char *skip=vista_skip?v_base(vista_skip):"";
 for(u32 i=0;i<DS->total;i++){const struct Entry *e=&DIR[i];if(!e->used||e->bytes!=(u64)P*4)continue;u32 L=0;while(L<96&&e->name[L])L++;
  if(L<18||!same_n(e->name,"IA/Vision/",10)||!same_n(e->name+L-7,".huella",7))continue;
  char b[96];u32 bl=L-17;memcpy(b,e->name+10,bl);b[bl]=0;if(same(b,skip))continue;u64 lba=e->lba;
  if(!blk(&d,BUF,lba,(P*4+511)/512,0))continue;float c=dot(vista_huella,(const float *)BUF,P);
  if(c>best[0]){best[1]=best[0];memcpy(bn[1],bn[0],96);best[0]=c;memcpy(bn[0],b,96);}else if(c>best[1]){best[1]=c;memcpy(bn[1],b,96);}}
 vista_reglas(&d);if(vista_cand)vista_regn=eo_mezcla(vista_reg,vista_regn,vista_cand,vista_turno);
 u32 k=0;for(u32 j=0;j<2;j++){if(!bn[j][0])continue;char f[100];v_desc(f,bn[j]);u8 t[760];u32 n=v_read(&d,f,t,750);if(!n)continue;
  k=fmt_s(vista_hint,k,"- ");memcpy(vista_hint+k,t,n);k+=n;vista_hint[k++]='\n';}
 vista_hint[k]=0;disk_close(&d);
}
static void ojo_off(void){ojo_ok=0;vista_n=0;vista_vec=vista_pix=0;memset(&OJO,0,sizeof(OJO));reg_close(&reg[2]);}
static int ojo_load(void){
 if(ojo_ok)return 1;
 if(!S->loaded||!S->m.q35){text("IA: el modelo cargado no ve imagenes (hace falta Qwen3.5 y su ojo)\n");return 0;}
 char name[100];u32 n=0;while(S->name[n]&&n<90){name[n]=S->name[n];n++;}if(n>5&&same_n(name+n-5,".gguf",5))n-=5;n=fmt_s(name,n,".ojo");name[n]=0;
 struct Disk d;if(!disk_open(&d)){text("IA: no se encuentra el disco de datos\n");return 0;}
 u32 k=dir_find(name);if(k==DISCO_NADA){text("IA: falta el ojo del modelo (");text(name);text(")\n");disk_close(&d);return 0;}
 u64 bytes=DIR[k].bytes,lba=DIR[k].lba;u8 *file=reg_open(&reg[2],bytes);
 if(!file){text("IA: el ojo no cabe en la memoria (");size(bytes);text(")\n");disk_close(&d);return 0;}
 text("IA: leyendo el ojo ");text(name);text(" (");size(bytes);text(")\n");
 const u32 per=BUF_BYTES/512;
 for(u64 done=0;done<bytes;){u64 left=(bytes-done+511)/512;u32 c=left>per?per:(u32)left;
  if(!blk(&d,BUF,lba+done/512,c,0)){text("IA: error de lectura del ojo\n");disk_close(&d);ojo_off();return 0;}
  u64 m=(u64)c*512;if(m>bytes-done)m=bytes-done;memcpy(file+done,BUF,m);done+=m;}
 disk_close(&d);
 const char *err="";
 if(!ojo_cargar(&OJO,file,bytes,VISTA_PIEZAS,SMP->threads,&err)||OJO.proj!=S->m.embd){text("IA: ojo: ");text(*err?err:"no es de este modelo");put('\n');ojo_off();return 0;}
 vista_vec=pal_alloc((u64)VISTA_PIEZAS/4*OJO.proj*4);vista_pix=pal_alloc((u64)VISTA_PIEZAS*1536*4);vista_huella=pal_alloc((u64)OJO.proj*4);
 if(!vista_vec||!vista_pix||!vista_huella){text("IA: sin memoria para el ojo\n");ojo_off();return 0;}
 reg_trim(&reg[2]);ojo_ok=1;
 {u32 t[4];u32 c=tokenize(&S->m.v,"<|image_pad|>",13,t,4);vista_pad=c==1?t[0]:~0u;}
 if(vista_pad==~0u){text("IA: el vocabulario no tiene <|image_pad|>\n");ojo_off();return 0;}
 return 1;
}
/* Bicubic (a=-0.5) with the kernel widened when shrinking, as PIL and torchvision do with antialias. */
static float v_cubic(float x){const float a=-0.5f;if(x<0)x=-x;if(x<1)return ((a+2)*x-(a+3))*x*x+1;if(x<2)return ((a*x-5*a)*x+8*a)*x-4*a;return 0;}
/* Weights of output i on an axis of n_in -> n_out: first source index in *lo, count returned, weights in w. */
static u32 v_taps(u32 i,u32 n_in,u32 n_out,float *w,u32 most,u32 *lo){
 float scale=(float)n_in/n_out,fs=scale>1?scale:1,sup=2*fs,c=(i+0.5f)*scale;s32 a=(s32)(c-sup+0.5f),b=(s32)(c+sup+0.5f);if(a<0)a=0;if(b>(s32)n_in)b=(s32)n_in;
 u32 n=0;float s=0;for(s32 j=a;j<b&&n<most;j++){float v=v_cubic((j-c+0.5f)/fs);w[n++]=v;s+=v;}if(s!=0)for(u32 j=0;j<n;j++)w[j]/=s;*lo=(u32)a;return n;
}
static u32 v_round32(double v){s32 r=(s32)(v/32+0.5);return (u32)(r<1?1:r)*32;}
/* A picture (0x00RRGGBB, stride in pixels) to the eye's vectors; 1 when vista_vec holds them. */
static int vista_ver(const volatile u32 *px,u32 w,u32 h,u32 stride){
 if(!ojo_load())return 0;if(w<2||h<2||w>200*h||h>200*w){text("IA: imagen demasiado pequena o estrecha\n");return 0;}
 u32 H=v_round32(h),W=v_round32(w);u64 most=(u64)VISTA_PIEZAS*256;
 if((u64)H*W>most){double b=m_sqrt((float)((double)h*w/most));H=(u32)((double)h/b/32)*32;W=(u32)((double)w/b/32)*32;if(H<32)H=32;if(W<32)W=32;}
 else if((u64)H*W<VISTA_MIN_PX){double b=m_sqrt((float)((double)VISTA_MIN_PX/((double)h*w)));H=((u32)((double)h*b/32)+1)*32;W=((u32)((double)w*b/32)+1)*32;}
 while((u64)H*W>most){if(H>W)H-=32;else W-=32;}
 u32 gh=H/16,gw=W/16;
 /* Across first (W x h), then down (W x H), in memory lent by the kernel for a moment. */
 u64 tmp_b=(u64)W*h*3*4+(u64)W*H*3*4,pages=(tmp_b+4095)/4096;float *t=K->alloc(pages);if(!t){text("IA: sin memoria para la imagen\n");return 0;}
 float *o=t+(u64)W*h*3,wt[256];
 for(u32 x=0;x<W;x++){u32 lo,n=v_taps(x,w,W,wt,256,&lo);for(u32 y=0;y<h;y++){float r=0,g=0,b=0;const volatile u32 *row=px+(u64)y*stride+lo;for(u32 j=0;j<n;j++){u32 p=row[j];r+=wt[j]*((p>>16)&255);g+=wt[j]*((p>>8)&255);b+=wt[j]*(p&255);}float *d=t+((u64)y*W+x)*3;d[0]=r;d[1]=g;d[2]=b;}}
 for(u32 y=0;y<H;y++){u32 lo,n=v_taps(y,h,H,wt,256,&lo);for(u32 x=0;x<W;x++)for(u32 c=0;c<3;c++){float v=0;for(u32 j=0;j<n;j++)v+=wt[j]*t[((u64)(lo+j)*W+x)*3+c];
   /* As the processor: back to whole values 0..255 first. */
   s32 q=(s32)(v+(v<0?-0.5f:0.5f));if(q<0)q=0;if(q>255)q=255;o[((u64)y*W+x)*3+c]=((float)q/255.0f-OJO.mean[c])/OJO.std[c];}}
 /* Pieces in 2x2-group order, each colour then frame (both the same picture) then 16x16. */
 u32 bw=gw/2;
 for(u32 p=0;p<gh*gw;p++){u32 ic=p%2,ir=(p/2)%2,bc=(p/4)%bw,br=p/(4*bw),row=br*2+ir,col=bc*2+ic;float *d=vista_pix+(u64)p*1536;
  for(u32 c=0;c<3;c++)for(u32 yy=0;yy<16;yy++)for(u32 xx=0;xx<16;xx++){float v=o[((u64)(row*16+yy)*W+col*16+xx)*3+c];d[c*512+yy*16+xx]=v;d[c*512+256+yy*16+xx]=v;}}
 K->free(t,pages);
 u64 t0=tsc();text("IA: mirando la imagen (");num(W);put('x');num(H);text(")...\n");
 if(!ojo_ver(&OJO,vista_pix,gh,gw,vista_vec)){text("IA: el ojo no ha podido mirarla\n");return 0;}
 text("IA: vista en ");decimal2((tsc()-t0)*100/S->tsc_hz);text(" s\n");
 vista_gh=gh;vista_gw=gw;vista_n=gh*gw/4;
 /* Its print, and what was taught about the pictures most like it. */
 {u32 P=OJO.proj;double s2=0;for(u32 i=0;i<P;i++){float a=0;for(u32 v=0;v<vista_n;v++)a+=vista_vec[(u64)v*P+i];vista_huella[i]=a;s2+=(double)a*a;}float k=s2>0?1.0f/m_sqrt((float)s2):0;for(u32 i=0;i<P;i++)vista_huella[i]*=k;}
 vista_hints();return 1;
}
/* The picture's vectors into the model, each at (start, start+row, start+column); the text goes on after the largest. */
static int vista_feed(struct Model *m){
 u32 st=m->rpos,lh=vista_gh/2,lw=vista_gw/2,n=lh*lw;
 /* In batches of NB pieces, as the text; one by one if the batch buffers did not fit. */
 for(u32 at=0;at<n;){u32 nb=m->nb?(n-at>m->nb?m->nb:n-at):1,P3[3*NB];
  for(u32 b=0;b<nb;b++){u32 q=at+b;P3[3*b]=st;P3[3*b+1]=st+q/lw;P3[3*b+2]=st+q%lw;}
  if(m->nb){for(u32 b=0;b<nb;b++)m_copy(m->bx+(u64)b*m->embd,vista_vec+(u64)(at+b)*OJO.proj,(u64)m->embd*4);if(!forward35_batch(m,nb,P3,0))return 0;}
  else if(!forward_emb(m,vista_vec+(u64)at*OJO.proj,P3,0))return 0;
  at+=nb;if(key_pressed())return -1;}
 m->rpos=st+(lh>lw?lh:lw);vista_n=0;return 1;
}
/* A picture from the data disk, decoded: *px in memory lent by the kernel (*mem, *pages: give it back with K->free). */
static int vista_cargar(const char *name,u32 *w,u32 *h,u32 **px,u8 **mem,u64 *pages_out){
 struct Disk d;if(!disk_open(&d)){text("IA: no se encuentra el disco de datos\n");return 0;}
 u32 k=dir_find(name);if(k==DISCO_NADA){text("IA: no existe ");text(name);put('\n');disk_close(&d);return 0;}
 u64 bytes=DIR[k].bytes,lba=DIR[k].lba;if(!bytes||bytes>(64ull<<20)){text("IA: imagen vacia o de mas de 64 MiB\n");disk_close(&d);return 0;}
 u64 room=bytes+(160ull<<20),pages=(room+4095)/4096;u8 *f=K->alloc(pages);if(!f){text("IA: sin memoria para la imagen\n");disk_close(&d);return 0;}
 const u32 per=BUF_BYTES/512;
 for(u64 done=0;done<bytes;){u64 left=(bytes-done+511)/512;u32 c=left>per?per:(u32)left;
  if(!blk(&d,BUF,lba+done/512,c,0)){text("IA: error de lectura\n");disk_close(&d);K->free(f,pages);return 0;}
  u64 m=(u64)c*512;if(m>bytes-done)m=bytes-done;memcpy(f+done,BUF,m);done+=m;}
 disk_close(&d);u64 at=(bytes+15)&~15ull;
 if(!ia_decodifica(f,(u32)bytes,f+at,room-at,w,h,px)){text("IA: no entiendo ese formato (JPEG, PNG o GIF)\n");K->free(f,pages);return 0;}
 *mem=f;*pages_out=pages;return 1;
}
/* A picture from the data disk: JPEG, PNG or GIF (first frame). */
static int vista_archivo(const char *name){
 u32 w,h,*px;u8 *f;u64 pages;if(!vista_cargar(name,&w,&h,&px,&f,&pages))return 0;int ok=vista_ver(px,w,h,w);K->free(f,pages);return ok;
}
static int vista_pantalla(void){
 if(!VV.virt||VV.bpp!=32){text("IA: no hay pantalla grafica\n");return 0;}
 return vista_ver((const volatile u32 *)VV.virt,VV.width,VV.height,VV.pitch/4);
}
