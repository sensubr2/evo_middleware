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
*  Project Name        : MH CORE
*  Task/Module Name    : Navigator
*  File Name           :  navigator_port.c
*  Author                :   Chandrashekar D kadlajji
*  Originated          :
*
*  Description         : This contains the port layer impleemntations for evolution platform.
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e760 -e726*/
/*Ansi Includes*/
#include <stdio.h>
/*#include <string.h>*/
#include <stdarg.h>

/*HDI includes*/
#include "type.h"

/*API includes*/
#include "apitype.h"
#include "apixdbg.h"
#include "api_cmm.h"


/*Intra module includes*/
#include "navitypes.h"
#include "navigator_port.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e760 +e726*/

/*! <
   macros
   */

#ifndef MW_SERVICES_LOG_BUFFER_LENGTH
#define MW_SERVICES_LOG_BUFFER_LENGTH   (256)
#endif

/*******************************************************************************
*
*  Function Name : NAVIGATOR_PORT_malloc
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
#ifdef NAV_MEMORY_LEAK_ANALYSIS
extern void *APIPseudoMalloc_Debug(size_t size, char* file_name, ULONG line_no);

void* NAV_PORT_malloc_Dbg(NAV_ULONG num_of_bytes, char* file_name, ULONG line_no)
{
    return(APIPseudoMalloc_Debug(num_of_bytes, file_name, line_no));
}
#else
void* NAV_PORT_malloc(NAV_ULONG num_of_bytes)
{
    return(APIPseudoMalloc(num_of_bytes));
}
#endif

/*******************************************************************************
*
*  Function Name : NAV_PORT_free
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
void NAV_PORT_free(void *mem_addr)
{
    return(APIPseudoFree(mem_addr));
}

/*******************************************************************************
*
*  Function Name : NAV_PORT_SetAlarm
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
void* NAV_PORT_SetAlarm(NAV_ULONG delay, NAV_ALARM_CALLBACK_FN alarm_callback_fn)
{
    return((void* )CORE_SetAlarm(delay, alarm_callback_fn));
}

/*******************************************************************************
*
*  Function Name : NAV_PORT_CancelAlarm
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
void NAV_PORT_CancelAlarm(void* tmr_hdl)
{
   if(NULL != tmr_hdl)
   {
      CORE_CancelAlarm(tmr_hdl);
   }
   return;
}

/*******************************************************************************
*
*  Function Name : NAV_Debug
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
void NAV_Debug(const char* Filename, const char * fun_name, NAV_LONG nLine, NAV_ULONG flags,const char *msg, ...)
{
    /* The function MWServicesDebug takes a variable number of arguments but since we are
       doing a nested function call we build the arguments here */

    va_list argptr;
    char message[MW_SERVICES_LOG_BUFFER_LENGTH];

    va_start(argptr, msg);

    /* here we truncate the message if it is greater than MW_SERVICES_LOG_BUFFER_LENGTH */
    vsnprintf(message, MW_SERVICES_LOG_BUFFER_LENGTH, msg, argptr);

    va_end(argptr);

    MWServicesDebug(MW_SERVICES_NAV, Filename, nLine, fun_name, message);

}


//DONE
