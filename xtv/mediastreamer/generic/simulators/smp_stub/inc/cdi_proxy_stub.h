#ifndef _CDI_PROXY_STUB_H_
#define _CDI_PROXY_STUB_H_

#include "xtvtypes.h"

int CDI_PROXY_STUB_Init(void);

void CDI_PROXY_STUB_Term(void);

int CDI_PROXY_STUB_Open(const char *name, int mode);

int CDI_PROXY_STUB_Close(int fd);

int CDI_PROXY_STUB_IoctlWait(int d, int request, void* p_arg);

#endif  /* _CDI_PROXY_STUB_H_ */
