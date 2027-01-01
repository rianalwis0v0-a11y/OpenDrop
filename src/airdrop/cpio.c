#include "opendrop/cpio.h"
#include <string.h>
static uint32_t hex8(const uint8_t *p,int *ok){uint32_t v=0;unsigned i;for(i=0;i<8;i++){uint8_t c=p[i];unsigned d;if(c>='0'&&c<='9')d=c-'0';else if(c>='a'&&c<='f')d=c-'a'+10;else if(c>='A'&&c<='F')d=c-'A'+10;else{*ok=0;return 0;}v=(v<<4)|d;}return v;}
static size_t align4(size_t n){return (n+3u)&~(size_t)3u;}
static int safe_name(const char *s){const char *p=s;if(!*p||*p=='/')return 0;while(*p){const char *start=p;while(*p&&*p!='/')p++;if((p-start)==1&&start[0]=='.')return 0;if((p-start)==2&&start[0]=='.'&&start[1]=='.')return 0;if(*p)p++;}return 1;}
od_cpio_status_t od_cpio_visit_newc(const uint8_t *a,size_t n,od_cpio_visitor cb,void *ctx){
 size_t pos=0;unsigned entries=0;if(!a||!cb)return OD_CPIO_INVALID;
 while(pos<n){uint32_t f[13];unsigned i;int ok=1;size_t namesz,dataoff,next;od_cpio_entry_t e;
  if(n-pos<110)return OD_CPIO_INCOMPLETE;
  if(memcmp(a+pos,"070701",6)!=0)return OD_CPIO_UNSUPPORTED;
  for (i=0; i<13; i++) f[i]=hex8(a+pos+6u+i*8u,&ok);\n  if (!ok) return OD_CPIO_INVALID;
  namesz=f[11];if(namesz<1||namesz>OD_CPIO_MAX_NAME+1u||f[6]>0x7fffffffu)return OD_CPIO_LIMIT;
  if(namesz>n-pos-110u)return OD_CPIO_INCOMPLETE;
  if(a[pos+110u+namesz-1u]!=0)return OD_CPIO_INVALID;
  memset(&e,0,sizeof(e));memcpy(e.name,a+pos+110u,namesz-1u);
  if(strcmp(e.name,"TRAILER!!!")==0)return OD_CPIO_OK;
  if(!safe_name(e.name))return OD_CPIO_INVALID;
  if(++entries>OD_CPIO_MAX_ENTRIES)return OD_CPIO_LIMIT;
  dataoff=pos+align4(110u+namesz);if(dataoff>n||f[6]>n-dataoff)return OD_CPIO_INCOMPLETE;
  next=dataoff+align4(f[6]);if(next>n)return OD_CPIO_INCOMPLETE;
  e.mode=f[1];e.uid=f[2];e.gid=f[3];e.nlink=f[4];e.mtime=f[5];e.size=f[6];e.devmajor=f[7];e.devminor=f[8];e.rdevmajor=f[9];e.rdevminor=f[10];e.data=a+dataoff;
  {uint32_t type=e.mode&0170000u;if(type!=0100000u&&type!=0040000u)return OD_CPIO_UNSUPPORTED;if(type==0040000u&&e.size!=0)return OD_CPIO_INVALID;if(e.nlink>1)return OD_CPIO_UNSUPPORTED;}
  if (cb(&e,ctx)!=0) return OD_CPIO_CALLBACK;\n  pos=next;
 }
 return OD_CPIO_INCOMPLETE;
}
