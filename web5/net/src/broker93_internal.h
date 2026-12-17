/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* These interfaces consume data, not rights: permission86 remains authoritative. */
static u32 appname93(const char *s){u32 n=0;for(;s[n]&&n<9;n++)if(!((s[n]>='A'&&s[n]<='Z')||(s[n]>='0'&&s[n]<='9')||s[n]=='_'||s[n]=='-'))return 0;return n&&n<=8&&!s[n];}
static u32 number93(const char **p,u32 *n){u32 v=0,d=0;while(**p>='0'&&**p<='9'){if(++d>10||v>429496729u||(v==429496729u&&**p>'5'))return 0;v=v*10+(u32)(*(*p)++-'0');}if(!d)return 0;*n=v;return 1;}
static u32 parse93(const char *s,u32 *slot,u32 *id,u32 *rev,u32 *gen,u32 key){
 if((s[0]<'1'||s[0]>'4')||s[1]!=':')return 0;*slot=(u32)(s[0]-'1');s+=2;
 if(!number93(&s,id)||*s++!=':'||!number93(&s,rev)||*s++!=':'||!number93(&s,gen))return 0;
 if(key)return *s==':'&&(u8)s[1]>=32&&(u8)s[1]<=126&&s[1]!='|'&&!s[2];return !*s;
}
static volatile struct Control93 *target93(const char *arg,u32 key){
 u32 slot,id,rev,gen;if(!parse93(arg,&slot,&id,&rev,&gen,key))return 0;volatile struct Gfx75 *g=app76(slot);
 if(!g||!g->active||g->generation!=gen||g->controls.magic!=GUI93_MAGIC||g->controls.sequence!=rev||g->controls.count>CONTROL96_LIMIT)return 0;
 for(u32 i=0;i<g->controls.count;i++)if(items96(g)[i].id==id)return &items96(g)[i];return 0;
}
static void page96(u32 slot,u32 offset){
 volatile struct Gfx75 *g=app76(slot);if(!g||!g->active||g->controls.magic!=GUI93_MAGIC||(offset>=g->controls.count&&offset)){say85("Invalid control page");return;}
 u32 end=offset+3;if(end>g->controls.count)end=g->controls.count;
 say85("G96 s=");n85(slot+1);say85(" g=");n85(g->generation);say85(" r=");n85(g->controls.sequence);say85(" n=");n85(g->controls.count);say85(" o=");n85(offset);say85(" x=");n85(end<g->controls.count?end:0);
 for(u32 i=offset;i<end;i++){volatile struct Control93 *q=&items96(g)[i];say85(";");n85(q->id);say85(",");n85(q->role);say85(",");n85(q->flags);say85(",");n85(q->value);say85(",");for(u32 k=0;k<12&&q->label[k];k++)out85(q->label[k]);}say85(";end");
}
static void controls_receipt93(u32 slot){
 volatile struct Gfx75 *g=app76(slot);if(g&&g->active&&g->controls.version==2){page96(slot,0);return;}say85("GUI slot=");n85(slot+1);
 if(!g||!g->active){say85(" closed");return;}
 say85(" gen=");n85(g->generation);say85(" rev=");n85(g->controls.sequence);say85(" controls=");n85(g->controls.count);
 if(g->controls.magic!=GUI93_MAGIC){say85(" invalid");return;}
 for(u32 i=0;i<g->controls.count&&i<GUI93_MAX;i++){volatile struct Control93 *q=&items96(g)[i];say85("; id=");n85(q->id);say85(" role=");n85(q->role);say85(" flags=");n85(q->flags);say85(" value=");n85(q->value);say85(" label=");for(u32 k=0;k<12&&q->label[k];k++)out85(q->label[k]);}say85(";end");
}
static void catalog93(void){
 u64 api=*(volatile u64 *)COMMAND85_API;
 if(!api){say85("Catalog unavailable");return;}
 ((u32(*)(const char *,char *))api)("dir",(char *)u85()->out);
 u85()->out[0]=0;say85("APPS ");
 u64 count=*(volatile u64 *)0x68040;if(count>256)count=256;
 for(u32 i=0;i<count;i++){const volatile u8 *p=(void *)(0x6b000ull+i*32);if(!p[0])break;
  if(p[0]==0xe5||(p[11]&0x18)||p[8]!='B'||p[9]!='I'||p[10]!='N')continue;
  u32 n=0;while(n<8&&p[n]!=' ')n++;char name[9];for(u32 j=0;j<n;j++)name[j]=(char)p[j];name[n]=0;
  if(appname93(name)){say85(name);say85(" ");}
 }
}

static u32 parsepage96(const char *s,u32 *slot,u32 *offset,u32 *rev,u32 *gen){return parse93(s,slot,offset,rev,gen,0)&&*offset<CONTROL96_LIMIT;}
static u32 listpage96(const char *arg){u32 slot,offset,rev,gen;if(!parsepage96(arg,&slot,&offset,&rev,&gen))return 0;volatile struct Gfx75 *g=app76(slot);if(!g||!g->active||g->generation!=gen||g->controls.magic!=GUI93_MAGIC||g->controls.version!=2||g->controls.sequence!=rev||offset>=g->controls.count)return 0;page96(slot,offset);return 1;}
