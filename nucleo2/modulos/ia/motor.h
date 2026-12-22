/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Native inference engine for GGUF models of the qwen3 family, and of qwen2 (2026-11-19: Qwen2.5-Coder, the
 * AI's programming model): qwen2 has no Q/K norms and adds a bias to Q, K and V. And qwen35 (2026-12-21, Qwen3.5,
 * the AI that sees images): 3 of every 4 layers are Gated DeltaNet (a running state instead of a cache) and the
 * 4th is attention with an output gate and partial, 3-D (time, row, column) rotary positions. No libc and no fixed model
 * size: every dimension comes from the file, so changing the model is changing the file.
 * The host supplies pal_alloc() and pal_parallel(). AVX2 and FMA are required. */
#ifndef IA_MOTOR_H
#define IA_MOTOR_H
#include <stdint.h>
#include <immintrin.h>
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef uint64_t u64;typedef int8_t s8;typedef int32_t s32;
/* Zeroed memory that lasts for the whole run; 0 when there is not enough. */
static void *pal_alloc(u64 bytes);
/* Calls fn(arg,i,n) once per worker, i in 0..n-1, and returns when all have finished. */
static void pal_parallel(void (*fn)(void *,u32,u32),void *arg);
/* ---- Text and math helpers ---- */
static u32 m_len(const char *s){u32 n=0;while(s[n])n++;return n;}
static int m_eq(const char *a,u64 an,const char *b){u64 i=0;while(i<an&&b[i]&&a[i]==b[i])i++;return i==an&&!b[i];}
static void m_copy(void *p,const void *q,u64 n){u8 *d=p;const u8 *s=q;__asm__ volatile("rep movsb":"+D"(d),"+S"(s),"+c"(n)::"memory");}
static float m_sqrt(float x){return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(x)));}
static double m_sin_cos(double x,double *c){
 const double pi=3.14159265358979323846;double q=x/(2*pi);q=(double)(s32)(q+(q<0?-.5:.5));x-=q*2*pi;double x2=x*x;
 *c=1-x2/2*(1-x2/12*(1-x2/30*(1-x2/56*(1-x2/90*(1-x2/132*(1-x2/182))))));
 return x*(1-x2/6*(1-x2/20*(1-x2/42*(1-x2/72*(1-x2/110*(1-x2/156))))));
}
static double m_exp(double x){if(x<-700)return 0;s32 k=(s32)(x/0.693147180559945+(x<0?-.5:.5));double r=x-k*0.693147180559945,t=1,s=1;for(u32 i=1;i<14;i++){t*=r/i;s+=t;}union{double d;u64 u;}p;p.u=(u64)(k+1023)<<52;return s*p.d;}
static double m_log(double x){union{double d;u64 u;}p;p.d=x;s32 e=(s32)((p.u>>52)&2047)-1023;p.u=(p.u&0xfffffffffffffull)|(1023ull<<52);double y=(p.d-1)/(p.d+1),y2=y*y,t=y,s=0;for(u32 i=1;i<30;i+=2){s+=t/i;t*=y2;}return 2*s+e*0.693147180559945;}
/* ---- Tensors ---- */
enum {T_F32=0,T_F16=1,T_Q80=8,T_Q4K=12,T_Q5K=13,T_Q6K=14,T_BF16=30};
struct Tensor {const u8 *data;u64 cols,rows;u32 type,row_bytes;};
static float f16(u16 h){u32 s=(u32)(h&0x8000)<<16,e=(h>>10)&31,m=h&1023,v;if(!e){if(!m)v=s;else{e=127-15+1;while(!(m&1024)){m<<=1;e--;}m&=1023;v=s|(e<<23)|(m<<13);}}else if(e==31)v=s|0x7f800000|(m<<13);else v=s|((e+127-15)<<23)|(m<<13);union{u32 u;float f;}c;c.u=v;return c.f;}
static u32 row_size(u32 type,u64 cols){return type==T_F32?(u32)cols*4:type==T_F16||type==T_BF16?(u32)cols*2:type==T_Q4K?(u32)(cols/256*144):type==T_Q6K?(u32)(cols/256*210):type==T_Q5K?(u32)(cols/256*176):type==T_Q80?(u32)(cols/32*34):0;}
static void q4_scale(u32 j,const u8 *q,u32 *d,u32 *m){if(j<4){*d=q[j]&63;*m=q[j+4]&63;}else{*d=(q[j+4]&15)|((u32)(q[j-4]>>6)<<4);*m=(q[j+4]>>4)|((u32)(q[j]>>6)<<4);}}
static void row_floats(const struct Tensor *t,u64 r,float *y){
 const u8 *p=t->data+r*t->row_bytes;u64 n=t->cols;
 if(t->type==T_F32){m_copy(y,p,n*4);return;}
 if(t->type==T_F16){for(u64 i=0;i<n;i++){u16 h;m_copy(&h,p+i*2,2);y[i]=f16(h);}return;}
 if(t->type==T_BF16){for(u64 i=0;i<n;i++){u16 h;m_copy(&h,p+i*2,2);union{u32 u;float f;}c;c.u=(u32)h<<16;y[i]=c.f;}return;}
 if(t->type==T_Q80){for(u64 b=0;b<n/32;b++,p+=34){u16 hd;m_copy(&hd,p,2);float d=f16(hd);for(u32 l=0;l<32;l++)y[b*32+l]=d*(float)(s8)p[2+l];}return;}
 if(t->type==T_Q5K){for(u64 b=0;b<n/256;b++,p+=176){u16 hd,hm;m_copy(&hd,p,2);m_copy(&hm,p+2,2);float d=f16(hd),mn=f16(hm);const u8 *sc=p+4,*qh=p+16,*q=p+48;u32 is=0;
   for(u32 j=0;j<4;j++,q+=32,is+=2){u32 s,m;q4_scale(is,sc,&s,&m);float d1=d*(float)s,m1=mn*(float)m;q4_scale(is+1,sc,&s,&m);float d2=d*(float)s,m2=mn*(float)m;
    for(u32 l=0;l<32;l++)y[l]=d1*(float)((q[l]&15)|(((qh[l]>>(2*j))&1)<<4))-m1;for(u32 l=0;l<32;l++)y[32+l]=d2*(float)((q[l]>>4)|(((qh[l]>>(2*j+1))&1)<<4))-m2;y+=64;}}return;}
 if(t->type==T_Q4K){for(u64 b=0;b<n/256;b++,p+=144){u16 hd,hm;m_copy(&hd,p,2);m_copy(&hm,p+2,2);float d=f16(hd),mn=f16(hm);const u8 *sc=p+4,*q=p+16;u32 is=0;
   for(u32 j=0;j<256;j+=64,q+=32,is+=2){u32 s,m;q4_scale(is,sc,&s,&m);float d1=d*(float)s,m1=mn*(float)m;q4_scale(is+1,sc,&s,&m);float d2=d*(float)s,m2=mn*(float)m;
    for(u32 l=0;l<32;l++)y[l]=d1*(float)(q[l]&15)-m1;for(u32 l=0;l<32;l++)y[32+l]=d2*(float)(q[l]>>4)-m2;y+=64;}}return;}
 for(u64 b=0;b<n/256;b++,p+=210){const u8 *ql=p,*qh=p+128;const s8 *sc=(const s8 *)(p+192);u16 hd;m_copy(&hd,p+208,2);float d=f16(hd);
  for(u32 g=0;g<256;g+=128,ql+=64,qh+=32,sc+=8,y+=128)for(u32 l=0;l<32;l++){u32 is=l/16;s32 q1=(s32)((ql[l]&15)|((qh[l]&3)<<4))-32,q2=(s32)((ql[l+32]&15)|(((qh[l]>>2)&3)<<4))-32,q3=(s32)((ql[l]>>4)|(((qh[l]>>4)&3)<<4))-32,q4=(s32)((ql[l+32]>>4)|(((qh[l]>>6)&3)<<4))-32;y[l]=d*(float)sc[is]*(float)q1;y[l+32]=d*(float)sc[is+2]*(float)q2;y[l+64]=d*(float)sc[is+4]*(float)q3;y[l+96]=d*(float)sc[is+6]*(float)q4;}}
}
static float dot(const float *a,const float *b,u64 n){__m256 s=_mm256_setzero_ps(),s2=_mm256_setzero_ps();u64 i=0;for(;i+16<=n;i+=16){s=_mm256_fmadd_ps(_mm256_loadu_ps(a+i),_mm256_loadu_ps(b+i),s);s2=_mm256_fmadd_ps(_mm256_loadu_ps(a+i+8),_mm256_loadu_ps(b+i+8),s2);}s=_mm256_add_ps(s,s2);__m128 h=_mm_add_ps(_mm256_castps256_ps128(s),_mm256_extractf128_ps(s,1));h=_mm_hadd_ps(h,h);h=_mm_hadd_ps(h,h);float r=_mm_cvtss_f32(h);for(;i<n;i++)r+=a[i]*b[i];return r;}
/* ---- Model ---- */
struct Q8 {float d;s32 pad;s8 q[256];short bs[16];};
struct Layer {struct Tensor attn_norm,q,k,v,q_norm,k_norm,wo,ffn_norm,gate,up,down,bq,bk,bv;float *kc,*vc;
 /* qwen35 Gated DeltaNet layer (lin=1): its tensors, the last conv_k-1 inputs of the convolution and the running state. */
 struct Tensor qkv,gz,ssm_a,ssm_al,ssm_be,conv,ssm_dt,ssm_norm,ssm_out,qkvz,ssm_ba;u32 lin;   /* newer files join qkv+gz and beta+alpha */float *cs,*ss,*cs_snap,*ss_snap;};
