/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
#include "system_common.h"
#include "sysinit_common.h"
#include "sysinit_api.h"


#include <unistd.h>
#include <sys/types.h>
#include <errno.h>
#include <signal.h>
#include <diag_log.h>

/* Used for set user/group/privilige */
#include "xprivs.h"
/*****************************************************************************\
	Definitions
\*****************************************************************************/
#define IS_OK(stat) SYSTEM_STATUS_IS_OK(stat)
#define IS_WARN(stat) (SYSTEM_STATUS_GET_SEVERITY(stat)==SEVERITY_WARNING)
#define IS_ERR(stat) (SYSTEM_STATUS_GET_SEVERITY(stat)>SEVERITY_WARNING)


#define XMPPSERVER_DIAG_SEGMENT_NAME 	"XMPPSERVER"

#define COMP_DIAG_HANDLE g_xmppserver_diag_handle


#if IS_DIAG_OUTPUT
	#define LOG_F_ENDED(var) \
    do{if( IS_OK((var))){DIAG_LOG_INFO(COMP_DIAG_HANDLE, ("ended. stat = 0x%08X", (var)));} \
        else if( IS_WARN((var))){DIAG_LOG_WARN(COMP_DIAG_HANDLE, ("warn. stat = 0x%08X", (var)));} \
        else{DIAG_LOG_ERROR(COMP_DIAG_HANDLE, ("failed. stat = 0x%08X", (var)));}}while(0)
	#define LOG_F_ENDED_IW(var) \
    do{if( IS_OK((var))){DIAG_LOG_INFO(COMP_DIAG_HANDLE, ("ended. stat = 0x%08X", (var)));} \
        else {DIAG_LOG_WARN(COMP_DIAG_HANDLE, ("stat = 0x%08X", (var)));}}while(0)
#else
	#define LOG_F_ENDED(var) 
	#define LOG_F_ENDED_IW(var) 
#endif


SYSTEM_STATUS XMPPSERVER_RunLevelRequest(SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle);


/*===========================================================================*/
/*                       Private  data		                                 */
/*===========================================================================*/
static DIAG_LOG_uiSegmentId_t	g_xmppserver_diag_handle = DIAG_LOG_INVALID_SEGMENTID;

/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/
static void XMPPSERVER_NotifyRunLevelChanged(SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle, SYSTEM_STATUS stat);



