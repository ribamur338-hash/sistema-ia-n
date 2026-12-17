/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Read-only operational snapshot. Never dereference CRCR/DCBAAP addresses. */
struct Oper {
 u32 state,bdf,offset,reads,flags,pagebits,minpage,selected;
 u32 cmd,sts,pages,config;u64 crcr,dcbaap;
 u32 cmd_after,sts_after,halted,hse,sre,hce,cnr,run,crr,ac64;
 u32 maxslots,slots,page4k,busy,reserved[2];
};
_Static_assert(sizeof(struct Oper)==128,"operational ABI");
static u32 opread(struct Context *c,struct Oper *o,u32 off){
 o->reads++;
#ifdef XEC_TEST
 if(c->fixture&&c->op_unstable&&off==o->offset+0x18)
  return c->fixture[off/4]^((++c->op_step&1)*64u);
#endif
 return mmio32(c,off);
}
static u64 op64(struct Context *c,struct Oper *o,u32 off){
 u32 low=0,high=0,again=0;
 for(u32 i=0;i<3;i++){
  low=opread(c,o,off);high=opread(c,o,off+4);again=opread(c,o,off);
  if(low==again)return ((u64)high<<32)|low;
 }
 o->flags|=0x8000;return ((u64)high<<32)|again;
}
static void oper_read(struct Context *c,struct Oper *o){
 struct Native *n=c->native;u32 off=n->caps[0]&255;
 o->bdf=n->bdf;o->offset=off;o->ac64=n->caps[4]&1;o->maxslots=n->caps[1]&255;
 if(off<28||(off&3)||c->ext->size<0x3c||off>c->ext->size-0x3c||off>0x100000-0x3c){o->state=3;return;}
 o->cmd=opread(c,o,off);o->sts=opread(c,o,off+4);o->pages=opread(c,o,off+8);
 if(o->cmd==~0u&&o->sts==~0u&&o->pages==~0u){o->state=4;return;}
 o->crcr=op64(c,o,off+0x18);o->dcbaap=op64(c,o,off+0x30);o->config=opread(c,o,off+0x38);
 o->cmd_after=opread(c,o,off);o->sts_after=opread(c,o,off+4);
 if(o->cmd_after!=o->cmd||o->sts_after!=o->sts)o->flags|=0x8000;
 o->halted=o->sts&1;o->run=o->cmd&1;o->hse=(o->sts>>2)&1;
 o->sre=(o->sts>>10)&1;o->hce=(o->sts>>12)&1;o->cnr=(o->sts>>11)&1;
 o->crr=(u32)(o->crcr>>3)&1;o->busy=(o->sts>>8)&3;
 o->pagebits=o->pages&0xffff;o->page4k=o->pages&1;o->selected=o->page4k?4096:0;
 for(u32 i=0;i<16;i++)if(o->pagebits&(1u<<i)){o->minpage=1u<<(12+i);break;}
 if(!o->halted)o->flags|=1;if(o->run)o->flags|=2;
 if(o->cmd&0x82)o->flags|=4;
 if(o->hse)o->flags|=8;if(o->sre)o->flags|=16;if(o->hce)o->flags|=32;if(o->cnr)o->flags|=64;
 if(!o->pagebits||(o->pages&0xffff0000))o->flags|=128;
 if(!o->page4k)o->flags|=256;
 if(o->crcr&0x30)o->flags|=512;if(o->dcbaap&63)o->flags|=1024;
 o->slots=o->config&255;if(o->slots>o->maxslots)o->flags|=2048;
 if(!o->ac64&&(o->crcr>>32))o->flags|=4096;
 if(!o->ac64&&(o->dcbaap>>32))o->flags|=8192;
 u32 allowed=(n->caps[0]>>16)>=0x110?0x3ff:0xff;
 if(o->config&~allowed)o->flags|=16384;
 if(o->crr)o->flags|=65536;if(o->busy)o->flags|=131072;
 o->state=o->flags?2:1;
}
static void oper_report(Output out,struct Oper *o){
 str(out,"xHCI OP status=");hex(out,o->state,2);str(out," flags=");hex(out,o->flags,8);
 str(out," PCI=");hex(out,o->bdf,4);out('\n');
 if(o->state==3){str(out,"  bloque operacional fuera de BAR; sin lecturas\n");return;}
 if(o->state==4){str(out,"  MMIO no disponible (FFFFFFFF); diagnostico no valido\n");return;}
 str(out,"  USBCMD=");hex(out,o->cmd,8);str(out," USBSTS=");hex(out,o->sts,8);str(out," Halted=");hex(out,o->halted,1);
 str(out," RS=");hex(out,o->run,1);str(out," CRR=");hex(out,o->crr,1);out('\n');
 str(out,"  HSE=");hex(out,o->hse,1);str(out," SRE=");hex(out,o->sre,1);str(out," HCE=");hex(out,o->hce,1);
 str(out," CNR=");hex(out,o->cnr,1);str(out," reset=");hex(out,(o->cmd&0x82)!=0,1);str(out," pending=");hex(out,o->sts&0x18,2);out('\n');
 str(out,"  PAGESIZE=");hex(out,o->pages,8);str(out," 4K=");hex(out,o->page4k,1);str(out," compatible=");hex(out,o->selected,8);out('\n');
 str(out,"  pages(bytes):");for(u32 i=0;i<16;i++)if(o->pagebits&(1u<<i)){out(' ');hex(out,1u<<(i+12),8);}out('\n');
 str(out,"  CRCR=");hex(out,(u32)(o->crcr>>32),8);hex(out,(u32)o->crcr,8);
 str(out," DCBAAP=");hex(out,(u32)(o->dcbaap>>32),8);hex(out,(u32)o->dcbaap,8);out('\n');
 str(out,"  CONFIG=");hex(out,o->config,8);str(out," slots=");hex(out,o->slots,2);out('/');hex(out,o->maxslots,2);
 str(out,"; solo lectura, sin activar DMA\n");
 if(!o->crcr&&!o->dcbaap&&!o->slots)str(out,"  anillos/contextos sin configurar (valido detenido)\n");
 if(o->flags)str(out,"  estado observado requiere revision; no se modifica\n");
}