struct Vocab {const char **str;u32 *len;s32 *type;u32 count;u32 *hash;u32 hash_size;const char **ml,**mr;u32 *mll,*mrl;u32 merges;u32 *mhash;u32 mhash_size;u32 eos;u32 *special;u32 nspecial;};
struct Model {u32 qwen2,layers,embd,ff,heads,heads_kv,dim,n_ctx;double freq_base;float eps;struct Layer *layer;struct Tensor embed,out,out_norm;struct Vocab v;u32 pos;float *scratch,*x,*n,*qb,*kb,*vb,*ab,*f1,*f2,*f3,*logits,*row_tmp;u32 threads;double *rope_c,*rope_s;struct Q8 *q8;u32 q8_blocks,no_q8;
 /* Batch of up to NB tokens read together (forward_batch); nb is 0 when there was no memory for it. */
 float *bx,*bn,*bq,*bk,*bv,*ba,*bf1,*bf2,*bf3,*bcb,*bbb,*bqg,*bgt,*bob;struct Q8 *bq8;u32 nb;
 /* qwen35: rotary dims and their 3-D sections, the DeltaNet sizes (key dim, key heads, value heads, value width,
  * conv width), rpos (the next text position: after an image it is less than pos) and the work buffers. A snapshot of
  * the running states at snap_pos lets a conversation go back to the end of the system prompt (model_set_pos). */
 u32 q35,nrot,sec[4],ssm_k,ssm_kh,ssm_vh,ssm_inner,conv_k,rpos,snap_pos,snap_rpos,has_snap;float *qg,*gb,*cb,*zb,*bb,*alb,*ob;};
