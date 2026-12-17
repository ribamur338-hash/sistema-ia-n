/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
static u32 text_pixel71(u32 x,u32 y,u32 ox,u32 oy,const char *s,u32 color,u32 current){
 if(x<ox||y<oy||y-oy>=16)return current;u32 col=(x-ox)/8;for(u32 i=0;s[i];i++)if(i==col)return byte(0xb000+(u32)(u8)s[i]*16+y-oy)&(128>>((x-ox)%8))?color:current;return current;
}
static u32 window_color71(u32 id,u32 x,u32 y){
 if(browser_window(id))return browser_pixel(x,y);
 if(x<2||y<2||x>=width71(id)-2||y>=height71(id)-2)return pack(0x92a9bd);
 if(y>=24){struct Reply74 r=send74(DRAW74,id,(int32_t)x-2,(int32_t)y-24,0,0,0,0);return pack(r.handled?r.rgb:0xff00ff);}
 const char *title=id?"Ventana 2":"Ventana 1";if(W71->binding74[id]==2){volatile struct Gfx75 *g=app76(id);if(g)title=(const char *)g->name;}u32 c=W71->top==id?0x244d78:0x526575;c=text_pixel71(x,y,8,5,title,0xffffff,c);
 if(x>=width71(id)-24&&x<width71(id)-4&&y>=3&&y<22)c=0xb83b45;c=text_pixel71(x,y,width71(id)-18,5,"X",0xffffff,c);return pack(c);
}
static void status71(Output o){if(!o)return;text(o,"COMPOSITOR state=");text(o,!S->ready?"unavailable":W71->active?"ready":"idle");text(o," top=");number(o,W71->window[W71->top].open?W71->top+1:0);text(o," dragging=");number(o,W71->drag);text(o," error=");number(o,W71->error);text(o," pages=");number(o,W71->pages+W71->pt_count);text(o,"\n");for(u32 i=0;i<WINDOWS95;i++){text(o,"WINDOW id=");number(o,i+1);text(o," open=");number(o,W71->window[i].open);text(o," x=");number(o,W71->window[i].x);text(o," y=");number(o,W71->window[i].y);text(o,"\n");}}


