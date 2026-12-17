/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* I217-LM/PCH-LPT. Original implementation from Intel I217 datasheet v2.0:
 * MDIC/EXTCNF_CTRL/FWSM, IEEE PHY page-independent registers (PHY address 2).
 * No NVM, flash, EEPROM or firmware writes. No unconditional PHY reset.
 * PCH_RD/PCH_WR/PCH_DELAY are supplied by the bounded hardware backend or model.
 */
struct PchState {u32 magic,pci,step,error,mdic,extcnf,fwsm,phy_id,bmcr,bmsr,owned,mac_lo,mac_hi,saved_ext;u64 waits,rate,tx_ticks;u32 tx_loops,tx_slot,gcr_before,linked;};
_Static_assert(sizeof(struct PchState)<=256,"I217 diagnostics before RX observer");
static int pch_error(volatile struct PchState *p,u32 e){p->error=e;p->extcnf=PCH_RD(0xf00);p->fwsm=PCH_RD(0x5b54);return 0;}
static void pch_release(volatile struct PchState *p){if(p->owned){PCH_WR(0xf00,PCH_RD(0xf00)&~32u);(void)PCH_RD(8);p->owned=0;}}
static int pch_acquire(volatile struct PchState *p){
 for(u32 i=0;i<5000;i++){u32 e=PCH_RD(0xf00);if(!(e&32)&&!(PCH_RD(0x5b54)&1)){PCH_WR(0xf00,e|32);p->owned=1;e=PCH_RD(0xf00);if((e&32)&&!(e&64)&&!(PCH_RD(0x5b54)&1))return 1;pch_release(p);}p->waits++;PCH_DELAY(10);if(p->error==24)return 0;}return pch_error(p,20);
}
static int pch_mdio_at(volatile struct PchState *p,u32 addr,u32 reg,u16 *value,u32 write){
 if(!p->owned||reg>31)return pch_error(p,21);
 PCH_WR(0x20,(addr<<21)|(reg<<16)|(write?(1u<<26)|*value:2u<<26));
 for(u32 i=0;i<400;i++){PCH_DELAY(5);if(p->error==24)return 0;u32 v=PCH_RD(0x20);p->mdic=v;if(v&(1u<<28)){if((v&(1u<<30))||((v>>16)&31)!=reg||((v>>21)&31)!=addr)return pch_error(p,21);if(!write)*value=(u16)v;return 1;}}return pch_error(p,21);
}
#define pch_mdio(p,reg,value,write) pch_mdio_at(p,2,reg,value,write)
/* Page select lives at PHY address 1, register 31; the page goes in as page*32. */
static int pch_page(volatile struct PchState *p,u32 page){u16 v=(u16)(page<<5);return pch_mdio_at(p,1,31,&v,1);}
static int pch_rmw(volatile struct PchState *p,u32 page,u32 reg,u16 clear,u16 set){u16 v=0;if(!pch_page(p,page)||!pch_mdio_at(p,1,reg,&v,0))return 0;v=(u16)((v&~clear)|set);return pch_mdio_at(p,1,reg,&v,1);}
/* Link-up settings for PCH-LPT: IPGT=8, beacon 8 us, EMI RX_CONFIG=1, PLL clock
 * gate and, at 1000 Mb/s, K1_CLK_REQ. Sets linked to 1 when done, 2 on failure. */
static void pch_link_up(volatile struct PchState *p,u32 gig){
 p->linked=2;PCH_WR(0x410,(PCH_RD(0x410)&~0x3ffu)|8);PCH_WR(0x24,PCH_RD(0x24)|7);
 if(pch_acquire(p)){u16 a=0xb20c,d=1;if(pch_page(p,0)&&pch_mdio(p,0x10,&a,1)&&pch_mdio(p,0x11,&d,1)&&pch_rmw(p,772,28,0x7ff,gig?0xfa:0x3e8)&&(!gig||pch_rmw(p,770,17,0,0x200)))p->linked=1;pch_release(p);}
 /* Transmit is enabled only here, after the link is up, even if a PHY step failed. */
 PCH_WR(0x400,PCH_RD(0x400)|2);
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
