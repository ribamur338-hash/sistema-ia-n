/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Image decoders for the browser module: JPEG (baseline and progressive), PNG and GIF.
 * Output: 0x00RRGGBB pixels, transparency blended on white. No floats, no globals.
 * The host supplies img_alloc() (stack-like arena), img_mark()/img_release() and img_yield(). */
#ifndef NAV_IMG_H
#define NAV_IMG_H
#include <stdint.h>
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef int16_t s16;typedef int32_t s32;typedef uint64_t u64;
/* Animated GIFs (2026-11-13): frames are whole canvases, one after another from px; delay in 1/100 s. */
#define IMG_MAX_FRAMES 48u
#define IMG_MAX_ANIM_BYTES (12u<<20)
struct Image {u32 w,h;u32 *px;u32 frames;u16 delay[IMG_MAX_FRAMES];};
static void *img_alloc(u32 bytes);
static u64 img_mark(void);
static void img_release(u64 mark);
static void img_yield(void);
#define IMG_MAX_SOURCE_PIXELS 12000000u
#define IMG_MAX_OUTPUT_PIXELS 2000000u
static void img_fill(void *p,u32 n){u8 *d=p;u64 c=n;__asm__ volatile("rep stosb":"+D"(d),"+c"(c):"a"(0):"memory");}
static void img_copy(void *p,const void *q,u32 n){u8 *d=p;const u8 *s=q;u64 c=n;__asm__ volatile("rep movsb":"+D"(d),"+S"(s),"+c"(c)::"memory");}

