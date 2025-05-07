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
/*Ansi includes*/
#include <stdio.h>
#include <string.h>
#include <stdarg.h>

/*HDI includes*/
#include "type.h"

/*API includes*/
#include "apitype.h"
#include "apixdbg.h"
#include "api_cmm.h"

/*Intra module includes*/
#include "parambagtypes.h"
#include "parambagapi.h"
#include "parambag_port.h"

/*! <
   macros
   */

#ifndef MW_SERVICES_LOG_BUFFER_LENGTH
#define MW_SERVICES_LOG_BUFFER_LENGTH   (256)
#endif


/*******************************************************************************
*
*  Function Name : PARAMBAG_PORT_memcpy 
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
void* PARAMBAG_PORT_memcpy( void *dest_mem,
                       void *src_mem,
                       PARAMBAG_ULONG num_of_bytes )
{
    return (memcpy(dest_mem,src_mem,num_of_bytes));
}


/*******************************************************************************
*
*  Function Name : PARAMBAG_PORT_memset 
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
void* PARAMBAG_PORT_memset( void *mem_addr,
                       PARAMBAG_ULONG val,
                       PARAMBAG_ULONG num_of_bytes )
{
    return (memset(mem_addr,val,num_of_bytes));
}


/*******************************************************************************
*
*  Function Name : PARAMBAG_PORT_malloc 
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
void* PARAMBAG_PORT_malloc(PARAMBAG_ULONG num_of_bytes)
{
    return(APIPseudoMalloc(num_of_bytes));
}

/*******************************************************************************
*
*  Function Name : PARAMBAG_PORT_free 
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
void PARAMBAG_PORT_free(void *mem_addr)
{
    return(APIPseudoFree(mem_addr));
}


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
PARAMBAG_API_STATUS PARAMBAG_PORT_StringCopy(PARAMBAG_UBYTE *dest_str, PARAMBAG_UBYTE *source_str, PARAMBAG_ULONG str_len)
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


/*******************************************************************************
*
*  Function Name : PARAMBAG_Debug 
*
******************************************************************************/
/*!
*  \brief         
*
*  @param[in]   Filename    file name of the log.
*  @param[in]   nLine       line number in the file
*  @param[in]   fun_name    function name
*  @param[in]   msg         actual debug message.
*
*  \return         none
*
******************************************************************************/
void PARAMBAG_Debug(const char* Filename, const char * fun_name, PARAMBAG_LONG nLine, PARAMBAG_ULONG flags,const char *msg, ...)
{
    /* The function MWServicesDebug takes a variable number of arguments but since we are
       doing a nested function call we build the arguments here */

    va_list argptr;
    char message[MW_SERVICES_LOG_BUFFER_LENGTH];

    va_start(argptr, msg);

    /* here we truncate the message if it is greater than MW_SERVICES_LOG_BUFFER_LENGTH */
    vsnprintf(message, MW_SERVICES_LOG_BUFFER_LENGTH, msg, argptr);

    va_end(argptr);

    MWServicesDebug(MW_SERVICES_PARAMBAG, Filename, nLine, fun_name, message);

}


//DONE
