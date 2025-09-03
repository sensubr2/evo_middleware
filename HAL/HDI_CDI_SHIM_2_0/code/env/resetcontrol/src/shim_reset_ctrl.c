/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  SHIM
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_reset_ctrl.c
*  Author              :  
*  Originated          :  
*
*  Description         :  Shim initialisation 
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:           $$Date:   Sep  2 2008 14:00:00  $
*
******************************************************************************/
/* CQ ULive00643531 - NVRAM and Reset control support required for XH1 */
/*CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87*/
/* CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63*/
/*CQ=>ULive01274982 - Close funtions needs to be implemenated for CDI devices opened by SHIM - v2.82 */
/*
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284 (warnings removed)
*/


#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdbool.h>
#include <errno.h>
#include <stdlib.h>  

/* CDI Headers */
#include <common.h>
#include <resetcontrol.h>

/* HDI Headers */
#include "type.h"
#include "hditype.h"
#include "hdisys.h"
#include "ucos.h"

//#include "swconfig.h"
#include "swconfig.h"
#include "drvinit.h"
#include "shim_debug.h"
#include "shim_init.h"

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h" 
#endif




#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(SYSTEM_SHIM)
XDEBUG_DEFINE_FILE("shim_reset_ctrl.c", SYSTEM_SHIM)
static const char *shim_ver = "SYSTEM_SHIM 2.0";
SHIM_XDebugLog(system,SYSTEM_SHIM)
#endif


extern HDI_STATUS CloseNVRAMDevice(void);
HDI_STATUS HDIOEMServiceCmd(UBYTE *buffer_p, USHORT buffer_len, TAG request_tag);

#ifdef SHIM_ENABLE_BSLCOMM_DEVICE_SUPPORT
extern HDI_STATUS BslcommTerm(void);
#endif


/******************/
/*  LOCAL MACROS  */
/******************/

typedef struct RESET_CONTROL
{
    int                     fd;
    ResetControlCaps        caps;
} RESET_CONTROL_t;


/**********************/
/*  GLOBAL VARIABLES  */
/**********************/
static RESET_CONTROL_t f_resetControl;
HDI_STATUS H2C_OpenSetupResetControl(void);
HDI_STATUS SHIMCloseResetControlDevice(void);

#ifdef ENABLE_LP64_SUPPORT
HDI_STATUS H2C_ReStartResetControl(void);
#endif /* [Missing-proto type]ENABLE_LP64_SUPPORT */


BOOLEAN IsResetControlEnabled = FALSE;

/**************************/
/*  FUNCTION DEFINITIONS  */
/**************************/

HDI_STATUS H2C_OpenSetupResetControl(void){
    int         rv = -1;
    HDI_STATUS  retval = NOT_OK;

    SYS_DBG(ALL_FEATURES,SYS_NTRY, "");
    /* Open the Reset Control device */    

    if((f_resetControl.fd = SYS_OPEN(RESET_CONTROL_DEVICE, O_RDWR)) == -1){
        SYS_DBG(ALL_FEATURES,SYS_MSG, "Can't open %s Device, errno = %u\n", 
            RESET_CONTROL_DEVICE, errno);
    }
    else
	{
        rv = SYS_IOCTL(f_resetControl.fd, RESET_CONTROL_GET_CAPS, &f_resetControl.caps);
        if(rv == -1){
            SYS_DBG(ALL_FEATURES,SYS_ERR, " RESET_CONTROL_GET_CAPS ioctl failed, rv = %d, errno = %d\n", 
                rv, errno);
            retval = NOT_OK;
        }
        else{
            SYS_DBG(ALL_FEATURES,SYS_MSG, "reset control caps:\n");
            SYS_DBG(ALL_FEATURES,SYS_MSG, "watchdogTimerSupported = %u, watchdogTimerDurationMax = %ld\n",
                f_resetControl.caps.watchdogTimerSupported,
                f_resetControl.caps.watchdogTimerDurationMax);
                retval = OK;
        }
    }
    SYS_DBG(ALL_FEATURES,SYS_XIT, "Returning %d\n", retval);
    return retval;
}

