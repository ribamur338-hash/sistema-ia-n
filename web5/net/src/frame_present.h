/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* UP/IF=0. PAT slot 7 is used only after checking every active mapping.
 * The diagnostic alias of the same framebuffer receives the same type. */
__attribute__((minsize)) static u32 frame_wc(void){
 u32 a=1,b,c,d;__asm__ volatile("cpuid":"+a"(a),"=b"(b),"=c"(c),"=d"(d));if(!(d&(1u<<16)))return 0;
 u64 arena=*(volatile u64 *)0xd020;if(((*(volatile u64 *)0x3018)&0x000ffffffffff080ull)!=0x60000)return 0;
 for(u32 bank=0;bank<2;bank++)for(u32 i=0;i<512;i++){u64 e=((volatile u64 *)(bank?arena:0x3000))[i];if(!(e&1))continue;if(e&128){if((e&0x1018)==0x1018)return 0;continue;}
  u64 pa=e&0x000ffffffffff000ull;volatile u64 *pt;
  if(pa==0x10000)pt=(void *)0x400000;else if(pa==0x60000)pt=(void *)0x4fe000;else if(pa<0x10000||(pa>=0x100000&&pa<0x200000))pt=(void *)pa;else return 0;
  for(u32 j=0;j<512;j++)if((pt[j]&0x99)==0x99)return 0;
 }
 u32 lo,hi;__asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(0x277));u64 cr0;__asm__ volatile("mov %%cr0,%0":"=r"(cr0));u64 disabled=(cr0|0x40000000ull)&~0x20000000ull;
 __asm__ volatile("mov %0,%%cr0;wbinvd"::"r"(disabled):"memory");u32 changed=(hi&0x00ffffffu)|0x01000000u;
 __asm__ volatile("wrmsr"::"c"(0x277),"a"(lo),"d"(changed):"memory");__asm__ volatile("wbinvd;mov %0,%%cr0"::"r"(cr0):"memory");
 volatile u64 *diag=(void *)0x4fe000;for(u32 i=0;i<512;i++)if(diag[i]&1){diag[i]|=0x8000000000000098ull;u64 va=0x600000ull+i*4096;__asm__ volatile("invlpg (%0)"::"r"(va):"memory");}
 return 1;
}
__attribute__((minsize)) static void frame_blit(u32 x,u32 y,u32 width,u32 height,const u32 *src,u32 stride){
 if(x>=S->width||y>=S->height)return;if(width>S->width-x)width=S->width-x;if(height>S->height-y)height=S->height-y;
 for(u32 j=0;j<height;j++){
  if(S->bpp==32&&!(S->virt&3)&&!(S->pitch&3)){u32 *dest=(void *)(S->virt+(u64)(y+j)*S->pitch+x*4);const u32 *row=src+(u64)j*stride;u64 count=width;__asm__ volatile("rep movsl":"+D"(dest),"+S"(row),"+c"(count)::"memory");}
  else for(u32 i=0;i<width;i++)store68(x+i,y+j,src[(u64)j*stride+i]);
 }
 __asm__ volatile("sfence":::"memory");
}
