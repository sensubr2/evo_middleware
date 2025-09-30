/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :
*  File Name           :
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#include <string.h>
#include "diag_log.h"
/*#include "type.h"*/
#include "systemconfig_common.h"
#include "systemconfig.h"

#include "gsa_types.h"
#include "gsa.h"
#include "gsa_api.h"
#include "gsa_int.h"
#include "gsa_mem_port.h"
#include "gsa_util.h"


/*#include "apitype.h"*/
/*#include "api_cmm.h"*/
/*#include "apigui.h"*/

#include "memman_common.h"
#include "memman_api.h"
#include "memman.h"


#define     GSA_MEMORY_POOL_SIZE    (512*1024)

/*******************************************************************************/
/************************** GLOBAL VARIABLES ***********************************/
/*******************************************************************************/
static MEMMAN_API_MemoryPoolHandle *f_GSA_MemoryPool = NULL;


extern DIAG_LOG_uiSegmentId_t g_gsaDiagSegId;


/*------------------------------------------------------------------------------*/
static GSA_BASIC_STATUS GSA_PrepareMemory(void)
{
GSA_BASIC_STATUS  status = GSA_STATUS_OK;
uint32_t error = 0U;
SYSTEMCONFIG_HANDLE config_handle;



/* Memory pool details */
char poolName[MEMMAN_API_MAX_POOL_NAME_LEN];
uint32_t poolNameLen = (uint32_t) MEMMAN_API_MAX_POOL_NAME_LEN;
uint32_t poolFlags = 0U;
uint32_t systemutil_ExtraMemory = 0U;

/* Read all the values I need from the config file first... */
if (SYSTEMCONFIG_OpenFile("gsa.cfg", &config_handle) != SYSTEMCONFIG_STATUS_OK)
{
    status = GSA_STATUS_NOT_OK;
}
else
{
    /* --- Memory pool stuff --- */

    /* What's my memory pool? */
    if (SYSTEMCONFIG_GetStringValue(config_handle, "memory_pool", "pool_name", &poolNameLen, poolName) != SYSTEMCONFIG_STATUS_OK)
    {
        status = GSA_STATUS_NOT_OK;
        error |= 1U;
    }

    /* And do we need any memory pool flags? */
    if (SYSTEMCONFIG_GetIntegerValue(config_handle, "memory_pool", "pool_flags", &poolFlags) != SYSTEMCONFIG_STATUS_OK)
    {
        status = GSA_STATUS_NOT_OK;
        error |= 2U;
    }

    /* Extra memory for systemutil thread */

    if (SYSTEMCONFIG_GetIntegerValue(config_handle, "memory_pool", "systemutil_extramemory", &systemutil_ExtraMemory) != SYSTEMCONFIG_STATUS_OK)
    {
        status = GSA_STATUS_NOT_OK;
        error |= 1024U;
    }

    /* --- Close up... --- */
    /* We're done here - Close up the file */
    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
    {
        status = GSA_STATUS_NOT_OK;
    }

    if (status != GSA_STATUS_OK)
    {
        if (error != 0U)
        {
        }
        status = GSA_STATUS_NOT_OK;
    }
}

if (status != GSA_STATUS_OK)
{
}
else
{
    SYSTEM_STATUS memman_status = MEMMAN_API_STATUS_OK;

    memman_status = MEMMAN_API_Init();
    if(MEMMAN_API_STATUS_OK != memman_status)
    {
        status = GSA_STATUS_NOT_OK;
    }


    if(GSA_STATUS_OK == status  )
    {
        memman_status = MEMMAN_API_MemoryPoolCreateP(&f_GSA_MemoryPool,
                                                     poolName,
                                                     poolFlags,
                                                     NULL,
                                                     systemutil_ExtraMemory,
                                                     (uint32_t) MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                                     0U);

        if ((memman_status != MEMMAN_API_STATUS_OK) &&
            (memman_status != MEMMAN_API_STATUS_POOL_EXISTS))
        {
            status = GSA_STATUS_NOT_OK;
        }
        else
        {

        }
    }
}
return status;
}