/******************************************************************************
 * Function:      SHIMCloseResetControlDevice
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will close the Reset Control device.
 ******************************************************************************/

HDI_STATUS SHIMCloseResetControlDevice(void)
{
   
    HDI_STATUS usRetVal=OK;
	    
    usRetVal = close(f_resetControl.fd);
    if(usRetVal != 0)
    {
        SYS_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close Reset Control Device ");
		usRetVal = NOT_OK;
		
    }
    else
    {
        f_resetControl.fd = -1;
		SYS_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED Reset Control Device Successfully");    
    }
	
    return usRetVal;
}

/****************************************************************************/
/*  FUNCTION    :   HDIWatchdogEnable()                                     */
/*  DESCRIPTION :   This function enables the watchdog timer                */
/*  INPUTS      :   None                                                    */
/*  VALID RANGE :   None                                                    */
/*  OUTPUTS     :   None                                                    */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success                                            */
/*                  FEATURE_NOT_SUPPORTED                                   */
/*                  NOT_OK                                                  */
/*  NOTES       :   None                                                    */
/*  Called By   :   Core                                                    */
/****************************************************************************/

HDI_STATUS HDIWatchdogEnable (void)
{

#ifndef SYSTEM_SUPPORTED
	return FEATURE_NOT_SUPPORTED;
#elif !defined SYSTEM_ACTIVE
	return NOT_OK;
#else /*real driver */

	HDI_STATUS  retval = OK;
	int         rv;

	SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "HDIWatchdogEnable: Called\n");

	if(f_resetControl.fd == -1)
	{
		return NOT_OK;
	}

	if (!f_resetControl.caps.watchdogTimerSupported)
	{
		return FEATURE_NOT_SUPPORTED;
	}

	IsResetControlEnabled = TRUE;

	rv = SYS_IOCTL(f_resetControl.fd, 
			RESET_CONTROL_WATCHDOG_TIMER_START, 
			&f_resetControl.caps.watchdogTimerDurationMax);
	if(rv == -1)
	{
		SYS_DBG(ALL_FEATURES,SYS_ERR, "RESET_CONTROL_WATCHDOG_TIMER_START ioctl failed, rv = %d, errno = %d\n", 
				rv, errno);
		retval = NOT_OK;
	}

	SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "returning %d\n", retval);
	return retval;
#endif /*real driver*/
}

/****************************************************************************/
/*  FUNCTION    :   HDIWatchdogKick()                                       */
/*  DESCRIPTION :   This function enables to periodically reload the        */
/*                  watchdog counter so that it does not generate a reset   */
/*  INPUTS      :   None                                                    */
/*  VALID RANGE :   None                                                    */
/*  OUTPUTS     :   None                                                    */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success                                            */
/*                  NOT_OK                                                  */
/*                  FEATURE_NOT_SUPPORTED                                   */
/*  NOTES       :   None                                                    */
/*  Called By   :   Core                                                    */
/****************************************************************************/

HDI_STATUS HDIWatchdogKick (void)
{

#ifndef SYSTEM_SUPPORTED
	return FEATURE_NOT_SUPPORTED;
#elif !defined SYSTEM_ACTIVE
	return NOT_OK;
#else /*real driver */

	HDI_STATUS retval = OK;
	int rv;

	SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "\n");

	if(f_resetControl.fd == -1)
	{
		return NOT_OK;
	}

	if (!f_resetControl.caps.watchdogTimerSupported)
	{
		return FEATURE_NOT_SUPPORTED;
	}

	rv = SYS_IOCTL(f_resetControl.fd, RESET_CONTROL_WATCHDOG_TIMER_KICK);
	if(rv == -1)
	{
		SYS_DBG(ALL_FEATURES,SYS_ERR, "RESET_CONTROL_WATCHDOG_TIMER_KICK ioctl failed, rv = %d, errno = %d\n",
				rv, errno);
		retval = NOT_OK;
	}

	SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "returning %d\n", retval);
	return retval;
