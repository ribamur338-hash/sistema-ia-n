/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Layout state lives in the private heap; html.h uses it. */
struct TableCtx {s32 x0,x1,top,maxy;u32 cols,cell;s32 sx0,sx1;u16 weight[16];};
struct Layout {
 u32 at,n,nit,ntx,line_first,gap,bold,mono,pre,center,head,indent,list_no,skip,skip_depth,space,word,tags,tdepth,in_title,tl,marker_len;u8 marker[8];
 s32 x0,x1,penx,peny,lineh;u16 link;u8 scale;u8 uline;
 u16 form;char skip_name[12];u8 wbuf[256];struct TableCtx t[6];
};
