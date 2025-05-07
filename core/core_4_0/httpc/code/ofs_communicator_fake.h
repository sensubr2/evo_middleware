#ifndef OFS_COMMUNICATOR_FAKE_H__
#define OFS_COMMUNICATOR_FAKE_H__
#if defined(__cplusplus)
extern "C"
{
#endif

#include "type.h"
#include "apitype.h"
#include "ucos.h"
#include "coretask.h"
#include <string.h>
#include "api_cmm.h"
#include "cmi_cmm.h"
#include "mem_obj.h"

int getrecentpostedevent(void);
void FreeRecentPayload(void);
void* GetRecentPayload(void);
int GetPayloadSize(void);

#if defined(__cplusplus)
}
#endif

#endif