/* ---- JPEG ---- */
struct JHuff {u8 fast[256],fastlen[256],vals[256];s32 maxcode[18],delta[17];};
struct JComp {u32 id,hs,vs,tq,td,ta,bw,bh,pw,ph;s32 pred;s16 *coef;u8 *plane;};
struct Jpeg {const u8 *p,*end;u32 bits;s32 nbits,eobrun;u32 marker;u16 qt[4][64];struct JHuff dc[4],ac[4];struct JComp c[4];u32 n,w,h,hmax,vmax,mcux,mcuy,progressive,restart,adobe,seen_sof;};
static const u8 J_ZIGZAG[64]={0,1,8,16,9,2,3,10,17,24,32,25,18,11,4,5,12,19,26,33,40,48,41,34,27,20,13,6,7,14,21,28,35,42,49,56,57,50,43,36,29,22,15,23,30,37,44,51,58,59,52,45,38,31,39,46,53,60,61,54,47,55,62,63};
static void j_fill(struct Jpeg *j){
 while(j->nbits<=24){u32 b=0;
  if(!j->marker&&j->p<j->end){b=*j->p++;if(b==0xFF){while(j->p<j->end&&*j->p==0xFF)j->p++;u32 m=j->p<j->end?*j->p++:0xD9;if(m){j->marker=m;b=0;}}}
  j->bits|=b<<(24-j->nbits);j->nbits+=8;}
}
static u32 j_get(struct Jpeg *j,u32 n){if(!n)return 0;if(j->nbits<(s32)n)j_fill(j);u32 v=j->bits>>(32-n);j->bits<<=n;j->nbits-=n;return v;}
static s32 j_extend(struct Jpeg *j,u32 s){if(!s)return 0;s32 v=(s32)j_get(j,s);return v<(s32)(1u<<(s-1))?v-(s32)(1u<<s)+1:v;}
static void j_build(struct JHuff *h,const u8 *count,const u8 *vals,u32 total){
 img_fill(h->fastlen,256);img_copy(h->vals,vals,total);s32 code=0,k=0;
 for(u32 l=1;l<=16;l++){h->delta[l]=k-code;
  for(u32 i=0;i<count[l-1];i++,code++,k++)if(l<=8){u32 first=(u32)code<<(8-l);for(u32 f=0;f<(1u<<(8-l));f++){h->fast[first+f]=vals[k];h->fastlen[first+f]=(u8)l;}}
  h->maxcode[l]=count[l-1]?code-1:-1;code<<=1;}
}
static u32 j_sym(struct Jpeg *j,const struct JHuff *h){
 if(j->nbits<16)j_fill(j);u32 top=j->bits>>24,l=h->fastlen[top];
 if(l){j->bits<<=l;j->nbits-=l;return h->fast[top];}
 s32 code=(s32)(j->bits>>23);l=9;
 for(;l<=16;l++){if(h->maxcode[l]>=0&&code<=h->maxcode[l]&&code+h->delta[l]>=0){u32 v=h->vals[(code+h->delta[l])&255];j->bits<<=l;j->nbits-=l;return v;}code=(s32)(j->bits>>(32-l-1));}
 j->bits<<=16;j->nbits-=16;return 0;
}
static void j_block_base(struct Jpeg *j,struct JComp *c,s16 *b){
 s32 t=j_sym(j,&j->dc[c->td]);c->pred+=j_extend(j,t);b[0]=(s16)c->pred;
 for(u32 k=1;k<64;){u32 rs=j_sym(j,&j->ac[c->ta]),s=rs&15,r=rs>>4;if(!s){if(r<15)break;k+=16;continue;}k+=r;if(k>63)break;b[J_ZIGZAG[k++]]=(s16)j_extend(j,s);}
}
static void j_block_prog(struct Jpeg *j,struct JComp *c,s16 *b,u32 ss,u32 se,u32 ah,u32 al){
 if(!ss){if(!ah){s32 t=j_sym(j,&j->dc[c->td]);c->pred+=j_extend(j,t);b[0]=(s16)(c->pred*(1<<al));}else if(j_get(j,1))b[0]|=(s16)(1<<al);return;}
 if(!ah){
  if(j->eobrun){j->eobrun--;return;}
  for(u32 k=ss;k<=se;){u32 rs=j_sym(j,&j->ac[c->ta]),s=rs&15,r=rs>>4;if(!s){if(r<15){j->eobrun=(s32)(1u<<r)-1;if(r)j->eobrun+=(s32)j_get(j,r);break;}k+=16;continue;}k+=r;if(k>63)break;b[J_ZIGZAG[k++]]=(s16)(j_extend(j,s)*(1<<al));}
  return;}
 s16 p1=(s16)(1<<al),m1=(s16)(-1*(1<<al));u32 k=ss;
 if(!j->eobrun){
  for(;k<=se;k++){u32 rs=j_sym(j,&j->ac[c->ta]),s=rs&15,r=rs>>4;s32 val=0;
   if(s){val=j_get(j,1)?p1:m1;}else if(r<15){j->eobrun=(s32)(1u<<r);if(r)j->eobrun+=(s32)j_get(j,r);break;}
   for(;k<=se;k++){s16 *q=&b[J_ZIGZAG[k]];if(*q){if(j_get(j,1)&&!(*q&p1))*q=(s16)(*q+(*q>=0?p1:m1));}else{if(!r)break;r--;}}
   if(val&&k<=se)b[J_ZIGZAG[k]]=(s16)val;}
 }
 if(j->eobrun){for(;k<=se;k++){s16 *q=&b[J_ZIGZAG[k]];if(*q&&j_get(j,1)&&!(*q&p1))*q=(s16)(*q+(*q>=0?p1:m1));}j->eobrun--;}
}
static void j_restart(struct Jpeg *j){
 j->bits=0;j->nbits=0;j->eobrun=0;for(u32 i=0;i<j->n;i++)j->c[i].pred=0;
 if(!j->marker){while(j->p+1<j->end&&!(j->p[0]==0xFF&&j->p[1]>=0xD0&&j->p[1]<=0xD7)){if(j->p[0]==0xFF&&j->p[1]&&j->p[1]!=0xFF)return;j->p++;}if(j->p+1<j->end)j->p+=2;}
 else if(j->marker>=0xD0&&j->marker<=0xD7)j->marker=0;
}
static void j_scan(struct Jpeg *j,u32 ns,const u32 *idx,u32 ss,u32 se,u32 ah,u32 al){
 j->bits=0;j->nbits=0;j->eobrun=0;j->marker=0;for(u32 i=0;i<j->n;i++)j->c[i].pred=0;u32 count=0;
 if(ns==1){struct JComp *c=&j->c[idx[0]];u32 cw=(((j->w*c->hs+j->hmax-1)/j->hmax)+7)/8,ch=(((j->h*c->vs+j->vmax-1)/j->vmax)+7)/8;
  for(u32 y=0;y<ch;y++){if(!(y&15))img_yield();for(u32 x=0;x<cw;x++){s16 *b=c->coef+((u64)y*c->bw+x)*64;if(j->progressive)j_block_prog(j,c,b,ss,se,ah,al);else j_block_base(j,c,b);if(j->restart&&++count==j->restart&&!(y==ch-1&&x==cw-1)){count=0;j_restart(j);}}}
  return;}
 for(u32 my=0;my<j->mcuy;my++){if(!(my&7))img_yield();for(u32 mx=0;mx<j->mcux;mx++){
  for(u32 i=0;i<ns;i++){struct JComp *c=&j->c[idx[i]];for(u32 v=0;v<c->vs;v++)for(u32 h=0;h<c->hs;h++){s16 *b=c->coef+((u64)(my*c->vs+v)*c->bw+mx*c->hs+h)*64;if(j->progressive)j_block_prog(j,c,b,ss,se,ah,al);else j_block_base(j,c,b);}}
  if(j->restart&&++count==j->restart&&!(my==j->mcuy-1&&mx==j->mcux-1)){count=0;j_restart(j);}}}
}
static u8 j_clamp(s32 v){return v<0?0:v>255?255:(u8)v;}
static void j_idct1(s32 s0,s32 s1,s32 s2,s32 s3,s32 s4,s32 s5,s32 s6,s32 s7,s32 *o,u32 stride,s32 add,u32 shift,u32 pre){
 s32 p2=s2,p3=s6,p1=(p2+p3)*2217;/*0.5411961*/s32 t2=p1+p3*-7567,t3=p1+p2*3135;
 s32 t0=(s0+s4)*(1<<pre),t1=(s0-s4)*(1<<pre);
 s32 x0=t0+t3,x3=t0-t3,x1=t1+t2,x2=t1-t2;
 t0=s7;t1=s5;t2=s3;t3=s1;p3=t0+t2;s32 p4=t1+t3;p1=t0+t3;p2=t1+t2;s32 p5=(p3+p4)*4816;
 t0*=1223;t1*=8410;t2*=12586;t3*=6149;p1=p5+p1*-3685;p2=p5+p2*-10497;p3*=-8034;p4*=-1597;
 t3+=p1+p4;t2+=p2+p3;t1+=p2+p4;t0+=p1+p3;x0+=add;x1+=add;x2+=add;x3+=add;
 o[0]=(x0+t3)>>shift;o[7*stride]=(x0-t3)>>shift;o[stride]=(x1+t2)>>shift;o[6*stride]=(x1-t2)>>shift;o[2*stride]=(x2+t1)>>shift;o[5*stride]=(x2-t1)>>shift;o[3*stride]=(x3+t0)>>shift;o[4*stride]=(x3-t0)>>shift;
}
static void j_idct(const s16 *b,const u16 *q,u8 *out,u32 pitch){
 s32 t[64];
 for(u32 i=0;i<8;i++){s32 d[8];for(u32 k=0;k<8;k++)d[k]=b[i+k*8]*(s32)q[i+k*8];j_idct1(d[0],d[1],d[2],d[3],d[4],d[5],d[6],d[7],t+i,8,512,10,12);}
 for(u32 i=0;i<8;i++){s32 r[8];const s32 *v=t+i*8;j_idct1(v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],r,1,(1<<16)+(128<<17),17,12);for(u32 k=0;k<8;k++)out[i*pitch+k]=j_clamp(r[k]);}
}
static int j_markers(struct Jpeg *j);
static int jpeg_decode(const u8 *data,u32 len,struct Image *im){
 struct Jpeg *j=img_alloc(sizeof(struct Jpeg));if(!j)return 0;img_fill(j,sizeof(*j));j->p=data;j->end=data+len;
 if(!j_markers(j)||!j->seen_sof)return 0;
 u32 s=1;while(s<8&&(j->w/s)*(j->h/s)>IMG_MAX_OUTPUT_PIXELS)s*=2;
 /* All planes first, then RGB; the caller's mark releases coefficients and planes. */
 for(u32 i=0;i<j->n;i++){struct JComp *c=&j->c[i];c->pw=c->bw*8;c->ph=c->bh*8;c->plane=img_alloc(c->pw*c->ph);if(!c->plane)return 0;
  for(u32 y=0;y<c->bh;y++){if(!(y&31))img_yield();for(u32 x=0;x<c->bw;x++)j_idct(c->coef+((u64)y*c->bw+x)*64,j->qt[c->tq&3],c->plane+y*8*c->pw+x*8,c->pw);}}
 im->w=j->w/s;im->h=j->h/s;if(!im->w)im->w=1;if(!im->h)im->h=1;im->px=img_alloc(im->w*im->h*4);if(!im->px)return 0;
 struct JComp *c0=&j->c[0],*c1=&j->c[1],*c2=&j->c[2],*c3=&j->c[3];
 for(u32 y=0;y<im->h;y++){if(!(y&63))img_yield();u32 sy=y*s;
  for(u32 x=0;x<im->w;x++){u32 sx=x*s;s32 Y=c0->plane[(sy*c0->vs/j->vmax)*c0->pw+sx*c0->hs/j->hmax];u32 r,g,b;
   if(j->n>=3){s32 cb=c1->plane[(sy*c1->vs/j->vmax)*c1->pw+sx*c1->hs/j->hmax],cr=c2->plane[(sy*c2->vs/j->vmax)*c2->pw+sx*c2->hs/j->hmax];
    if(j->n==4){/* Adobe CMYK/YCCK: inverted values */s32 k=c3->plane[(sy*c3->vs/j->vmax)*c3->pw+sx*c3->hs/j->hmax];s32 c=Y,m=cb,ye=cr;if(j->adobe==2){c=Y+((91881*(cr-128))>>16);m=Y-((22554*(cb-128)+46802*(cr-128))>>16);ye=Y+((116130*(cb-128))>>16);c=j_clamp(c);m=j_clamp(m);ye=j_clamp(ye);}r=(u32)c*(u32)k/255;g=(u32)m*(u32)k/255;b=(u32)ye*(u32)k/255;}
    else if(j->adobe==1){r=(u32)Y;g=(u32)cb;b=(u32)cr;}/* Adobe transform 0: already RGB */
    else{r=j_clamp(Y+((91881*(cr-128))>>16));g=j_clamp(Y-((22554*(cb-128)+46802*(cr-128))>>16));b=j_clamp(Y+((116130*(cb-128))>>16));}}
   else r=g=b=(u32)Y;
   im->px[y*im->w+x]=(r<<16)|(g<<8)|b;}}
 return 1;
}
static int j_markers(struct Jpeg *j){
 if(j->end-j->p<4||j->p[0]!=0xFF||j->p[1]!=0xD8)return 0;j->p+=2;
 for(;;){
  u32 m;
  if(j->marker){m=j->marker;j->marker=0;}
  else{while(j->p<j->end&&*j->p!=0xFF)j->p++;while(j->p<j->end&&*j->p==0xFF)j->p++;if(j->p>=j->end)return j->seen_sof;m=*j->p++;}
  if(m==0xD9)return 1;if(m==0||m==0xD8||(m>=0xD0&&m<=0xD7))continue;
  if(j->end-j->p<2)return j->seen_sof;u32 l=((u32)j->p[0]<<8)|j->p[1];if(l<2||l>(u32)(j->end-j->p))return j->seen_sof;const u8 *q=j->p+2,*qe=j->p+l;j->p=qe;
  if(m==0xDB){while(q<qe){u32 pq=*q>>4,t=*q&3;q++;if((u32)(qe-q)<(pq?128u:64u))return 0;for(u32 i=0;i<64;i++){j->qt[t][J_ZIGZAG[i]]=pq?(u16)((q[0]<<8)|q[1]):*q;q+=pq?2:1;}}}
  else if(m==0xC4){while(qe-q>=17){u32 tc=*q>>4,t=*q&3;const u8 *cnt=q+1;u32 tot=0;for(u32 i=0;i<16;i++)tot+=cnt[i];if(tot>256||(u32)(qe-q)<17+tot)return 0;j_build(tc?&j->ac[t]:&j->dc[t],cnt,q+17,tot);q+=17+tot;}}
  else if(m==0xC0||m==0xC1||m==0xC2){
   if(j->seen_sof||qe-q<6||q[0]!=8)return 0;j->progressive=m==0xC2;j->h=((u32)q[1]<<8)|q[2];j->w=((u32)q[3]<<8)|q[4];j->n=q[5];
   if(!j->w||!j->h||!j->n||j->n>4||(u64)j->w*j->h>IMG_MAX_SOURCE_PIXELS||(u32)(qe-q)<6+j->n*3)return 0;q+=6;
   for(u32 i=0;i<j->n;i++,q+=3){struct JComp *c=&j->c[i];c->id=q[0];c->hs=q[1]>>4;c->vs=q[1]&15;c->tq=q[2];if(!c->hs||!c->vs||c->hs>4||c->vs>4)return 0;if(c->hs>j->hmax)j->hmax=c->hs;if(c->vs>j->vmax)j->vmax=c->vs;}
   j->mcux=(j->w+j->hmax*8-1)/(j->hmax*8);j->mcuy=(j->h+j->vmax*8-1)/(j->vmax*8);
   for(u32 i=0;i<j->n;i++){struct JComp *c=&j->c[i];c->bw=j->mcux*c->hs;c->bh=j->mcuy*c->vs;u64 bytes=(u64)c->bw*c->bh*128;if(bytes>0x4000000)return 0;c->coef=img_alloc((u32)bytes);if(!c->coef)return 0;img_fill(c->coef,(u32)bytes);}
   j->seen_sof=1;}
  else if(m>=0xC3&&m<=0xCF&&m!=0xC8&&m!=0xCC)return 0;
  else if(m==0xDD){if(qe-q>=2)j->restart=((u32)q[0]<<8)|q[1];}
  else if(m==0xEE){if(qe-q>=12&&q[0]=='A'&&q[1]=='d'&&q[2]=='o')j->adobe=(u32)q[11]+1;}
  else if(m==0xDA){
   if(!j->seen_sof||qe-q<1)return 0;u32 ns=*q++,idx[4];if(!ns||ns>4||(u32)(qe-q)<ns*2+3)return 0;
   for(u32 i=0;i<ns;i++,q+=2){u32 k=0;while(k<j->n&&j->c[k].id!=q[0])k++;if(k==j->n)return 0;idx[i]=k;j->c[k].td=(q[1]>>4)&3;j->c[k].ta=q[1]&3;}
   u32 ss=q[0],se=q[1],ah=q[2]>>4,al=q[2]&15;if(!j->progressive){ss=0;se=63;ah=al=0;}if(se>63)return 0;
   j_scan(j,ns,idx,ss,se,ah,al);
  }
 }
}

