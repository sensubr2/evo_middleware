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

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
#include <stdio.h>
#include <string.h>
#include "diag_log.h"
#include "type.h"

#include "gsa_types.h"
#include "gsa_api.h"
#include "gsa_int.h"
#include "gsa_mem_port.h"
#include "gsa_util.h"

#include "apitype.h"
#include "api_cmm.h"
#include "apigui.h"

#include "memman_common.h"
#include "memman_api.h"
#include "memman.h"
/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/


#ifdef MW_SERVICES_GSA_MEMORY_POOL_SIZE
#define GSA_MEMORY_POOL_SIZE    (MW_SERVICES_GSA_MEMORY_POOL_SIZE)
#else
#define GSA_MEMORY_POOL_SIZE    (300*1024)
#endif /* MW_SERVICES_GSA_MEMORY_POOL_SIZE */

#define GSA_DBG(X)
#define GSA_SEVERITY_NONE   0

extern DIAG_LOG_uiSegmentId_t g_gsaDiagSegId;

/*******************************************************************************/
/************************** GLOBAL VARIABLES ***********************************/
/*******************************************************************************/
static MEMMAN_API_MemoryPoolHandle *f_GSA_MemoryPool = NULL;
static char f_gsa_memory_pool[GSA_MEMORY_POOL_SIZE];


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
    SYSTEM_STATUS sys_status;
    GSA_BASIC_STATUS status = GSA_STATUS_ILLEGAL_OPERATION;

    GSA_DBG(( GSA_SEVERITY_NONE,
              GSA_INS_FILE_LINE,
              "<GSA_PORT_MemInit>\n",
              "Entry" ));

    if( NULL == f_GSA_MemoryPool )
    {
        sys_status = MEMMAN_API_Init();
        if( MEMMAN_API_STATUS_OK == sys_status )
        {
            status = GSA_STATUS_NOT_OK;
            sys_status =  MEMMAN_API_MemoryPoolCreateFixedSizeP(&f_GSA_MemoryPool,
                                               "GSA_MEM_POOL",
                                               f_gsa_memory_pool,
                                               GSA_MEMORY_POOL_SIZE );
            if (sys_status == MEMMAN_API_STATUS_OK)
            {
                GSA_DBG(( GSA_SEVERITY_NONE,
                          GSA_INS_FILE_LINE,
                          "GSA_PORT_MemInit ",
                          "MEMMAN_API_MemoryPoolCreateFixedSizeP Successful"));
                status = GSA_STATUS_OK;
            }
            else
            {
                GSA_DBG(( GSA_SEVERITY_NONE,
                          GSA_INS_FILE_LINE,
                          "GSA_PORT_MemInit ",
                          "MEMMAN_API_MemoryPoolCreateFixedSizeP Failed. Sys_status = %d", sys_status ));
            }
        }
        else
        {
            status = GSA_STATUS_FAILED;
            GSA_DBG(( GSA_SEVERITY_NONE,
                      GSA_INS_FILE_LINE,
                      "GSA_PORT_MemInit",
                      "MEMMAN_API_Init Failed with status = %d", sys_status ));
        }
    }
    GSA_DBG(( GSA_SEVERITY_NONE,
              GSA_INS_FILE_LINE,
              "</GSA_PORT_MemInit>\n",
              "[Output] Status = %d", status ));
    return status;
}


/*----------------------------------------------------------------------------------------------------------*/
GSA_BASIC_STATUS GSA_PORT_MemTerm( void )
{
    SYSTEM_STATUS memman_status = MEMMAN_API_STATUS_OK;
    GSA_BASIC_STATUS gsa_status = GSA_STATUS_OK;


     do
     {
         memman_status = MEMMAN_API_MemoryPoolDestroyP(f_GSA_MemoryPool);
         if(MEMMAN_API_STATUS_OK != memman_status )
         {
            gsa_status= GSA_STATUS_NOT_OK;
            break;
         }
         memman_status = MEMMAN_API_Term();
         if(MEMMAN_API_STATUS_OK != memman_status )
         {
            gsa_status= GSA_STATUS_NOT_OK;
            break;
         }
     }while(0);

     return gsa_status;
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
void *GSA_PORT_malloc(uint32_t size)
{
    uint32_t *ptr = NULL;

    GSA_DBG_ENTER(("GSA_PORT_malloc"));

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

    GSA_DBG_ENTER(("GSA_PORT_free"));


    sys_status = MEMMAN_API_FreeStaticP(f_GSA_MemoryPool,ptr);
    if(MEMMAN_API_STATUS_OK != sys_status)
    {
        GSA_DBG_ERROR(("MEMMAN_API_FreeStaticP failed"));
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
                       int num_of_bytes )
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
int16_t GSA_PORT_StringLen(uint8_t *str)
{
    uint16_t length = 0U;
    uint16_t status;

    status = APIStrLen(str, &length);
    if(status == ERROR)
    {
        length = 0U;
    }
    return (int16_t)length;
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
GSA_BASIC_STATUS GSA_PORT_StringCopy(uint8_t *dest_str, uint8_t *source_str, uint16_t str_len)
{
    GSA_BASIC_STATUS status = GSA_STATUS_NOT_OK;

    if( dest_str   != NULL &&
        source_str != NULL )
    {
        status = GSA_STATUS_OK;
        APIStrCpy(dest_str, source_str);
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

int32_t GSA_PORT_StringCmp( int8_t *str1, int8_t *str2 )
{
    int ret_val = 0;
    if( (NULL !=str1 ) &&
        (NULL !=str2 ) )
    {
        ret_val = strcmp((char *)str1, (char *)str2);
    }
    else
    {
        GSA_DBG(( GSA_SEVERITY_NONE,
                  GSA_INS_FILE_LINE,
                  "GSA_PORT_StringCmp",
                  "NULL pointer passed"));
    }
    return ret_val;
}

//DONE
