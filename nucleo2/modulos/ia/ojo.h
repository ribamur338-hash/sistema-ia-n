/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The eye of Qwen3.5 (2026-12-21): the vision encoder of a GGUF "mmproj" file (clip, projector qwen3vl_merger).
 * An image becomes pieces of 16x16 pixels; a 12-to-27 layer transformer looks at all of them together, each 2x2
 * group becomes one vector of the language model's width, and those vectors go into the conversation in place of
 * the <|image_pad|> tokens (motor.h forward_emb), each at its (time, row, column) position.
 * Needs motor.h (tensors, GGUF reader, pal_alloc, pal_parallel). No libc. */
#ifndef IA_OJO_H
#define IA_OJO_H
#define OJO_R 8u   /* weight rows unpacked together (omat_job) */
struct OjoBlk {struct Tensor ln1w,ln1b,qkvw,qkvb,ow,ob,ln2w,ln2b,upw,upb,dnw,dnb;};
struct Ojo {u32 E,heads,ff,depth,patch,merge,proj,side,cap;float eps,mean[3],std[3];struct OjoBlk *b;
 struct Tensor p0,p1,pb,pos,plw,plb,m0w,m0b,m2w,m2b;
 /* Work buffers for up to cap pieces (cap/4 vectors out). */
 float *x,*h,*q,*a,*f,*rc,*rs,*tmp;u32 threads;};
