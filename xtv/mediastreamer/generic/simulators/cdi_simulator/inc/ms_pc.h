#ifndef MS_PC_H
#define MS_PC_H


/* FUNCTIONS DECLARATION */
int MS_PC_open(const char * path, int flags);
int MS_PC_ioctl(int fd, int code, ...);
/**/


#endif
