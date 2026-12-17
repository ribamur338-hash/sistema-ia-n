/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Bounded streaming download sink, dedicated primary IDE slave.
   One published file, two data banks; publication occurs after TLS close. */
#include "http47_internal.h"
#define D (&http47()->download)
#define BUFFER (http47()->body)
#define VERIFY (http47()->body+512)
#define META (http47()->body+1024)
#define IDENT (http47()->body+1536)
static u8 in57(u16 p){u8 v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static void out57(u16 p,u8 v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static void delay57(void){for(u32 i=0;i<4;i++)in57(0x3f6);}
#include "download61_wait.h"
#include "download62_internal.h"
static u32 get57(const volatile u8 *p){return (u32)p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24;}
static void put57(volatile u8 *p,u32 v){for(u32 i=0;i<4;i++)p[i]=(u8)(v>>(i*8));}
static u32 crc_byte(u32 c,u8 b){c^=b;for(u32 i=0;i<8;i++)c=(c>>1)^(0xedb88320u&-(c&1));return c;}
static u32 checksum(const volatile u8 *p,u32 n){u32 c=~0u;for(u32 i=0;i<n;i++)c=crc_byte(c,p[i]);return ~c;}
static int controller57(void){u32 n=*(volatile u32 *)0x5900c;if(n>128)return 0;for(u32 i=0;i<n;i++){const volatile u8 *p=(void *)(u64)(0x59040+i*16);if(p[10]==1&&p[11]==1&&!(p[9]&1)&&(p[12]&1))return 1;}return 0;}
static int address57(u32 lba){
 if(lba>=D->sectors||lba>=0x10000000u)return 0;
 out57(0x3f6,2);out57(0x1f6,0xf0|(lba>>24));delay57();if(!wait57(0))return 0;
 out57(0x1f2,1);out57(0x1f3,lba);out57(0x1f4,lba>>8);out57(0x1f5,lba>>16);return 1;
}
static int read57(u32 lba,volatile u8 *p){
 if(!address57(lba))return 0;out57(0x1f7,0x20);delay57();if(!wait57(1))return 0;
 for(u32 i=0;i<256;i++){u16 v;__asm__ volatile("inw %1,%0":"=a"(v):"Nd"((u16)0x1f0));p[2*i]=v;p[2*i+1]=v>>8;}delay57();return wait57(0);
}
static int write57(u32 lba,const volatile u8 *p){
 W->phase=1;W->reason=0;if(!lba||!address57(lba))return 0;W->phase=2;out57(0x1f7,0x30);delay57();if(!wait57(1))return 0;W->phase=3;
 for(u32 i=0;i<256;i++){u16 v=p[2*i]|(u16)p[2*i+1]<<8;__asm__ volatile("outw %0,%1"::"a"(v),"Nd"((u16)0x1f0));}
 delay57();W->phase=4;if(!wait57(0))return 0;W->phase=5;out57(0x1f7,0xe7);delay57();
 if(!wait57(0))return 0;W->phase=6;if(!read57(lba,VERIFY))return 0;W->phase=7;if(!equal44(p,VERIFY,512)){W->reason=4;return 0;}D->writes++;W->phase=8;return 1;
}
static int identify57(void){
 if(!controller57())return 0;out57(0x3f6,2);out57(0x1f6,0xb0);delay57();
 u32 i;for(i=0;i<100000;i++){u8 s=in57(0x3f6);if(!s||s==255)return 0;if(!(s&128))break;}if(i==100000)return 0;
 for(u16 p=0x1f2;p<=0x1f5;p++)out57(p,0);out57(0x1f7,0xec);delay57();if(!wait57(1)||in57(0x1f4)||in57(0x1f5))return 0;
 for(i=0;i<256;i++){u16 v;__asm__ volatile("inw %1,%0":"=a"(v):"Nd"((u16)0x1f0));IDENT[2*i]=v;IDENT[2*i+1]=v>>8;}delay57();if(!wait57(0))return 0;
 if((IDENT[1]&128)||!(IDENT[99]&2))return 0;
 const char *s="SYSAI062DOWNLOAD    ";for(i=0;i<20;i++)if(IDENT[20+(i^1)]!=(u8)s[i])return 0;
 u32 sectors=get57(IDENT+120);if(sectors<18||sectors>0x800000u||(sectors&1))return 0;
 u32 geometry=(u32)IDENT[212]|(u32)IDENT[213]<<8;
 if((geometry&0xc000)==0x4000&&(geometry&0x1000)&&get57(IDENT+234)!=256)return 0;
 D->sectors=sectors;D->bank_sectors=(sectors-3)/2;
 if(!read57(0,IDENT)||!equal44(IDENT,(const u8 *)"SYSAIDL62STORE02",16)||get57(IDENT+16)!=2||get57(IDENT+20)!=sectors||get57(IDENT+24)!=D->bank_sectors||get57(IDENT+508)!=checksum(IDENT,508))return 0;
 return 1;
}
static int record62(const volatile u8 *p,u32 bank){
 if(!equal44(p,(const u8 *)"SYSAIDL62FILE002",16)||get57(p+16)!=2||get57(p+20)!=bank||get57(p+508)!=checksum(p,508)||get57(p+32)>D->bank_sectors*512u||get57(p+36))return 0;
 u64 generation=(u64)get57(p+24)|(u64)get57(p+28)<<32;
 if(!generation||generation==~0ull)return 0;
 for(u32 i=44;i<48;i++)if(p[i])return 0;
 for(u32 i=61;i<64;i++)if(p[i])return 0;
 for(u32 i=256;i<508;i++)if(p[i])return 0;
 char name[13];u32 n=0;for(;n<13&&p[48+n];n++)name[n]=p[48+n];
 if(n==13)return 0;name[n]=0;if(!download57_name(name))return 0;
 for(u32 i=n;i<13;i++)if(p[48+i])return 0;
 if(!equal44(p+64,(const u8 *)"https://",8))return 0;
 n=8;while(n<192&&p[64+n]){if(p[64+n]<=32||p[64+n]>=127)return 0;n++;}
 if(n==8||n==192)return 0;for(u32 i=n;i<192;i++)if(p[64+i])return 0;
 return 1;
}
static int recover63(void){
 clear44(R63,sizeof(*R63));R63->selected=~0u;A62->uncertain=1;
 D->published=0;D->generation=0;D->bank=1;D->mode=1;D->active=0;
 if(!identify57()){R63->state=5;R63->reason=1;return 0;}
 for(u32 bank=0;bank<2;bank++){
  volatile u8 *m=bank?IDENT:META;
  if(!read57(1+bank,m)){R63->kind[bank]=4;R63->reason=2;continue;}
  u32 any=0;for(u32 i=0;i<512;i++)any|=m[i];if(!any)continue;
  if(!record62(m,bank)){R63->kind[bank]=1;continue;}
  R63->generation[bank]=(u64)get57(m+24)|(u64)get57(m+28)<<32;
  u32 left=get57(m+32),crc=~0u,index=0;int ok=1;
  while(left){
   if(!read57(3+bank*D->bank_sectors+index,VERIFY)){R63->kind[bank]=4;R63->reason=3;ok=0;break;}
   u32 n=left>512?512:left;for(u32 i=0;i<n;i++)crc=crc_byte(crc,VERIFY[i]);
   left-=n;index++;R63->checked_sectors++;
  }
  if(ok){R63->kind[bank]=(~crc==get57(m+40))?3:2;if(R63->kind[bank]==3)R63->valid_mask|=1u<<bank;}
 }
 for(u32 bank=0;bank<2;bank++)if(R63->kind[bank]&&R63->kind[bank]!=3)R63->issue_mask|=1u<<bank;
 if(R63->kind[0]==4||R63->kind[1]==4){R63->state=5;return 0;}
 if(!R63->valid_mask){if(!R63->kind[0]&&!R63->kind[1]){R63->state=1;A62->uncertain=0;return 1;}R63->state=6;return 0;}
 if(R63->valid_mask==3&&R63->generation[0]==R63->generation[1]){R63->state=4;return 0;}
 u32 bank=R63->valid_mask==1?0:R63->valid_mask==2?1:(R63->generation[1]>R63->generation[0]);
 R63->selected=bank;R63->state=R63->issue_mask?3:2;
 if(bank)copy44(META,IDENT,512);
 D->generation=R63->generation[bank];D->bank=bank;D->published=1;A62->uncertain=0;return 1;
}
static int metadata57(void){return recover63();}
int download57_name(const char *p){
 u32 base=0,ext=0,dot=0;
 for(u32 i=0;p[i];i++){char x=p[i];if(i>=12)return 0;if(x=='.'){if(dot||!base)return 0;dot=1;continue;}
  if(!((x>='A'&&x<='Z')||(x>='a'&&x<='z')||(x>='0'&&x<='9')||x=='_'||x=='-'))return 0;
  if(dot){if(++ext>3)return 0;}else if(++base>8)return 0;
 }return base&&(!dot||ext);
}
int download57_open(const char *name){
 if(A62->uncertain&&R63->state!=7){D->error=4;return 0;}
 clear44(D,sizeof(*D));http47()->n.flags|=H47_STREAMED;D->mode=D->active=1;D->crc=~0u;
 if(!metadata57()){D->error=1;return 0;}
 clear44(A62,sizeof(*A62));
 if(D->generation>=~0ull-1){D->error=5;return 0;}
 D->active=1;
 A62->prior_bank=D->bank;A62->prior_generation=D->generation;
 D->bank^=1;A62->slot=1+D->bank;
 /* Invalidate only the inactive slot before using its bank as a temporary. */
 clear44(META,512);if(!write57(A62->slot,META)){D->error=2;return 0;}
 D->published=0;for(u32 i=0;name[i];i++)D->name[i]=name[i];return 1;
}
u32 download57_limit(void){return D->mode?D->bank_sectors*512u:SYSAI_HTTP47_BODY;}
static int flush57(void){
 if(!D->used)return 1;u32 index=(http47()->n.body_length-1)/512;
 for(u32 i=D->used;i<512;i++)BUFFER[i]=0;
 if(index>=D->bank_sectors||!write57(3+D->bank*D->bank_sectors+index,BUFFER)){D->error=2;return 0;}
 D->used=0;return 1;
}
int download57_byte(u8 ch){
 if(D->error||http47()->n.body_length>=download57_limit())return 0;
 BUFFER[D->used++]=ch;D->crc=crc_byte(D->crc,ch);http47()->n.body_length++;
 if(D->used>D->highwater)D->highwater=D->used;
 return D->used!=512||flush57();
}
int download57_commit(void){
 if(!D->active)return 1;
 if(D->error||!http47()->secure||!(http47()->n.flags&H47_AUTHENTICATED)||!http47()->framed||!flush57())return 0;
 clear44(META,512);copy44(META,(const u8 *)"SYSAIDL62FILE002",16);put57(META+16,2);put57(META+20,D->bank);
 u64 generation=D->generation+1;put57(META+24,(u32)generation);put57(META+28,generation>>32);put57(META+32,http47()->n.body_length);put57(META+40,~D->crc);
 copy44(META+48,(const u8 *)D->name,13);copy44(META+64,http47()->n.url,192);put57(META+508,checksum(META,508));
 if(!write57(A62->slot,META)){D->error=3;A62->uncertain=1;return -1;}
 D->generation=generation;D->published=1;D->active=0;return 1;
}
void download57_abort(void){D->active=0;D->used=0;}
static void text57(Output o,const char *p){while(*p)o(*p++);}
static void num57(Output o,u64 v){char b[24];u32 n=0;do{b[n++]='0'+v%10;v/=10;}while(v);while(n)o(b[--n]);}
static void report63(Output);
void download57_show(Output o){
 if(http47()->n.state>=H47_DNS&&http47()->n.state<=H47_CLOSING){text57(o,"DOWNLOAD active bytes=");num57(o,http47()->n.body_length);text57(o," buffered=");num57(o,D->used);o('\n');return;}
 if(!D->mode&&http47()->n.state!=H47_IDLE){text57(o,"DOWNLOAD metadata unavailable during buffered GET result\n");return;}
 D->mode=1;if(!metadata57()){report63(o);return;}
 if(!D->published){text57(o,"DOWNLOAD empty\n");return;}
 text57(o,"DOWNLOAD v2 file=");for(u32 i=0;i<13&&META[48+i];i++)o(META[48+i]);text57(o," bytes=");num57(o,get57(META+32));text57(o," generation=");num57(o,D->generation);o('\n');
}

void download63_recover(Output o){
 if((http47()->n.state>=H47_DNS&&http47()->n.state<=H47_CLOSING)||http47()->tls_owned||D->active){text57(o,"DOWNLOAD recovery busy\n");return;}
 if(!D->mode&&http47()->n.state!=H47_IDLE){text57(o,"DOWNLOAD recovery: use http unload before discarding buffered result\n");return;}
 (void)recover63();report63(o);
}
static void report63(Output o){
 text57(o,"DOWNLOAD recovery state=");num57(o,R63->state);text57(o," selected=");num57(o,R63->selected);text57(o," valid=");num57(o,R63->valid_mask);
 text57(o," banks=");num57(o,R63->kind[0]);o('/');num57(o,R63->kind[1]);text57(o," generation=");num57(o,R63->generation[0]);o('/');num57(o,R63->generation[1]);text57(o," sectors=");num57(o,R63->checked_sectors);
 if(R63->state==4)text57(o," ambiguous");
 text57(o,A62->uncertain?" BLOCKED; banks preserved; no writes\n":" recovered in RAM; no writes\n");
}

void download64_identify(Output o){
 clear44(R63,sizeof(*R63));R63->selected=~0u;A62->uncertain=1;
 D->mode=1;D->active=0;D->published=0;D->generation=0;D->bank=1;
 if(!identify57()){R63->state=5;R63->reason=1;text57(o,"DOWNLOAD identification failed; writes blocked\n");return;}
 R63->state=7;text57(o,"DOWNLOAD identified; full validation deferred until access\n");
}
