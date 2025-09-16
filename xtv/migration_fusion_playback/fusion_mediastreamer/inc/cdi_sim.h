/* project include files */
#ifndef CDI_SIM_HPP
#define CDI_SIM_HPP

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <stdarg.h>

#include "gpdmachannel.h"
#include "contiguousmemory.h"

#include "xporting.h"
#include "xtvtypes.h"
#include "ms_xdebug.h"
#include "ms_types.h"
#include "ms_port.h"
#include "ms_common.hpp"
#include "ms_utils.hpp"

#include "ioctl_debug.h"




#define GPDMA_CHANNEL_CLEAR_EVENTS

int 	CDI_SIM_open(const char *, int);
int 	CDI_SIM_ioctl(int, int, ...);
int 	CDI_SIM_close(int);
void*	CDI_SIM_mmap(void *start, size_t length, int prot, int flags, int fd, off_t offset);
int 	CDI_SIM_munmap(void *start, size_t length);
int 	CDI_SIM_msync(void *start, size_t length, int flags);

int		CDI_SIM_registerRemux(const char *, int);
int     CDI_SIM_unregisterRemux(int);
int 	CDI_SIM_setRemuxBufferPointer(void *, int, int);

int		CDI_SIM_registerChunkInput(const char *, int);
int     CDI_SIM_unregisterChunkInput(int);
int 	CDI_SIM_setChunkInputBufferPointer(void *, int, int);


#endif //CDI_SIM_HPP