static int ojo_tname(const char *n,u64 l,const char *s,u32 *blk){if(l<6||n[0]!='v'||n[1]!='.')return 0;return tensor_name(n+2,l-2,s,blk);}
/* Loads the eye from an mmproj file in memory; cap is the most 16x16 pieces an image may have. */
static int ojo_cargar(struct Ojo *o,const u8 *file,u64 size,u32 cap,u32 threads,const char **err){
 struct Rd r={file,file+size,0};*err="el ojo no es un archivo GGUF";if(size<24||rd_n(&r,4)!=0x46554747)return 0;if(rd_n(&r,4)<2)return 0;u64 nt=rd_n(&r,8),nk=rd_n(&r,8),align=32;int merger=0;
 o->eps=1e-6f;for(u32 c=0;c<3;c++){o->mean[c]=0.5f;o->std[c]=0.5f;}
 for(u64 i=0;i<nk&&!r.bad;i++){u64 kl;const char *k=rd_s(&r,&kl);u32 t=(u32)rd_n(&r,4);
  if(t==4||t==5){u32 v=(u32)rd_n(&r,4);if(m_eq(k,kl,"clip.vision.embedding_length"))o->E=v;else if(m_eq(k,kl,"clip.vision.feed_forward_length"))o->ff=v;else if(m_eq(k,kl,"clip.vision.block_count"))o->depth=v;else if(m_eq(k,kl,"clip.vision.attention.head_count"))o->heads=v;else if(m_eq(k,kl,"clip.vision.patch_size"))o->patch=v;else if(m_eq(k,kl,"clip.vision.spatial_merge_size"))o->merge=v;else if(m_eq(k,kl,"clip.vision.projection_dim"))o->proj=v;else if(m_eq(k,kl,"general.alignment"))align=v;continue;}
  if(t==6){union{u32 u;float f;}c;c.u=(u32)rd_n(&r,4);if(m_eq(k,kl,"clip.vision.attention.layer_norm_epsilon"))o->eps=c.f;continue;}
  if(t==8&&m_eq(k,kl,"clip.projector_type")){u64 n;const char *s=rd_s(&r,&n);merger=m_eq(s,n,"qwen3vl_merger");continue;}
  if(t==9&&(m_eq(k,kl,"clip.vision.image_mean")||m_eq(k,kl,"clip.vision.image_std"))){u32 e=(u32)rd_n(&r,4);u64 c=rd_n(&r,8);float *d=k[kl-1]=='n'?o->mean:o->std;for(u64 j=0;j<c&&!r.bad;j++){union{u32 u;float f;}v;v.u=(u32)rd_n(&r,ty_size(e));if(j<3&&e==6)d[j]=v.f;}continue;}
  rd_skip(&r,t);}
 if(r.bad){*err="metadatos del ojo danados";return 0;}
 if(!merger){*err="el ojo no es de Qwen3-VL/Qwen3.5";return 0;}
 if(!o->E||!o->ff||!o->depth||!o->heads||o->E%o->heads||o->E/o->heads>256||o->patch!=16||o->merge!=2||!o->proj){*err="faltan datos del ojo";return 0;}
 o->b=pal_alloc((u64)o->depth*sizeof(struct OjoBlk));if(!o->b){*err="sin memoria";return 0;}
 struct P {struct Tensor *t;u64 off;u64 sh[4];};struct P *pend=pal_alloc(nt*sizeof(struct P));if(!pend){*err="sin memoria";return 0;}u64 np=0;
 for(u64 i=0;i<nt&&!r.bad;i++){u64 l;const char *n=rd_s(&r,&l);u32 d=(u32)rd_n(&r,4);u64 sh[4]={1,1,1,1};for(u32 j=0;j<d&&j<4;j++)sh[j]=rd_n(&r,8);u32 ty=(u32)rd_n(&r,4);u64 off=rd_n(&r,8);struct Tensor *t=0;u32 b;
  if(m_eq(n,l,"v.patch_embd.weight"))t=&o->p0;else if(m_eq(n,l,"v.patch_embd.weight.1"))t=&o->p1;else if(m_eq(n,l,"v.patch_embd.bias"))t=&o->pb;else if(m_eq(n,l,"v.position_embd.weight"))t=&o->pos;
  else if(m_eq(n,l,"v.post_ln.weight"))t=&o->plw;else if(m_eq(n,l,"v.post_ln.bias"))t=&o->plb;else if(m_eq(n,l,"mm.0.weight"))t=&o->m0w;else if(m_eq(n,l,"mm.0.bias"))t=&o->m0b;else if(m_eq(n,l,"mm.2.weight"))t=&o->m2w;else if(m_eq(n,l,"mm.2.bias"))t=&o->m2b;
  else if(ojo_tname(n,l,"ln1.weight",&b)&&b<o->depth)t=&o->b[b].ln1w;else if(ojo_tname(n,l,"ln1.bias",&b)&&b<o->depth)t=&o->b[b].ln1b;else if(ojo_tname(n,l,"ln2.weight",&b)&&b<o->depth)t=&o->b[b].ln2w;else if(ojo_tname(n,l,"ln2.bias",&b)&&b<o->depth)t=&o->b[b].ln2b;
  else if(ojo_tname(n,l,"attn_qkv.weight",&b)&&b<o->depth)t=&o->b[b].qkvw;else if(ojo_tname(n,l,"attn_qkv.bias",&b)&&b<o->depth)t=&o->b[b].qkvb;else if(ojo_tname(n,l,"attn_out.weight",&b)&&b<o->depth)t=&o->b[b].ow;else if(ojo_tname(n,l,"attn_out.bias",&b)&&b<o->depth)t=&o->b[b].ob;
  else if(ojo_tname(n,l,"ffn_up.weight",&b)&&b<o->depth)t=&o->b[b].upw;else if(ojo_tname(n,l,"ffn_up.bias",&b)&&b<o->depth)t=&o->b[b].upb;else if(ojo_tname(n,l,"ffn_down.weight",&b)&&b<o->depth)t=&o->b[b].dnw;else if(ojo_tname(n,l,"ffn_down.bias",&b)&&b<o->depth)t=&o->b[b].dnb;
  if(!t)continue;
  /* patch_embd is 4-D (16,16,3,E): one row of 768 per output channel. */
  u64 cols=sh[0],rows=sh[1]*sh[2]*sh[3];if(t==&o->p0||t==&o->p1){cols=sh[0]*sh[1]*sh[2];rows=sh[3];}
  t->cols=cols;t->rows=rows;t->type=ty;t->row_bytes=row_size(ty,cols);if(!t->row_bytes){*err="formato del ojo no admitido";return 0;}pend[np].t=t;pend[np].off=off;np++;}
 if(r.bad){*err="tabla del ojo danada";return 0;}
 u64 base=(u64)(r.p-file);base=(base+align-1)/align*align;
 for(u64 i=0;i<np;i++){u64 at=base+pend[i].off,need=pend[i].t->rows*pend[i].t->row_bytes;if(at+need>size){*err="ojo incompleto";return 0;}pend[i].t->data=file+at;}
 u32 E=o->E;
 if(!o->p0.data||!o->p1.data||!o->pb.data||!o->pos.data||!o->plw.data||!o->plb.data||!o->m0w.data||!o->m0b.data||!o->m2w.data||!o->m2b.data||o->p0.cols!=3*256||o->p0.rows!=E||o->pos.cols!=E||o->m2w.rows!=o->proj){*err="faltan pesos del ojo";return 0;}
 for(u32 i=0;i<o->depth;i++){struct OjoBlk *B=&o->b[i];if(!B->ln1w.data||!B->ln1b.data||!B->qkvw.data||!B->qkvb.data||!B->ow.data||!B->ob.data||!B->ln2w.data||!B->ln2b.data||!B->upw.data||!B->upb.data||!B->dnw.data||!B->dnb.data){*err="capa del ojo incompleta";return 0;}}
 u32 side=0;while((side+1)*(side+1)<=o->pos.rows)side++;if(side*side!=o->pos.rows){*err="posiciones del ojo raras";return 0;}o->side=side;
 o->cap=cap/4*4;o->threads=threads;u64 c=o->cap;
 o->x=pal_alloc(c*E*4);o->h=pal_alloc(c*E*4);o->q=pal_alloc(c*E*3*4);o->a=pal_alloc(c*E*4);o->f=pal_alloc(c*(o->ff>4*E?o->ff:4*E)*4);o->rc=pal_alloc(c*(E/o->heads)*4);o->rs=pal_alloc(c*(E/o->heads)*4);
 o->tmp=pal_alloc(((u64)threads+1)*((u64)OJO_R*(o->ff>4*E?o->ff:4*E)+c+64)*4);
 if(!o->x||!o->h||!o->q||!o->a||!o->f||!o->rc||!o->rs||!o->tmp){*err="sin memoria para el ojo";return 0;}
 *err="";return 1;
}
/* y[t][r] = W[r] . x[t] (+ b[r]) for nt vectors: each weight row is unpacked once and used for all of them. */
struct OMat {const struct Tensor *w,*b;const float *x;u64 xs;float *y;u64 ys;u32 nt;float *tmp;u64 tstride;};
/* Eight weight rows at a time, unpacked once: each piece's vector is read once for all eight (2026-12-21: one row at a
 * time the 4B's eye took 10 s on a small picture, reading every vector again for each row). */
