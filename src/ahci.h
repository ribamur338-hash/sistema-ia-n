/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* AHCI: PCI class 01:06:01, polled, one command slot, stateless per console command.
 * Writes are refused unless the drive serial starts with "QM" (QEMU), so this
 * phase cannot modify a real disk. No HBA reset. */
#define AHCI_VA 0x401e0000ull
static u32 ah_cfg(u32 bdf,u32 off){__asm__ volatile("outl %0,%1"::"a"(0x80000000u|(bdf<<8)|off),"d"((u16)0xcf8));u32 v;__asm__ volatile("inl %1,%0":"=a"(v):"d"((u16)0xcfc));return v;}
static void ah_cmd(u32 bdf,u16 v){__asm__ volatile("outl %0,%1"::"a"(0x80000000u|(bdf<<8)|4),"d"((u16)0xcf8));__asm__ volatile("outw %0,%1"::"a"(v),"d"((u16)0xcfc));}
static volatile u32 *ah_reg(u32 r){return (volatile u32 *)(AHCI_VA+r);}
static u32 ah_rd(u32 r){return *ah_reg(r);}
static void ah_wr(u32 r,u32 v){*ah_reg(r)=v;}
/* Waits until (reg & mask) == want; bounded. */
static int ah_wait(u32 r,u32 mask,u32 want){for(u32 i=0;i<2000000;i++){if((ah_rd(r)&mask)==want)return 1;__asm__ volatile("pause");}return 0;}
static void ah_hex(Output o,u64 v,u32 digits){while(digits--)o("0123456789abcdef"[(v>>(digits*4))&15]);}
static u32 ah_find(void){for(u32 d=0;d<32;d++)for(u32 f=0;f<8;f++){u32 b=d<<3|f;if((ah_cfg(b,8)>>8)==0x010601)return b+1;}return 0;}
static int ah_map(u64 abar){if(*(volatile u32 *)0xd00c!=1)return 0;volatile u64 *pt=(void *)*(volatile u64 *)0xd028;if((u64)pt<0x1000||(u64)pt>=0x200000||pt[480]||pt[481])return 0;for(u32 i=0;i<2;i++){pt[480+i]=(abar&~0xfffull)+i*4096+0x800000000000001bull;__asm__ volatile("invlpg (%0)"::"r"(AHCI_VA+i*4096):"memory");}return 1;}
static void ah_unmap(void){volatile u64 *pt=(void *)*(volatile u64 *)0xd028;for(u32 i=0;i<2;i++){pt[480+i]=0;__asm__ volatile("invlpg (%0)"::"r"(AHCI_VA+i*4096):"memory");}}
static int ah_start(u32 p,u64 mem){u32 b=0x100+p*0x80;u32 c=ah_rd(b+0x18);ah_wr(b+0x18,c&~1u);if(!ah_wait(b+0x18,1u<<15,0))return 0;ah_wr(b+0x18,ah_rd(b+0x18)&~16u);if(!ah_wait(b+0x18,1u<<14,0))return 0;
 ah_wr(b,(u32)mem);ah_wr(b+4,0);ah_wr(b+8,(u32)mem+0x400);ah_wr(b+12,0);ah_wr(b+0x14,0);ah_wr(b+0x30,~0u);ah_wr(b+0x10,~0u);ah_wr(b+0x18,ah_rd(b+0x18)|16u);if(!ah_wait(b+0x20,0x88,0))return 0;ah_wr(b+0x18,ah_rd(b+0x18)|1u);return 1;}
