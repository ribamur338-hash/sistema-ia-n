/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Linked only into the dedicated QEMU diagnostic image. Same query/decoder.
 * Fault injection is a register Reader substitute; never writes real CMOS.
 */
struct Fixture482 {u8 reg[128];u32 mode,reads,tests,passed;};
_Static_assert(sizeof(struct Fixture482)<=256,"UTC fixture tail");
static volatile struct Fixture482 *fixture(void){return (void *)(SYSAI_UTC482_ADDRESS+256);}
static u8 fake_read(u8 reg){volatile struct Fixture482 *f=fixture();
 if(f->mode==1)return 255;
 if(f->mode==2&&reg==0x0a)return 0xa6;
 if(f->mode==3&&reg==0){return (++f->reads)&1?0x01:0x02;}
 if(f->mode==4&&reg==0x0a&&f->reads++<8)return 0xa6;
 return f->reg[reg];
}
static void base(void){volatile struct Fixture482 *f=fixture();zero(f->reg,128);f->mode=f->reads=0;f->reg[0x0a]=0x26;f->reg[0x0b]=2;f->reg[0x0d]=128;f->reg[0x32]=0x20;f->reg[9]=0x24;f->reg[8]=2;f->reg[7]=0x29;f->reg[4]=0x23;f->reg[2]=0x59;f->reg[0]=0x58;}
static void verdict(Output o,const char *name,int ok){volatile struct Fixture482 *f=fixture();f->tests++;if(ok)f->passed++;text(o,"UTC TEST ");text(o,name);text(o,ok?" PASS\n":" FAIL\n");}
static void good(Output o,const char *name,u64 epoch,u32 hour,u32 flags){
 struct Utc482Time v;int ok=read_into(&v,fake_read);
 verdict(o,name,ok&&info()->state==U482_VALID&&info()->error==0&&v.unix_seconds==epoch&&v.hour==hour&&info()->flags==flags&&v.reserved==0);
}
static void bad(Output o,const char *name,u32 error){
 struct Utc482Time v;for(u32 i=0;i<sizeof(v);i++)((u8 *)&v)[i]=0xa5;int ok=read_into(&v,fake_read),unchanged=1,empty=1;
 for(u32 i=0;i<sizeof(v);i++){if(((u8 *)&v)[i]!=0xa5)unchanged=0;if(((const volatile u8 *)&info()->value)[i])empty=0;}
 verdict(o,name,!ok&&info()->state==U482_INVALID&&info()->error==error&&!info()->flags&&unchanged&&empty);
}
static void utc482_tests(Output o){
 volatile struct Fixture482 *f=fixture();zero(f,sizeof(*f));
 base();good(o,"bcd24_leap_2024",1709251198ull,23,13);
 base();f->reg[0x0b]=0;f->reg[4]=0x12;good(o,"bcd12_midnight",1709168398ull,0,15);
 base();f->reg[0x0b]=0;f->reg[4]=0x92;good(o,"bcd12_noon",1709211598ull,12,15);
 base();f->reg[0x0b]=0;f->reg[4]=0x12;good(o,"bcd12_am",1709168398ull,0,15);
 base();f->reg[0x0b]=0;f->reg[4]=0x92;good(o,"bcd12_pm",1709211598ull,12,15);
 base();f->reg[0x0b]=6;f->reg[0x32]=20;f->reg[9]=24;f->reg[7]=29;f->reg[4]=23;f->reg[2]=59;f->reg[0]=58;good(o,"binary24",1709251198ull,23,12);
 base();f->reg[0x0b]=4;f->reg[0x32]=20;f->reg[9]=24;f->reg[7]=29;f->reg[4]=128|12;f->reg[2]=59;f->reg[0]=58;good(o,"binary12_pm",1709211598ull,12,14);
 base();f->reg[0x32]=0x19;f->reg[9]=0x70;f->reg[8]=1;f->reg[7]=1;f->reg[4]=f->reg[2]=f->reg[0]=0;good(o,"unix_epoch_zero",0,0,13);verdict(o,"weekday_iso_thursday",info()->value.weekday==4);
 base();f->reg[9]=0x38;f->reg[8]=1;f->reg[7]=0x19;f->reg[4]=3;f->reg[2]=0x14;f->reg[0]=8;good(o,"unix_2038_unsigned64",2147483648ull,3,13);
 base();f->reg[9]=0;f->reg[4]=f->reg[2]=f->reg[0]=0;good(o,"leap_2000",951782400ull,0,13);
 base();f->reg[0x32]=0x21;f->reg[9]=0;bad(o,"not_leap_2100",U482_DATE);
 base();f->reg[8]=4;f->reg[7]=0x31;bad(o,"april_31",U482_DATE);
 base();f->reg[8]=0;bad(o,"month_zero",U482_DATE);
 base();f->reg[8]=0x13;bad(o,"month_13",U482_DATE);
 base();f->reg[7]=0;bad(o,"day_zero",U482_DATE);
 base();f->reg[0]=0x60;bad(o,"second_60",U482_DATE);
 base();f->reg[2]=0x60;bad(o,"minute_60",U482_DATE);
 base();f->reg[4]=0x24;bad(o,"hour24_invalid",U482_DATE);
 base();f->reg[4]=0x83;bad(o,"pm_in_24hour",U482_DATE);
 base();f->reg[0x0b]=0;f->reg[4]=0;bad(o,"hour12_zero",U482_DATE);
 base();f->reg[0]=0x1a;bad(o,"invalid_bcd_nibble",U482_BCD);
 base();f->reg[0x32]=0;bad(o,"century_missing_no_pivot",U482_CENTURY);
 base();f->reg[0x32]=255;bad(o,"century_invalid",U482_CENTURY);
 base();f->reg[0x32]=0x19;f->reg[9]=0x69;bad(o,"before_unix_epoch",U482_DATE);
 base();f->reg[0x0d]=0;bad(o,"battery_invalid",U482_BATTERY);
 base();f->reg[0x0b]|=128;bad(o,"set_inhibits_clock",U482_STOPPED);
 base();f->reg[0x0a]=0x66;bad(o,"divider_stopped",U482_STOPPED);
 base();f->reg[0x0b]|=1;bad(o,"dst_not_utc_profile",U482_FORMAT);
 base();f->mode=1;bad(o,"absent_ff_bus",U482_UIP);
 base();f->mode=2;bad(o,"uip_stuck_bounded",U482_UIP);verdict(o,"retry_limit_four",info()->retries==4);
 base();f->mode=3;bad(o,"incoherent_snapshots",U482_UNSTABLE);
 base();f->mode=4;good(o,"uip_transient_recovers",1709251198ull,23,13);
 base();int ok=read_into((void *)0x9d000,fake_read);verdict(o,"guard_pointer_rejected",!ok&&info()->error==U482_POINTER);
 base();ok=read_into((void *)&info()->value,fake_read);verdict(o,"own_metadata_pointer_rejected",!ok&&info()->error==U482_POINTER);
 base();good(o,"valid_after_errors",1709251198ull,23,13);
 text(o,"UTC TEST TOTAL ");number(o,f->passed,1);o('/');number(o,f->tests,1);o('\n');
}