static void omat_job(void *a,u32 w,u32 n){
 struct OMat *j=a;const struct Tensor *W=j->w;u64 per=(W->rows+n-1)/n,from=per*w,to=from+per;if(to>W->rows)to=W->rows;float *row=j->tmp+(u64)w*j->tstride;
 const float *bb=j->b?(const float *)j->b->data:0;u64 C=W->cols;
 for(u64 r0=from;r0<to;r0+=OJO_R){u32 nr=to-r0<OJO_R?(u32)(to-r0):OJO_R;for(u32 i=0;i<nr;i++)row_floats(W,r0+i,row+(u64)i*C);
  if(nr<OJO_R||C%8){for(u32 i=0;i<nr;i++){float bv=bb?bb[r0+i]:0;for(u32 t=0;t<j->nt;t++)j->y[(u64)t*j->ys+r0+i]=dot(row+(u64)i*C,j->x+(u64)t*j->xs,C)+bv;}continue;}
  for(u32 t=0;t<j->nt;t++){const float *x=j->x+(u64)t*j->xs;__m256 s0=_mm256_setzero_ps(),s1=s0,s2=s0,s3=s0,s4=s0,s5=s0,s6=s0,s7=s0;
   for(u64 c=0;c<C;c+=8){__m256 v=_mm256_loadu_ps(x+c);const float *R=row+c;
    s0=_mm256_fmadd_ps(_mm256_loadu_ps(R),v,s0);s1=_mm256_fmadd_ps(_mm256_loadu_ps(R+C),v,s1);s2=_mm256_fmadd_ps(_mm256_loadu_ps(R+2*C),v,s2);s3=_mm256_fmadd_ps(_mm256_loadu_ps(R+3*C),v,s3);
    s4=_mm256_fmadd_ps(_mm256_loadu_ps(R+4*C),v,s4);s5=_mm256_fmadd_ps(_mm256_loadu_ps(R+5*C),v,s5);s6=_mm256_fmadd_ps(_mm256_loadu_ps(R+6*C),v,s6);s7=_mm256_fmadd_ps(_mm256_loadu_ps(R+7*C),v,s7);}
   /* The eight sums side by side, then their biases. */
   __m256 a01=_mm256_hadd_ps(s0,s1),a23=_mm256_hadd_ps(s2,s3),a45=_mm256_hadd_ps(s4,s5),a67=_mm256_hadd_ps(s6,s7),q0=_mm256_hadd_ps(a01,a23),q1=_mm256_hadd_ps(a45,a67);
   __m256 lo=_mm256_permute2f128_ps(q0,q1,0x20),hi=_mm256_permute2f128_ps(q0,q1,0x31),r=_mm256_add_ps(lo,hi);float o[8];_mm256_storeu_ps(o,r);
   float *y=j->y+(u64)t*j->ys+r0;for(u32 i=0;i<8;i++)y[i]=o[i]+(bb?bb[r0+i]:0);}}
}
static void omat(struct Ojo *o,const struct Tensor *w,const struct Tensor *b,const float *x,u64 xs,float *y,u64 ys,u32 nt){
 struct OMat j={w,b,x,xs,y,ys,nt,o->tmp,(u64)OJO_R*(o->ff>4*o->E?o->ff:4*o->E)+o->cap+64};pal_parallel(omat_job,&j);
}
static void o_ln(const float *x,float *y,const struct Tensor *w,const struct Tensor *b,u32 n,float eps){
 const float *W=(const float *)w->data,*B=(const float *)b->data;double s=0,s2=0;for(u32 i=0;i<n;i++)s+=x[i];float mu=(float)(s/n);for(u32 i=0;i<n;i++){float d=x[i]-mu;s2+=(double)d*d;}
 float k=1.0f/m_sqrt((float)(s2/n)+eps);for(u32 i=0;i<n;i++)y[i]=(x[i]-mu)*k*W[i]+B[i];
}
static float o_tanh(float z){if(z>15)return 1;if(z<-15)return -1;double e=m_exp(2.0*z);return (float)((e-1)/(e+1));}
static float gelu_tanh(float x){return 0.5f*x*(1+o_tanh(0.7978845608f*(x+0.044715f*x*x*x)));}
static float o_erf(float x){double s=x<0?-1:1,a=x<0?-x:x,t=1/(1+0.3275911*a),y=1-(((((1.061405429*t-1.453152027)*t)+1.421413741)*t-0.284496736)*t+0.254829592)*t*m_exp(-a*a);return (float)(s*y);}
static float gelu_erf(float x){return 0.5f*x*(1+o_erf(x*0.70710678f));}
/* Self-attention over all pieces (not causal), one head per job. */
struct OAtt {struct Ojo *o;u32 n;};
static void oatt_job(void *a,u32 w,u32 nw){
 struct OAtt *j=a;struct Ojo *o=j->o;u32 E=o->E,hd=E/o->heads,n=j->n;float scale=1.0f/m_sqrt((float)hd);float *sc=o->tmp+(u64)w*((u64)OJO_R*(o->ff>4*E?o->ff:4*E)+o->cap+64);
 for(u32 h=w;h<o->heads;h+=nw)for(u32 t=0;t<n;t++){const float *q=o->q+(u64)t*3*E+(u64)h*hd;float mx=-1e30f;
  for(u32 s=0;s<n;s++){float v=dot(q,o->q+(u64)s*3*E+E+(u64)h*hd,hd)*scale;sc[s]=v;if(v>mx)mx=v;}
  double sum=0;for(u32 s=0;s<n;s++){float e=(float)m_exp((double)(sc[s]-mx));sc[s]=e;sum+=e;}float inv=(float)(1.0/sum);
  float *out=o->a+(u64)t*E+(u64)h*hd;for(u32 i=0;i<hd;i++)out[i]=0;
  for(u32 s=0;s<n;s++){float p=sc[s]*inv;const float *v=o->q+(u64)s*3*E+2*E+(u64)h*hd;for(u32 i=0;i<hd;i++)out[i]+=p*v[i];}}
}
/* Looks at an image already cut into pieces. pix: gh*gw pieces in 2x2-group order (group row, group column, row in
 * the group, column in the group), each 3*2*16*16 values (colour, frame, row, column), normalised as the model wants.
 * out: gh*gw/4 vectors of o->proj values. Returns 0 when the image has too many pieces. */
