/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* What this machine is, read from the machine itself once per boot, so the AI knows it wherever it
 * runs: SMBIOS for the maker, model and memory modules, CPUID for the processor, the firmware's
 * memory map, the disk's IDENTIFY, the screen mode and the PCI bus. "ia hardware" prints it, and it
 * goes in front of the questions about the machine (hw_asked). Plain ASCII: it is fed to the model. */
#define HW_SLOT 485u
#define HW_VA (0x40000000ull+HW_SLOT*4096ull)
#define HW_FLAGS 0x800000000000001bull
#define HW_NONE (~0ull)
#define HW_ROOM 460u
struct HwWin {volatile u64 *pt;u64 page;};
static void hw_set(struct HwWin *w,u64 page){w->page=page;w->pt[HW_SLOT]=page==HW_NONE?0:page|HW_FLAGS;__asm__ volatile("invlpg (%0)"::"r"(HW_VA):"memory");}
static u8 hw_u8(struct HwWin *w,u64 pa){u64 page=pa&~4095ull;if(page!=w->page)hw_set(w,page);return *(volatile u8 *)(HW_VA+(pa&4095));}
static u32 hw_u16(struct HwWin *w,u64 pa){return (u32)hw_u8(w,pa)|(u32)hw_u8(w,pa+1)<<8;}
static u32 hw_u32(struct HwWin *w,u64 pa){return hw_u16(w,pa)|hw_u16(w,pa+2)<<16;}
static u32 hw_put(char *o,u32 k,const char *s){while(*s&&k<HW_ROOM)o[k++]=*s++;return k;}
static u32 hw_num(char *o,u32 k,u64 v){char b[24];u32 n=0;do{b[n++]=(char)('0'+v%10);v/=10;}while(v);while(n&&k<HW_ROOM)o[k++]=b[--n];return k;}
static u32 hw_hex(char *o,u32 k,u32 v){for(int s=12;s>=0;s-=4)if(k<HW_ROOM)o[k++]="0123456789abcdef"[(v>>s)&15];return k;}
/* Copies printable text without repeated or trailing spaces. */
static u32 hw_clean(char *o,u32 k,const char *s,u32 n){
 u32 first=k,gap=0;for(u32 i=0;i<n&&s[i]&&k<HW_ROOM;i++){u8 c=(u8)s[i];if(c==' '){gap=k>first;continue;}if(c<33||c>126)continue;if(gap&&k<HW_ROOM)o[k++]=' ';gap=0;o[k++]=(char)c;}
 return k;
}
/* The n-th string after an SMBIOS structure, 1-based; 0 when there is none. */
static u32 hw_smbios_string(struct HwWin *w,u64 at,u32 len,u32 n,char *out,u32 cap){
 if(!n)return 0;u64 p=at+len;for(u32 i=1;i<n;i++){u32 guard=0;while(hw_u8(w,p)&&guard++<256)p++;p++;if(!hw_u8(w,p))return 0;}
 u32 k=0;while(k+1<cap){u8 c=hw_u8(w,p+k);if(!c)break;out[k++]=(char)c;}out[k]=0;return k;
}
static u32 hw_smbios(struct HwWin *w,char *o,u32 k,u32 *mods,u32 *speed,u32 *ddr){
 u64 table=0;u32 size=0;
 for(u64 p=0xf0000;p<0x100000;p+=16){
  if(hw_u8(w,p)=='_'&&hw_u8(w,p+1)=='S'&&hw_u8(w,p+2)=='M'&&hw_u8(w,p+3)=='_'){size=hw_u16(w,p+0x16);table=hw_u32(w,p+0x18);break;}
  if(hw_u8(w,p)=='_'&&hw_u8(w,p+1)=='S'&&hw_u8(w,p+2)=='M'&&hw_u8(w,p+3)=='3'&&hw_u8(w,p+4)=='_'){size=hw_u32(w,p+0xc);table=hw_u32(w,p+0x10);break;}
 }
 if(!table||!size||size>0x100000)return k;
 char maker[48],model[48];maker[0]=model[0]=0;
 for(u64 p=table,end=table+size;p+4<end;){
  u32 type=hw_u8(w,p),len=hw_u8(w,p+1);if(type==127||len<4)break;
  if(type==1&&len>=8){hw_smbios_string(w,p,len,hw_u8(w,p+4),maker,48);hw_smbios_string(w,p,len,hw_u8(w,p+5),model,48);}
  if(type==17&&len>=0x17){u32 sz=hw_u16(w,p+0xc);if(sz&&sz!=0xffff){(*mods)++;u32 v=hw_u16(w,p+0x15);if(v&&v!=0xffff)*speed=v;*ddr=hw_u8(w,p+0x12);}}
  u64 q=p+len;u32 guard=0;while(q+1<end&&guard++<4096&&(hw_u8(w,q)||hw_u8(w,q+1)))q++;p=q+2;
 }
 if(!model[0])return k;
 if(maker[0]){u32 same=1;for(u32 i=0;maker[i];i++)if(maker[i]!=model[i]){same=0;break;}if(!same){k=hw_clean(o,k,maker,48);k=hw_put(o,k," ");}}
 k=hw_clean(o,k,model,48);return hw_put(o,k,". ");
}
static u32 hw_cpu(char *o,u32 k){
 u32 r[4];char b[49];__asm__ volatile("cpuid":"=a"(r[0]),"=b"(r[1]),"=c"(r[2]),"=d"(r[3]):"a"(0x80000000u),"c"(0));
 if(r[0]<0x80000004u)return k;
 for(u32 i=0;i<3;i++){__asm__ volatile("cpuid":"=a"(r[0]),"=b"(r[1]),"=c"(r[2]),"=d"(r[3]):"a"(0x80000002u+i),"c"(0));for(u32 j=0;j<4;j++)for(u32 c=0;c<4;c++)b[i*16+j*4+c]=(char)(r[j]>>(c*8));}
 b[48]=0;return hw_clean(o,k,b,48);
}
static u64 hw_ram(void){
 if(*(volatile u32 *)0x5000!=0x30323845||*(volatile u16 *)0x5006!=1)return 0;u32 n=*(volatile u16 *)0x5004;if(!n||n>128)return 0;
 const volatile struct {u64 base,length;u32 type,attrs;} *e=(const void *)0x5010;u64 t=0;for(u32 i=0;i<n;i++)if(e[i].type==1&&(e[i].attrs&1))t+=e[i].length;return t;
}
static u32 hw_disk(char *o,u32 k){
 struct Disk d;if(!disk_open(&d))return k;
 if(io(d.port,BUF,0xec,0,0,512,0)){char m[41];for(u32 i=0;i<40;i+=2){m[i]=(char)BUF[54+i+1];m[i+1]=(char)BUF[54+i];}m[40]=0;k=hw_put(o,k,"Disco ");k=hw_clean(o,k,m,40);k=hw_put(o,k," de ");k=hw_num(o,k,d.sectors*512/1000000000ull);k=hw_put(o,k," GB. ");}
 disk_close(&d);return k;
}
/* Names from Controladores/pci.ids on the data disk (sent there on 2026-11-10), for any card, not only
 * this HP's. One pass over the file, read in pieces into BUF, for all the cards asked at once. Each name
 * is kept short: the whole note must fit in S->hw. Without the file, the numbers are told as before. */
