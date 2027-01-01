#include "opendrop/transfer.h"
#include <assert.h>
int main(void){assert(od_transfer_validate_offer(0,"a.txt",1)==OD_TRANSFER_NOT_APPROVED);assert(od_transfer_validate_offer(1,"a.txt",1)==OD_TRANSFER_OK);assert(od_transfer_validate_offer(1,"../a.txt",1)==OD_TRANSFER_UNSAFE_NAME);assert(od_transfer_validate_offer(1,"a.txt",OD_TRANSFER_MAX_FILE_SIZE+1)==OD_TRANSFER_LIMIT);return 0;}
