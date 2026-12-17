/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Test build only: same parser and bounds, RAM reader in place of MMIO. */
static void fixture_run(Output out,u32 test){
 u32 *m=(u32 *)0x88000;clear((volatile u8 *)m,8192);
 struct Native n={0};n.ports=8;
 struct Ext *e=(struct Ext *)0x80000;e->size=64;
 struct Context c={.native=&n,.ext=e,.fixture=m};u32 start=32;
 m[8]=0x02000402;m[9]=0x20425355;m[10]=0x405;m[11]=0;
 m[12]=0x03000002;m[13]=0x20425355;m[14]=0x401;m[15]=0;
 switch(test){
 case 1:break; /* valid two-protocol list */
 case 2:start=64;break; /* first header outside aperture */
 case 3:m[8]=0x02000102;break; /* next points inside own payload */
 case 4:m[14]|=0x10000000;break; /* PSI extends beyond aperture */
 case 5:m[14]=0x402;break; /* ranges overlap */
 case 6:m[14]=0x408;break; /* last port beyond MaxPorts */
 case 7:m[8]=~0u;break; /* invalid header */
 case 8:e->size=1024;for(u32 i=8;i<74;i++)m[i]=0x000001c0;break; /* hop budget */
 case 9:start=0;break; /* no chain */
 case 10:e->size=8192;start=4092;m[1023]=0x02000002;m[1024]=0x20425355;m[1025]=0x801;m[1026]=0;break; /* cross-page payload */
 case 11:e->size=80;m[12]=0x03000002;m[14]=0x10000401;m[16]=0x00050000;break; /* invalid PSIV zero */
 case 12:m[9]=0;break; /* malformed USB name */
 case 13:start=34;break; /* misaligned start */
 case 14:m[8]=0x0200ff02;break; /* next offset outside BAR */
 default:fail(&c,12,0);report(out,e);return;
 }
 parse(&c,start);report(out,e);
}
