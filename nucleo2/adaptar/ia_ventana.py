# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""web5/ia/ventana.h -> modulos/ia/ventana.h: the AI's window on nucleo2 (screen, raw keys and mouse of the
services, its memory in the AI's state). Only the platform lines change."""
from pathlib import Path
R = Path(__file__).resolve().parent.parent
BS = chr(92)
s = (R.parent / 'web5/ia/ventana.h').read_text(encoding='latin-1')


def sub(a, b):
    global s
    assert s.count(a) == 1, (a[:90], s.count(a))
    s = s.replace(a, b)


sub('#include "../frame/include/frame68.h"\n#define V ((volatile struct Frame68Info *)SYSAI_FRAME68_ADDRESS)\n#define W_SAVED ((u8 *)(BIG_KVA+BIG_SINK))\n#define W_BYTES 0x10000u\n#define W_TEXT ((char *)(BIG_KVA+BIG_SINK+BIG_SINK_BYTES-W_BYTES))\n',
    '/* nucleo2: the screen copy, the picture of Inicio and the text are the AI\'s own memory (ia.c, w_memory). */\n#define W_SAVED (S->wsaved)\n#define W_BYTES 0x10000u\n#define W_TEXT (S->wtext)\n#define IA_PICTURE_VA ((u64)S->wpicture)\n')
sub('#define WP ((struct WinPtr *)(BIG_KVA+0xf0000ull))', '#define WP (S->wptr)')
sub('struct WinPtr *p=WP;u64 mx=*(volatile u64 *)0x61448,my=*(volatile u64 *)0x61450;int64_t dx=(int64_t)(mx-p->mx),dy=(int64_t)(my-p->my);p->mx=mx;p->my=my;\n if(dx||dy){int64_t nx=(int64_t)p->x+dx,ny=(int64_t)p->y-dy;if(nx<0)nx=0;if(ny<0)ny=0;if(nx>=V->width)nx=V->width-1;if(ny>=V->height)ny=V->height-1;w_ptr_hide();p->x=(u32)nx;p->y=(u32)ny;w_ptr_show();}\n u32 b=*(volatile u32 *)0x6141c,',
    'struct WinPtr *p=WP;if(!MOUSE||!MOUSE->ready)return 0;s32 dx=MOUSE->x-(s32)p->x,dy=MOUSE->y-(s32)p->y;\n if(dx||dy){s32 nx=MOUSE->x,ny=MOUSE->y;if(nx<0)nx=0;if(ny<0)ny=0;if(nx>=(s32)V->width)nx=(s32)V->width-1;if(ny>=(s32)V->height)ny=(s32)V->height-1;w_ptr_hide();p->x=(u32)nx;p->y=(u32)ny;w_ptr_show();}\n u32 b=MOUSE->buttons,')
sub(' if(!V->ready||V->magic!=SYSAI_FRAME68_MAGIC){text("IA: sin pantalla grafica' + BS + 'n");return;}\n if((u64)V->pitch*V->height>BIG_SINK_BYTES-W_BYTES){text("IA: pantalla demasiado grande' + BS + 'n");return;}\n *(volatile u32 *)IA_SILENT_VA=1;',
    ' if(!w_memory()){text("IA: sin pantalla grafica o sin memoria' + BS + 'n");return;}\n S->silent=1;')
sub('struct WinPtr *p=WP;memset(p,0,sizeof(*p));p->x=V->width/2;p->y=V->height/2;p->mx=*(volatile u64 *)0x61448;p->my=*(volatile u64 *)0x61450;p->buttons=*(volatile u32 *)0x6141c;\n volatile u32 *head=(void *)0x6101c,*tail=(void *)0x61020;const volatile u8 *ring=(void *)0x61100;*tail=*head;\n S->wmode=from==WIN_INICIO&&V->bpp==32&&(u64)V->pitch*V->height<=IA_PICTURE_BYTES&&*(volatile u32 *)IA_PICTURE_STATE_VA!=PICTURE_NONE;\n w_screen(0);\n if(S->wmode){if(*(volatile u32 *)IA_PICTURE_STATE_VA==PICTURE_DIRTY)sc_clean();sc_restore(0,0,V->width,V->height);}',
    'struct WinPtr *p=WP;memset(p,0,sizeof(*p));p->x=MOUSE&&MOUSE->ready?(u32)MOUSE->x:V->width/2;p->y=MOUSE&&MOUSE->ready?(u32)MOUSE->y:V->height/2;p->buttons=MOUSE?MOUSE->buttons:0;\n scan_drop();S->wtecla=0;\n /* From Inicio the screen is the picture: the interface has just drawn it with its box empty. */\n S->wmode=from==WIN_INICIO;\n w_screen(0);\n if(S->wmode)move(S->wpicture,S->wsaved,(u64)V->pitch*V->height);')
sub(' if(from==WIN_INICIO&&S->loaded){volatile char *w=(volatile char *)IA_QUESTION_VA;u32 k=0;for(;k+1<IA_QUESTION_BYTES&&w[k];k++)q[k]=w[k];q[k]=0;w[0]=0;if(k)w_ask(q);q[0]=0;*tail=*head;}',
    ' if(from==WIN_INICIO&&S->loaded){u32 k=0;for(;k<200&&SRV.pregunta[k];k++)q[k]=SRV.pregunta[k];q[k]=0;SRV.pregunta[0]=0;if(k)w_ask(q);q[0]=0;scan_drop();}')
sub('  u64 now=CLOCK;if(now!=seen){seen=now;LET_IN(((void(*)(u32,u64))FRAME_ENTRY)(13,0));}\n  int leave=w_mouse();\n  while(*tail!=*head){\n   u8 k=ring[*tail];*tail=(*tail+1)&63;',
    '  (void)seen;\n  int leave=w_mouse();\n  for(int kk;(kk=scan_next())>=0;){\n   u8 k=(u8)kk;')
sub('w_ask(q);n=0;q[0]=0;*tail=*head;break;', 'w_ask(q);n=0;q[0]=0;scan_drop();break;')
a = s.index(' w_screen(1);S->wmode=0;*(volatile u32 *)IA_SILENT_VA=0;*tail=*head;')
b = s.index('\n}', a)
s = s[:a] + ''' w_screen(1);S->wmode=0;S->silent=0;keys_forget();
 /* Which function key closed it (set 1): the caller acts on it (F4 opens the lamas). A program the AI was
  * asked to open opens now (ia/herramientas.h, after_launch). */
 S->wtecla=fkey;
 after_launch();''' + s[b:]
s = s.replace('(IA_SILENT_VA)', '(S->silent)')
bad = [l for l in s.splitlines() if '0x61' in l or 'FRAME' in l or 'UIP' in l or 'IA_SILENT' in l or 'BIG_' in l]
assert not bad, bad
(R / 'modulos/ia/ventana.h').write_text(s, encoding='latin-1')
print('ventana.h ok')
