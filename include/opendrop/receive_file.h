#ifndef OPENDROP_RECEIVE_FILE_H
#define OPENDROP_RECEIVE_FILE_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* On POSIX, directory_fd must refer to an already-open trusted destination
 * directory. The filename must be a single path component. */
int od_receive_file_at(int directory_fd,const char *filename,const uint8_t *data,size_t size,int user_approved);
const char *od_receive_file_backend_status(void);
#ifdef __cplusplus
}
#endif
#endif