#define PCI_IDS "Controladores/pci.ids"
#define HW_IDS_MAX 6u
#define HW_NAME 56u
struct HwIds {u32 n,id[HW_IDS_MAX];char name[HW_IDS_MAX][HW_NAME];};
static u32 hw_hexval(const char *s,u32 n){u32 v=0;for(u32 i=0;i<n;i++){char c=s[i];v<<=4;if(c>='0'&&c<='9')v|=(u32)(c-'0');else if(c>='a'&&c<='f')v|=(u32)(c-'a'+10);else return 0xffffffffu;}return v;}
/* "Intel Corporation" gives "Intel", "Red Hat, Inc." "Red Hat"; "Advanced Micro Devices, Inc. [AMD/ATI]"
 * gives "AMD/ATI". */
static u32 hw_vendor_short(char *o,const char *s,u32 n){
 u32 k=0;for(u32 i=0;i<n;i++)if(s[i]=='['){for(u32 j=i+1;j<n&&s[j]!=']'&&k<22;j++)o[k++]=s[j];o[k]=0;return k;}
 for(u32 i=0;i<n&&s[i]!=','&&k<22;i++)o[k++]=s[i];o[k]=0;
 static const char tails[][14]={" Corporation"," Corp."," Inc."," Inc"," Co."," Ltd."};
 for(u32 t=0;t<sizeof(tails)/sizeof(tails[0]);t++){u32 m=0;while(tails[t][m])m++;if(k>m){u32 j=0;while(j<m&&o[k-m+j]==tails[t][j])j++;if(j==m){k-=m;o[k]=0;}}}
 return k;
}
static void hw_ids_line(struct HwIds *t,const char *l,u32 n,u32 *vendor,char *vname,int *done){
 if(!n||l[0]=='#')return;
 if(l[0]=='C'&&n>1&&l[1]==' '){*done=1;return;}
 if(l[0]!='\t'){if(n<7){*vendor=0;return;}*vendor=hw_hexval(l,4);hw_vendor_short(vname,l+6,n-6);return;}
 if(n<8||l[1]=='\t'||!*vendor)return;
 u32 dev=hw_hexval(l+1,4);
 for(u32 i=0;i<t->n;i++){if(t->name[i][0]||t->id[i]!=(*vendor|dev<<16))continue;
  u32 k=0;for(const char *s=vname;*s&&k<HW_NAME-2;s++)t->name[i][k++]=*s;if(k)t->name[i][k++]=' ';
  u32 full=1;for(u32 j=7;j<n;j++){char c=l[j];if((u8)c<0x20||(u8)c>0x7e)continue;if(k>=HW_NAME-1){full=0;break;}t->name[i][k++]=c;}
  /* A name too long is cut at its last whole word. */
  if(!full){while(k&&t->name[i][k-1]!=' ')k--;while(k&&(t->name[i][k-1]==' '||t->name[i][k-1]=='('||t->name[i][k-1]=='['))k--;}
  t->name[i][k]=0;}
}
static void hw_ids_find(struct HwIds *t){
 if(!t->n)return;struct Disk d;if(!disk_open(&d))return;
 if(super_ok(&d)&&dir_load(&d)){u32 e=dir_find(PCI_IDS);
  if(e<MAX_FILES){u64 bytes=DIR[e].bytes,sec=(bytes+511)/512,lba=DIR[e].lba,at=0;char line[200];u32 ln=0,vendor=0;char vname[24];vname[0]=0;int done=0;
   for(u64 s=0;s<sec&&!done;s+=128){u32 c=sec-s>128?128:(u32)(sec-s);if(!blk(&d,BUF,lba+s,c,0))break;
    for(u32 i=0;i<c*512&&at<bytes&&!done;i++,at++){char ch=(char)BUF[i];if(ch=='\n'){hw_ids_line(t,line,ln,&vendor,vname,&done);ln=0;}else if(ch!='\r'&&ln<sizeof(line))line[ln++]=ch;}}}}
 disk_close(&d);
}
static void hw_ids_want(struct HwIds *t,u32 id){if(!id)return;for(u32 i=0;i<t->n;i++)if(t->id[i]==id)return;if(t->n<HW_IDS_MAX){t->id[t->n]=id;t->name[t->n][0]=0;t->n++;}}
static const char *hw_ids_name(const struct HwIds *t,u32 id){for(u32 i=0;i<t->n;i++)if(t->id[i]==id&&t->name[i][0])return t->name[i];return 0;}
/* Names the system's own hardware, then pci.ids; anything else is told by its PCI numbers. */
static u32 hw_device(char *o,u32 k,u32 id,const struct HwIds *t){
 u32 v=id&0xffff,dev=id>>16;
 static const struct {u16 v,d;char name[28];} known[]={{0x8086,0x153a,"Intel I217-LM"},{0x8086,0x153b,"Intel I217-V"},{0x8086,0x0412,"Intel HD Graphics 4600"},{0x8086,0x8c20,"Intel HD Audio serie 8"},{0x8086,0x100e,"Intel 82540EM"},{0x1234,0x1111,"QEMU VGA"}};
 for(u32 i=0;i<sizeof(known)/sizeof(known[0]);i++)if(known[i].v==v&&known[i].d==dev)return hw_put(o,k,known[i].name);
 const char *n=hw_ids_name(t,id);if(n)return hw_put(o,k,n);
 k=hw_put(o,k,v==0x8086?"Intel ":v==0x10de?"NVIDIA ":v==0x1002?"AMD ":v==0x10ec?"Realtek ":"PCI ");if(v!=0x8086&&v!=0x10de&&v!=0x1002&&v!=0x10ec){k=hw_hex(o,k,v);k=hw_put(o,k,":");}return hw_hex(o,k,dev);
}
/* Keyboard and mouse come one of two ways. The kernel's own USB driver (frame/src/usb_hid_native.h,
 * struct Uh behind 0x95d8: mouse at 116, keyboard at 120, next to ready 72 and packets 128 of
 * frame/include/usb_hid_info.h), or the PS/2 port (frame/src/mouse66.c, struct State at 0x61400:
 * ready at 12, packets at 64), where the BIOS also sends USB keyboards and mice it emulates, as on
 * the HP. The USB driver reads only each device's class, not its maker and model, so usb.ids cannot
 * name them yet. A keyboard is always there: the question was typed. */
