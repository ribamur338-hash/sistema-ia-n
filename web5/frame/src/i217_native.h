/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* I217-LM/PCH-LPT. Original implementation from Intel I217 datasheet v2.0:
 * MDIC/EXTCNF_CTRL/FWSM, IEEE PHY page-independent registers (PHY address 2).
 * No NVM, flash, EEPROM or firmware writes. No unconditional PHY reset.
 * PCH_RD/PCH_WR/PCH_DELAY are supplied by the bounded hardware backend or model.
 */
struct PchState {u32 magic,pci,step,error,mdic,extcnf,fwsm,phy_id,bmcr,bmsr,owned,mac_lo,mac_hi,saved_ext;u64 waits,rate;};
_Static_assert(sizeof(struct PchState)<=256,"I217 diagnostics before RX observer");
static int pch_error(volatile struct PchState *p,u32 e){p->error=e;p->extcnf=PCH_RD(0xf00);p->fwsm=PCH_RD(0x5b54);return 0;}
static void pch_release(volatile struct PchState *p){if(p->owned){PCH_WR(0xf00,PCH_RD(0xf00)&~32u);(void)PCH_RD(8);p->owned=0;}}
static int pch_acquire(volatile struct PchState *p){
 for(u32 i=0;i<5000;i++){u32 e=PCH_RD(0xf00);if(!(e&32)&&!(PCH_RD(0x5b54)&1)){PCH_WR(0xf00,e|32);p->owned=1;e=PCH_RD(0xf00);if((e&32)&&!(e&64)&&!(PCH_RD(0x5b54)&1))return 1;pch_release(p);}p->waits++;PCH_DELAY(10);}return pch_error(p,20);
}
static int pch_mdio(volatile struct PchState *p,u32 reg,u16 *value,u32 write){
 if(!p->owned||reg>31)return pch_error(p,21);
 PCH_WR(0x20,(2u<<21)|(reg<<16)|(write?(1u<<26)|*value:2u<<26));
 for(u32 i=0;i<400;i++){PCH_DELAY(5);u32 v=PCH_RD(0x20);p->mdic=v;if(v&(1u<<28)){if((v&(1u<<30))||((v>>16)&31)!=reg||((v>>21)&31)!=2)return pch_error(p,21);if(!write)*value=(u16)v;return 1;}}return pch_error(p,21);
}
static int pch_read_id(volatile struct PchState *p){u16 a=0,b=0;if(!pch_mdio(p,2,&a,0)||!pch_mdio(p,3,&b,0))return 0;p->phy_id=((u32)a<<16)|b;return (p->phy_id&0xfffffff0u)==0x015400a0u?1:pch_error(p,22);}
static int pch_phy(volatile struct PchState *p){
 p->step=3;if(!pch_acquire(p))return 0;u32 ok=0;
 if(!pch_read_id(p))goto out;
 u16 ctl=0,status=0,adv=0,gig=0;
 if(!pch_mdio(p,0,&ctl,0)||!pch_mdio(p,1,&status,0)||!pch_mdio(p,1,&status,0))goto out;
 p->bmcr=ctl;p->bmsr=status;p->step=4;
 if(!pch_mdio(p,4,&adv,0)||!pch_mdio(p,9,&gig,0))goto out;
 u16 want_adv=(u16)((adv&~0xfffu)|0x1e1u),want_gig=(u16)((gig&~0x300u)|0x200u);
 if(want_adv!=adv){adv=want_adv;if(!pch_mdio(p,4,&adv,1))goto out;ctl|=0x200;}
 if(want_gig!=gig){gig=want_gig;if(!pch_mdio(p,9,&gig,1))goto out;ctl|=0x200;}
 if((ctl&0x4c00)||!(ctl&0x1000)||!(status&4))ctl|=0x200;
 ctl=(u16)((ctl&~0xec40u)|0x1000u);
 if(!pch_mdio(p,0,&ctl,1))goto out;p->bmcr=ctl;p->step=5;p->error=0;ok=1;
out:pch_release(p);return (int)ok;
}
