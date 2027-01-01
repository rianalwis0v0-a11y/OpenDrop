#include "opendrop/receive_file.h"
#include "opendrop/transfer.h"
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
int od_receive_file_at(int dirfd,const char *name,const uint8_t *data,size_t size,int approved){
 int fd;size_t off=0;if(dirfd<0||(!data&&size))return -1;
 if(od_transfer_validate_offer(approved,name,(uint64_t)size)!=OD_TRANSFER_OK)return -1;
 fd=openat(dirfd,name,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);if(fd<0)return -1;
 while(off<size){ssize_t n=write(fd,data+off,size-off);if(n<0){if(errno==EINTR)continue;close(fd);unlinkat(dirfd,name,0);return -1;}if(n==0){close(fd);unlinkat(dirfd,name,0);return -1;}off+=(size_t)n;}
 if(fsync(fd)!=0){close(fd);unlinkat(dirfd,name,0);return -1;}
 if(close(fd)!=0){unlinkat(dirfd,name,0);return -1;}return 0;
}
const char *od_receive_file_backend_status(void){return "POSIX openat/O_NOFOLLOW receiver";}