#define NB 32u
/* GGUF reader */
struct Rd {const u8 *p,*end;int bad;};
static u64 rd_n(struct Rd *r,u32 n){if((u64)(r->end-r->p)<n){r->bad=1;return 0;}u64 v=0;for(u32 i=0;i<n;i++)v|=(u64)r->p[i]<<(i*8);r->p+=n;return v;}
static const char *rd_s(struct Rd *r,u64 *n){*n=rd_n(r,8);if(r->bad||(u64)(r->end-r->p)<*n){r->bad=1;*n=0;return "";}const char *s=(const char *)r->p;r->p+=*n;return s;}
static u32 ty_size(u32 t){return t==0||t==1||t==7?1:t==2||t==3?2:t==4||t==5||t==6?4:t==10||t==11||t==12?8:0;}
static void rd_skip(struct Rd *r,u32 t){if(t==8){u64 n;rd_s(r,&n);return;}if(t==9){u32 e=(u32)rd_n(r,4);u64 c=rd_n(r,8);if(e==8){for(u64 i=0;i<c&&!r->bad;i++){u64 n;rd_s(r,&n);}return;}if((u64)(r->end-r->p)<c*ty_size(e)){r->bad=1;return;}r->p+=c*ty_size(e);return;}u32 z=ty_size(t);if(!z)r->bad=1;else rd_n(r,z);}
static int suffix(const char *k,u64 n,const char *s){u32 m=m_len(s);if(n<m)return 0;return m_eq(k+n-m,m,s);}
static u32 fnv(const char *s,u32 n){u32 h=2166136261u;for(u32 i=0;i<n;i++){h^=(u8)s[i];h*=16777619u;}return h;}
static int tensor_name(const char *n,u64 l,const char *s,u32 *blk){if(l<4||n[0]!='b'||n[1]!='l'||n[2]!='k'||n[3]!='.')return 0;u64 i=4;u32 v=0;while(i<l&&n[i]>='0'&&n[i]<='9')v=v*10+(u32)(n[i++]-'0');if(i>=l||n[i++]!='.')return 0;*blk=v;return m_eq(n+i,l-i,s);}
/* Loads from memory; err names what is missing or unsupported. Context size follows ctx_tokens. */
static int model_load(struct Model *m,const u8 *file,u64 size,u32 ctx_tokens,u32 threads,const char **err){
 if(ctx_tokens>4096){*err="contexto mayor de 4096 tokens";return 0;}
 struct Rd r={file,file+size,0};*err="no es un archivo GGUF";if(size<24||rd_n(&r,4)!=0x46554747)return 0;u32 ver=(u32)rd_n(&r,4);if(ver<2)return 0;u64 nt=rd_n(&r,8),nk=rd_n(&r,8);u64 align=32;
 struct Vocab *v=&m->v;u32 nextn=0,blocks=0,embd=0,ff=0,heads=0,hkv=0,dim=0;double base=10000;float eps=1e-6f;int tie=1;v->eos=~0u;
 for(u64 i=0;i<nk&&!r.bad;i++){u64 kl;const char *k=rd_s(&r,&kl);u32 t=(u32)rd_n(&r,4);
  if(t==4||t==5){const u8 *save=r.p;u32 val=(u32)rd_n(&r,4);
   if(suffix(k,kl,".block_count"))blocks=val;else if(suffix(k,kl,".embedding_length"))embd=val;else if(suffix(k,kl,".feed_forward_length"))ff=val;else if(suffix(k,kl,".attention.head_count"))heads=val;else if(suffix(k,kl,".attention.head_count_kv"))hkv=val;else if(suffix(k,kl,".attention.key_length"))dim=val;else if(m_eq(k,kl,"tokenizer.ggml.eos_token_id"))v->eos=val;else if(m_eq(k,kl,"general.alignment"))align=val;else if(suffix(k,kl,".rope.dimension_count"))m->nrot=val;else if(suffix(k,kl,".ssm.conv_kernel"))m->conv_k=val;else if(suffix(k,kl,".ssm.state_size"))m->ssm_k=val;else if(suffix(k,kl,".ssm.group_count"))m->ssm_kh=val;else if(suffix(k,kl,".ssm.time_step_rank"))m->ssm_vh=val;else if(suffix(k,kl,".ssm.inner_size"))m->ssm_inner=val;else if(suffix(k,kl,".nextn_predict_layers"))nextn=val;(void)save;continue;}
  if(t==9&&suffix(k,kl,".rope.dimension_sections")){u32 e=(u32)rd_n(&r,4);u64 c=rd_n(&r,8);for(u64 j=0;j<c&&!r.bad;j++){u32 val=(u32)rd_n(&r,ty_size(e));if(j<4)m->sec[j]=val;}continue;}
  if(t==8&&m_eq(k,kl,"general.architecture")){u64 an;const char *as=rd_s(&r,&an);m->qwen2=an==5&&as[0]=='q'&&as[1]=='w'&&as[2]=='e'&&as[3]=='n'&&as[4]=='2';m->q35=m_eq(as,an,"qwen35");continue;}
  if(t==6){u32 u=(u32)rd_n(&r,4);union{u32 u;float f;}c;c.u=u;if(suffix(k,kl,".rope.freq_base"))base=c.f;else if(suffix(k,kl,"layer_norm_rms_epsilon"))eps=c.f;continue;}
  if(t==9&&m_eq(k,kl,"tokenizer.ggml.tokens")){rd_n(&r,4);u64 c=rd_n(&r,8);if(c>4000000){r.bad=1;break;}v->count=(u32)c;v->str=pal_alloc(c*8);v->len=pal_alloc(c*4);v->type=pal_alloc(c*4);if(!v->str||!v->len||!v->type){*err="sin memoria";return 0;}for(u64 j=0;j<c&&!r.bad;j++){u64 l;v->str[j]=rd_s(&r,&l);v->len[j]=(u32)l;}continue;}
  if(t==9&&m_eq(k,kl,"tokenizer.ggml.token_type")){rd_n(&r,4);u64 c=rd_n(&r,8);if(c!=v->count||!v->type){r.bad=1;break;}for(u64 j=0;j<c;j++)v->type[j]=(s32)rd_n(&r,4);continue;}
  if(t==9&&m_eq(k,kl,"tokenizer.ggml.merges")){rd_n(&r,4);u64 c=rd_n(&r,8);v->merges=(u32)c;v->ml=pal_alloc(c*8);v->mr=pal_alloc(c*8);v->mll=pal_alloc(c*4);v->mrl=pal_alloc(c*4);if(!v->ml||!v->mr||!v->mll||!v->mrl){*err="sin memoria";return 0;}
   for(u64 j=0;j<c&&!r.bad;j++){u64 l;const char *s=rd_s(&r,&l);u32 sp=0;while(sp<l&&s[sp]!=' ')sp++;v->ml[j]=s;v->mll[j]=sp;v->mr[j]=s+sp+1;v->mrl[j]=(u32)l-sp-1;}continue;}
  rd_skip(&r,t);}
 if(r.bad){*err="metadatos danados";return 0;}
 if(!blocks||!embd||!ff||!heads||!v->count||!v->merges){*err="faltan datos del modelo";return 0;}
 if(!hkv)hkv=heads;if(!dim)dim=embd/heads;
 m->layers=blocks;m->embd=embd;m->ff=ff;m->heads=heads;m->heads_kv=hkv;m->dim=dim;m->freq_base=base;m->eps=eps;m->threads=threads;m->n_ctx=ctx_tokens;(void)tie;
 m->layer=pal_alloc((u64)blocks*sizeof(struct Layer));if(!m->layer){*err="sin memoria";return 0;}
 /* Tensor table: offsets are relative to the aligned data start, known once it has been read. */
 struct Pending {struct Tensor *t;u64 off;};struct Pending *pend=pal_alloc(nt*sizeof(struct Pending));if(!pend){*err="sin memoria";return 0;}u64 np=0;
 for(u64 i=0;i<nt&&!r.bad;i++){u64 l;const char *n=rd_s(&r,&l);u32 d=(u32)rd_n(&r,4);u64 sh[4]={1,1,1,1};for(u32 j=0;j<d&&j<4;j++)sh[j]=rd_n(&r,8);u32 ty=(u32)rd_n(&r,4);u64 off=rd_n(&r,8);struct Tensor *t=0;u32 b;
  if(m_eq(n,l,"token_embd.weight"))t=&m->embed;else if(m_eq(n,l,"output.weight"))t=&m->out;else if(m_eq(n,l,"output_norm.weight"))t=&m->out_norm;
  else if(tensor_name(n,l,"attn_norm.weight",&b)&&b<blocks)t=&m->layer[b].attn_norm;else if(tensor_name(n,l,"attn_q.weight",&b)&&b<blocks)t=&m->layer[b].q;else if(tensor_name(n,l,"attn_k.weight",&b)&&b<blocks)t=&m->layer[b].k;else if(tensor_name(n,l,"attn_v.weight",&b)&&b<blocks)t=&m->layer[b].v;else if(tensor_name(n,l,"attn_q_norm.weight",&b)&&b<blocks)t=&m->layer[b].q_norm;else if(tensor_name(n,l,"attn_k_norm.weight",&b)&&b<blocks)t=&m->layer[b].k_norm;else if(tensor_name(n,l,"attn_output.weight",&b)&&b<blocks)t=&m->layer[b].wo;else if(tensor_name(n,l,"attn_q.bias",&b)&&b<blocks)t=&m->layer[b].bq;else if(tensor_name(n,l,"attn_k.bias",&b)&&b<blocks)t=&m->layer[b].bk;else if(tensor_name(n,l,"attn_v.bias",&b)&&b<blocks)t=&m->layer[b].bv;else if(tensor_name(n,l,"ffn_norm.weight",&b)&&b<blocks)t=&m->layer[b].ffn_norm;else if(tensor_name(n,l,"ffn_gate.weight",&b)&&b<blocks)t=&m->layer[b].gate;else if(tensor_name(n,l,"ffn_up.weight",&b)&&b<blocks)t=&m->layer[b].up;else if(tensor_name(n,l,"ffn_down.weight",&b)&&b<blocks)t=&m->layer[b].down;
  else if(tensor_name(n,l,"post_attention_norm.weight",&b)&&b<blocks)t=&m->layer[b].ffn_norm;else if(tensor_name(n,l,"attn_qkv.weight",&b)&&b<blocks)t=&m->layer[b].qkv;else if(tensor_name(n,l,"attn_gate.weight",&b)&&b<blocks)t=&m->layer[b].gz;else if(tensor_name(n,l,"ssm_a",&b)&&b<blocks)t=&m->layer[b].ssm_a;else if(tensor_name(n,l,"ssm_alpha.weight",&b)&&b<blocks)t=&m->layer[b].ssm_al;else if(tensor_name(n,l,"ssm_beta.weight",&b)&&b<blocks)t=&m->layer[b].ssm_be;else if(tensor_name(n,l,"ssm_conv1d.weight",&b)&&b<blocks)t=&m->layer[b].conv;else if(tensor_name(n,l,"ssm_dt.bias",&b)&&b<blocks)t=&m->layer[b].ssm_dt;else if(tensor_name(n,l,"ssm_norm.weight",&b)&&b<blocks)t=&m->layer[b].ssm_norm;else if(tensor_name(n,l,"ssm_out.weight",&b)&&b<blocks)t=&m->layer[b].ssm_out;else if(tensor_name(n,l,"attn_qkv_gate.weight",&b)&&b<blocks)t=&m->layer[b].qkvz;else if(tensor_name(n,l,"ssm_beta_alpha.weight",&b)&&b<blocks)t=&m->layer[b].ssm_ba;
  if(!t)continue;t->cols=sh[0];t->rows=sh[1];t->type=ty;t->row_bytes=row_size(ty,sh[0]);if(!t->row_bytes){*err="formato de pesos no admitido";return 0;}pend[np].t=t;pend[np].off=off;np++;}
 if(r.bad){*err="tabla de tensores danada";return 0;}
 u64 base_off=(u64)(r.p-file);base_off=(base_off+align-1)/align*align;
 for(u64 i=0;i<np;i++){u64 at=base_off+pend[i].off;u64 need=pend[i].t->rows*pend[i].t->row_bytes;if(at+need>size){*err="archivo incompleto";return 0;}pend[i].t->data=file+at;}
 if(!m->out.data)m->out=m->embed;
 /* Newer qwen35 files add nextn_predict_layers layers at the end that guess several tokens at once: not used. */
 if(m->q35&&nextn&&nextn<blocks){blocks-=nextn;m->layers=blocks;}
 if(!m->embed.data||!m->out_norm.data){*err="faltan tensores";return 0;}
 if(m->q35){u32 vd=m->ssm_vh?m->ssm_inner/m->ssm_vh:0;if(!m->nrot||m->nrot>dim||!m->ssm_k||!m->ssm_kh||!m->ssm_vh||m->ssm_vh%m->ssm_kh||!vd||vd>512||m->conv_k<2||m->conv_k>8){*err="datos de qwen35 incompletos";return 0;}
  u64 kdim=(u64)m->ssm_kh*m->ssm_k,cdim=2*kdim+m->ssm_inner;
  for(u32 i=0;i<blocks;i++){struct Layer *L=&m->layer[i];if(!L->qkv.data&&!L->qkvz.data)continue;L->lin=1;
   int joined=L->qkvz.data&&L->ssm_ba.data;if(joined&&(L->qkvz.rows!=cdim+m->ssm_inner||L->ssm_ba.rows!=2*m->ssm_vh)){*err="capa de qwen35 rara";return 0;}
   if(!L->attn_norm.data||(!joined&&(!L->qkv.data||!L->gz.data||!L->ssm_al.data||!L->ssm_be.data||L->qkv.rows!=cdim))||!L->ssm_a.data||!L->conv.data||!L->ssm_dt.data||!L->ssm_norm.data||!L->ssm_out.data||!L->ffn_norm.data||!L->gate.data||!L->up.data||!L->down.data
    ||L->ssm_a.type!=T_F32||L->conv.type!=T_F32||L->ssm_dt.type!=T_F32||L->ssm_norm.type!=T_F32||L->conv.cols!=m->conv_k||L->conv.rows!=cdim){*err="capa de qwen35 incompleta";return 0;}
   u64 st=(u64)m->ssm_vh*m->ssm_k*vd,cv=(u64)(m->conv_k-1)*cdim;L->ss=pal_alloc(st*4);L->cs=pal_alloc(cv*4);L->ss_snap=pal_alloc(st*4);L->cs_snap=pal_alloc(cv*4);if(!L->ss||!L->cs||!L->ss_snap||!L->cs_snap){*err="sin memoria";return 0;}}
  m->qg=pal_alloc((u64)heads*dim*8);m->gb=pal_alloc((u64)heads*dim*4);m->cb=pal_alloc((cdim+m->ssm_inner)*4);m->zb=pal_alloc((u64)m->ssm_inner*4);m->ob=pal_alloc((u64)m->ssm_inner*4);m->bb=pal_alloc((u64)m->ssm_vh*8);m->alb=pal_alloc((u64)m->ssm_vh*4);
  if(!m->qg||!m->gb||!m->cb||!m->zb||!m->ob||!m->bb||!m->alb){*err="sin memoria";return 0;}}
 for(u32 i=0;i<blocks;i++){struct Layer *L=&m->layer[i];if(L->lin)continue;if(!L->attn_norm.data||!L->q.data||!L->k.data||!L->v.data||(!m->qwen2&&(!L->q_norm.data||!L->k_norm.data))||!L->wo.data||!L->ffn_norm.data||!L->gate.data||!L->up.data||!L->down.data){*err="arquitectura no admitida";return 0;}
  if((L->bq.data&&L->bq.type!=T_F32)||(L->bk.data&&L->bk.type!=T_F32)||(L->bv.data&&L->bv.type!=T_F32)){*err="sesgos en formato no admitido";return 0;}
  u64 each=(u64)ctx_tokens*hkv*dim*4;L->kc=pal_alloc(each);L->vc=pal_alloc(each);if(!L->kc||!L->vc){*err="sin memoria para el contexto";return 0;}}
 u64 tmp=(u64)(embd*4)*4+(u64)heads*dim*4*4+(u64)ff*4*3+(u64)v->count*4+((u64)threads+1)*((u64)ff+embd+64)*4;float *f=pal_alloc(tmp+4096);if(!f){*err="sin memoria";return 0;}
 m->x=f;f+=embd;m->n=f;f+=embd;m->qb=f;f+=heads*dim;m->kb=f;f+=hkv*dim;m->vb=f;f+=hkv*dim;m->ab=f;f+=heads*dim;m->f1=f;f+=ff;m->f2=f;f+=ff;m->f3=f;f+=embd;m->logits=f;f+=v->count;m->row_tmp=f;
 m->q8_blocks=(ff>embd?ff:embd)/256+1;m->q8=pal_alloc((u64)m->q8_blocks*sizeof(*m->q8)+64);if(!m->q8){*err="sin memoria";return 0;}
 {u64 H=(u64)heads*dim,K=(u64)hkv*dim,per=(u64)embd*3+H*2+K*2+(u64)ff*2;float *g=pal_alloc(per*NB*4+4096);struct Q8 *gq=pal_alloc((u64)NB*m->q8_blocks*sizeof(struct Q8)+64);
  if(g&&gq){m->bx=g;g+=(u64)embd*NB;m->bn=g;g+=(u64)embd*NB;m->bf3=g;g+=(u64)embd*NB;m->bq=g;g+=H*NB;m->ba=g;g+=H*NB;m->bk=g;g+=K*NB;m->bv=g;g+=K*NB;m->bf1=g;g+=(u64)ff*NB;m->bf2=g;m->bq8=gq;m->nb=NB;}
  /* qwen35 in batches: the projections of the running layers, the doubled q with its gate, and their outputs. */
  if(m->nb&&m->q35){u64 cz=2ull*m->ssm_kh*m->ssm_k+2ull*m->ssm_inner;m->bcb=pal_alloc(cz*NB*4);m->bbb=pal_alloc(2ull*m->ssm_vh*NB*4);m->bqg=pal_alloc(2*H*NB*4);m->bgt=pal_alloc(H*NB*4);m->bob=pal_alloc((u64)m->ssm_inner*NB*4);
   if(!m->bcb||!m->bbb||!m->bqg||!m->bgt||!m->bob)m->nb=0;}}
 {u32 rd=m->q35?m->nrot:dim;m->rope_c=pal_alloc((u64)ctx_tokens*(rd/2)*8);m->rope_s=pal_alloc((u64)ctx_tokens*(rd/2)*8);if(!m->rope_c||!m->rope_s){*err="sin memoria";return 0;}
 double scale=m_exp(m_log(base)*(-2.0/rd));for(u32 p=0;p<ctx_tokens;p++){double th=p;for(u32 d=0;d<rd/2;d++){double c,s=m_sin_cos(th,&c);m->rope_c[(u64)p*(rd/2)+d]=c;m->rope_s[(u64)p*(rd/2)+d]=s;th*=scale;}}}
 /* Vocabulary and merge indexes. */
 v->hash_size=v->count*4|1;v->hash=pal_alloc((u64)v->hash_size*4);v->mhash_size=v->merges*4|1;v->mhash=pal_alloc((u64)v->mhash_size*4);v->special=pal_alloc(4096*4);if(!v->hash||!v->mhash||!v->special){*err="sin memoria";return 0;}
 for(u32 i=0;i<v->count;i++){u32 h=fnv(v->str[i],v->len[i])%v->hash_size;while(v->hash[h])h=(h+1)%v->hash_size;v->hash[h]=i+1;if(v->type[i]!=1&&v->type[i]!=6&&v->len[i]>2&&v->nspecial<4096)v->special[v->nspecial++]=i;}
 for(u32 i=0;i<v->merges;i++){u32 h=(fnv(v->ml[i],v->mll[i])*31u+fnv(v->mr[i],v->mrl[i]))%v->mhash_size;while(v->mhash[h])h=(h+1)%v->mhash_size;v->mhash[h]=i+1;}
 *err="";return 1;
}
/* ---- Forward pass ---- */
/* Quantized rows are multiplied with integers: the input vector goes to 8 bits, block by block. */
static void q8_prepare(struct Q8 *o,const float *x,u64 cols){
 for(u64 b=0;b<cols/256;b++,o++,x+=256){float mx=0;for(u32 i=0;i<256;i++){float a=x[i]<0?-x[i]:x[i];if(a>mx)mx=a;}o->d=mx/127.0f;float inv=mx>0?127.0f/mx:0;
  for(u32 i=0;i<16;i++)o->bs[i]=0;for(u32 i=0;i<256;i++){s32 v=_mm_cvtss_si32(_mm_set_ss(x[i]*inv));o->q[i]=(s8)v;o->bs[i/16]=(short)(o->bs[i/16]+v);}}
}
static inline s32 hsum128(__m128i v){v=_mm_add_epi32(v,_mm_shuffle_epi32(v,0x4e));v=_mm_add_epi32(v,_mm_shuffle_epi32(v,0xb1));return _mm_cvtsi128_si32(v);}
static inline s32 hsum256(__m256i v){return hsum128(_mm_add_epi32(_mm256_castsi256_si128(v),_mm256_extracti128_si256(v,1)));}
/* Scales enter through madd, so each block needs one horizontal sum instead of one per sub-block. */
static float dot_q4(const u8 *p,const struct Q8 *x,u64 blocks){
 const __m256i low=_mm256_set1_epi8(15);float r=0;
 for(u64 b=0;b<blocks;b++,p+=144,x++){u16 hd,hm;m_copy(&hd,p,2);m_copy(&hm,p+2,2);float dd=f16(hd)*x->d,dm=f16(hm)*x->d;const u8 *sc=p+4,*q=p+16;const s8 *xq=x->q;s32 mins=0;u32 is=0;__m256i acc=_mm256_setzero_si256();
  for(u32 j=0;j<4;j++,q+=32,xq+=64,is+=2){__m256i v=_mm256_loadu_si256((const void *)q),lo=_mm256_and_si256(v,low),hi=_mm256_and_si256(_mm256_srli_epi16(v,4),low);u32 a1,m1,a2,m2;q4_scale(is,sc,&a1,&m1);q4_scale(is+1,sc,&a2,&m2);
   acc=_mm256_add_epi32(acc,_mm256_madd_epi16(_mm256_maddubs_epi16(lo,_mm256_loadu_si256((const void *)xq)),_mm256_set1_epi16((short)a1)));
   acc=_mm256_add_epi32(acc,_mm256_madd_epi16(_mm256_maddubs_epi16(hi,_mm256_loadu_si256((const void *)(xq+32))),_mm256_set1_epi16((short)a2)));
   mins+=(s32)m1*(x->bs[is*2]+x->bs[is*2+1])+(s32)m2*(x->bs[is*2+2]+x->bs[is*2+3]);}
  r+=dd*(float)hsum256(acc)-dm*(float)mins;}
 return r;
}
/* Q8_0 (blocks of 32 with a half-float scale) against the activations in Q8: the 4B's projections (2026-12-21). */
static float dot_q80(const u8 *p,const struct Q8 *x,u64 blocks){
 __m256 acc=_mm256_setzero_ps();const __m256i ones=_mm256_set1_epi16(1);
 for(u64 b=0;b<blocks;b++,x++){__m256 sub=_mm256_setzero_ps();
  for(u32 k=0;k<8;k++,p+=34){__m256i w=_mm256_loadu_si256((const void *)(p+2)),q=_mm256_loadu_si256((const void *)(x->q+32*k));
   __m256i d=_mm256_madd_epi16(_mm256_maddubs_epi16(_mm256_sign_epi8(w,w),_mm256_sign_epi8(q,w)),ones);
   sub=_mm256_fmadd_ps(_mm256_cvtepi32_ps(d),_mm256_set1_ps(_cvtsh_ss(*(const u16 *)p)),sub);}
  acc=_mm256_fmadd_ps(sub,_mm256_set1_ps(x->d),acc);}
 __m128 h=_mm_add_ps(_mm256_castps256_ps128(acc),_mm256_extractf128_ps(acc,1));h=_mm_add_ps(h,_mm_movehl_ps(h,h));h=_mm_add_ss(h,_mm_shuffle_ps(h,h,1));return _mm_cvtss_f32(h);
}
static float dot_q6(const u8 *p,const struct Q8 *x,u64 blocks){
 const __m256i low=_mm256_set1_epi8(15),two=_mm256_set1_epi8(3);float r=0;
 for(u64 b=0;b<blocks;b++,p+=210,x++){const u8 *ql=p,*qh=p+128;const s8 *sc=(const s8 *)(p+192);u16 hd;m_copy(&hd,p+208,2);float dd=f16(hd)*x->d;const s8 *xq=x->q;
  __m256i sc16=_mm256_cvtepi8_epi16(_mm_loadu_si128((const void *)sc)),acc=_mm256_setzero_si256();
  s32 offs=hsum256(_mm256_madd_epi16(_mm256_loadu_si256((const void *)x->bs),sc16));
  for(u32 g=0;g<2;g++,ql+=64,qh+=32,sc+=8,xq+=128){__m256i A=_mm256_loadu_si256((const void *)ql),B=_mm256_loadu_si256((const void *)(ql+32)),H=_mm256_loadu_si256((const void *)qh);
   __m256i Q[4];Q[0]=_mm256_or_si256(_mm256_and_si256(A,low),_mm256_slli_epi16(_mm256_and_si256(H,two),4));
   Q[1]=_mm256_or_si256(_mm256_and_si256(B,low),_mm256_slli_epi16(_mm256_and_si256(_mm256_srli_epi16(H,2),two),4));
   Q[2]=_mm256_or_si256(_mm256_and_si256(_mm256_srli_epi16(A,4),low),_mm256_slli_epi16(_mm256_and_si256(_mm256_srli_epi16(H,4),two),4));
   Q[3]=_mm256_or_si256(_mm256_and_si256(_mm256_srli_epi16(B,4),low),_mm256_slli_epi16(_mm256_and_si256(_mm256_srli_epi16(H,6),two),4));
   for(u32 i=0;i<4;i++){__m256i s=_mm256_set_m128i(_mm_set1_epi16(sc[i*2+1]),_mm_set1_epi16(sc[i*2]));acc=_mm256_add_epi32(acc,_mm256_madd_epi16(_mm256_maddubs_epi16(Q[i],_mm256_loadu_si256((const void *)(xq+i*32))),s));}}
  r+=dd*(float)(hsum256(acc)-32*offs);}
 return r;
}
static float dot_f16(const u8 *p,const float *x,u64 n){__m256 s=_mm256_setzero_ps();u64 i=0;for(;i+8<=n;i+=8)s=_mm256_fmadd_ps(_mm256_cvtph_ps(_mm_loadu_si128((const void *)(p+i*2))),_mm256_loadu_ps(x+i),s);__m128 h=_mm_add_ps(_mm256_castps256_ps128(s),_mm256_extractf128_ps(s,1));h=_mm_hadd_ps(h,h);h=_mm_hadd_ps(h,h);float r=_mm_cvtss_f32(h);for(;i<n;i++){u16 v;m_copy(&v,p+i*2,2);r+=f16(v)*x[i];}return r;}
struct Mat {const struct Tensor *t;const float *x;float *y;struct Model *m;const struct Q8 *q8;};
static void mat_job(void *a,u32 w,u32 n){
 struct Mat *j=a;const struct Tensor *t=j->t;u64 per=(t->rows+n-1)/n,from=per*w,to=from+per;if(to>t->rows)to=t->rows;
 if(j->q8){const u8 *p=t->data+from*t->row_bytes;u64 blocks=t->cols/256;if(t->type==T_Q80)for(u64 r=from;r<to;r++,p+=t->row_bytes)j->y[r]=dot_q80(p,j->q8,blocks);else if(t->type==T_Q4K)for(u64 r=from;r<to;r++,p+=t->row_bytes)j->y[r]=dot_q4(p,j->q8,blocks);else for(u64 r=from;r<to;r++,p+=t->row_bytes)j->y[r]=dot_q6(p,j->q8,blocks);return;}
 if(t->type==T_F16){const u8 *p=t->data+from*t->row_bytes;for(u64 r=from;r<to;r++,p+=t->row_bytes)j->y[r]=dot_f16(p,j->x,t->cols);return;}
 float *tmp=j->m->row_tmp+(u64)w*(j->m->ff+j->m->embd+64);for(u64 r=from;r<to;r++){row_floats(t,r,tmp);j->y[r]=dot(tmp,j->x,t->cols);}
}
static void mat(struct Model *m,const struct Tensor *t,const float *x,float *y){
 struct Mat j={t,x,y,m,0};
 if(!m->no_q8&&(t->type==T_Q4K||t->type==T_Q6K||(t->type==T_Q80&&t->cols%256==0))&&t->cols/256<=m->q8_blocks){q8_prepare(m->q8,x,t->cols);j.q8=m->q8;}
 pal_parallel(mat_job,&j);
}
static void rms(const float *x,const struct Tensor *w,float eps,float *y,u64 n){float wf[8192];float *wp=n<=8192?wf:0;if(!wp)return;row_floats(w,0,wp);double s=0;for(u64 i=0;i<n;i++)s+=x[i]*x[i];float scale=1.0f/m_sqrt((float)(s/(double)n)+eps);for(u64 i=0;i<n;i++)y[i]=x[i]*scale*wp[i];}
static void rope(const struct Model *m,float *v,u32 pos){u32 h=m->dim/2;const double *c=m->rope_c+(u64)pos*h,*s=m->rope_s+(u64)pos*h;for(u32 i=0;i<h;i++){float a=v[i],b=v[i+h];v[i]=(float)(a*c[i]-b*s[i]);v[i+h]=(float)(a*s[i]+b*c[i]);}}
struct Att {struct Model *m;struct Layer *L;u32 pos;const float *q;float *o;};
static void att_job(void *a,u32 w,u32 n){
 struct Att *j=a;struct Model *m=j->m;struct Layer *L=j->L;u32 d=m->dim,len=j->pos+1;u32 gq=m->heads/m->heads_kv;float scale=1.0f/m_sqrt((float)d);
 float *sc=m->row_tmp+(u64)w*(m->ff+m->embd+64);(void)sc;float buf[4096];float *weights=len<=4096?buf:0;if(!weights)return;
 for(u32 h=w;h<m->heads;h+=n){const float *q=j->q+(u64)h*d;u32 kh=h/gq;double mx=-1e30;
  for(u32 t=0;t<len;t++){float v=dot(q,L->kc+(u64)t*m->heads_kv*d+(u64)kh*d,d)*scale;weights[t]=v;if(v>mx)mx=v;}
  double sum=0;for(u32 t=0;t<len;t++){double e=m_exp((double)weights[t]-mx);weights[t]=(float)e;sum+=e;}
  float *o=j->o+(u64)h*d;for(u32 i=0;i<d;i++)o[i]=0;
  for(u32 t=0;t<len;t++){float w2=(float)(weights[t]/sum);const float *vv=L->vc+(u64)t*m->heads_kv*d+(u64)kh*d;for(u32 i=0;i<d;i++)o[i]+=w2*vv[i];}}
}
static void bias(float *v,const struct Tensor *b,u64 n){if(!b->data)return;const float *f=(const float *)b->data;for(u64 i=0;i<n;i++)v[i]+=f[i];}
static void silu(float *x,u64 n){for(u64 i=0;i<n;i++){double v=x[i];x[i]=(float)(v/(1.0+m_exp(-v)));}}
/* ---- qwen35 ---- */
static float sigm(float v){return (float)(1.0/(1.0+m_exp(-(double)v)));}
static float softplus(float v){return v>20?v:(float)m_log(1.0+m_exp((double)v));}
/* Rotary positions on the first nrot dims only; each frequency follows the time, row or column position
 * (interleaved sections: i%3==1 row, i%3==2 column, the rest time). For text the three are the same. */