static int ojo_ver(struct Ojo *o,const float *pix,u32 gh,u32 gw,float *out){
 u32 n=gh*gw,E=o->E,hd=E/o->heads,M=o->merge;if(!n||n>o->cap||gh%M||gw%M)return 0;
 /* Pieces: both frames are the same picture, each with its own weights. */
 {float *f0=o->f,*f1=o->f+(u64)n*768;for(u32 t=0;t<n;t++){const float *p=pix+(u64)t*1536;for(u32 c=0;c<3;c++)for(u32 i=0;i<256;i++){f0[(u64)t*768+c*256+i]=p[c*512+i];f1[(u64)t*768+c*256+i]=p[c*512+256+i];}}
  omat(o,&o->p0,&o->pb,f0,768,o->x,E,n);omat(o,&o->p1,0,f1,768,o->h,E,n);for(u64 i=0;i<(u64)n*E;i++)o->x[i]+=o->h[i];}
 /* Learned positions (a side x side table, bilinear with corners aligned) and the rotary angles of each piece. */
 u32 bw=gw/M,half=hd/2,quarter=hd/4;
 for(u32 t=0;t<n;t++){u32 ic=t%M,ir=(t/M)%M,bc=(t/(M*M))%bw,br=t/(M*M*bw),row=br*M+ir,col=bc*M+ic;
  float sr=gh>1?(float)row*(o->side-1)/(float)(gh-1):0,sc=gw>1?(float)col*(o->side-1)/(float)(gw-1):0;u32 r0=(u32)sr,c0=(u32)sc;float fr=sr-r0,fc=sc-c0;u32 r1=r0+1<o->side?r0+1:r0,c1=c0+1<o->side?c0+1:c0;
  const float *P=(const float *)o->pos.data;const float *a=P+((u64)r0*o->side+c0)*E,*b=P+((u64)r0*o->side+c1)*E,*c=P+((u64)r1*o->side+c0)*E,*d=P+((u64)r1*o->side+c1)*E;
  float wa=(1-fr)*(1-fc),wb=(1-fr)*fc,wc=fr*(1-fc),wd=fr*fc;float *x=o->x+(u64)t*E;for(u32 i=0;i<E;i++)x[i]+=wa*a[i]+wb*b[i]+wc*c[i]+wd*d[i];
  for(u32 i=0;i<half;i++){u32 k=i<quarter?i:i-quarter;double th=(i<quarter?row:col)*m_exp(m_log(10000.0)*(-2.0*k/(double)half));double cc,ss=m_sin_cos(th,&cc);o->rc[(u64)t*half+i]=(float)cc;o->rs[(u64)t*half+i]=(float)ss;}}
 for(u32 l=0;l<o->depth;l++){struct OjoBlk *B=&o->b[l];
  for(u32 t=0;t<n;t++)o_ln(o->x+(u64)t*E,o->h+(u64)t*E,&B->ln1w,&B->ln1b,E,o->eps);
  omat(o,&B->qkvw,&B->qkvb,o->h,E,o->q,3*E,n);
  for(u32 t=0;t<n;t++)for(u32 h=0;h<o->heads;h++)for(u32 qk=0;qk<2;qk++){float *v=o->q+(u64)t*3*E+(u64)qk*E+(u64)h*hd;const float *C=o->rc+(u64)t*half,*Sn=o->rs+(u64)t*half;for(u32 i=0;i<half;i++){float a=v[i],b=v[i+half];v[i]=a*C[i]-b*Sn[i];v[i+half]=b*C[i]+a*Sn[i];}}
  struct OAtt aj={o,n};pal_parallel(oatt_job,&aj);
  omat(o,&B->ow,&B->ob,o->a,E,o->h,E,n);for(u64 i=0;i<(u64)n*E;i++)o->x[i]+=o->h[i];
  for(u32 t=0;t<n;t++)o_ln(o->x+(u64)t*E,o->h+(u64)t*E,&B->ln2w,&B->ln2b,E,o->eps);
  omat(o,&B->upw,&B->upb,o->h,E,o->f,o->ff,n);for(u64 i=0;i<(u64)n*o->ff;i++)o->f[i]=gelu_tanh(o->f[i]);
  omat(o,&B->dnw,&B->dnb,o->f,o->ff,o->h,E,n);for(u64 i=0;i<(u64)n*E;i++)o->x[i]+=o->h[i];}
 /* Each 2x2 group (4 consecutive pieces) becomes one vector of the language model. */
 for(u32 t=0;t<n;t++)o_ln(o->x+(u64)t*E,o->h+(u64)t*E,&o->plw,&o->plb,E,o->eps);
 u32 g=n/4,E4=4*E;omat(o,&o->m0w,&o->m0b,o->h,E4,o->f,E4,g);for(u64 i=0;i<(u64)g*E4;i++)o->f[i]=gelu_erf(o->f[i]);
 omat(o,&o->m2w,&o->m2b,o->f,E4,out,o->proj,g);
 return 1;
}
#endif