/* ---- Inflate ---- */
struct Inf {const u8 *p,*end;u32 bit,nbit;u8 *out;u32 cap,n;s32 err;u16 lc[16],ls[288],dc[16],ds[32];};
static u32 inf_bits(struct Inf *s,u32 n){while(s->nbit<n){if(s->p>=s->end){s->err=1;return 0;}s->bit|=(u32)*s->p++<<s->nbit;s->nbit+=8;}u32 v=s->bit&((1u<<n)-1);s->bit>>=n;s->nbit-=n;return v;}
static void inf_make(u16 *count,u16 *symbol,const u8 *len,u32 n){u16 off[16];for(u32 i=0;i<16;i++)count[i]=0;for(u32 i=0;i<n;i++)count[len[i]]++;count[0]=0;off[1]=0;for(u32 i=1;i<15;i++)off[i+1]=(u16)(off[i]+count[i]);for(u32 i=0;i<n;i++)if(len[i])symbol[off[len[i]]++]=(u16)i;}
static s32 inf_sym(struct Inf *s,const u16 *count,const u16 *symbol){s32 code=0,first=0,index=0;for(u32 l=1;l<=15;l++){code|=(s32)inf_bits(s,1);if(s->err)return -1;s32 c=count[l];if(code-c<first)return symbol[index+code-first];index+=c;first+=c;first<<=1;code<<=1;}s->err=2;return -1;}
static const u16 INF_LB[29]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
static const u8 INF_LE[29]={0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
static const u16 INF_DB[30]={1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
static const u8 INF_DE[30]={0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
static int inflate_raw(const u8 *in,u32 inlen,u8 *out,u32 cap,u32 *used){
 u64 mark=img_mark();struct Inf *s=img_alloc(sizeof(struct Inf));if(!s)return 0;s->p=in;s->end=in+inlen;s->bit=s->nbit=0;s->out=out;s->cap=cap;s->n=0;s->err=0;u32 last,ticks=0;int ok=0;
 do{
  last=inf_bits(s,1);u32 type=inf_bits(s,2);if(s->err)break;
  if(!type){s->bit=0;s->nbit=0;if(s->end-s->p<4)break;u32 l=s->p[0]|((u32)s->p[1]<<8);s->p+=4;if(l>(u32)(s->end-s->p)||l>s->cap-s->n)break;img_copy(s->out+s->n,s->p,l);s->p+=l;s->n+=l;continue;}
  if(type==3)break;
  u8 len[320];
  if(type==1){u32 i=0;for(;i<144;i++)len[i]=8;for(;i<256;i++)len[i]=9;for(;i<280;i++)len[i]=7;for(;i<288;i++)len[i]=8;inf_make(s->lc,s->ls,len,288);for(i=0;i<30;i++)len[i]=5;inf_make(s->dc,s->ds,len,30);}
  else{u32 nl=inf_bits(s,5)+257,nd=inf_bits(s,5)+1,nc=inf_bits(s,4)+4;if(nl>286||nd>30)break;static const u8 ORD[19]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};u32 i=0;for(;i<nc;i++)len[ORD[i]]=(u8)inf_bits(s,3);for(;i<19;i++)len[ORD[i]]=0;inf_make(s->lc,s->ls,len,19);i=0;
   while(i<nl+nd){s32 y=inf_sym(s,s->lc,s->ls);if(y<0)break;if(y<16)len[i++]=(u8)y;else{u32 prev=0,rep;if(y==16){if(!i){s->err=3;break;}prev=len[i-1];rep=3+inf_bits(s,2);}else if(y==17)rep=3+inf_bits(s,3);else rep=11+inf_bits(s,7);if(i+rep>nl+nd){s->err=3;break;}while(rep--)len[i++]=(u8)prev;}}
   if(s->err||i<nl+nd)break;
   u8 dl[32];for(u32 k=0;k<nd;k++)dl[k]=len[nl+k];inf_make(s->lc,s->ls,len,nl);inf_make(s->dc,s->ds,dl,nd);}
  for(;;){if(!(++ticks&0xFFFFF))img_yield();s32 y=inf_sym(s,s->lc,s->ls);if(y<0)goto done;if(y<256){if(s->n>=s->cap)goto done;s->out[s->n++]=(u8)y;}else if(y==256)break;else{y-=257;if(y>=29)goto done;u32 l=INF_LB[y]+inf_bits(s,INF_LE[y]);s32 ds=inf_sym(s,s->dc,s->ds);if(ds<0||ds>=30)goto done;u32 d=INF_DB[ds]+inf_bits(s,INF_DE[ds]);if(s->err||d>s->n||l>s->cap-s->n)goto done;for(u32 i=0;i<l;i++,s->n++)s->out[s->n]=s->out[s->n-d];}}
 }while(!last&&!s->err);
 ok=!s->err&&last;
done:;*used=s->n;u32 produced=s->n;img_release(mark);return ok||produced;
}

/* ---- PNG ---- */
static u32 be32(const u8 *p){return ((u32)p[0]<<24)|((u32)p[1]<<16)|((u32)p[2]<<8)|p[3];}
static u32 blend(u32 r,u32 g,u32 b,u32 a){if(a==255)return (r<<16)|(g<<8)|b;u32 w=255*(255-a);r=(r*a+w)/255;g=(g*a+w)/255;b=(b*a+w)/255;return (r<<16)|(g<<8)|b;}
static u32 png_sample(const u8 *row,u32 x,u32 ch,u32 depth){if(depth==8)return row[x*ch];if(depth==16)return row[x*ch*2];u32 bit=x*depth;u32 v=(row[bit>>3]>>(8-depth-(bit&7)))&((1u<<depth)-1);return v;}
static int png_decode(const u8 *d,u32 len,struct Image *im){
 if(len<45||be32(d)!=0x89504E47u||be32(d+4)!=0x0D0A1A0Au)return 0;const u8 *p=d+8,*end=d+len;u32 w=0,h=0,depth=0,type=0,inter=0,idat=0;const u8 *plte=0,*trns=0;u32 pn=0,tn=0;
 for(const u8 *q=p;end-q>=12;){u32 n=be32(q),t=be32(q+4);if(n>(u32)(end-q)-12)break;
  if(t==0x49484452&&n>=13){w=be32(q+8);h=be32(q+12);depth=q[16];type=q[17];inter=q[20];}else if(t==0x504C5445){plte=q+8;pn=n/3;}else if(t==0x74524E53){trns=q+8;tn=n;}else if(t==0x49444154)idat+=n;
  q+=n+12;}
 if(!w||!h||(u64)w*h>IMG_MAX_SOURCE_PIXELS||!idat)return 0;u32 ch=type==2?3:type==4?2:type==6?4:1;if(type==1||type==5||type>6||(type==3&&!plte)||!(depth==1||depth==2||depth==4||depth==8||depth==16))return 0;
 im->w=w;im->h=h;im->px=img_alloc(w*h*4);if(!im->px)return 0;u64 mark=img_mark();
 u8 *z=img_alloc(idat);if(!z)return 0;u32 zn=0;for(const u8 *q=p;end-q>=12;){u32 n=be32(q),t=be32(q+4);if(n>(u32)(end-q)-12)break;if(t==0x49444154){img_copy(z+zn,q+8,n);zn+=n;}q+=n+12;}
 u32 bpp=(ch*depth+7)/8;u64 total=0;for(u32 pass=0;pass<(inter?7u:1u);pass++){static const u8 XS[7]={0,4,0,2,0,1,0},YS[7]={0,0,4,0,2,0,1},XD[7]={8,8,4,4,2,2,1},YD[7]={8,8,8,4,4,2,2};u32 pw=inter?(w+XD[pass]-1-XS[pass])/XD[pass]:w,ph=inter?(h+YD[pass]-1-YS[pass])/YD[pass]:h;if(inter&&(w<=XS[pass]||h<=YS[pass]))continue;total+=(u64)ph*(1+(pw*ch*depth+7)/8);}
 if(total>0x1000000||zn<6)return 0;u8 *raw=img_alloc((u32)total);if(!raw)return 0;img_fill(raw,(u32)total);u32 got=0;if(!inflate_raw(z+2,zn-2,raw,(u32)total,&got))return 0;
 img_fill(im->px,w*h*4);u32 at=0;
 for(u32 pass=0;pass<(inter?7u:1u);pass++){static const u8 XS[7]={0,4,0,2,0,1,0},YS[7]={0,0,4,0,2,0,1},XD[7]={8,8,4,4,2,2,1},YD[7]={8,8,8,4,4,2,2};u32 xs=inter?XS[pass]:0,ys=inter?YS[pass]:0,xd=inter?XD[pass]:1,yd=inter?YD[pass]:1;if(w<=xs||h<=ys)continue;u32 pw=(w+xd-1-xs)/xd,ph=(h+yd-1-ys)/yd,rb=(pw*ch*depth+7)/8;const u8 *prev=0;
  for(u32 y=0;y<ph;y++){if(!(y&63))img_yield();u8 *row=raw+at+1;u32 f=raw[at];at+=1+rb;
   for(u32 i=0;i<rb;i++){u32 a=i>=bpp?row[i-bpp]:0,b=prev?prev[i]:0,c=(prev&&i>=bpp)?prev[i-bpp]:0,v=0;if(f==1)v=a;else if(f==2)v=b;else if(f==3)v=(a+b)/2;else if(f==4){s32 pp=(s32)(a+b)-(s32)c,pa=pp-(s32)a,pb=pp-(s32)b,pc=pp-(s32)c;if(pa<0)pa=-pa;if(pb<0)pb=-pb;if(pc<0)pc=-pc;v=pa<=pb&&pa<=pc?a:pb<=pc?b:c;}row[i]=(u8)(row[i]+v);}
   prev=row;
   u32 scale=depth<8?255/((1u<<depth)-1):1;
   for(u32 x=0;x<pw;x++){u32 out;u32 v0=png_sample(row,x,ch,depth);
    if(type==3){if(v0>=pn)v0=0;u32 a=v0<tn?trns[v0]:255;out=blend(plte[v0*3],plte[v0*3+1],plte[v0*3+2],a);}
    else if(type==0){u32 g=v0*scale,a=255;if(trns&&tn>=2){u32 full=depth==16?((u32)row[x*2]<<8)|row[x*2+1]:v0;if(full==(((u32)trns[0]<<8)|trns[1]))a=0;}out=blend(g,g,g,a);}
    else if(type==4){u32 a=depth==16?row[x*4+2]:row[x*2+1];out=blend(v0,v0,v0,a);}
    else if(type==6){u32 s=depth==16?2:1;const u8 *q=row+x*4*s;out=blend(q[0],q[s],q[2*s],q[3*s]);}
    else{u32 s=depth==16?2:1;const u8 *q=row+x*3*s;out=blend(q[0],q[s],q[2*s],255);}
    im->px[(ys+y*yd)*w+xs+x*xd]=out;}
  }}
 img_release(mark);return 1;
}

/* ---- GIF (every frame, composed as the format says: disposal 0/1 keep, 2 background, 3 previous) ---- */
static int gif_frame(const u8 **pp,const u8 *end,u32 sw,u32 sh,const u8 *gct,u32 gn,s32 trans,u32 *canvas,u32 *rect){
 const u8 *p=*pp;if(end-p<9)return 0;u32 ix=p[0]|((u32)p[1]<<8),iy=p[2]|((u32)p[3]<<8),iw=p[4]|((u32)p[5]<<8),ih=p[6]|((u32)p[7]<<8),lf=p[8];p+=9;const u8 *ct=gct;u32 cn=gn;if(lf&128){cn=2u<<(lf&7);if((u32)(end-p)<cn*3)return 0;ct=p;p+=cn*3;}
 if(!ct||!iw||!ih||ix+iw>sw||iy+ih>sh||p>=end)return 0;rect[0]=ix;rect[1]=iy;rect[2]=iw;rect[3]=ih;
 u64 mark=img_mark();u16 *prefix=img_alloc(4096*2);u8 *suffix=img_alloc(4096),*stack=img_alloc(4097),*idx=img_alloc(iw*ih);if(!prefix||!suffix||!stack||!idx){img_release(mark);return 0;}
 u32 min=*p++;if(min<1||min>8){img_release(mark);return 0;}u32 clear=1u<<min,eoi=clear+1,avail=clear+2,size=min+1,oldcode=0xFFFF,first=0,bits=0,nb=0,block=0,top=0,out=0,total=iw*ih;
 for(u32 i=0;i<clear;i++){prefix[i]=0xFFFF;suffix[i]=(u8)i;}
 while(out<total){
  while(nb<size){if(!block){if(p>=end)goto painted;block=*p++;if(!block){p--;goto painted;}}if(p>=end)goto painted;bits|=(u32)*p++<<nb;nb+=8;block--;}
  u32 code=bits&((1u<<size)-1);bits>>=size;nb-=size;
  if(code==clear){size=min+1;avail=clear+2;oldcode=0xFFFF;continue;}if(code==eoi)break;
  if(oldcode==0xFFFF){if(code>=clear)goto painted;idx[out++]=(u8)code;first=code;oldcode=code;continue;}
  u32 in=code;top=0;if(code>avail)goto painted;if(code==avail){stack[top++]=(u8)first;code=oldcode;}
  while(code>=clear&&top<4096){stack[top++]=suffix[code];code=prefix[code];}
  first=suffix[code];stack[top++]=(u8)first;
  if(avail<4096){prefix[avail]=(u16)oldcode;suffix[avail]=(u8)first;avail++;if(avail==(1u<<size)&&size<12)size++;}
  oldcode=in;while(top&&out<total)idx[out++]=stack[--top];
 }
painted:;
 /* Skip what is left of the frame's data blocks. */
 if(block&&(u32)(end-p)>=block)p+=block;while(p<end&&*p){u32 n=*p;if((u32)(end-p)<n+1){p=end;break;}p+=n+1;}if(p<end)p++;
 u32 row=0,pass=0;for(u32 y=0;y<ih&&y*iw<out+iw;y++){if(!(y&63))img_yield();u32 ty=y;if(lf&64){ty=row;static const u8 STEP[4]={8,8,4,2},START[4]={0,4,2,1};row+=STEP[pass];while(row>=ih&&pass<3){pass++;row=START[pass];}}
  for(u32 x=0;x<iw;x++){if(y*iw+x>=out)break;u32 c=idx[y*iw+x];if((s32)c==trans||c>=cn)continue;canvas[(iy+ty)*sw+ix+x]=((u32)ct[c*3]<<16)|((u32)ct[c*3+1]<<8)|ct[c*3+2];}}
 img_release(mark);*pp=p;return 1;
}
static int gif_decode(const u8 *d,u32 len,struct Image *im){
 if(len<14||d[0]!='G'||d[1]!='I'||d[2]!='F')return 0;u32 sw=d[6]|((u32)d[7]<<8),sh=d[8]|((u32)d[9]<<8),gf=d[10];const u8 *p=d+13,*end=d+len,*gct=0;u32 gn=0;if(gf&128){gn=2u<<(gf&7);if((u32)(end-p)<gn*3)return 0;gct=p;p+=gn*3;}
 if(!sw||!sh||(u64)sw*sh>IMG_MAX_SOURCE_PIXELS)return 0;
 u32 n=sw*sh,frames=0,disp=0,prev_disp=0,rect[4]={0,0,0,0},prect[4]={0,0,0,0};s32 trans=-1;u16 delay=0;u32 *first=0,*cur=0;
 for(;;){if(p>=end)break;u32 b=*p++;
  if(b==0x3B)break;
  if(b==0x21){if(p>=end)break;u32 l=*p++;if(l==0xF9&&end-p>=6){disp=(p[1]>>2)&7;delay=(u16)(p[2]|((u32)p[3]<<8));trans=(p[1]&1)?p[4]:-1;}while(p<end&&*p){u32 k=*p;if((u32)(end-p)<k+1){p=end;break;}p+=k+1;}if(p<end)p++;continue;}
  if(b!=0x2C)break;
  /* A new canvas: the first is white, the others start from the one before after its disposal. */
  if(frames>=IMG_MAX_FRAMES||(u64)(frames+1)*n*4>IMG_MAX_ANIM_BYTES)break;
  u32 *c=img_alloc(n*4);if(!c)break;
  if(!frames){for(u32 i=0;i<n;i++)c[i]=0xFFFFFF;first=c;}
  else{const u32 *from=cur;if(prev_disp==3&&frames>=2)from=cur-n;img_copy(c,from,n*4);
   if(prev_disp==2)for(u32 y=prect[1];y<prect[1]+prect[3];y++)for(u32 x=prect[0];x<prect[0]+prect[2];x++)c[y*sw+x]=0xFFFFFF;}
  if(!gif_frame(&p,end,sw,sh,gct,gn,trans,c,rect)){img_release((u64)c);break;}
  cur=c;im->delay[frames]=delay<2?10:delay;frames++;prev_disp=disp;prect[0]=rect[0];prect[1]=rect[1];prect[2]=rect[2];prect[3]=rect[3];disp=0;trans=-1;delay=0;
 }
 if(!frames)return 0;im->w=sw;im->h=sh;im->px=first;im->frames=frames;return 1;
}

/* Returns 1 on success; pixels stay allocated. Temporary memory above the pixels is released. */
static int image_decode(const u8 *d,u32 len,struct Image *im){
 u64 mark=img_mark();im->w=im->h=0;im->px=0;im->frames=1;im->delay[0]=0;int ok=0;
 if(len>3&&d[0]==0xFF&&d[1]==0xD8){
  ok=jpeg_decode(d,len,im);
  /* JPEG allocates pixels above its temporaries: slide them down to the mark. */
  if(ok){u32 bytes=im->w*im->h*4;u8 *to=(u8 *)mark;if((u8 *)im->px!=to){img_copy(to,im->px,bytes);im->px=(u32 *)to;}img_release(mark+((bytes+15)&~15ull));return 1;}
  img_release(mark);return 0;}
 if(len>8&&d[0]==0x89&&d[1]=='P')ok=png_decode(d,len,im);else if(len>6&&d[0]=='G'&&d[1]=='I'&&d[2]=='F')ok=gif_decode(d,len,im);
 if(!ok)img_release(mark);return ok;
}
#endif
