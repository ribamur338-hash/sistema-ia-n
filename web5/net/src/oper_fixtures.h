/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Same operational reader/validator in QEMU, synthetic RAM only. */
static void oper_fixture_run(Output out,u32 test){
 u32 *m=(u32 *)0x88000;clear((volatile u8 *)m,8192);
 struct Native n={0};n.caps[0]=0x01000040;n.caps[1]=64;n.caps[4]=1;
 struct Ext *e=(struct Ext *)0x80000;e->size=0x4000;
 struct Oper *o=(struct Oper *)0x8a000;
 struct Context c={.native=&n,.ext=e,.fixture=m};m[17]=1;m[18]=1;
 switch(test){
 case 101:break;
 case 102:m[16]=1;m[17]=0;break; /* observed running, no real start */
 case 103:m[17]=0x1c05;break; /* Halted, HSE/SRE/HCE/CNR */
 case 104:m[18]=0;break; /* no supported page size */
 case 105:m[18]=2;break; /* 8 KiB only, no 4 KiB compatibility */
 case 106:m[30]=65;break; /* CONFIG.MaxSlotsEn > MaxSlots */
 case 107:m[22]=0x1030;m[28]=0x1001;break; /* reserved/alignment bits */
 case 108:n.caps[4]=0;m[23]=1;m[29]=1;break; /* 64-bit addresses without AC64 */
 case 109:e->size=0x78;break; /* CONFIG DWORD outside aperture */
 case 110:c.op_unstable=1;break; /* CRCR changes during bounded split read */
 case 111:m[18]=5;break; /* 4 and 16 KiB */
 case 112:m[16]=m[17]=m[18]=~0u;break; /* inaccessible MMIO pattern */
 default:o->state=5;oper_report(out,o);return;
 }
 oper_read(&c,o);oper_report(out,o);
}