static void rope35(const struct Model *m,float *v,const u32 *p3){u32 h=m->nrot/2;for(u32 i=0;i<h;i++){u32 ax=(i%3==1&&i<3*m->sec[1])?1:(i%3==2&&i<3*m->sec[2])?2:0;u64 at=(u64)p3[ax]*h+i;float c=(float)m->rope_c[at],s=(float)m->rope_s[at],a=v[i],b=v[i+h];v[i]=a*c-b*s;v[i+h]=a*s+b*c;}}
static void l2n(float *v,u32 n,float mul){double s=0;for(u32 i=0;i<n;i++)s+=(double)v[i]*v[i];float k=mul/m_sqrt((float)s+1e-6f);for(u32 i=0;i<n;i++)v[i]*=k;}
/* Gated delta rule, one value head per job: S = S*decay; S += k (x) beta*(v - S^T k); out = S^T q. */
struct Delta {struct Model *m;struct Layer *L;};
static void delta_job(void *a,u32 w,u32 n){
 struct Delta *j=a;struct Model *m=j->m;u32 kd=m->ssm_k,vd=m->ssm_inner/m->ssm_vh,per=m->ssm_vh/m->ssm_kh;u64 kdim=(u64)m->ssm_kh*kd;float mem[512],del[512];
 for(u32 h=w;h<m->ssm_vh;h+=n){u32 kh=h%m->ssm_kh;   /* GGUF files keep the value heads tiled over the key heads (llama.cpp), not grouped */
 float *S=j->L->ss+(u64)h*kd*vd;const float *q=m->cb+(u64)kh*kd,*k=m->cb+kdim+(u64)kh*kd,*v=m->cb+2*kdim+(u64)h*vd;float dec=m->alb[h],be=m->bb[h],*o=m->ob+(u64)h*vd;
  for(u32 c=0;c<vd;c++)mem[c]=0;
  for(u32 i=0;i<kd;i++){float *r=S+(u64)i*vd,ki=k[i];for(u32 c=0;c<vd;c++){r[c]*=dec;mem[c]+=r[c]*ki;}}
  for(u32 c=0;c<vd;c++){del[c]=(v[c]-mem[c])*be;o[c]=0;}
  for(u32 i=0;i<kd;i++){float *r=S+(u64)i*vd,ki=k[i],qi=q[i];for(u32 c=0;c<vd;c++){r[c]+=ki*del[c];o[c]+=r[c]*qi;}}}
}
/* One token through a running layer: m->cb (q k v before the convolution), m->zb (gate), m->bb and m->alb (beta and
 * alpha before their functions) give m->ob, normalised and gated, ready for ssm_out. The state moves one step. */