#define UH_INFO (*(volatile u64 *)0x95d8)
#define PS2_READY (*(volatile u32 *)0x6140cull)
#define PS2_PACKETS (*(volatile u64 *)0x61440ull)
static u32 hw_usb(char *o,u32 k){
 u64 h=UH_INFO;u32 kb=0,ms=0;if(h){kb=*(volatile u32 *)(h+120);ms=*(volatile u32 *)(h+116);}
 int ps2_mouse=!ms&&PS2_READY&&PS2_PACKETS;
 if(kb||ms){k=hw_put(o,k,"Por USB: ");if(kb){k=hw_put(o,k,"teclado");if(ms)k=hw_put(o,k," y ");}if(ms)k=hw_put(o,k,"raton");k=hw_put(o,k,". ");}
 if(!kb||ps2_mouse){k=hw_put(o,k,"Por PS/2 (o USB emulado por la BIOS): ");if(!kb){k=hw_put(o,k,"teclado");if(ps2_mouse)k=hw_put(o,k," y ");}if(ps2_mouse)k=hw_put(o,k,"raton");k=hw_put(o,k,". ");}
 return k;
}
static u32 hw_pci(char *o,u32 k){
 u32 gpu=0,nic=0,audio=0,usb=0,usbid=0,store=0;struct HwIds t;t.n=0;
 for(u32 b=0;b<16*32*8;b++){u32 id=cfg(b,0);if((id&0xffff)==0xffff||!id)continue;u32 cl=cfg(b,8)>>16;
  if((cl>>8)==3&&!gpu)gpu=id;else if((cl>>8)==2&&!nic)nic=id;else if((cl==0x0403||cl==0x0401)&&!audio)audio=id;else if(cl==0x0c03){usb++;if(!usbid)usbid=id;}else if((cl>>8)==1&&!store)store=id;}
 hw_ids_want(&t,gpu);hw_ids_want(&t,nic);hw_ids_want(&t,audio);hw_ids_want(&t,store);hw_ids_want(&t,usbid);hw_ids_find(&t);
 if(gpu){k=hw_put(o,k,"Grafica ");k=hw_device(o,k,gpu,&t);k=hw_put(o,k,". ");}
 if(nic){k=hw_put(o,k,"Red ");k=hw_device(o,k,nic,&t);k=hw_put(o,k,". ");}
 if(audio){k=hw_put(o,k,"Sonido ");k=hw_device(o,k,audio,&t);k=hw_put(o,k,". ");}
 if(store){k=hw_put(o,k,"Controladora de discos ");k=hw_device(o,k,store,&t);k=hw_put(o,k,". ");}
 if(usb){k=hw_num(o,k,usb);k=hw_put(o,k,usb==1?" controladora USB":" controladoras USB");if(usbid&&hw_ids_name(&t,usbid)){k=hw_put(o,k," (");k=hw_put(o,k,hw_ids_name(&t,usbid));k=hw_put(o,k,")");}k=hw_put(o,k,". ");}
 return hw_usb(o,k);
}
/* Does the question, typed in code page 437, talk about the machine? */
static int hw_asked(const char *q){
 static const char words[][10]={"hardware","ordenador","equipo","maquina","m\xa0quina","procesad","cpu","nucleo","n\xa3" "cleo","memoria"," ram","disco","pantalla","grafica","gr\xa0" "fica","tarjeta","usb","sonido","modelo","placa","eres"};
 for(u32 w=0;w<sizeof(words)/sizeof(words[0]);w++)for(u32 i=0;q[i];i++){u32 k=0;while(words[w][k]&&(q[i+k]>='A'&&q[i+k]<='Z'?q[i+k]+32:q[i+k])==words[w][k])k++;if(!words[w][k])return 1;}
 return 0;
}
static void hw_build(void){
 char *o=S->hw;if(o[0])return;u32 k=0,mods=0,speed=0,ddr=0;
 volatile u64 *pt=(void *)LOW_PT;
 if((u64)pt>=0x1000&&(u64)pt<0x200000&&!pt[HW_SLOT]){struct HwWin w={pt,HW_NONE};k=hw_smbios(&w,o,k,&mods,&speed,&ddr);hw_set(&w,HW_NONE);}
 k=hw_put(o,k,"Procesador ");k=hw_cpu(o,k);k=hw_put(o,k,", ");k=hw_num(o,k,SMP->threads);k=hw_put(o,k," nucleos. ");
 u64 ram=hw_ram();if(ram){k=hw_put(o,k,"RAM ");k=hw_num(o,k,(ram+(1ull<<29))>>30);k=hw_put(o,k," GiB");
  if(mods){k=hw_put(o,k,", ");k=hw_num(o,k,mods);k=hw_put(o,k,mods==1?" modulo":" modulos");if(ddr==0x18)k=hw_put(o,k," DDR3");else if(ddr==0x1a)k=hw_put(o,k," DDR4");else if(ddr==0x22)k=hw_put(o,k," DDR5");if(speed){k=hw_put(o,k," a ");k=hw_num(o,k,speed);k=hw_put(o,k," MHz");}}
  k=hw_put(o,k,". ");}
 k=hw_disk(o,k);
 if(V->ready){k=hw_put(o,k,"Pantalla ");k=hw_num(o,k,V->width);k=hw_put(o,k,"x");k=hw_num(o,k,V->height);k=hw_put(o,k,". ");}
 k=hw_pci(o,k);while(k&&o[k-1]==' ')k--;o[k]=0;
}
