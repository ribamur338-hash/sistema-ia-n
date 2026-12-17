/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* A patch: only the modules that changed, against one exact installed pack (servicio/parche.py).
 * Same rules as a whole pack: signed with the maintenance key, only from a line typed at the
 * keyboard, read back after writing. The result has the layout build_web5.py writes. */
#define PATCH_MAGIC 0x3154504941535953ull /* "SYSAIPT1" */
/* The sink's 8 MiB (2026-11-12, JS.BIN with TLS no longer fits 1 MiB): the patch up to 4 MiB, then the installed
 * pack, the new one, and the read-backs. */
#define PATCH_MAX 0x3F0000u
#define PATCH_OLD (STAGE+0x400000u)
#define PATCH_NEW (STAGE+0x500000u)
#define READ_BACK (STAGE+0x600000u)
#define READ_BACK_BYTES 0x200000u
#define PACK_ROOM (PACK_MAX-4096u) /* The last page of the pack area is the AI's status page. */
_Static_assert(PATCH_MAX+32<=0x400000u&&PACK_MAX<=0x100000u&&0x600000u+READ_BACK_BYTES<=BIG_SINK_BYTES,"patch, base, result and read-back do not overlap");
struct PatchHeader {u64 magic;u32 bytes,base_fnv,count,reserved[11];};
_Static_assert(sizeof(struct PatchHeader)==64,"same header size as a pack");
/* A module sent as its differences with the installed one (servicio/parche.py, delta): "C" + old offset +
 * length copies, "A" + length + bytes adds. The marker below is also how the Lenovo knows this DISCO.MOD
 * understands them. 0 when it does not fit or does not add up. */
#define DELTA_MAGIC 0x314c444941535953ull /* "SYSAIDL1" */
static u32 le32(const u8 *p){return (u32)p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24;}
static int is_delta(const u8 *p,u32 n){return n>=12&&*(const u64 *)p==DELTA_MAGIC;}
static u32 undelta(const u8 *old,u32 olen,const u8 *d,u32 dlen,u8 *out,u64 cap){
 u32 size=le32(d+8),p=12,w=0;if(size>cap)return 0;
 while(p<dlen){u8 op=d[p];
  if(op=='C'&&p+9<=dlen){u32 o=le32(d+p+1),n=le32(d+p+5);p+=9;if(o>olen||n>olen-o||n>size-w)return 0;move(out+w,old+o,n);w+=n;}
  else if(op=='A'&&p+5<=dlen){u32 n=le32(d+p+1);p+=5;if(n>dlen-p||n>size-w)return 0;move(out+w,d+p,n);p+=n;w+=n;}
  else return 0;}
 return w==size?size:0;
}
static u32 pack_fnv(const u8 *body,u32 n){u32 v=2166136261u;for(u32 i=0;i<n;i++){v^=body[i];v*=16777619u;}return v;}
static int name_same(const char *a,const char *b){for(u32 i=0;i<12;i++){if(a[i]!=b[i])return 0;if(!a[i])break;}return 1;}
static void name_show(const char *n){char t[13];move(t,n,12);t[12]=0;text(t);}
#define BAD(msg) do{text(msg);text(" No se ha cambiado nada\n");return;}while(0)
/* The browser's engine (JS.BIN: JavaScript, layout with CSS, pictures) may come inside a patch since 2026-11-12.
 * It goes to its own place in the system area (js/jsmapa.h), whole, with the same checks JSCARGA.BIN makes when
 * it reads it, and is read back after writing. */
