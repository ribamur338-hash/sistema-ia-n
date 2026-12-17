/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
static void restore70(void){W70->painting=1;for(u32 y=0;y<WIN70_H;y++)for(u32 x=0;x<WIN70_W;x++)raw(W70->x+x,W70->y+y,*saved70(x,y));W70->painting=0;}
static void label70(u32 x,u32 y,const char *s,u32 fg,u32 bg){for(u32 i=0;s[i];i++)glyph(x+i*8,y,(u8)s[i],fg,bg);}
static void paint70(void){
 W70->painting=1;u32 x=W70->x,y=W70->y;
 rect68_impl(x,y,WIN70_W,WIN70_H,0x92a9bd);rect68_impl(x+2,y+2,WIN70_W-4,WIN70_H-4,0xe4edf5);
 rect68_impl(x+2,y+2,WIN70_W-4,22,0x244d78);label70(x+8,y+5,"SYSTEM AI 0.70",0xffffff,0x244d78);
 rect68_impl(x+WIN70_W-24,y+3,20,19,0xb83b45);label70(x+WIN70_W-18,y+5,"X",0xffffff,0xb83b45);
 label70(x+8,y+36,"Ventana nativa",0x142638,0xe4edf5);label70(x+8,y+60,"Arrastra el titulo",0x142638,0xe4edf5);label70(x+8,y+84,"Cerrar: boton X",0x142638,0xe4edf5);
 W70->painting=0;
}
static void status70(Output o){if(!o)return;text(o,"WINDOW state=");text(o,!S->ready?"unavailable":W70->open?"open":"closed");text(o," x=");number(o,W70->x);text(o," y=");number(o,W70->y);text(o," dragging=");number(o,W70->dragging);text(o," error=");number(o,W70->error);text(o," pages=");number(o,W70->pages);text(o,"\n");}
