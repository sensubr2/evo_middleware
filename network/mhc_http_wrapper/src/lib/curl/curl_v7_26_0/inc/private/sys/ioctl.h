#ifndef _SYS_IOCTL_H_
#define _SYS_IOCTL_H_

#ifdef __cplusplus
extern "C"
{
#endif

extern int ioctl(int fildes, int request, ... /* arg */);

#ifdef __cplusplus
};
#endif

#endif /* _SYS_IOCTL_H_ */


