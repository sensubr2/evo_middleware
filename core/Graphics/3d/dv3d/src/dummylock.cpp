#include "dummylock.hpp"

typedef int int32_t;
typedef unsigned int uint16_t;


extern "C" int32_t  cdi_refreshLock(uint16_t timeout);
extern "C" int32_t  cdi_refreshUnLock( void);

void acquireSceneLock()
{
	cdi_refreshLock(0);
}

void releaseSceneLock()
{
	cdi_refreshUnLock();
}
void acquireSceneManagerLock()
{
	cdi_refreshLock(0);
}
void releaseSceneManagerLock()
{
	cdi_refreshUnLock();
}