/*===========================================================================*/
/*                       Implementation                                      */
/*===========================================================================*/
SYSTEM_STATUS XMPPSERVER_RunLevelRequest(SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle)
{
	SYSTEM_STATUS                       stat = SYSINIT_STATUS_OK;
	static SYSINIT_RunLevelRequest      currentState = SYSINIT_RunLevelRequestUndef;
	static pid_t g_xmppserver_pid = -1;
	int err;

	DIAG_DECLARE_FUNCTION("XMPPSERVER_RunLevelRequest");

	switch( newstate )
	{
		case SYSINIT_RunLevelRequestInitialise:
			/* init diag */
			stat = DIAG_LOG_Init();
			if( IS_OK(stat) )
			{
				stat = DIAG_LOG_RegisterTraceSegment( (const char*)XMPPSERVER_DIAG_SEGMENT_NAME,
						(uint32_t)(strlen((char*)XMPPSERVER_DIAG_SEGMENT_NAME)),
						NULL,
						&g_xmppserver_diag_handle );
				if ( !IS_OK(stat) )
				{
					fprintf(stderr, "DIAG_LOG_RegisterTraceSegment return error: 0x%x\n", stat );
				}
			}
			else
			{
				fprintf(stderr, "XMPPSERVER DIAG_LOG_Init return error: 0x%x\n", stat );
			}
			break;
		case SYSINIT_RunLevelRequestActive:
			if ( -1 == g_xmppserver_pid )
			{
				DIAG_LOG_INFO( g_xmppserver_diag_handle, ("INFO" ) ); 
				g_xmppserver_pid = fork();
				if ( 0 == g_xmppserver_pid	) 
				{
					int i=0;
					/******************************************************************************************************/
					/* Child process																					  */
#ifndef NATIVE_LINUX_PLATFORM
					/* 1. Set the privelege */
					if ( 0 !=  xprivs_set_privileges( "SCHEDULING NETWORK TIME" ) )
					{
						/* Error occur while changing USER/GROUP */
						fprintf(stderr, "XMPPSERVER Error: An error occur while trying to set privileges for XMPPSERVER ");
						return -1;
					}
#endif
					/* 3. Start the xmpp server */

					char* const env[] = {
						"LUA_CPATH=/NDS/lib/?.so",
						NULL
					};

					/*close all fd to allow disk spin up/down as it's retrieve from parents*/
					for(i = 3; i < getdtablesize(); i++){
						close(i);
					}
					setenv("LUA_CPATH", "/NDS/lib/?.so", 1);
					chdir("/NDS/xmppserver");
					execl("/NDS/bin/lua", "lua", "prosody", NULL);

					/* If reach this line - there was error while starting the process */
					err = errno;
					fprintf(stderr, "execle error %d: %s\n", err, strerror(err));
					return -1;
					/* End Child process																				  */
					/******************************************************************************************************/
				}
				else if ( -1 == g_xmppserver_pid )
				{
					err = errno;
					DIAG_LOG_ERROR( g_xmppserver_diag_handle, ("An error occur while trying to start XMPPSERVER process> %d:%s", err,strerror( err )) ); 
					stat = SYSINIT_STATUS_NOT_OK;
				}
				/* -- otherwise the fork finished successfully */
				 else  
				 {
					DIAG_LOG_INFO( g_xmppserver_diag_handle, ("XMPPSERVER process Start succefully. PID: %u", g_xmppserver_pid ) ); 
				 }

			}
			break;
		case SYSINIT_RunLevelRequestShutdown:
			DIAG_LOG_INFO( g_xmppserver_diag_handle, ("Shutdown xmppserver")); 
			if ( -1 != g_xmppserver_pid )
			{
				kill ( g_xmppserver_pid,  SIGINT );
			}

			DIAG_LOG_UnregisterTraceSegment( g_xmppserver_diag_handle ); 
			DIAG_LOG_Term();
			break;
		case SYSINIT_RunLevelRequestPrepare:
		case SYSINIT_RunLevelRequestPVR:
		case SYSINIT_RunLevelRequestStandby:
		default: /* no warn... */
			stat = SYSINIT_STATUS_OK;
			break;
	}
	XMPPSERVER_NotifyRunLevelChanged( newstate, handle, stat );
	E_EXIT:
	currentState = ( IS_OK(stat) ) ? newstate : SYSINIT_RunLevelRequestUndef;
	stat = IS_OK( stat ) ? SYSINIT_STATUS_OK : SYSINIT_STATUS_NOT_OK;
	LOG_F_ENDED(stat);
	return stat;
}


static void XMPPSERVER_NotifyRunLevelChanged(SYSINIT_RunLevelRequest newstate, SYSINIT_ComponentHandle handle, SYSTEM_STATUS stat)
{
	SYSINIT_API_RunLevelNotification rln;
	size_t      dataLen = 0u;

	DIAG_DECLARE_FUNCTION("XMPPSERVER_NotifyRunLevelChanged");

	switch( newstate )
	{
		case SYSINIT_RunLevelRequestInitialise:
			rln = SYSINIT_API_RunLevelNotificationInitialised;
			break;
		case SYSINIT_RunLevelRequestPrepare:
			rln = SYSINIT_API_RunLevelNotificationPrepared;
			break;
		case SYSINIT_RunLevelRequestActive:
			rln = SYSINIT_API_RunLevelNotificationActive;
			break;
		case SYSINIT_RunLevelRequestPVR:
			rln = SYSINIT_API_RunLevelNotificationPVR;
			break;
		case SYSINIT_RunLevelRequestStandby:
			rln = SYSINIT_API_RunLevelNotificationStandby;
			break;
		case SYSINIT_RunLevelRequestShutdown:
			rln = SYSINIT_API_RunLevelNotificationShutdown;
			break;
		default:
		rln = SYSINIT_API_RunLevelNotificationUndef;
		break;
	}

	stat = SYSINIT_API_NotifyRunLevelChanged( handle, rln ); 
}

