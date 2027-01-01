#define _GNU_SOURCE
#include "opendrop/receive_file.h"
#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
int main(void){
 char dir[]="/tmp/opendrop-recv-XXXXXX";int d,fd;char buf[8]={0};const unsigned char data[]="safe";
 assert(mkdtemp(dir)!=0);d=open(dir,O_RDONLY|O_DIRECTORY);assert(d>=0);
 assert(od_receive_file_at(d,"x.txt",data,4,0)!=0);
 assert(od_receive_file_at(d,"x.txt",data,4,1)==0);
 fd=openat(d,"x.txt",O_RDONLY|O_NOFOLLOW);assert(fd>=0);assert(read(fd,buf,4)==4);assert(memcmp(buf,"safe",4)==0);close(fd);
 assert(od_receive_file_at(d,"../escape",data,4,1)!=0);
 unlinkat(d,"x.txt",0);close(d);rmdir(dir);return 0;
}