/*******************************************************************************
*
*  Function Name : GSA_PORT_MemInit
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PORT_MemInit( void )
{

    GSA_BASIC_STATUS status = GSA_STATUS_ILLEGAL_OPERATION;

    GSA_DBG_ENTER("GSA_PORT_MemInit");



    status = GSA_PrepareMemory();
    if(GSA_STATUS_OK != status)
    {
        GSA_DBG_ERROR(("GSA_PrepareMemory failed"));
    }
    GSA_DBG_EXIT(status);
    return status;
}

/*----------------------------------------------------------------------------------------------------------*/
GSA_BASIC_STATUS GSA_PORT_MemTerm( void )
{
    GSA_BASIC_STATUS gsa_status = GSA_STATUS_OK;

    GSA_DBG_ENTER("GSA_PORT_MemTerm");

    if(MEMMAN_API_STATUS_OK != MEMMAN_API_MemoryPoolDestroyP(f_GSA_MemoryPool))
    {
        gsa_status= GSA_STATUS_NOT_OK;
    }
    else if(MEMMAN_API_STATUS_OK != MEMMAN_API_Term())
    {
        gsa_status= GSA_STATUS_NOT_OK;
    }
    else
    {
        GSA_DBG_INFO(("GSA_PORT_MemTerm passed "));
    }

    GSA_DBG_EXIT(gsa_status);
     return gsa_status;
}




/*******************************************************************************
*
*  Function Name : GSA_PORT_malloc
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
void *GSA_PORT_malloc(uint32_t size)
{
    uint32_t *ptr = NULL;

    GSA_DBG_ENTER("GSA_PORT_malloc");

    do
    {

        ptr = MEMMAN_API_AllocStaticP(f_GSA_MemoryPool,size);
        if(!ptr)
        {
            GSA_DBG_ERROR(("MEMMAN_API_AllocStaticP failed"));
        }

    }while(0);
    GSA_DBG_EXIT(0);
    return (void *)ptr;
}



/*******************************************************************************
*
*  Function Name :
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
void GSA_PORT_free(void *ptr)
{

    SYSTEM_STATUS sys_status;

    GSA_DBG_ENTER("GSA_PORT_free");


    sys_status = MEMMAN_API_FreeStaticP(f_GSA_MemoryPool,ptr);
    if(MEMMAN_API_STATUS_OK != sys_status)
    {
        GSA_DBG_ERROR(("MEMMAN_API_FreeStaticP failed"));
    }
    else
    {
        ptr = NULL; /*Assign to NULL after freeing the pointer*/
    }

    GSA_DBG_EXIT(0);
    return;
}


/*******************************************************************************
*
*  Function Name : GSA_PORT_memcpy
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
void* GSA_PORT_memcpy( void *dest_mem,
                       const void *src_mem,
                       uint32_t num_of_bytes )
{
    return (memcpy(dest_mem,src_mem,num_of_bytes));
}


/*******************************************************************************
*
*  Function Name : GSA_PARAMMGR_ParameterBagCreate
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
void* GSA_PORT_memset( void *mem_addr,
                       int val,
                       uint32_t num_of_bytes )
{
    return (memset(mem_addr,val,num_of_bytes));
}



/*******************************************************************************
*
*  Function Name : GSA_PARAMMGR_ParameterBagCreate
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
uint32_t GSA_PORT_StringLen(const uint8_t *p_str)
{
    uint32_t length = 0U;
    if(NULL != p_str)
    {
    	length = strlen((char*)p_str);
    }

    return length;
}


/*******************************************************************************
*
*  Function Name : GSA_PARAMMGR_ParameterBagCreate
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/
GSA_BASIC_STATUS GSA_PORT_StringCopy(uint8_t *dest_str, const uint8_t *source_str, uint16_t str_len)
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;

    if( (dest_str   != NULL) &&
        (source_str != NULL) )
    {
        status = GSA_STATUS_OK;
        strcpy((char*)dest_str,(char*)source_str);
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : GSA_PARAMMGR_ParameterBagCreate
*
******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
******************************************************************************/

int32_t GSA_PORT_StringCmp( const int8_t *str1, const int8_t *str2 )
{
    int ret_val = 0;

    GSA_DBG_ENTER("GSA_PORT_StringCmp");
    if( (NULL !=str1 ) &&
        (NULL !=str2 ) )
    {
        ret_val = strcmp((char*)str1, (char*)str2);
    }
    else
    {
        GSA_DBG_ERROR(("NULL pointer passed"));
    }
    GSA_DBG_INFO(("Return value = %d",ret_val));
    GSA_DBG_EXIT(0);
    return ret_val;
}

/*DONE*/