static void lin_step(struct Model *m,struct Layer *L){
 u32 kd=m->ssm_k,kH=m->ssm_kh,vH=m->ssm_vh,vd=m->ssm_inner/vH,K=m->conv_k;u64 kdim=(u64)kH*kd,cdim=2*kdim+m->ssm_inner;
 const float *w=(const float *)L->conv.data;float *cs=L->cs;
 for(u64 c=0;c<cdim;c++){float in=m->cb[c],s=w[c*K+K-1]*in;for(u32 k=0;k+1<K;k++)s+=w[c*K+k]*cs[(u64)k*cdim+c];for(u32 k=0;k+2<K;k++)cs[(u64)k*cdim+c]=cs[(u64)(k+1)*cdim+c];cs[(u64)(K-2)*cdim+c]=in;m->cb[c]=s*sigm(s);}
 for(u32 h=0;h<kH;h++){l2n(m->cb+(u64)h*kd,kd,1.0f/m_sqrt((float)kd));l2n(m->cb+kdim+(u64)h*kd,kd,1.0f);}
 const float *A=(const float *)L->ssm_a.data,*dt=(const float *)L->ssm_dt.data;
 for(u32 h=0;h<vH;h++){m->bb[h]=sigm(m->bb[h]);m->alb[h]=(float)m_exp((double)(A[h]*softplus(m->alb[h]+dt[h])));}
 struct Delta dj={m,L};pal_parallel(delta_job,&dj);
 float nw[512];row_floats(&L->ssm_norm,0,nw);
 for(u32 h=0;h<vH;h++){float *o=m->ob+(u64)h*vd,*z=m->zb+(u64)h*vd;double s=0;for(u32 c=0;c<vd;c++)s+=(double)o[c]*o[c];float sc=1.0f/m_sqrt((float)(s/vd)+m->eps);for(u32 c=0;c<vd;c++)o[c]=o[c]*sc*nw[c]*(z[c]*sigm(z[c]));}
}
/* One step of a qwen35 model with m->x already holding the input (a token's embedding or a piece of an image). */
static int forward35(struct Model *m,const u32 *p3,int want_logits){
 if(m->pos>=m->n_ctx)return 0;u32 pos=m->pos,d=m->dim,E=m->embd;float *x=m->x,*n=m->n;
 for(u32 l=0;l<m->layers;l++){struct Layer *L=&m->layer[l];
  rms(x,&L->attn_norm,m->eps,n,E);
  if(L->lin){u32 kd=m->ssm_k,kH=m->ssm_kh,vH=m->ssm_vh,vd=m->ssm_inner/vH,K=m->conv_k;u64 kdim=(u64)kH*kd,cdim=2*kdim+m->ssm_inner;
   if(L->qkvz.data){mat(m,&L->qkvz,n,m->cb);m_copy(m->zb,m->cb+cdim,(u64)m->ssm_inner*4);mat(m,&L->ssm_ba,n,m->bb);m_copy(m->alb,m->bb+vH,(u64)vH*4);}
   else{mat(m,&L->qkv,n,m->cb);mat(m,&L->gz,n,m->zb);mat(m,&L->ssm_be,n,m->bb);mat(m,&L->ssm_al,n,m->alb);}
   lin_step(m,L);
   mat(m,&L->ssm_out,m->ob,m->f3);for(u32 i=0;i<E;i++)x[i]+=m->f3[i];
  }else{
   mat(m,&L->q,n,m->qg);mat(m,&L->k,n,m->kb);mat(m,&L->v,n,m->vb);
   for(u32 h=0;h<m->heads;h++){m_copy(m->qb+(u64)h*d,m->qg+(u64)h*d*2,d*4);m_copy(m->gb+(u64)h*d,m->qg+(u64)h*d*2+d,d*4);float *v=m->qb+(u64)h*d;rms(v,&L->q_norm,m->eps,v,d);rope35(m,v,p3);}
   float *kc=L->kc+(u64)pos*m->heads_kv*d,*vc=L->vc+(u64)pos*m->heads_kv*d;
   for(u32 h=0;h<m->heads_kv;h++){float *v=m->kb+(u64)h*d;rms(v,&L->k_norm,m->eps,v,d);rope35(m,v,p3);m_copy(kc+(u64)h*d,v,d*4);m_copy(vc+(u64)h*d,m->vb+(u64)h*d,d*4);}
   struct Att a={m,L,pos,m->qb,m->ab};pal_parallel(att_job,&a);
   for(u64 i=0;i<(u64)m->heads*d;i++)m->ab[i]*=sigm(m->gb[i]);
   mat(m,&L->wo,m->ab,m->f3);for(u32 i=0;i<E;i++)x[i]+=m->f3[i];
  }
  rms(x,&L->ffn_norm,m->eps,n,E);mat(m,&L->gate,n,m->f1);silu(m->f1,m->ff);mat(m,&L->up,n,m->f2);for(u32 i=0;i<m->ff;i++)m->f1[i]*=m->f2[i];mat(m,&L->down,m->f1,m->f3);for(u32 i=0;i<E;i++)x[i]+=m->f3[i];
 }
 m->pos++;if(want_logits){rms(x,&m->out_norm,m->eps,n,E);mat(m,&m->out,n,m->logits);}return 1;
}
/* A piece of an image (its vector, already the model's width) at 3-D position p3. The caller then sets rpos past
 * the image's largest position. */
