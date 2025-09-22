#ifndef __USE_DUMMY__
#define __USE_DUMMY__

void     dummy_use(void* x,...);
#define  DUMMY_USE(x)    dummy_use##x

#endif