static void ah_stop(u32 p){u32 b=0x100+p*0x80;ah_wr(b+0x18,ah_rd(b+0x18)&~1u);ah_wait(b+0x18,1u<<15,0);ah_wr(b+0x18,ah_rd(b+0x18)&~16u);ah_wait(b+0x18,1u<<14,0);}
static int ah_io(u32 p,u64 mem,u64 data,u8 cmd,u64 lba,u32 count,u32 bytes,u32 write){
 u32 b=0x100+p*0x80;volatile u32 *h=(void *)mem;volatile u8 *f=(void *)(mem+0x500);volatile u32 *prd=(void *)(mem+0x580);zero((void *)mem,4096);
 h[0]=5|(write?1u<<6:0)|(bytes?1u<<16:0);h[2]=(u32)mem+0x500;
 f[0]=0x27;f[1]=0x80;f[2]=cmd;f[4]=(u8)lba;f[5]=(u8)(lba>>8);f[6]=(u8)(lba>>16);f[7]=0x40;f[8]=(u8)(lba>>24);f[9]=(u8)(lba>>32);f[10]=(u8)(lba>>40);f[12]=(u8)count;f[13]=(u8)(count>>8);
 if(bytes){prd[0]=(u32)data;prd[3]=bytes-1;}
 __asm__ volatile("mfence":::"memory");ah_wr(b+0x10,~0u);ah_wr(b+0x38,1);
 for(u32 i=0;i<4000000;i++){if(ah_rd(b+0x10)&(1u<<30))return 0;if(!(ah_rd(b+0x38)&1))return !(ah_rd(b+0x20)&1);__asm__ volatile("pause");}return 0;
}
static void ah_words(Output o,volatile u16 *d,u32 at,u32 n){for(u32 i=0;i<n;i++){u16 w=d[at+i];o(w>>8);o(w&255);}}
static u64 ah_command(Output o,const char *line){
 u32 op=0,want=0,value=0,lba32=0;const char *a=line+11;
 if(a[0]==' '&&a[1]=='r'&&a[2]=='e'&&a[3]=='a'&&a[4]=='d'&&a[5]==' ')op=1;else if(a[0]==' '&&a[1]=='w'&&a[2]=='r'&&a[3]=='i'&&a[4]=='t'&&a[5]=='e'&&a[6]==' ')op=2;else if(a[0]){text(o,"Uso: net pc ahci | net pc ahci read P LBA | net pc ahci write P LBA V\n");return 0;}
 if(op){a+=op==1?6:7;if(!number93(&a,&want)||*a++!=' '||!number93(&a,&lba32)||(op==2&&(*a++!=' '||!number93(&a,&value)))){text(o,"Argumentos no validos\n");return 0;}}
 u32 id=ah_find();if(!id){text(o,"AHCI: no hay controladora en bus 0 en modo AHCI\n");return 0;}id--;
 u32 bar=ah_cfg(id,0x24);u32 old=ah_cfg(id,4)&0xffff;u64 abar=bar&~0xfu;text(o,"AHCI PCI ");ah_hex(o,id>>3,2);o('.');ah_hex(o,id&7,1);text(o," ABAR=");ah_hex(o,abar,8);o('\n');
 if(!abar||(bar&1)||!ah_map(abar)){text(o,"AHCI: no se puede mapear ABAR\n");return 0;}
 u64 m=allocate(),d=allocate();if(!m||!d){text(o,"AHCI: sin memoria\n");goto out;}
 ah_cmd(id,(u16)(old|6));if(ah_rd(0x24)&1){ah_wr(0x28,ah_rd(0x28)|2);ah_wait(0x28,1,0);}ah_wr(4,ah_rd(4)|(1u<<31));
 u32 pi=ah_rd(0xc);text(o,"CAP=");ah_hex(o,ah_rd(0),8);text(o," PI=");ah_hex(o,pi,8);o('\n');
 for(u32 p=0;p<32;p++){if(!(pi&(1u<<p))||(op&&p!=want))continue;u32 b=0x100+p*0x80,st=ah_rd(b+0x28);text(o,"Puerto ");number(o,p);
  if((st&15)!=3||((st>>8)&15)!=1){text(o,": sin disco\n");continue;}if(ah_rd(b+0x24)!=0x101){text(o,": no es ATA\n");continue;}
  if(!ah_start(p,m)){text(o,": no arranca\n");continue;}
  volatile u16 *w=(void *)d;zero((void *)d,4096);
  if(!ah_io(p,m,d,0xec,0,0,512,0)){text(o,": IDENTIFY fallo TFD=");ah_hex(o,ah_rd(b+0x20),8);o('\n');ah_stop(p);continue;}
  u64 sectors=(u64)w[100]|(u64)w[101]<<16|(u64)w[102]<<32|(u64)w[103]<<48;text(o,": ");ah_words(o,w,27,20);text(o,"\n serie=");ah_words(o,w,10,10);text(o," sectores=");number(o,sectors);o('\n');
  u32 qemu=(w[10]>>8)=='Q'&&(w[10]&255)=='M';
  if(op==2&&!qemu)text(o,"Escritura bloqueada: solo se permite en discos QEMU\n");
  else if(op&&lba32>=sectors)text(o,"LBA fuera del disco\n");
  else if(op){if(op==2){volatile u8 *x=(void *)d;for(u32 i=0;i<512;i++)x[i]=(u8)value;if(!ah_io(p,m,d,0x35,lba32,1,512,1)||!ah_io(p,m,d,0xea,0,0,0,0)){text(o,"Escritura fallo\n");ah_stop(p);continue;}text(o,"Escrito\n");zero((void *)d,4096);}
   if(!ah_io(p,m,d,0x25,lba32,1,512,0)){text(o,"Lectura fallo\n");ah_stop(p);continue;}volatile u8 *x=(void *)d;text(o,"LBA ");number(o,lba32);o(':');for(u32 i=0;i<16;i++){o(' ');ah_hex(o,x[i],2);}o(' ');ah_hex(o,x[510],2);ah_hex(o,x[511],2);o('\n');}
  ah_stop(p);
 }
 ah_cmd(id,(u16)old);
out:ah_unmap();if(m)((int(*)(u64))*(volatile u64 *)0x6160)(m);if(d)((int(*)(u64))*(volatile u64 *)0x6160)(d);return 1;
}
