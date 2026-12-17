/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* DISCO.MOD: console commands over the data partition. */
#include "core.h"
#include "hmac.h"
#define PACK_LBA 0x9000ull
#define PACK_SECTORS 1920u
#define PACK_MAX (PACK_SECTORS*512u)
#define ESPERA "modulos.espera"
#define STAGE ((u8 *)(BIG_KVA+BIG_SINK))
_Static_assert(PACK_MAX+512<=BIG_SINK_BYTES/2,"the pack and its read-back fit the buffer");
/* The one write that reaches the system area: only this range, only from a line typed at the
 * keyboard, only for a pack signed with the maintenance key. */
static int pack_write(struct Disk *d,const u8 *data,u32 bytes){
 u32 sectors=(bytes+511)/512;if(!sectors||sectors>PACK_SECTORS)return 0;
 for(u32 i=0;i<sectors;i+=512){u32 c=sectors-i>512?512:sectors-i;if(!io(d->port,(void *)(data+i*512ull),0x35,PACK_LBA+i,c,c*512,1))return 0;}
 return io(d->port,0,0xea,0,0,0,0);
}
static int has_entry(const u8 *pack,const char *name){const struct PackHeader *h=(const void *)pack;const struct PackEntry *e=(const void *)(pack+64);for(u32 i=0;i<h->count;i++,e++){u32 k=0;while(name[k]&&e->name[k]==name[k])k++;if(!name[k]&&(k==12||!e->name[k]))return 1;}return 0;}
#include "parche.h"
#include "copias.h"
static void cmd_apply(struct Disk *d,const char *a){
 u32 k=dir_find(ESPERA);if(k==MAX_FILES){text("No hay modulos en espera\n");return;}
 /* A patch may be up to PATCH_MAX (it can carry JS.BIN); a whole pack only PACK_MAX. */
 u64 total=DIR[k].bytes;if(total<64+32||total>PATCH_MAX+32){text("Archivo en espera no valido\n");return;}
 u32 bytes=(u32)total-32;if(!blk(d,STAGE,DIR[k].lba,(u32)((total+511)/512),0)){text("Error de lectura\n");return;}
 if(*(const u64 *)STAGE==PATCH_MAGIC){cmd_patch(d,a,total);return;}
 if(total>PACK_MAX+32){text("Archivo en espera no valido\n");return;}
 const struct PackHeader *h=(const void *)STAGE;u32 v=2166136261u;for(u32 i=64;i<bytes;i++){v^=STAGE[i];v*=16777619u;}
 if(h->magic!=BIG_MAGIC||h->bytes!=bytes||h->fnv!=v||!h->count||h->count>32){text("Paquete en espera danado. No se ha cambiado nada\n");return;}
 const struct PackEntry *e=(const void *)(STAGE+64);if(64ull+20ull*h->count>bytes){text("Paquete en espera danado. No se ha cambiado nada\n");return;}
 for(u32 i=0;i<h->count;i++)if(e[i].offset>bytes||e[i].bytes>bytes-e[i].offset){text("Paquete en espera danado. No se ha cambiado nada\n");return;}
 /* Without these the next boot could not bring a new pack in over the disk or show a page. */
 if(!has_entry(STAGE,"DISCO.MOD")||!has_entry(STAGE,"NAV.BIN")){text("Al paquete le faltan modulos basicos. No se ha cambiado nada\n");return;}
 u8 key[32];if(!key_read(d,key)){text("Este sistema no tiene clave de servicio\n");return;}
 struct Hmac m;u8 tag[32];hmac_init(&m,key);hmac_add(&m,"PCK",3);hmac_add(&m,STAGE,bytes);hmac_end(&m,tag);zero(key,32);
 if(!tag_same(tag,STAGE+bytes)){text("FIRMA NO VALIDA. No se ha cambiado nada\n");return;}
 text("Firma correcta. Modulos:\n");for(u32 i=0;i<h->count;i++){char n[13];move(n,e[i].name,12);n[12]=0;text("  ");text(n);put(' ');size(e[i].bytes);put('\n');}
 if(!same(a,"SI")){text("Para instalarlos escribe: disco aplicar SI\n");return;}
 if(!backup_now(d,0)){text("No se pudo guardar la copia de seguridad. No se ha cambiado nada\n");return;}
 if(!pack_write(d,STAGE,bytes)){text("ERROR de escritura. Puede hacer falta el USB de modulos\n");return;}
 u8 *back=STAGE+(BIG_SINK_BYTES/2);if(!blk(d,back,PACK_LBA,(bytes+511)/512,0)){text("ERROR de lectura. Puede hacer falta el USB de modulos\n");return;}
 for(u32 i=0;i<bytes;i++)if(back[i]!=STAGE[i]){text("ERROR: lo grabado no coincide. Hace falta el USB de modulos\n");return;}
 text("Modulos instalados y verificados. Reinicia para usarlos\n");
}
static void cmd_info(struct Disk *d,int ok){
 text("Disco: ");size(d->sectors*512);text(" (");num(d->sectors);text(" sectores)\nZona del sistema: 32 MiB, protegida\n");
 if(!ok){text("Datos: sin formato. Usa: disco formatear SI\n");return;}
 u32 files=0;u64 used=0;for(u32 i=0;i<MAX_FILES;i++)if(DIR[i].used){files++;used+=DIR[i].bytes;}
 text("Datos: ");num(files);text(" archivos, ");size(used);text(" usados, ");size((d->sectors-FILES_LBA)*512-used);text(" libres\n");
}
static void cmd_format(struct Disk *d){
 zero(BUF,512*64);for(u32 i=0;i<DIR_SECTORS;i+=64)if(!blk(d,BUF,DIR_LBA+i,64,1)){text("Error de escritura\n");return;}
 struct Super *s=(void *)BUF;s->magic=MAGIC;s->sectors=d->sectors;s->generation=1;if(!blk(d,BUF,DATA_LBA,1,1)){text("Error de escritura\n");return;}text("Disco de datos formateado\n");
}
/* Exercises the padlock and a multi-sector round trip on the real disk. */
static void cmd_test(struct Disk *d){
 u8 mbr[16];if(!blk(d,BUF,0,1,0)){text("Error de lectura\n");return;}move(mbr,BUF,16);
 text("Candado: ");
 int r0=blk(d,BUF,0,1,1),r1=blk(d,BUF,0x103200/512,1,1),r2=blk(d,BUF,DATA_LBA-1,1,1);
 if(r0||r1||r2){text("FALLO, permitio escribir en el sistema\n");return;}text("rechaza escribir en el sistema\n");
 for(u32 i=0;i<BUF_BYTES;i++)BUF[i]=(u8)(i*31+(i>>9));
 if(!fs_write(d,"prueba.bin",BUF,BUF_BYTES))return;u32 k=dir_find("prueba.bin");zero(BUF,BUF_BYTES);
 u64 sectors=BUF_BYTES/512;if(!blk(d,BUF,DIR[k].lba,(u32)sectors,0)){text("Error de lectura\n");return;}
 for(u32 i=0;i<BUF_BYTES;i++)if(BUF[i]!=(u8)(i*31+(i>>9))){text("FALLO: lo leido no coincide\n");return;}
 text("Escritura y lectura de ");size(BUF_BYTES);text(": correctas\n");
 DIR[k].used=0;dir_put(d,k);
 if(!blk(d,BUF,0,1,0)){text("Error de lectura\n");return;}for(u32 i=0;i<16;i++)if(BUF[i]!=mbr[i]){text("FALLO: arranque cambiado\n");return;}text("Sector de arranque: intacto\nPRUEBA CORRECTA\n");
}
__attribute__((used,noinline)) static u64 disco_impl(const char *line){
 const char *a=line;word(&a,"disco");struct Disk d;if(!disk_open(&d))return 1;
 int ok=super_ok(&d);if(ok&&!dir_load(&d)){text("Error leyendo el directorio\n");disk_close(&d);return 1;}
 if(!*a)cmd_info(&d,ok);
 else if(word(&a,"formatear")){if(same(a,"SI"))cmd_format(&d);else text("Esto borra tus archivos. Para confirmar: disco formatear SI\n");}
 else if(!ok)text("Datos sin formato. Usa: disco formatear SI\n");
 else if(word(&a,"ls")){u32 n=0;for(u32 i=0;i<MAX_FILES;i++)if(DIR[i].used){text(DIR[i].name);text("  ");size(DIR[i].bytes);put('\n');n++;}if(!n)text("Sin archivos\n");}
 else if(word(&a,"escribir")){char name[96];u32 n=0;while(*a&&*a!=' '&&n<95)name[n++]=*a++;name[n]=0;while(*a==' ')a++;u32 len=0;while(a[len])len++;if(!n||!len)text("Uso: disco escribir NOMBRE TEXTO\n");else{zero(BUF,512);move(BUF,a,len);if(fs_write(&d,name,BUF,len)){text("Guardado: ");text(name);put('\n');}}}
 else if(word(&a,"leer")){u32 k=dir_find(a);if(k==MAX_FILES)text("No existe\n");else{u64 show=DIR[k].bytes>4096?4096:DIR[k].bytes;if(!show)text("Vacio");else if(blk(&d,BUF,DIR[k].lba,(u32)((show+511)/512),0))for(u32 i=0;i<show;i++)put(BUF[i]>=32||BUF[i]==10?BUF[i]:'.');else text("Error de lectura");put('\n');}}
 else if(word(&a,"borrar")){u32 k=dir_find(a);if(k==MAX_FILES)text("No existe\n");else{DIR[k].used=0;if(dir_put(&d,k))text("Borrado\n");else text("Error de escritura\n");}}
 else if(word(&a,"prueba"))cmd_test(&d);
 else if(word(&a,"aplicar"))cmd_apply(&d,a);
 else if(word(&a,"restaurar"))cmd_restore(&d,a);
 else text("Uso: disco | disco ls | disco escribir N TEXTO | disco leer N | disco borrar N | disco prueba | disco aplicar [SI] | disco restaurar [SI] | disco formatear SI\n");
 disk_close(&d);return 1;
}
__attribute__((naked,section(".text.entry"))) u64 disco_entry(const char *line __attribute__((unused))){__asm__(N45_GATE("disco_impl"));}
