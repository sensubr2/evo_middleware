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

/* This file contains the main function for all Fusion Processes. */

#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <string.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* For GCOV */
#ifdef MSL_GCOV_INCLUDED
#include <signal.h>
#endif /* MSL_GCOV_INCLUDED */

#ifdef MSCQ560970
#include <sys/prctl.h>
#endif

#include "system_common.h"
#include "sysinit_common.h"
#include "diag.h"
#include "diag_log.h"

#include "fusion_process.h"
#include "msl_components.h"

static SYSTEM_STATUS start_components (void);
static void     display_component_versions (void);

#ifdef MSL_GCOV_INCLUDED
static void     sighandler (int signum);
extern void     __gcov_flush (void);
#endif /* MSL_GCOV_INCLUDED */

#if defined(DIAG_DEBUG) || defined(DIAG_RELEASE_DBG)
static uint32_t f_diag_id;
#endif

#define PROCESS_NAME "CA_Process"
#define PROCESS_TITLE "Conditional Access Kernel Process"

#ifdef DMS_USER_AGENT_ACTIVATE
#include "user_agent.h"
#define  FSI_UA_PROCESS_ID    FSI_UA_PROCESS_ID_CAK
#define  FSI_UA_PROCESS_SHORT FSI_UA_CAK_PROCESS_SHORT
#endif

/** @brief the main function for process SCD_Process.
  * @param[in] argc The number of command line parameters passed in.
  * @param[out] argv Array of pointers to null terminated strings containing each command line parameter.
  * @return 0 on successful termination.
  * @return -1 on any failure
  *
  * This is the main function for process SCD_Process.
  */
int main (int argc, char *argv[])
{
	SYSTEM_STATUS   tStatus = SYSINIT_STATUS_NOT_OK;

	DIAG_DECLARE_FUNCTION ("main()");

	umask (0);

	/* The SYSINT SERVER is only required to be started on the SCD process */
#ifdef SYSINIT_SERVER_REQUIRED
	{
		if (!SYSTEM_STATUS_IS_OK (tStatus = SYSINIT_SERVER_Init (argc, argv)))
		{
			return -1;
		}
	}
#endif
	if (!SYSTEM_STATUS_IS_OK (tStatus = DIAG_LOG_Init ()))
	{
		return -1;
	}

	if (!SYSTEM_STATUS_IS_OK (tStatus = DIAG_LOG_RegisterTraceSegment (PROCESS_NAME, (uint32_t) strlen (PROCESS_NAME), NULL, &f_diag_id)))
	{
		return -1;
	}

	/* DIAG cannot be used before this point because we rely on SYSINIT to start the server before we can initialise
	   the DIAG log interface and register the trace segment */
	DIAG_LOG_INFO (f_diag_id, ("%s process is starting up", PROCESS_NAME));

	if (!SYSTEM_STATUS_IS_OK (tStatus = SYSINIT_ClientInit (argc, argv)))
	{
		DIAG_LOG_ERROR (f_diag_id, ("SYSINIT_ClientInit returned 0x%x", tStatus));
		return -1;
	}

	if (!SYSTEM_STATUS_IS_OK (tStatus = start_components ()))
	{
		DIAG_LOG_ERROR (f_diag_id, ("start_components returned 0x%x", tStatus));
		return -1;
	}

#ifdef MSCQ560970
/* Set prctl in order to enable core dumps on non-root processes */
	prctl (PR_SET_DUMPABLE, 1);
#endif

	display_component_versions ();

#ifdef MSL_GCOV_INCLUDED
	{
		struct sigaction sigact;
		int             signals[] = { SIGFPE, SIGABRT, SIGBUS, SIGSEGV, SIGHUP, SIGINT, SIGQUIT, SIGALRM, SIGTERM };
		int             i;

		sigemptyset (&sigact.sa_mask);
		sigact.sa_handler = sighandler;
		sigact.sa_flags = SA_RESETHAND;

		for (i = 0; i < sizeof (signals) / sizeof (signals[0]); i++)
		{
			if (sigaction (signals[i], &sigact, NULL) == -1)
			{
				perror ("Could not set signal handler");
				DIAG_LOG_ERROR (f_diag_id, ("Couldn't set handler for signal %d!", signals[i]));
			}
			else
			{
				DIAG_LOG_INFO (f_diag_id, ("handler set for signal %d", signals[i]));
			}
		}
	}
#endif /* MSL_GCOV_INCLUDED */

	/*
	 ** If this thread terminates then we cannot attach a debugger.
	 ** Ensure that, for debug mode, this won't happen.
	 */
#ifndef  DMS_USER_AGENT_ACTIVATE
#ifdef DEBUG
	while (1)
		sleep (60U);
#else
	pthread_exit (NULL);	/* ensures that process doesn't exit when this function does */
#endif /* DEBUG */
#endif /* DMS_USER_AGENT_ACTIVATE */

#ifdef  DMS_USER_AGENT_ACTIVATE
	/* User Agent Management Client Side */
	if (0 != (tStatus = FSI_UA_ClientInit (FSI_UA_PROCESS_ID)))
	{
		DIAG_LOG_ERROR (f_diag_id, ("FSI_UA_ClientInit() failed (0x%x)", tStatus));
	}
	else
	{
		DIAG_LOG_INFO (f_diag_id, ("FSI_UA_ClientInit() Success"));

		if (0 != (tStatus = FSI_UA_ClientLoop (FSI_UA_PROCESS_SHORT)))
		{
			DIAG_LOG_ERROR (f_diag_id, ("FSI_UA_ClientLoop() failed (0x%x)", tStatus));
		}
		else
		{
			DIAG_LOG_INFO (f_diag_id, ("FSI_UA_ClientLoop() Success"));
		}
	}

	exit (0);

#endif /* DMS_USER_AGENT_ACTIVATE */

	return 0;
}

