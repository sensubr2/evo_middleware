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
#include <stdio.h>
#include <string.h>

#include "upnp_port.h"

#define TIMER_TICKS_PER_SEC  (50)
/*******************************************************************************
*
*  Function Name : UPnP_PORT_malloc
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
void* UPnP_PORT_malloc(unsigned long num_of_bytes)
{
    return(APIPseudoMalloc(num_of_bytes));
}


/*******************************************************************************
*
*  Function Name : UPnP_PORT_free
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
void UPnP_PORT_free(void *mem_addr)
{
    return(APIPseudoFree(mem_addr));
}

/*******************************************************************************
*
*  Function Name : UPnP_PORT_free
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
void *UPnP_Port_SetAlarm(int timeTillRead, ALARM_CALLBACK_FN callback )
{
    timeTillRead = timeTillRead * TIMER_TICKS_PER_SEC;    
    return(CORE_SetAlarm(timeTillRead, callback));
}



#if 0

/*******************************************************************************
*
*  Function Name : PARAMBAG_PORT_StringLen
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
PARAMBAG_USHORT PARAMBAG_PORT_StringLen(PARAMBAG_UBYTE *str)
{
    PARAMBAG_USHORT  length = 0;
    PARAMBAG_USHORT  status;

    length =  strlen(str);
    return length;
}


/*******************************************************************************
*
*  Function Name : PARAMBAG_PORT_StringCopy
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
PARAMBAG_API_STATUS PARAMBAG_PORT_StringCopy(PARAMBAG_UBYTE *dest_str, PARAMBAG_UBYTE *source_str, PARAMBAG_USHORT str_len)
{
    PARAMBAG_API_STATUS status = PARAMBAG_STATUS_NOT_OK;

    if( dest_str   != NULL &&
        source_str != NULL )
    {
        status = PARAMBAG_STATUS_OK;
        strcpy((char *)dest_str, (char *)source_str);
    }
    return status;
}

/*******************************************************************************
*
*  Function Name : PARAMBAG_PORT_StringCmp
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

PARAMBAG_ULONG PARAMBAG_PORT_StringCmp( PARAMBAG_UBYTE *str1, PARAMBAG_UBYTE *str2 )
{
    PARAMBAG_ULONG ret_val = 0;
    if( (NULL !=str1 ) &&
        (NULL !=str2 ) )
    {
        ret_val = strcmp((char *)str1, (char *)str2);
    }
    else
    {
    }
    return ret_val;
}
#endif


//DONE
