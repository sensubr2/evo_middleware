#include <string.h>
#include <assert.h>
#include "ms.h"
#include "config_mgr.h"
#include "HNR_Api.h"

static char ClientIP[50];

PUBFUNC XSTATUS HNR_GetHostAddressByName(_in_out_  HNR_NODE	*pNode)
{
    assert(CONFIG_MGR_GetValueStr("ClientIP", ClientIP, 50)
		  == MS_STATUS_OK);
    
    strcpy(pNode->Address, ClientIP);

    return XSTATUS_OK;
}