#ifdef  DMS_USER_AGENT_ACTIVATE
int FSI_UA_ClientPluginProcess (const char *px_process_name, int x_command)
{
	return FSI_TEST_OK;
}
#endif /* DMS_USER_AGENT_ACTIVATE */

/** Create an array of all active components and pass into SYSINIT  */
static SYSTEM_STATUS start_components (void)
{
	SYSTEM_STATUS   tStatus = SYSINIT_STATUS_NOT_OK;
	uint32_t        numberOfActiveComponents = 0U;
	uint32_t        i = 0U;
	SYSINIT_ComponentRunLevelStruct sysinitComponentList[NUM_PROJECT_COMPONENTS + NUM_APPLICATION_COMPONENTS];

	DIAG_DECLARE_FUNCTION ("start_components");

	for (i = 0; i < NUM_PROJECT_COMPONENTS; i++)
	{
		if (projectLevelComponentList[i].initFunctions != NULL)
		{
			sysinitComponentList[numberOfActiveComponents].componentName = projectLevelComponentList[i].componentName;
			sysinitComponentList[numberOfActiveComponents].initFunctions = projectLevelComponentList[i].initFunctions;
			numberOfActiveComponents++;
		}
	}
	for (i = 0; i < NUM_APPLICATION_COMPONENTS; i++)
	{
		if (applicationLevelComponentList[i].initFunctions != NULL)
		{
			sysinitComponentList[numberOfActiveComponents].componentName = applicationLevelComponentList[i].componentName;
			sysinitComponentList[numberOfActiveComponents].initFunctions = applicationLevelComponentList[i].initFunctions;
			numberOfActiveComponents++;
		}
	}

	if (!SYSTEM_STATUS_IS_OK (tStatus = SYSINIT_StartComponents (numberOfActiveComponents, sysinitComponentList)))
	{
		DIAG_LOG_ERROR (f_diag_id, ("0x%x returned from SYSINIT_StartComponents()", tStatus));
	}

	return tStatus;
}

/** Iterate over the component arrays and call any existing component version display functions */
static void display_component_versions (void)
{
	char            pStaticVersionString[COMPONENT_MAX_VERSION_STRING_LENGTH + 1];
	SYSTEM_STATUS   tStatus = SYSINIT_STATUS_NOT_OK;
	uint32_t        i = 0U;

	DIAG_DECLARE_FUNCTION ("display_components_version");

	DIAG_LOG_WARN (f_diag_id, ("========================================================"));
	DIAG_LOG_WARN (f_diag_id, ("%s process ", PROCESS_TITLE));
	DIAG_LOG_WARN (f_diag_id, ("========================================================"));
	DIAG_LOG_WARN (f_diag_id, ("%-20s : %s", "COMPONENT", "COMPONENT_VERSION"));
	DIAG_LOG_WARN (f_diag_id, ("-----------------------------------------------------------------------"));

	for (i = 0; i < NUM_PROJECT_COMPONENTS; i++)
	{
		if (projectLevelComponentList[i].versionStringFunctions != NULL)
		{
			tStatus = (*(projectLevelComponentList[i].versionStringFunctions)) (pStaticVersionString);
			if (SYSTEM_STATUS_IS_OK (tStatus))
			{
				DIAG_LOG_WARN (f_diag_id, ("%-20s : %s", projectLevelComponentList[i].componentName, pStaticVersionString));
			}
			else
			{
				DIAG_LOG_WARN (f_diag_id, ("%-20s : %s", projectLevelComponentList[i].componentName, "NULL"));
			}
		}
		else
		{
			DIAG_LOG_ERROR (f_diag_id, ("%-20s : %s", projectLevelComponentList[i].componentName, "MISSING VERSION STRING FUNCTION"));
		}
	}

	for (i = 0; i < NUM_APPLICATION_COMPONENTS; i++)
	{
		if (applicationLevelComponentList[i].versionStringFunctions != NULL)
		{
			tStatus = (*(applicationLevelComponentList[i].versionStringFunctions)) (pStaticVersionString);
			if (SYSTEM_STATUS_IS_OK (tStatus))
			{
				DIAG_LOG_WARN (f_diag_id, ("%-20s : %s", applicationLevelComponentList[i].componentName, pStaticVersionString));
			}
			else
			{
				DIAG_LOG_WARN (f_diag_id, ("%-20s : %s", applicationLevelComponentList[i].componentName, "NULL"));
			}
		}
		else
		{
			DIAG_LOG_ERROR (f_diag_id, ("%-20s : %s", applicationLevelComponentList[i].componentName, "MISSING VERSION STRING FUNCTION"));
		}
	}

	DIAG_LOG_WARN (f_diag_id, ("-----------------------------------------------------------------------"));

}

#ifdef MSL_GCOV_INCLUDED
static void sighandler (int signum)
{
	__gcov_flush ();
	raise (signum);
}
#endif /* MSL_GCOV_INCLUDED */
