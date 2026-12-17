/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Dates and the time of Spain, for the reminders: shared by IA.MOD and MONDAT.BIN, no globals.
 * Minutes since 1970-01-01 00:00 UTC. Peninsular time: UTC+1, and UTC+2 from the last Sunday of March
 * at 01:00 UTC to the last Sunday of October at 01:00 UTC. */
#ifndef SYSAI_HORA_H
#define SYSAI_HORA_H
#include <stdint.h>
/* Days since 1970-01-01 of a civil date (H. Hinnant's days_from_civil). */
static int64_t hd_days(int64_t y,uint32_t m,uint32_t d){
 y-=m<=2;int64_t era=(y>=0?y:y-399)/400;uint32_t yoe=(uint32_t)(y-era*400);
 uint32_t doy=(153*(m>2?m-3:m+9)+2)/5+d-1,doe=yoe*365+yoe/4-yoe/100+doy;
 return era*146097+(int64_t)doe-719468;
}
static uint32_t hd_last_sunday(int64_t y,uint32_t m){int64_t d=hd_days(y,m,31);uint32_t wd=(uint32_t)((d+4)%7);return 31-wd;}
/* Minutes to add to UTC for Spain at the UTC minute t of year y. */
static uint32_t hd_offset(int64_t t,int64_t y){
 int64_t a=hd_days(y,3,hd_last_sunday(y,3))*1440+60,b=hd_days(y,10,hd_last_sunday(y,10))*1440+60;
 return t>=a&&t<b?120:60;
}
/* A local date and time of Spain to UTC minutes. */
static int64_t hd_local_to_utc(int64_t y,uint32_t mo,uint32_t d,uint32_t h,uint32_t mi){
 int64_t local=hd_days(y,mo,d)*1440+h*60+mi;return local-hd_offset(local-60,y);
}
/* UTC minutes to the local civil date and time of Spain (C. days_to_civil). */
static void hd_local(int64_t t,int64_t y_hint,uint32_t *y,uint32_t *mo,uint32_t *d,uint32_t *h,uint32_t *mi){
 t+=hd_offset(t,y_hint);int64_t z=t/1440+719468;uint32_t m=(uint32_t)(t%1440);*h=m/60;*mi=m%60;
 int64_t era=(z>=0?z:z-146096)/146097;uint32_t doe=(uint32_t)(z-era*146097),yoe=(doe-doe/1460+doe/36524-doe/146096)/365;
 int64_t yy=(int64_t)yoe+era*400;uint32_t doy=doe-(365*yoe+yoe/4-yoe/100),mp=(5*doy+2)/153;
 *d=doy-(153*mp+2)/5+1;*mo=mp<10?mp+3:mp-9;*y=(uint32_t)(yy+(*mo<=2));
}
#endif