static int forward_emb(struct Model *m,const float *e,const u32 *p3,int want_logits){if(!m->q35)return 0;m_copy(m->x,e,(u64)m->embd*4);return forward35(m,p3,want_logits);}
/* Moves the conversation back to position p: 0 (empty), the saved snapshot, or (other models) any p. For qwen35 the
 * running states cannot go back to any other point: it returns 0 and the caller starts again from 0. */
static int model_set_pos(struct Model *m,u32 p){
 if(!m->q35){m->pos=p;return 1;}
 if(p&&!(m->has_snap&&p==m->snap_pos)){p=0;}
 u64 kdim=(u64)m->ssm_kh*m->ssm_k,cdim=2*kdim+m->ssm_inner,st=(u64)m->ssm_vh*m->ssm_k*(m->ssm_inner/m->ssm_vh),cv=(u64)(m->conv_k-1)*cdim;
 for(u32 l=0;l<m->layers;l++){struct Layer *L=&m->layer[l];if(!L->lin)continue;if(p){m_copy(L->ss,L->ss_snap,st*4);m_copy(L->cs,L->cs_snap,cv*4);}else{for(u64 i=0;i<st;i++)L->ss[i]=0;for(u64 i=0;i<cv;i++)L->cs[i]=0;}}
 m->pos=p;m->rpos=p?m->snap_rpos:0;return p!=0||1;
}
/* Remembers the running states at the current position (the end of the system prompt). */
static void model_snap(struct Model *m){
 if(!m->q35)return;u64 kdim=(u64)m->ssm_kh*m->ssm_k,cdim=2*kdim+m->ssm_inner,st=(u64)m->ssm_vh*m->ssm_k*(m->ssm_inner/m->ssm_vh),cv=(u64)(m->conv_k-1)*cdim;
 for(u32 l=0;l<m->layers;l++){struct Layer *L=&m->layer[l];if(!L->lin)continue;m_copy(L->ss_snap,L->ss,st*4);m_copy(L->cs_snap,L->cs,cv*4);}
 m->snap_pos=m->pos;m->snap_rpos=m->rpos;m->has_snap=1;
}
/* Feeds one token at the next position and leaves the next-token scores in m->logits. */
static int forward(struct Model *m,u32 tok,int want_logits){
 if(m->q35){if(m->pos>=m->n_ctx||tok>=m->v.count)return 0;row_floats(&m->embed,tok,m->x);u32 p3[3]={m->rpos,m->rpos,m->rpos};if(!forward35(m,p3,want_logits))return 0;m->rpos++;return 1;}
 if(m->pos>=m->n_ctx||tok>=m->v.count)return 0;u32 pos=m->pos,d=m->dim,E=m->embd;float *x=m->x,*n=m->n;row_floats(&m->embed,tok,x);
 for(u32 l=0;l<m->layers;l++){struct Layer *L=&m->layer[l];
  rms(x,&L->attn_norm,m->eps,n,E);mat(m,&L->q,n,m->qb);mat(m,&L->k,n,m->kb);mat(m,&L->v,n,m->vb);
  bias(m->qb,&L->bq,(u64)m->heads*d);bias(m->kb,&L->bk,(u64)m->heads_kv*d);bias(m->vb,&L->bv,(u64)m->heads_kv*d);
  for(u32 h=0;h<m->heads;h++){float *v=m->qb+(u64)h*d;if(L->q_norm.data)rms(v,&L->q_norm,m->eps,v,d);rope(m,v,pos);}
  float *kc=L->kc+(u64)pos*m->heads_kv*d,*vc=L->vc+(u64)pos*m->heads_kv*d;
  for(u32 h=0;h<m->heads_kv;h++){float *v=m->kb+(u64)h*d;if(L->k_norm.data)rms(v,&L->k_norm,m->eps,v,d);rope(m,v,pos);m_copy(kc+(u64)h*d,v,d*4);m_copy(vc+(u64)h*d,m->vb+(u64)h*d,d*4);}
  struct Att a={m,L,pos,m->qb,m->ab};pal_parallel(att_job,&a);
  mat(m,&L->wo,m->ab,m->f3);for(u32 i=0;i<E;i++)x[i]+=m->f3[i];
  rms(x,&L->ffn_norm,m->eps,n,E);mat(m,&L->gate,n,m->f1);silu(m->f1,m->ff);mat(m,&L->up,n,m->f2);for(u32 i=0;i<m->ff;i++)m->f1[i]*=m->f2[i];mat(m,&L->down,m->f1,m->f3);for(u32 i=0;i<E;i++)x[i]+=m->f3[i];
 }
 m->pos++;if(want_logits){rms(x,&m->out_norm,m->eps,n,E);mat(m,&m->out,n,m->logits);}return 1;
}
/* ---- Reading many tokens at once ----
 * One token at a time streams the whole model from RAM per token. Here every weight row is read
 * once per batch and applied to all its tokens while it sits in cache. Each output is computed by
 * the same functions in the same order as forward(), so the results are the same bit for bit. */
/* The same dot products as dot_q4/dot_q6 for up to TILE_TOKS vectors: each weight block is
 * unpacked once and used for all of them. Per vector the integer sums and the float steps are
 * exactly those of the one-vector functions, so every result is identical. */
static void dot_q4_n(const u8 *p,const struct Q8 *x0,u64 qs,u64 blocks,u32 nt,float *out){
 const __m256i low=_mm256_set1_epi8(15);float r[8]={0};
 for(u64 b=0;b<blocks;b++,p+=144){u16 hd,hm;m_copy(&hd,p,2);m_copy(&hm,p+2,2);float fd=f16(hd),fm=f16(hm);const u8 *sc=p+4,*q=p+16;
  __m256i LO[4],HI[4],A1[4],A2[4];u32 M1[4],M2[4];
  for(u32 j=0;j<4;j++){__m256i v=_mm256_loadu_si256((const void *)(q+32*j));LO[j]=_mm256_and_si256(v,low);HI[j]=_mm256_and_si256(_mm256_srli_epi16(v,4),low);u32 a1,m1,a2,m2;q4_scale(2*j,sc,&a1,&m1);q4_scale(2*j+1,sc,&a2,&m2);A1[j]=_mm256_set1_epi16((short)a1);A2[j]=_mm256_set1_epi16((short)a2);M1[j]=m1;M2[j]=m2;}
  for(u32 t=0;t<nt;t++){const struct Q8 *x=x0+(u64)t*qs+b;float dd=fd*x->d,dm=fm*x->d;const s8 *xq=x->q;s32 mins=0;__m256i acc=_mm256_setzero_si256();
   for(u32 j=0;j<4;j++,xq+=64){u32 is=2*j;
    acc=_mm256_add_epi32(acc,_mm256_madd_epi16(_mm256_maddubs_epi16(LO[j],_mm256_loadu_si256((const void *)xq)),A1[j]));
    acc=_mm256_add_epi32(acc,_mm256_madd_epi16(_mm256_maddubs_epi16(HI[j],_mm256_loadu_si256((const void *)(xq+32))),A2[j]));
    mins+=(s32)M1[j]*(x->bs[is*2]+x->bs[is*2+1])+(s32)M2[j]*(x->bs[is*2+2]+x->bs[is*2+3]);}
   r[t]+=dd*(float)hsum256(acc)-dm*(float)mins;}}
 for(u32 t=0;t<nt;t++)out[t]=r[t];
}
static void dot_q6_n(const u8 *p,const struct Q8 *x0,u64 qs,u64 blocks,u32 nt,float *out){
 const __m256i low=_mm256_set1_epi8(15),two=_mm256_set1_epi8(3);float r[8]={0};
 for(u64 b=0;b<blocks;b++,p+=210){const u8 *ql=p,*qh=p+128;const s8 *sc=(const s8 *)(p+192);u16 hd;m_copy(&hd,p+208,2);float fd=f16(hd);
  __m256i sc16=_mm256_cvtepi8_epi16(_mm_loadu_si128((const void *)sc)),Q[8],SC[8];
  for(u32 g=0;g<2;g++){const u8 *l=ql+64*g,*h=qh+32*g;const s8 *s=sc+8*g;__m256i A=_mm256_loadu_si256((const void *)l),B=_mm256_loadu_si256((const void *)(l+32)),H=_mm256_loadu_si256((const void *)h);
   Q[4*g]=_mm256_or_si256(_mm256_and_si256(A,low),_mm256_slli_epi16(_mm256_and_si256(H,two),4));
   Q[4*g+1]=_mm256_or_si256(_mm256_and_si256(B,low),_mm256_slli_epi16(_mm256_and_si256(_mm256_srli_epi16(H,2),two),4));
   Q[4*g+2]=_mm256_or_si256(_mm256_and_si256(_mm256_srli_epi16(A,4),low),_mm256_slli_epi16(_mm256_and_si256(_mm256_srli_epi16(H,4),two),4));
   Q[4*g+3]=_mm256_or_si256(_mm256_and_si256(_mm256_srli_epi16(B,4),low),_mm256_slli_epi16(_mm256_and_si256(_mm256_srli_epi16(H,6),two),4));
   for(u32 i=0;i<4;i++)SC[4*g+i]=_mm256_set_m128i(_mm_set1_epi16(s[i*2+1]),_mm_set1_epi16(s[i*2]));}
  for(u32 t=0;t<nt;t++){const struct Q8 *x=x0+(u64)t*qs+b;float dd=fd*x->d;const s8 *xq=x->q;__m256i acc=_mm256_setzero_si256();
   s32 offs=hsum256(_mm256_madd_epi16(_mm256_loadu_si256((const void *)x->bs),sc16));
   for(u32 k=0;k<8;k++)acc=_mm256_add_epi32(acc,_mm256_madd_epi16(_mm256_maddubs_epi16(Q[k],_mm256_loadu_si256((const void *)(xq+32*k))),SC[k]));
   r[t]+=dd*(float)(hsum256(acc)-32*offs);}}
 for(u32 t=0;t<nt;t++)out[t]=r[t];
}
struct MatB {const struct Tensor *t;const float *x;u64 xs;float *y;u64 ys;u32 nb,qs;struct Model *m;const struct Q8 *q8;};
#define TILE_ROWS 16u
#define TILE_TOKS 8u
static void matb_job(void *a,u32 w,u32 n){
 struct MatB *j=a;const struct Tensor *t=j->t;u64 per=(t->rows+n-1)/n,from=per*w,to=from+per;if(to>t->rows)to=t->rows;if(from>=to)return;
 u64 blocks=t->cols/256;float *tmp=j->m->row_tmp+(u64)w*(j->m->ff+j->m->embd+64);
 /* Tiles of rows by tiles of tokens: the rows stay in L2 while the token vectors pass over them. */
 for(u64 r0=from;r0<to;r0+=TILE_ROWS){u64 r1=r0+TILE_ROWS<to?r0+TILE_ROWS:to;
  for(u32 b0=0;b0<j->nb;b0+=TILE_TOKS){u32 b1=b0+TILE_TOKS<j->nb?b0+TILE_TOKS:j->nb;
   for(u64 r=r0;r<r1;r++){const u8 *p=t->data+r*t->row_bytes;
    if(j->q8&&t->type==T_Q80){for(u32 b=b0;b<b1;b++)j->y[b*j->ys+r]=dot_q80(p,j->q8+(u64)b*j->qs,blocks);}
    else if(j->q8){float o[TILE_TOKS];if(t->type==T_Q4K)dot_q4_n(p,j->q8+(u64)b0*j->qs,j->qs,blocks,b1-b0,o);else dot_q6_n(p,j->q8+(u64)b0*j->qs,j->qs,blocks,b1-b0,o);for(u32 b=b0;b<b1;b++)j->y[b*j->ys+r]=o[b-b0];}
    else if(t->type==T_F16){for(u32 b=b0;b<b1;b++)j->y[b*j->ys+r]=dot_f16(p,j->x+b*j->xs,t->cols);}
    else{row_floats(t,r,tmp);for(u32 b=b0;b<b1;b++)j->y[b*j->ys+r]=dot(tmp,j->x+b*j->xs,t->cols);}}}}
}
static void matb(struct Model *m,const struct Tensor *t,const float *x,u64 xs,float *y,u64 ys,u32 nb){
 struct MatB j={t,x,xs,y,ys,nb,m->q8_blocks,m,0};
 if(!m->no_q8&&(t->type==T_Q4K||t->type==T_Q6K||(t->type==T_Q80&&t->cols%256==0))&&t->cols/256<=m->q8_blocks){for(u32 b=0;b<nb;b++)q8_prepare(m->bq8+(u64)b*m->q8_blocks,x+b*xs,t->cols);j.q8=m->bq8;}
 pal_parallel(matb_job,&j);
}
/* Set by an order that must have the AI now: a batch stops between layers (2026-11-21: the background practice took 4 s to give way). */
static volatile u32 motor_abort;
/* nb inputs of a qwen35 model already in m->bx (token embeddings or pieces of an image), at 3-D positions P3: each
 * weight is read once for the whole batch; only the running layers' state goes token after token. */
