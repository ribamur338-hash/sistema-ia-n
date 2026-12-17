/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* SHA-256 / HMAC-SHA-256. Standard algorithm, fixed 128-bit pairing key.
 * Constant-time tag comparison; no randomness claim and no encryption claim.
 */
struct PcSha {u32 h[8],used;u64 bytes;u8 block[64];};
static u32 pc_rotr(u32 a,u32 b){return (a>>b)|(a<<(32-b));}
static void pc_sha_block(struct PcSha *s){
 static const u32 k[64]={0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
 u32 w[16];for(u32 i=0;i<16;i++)w[i]=((u32)s->block[i*4]<<24)|((u32)s->block[i*4+1]<<16)|((u32)s->block[i*4+2]<<8)|s->block[i*4+3];
 u32 a=s->h[0],b=s->h[1],c=s->h[2],d=s->h[3],e=s->h[4],f=s->h[5],g=s->h[6],h=s->h[7];
 for(u32 i=0;i<64;i++){u32 j=i&15;if(i>=16){u32 x=w[(i-15)&15],y=w[(i-2)&15];w[j]+=(pc_rotr(x,7)^pc_rotr(x,18)^(x>>3))+w[(i-7)&15]+(pc_rotr(y,17)^pc_rotr(y,19)^(y>>10));}
  u32 t=h+(pc_rotr(e,6)^pc_rotr(e,11)^pc_rotr(e,25))+((e&f)^(~e&g))+k[i]+w[j],z=(pc_rotr(a,2)^pc_rotr(a,13)^pc_rotr(a,22))+((a&b)^(a&c)^(b&c));h=g;g=f;f=e;e=d+t;d=c;c=b;b=a;a=t+z;}
 s->h[0]+=a;s->h[1]+=b;s->h[2]+=c;s->h[3]+=d;s->h[4]+=e;s->h[5]+=f;s->h[6]+=g;s->h[7]+=h;
}
static void pc_sha_init(struct PcSha *s){static const u32 h[8]={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};for(u32 i=0;i<8;i++)s->h[i]=h[i];s->bytes=0;s->used=0;}
static void pc_sha_add(struct PcSha *s,const void *data,u32 n){const u8 *p=data;s->bytes+=n;while(n--){s->block[s->used++]=*p++;if(s->used==64){pc_sha_block(s);s->used=0;}}}
static void pc_sha_end(struct PcSha *s,u8 *out){u64 bits=s->bytes*8;s->block[s->used++]=128;if(s->used>56){while(s->used<64)s->block[s->used++]=0;pc_sha_block(s);s->used=0;}while(s->used<56)s->block[s->used++]=0;for(u32 i=0;i<8;i++)s->block[56+i]=(u8)(bits>>(56-i*8));pc_sha_block(s);for(u32 i=0;i<32;i++)out[i]=(u8)(s->h[i/4]>>(24-(i&3)*8));}
static void pc_hmac_begin(struct PcSha *s,const u8 *key){u8 pad[64];for(u32 i=0;i<64;i++)pad[i]=(i<16?key[i]:0)^0x36;pc_sha_init(s);pc_sha_add(s,pad,64);}
static void pc_hmac_end(struct PcSha *s,const u8 *key,u8 *out){u8 inner[32],pad[64];pc_sha_end(s,inner);for(u32 i=0;i<64;i++)pad[i]=(i<16?key[i]:0)^0x5c;pc_sha_init(s);pc_sha_add(s,pad,64);pc_sha_add(s,inner,32);pc_sha_end(s,out);}
static u32 pc_equal(const u8 *a,const u8 *b,u32 n){u32 d=0;for(u32 i=0;i<n;i++)d|=a[i]^b[i];return !d;}
