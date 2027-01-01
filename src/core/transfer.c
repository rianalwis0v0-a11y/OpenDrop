#include "opendrop/transfer.h"
#include <string.h>
od_transfer_status_t od_transfer_validate_offer(int approved,const char *name,uint64_t size){
 const char *p;if(!approved)return OD_TRANSFER_NOT_APPROVED;if(!name||!*name)return OD_TRANSFER_INVALID;
 if(size>OD_TRANSFER_MAX_FILE_SIZE)return OD_TRANSFER_LIMIT;
 if(name[0]=='.'||name[0]=='/'||strchr(name,'\\\\')||strchr(name,':'))return OD_TRANSFER_UNSAFE_NAME;
 for(p=name;*p;p++)if((unsigned char)*p<32u)return OD_TRANSFER_UNSAFE_NAME;
 if(strcmp(name,".")==0||strcmp(name,"..")==0||strstr(name,"../")||strstr(name,"/..")||strchr(name,'/'))return OD_TRANSFER_UNSAFE_NAME;
 return OD_TRANSFER_OK;
}