#endif /*real driver*/
}


/****************************************************************************/
/*  FUNCTION    :   HDIResetSTB()                                           */
/*  DESCRIPTION :   This function enables to cause a h/w reset of STB       */
/*  INPUTS      :   None                                                    */
/*  VALID RANGE :   None                                                    */
/*  OUTPUTS     :   None                                                    */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success                                            */
/*                  NOT_OK                                                  */
/*                  FEATURE_NOT_SUPPORTED                                   */
/*  NOTES       :   None                                                    */
/*  Called By   :   Core                                                    */
/****************************************************************************/

HDI_STATUS HDIResetSTB (void)
{

#ifndef SYSTEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined SYSTEM_ACTIVE
    return NOT_OK;
#else /*real driver */

    HDI_STATUS retval = OK;
    int        rv;

    SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "\n");
    
    retval = CloseNVRAMDevice();
    if(OK != retval){
        SYS_DBG(ALL_FEATURES,SYS_ERR, "CloseNVRAMDevice failed\n");
    }
#ifdef SHIM_ENABLE_BSLCOMM_DEVICE_SUPPORT
    retval = BslcommTerm();
    if(OK != retval){
        SYS_DBG(ALL_FEATURES,SYS_ERR, "HDISHIM_BslcommTerm failed\n");
    }
#endif
    if(f_resetControl.fd == -1)
    {
        retval = NOT_OK;
    }
    else
    {
        rv = ioctl(f_resetControl.fd, RESET_CONTROL_RESET);
        if(rv == -1)
        {
            SYS_DBG(ALL_FEATURES,SYS_ERR, "RESET_CONTROL_RESET ioctl failed, rv = %d, errno = %d\n",
                rv, errno);
            retval = NOT_OK;
        }
    }

    SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "returning %d\n", retval);
    return retval;
#endif /*real driver*/
}

/****************************************************************************/
/*  FUNCTION    :   HDIOEMServiceCmd()                                      */
/*  DESCRIPTION :                                                           */
/*  INPUTS      :   None                                                    */
/*  VALID RANGE :   None                                                    */
/*  OUTPUTS     :   None                                                    */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success                                            */
/*                  NOT_OK                                                  */
/*                  FEATURE_NOT_SUPPORTED                                   */
/*  NOTES       :   None                                                    */
/*  Called By   :   Core                                                    */
/****************************************************************************/

HDI_STATUS HDIOEMServiceCmd(UBYTE *buffer_p, USHORT buffer_len, TAG request_tag)
{
#ifndef SYSTEM_SUPPORTED
    return FEATURE_NOT_SUPPORTED;
#elif !defined SYSTEM_ACTIVE
    return NOT_OK;
#else /*real driver */

    SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY, "\n");

    if(buffer_p == NULL)
    {
        SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR\n" );
        return PARAMETER_ERROR;
    }

    if(buffer_len > 260)
    {
        SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "returning PARAMETER_ERROR\n" );
        return PARAMETER_ERROR;
    }

    SYS_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT, "returning FEATURE_NOT_SUPPORTED\n" );
    return FEATURE_NOT_SUPPORTED;
#endif /*real driver*/
}

/****************************************************************************/
/*  FUNCTION    :   H2C_ReStartResetControl()                               */
/*  DESCRIPTION :                                                           */
/*  INPUTS      :   None                                                    */
/*  VALID RANGE :   None                                                    */
/*  OUTPUTS     :   None                                                    */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success                                            */
/*                  NOT_OK                                                  */
/*                  FEATURE_NOT_SUPPORTED                                   */
/*  NOTES       :   None                                                    */
/*  Called By   :                                                           */
/****************************************************************************/

HDI_STATUS H2C_ReStartResetControl(void)
{
    HDI_STATUS retval = OK;

    if (IsResetControlEnabled == TRUE)
    {
        retval = HDIWatchdogEnable();
    }
    return retval;
}