static int forward35_batch(struct Model *m,u32 nb,const u32 *P3,int want_logits){
 if(!m->nb||nb>m->nb||m->pos+nb>m->n_ctx)return 0;
 u32 d=m->dim,E=m->embd,vH=m->ssm_vh;u64 H=(u64)m->heads*d,K=(u64)m->heads_kv*d,F=m->ff,kdim=(u64)m->ssm_kh*m->ssm_k,cdim=2*kdim+m->ssm_inner,CZ=cdim+m->ssm_inner,I=m->ssm_inner;float *X=m->bx,*N=m->bn;
 for(u32 l=0;l<m->layers;l++){struct Layer *L=&m->layer[l];if(motor_abort)return 0;
  for(u32 b=0;b<nb;b++)rms(X+(u64)b*E,&L->attn_norm,m->eps,N+(u64)b*E,E);
  if(L->lin){
   if(L->qkvz.data){matb(m,&L->qkvz,N,E,m->bcb,CZ,nb);matb(m,&L->ssm_ba,N,E,m->bbb,2*vH,nb);}
   else{matb(m,&L->qkv,N,E,m->bcb,CZ,nb);matb(m,&L->gz,N,E,m->bcb+cdim,CZ,nb);matb(m,&L->ssm_be,N,E,m->bbb,2*vH,nb);matb(m,&L->ssm_al,N,E,m->bbb+vH,2*vH,nb);}
   for(u32 b=0;b<nb;b++){m_copy(m->cb,m->bcb+b*CZ,cdim*4);m_copy(m->zb,m->bcb+b*CZ+cdim,I*4);m_copy(m->bb,m->bbb+(u64)b*2*vH,(u64)vH*4);m_copy(m->alb,m->bbb+(u64)b*2*vH+vH,(u64)vH*4);
    lin_step(m,L);m_copy(m->bob+b*I,m->ob,I*4);}
   matb(m,&L->ssm_out,m->bob,I,m->bf3,E,nb);
  }else{
   matb(m,&L->q,N,E,m->bqg,2*H,nb);matb(m,&L->k,N,E,m->bk,K,nb);matb(m,&L->v,N,E,m->bv,K,nb);
   for(u32 b=0;b<nb;b++){u32 pos=m->pos+b;const u32 *p3=P3+3*b;
    for(u32 h=0;h<m->heads;h++){float *v=m->bq+b*H+(u64)h*d;m_copy(v,m->bqg+b*2*H+(u64)h*d*2,d*4);m_copy(m->bgt+b*H+(u64)h*d,m->bqg+b*2*H+(u64)h*d*2+d,d*4);rms(v,&L->q_norm,m->eps,v,d);rope35(m,v,p3);}
    float *kc=L->kc+(u64)pos*K,*vc=L->vc+(u64)pos*K;
    for(u32 h=0;h<m->heads_kv;h++){float *v=m->bk+b*K+(u64)h*d;rms(v,&L->k_norm,m->eps,v,d);rope35(m,v,p3);m_copy(kc+(u64)h*d,v,d*4);m_copy(vc+(u64)h*d,m->bv+b*K+(u64)h*d,d*4);}}
   for(u32 b=0;b<nb;b++){struct Att a={m,L,m->pos+b,m->bq+b*H,m->ba+b*H};pal_parallel(att_job,&a);}
   for(u64 i=0;i<H*nb;i++)m->ba[i]*=sigm(m->bgt[i]);
   matb(m,&L->wo,m->ba,H,m->bf3,E,nb);
  }
  for(u32 b=0;b<nb;b++){float *x=X+(u64)b*E,*f=m->bf3+(u64)b*E;for(u32 i=0;i<E;i++)x[i]+=f[i];}
  for(u32 b=0;b<nb;b++)rms(X+(u64)b*E,&L->ffn_norm,m->eps,N+(u64)b*E,E);
  matb(m,&L->gate,N,E,m->bf1,F,nb);matb(m,&L->up,N,E,m->bf2,F,nb);
  for(u32 b=0;b<nb;b++){float *g=m->bf1+b*F,*u=m->bf2+b*F;silu(g,F);for(u64 i=0;i<F;i++)g[i]*=u[i];}
  matb(m,&L->down,m->bf1,F,m->bf3,E,nb);for(u32 b=0;b<nb;b++){float *x=X+(u64)b*E,*f=m->bf3+(u64)b*E;for(u32 i=0;i<E;i++)x[i]+=f[i];}
 }
 m->pos+=nb;
 if(want_logits){m_copy(m->x,X+(u64)(nb-1)*E,(u64)E*4);rms(m->x,&m->out_norm,m->eps,m->n,E);mat(m,&m->out,m->n,m->logits);}
 return 1;
}
static int forward_batch(struct Model *m,const u32 *tok,u32 nb,int want_logits){
 if(m->q35){
  if(!m->nb||nb<2||nb>m->nb){for(u32 i=0;i<nb;i++){if(motor_abort)return 0;if(!forward(m,tok[i],want_logits&&i+1==nb))return 0;}return 1;}
  u32 P3[3*NB];for(u32 b=0;b<nb;b++){if(tok[b]>=m->v.count)return 0;row_floats(&m->embed,tok[b],m->bx+(u64)b*m->embd);P3[3*b]=P3[3*b+1]=P3[3*b+2]=m->rpos+b;}
  if(!forward35_batch(m,nb,P3,want_logits))return 0;m->rpos+=nb;return 1;}
 if(!m->nb||nb<2||nb>m->nb){for(u32 i=0;i<nb;i++)if(!forward(m,tok[i],want_logits&&i+1==nb))return 0;return 1;}
 if(m->pos+nb>m->n_ctx)return 0;for(u32 b=0;b<nb;b++)if(tok[b]>=m->v.count)return 0;
 u32 d=m->dim,E=m->embd;u64 H=(u64)m->heads*d,K=(u64)m->heads_kv*d,F=m->ff;float *X=m->bx,*N=m->bn;
 for(u32 b=0;b<nb;b++)row_floats(&m->embed,tok[b],X+(u64)b*E);
 for(u32 l=0;l<m->layers;l++){struct Layer *L=&m->layer[l];if(motor_abort)return 0;
  for(u32 b=0;b<nb;b++)rms(X+(u64)b*E,&L->attn_norm,m->eps,N+(u64)b*E,E);
  matb(m,&L->q,N,E,m->bq,H,nb);matb(m,&L->k,N,E,m->bk,K,nb);matb(m,&L->v,N,E,m->bv,K,nb);
  for(u32 b=0;b<nb;b++){u32 pos=m->pos+b;
   bias(m->bq+b*H,&L->bq,H);bias(m->bk+b*K,&L->bk,K);bias(m->bv+b*K,&L->bv,K);
   for(u32 h=0;h<m->heads;h++){float *v=m->bq+b*H+(u64)h*d;if(L->q_norm.data)rms(v,&L->q_norm,m->eps,v,d);rope(m,v,pos);}
   float *kc=L->kc+(u64)pos*K,*vc=L->vc+(u64)pos*K;
   for(u32 h=0;h<m->heads_kv;h++){float *v=m->bk+b*K+(u64)h*d;if(L->k_norm.data)rms(v,&L->k_norm,m->eps,v,d);rope(m,v,pos);m_copy(kc+(u64)h*d,v,d*4);m_copy(vc+(u64)h*d,m->bv+b*K+(u64)h*d,d*4);}}
  /* Each token sees the cache up to its own position, so the batch stays causal. */
  for(u32 b=0;b<nb;b++){struct Att a={m,L,m->pos+b,m->bq+b*H,m->ba+b*H};pal_parallel(att_job,&a);}
  matb(m,&L->wo,m->ba,H,m->bf3,E,nb);for(u32 b=0;b<nb;b++){float *x=X+(u64)b*E,*f=m->bf3+(u64)b*E;for(u32 i=0;i<E;i++)x[i]+=f[i];}
  for(u32 b=0;b<nb;b++)rms(X+(u64)b*E,&L->ffn_norm,m->eps,N+(u64)b*E,E);
  matb(m,&L->gate,N,E,m->bf1,F,nb);matb(m,&L->up,N,E,m->bf2,F,nb);
  for(u32 b=0;b<nb;b++){float *g=m->bf1+b*F,*u=m->bf2+b*F;silu(g,F);for(u64 i=0;i<F;i++)g[i]*=u[i];}
  matb(m,&L->down,m->bf1,F,m->bf3,E,nb);for(u32 b=0;b<nb;b++){float *x=X+(u64)b*E,*f=m->bf3+(u64)b*E;for(u32 i=0;i<E;i++)x[i]+=f[i];}
 }
 m->pos+=nb;
 if(want_logits){rms(X+(u64)(nb-1)*E,&m->out_norm,m->eps,m->n,E);mat(m,&m->out,m->n,m->logits);}
 return 1;
}
/* ---- Tokenizer: GPT-2 BPE with the qwen pre-split rules ---- */
static u32 byte_cp(u8 b){if((b>=33&&b<=126)||(b>=161&&b<=172)||(b>=174))return b;u32 n=0;for(u32 i=0;i<256;i++){if((i>=33&&i<=126)||(i>=161&&i<=172)||(i>=174))continue;if(i==b)return 256+n;n++;}return 0;}
static s32 cp_byte(u32 c){if((c>=33&&c<=126)||(c>=161&&c<=172)||(c>=174&&c<=255))return (s32)c;u32 n=0;for(u32 i=0;i<256;i++){if((i>=33&&i<=126)||(i>=161&&i<=172)||(i>=174))continue;if(256+n==c)return (s32)i;n++;}return -1;}
static u32 u8_put(char *o,u32 c){if(c<0x80){o[0]=(char)c;return 1;}if(c<0x800){o[0]=(char)(0xC0|(c>>6));o[1]=(char)(0x80|(c&63));return 2;}o[0]=(char)(0xE0|(c>>12));o[1]=(char)(0x80|((c>>6)&63));o[2]=(char)(0x80|(c&63));return 3;}
static u32 u8_get(const char *s,u64 n,u32 *c){u8 b=(u8)s[0];if(b<0x80||n<2){*c=b;return 1;}if(b<0xE0){*c=((u32)(b&31)<<6)|((u8)s[1]&63);return 2;}if(b<0xF0&&n>=3){*c=((u32)(b&15)<<12)|((u32)((u8)s[1]&63)<<6)|((u8)s[2]&63);return 3;}if(n>=4){*c=((u32)(b&7)<<18)|((u32)((u8)s[1]&63)<<12)|((u32)((u8)s[2]&63)<<6)|((u8)s[3]&63);return 4;}*c=b;return 1;}
static u32 token_find(const struct Vocab *v,const char *s,u32 n){u32 h=fnv(s,n)%v->hash_size;while(v->hash[h]){u32 i=v->hash[h]-1;if(v->len[i]==n){u32 k=0;while(k<n&&v->str[i][k]==s[k])k++;if(k==n)return i;}h=(h+1)%v->hash_size;}return ~0u;}
static u32 merge_rank(const struct Vocab *v,const char *a,u32 al,const char *b,u32 bl){u32 h=(fnv(a,al)*31u+fnv(b,bl))%v->mhash_size;while(v->mhash[h]){u32 i=v->mhash[h]-1;if(v->mll[i]==al&&v->mrl[i]==bl){u32 k=0;while(k<al&&v->ml[i][k]==a[k])k++;if(k==al){k=0;while(k<bl&&v->mr[i][k]==b[k])k++;if(k==bl)return i;}}h=(h+1)%v->mhash_size;}return ~0u;}
/* Letters and digits by Unicode range: enough for Latin, Greek, Cyrillic and CJK text. */
static int is_letter(u32 c){if((c|32)>='a'&&(c|32)<='z')return 1;if(c<0xAA)return 0;if(c==0xAA||c==0xB5||c==0xBA)return 1;if(c<0xC0||c==0xD7||c==0xF7)return 0;if(c<0x2000)return 1;if(c>=0x2C00&&c<0xE000&&!(c>=0x3000&&c<0x3040))return 1;return c>=0xF900;}
static int is_digit(u32 c){return c>='0'&&c<='9';}
static int is_space(u32 c){return c==32||(c>=9&&c<=13)||c==0x85||c==0xA0||(c>=0x2000&&c<=0x200A)||c==0x3000;}
struct Word {u32 at,len;};
static u32 bpe_word(const struct Vocab *v,const char *w,u32 n,u32 *out,u32 cap){
 char buf[2048];struct Word part[512];u32 used=0,np=0;for(u32 i=0;i<n&&np<512&&used+3<sizeof(buf);i++){u32 c=byte_cp((u8)w[i]),l=u8_put(buf+used,c);part[np].at=used;part[np].len=l;np++;used+=l;}
 while(np>1){u32 best=~0u,bi=0;for(u32 i=0;i+1<np;i++){u32 r=merge_rank(v,buf+part[i].at,part[i].len,buf+part[i+1].at,part[i+1].len);if(r<best){best=r;bi=i;}}if(best==~0u)break;
  /* Parts are adjacent in buf, so merging is growing the left one. */
  part[bi].len+=part[bi+1].len;for(u32 i=bi+1;i+1<np;i++)part[i]=part[i+1];np--;}
 u32 c=0;for(u32 i=0;i<np&&c<cap;i++){u32 t=token_find(v,buf+part[i].at,part[i].len);if(t!=~0u)out[c++]=t;}return c;
}
static u32 tokenize_plain(const struct Vocab *v,const char *s,u64 n,u32 *out,u32 cap){
 u32 c=0;u64 i=0;
 while(i<n&&c<cap){u64 st=i;u32 ch,l=u8_get(s+i,n-i,&ch);
  if(ch=='\''&&i+1<n){u8 a=(u8)(s[i+1]|32),b=i+2<n?(u8)(s[i+2]|32):0;if(a=='s'||a=='t'||a=='m'||a=='d')i+=2;else if((a=='r'&&b=='e')||(a=='v'&&b=='e')||(a=='l'&&b=='l'))i+=3;if(i!=st){c+=bpe_word(v,s+st,(u32)(i-st),out+c,cap-c);continue;}}
  u64 j=i;u32 cj=ch,lj=l;if(!is_letter(cj)&&!is_digit(cj)&&cj!='\r'&&cj!='\n'&&j+lj<n){u32 nx;u8_get(s+j+lj,n-j-lj,&nx);if(is_letter(nx)){j+=lj;u8_get(s+j,n-j,&cj);lj=1;}}
  if(is_letter(cj)){u32 t;u64 k=j;while(k<n){u32 q=u8_get(s+k,n-k,&t);if(!is_letter(t))break;k+=q;}i=k;c+=bpe_word(v,s+st,(u32)(i-st),out+c,cap-c);continue;}
  if(is_digit(ch)){u32 g=0;while(i<n&&is_digit((u8)s[i])&&g<3){i++;g++;}c+=bpe_word(v,s+st,(u32)(i-st),out+c,cap-c);continue;}
  j=i;if(ch==' '&&j+1<n)j++;u32 t0;u32 q0=u8_get(s+j,n-j,&t0);(void)q0;
  if(!is_space(t0)&&!is_letter(t0)&&!is_digit(t0)){u64 k=j;u32 t;while(k<n){u32 q=u8_get(s+k,n-k,&t);if(is_space(t)||is_letter(t)||is_digit(t))break;k+=q;}while(k<n&&(s[k]=='\r'||s[k]=='\n'))k++;i=k;c+=bpe_word(v,s+st,(u32)(i-st),out+c,cap-c);continue;}
  /* Whitespace: up to the last line break, else all but what precedes a non-space. */
  u64 k=i,last_nl=0;u32 t;while(k<n){u32 q=u8_get(s+k,n-k,&t);if(!is_space(t))break;k+=q;if(t=='\r'||t=='\n')last_nl=k;}
  if(last_nl)i=last_nl;else if(k<n&&k-i>1)i=k-1;else i=k;if(i==st)i=st+l;c+=bpe_word(v,s+st,(u32)(i-st),out+c,cap-c);
 }
 return c;
}
/* Control tokens such as <|im_start|> are recognised in the text before splitting. */
static u32 tokenize(const struct Vocab *v,const char *s,u64 n,u32 *out,u32 cap){
 u32 c=0;u64 i=0,start=0;while(i<n){if(s[i]=='<'){for(u32 k=0;k<v->nspecial;k++){u32 t=v->special[k],l=v->len[t];if(i+l<=n){u32 q=0;while(q<l&&s[i+q]==v->str[t][q])q++;if(q==l){c+=tokenize_plain(v,s+start,i-start,out+c,cap-c);if(c<cap)out[c++]=t;i+=l;start=i;goto next;}}}}i++;next:;}
 c+=tokenize_plain(v,s+start,n-start,out+c,cap-c);return c;
}
/* Bytes of one token as UTF-8 text. Control tokens print nothing unless show is set. */
static u32 detoken(const struct Vocab *v,u32 t,char *o,u32 cap,int show){const char *s=v->str[t];u32 n=v->len[t],k=0;if(v->type[t]==3&&!show)return 0;if(v->type[t]==3||v->type[t]==4){for(u32 i=0;i<n&&k<cap;i++)o[k++]=s[i];return k;}for(u32 i=0;i<n&&k<cap;){u32 c,q=u8_get(s+i,n-i,&c);i+=q;s32 b=cp_byte(c);if(b>=0)o[k++]=(char)b;}return k;}
static u32 pick_greedy(const struct Model *m){u32 best=0;float v=m->logits[0];for(u32 i=1;i<m->v.count;i++)if(m->logits[i]>v){v=m->logits[i];best=i;}return best;}
#endif
