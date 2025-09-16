#include <assert.h> 		/* for assert() */
#include <stdio.h>  		/* for printf() */
#include "CDL_external_api.h"
#include "xcon.h"

/* private function declarations */
int 	ConvertToCdlType(XCON_TYPE xcon_type);

/* public functions */
uint32_t XCON_New(XCON_TYPE xcon_type)
{
    int con_handle;
   
    if (CDL_Resolve_connection(ConvertToCdlType(xcon_type), 0, &con_handle) == -1)
    {
	printf("CDL_Resolve_connection failed\n");
	assert(0);
	return 0;
    }

    return (uint32_t)con_handle;
}

void XCON_Free(uint32_t id)
{
    assert(CDL_Terminate_connection(id) == 0);
}



void XCON_SetPmt(uint32_t id, const TEST_PMT_DATA *p_pmt)
{
    CDL_SetPmt(id, p_pmt);
    CDL_setpids(id, p_pmt);
}

const TEST_PMT_DATA *XCON_GetPmt(uint32_t id)
{
    return CDL_GetPmt(id);
}

XCON_TYPE XCON_GetType(uint32_t id)
{
    printf("this function not supported by cdl\n");
    assert(0);
    return -1;
}


void XCON_SetDemuxInstance(uint32_t id, int instance)
{
    printf("this function not supported by cdl\n");
    assert(0);	
}

uint32_t XCON_GetDemuxInstance(uint32_t id)
{
    printf("this function not supported by cdl\n");
    assert(0);
    return -1;
}


int ConvertToCdlType(XCON_TYPE xcon_type)
{
    switch (xcon_type)
    {
	case E_XCON_TYPE_LOCAL_LIVE:    
	    return 0;
	case E_XCON_TYPE_LOCAL_RECORD:
	    return 1;
	case E_XCON_TYPE_LOCAL_PLAYBACK:
	    return 2;
	case E_XCON_TYPE_IP_VOD_PLAYBACK:
	    return 3;
	case E_XCON_TYPE_DISK_COPY:
	    return 4;

	case E_XCON_TYPE_INVALID:
	case E_XCON_TYPE_LAST:	
	    assert(0);
	    return -1;
    }
    return -1;
}
