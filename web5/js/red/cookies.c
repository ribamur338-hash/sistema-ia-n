/* Cookies: see cookies.h. */
#include <stdint.h>
#include <string.h>
#include "../jsmapa.h"
#include "red.h"
#include "cookies.h"
typedef uint8_t u8;typedef uint32_t u32;typedef uint64_t u64;
struct Cookie {u32 used,secure,host_only,pad;u64 expires,seq;char domain[120];char path[120];char nv[752];};
_Static_assert(sizeof(struct Cookie)==1024,"cookie record");
struct Jar {u32 magic,pad;u64 seq;struct Cookie c[NET_JAR_COUNT-1];};
_Static_assert(sizeof(struct Jar)<=NET_JAR_COUNT*1024ull,"jar");
#define JAR ((struct Jar *)JS_UVA(NET_JAR_OFF))
#define JAR_MAGIC 0x5241414au
#define JAR_N (NET_JAR_COUNT-1)
u64 red_ms(void);
static u32 slen(const char *s){u32 n=0;while(s[n])n++;return n;}
static char low(char c){return c>='A'&&c<='Z'?(char)(c+32):c;}
static int ieq(const char *a,const char *b,u32 n){for(u32 i=0;i<n;i++)if(low(a[i])!=low(b[i]))return 0;return 1;}
static struct Jar *jar(void){struct Jar *j=JAR;if(j->magic!=JAR_MAGIC){memset(j,0,sizeof(*j));j->magic=JAR_MAGIC;}return j;}
/* host ends in domain at a dot boundary (or is it). */
static int domain_match(const char *host,const char *dom){u32 h=slen(host),d=slen(dom);if(!d||d>h)return 0;if(!ieq(host+h-d,dom,d))return 0;return h==d||host[h-d-1]=='.';}
static int path_match(const char *target,const char *path){u32 p=slen(path);if(strncmp(target,path,p))return 0;return target[p]==0||target[p]=='?'||path[p-1]=='/'||target[p]=='/';}
static void default_path(const char *target,char *out){u32 n=0;while(target[n]&&target[n]!='?')n++;u32 last=0;for(u32 i=0;i<n;i++)if(target[i]=='/')last=i;if(!last||target[0]!='/'){out[0]='/';out[1]=0;return;}if(last>=119)last=118;memcpy(out,target,last);out[last]=0;}
static const char MON[]="janfebmaraprmayjunjulaugsepoctnovdec";
/* "Wdy, DD Mon YYYY HH:MM:SS GMT" and its relatives: the numbers in any order the RFC allows. */
static u64 parse_date(const char *s){
 int day=-1,mon=-1,year=-1,hh=-1,mm=-1,ss=-1;
 while(*s){
  while(*s&&!((*s>='0'&&*s<='9')||(low(*s)>='a'&&low(*s)<='z')))s++;if(!*s)break;
  const char *b=s;while(*s&&((*s>='0'&&*s<='9')||(low(*s)>='a'&&low(*s)<='z')||*s==':'))s++;u32 n=(u32)(s-b);
  if(b[0]>='0'&&b[0]<='9'){
   if(hh<0&&n>=5&&b[2]==':'){hh=(b[0]-'0')*10+b[1]-'0';mm=(b[3]-'0')*10+b[4]-'0';ss=n>=8?(b[6]-'0')*10+b[7]-'0':0;}
   else{int v=0;for(u32 i=0;i<n&&b[i]>='0'&&b[i]<='9';i++)v=v*10+b[i]-'0';if(day<0&&n<=2)day=v;else if(year<0&&n>=2)year=n==2?(v<70?2000+v:1900+v):v;}
  }else if(mon<0&&n>=3){for(int m=0;m<12;m++)if(ieq(b,MON+m*3,3)){mon=m;break;}}
 }
 if(day<1||day>31||mon<0||year<1601||hh<0||hh>23||mm>59||ss>60)return 0;
 int y=year,m=mon+1;y-=m<=2;int era=(y>=0?y:y-399)/400;unsigned yoe=(unsigned)(y-era*400);unsigned doy=(153u*(unsigned)(m+(m>2?-3:9))+2)/5+(unsigned)day-1;unsigned doe=yoe*365+yoe/4-yoe/100+doy;
 long long days=(long long)era*146097+(long long)doe-719468;if(days<0)return 0;
 return (u64)days*86400+(u64)hh*3600+(u64)mm*60+(u64)ss;
}
void jar_set(const char *host,const char *target,int secure,const char *line,u64 now_s){
 struct Jar *j=jar();
 /* name=value up to the first ';' */
 u32 e=0;while(line[e]&&line[e]!=';')e++;u32 a=0;while(a<e&&line[a]==' ')a++;u32 z=e;while(z>a&&line[z-1]==' ')z--;
 u32 eq=a;while(eq<z&&line[eq]!='=')eq++;if(eq==z||eq==a||z-a>=752)return;
 char dom[120];dom[0]=0;char path[120];path[0]=0;int sec=0,host_only=1;u64 expires=0;int have_age=0;long long age=0;
 const char *p=line+e;
 while(*p==';'){p++;while(*p==' ')p++;const char *k=p;while(*p&&*p!=';'&&*p!='=')p++;u32 kn=(u32)(p-k);while(kn&&k[kn-1]==' ')kn--;
  const char *v=p;u32 vn=0;if(*p=='='){p++;v=p;while(*p&&*p!=';')p++;vn=(u32)(p-v);while(vn&&v[vn-1]==' ')vn--;while(vn&&*v==' '){v++;vn--;}}
  if(kn==6&&ieq(k,"domain",6)&&vn&&vn<119){u32 o=0;if(*v=='.'){v++;vn--;}for(u32 i=0;i<vn;i++)dom[o++]=low(v[i]);dom[o]=0;host_only=0;}
  else if(kn==4&&ieq(k,"path",4)&&vn&&vn<119&&v[0]=='/'){memcpy(path,v,vn);path[vn]=0;}
  else if(kn==6&&ieq(k,"secure",6))sec=1;
  else if(kn==7&&ieq(k,"max-age",7)&&vn){int neg=*v=='-';u32 i=neg;long long x=0;for(;i<vn&&v[i]>='0'&&v[i]<='9';i++)if(x<(1ll<<40))x=x*10+(v[i]-'0');age=neg?-x:x;have_age=1;}
  else if(kn==7&&ieq(k,"expires",7)&&vn&&vn<64){char t[64];memcpy(t,v,vn);t[vn]=0;expires=parse_date(t);if(!expires)expires=1;}
 }
 if(host_only){u32 n=slen(host);if(n>=119)return;memcpy(dom,host,n+1);}
 else{/* The domain must cover the host and have a dot inside: no cookies for a whole top-level domain. */
  if(!domain_match(host,dom))return;u32 dots=0;for(u32 i=0;dom[i];i++)dots+=dom[i]=='.';if(!dots)return;}
 if(!path[0])default_path(target,path);
 if(sec&&!secure)return;
 int remove=0;if(have_age){if(age<=0)remove=1;else expires=now_s+(u64)age;}else if(expires&&expires<=now_s)remove=1;
 /* Same name, domain and path: replaced. */
 u32 slot=JAR_N,free_slot=JAR_N,oldest=0;u64 old=~0ull;
 for(u32 i=0;i<JAR_N;i++){struct Cookie *c=&j->c[i];
  if(!c->used){if(free_slot==JAR_N)free_slot=i;continue;}
  if(c->expires&&c->expires<=now_s){c->used=0;if(free_slot==JAR_N)free_slot=i;continue;}
  u32 cn=0;while(c->nv[cn]&&c->nv[cn]!='=')cn++;
  if(cn==eq-a&&!memcmp(c->nv,line+a,cn)&&!strcmp(c->domain,dom)&&!strcmp(c->path,path)){slot=i;break;}
  if(c->seq<old){old=c->seq;oldest=i;}}
 if(remove){if(slot<JAR_N)j->c[slot].used=0;return;}
 if(slot==JAR_N)slot=free_slot<JAR_N?free_slot:oldest;
 struct Cookie *c=&j->c[slot];memset(c,0,sizeof(*c));
 memcpy(c->nv,line+a,z-a);c->nv[z-a]=0;memcpy(c->domain,dom,slen(dom)+1);memcpy(c->path,path,slen(path)+1);
 c->secure=(u32)sec;c->host_only=(u32)host_only;c->expires=expires;c->seq=++j->seq;c->used=1;
}
int jar_header(const char *host,const char *target,int secure,char *out,u32 cap){
 struct Jar *j=jar();u64 now=red_ms()/1000;u32 o=0;out[0]=0;
 for(u32 i=0;i<JAR_N;i++){struct Cookie *c=&j->c[i];if(!c->used)continue;
  if(c->expires&&c->expires<=now){c->used=0;continue;}
  if(c->secure&&!secure)continue;
  if(c->host_only?strcmp(c->domain,host)!=0:!domain_match(host,c->domain))continue;
  if(!path_match(target,c->path))continue;
  u32 n=slen(c->nv);if(o+n+3>=cap)continue;if(o){out[o++]=';';out[o++]=' ';}memcpy(out+o,c->nv,n);o+=n;out[o]=0;}
 return o>0;
}
