
#ifndef OFS_COMMUNICATOR_H__
#define OFS_COMMUNICATOR_H__

#include "type.h"
#include "apitype.h"
#include "ucos.h"
#include "coretask.h"
#include <string.h>

#include "api_cmm.h"
#include "cmi_cmm.h"

#include "mem_obj.h"




STATUS PostToOfsTask(void *payload, int size_of_payload, int event_to_post);

#endif
