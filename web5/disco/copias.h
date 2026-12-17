/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Backups on the HP itself (user, 2026-11-13: "hay que preparar en el HP un sistema de copias de seguridad").
 * Before anything is installed, the modules and the browser's engine that are working now go to the data partition,
 * Copias/, each one signed with the maintenance key (the data partition can be written by other programs, the AI
 * among them: only what DISCO.MOD itself saved can come back). "disco restaurar SI" puts them back and keeps what
 * was installed in their place, so a restore can be undone the same way. One generation; the USB keeps older ones. */
#define COPIA_PACK "Copias/modulos_anteriores.bin"
#define COPIA_JS "Copias/motor_anterior.bin"
#define COPIA_TAG "CPY"
static void copy_tag(const u8 *key,const u8 *data,u32 n,u8 *tag){struct Hmac m;hmac_init(&m,key);hmac_add(&m,COPIA_TAG,3);hmac_add(&m,data,n);hmac_end(&m,tag);}
/* data has room for 32 more bytes after n: the signature goes there for the write. */
static int copy_save(struct Disk *d,const u8 *key,const char *name,u8 *data,u32 n){copy_tag(key,data,n,data+n);int ok=fs_write(d,name,data,n+32ull);zero(data+n,32);return ok;}
/* The installed pack, checked, into buf; its size, 0 if it is not a sound pack. */
static u32 installed_pack(struct Disk *d,u8 *buf){
 if(!blk(d,buf,PACK_LBA,PACK_SECTORS,0))return 0;const struct PackHeader *h=(const void *)buf;
 if(h->magic!=BIG_MAGIC||h->bytes<64||h->bytes>PACK_ROOM||h->count>32||pack_fnv(buf+64,h->bytes-64)!=h->fnv)return 0;return h->bytes;
}
/* The installed engine into buf (room: room bytes); its size, 0 if there is none or it is not sound. */
static u32 installed_js(struct Disk *d,u8 *buf,u32 room){
 if(!blk(d,buf,JS_LBA,1,0))return 0;const struct JsHead *h=(const void *)buf;u64 n=512ull+h->code_bytes+h->data_bytes;
 if(h->magic!=JS_MAGIC||n>room-32||n>JS_DISK_MAX)return 0;if(!blk(d,buf,JS_LBA,(u32)((n+511)/512),0))return 0;return js_ok(buf,(u32)n)?(u32)n:0;
}
/* Saves what is installed now: the pack (already read into PATCH_OLD with its size, or 0 to read it there) and the
 * engine (read into READ_BACK). 0 if nothing could be kept: then nothing is installed either. */
static int backup_now(struct Disk *d,u32 bytes){
 u8 key[32];if(!key_read(d,key)){text("Copia: este sistema no tiene clave de servicio\n");return 0;}
 if(!bytes)bytes=installed_pack(d,PATCH_OLD);
 if(!bytes){zero(key,32);text("Copia: el paquete instalado no se puede leer\n");return 0;}
 if(!copy_save(d,key,COPIA_PACK,PATCH_OLD,bytes)){zero(key,32);return 0;}
 text("Copia de seguridad de los modulos actuales: ");size(bytes);put('\n');
 u32 n=installed_js(d,READ_BACK,READ_BACK_BYTES);
 if(n){if(!copy_save(d,key,COPIA_JS,READ_BACK,n)){zero(key,32);return 0;}text("Copia de seguridad del motor del navegador: ");size(n);put('\n');}
 zero(key,32);return 1;
}
/* A saved copy into buf, checked against its signature; its size without the signature, 0 if absent or not ours. */
static u32 copy_load(struct Disk *d,const u8 *key,const char *name,u8 *buf,u32 room){
 u32 k=dir_find(name);if(k==MAX_FILES||DIR[k].bytes<64+32||DIR[k].bytes>room)return 0;u32 n=(u32)DIR[k].bytes-32;
 if(!blk(d,buf,DIR[k].lba,(u32)((DIR[k].bytes+511)/512),0))return 0;u8 tag[32];copy_tag(key,buf,n,tag);return tag_same(tag,buf+n)?n:0;
}
static void cmd_restore(struct Disk *d,const char *a){
 u8 key[32];if(!key_read(d,key))BAD("Este sistema no tiene clave de servicio.");
 /* The copies: the pack where a patch builds its result, the engine at the start of the sink. */
 u32 pn=copy_load(d,key,COPIA_PACK,PATCH_NEW,PACK_MAX+32);
 if(!pn){zero(key,32);BAD(dir_find(COPIA_PACK)==MAX_FILES?"No hay copia de seguridad.":"La copia de seguridad esta danada o no es de este sistema.");}
 const struct PackHeader *h=(const void *)PATCH_NEW;
 if(h->magic!=BIG_MAGIC||h->bytes!=pn||h->count>32||pack_fnv(PATCH_NEW+64,pn-64)!=h->fnv||!has_entry(PATCH_NEW,"DISCO.MOD")||!has_entry(PATCH_NEW,"NAV.BIN")){zero(key,32);BAD("La copia de seguridad esta danada.");}
 u32 jn=copy_load(d,key,COPIA_JS,STAGE,PATCH_MAX+32);if(jn&&!js_ok(STAGE,jn))jn=0;
 text("Copia de seguridad: ");num(h->count);text(" modulos, ");size(pn);if(jn){text(", y el motor del navegador, ");size(jn);}put('\n');
 const struct PackEntry *e=(const void *)(PATCH_NEW+64);text("Modulos:");for(u32 i=0;i<h->count;i++){put(' ');name_show(e[i].name);}put('\n');
 if(!same(a,"SI")){zero(key,32);text("Para volver a ella escribe: disco restaurar SI\n");return;}
 /* What is installed now takes the copy's place, so this can be undone the same way. */
 u32 cur=installed_pack(d,PATCH_OLD);
 if(cur){if(!copy_save(d,key,COPIA_PACK,PATCH_OLD,cur)){zero(key,32);BAD("No se pudo guardar lo actual.");}
  u32 cj=jn?installed_js(d,READ_BACK,READ_BACK_BYTES):0;if(cj&&!copy_save(d,key,COPIA_JS,READ_BACK,cj)){zero(key,32);BAD("No se pudo guardar lo actual.");}}
 zero(key,32);
 if(!pack_write(d,PATCH_NEW,pn)){text("ERROR de escritura. Puede hacer falta el USB de modulos\n");return;}
 if(!blk(d,READ_BACK,PACK_LBA,(pn+511)/512,0)){text("ERROR de lectura. Puede hacer falta el USB de modulos\n");return;}
 for(u32 i=0;i<pn;i++)if(READ_BACK[i]!=PATCH_NEW[i]){text("ERROR: lo grabado no coincide. Hace falta el USB de modulos\n");return;}
 if(jn){if(!js_write(d,STAGE,jn)){text("ERROR grabando el motor del navegador; puede hacer falta el USB\n");return;}text("Motor del navegador restaurado y verificado\n");}
 text("Modulos restaurados y verificados. Reinicia para usarlos\n");
}