#include "../js/jsmapa.h"
static int is_js(const char *n){return name_same(n,"JS.BIN");}
static int js_ok(const u8 *p,u32 n){
 if(n<512)return 0;const struct JsHead *h=(const void *)p;u64 image=(u64)h->code_bytes+h->data_bytes;
 if(h->magic!=JS_MAGIC||!h->code_bytes||image>JS_CODE_MAX||h->data_bytes+(u64)h->bss_bytes>JS_DATA_MAX||image+512>JS_DISK_MAX||n!=512+image)return 0;
 return pack_fnv(p+512,(u32)image)==h->fnv;
}
static int js_write(struct Disk *d,const u8 *data,u32 bytes){
 u32 sectors=(bytes+511)/512;if(!sectors||(u64)sectors*512>JS_DISK_MAX)return 0;
 for(u32 i=0;i<sectors;i+=512){u32 c=sectors-i>512?512:sectors-i;if(!io(d->port,(void *)(data+i*512ull),0x35,JS_LBA+i,c,c*512,1))return 0;}
 if(!io(d->port,0,0xea,0,0,0,0))return 0;
 /* Read back in pieces of the read-back room. */
 for(u32 s=0;s<sectors;s+=READ_BACK_BYTES/512){u32 c=sectors-s>READ_BACK_BYTES/512?READ_BACK_BYTES/512:sectors-s;if(!blk(d,READ_BACK,JS_LBA+s,c,0))return 0;
  u32 from=s*512,to=from+c*512>bytes?bytes:from+c*512;for(u32 i=from;i<to;i++)if(READ_BACK[i-from]!=data[i])return 0;}
 return 1;
}
static int backup_now(struct Disk *d,u32 bytes); /* copias.h */
static void cmd_patch(struct Disk *d,const char *a,u64 total){
 u32 bytes=(u32)total-32;const struct PatchHeader *p=(const void *)STAGE;const struct PackEntry *c=(const void *)(STAGE+64);
 if(p->bytes!=bytes||!p->count||p->count>32||64ull+20ull*p->count>bytes)BAD("Cambios en espera danados.");
 for(u32 i=0;i<p->count;i++)if(c[i].offset>bytes||c[i].bytes>bytes-c[i].offset)BAD("Cambios en espera danados.");
 u32 js=~0u;for(u32 i=0;i<p->count;i++)if(is_js(c[i].name)){if(js!=~0u||!js_ok(STAGE+c[i].offset,c[i].bytes))BAD("El motor del navegador (JS.BIN) en espera esta danado.");js=i;}
 u8 key[32];if(!key_read(d,key))BAD("Este sistema no tiene clave de servicio.");
 struct Hmac m;u8 tag[32];hmac_init(&m,key);hmac_add(&m,"PTC",3);hmac_add(&m,STAGE,bytes);hmac_end(&m,tag);zero(key,32);
 if(!tag_same(tag,STAGE+bytes))BAD("FIRMA NO VALIDA.");
 /* The installed pack: the patch only fits the exact one it was made from. */
 if(!blk(d,PATCH_OLD,PACK_LBA,PACK_SECTORS,0))BAD("Error de lectura.");
 const struct PackHeader *o=(const void *)PATCH_OLD;const struct PackEntry *oe=(const void *)(PATCH_OLD+64);
 if(o->magic!=BIG_MAGIC||o->bytes<64||o->bytes>PACK_MAX||o->count>32||pack_fnv(PATCH_OLD+64,o->bytes-64)!=o->fnv)BAD("El paquete instalado esta danado.");
 if(o->fnv!=p->base_fnv)BAD("Estos cambios son para otra version de los modulos.");
 /* Old entries in their order, replaced where the patch says; new ones after them. */
 u32 n=o->count;for(u32 i=0;i<p->count;i++){if(i==js)continue;u32 known=0;for(u32 k=0;k<o->count;k++)if(name_same(oe[k].name,c[i].name))known=1;if(!known)n++;}
 if(n>32)BAD("Demasiados modulos.");
 u64 at=(64ull+20ull*n+63)&~63ull;struct PackHeader *h=(void *)PATCH_NEW;struct PackEntry *e=(void *)(PATCH_NEW+64);zero(PATCH_NEW,at);
 u32 w=0;
 for(u32 k=0;k<o->count+p->count;k++){
  const u8 *src;u32 len;const char *name;
  if(k<o->count){name=oe[k].name;src=PATCH_OLD+oe[k].offset;len=oe[k].bytes;if(oe[k].offset>o->bytes||len>o->bytes-oe[k].offset)BAD("El paquete instalado esta danado.");
   for(u32 i=0;i<p->count;i++)if(name_same(name,c[i].name)){
    /* Sent as differences: rebuilt from the installed module straight into its place in the new pack. */
    if(is_delta(STAGE+c[i].offset,c[i].bytes)){u64 room=at<PACK_ROOM?PACK_ROOM-at:0;len=undelta(src,len,STAGE+c[i].offset,c[i].bytes,PATCH_NEW+at,room);if(!len)BAD("Cambios en espera danados.");src=PATCH_NEW+at;}
    else{src=STAGE+c[i].offset;len=c[i].bytes;}break;}}
  else{if(k-o->count==js)continue;const struct PackEntry *x=&c[k-o->count];u32 known=0;for(u32 i=0;i<o->count;i++)if(name_same(oe[i].name,x->name))known=1;if(known)continue;name=x->name;src=STAGE+x->offset;len=x->bytes;}
  u64 padded=(len+63ull)&~63ull;if(at+padded>PACK_ROOM)BAD("Los modulos no caben.");
  move(e[w].name,name,12);e[w].offset=(u32)at;e[w].bytes=len;w++;
  if(src!=PATCH_NEW+at){zero(PATCH_NEW+at,padded);move(PATCH_NEW+at,src,len);}else zero(PATCH_NEW+at+len,padded-len);at+=padded;
 }
 h->magic=BIG_MAGIC;h->bytes=(u32)at;h->count=w;zero(h->reserved,sizeof(h->reserved));h->fnv=pack_fnv(PATCH_NEW+64,(u32)at-64);
 if(!has_entry(PATCH_NEW,"DISCO.MOD")||!has_entry(PATCH_NEW,"NAV.BIN"))BAD("Al paquete le faltarian modulos basicos.");
 text("Firma correcta. Cambian:\n");for(u32 i=0;i<p->count;i++){text("  ");name_show(c[i].name);put(' ');size(c[i].bytes);if(is_delta(STAGE+c[i].offset,c[i].bytes))text(" (solo las diferencias)");if(i==js)text(" (motor del navegador)");put('\n');}
 if(!same(a,"SI")){text("Para instalarlos escribe: disco aplicar SI\n");return;}
 if(!backup_now(d,o->bytes))BAD("No se pudo guardar la copia de seguridad.");
 if(!pack_write(d,PATCH_NEW,(u32)at)){text("ERROR de escritura. Puede hacer falta el USB de modulos\n");return;}
 u8 *back=READ_BACK;if(!blk(d,back,PACK_LBA,(u32)((at+511)/512),0)){text("ERROR de lectura. Puede hacer falta el USB de modulos\n");return;}
 for(u32 i=0;i<(u32)at;i++)if(back[i]!=PATCH_NEW[i]){text("ERROR: lo grabado no coincide. Hace falta el USB de modulos\n");return;}
 if(js!=~0u){if(!js_write(d,STAGE+c[js].offset,c[js].bytes)){text("ERROR grabando el motor del navegador. El navegador seguira sin el; puede hacer falta el USB\n");return;}text("Motor del navegador instalado y verificado\n");}
 text("Modulos instalados y verificados. Reinicia para usarlos\n");
}
