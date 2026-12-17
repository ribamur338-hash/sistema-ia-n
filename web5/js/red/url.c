/* Long addresses: see url.h. */
#include <stdint.h>
#include <string.h>
#include "../jsmapa.h"
#include "red.h"
#include "url.h"
struct UrlSlot {uint32_t check,len;char url[2040];};
struct UrlTable {uint32_t magic,next,pad[2];struct UrlSlot slot[NET_URLS_COUNT];};
_Static_assert(sizeof(struct UrlSlot)==2048,"slot");
#define URLS ((struct UrlTable *)JS_UVA(NET_URLS_OFF))
#define URLS_MAGIC 0x534c5255u
static uint32_t fnv(const char *s,uint32_t n){uint32_t h=2166136261u;for(uint32_t i=0;i<n;i++){h^=(uint8_t)s[i];h*=16777619u;}return h;}
static uint32_t slen(const char *s,uint32_t cap){uint32_t n=0;while(n<cap&&s[n])n++;return n;}
static int pre(const char *s,const char *p){while(*p)if(*s++!=*p++)return 0;return 1;}
static uint32_t hexv(char c){return c>='0'&&c<='9'?(uint32_t)(c-'0'):c>='a'&&c<='f'?(uint32_t)(c-'a'+10):99;}
int url_expand(const char *in,char *out){
 if(in[0]!='~'){uint32_t n=slen(in,URL_MAX);if(n>=URL_MAX)return 0;memcpy(out,in,n);out[n]=0;return 1;}
 uint32_t k=1,slot=0,check=0;
 while(k<5&&in[k]>='0'&&in[k]<='9')slot=slot*10+(uint32_t)(in[k++]-'0');
 if(k==1||in[k]!='-')return 0;k++;
 for(uint32_t j=0;j<8;j++){uint32_t v=hexv(in[k]);if(v>15)return 0;check=check<<4|v;k++;}
 struct UrlTable *t=URLS;if(t->magic!=URLS_MAGIC||slot>=NET_URLS_COUNT)return 0;struct UrlSlot *s=&t->slot[slot];
 if(!s->len||s->len>=sizeof(s->url)||s->check!=check)return 0;
 uint32_t rest=slen(in+k,URL_MAX);if(s->len+rest>=URL_MAX)return 0;
 memcpy(out,s->url,s->len);memcpy(out+s->len,in+k,rest);out[s->len+rest]=0;return 1;
}
int url_short(const char *in,char *out){
 uint32_t n=slen(in,URL_MAX);if(n<192){memcpy(out,in,n);out[n]=0;return 1;}
 if(n>=sizeof(((struct UrlSlot *)0)->url))return 0;
 struct UrlTable *t=URLS;if(t->magic!=URLS_MAGIC){t->magic=URLS_MAGIC;t->next=0;for(uint32_t i=0;i<NET_URLS_COUNT;i++)t->slot[i].len=0;}
 uint32_t h=fnv(in,n),slot=NET_URLS_COUNT;
 for(uint32_t i=0;i<NET_URLS_COUNT;i++){struct UrlSlot *s=&t->slot[i];if(s->len==n&&!memcmp(s->url,in,n)){slot=i;break;}}
 if(slot==NET_URLS_COUNT){slot=t->next%NET_URLS_COUNT;t->next=slot+1;struct UrlSlot *s=&t->slot[slot];
  /* The check changes with the slot's use, so an old mark for this slot stops matching. */
  s->len=0;memcpy(s->url,in,n);s->url[n]=0;s->check=h^(t->next*0x9e3779b9u);s->len=n;}
 struct UrlSlot *s=&t->slot[slot];uint32_t k=0;out[k++]='~';
 char d[4];uint32_t m=0,v=slot;do{d[m++]=(char)('0'+v%10);v/=10;}while(v);while(m)out[k++]=d[--m];out[k++]='-';
 for(int j=7;j>=0;j--)out[k++]="0123456789abcdef"[(s->check>>(j*4))&15];out[k]=0;return 1;
}
/* RFC 3986 references against a base, without dot-segment cleanup beyond "./" and "../" at the front. */
int url_join(const char *base_in,const char *ref,char *out){
 static char base[URL_MAX];if(!url_expand(base_in,base))return 0;
 while(*ref==' '||*ref=='\t'||*ref=='\n'||*ref=='\r')ref++;
 uint32_t rn=slen(ref,URL_MAX);while(rn&&(ref[rn-1]==' '||ref[rn-1]=='\n'||ref[rn-1]=='\r'||ref[rn-1]=='\t'))rn--;
 if(rn>=URL_MAX)return 0;
 if(pre(ref,"http://")||pre(ref,"https://")||pre(ref,"HTTP://")||pre(ref,"HTTPS://")){memcpy(out,ref,rn);out[rn]=0;return 1;}
 if(ref[0]=='~'){char tmp[URL_MAX];memcpy(tmp,ref,rn);tmp[rn]=0;return url_expand(tmp,out);}
 /* Other schemes (mailto:, javascript:, data:) are not addresses this browser follows. */
 {uint32_t i=0;while(i<rn&&((ref[i]>='a'&&ref[i]<='z')||(ref[i]>='A'&&ref[i]<='Z')))i++;if(i&&i<rn&&ref[i]==':')return 0;}
 if(!(pre(base,"http://")||pre(base,"https://")))return 0;
 uint32_t begin=pre(base,"https://")?8:7,end=begin;while(base[end]&&base[end]!='/'&&base[end]!='?'&&base[end]!='#')end++;
 uint32_t k=0;
 if(ref[0]=='/'&&ref[1]=='/'){uint32_t s=begin-2;if(s+rn>=URL_MAX)return 0;memcpy(out,base,s);memcpy(out+s,ref,rn);out[s+rn]=0;return 1;}
 if(!rn){uint32_t q=end;while(base[q]&&base[q]!='#')q++;memcpy(out,base,q);out[q]=0;return 1;}
 if(ref[0]=='#'){uint32_t q=end;while(base[q]&&base[q]!='#')q++;if(q+rn>=URL_MAX)return 0;memcpy(out,base,q);memcpy(out+q,ref,rn);out[q+rn]=0;return 1;}
 if(ref[0]=='?'){uint32_t q=end;while(base[q]&&base[q]!='?'&&base[q]!='#')q++;if(q+rn>=URL_MAX)return 0;memcpy(out,base,q);memcpy(out+q,ref,rn);out[q+rn]=0;return 1;}
 if(ref[0]=='/'){if(end+rn>=URL_MAX)return 0;memcpy(out,base,end);memcpy(out+end,ref,rn);out[end+rn]=0;return 1;}
 /* Relative path: the base's directory, then "./" and "../" taken off the front. */
 uint32_t stop=end;while(base[stop]&&base[stop]!='?'&&base[stop]!='#')stop++;
 uint32_t slash=stop;while(slash>end&&base[slash-1]!='/')slash--;
 if(slash==end){memcpy(out,base,end);out[end]='/';k=end+1;}else{memcpy(out,base,slash);k=slash;}
 const char *r=ref;uint32_t left=rn;
 for(;;){if(left>=2&&r[0]=='.'&&r[1]=='/'){r+=2;left-=2;continue;}
  if(left>=3&&r[0]=='.'&&r[1]=='.'&&r[2]=='/'){r+=3;left-=3;if(k>end+1){k--;while(k>end+1&&out[k-1]!='/')k--;}continue;}
  if(left==2&&r[0]=='.'&&r[1]=='.'){r+=2;left=0;if(k>end+1){k--;while(k>end+1&&out[k-1]!='/')k--;}continue;}
  if(left==1&&r[0]=='.'){left=0;}break;}
 if(k+left>=URL_MAX)return 0;memcpy(out+k,r,left);out[k+left]=0;return 1;
}
