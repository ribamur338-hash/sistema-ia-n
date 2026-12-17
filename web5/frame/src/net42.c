/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Native PCI/PCIe network inventory. The only OUT target is selector CF8.
 * No configuration data writes, BAR probing, MMIO, queues, DMA, RX or TX.
 */
typedef unsigned char u8;typedef unsigned short u16;typedef unsigned int u32;typedef unsigned long long u64;
typedef void (*Output)(unsigned);
#define CAPACITY 16u
#define NET_MAGIC 0x54454e4941535953ull /* SYSAINET */
#define PM 1u
#define MSI 2u
#define MSIX 4u
#define PCIE 8u
#define VENDOR 16u
#define PCIX 32u
struct Cap {u8 id,offset;};
struct Device {
 u32 bdf;u16 vendor,device;u8 revision,progif,subclass,class_code;
 u8 header,irq_line,irq_pin,flags;u16 subvendor,subdevice,command,status;
 u32 bar[6],caps_mask,caps_state,caps_count,reads;
 u8 pm_offset,msi_offset,msix_offset,pcie_offset;
 u16 pm_caps,pm_csr,msi_control,msix_control,pcie_flags,device_control;
 u32 device_caps,link_caps;u16 link_control,link_status;
 u32 msix_table,msix_pba,vendor_caps,virtio_cfg_types,error_offset;
 struct Cap caps[32];
};
struct Net {
 u64 magic;u16 version,header_size;u32 status,count,total,dropped,capacity,record_size,cap_limit;
 u64 generation,reads,refresh_api,info_api;u32 saved_cf8,restored_cf8,cap_errors,flags;
 u64 records_address;u8 reserved96[32];struct Device dev[CAPACITY];
};
_Static_assert(sizeof(struct Device)==176,"network record");
_Static_assert(__builtin_offsetof(struct Net,dev)==128,"network header");
_Static_assert(sizeof(struct Net)==2944,"network snapshot fits reserved tail");
struct Config {u32 bdf,reads;
#ifdef NET42_TEST
 const u32 *fixture;
#endif
};
static struct Net *info(void){return (struct Net *)0x8f400;}
static void zero(volatile void *p,u32 size){volatile u8 *b=p;while(size--)*b++=0;}
static inline u32 selector(void){u32 v;__asm__ volatile("inl %1,%0":"=a"(v):"d"((u16)0xcf8));return v;}
static inline void select(u32 v){__asm__ volatile("outl %0,%1"::"a"(v),"d"((u16)0xcf8):"memory");}
static u32 cfg(struct Config *c,u32 off){
 c->reads++;
#ifdef NET42_TEST
 if(c->fixture)return c->fixture[off>>2];
#endif
 select(0x80000000u|(c->bdf<<8)|off);u32 v;
 __asm__ volatile("inl %1,%0":"=a"(v):"d"((u16)0xcfc));return v;
}
static u16 word(struct Config *c,u32 off){return (u16)(cfg(c,off&~3u)>>((off&2)*8));}
static int fits(u32 off,u32 bytes){return off>=0x40&&off<=256&&bytes<=256-off;}
static void malformed(struct Device *d,u32 ptr){d->caps_state=2;d->error_offset=ptr;}
static void capabilities(struct Config *c,struct Device *d){
 if((d->header&127)!=0){d->caps_state=4;return;}
 if(!(d->status&16)){d->caps_state=0;return;}
 u32 ptr=cfg(c,0x34)&255;u64 seen=0;d->caps_state=1;
 if(!ptr){malformed(d,0x34);return;}
 while(ptr){
  if((ptr&3)||!fits(ptr,4)||(seen&(1ull<<(ptr>>2)))){malformed(d,ptr);return;}
  if(d->caps_count>=48){d->caps_state=3;d->error_offset=ptr;return;}
  seen|=1ull<<(ptr>>2);u32 h=cfg(c,ptr),id=h&255,next=(h>>8)&255;
  if(h==~0u){malformed(d,ptr);return;}
  if(d->caps_count<32){d->caps[d->caps_count].id=(u8)id;d->caps[d->caps_count].offset=(u8)ptr;}
  else d->flags|=2;d->caps_count++;
  if(id==1){
   if(!fits(ptr,8)||d->pm_offset){malformed(d,ptr);return;}
   d->pm_offset=(u8)ptr;d->pm_caps=(u16)(h>>16);d->pm_csr=word(c,ptr+4);d->caps_mask|=PM;
  }else if(id==5){
   u32 ctl=h>>16,bytes=(ctl&128)?14:10;
   if(ctl&256)bytes=(ctl&128)?24:20;
   if(!fits(ptr,bytes)||d->msi_offset||((ctl>>1)&7)>5){malformed(d,ptr);return;}
   d->msi_offset=(u8)ptr;d->msi_control=(u16)ctl;d->caps_mask|=MSI;
  }else if(id==17){
   if(!fits(ptr,12)||d->msix_offset){malformed(d,ptr);return;}
   d->msix_offset=(u8)ptr;d->msix_control=(u16)(h>>16);d->msix_table=cfg(c,ptr+4);d->msix_pba=cfg(c,ptr+8);d->caps_mask|=MSIX;
  }else if(id==16){
   u32 ctl=h>>16,type=(ctl>>4)&15,link=(type==0||type==1||type==4||type==5||type==6||type==7||type==8);
   if(!fits(ptr,link?20:12)||!(ctl&15)||d->pcie_offset){malformed(d,ptr);return;}
   d->pcie_offset=(u8)ptr;d->pcie_flags=(u16)ctl;d->device_caps=cfg(c,ptr+4);d->device_control=word(c,ptr+8);
   if(link){d->link_caps=cfg(c,ptr+12);u32 ls=cfg(c,ptr+16);d->link_control=(u16)ls;d->link_status=(u16)(ls>>16);d->flags|=1;}
   d->caps_mask|=PCIE;
  }else if(id==9){
   u32 length=(h>>16)&255;
   if(length<3||!fits(ptr,length)){malformed(d,ptr);return;}
   d->vendor_caps++;d->caps_mask|=VENDOR;
   if(d->vendor==0x1af4&&length>=16){u32 type=h>>24;if(type>=1&&type<=5&&length>=(type==2||type==5?20u:16u))d->virtio_cfg_types|=1u<<type;}
  }else if(id==7)d->caps_mask|=PCIX;
  ptr=next;
 }
}
static const char *manufacturer(u16 vendor){
 if(vendor==0x8086)return "Intel";if(vendor==0x10ec)return "Realtek";if(vendor==0x1af4)return "Red Hat/VirtIO";
 if(vendor==0x1022)return "AMD";if(vendor==0x14e4)return "Broadcom";if(vendor==0x15b3)return "Mellanox/NVIDIA";
 return "fabricante no catalogado";
}
static const char *model(u16 vendor,u16 device){
 if(vendor==0x8086&&device==0x100e)return "82540EM/e1000";
 if(vendor==0x8086&&device==0x10d3)return "82574L/e1000e";
 if(vendor==0x10ec&&device==0x8139)return "RTL8139";
 if(vendor==0x1af4&&device==0x1000)return "VirtIO-net legacy";
 if(vendor==0x1af4&&device==0x1041)return "VirtIO-net moderno";
 return "dispositivo no catalogado (IDs validos)";
}
static const char *network_class(u8 subclass){
 if(subclass==0)return "Ethernet";if(subclass==1)return "Token Ring";if(subclass==2)return "FDDI";
 if(subclass==3)return "ATM";if(subclass==4)return "ISDN";if(subclass==7)return "InfiniBand";
 if(subclass==8)return "Fabric";return "red/otra subclase";
}
static void append(struct Net *n,const struct Device *d){
 n->total++;if(n->count<CAPACITY){volatile u8 *to=(volatile u8 *)&n->dev[n->count++];const u8 *from=(const u8 *)d;for(u32 i=0;i<sizeof(*d);i++)to[i]=from[i];}else n->dropped++;
 if(d->caps_state>=2)n->cap_errors++;
}
static struct Net *refresh(u64 refresh_api,u64 info_api){
 struct Net *n=info();u64 gen=n->magic==NET_MAGIC&&n->version==1?n->generation+1:1;
 u32 saved=selector();zero(n,sizeof(*n));n->magic=NET_MAGIC;n->version=1;n->header_size=128;n->capacity=CAPACITY;n->record_size=176;n->cap_limit=48;
 n->generation=gen;n->refresh_api=refresh_api;n->info_api=info_api;n->saved_cf8=saved;n->records_address=0x8f480;n->flags=7;
 struct Device d;struct Config c;zero(&c,sizeof(c));
 /* All conventional functions, including sparse multifunction and downstream buses.
  * No assumption that the inherited 128-entry boot inventory is complete.
  */
 for(u32 bdf=0;bdf<65536;bdf++){
  c.bdf=bdf;c.reads=0;u32 ids=cfg(&c,0);
  if((ids&65535)==65535||(ids&65535)==0){n->reads+=c.reads;continue;}
  u32 cls=cfg(&c,8);if((cls>>24)!=2){n->reads+=c.reads;continue;}
  zero(&d,sizeof(d));d.bdf=bdf;d.vendor=(u16)ids;d.device=(u16)(ids>>16);
  d.revision=(u8)cls;d.progif=(u8)(cls>>8);d.subclass=(u8)(cls>>16);d.class_code=2;
  d.header=(u8)(cfg(&c,12)>>16);u32 cmd=cfg(&c,4);d.command=(u16)cmd;d.status=(u16)(cmd>>16);
  if((d.header&127)==0){
   u32 sub=cfg(&c,44),irq=cfg(&c,60);d.subvendor=(u16)sub;d.subdevice=(u16)(sub>>16);d.irq_line=(u8)irq;d.irq_pin=(u8)(irq>>8);
   for(u32 i=0;i<6;i++)d.bar[i]=cfg(&c,16+i*4);
  }
  capabilities(&c,&d);d.reads=c.reads;n->reads+=c.reads;append(n,&d);
 }
 select(saved);n->restored_cf8=selector();n->status=n->dropped?2:1;return n;
}
static void str(Output out,const char *s){while(*s)out((unsigned char)*s++);}
static void hex(Output out,u32 value,u32 digits){for(u32 i=digits;i;i--){u32 n=(value>>((i-1)*4))&15;out(n<10?'0'+n:'A'+n-10);}}
static void number(Output out,u32 value){char b[10];u32 n=0;do{b[n++]=(char)('0'+value%10);value/=10;}while(value);while(n)out((unsigned char)b[--n]);}
static void yes(Output out,u32 value){str(out,value?"si":"no");}
static const char *pcie_speed(u32 code){
 if(code==1)return "2.5 GT/s";if(code==2)return "5 GT/s";if(code==3)return "8 GT/s";
 if(code==4)return "16 GT/s";if(code==5)return "32 GT/s";if(code==6)return "64 GT/s";
 return "no determinada";
}
static void show(Output out,const struct Net *n){
 str(out,"Red PCI/PCIe - inventario nativo v1, solo lectura\n");
 for(u32 i=0;i<n->count;i++){
  const struct Device *d=&n->dev[i];str(out,"NET ");hex(out,d->bdf>>8,2);out(':');hex(out,(d->bdf>>3)&31,2);out('.');hex(out,d->bdf&7,1);out(' ');
  hex(out,d->vendor,4);out(':');hex(out,d->device,4);out(' ');str(out,manufacturer(d->vendor));out('\n');
  str(out,"  Dispositivo: ");str(out,model(d->vendor,d->device));str(out,"\n  Clase: ");hex(out,d->class_code,2);out(':');hex(out,d->subclass,2);out(':');hex(out,d->progif,2);out(' ');str(out,network_class(d->subclass));str(out," rev=");hex(out,d->revision,2);out('\n');
  if(d->caps_state<=1){
   str(out,"  Capacidades: PM=");yes(out,d->caps_mask&PM);str(out," MSI=");yes(out,d->caps_mask&MSI);str(out," MSI-X=");yes(out,d->caps_mask&MSIX);str(out," PCIe=");yes(out,d->caps_mask&PCIE);out('\n');
  }else{str(out,"  Capacidades: no completas, estado=");number(out,d->caps_state);str(out," offset=");hex(out,d->error_offset,2);out('\n');}
  if(d->caps_mask&MSI){str(out,"  MSI soportado, habilitado=");number(out,d->msi_control&1);out('\n');}
  if(d->caps_mask&MSIX){str(out,"  MSI-X vectores=");number(out,(d->msix_control&2047)+1);str(out," habilitado=");number(out,d->msix_control>>15);out('\n');}
  if(d->flags&1){str(out,"  Enlace PCIe max: ");str(out,pcie_speed(d->link_caps&15));str(out," x");number(out,(d->link_caps>>4)&63);str(out," actual: ");str(out,pcie_speed(d->link_status&15));str(out," x");number(out,(d->link_status>>4)&63);out('\n');}
  if(d->vendor_caps){str(out,"  Capacidades de fabricante=");number(out,d->vendor_caps);str(out," tipos cfg VirtIO=");hex(out,d->virtio_cfg_types,8);out('\n');}
  str(out,"  COMMAND=");hex(out,d->command,4);str(out," BusMaster observado=");number(out,(d->command>>2)&1);out('\n');
 }
 str(out,"Red: encontradas=");number(out,n->total);str(out," guardadas=");number(out,n->count);str(out," omitidas=");number(out,n->dropped);out('\n');
 if(!n->total)str(out,"No se encontraron adaptadores de clase red.\n");
 str(out,"Inventario PCI pasivo; estado operativo en el controlador e1000.\n");
}
#ifdef NET42_TEST
static void tests(void);
#endif
__attribute__((section(".text.entry"))) struct Net *net42_run(Output out,u64 mode,u64 refresh_api,u64 info_api){
#ifdef NET42_TEST
 if(mode==2){tests();return info();}
#else
 (void)mode;
#endif
 struct Net *n=refresh(refresh_api,info_api);if(out)show(out,n);return n;
}
#ifdef NET42_TEST
static void check(int ok){volatile u32 *t=(volatile u32 *)0x8d000;u32 i=t[2]++;t[6+i]=ok?1:0;if(ok)t[3]++;else t[4]++;}
static void tests(void){
 zero((volatile void *)0x8d000,4096);*(volatile u64 *)0x8d000=0x545354323454454eull; /* NET42TST */
 u32 cfgs[64];struct Device d;struct Config c;zero(&c,sizeof(c));c.fixture=cfgs;
 zero(cfgs,sizeof(cfgs));zero(&d,sizeof(d));capabilities(&c,&d);check(d.caps_state==0&&!d.caps_count&&!c.reads);
 zero(&d,sizeof(d));d.header=1;d.status=16;c.reads=0;capabilities(&c,&d);check(d.caps_state==4&&!c.reads);
 zero(&d,sizeof(d));d.status=16;cfgs[13]=0x40;cfgs[16]=0x00484801;cfgs[17]=0;cfgs[18]=0x00806005;cfgs[24]=0x00037011;cfgs[25]=4;cfgs[26]=0x1004;
 cfgs[28]=0x00029010;cfgs[29]=0x1234;cfgs[30]=0;cfgs[31]=0x42;cfgs[32]=0x00420000;cfgs[36]=0x01100009;d.vendor=0x1af4;c.reads=0;
 capabilities(&c,&d);check(d.caps_state==1&&d.caps_count==5&&d.caps_mask==31);
 check(d.pm_offset==0x40&&d.msi_offset==0x48&&d.msix_offset==0x60&&d.pcie_offset==0x70);
 check(d.virtio_cfg_types==2&&d.vendor_caps==1&&d.flags&1&&d.link_caps==0x42);
 check(d.reads==0&&c.reads<=16); /* parser does not invent a device read counter */
 zero(&d,sizeof(d));d.status=16;cfgs[13]=0;c.reads=0;capabilities(&c,&d);check(d.caps_state==2&&d.error_offset==0x34&&c.reads==1);
 zero(&d,sizeof(d));d.status=16;cfgs[13]=0x41;c.reads=0;capabilities(&c,&d);check(d.caps_state==2&&d.error_offset==0x41&&c.reads==1);
 zero(&d,sizeof(d));d.status=16;cfgs[13]=0x3c;capabilities(&c,&d);check(d.caps_state==2&&d.error_offset==0x3c);
 zero(&d,sizeof(d));d.status=16;cfgs[13]=0x40;cfgs[16]=0x0000407f;c.reads=0;capabilities(&c,&d);check(d.caps_state==2&&d.caps_count==1&&c.reads==2);
 zero(&d,sizeof(d));d.status=16;cfgs[13]=0xfc;cfgs[63]=1;capabilities(&c,&d);check(d.caps_state==2&&d.error_offset==0xfc);
 zero(&d,sizeof(d));d.status=16;cfgs[13]=0x40;cfgs[16]=~0u;capabilities(&c,&d);check(d.caps_state==2&&!d.caps_count);
 zero(&d,sizeof(d));d.status=16;cfgs[13]=0x40;cfgs[16]=0x00020009;capabilities(&c,&d);check(d.caps_state==2&&!d.vendor_caps);
 zero(&d,sizeof(d));d.status=16;cfgs[13]=0x40;cfgs[16]=0x00004801;cfgs[18]=0x00000001;capabilities(&c,&d);check(d.caps_state==2&&d.error_offset==0x48);
 zero(&d,sizeof(d));d.status=16;cfgs[13]=0x40;
 for(u32 off=0x40;off<256;off+=4)cfgs[off/4]=0x7f|((off<252?off+4:0)<<8);
 c.reads=0;capabilities(&c,&d);check(d.caps_state==1&&d.caps_count==48&&(d.flags&2)&&c.reads==49);
 /* Capacity policy is tested against scratch memory, never the live inventory. */
 struct Net *scratch=(struct Net *)0x78000;zero(scratch,sizeof(*scratch));
 for(u32 i=0;i<19;i++){d.bdf=i;append(scratch,&d);}
 check(scratch->total==19&&scratch->count==16&&scratch->dropped==3&&scratch->dev[15].bdf==15);
 check(manufacturer(0xffff)[0]=='f'&&model(0xffff,0x1234)[0]=='d');
 zero(scratch,sizeof(*scratch));
}
#endif
