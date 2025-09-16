/*
    Copyright (c) NDS Limited 2010
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
    * 
 */

/**
 *
 * MSL python Main  - a thread running python and calling startup.py
 *
 *
 * @author Israel Fruchter
 * @version 1.0.0 Draft A
 * @date 27/02/2011
 *
 *
 */

/******************************************************************************\
  \Include files
\******************************************************************************/
/* system include files */

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <signal.h>
#include <sys/prctl.h>
#include <linux/prctl.h>

/* project include files */
#include "system_common.h"
#include "msl_python.h"
#include "diag_log.h"
#include "memman_api.h"
#include "systemutil_thread.h"
#include "msl_srv_common.h"
#include "msl_srv.h"

#undef _POSIX_C_SOURCE
#undef _XOPEN_SOURCE
#include <Python.h>
#include <pymem.h>

/******************************************************************************\
  \Definitions
\******************************************************************************/
#define MSL_PY_SEGMENT_NAME   "MSL_PY"
#define MSL_PY_TRACE_ALL		((uint32_t)DIAG_CMN_TRACE_FATAL    | \
								 (uint32_t)DIAG_CMN_TRACE_ERROR    | \
								 (uint32_t)DIAG_CMN_TRACE_WARN     | \
								 (uint32_t)DIAG_CMN_TRACE_INFO     | \
								 (uint32_t)DIAG_CMN_TRACE_FN_ENTRY | \
								 (uint32_t)DIAG_CMN_TRACE_FN_EXIT  | \
								 (uint32_t)DIAG_CMN_TRACE_EVENT    | \
								 (uint32_t)DIAG_CMN_TRACE_PARAMS   | \
								 (uint32_t)DIAG_CMN_TRACE_RETURN   )

#if defined(DIAG_DEBUG) || defined(DIAG_RELEASE_DBG)
static DIAG_LOG_uiSegmentId_t MslSrvPythonDiagSeg;     /**< @brief Diag segment Id */
#endif /* DIAG_DEBUG || DIAG_RELEASE_DBG */
static MEMMAN_API_MemoryPoolHandle *gPYMSL_MemoryPool;	/**< memory pool for the whole Python MSL services */

 /** @brief main python thread */
SYSTEMUTIL_THR_Thread_t PythonMainThreadPid = SYSTEMUTIL_THR_INITIALIZER;		    /**< Main thread pid */

#define MSL_SRV_PYTHON_PRIORITY           (5)
void           *PythonMainThread (void *args);

/** @brief The python internal models init functions */
extern void     init_msl_services (void);

void           *MSL_SRV_PYTHON_Malloc (uint32_t size);
void           *MSL_SRV_PYTHON_Realloc (void *ptr, uint32_t new_size);
void            MSL_SRV_PYTHON_Free (void *ptr);

SYSTEM_STATUS MSL_SRV_PYTHON_Init (void)
{
	SYSTEM_STATUS   status = MSL_PY_STATUS_FAILED;

	DIAG_DECLARE_FUNCTION ("MSL_SRV_PYTHON_Init");

	/* Initialize Diag */
	status = DIAG_LOG_Init ();
	if (!(SYSTEM_STATUS_IS_OK (status)))
	{
		return MSL_PY_STATUS_FAILED;
	}

	/* Register trace segment */
	status = DIAG_LOG_RegisterTraceSegment ((const char *) MSL_PY_SEGMENT_NAME, (uint32_t) (strlen ((char *) MSL_PY_SEGMENT_NAME)), NULL, &MslSrvPythonDiagSeg);
	if (!(SYSTEM_STATUS_IS_OK (status)))
	{
		return MSL_PY_STATUS_FAILED;
	}

	/* Set trace settings */
	status = DIAG_LOG_SetTraceSettings (MslSrvPythonDiagSeg, MSL_PY_TRACE_ALL);
	if (!(SYSTEM_STATUS_IS_OK (status)))
	{
		DIAG_LOG_ERROR (MslSrvPythonDiagSeg, ("Failed to set trace settings! Status[0x%X]", status));
		return MSL_PY_STATUS_FAILED;
	}

	status = MEMMAN_API_MemoryPoolCreateP (&gPYMSL_MemoryPool,	/* Mem pool handle */
					       "PYMSL_MEMPOOL",	/* pool name from cfg file */
					       0U,	/* flags */
					       NULL,	/* Let MemMan decide address */
					       10 * 1024 * 1024,	/* TODO: take size from cfg file */
					       MEMMAN_API_MEMORY_POOL_NO_CHUNK,	/* Pool is not growable */
					       0U);

	/* starting the main loop thread */
	DIAG_LOG_INFO (MslSrvPythonDiagSeg, ("starting PythonMainThread"));
	/* TODO: think if to read it from file */
	status = SYSTEMUTIL_THR_InitThreadParam (&PythonMainThreadPid);
	MSL_CHECK_STATUS (MslSrvPythonDiagSeg, ("Failed upon SYSTEMUTIL_THR_InitThreadParam"), status);

	status = SYSTEMUTIL_THR_SetPriority (&PythonMainThreadPid, MSL_SRV_PYTHON_PRIORITY);
	MSL_CHECK_STATUS (MslSrvPythonDiagSeg, ("Failed upon SYSTEMUTIL_THR_SetPriority"), status);
	status = SYSTEMUTIL_THR_SetStackSize (&PythonMainThreadPid, 512 * 1024);
	MSL_CHECK_STATUS (MslSrvPythonDiagSeg, ("Failed upon SYSTEMUTIL_THR_SetStackSize"), status);
	/* Create sfm thread */
	status = SYSTEMUTIL_THR_Create (&PythonMainThreadPid, "PYMAIN", PythonMainThread, NULL, g_MSL_Context);
	MSL_CHECK_STATUS (MslSrvPythonDiagSeg, ("Failed upon SYSTEMUTIL_THR_Create"), status);

	return MSL_PY_STATUS_OK;
}

SYSTEM_STATUS MSL_SRV_PYTHON_Terminate (void)
{
	DIAG_DECLARE_FUNCTION ("MSL_SRV_PYTHON_Init");

	/* Destroy the data and thread memory pools */
	if (MEMMAN_API_MemoryPoolDestroyP (gPYMSL_MemoryPool) != MEMMAN_API_STATUS_OK)
	{
		DIAG_LOG_ERROR (MslSrvPythonDiagSeg, ("Failed to delete data pool"));
		return MSL_PY_STATUS_FAILED;
	}

	return MSL_PY_STATUS_OK;
}

void           *MSL_SRV_PYTHON_Malloc (uint32_t size)
{
	return MEMMAN_API_AllocStaticP (gPYMSL_MemoryPool, size);
}

void           *MSL_SRV_PYTHON_Realloc (void *ptr, uint32_t new_size)
{
	return MEMMAN_API_ReallocStaticP (gPYMSL_MemoryPool, ptr, new_size);
}

void MSL_SRV_PYTHON_Free (void *ptr)
{
	if (ptr)
	{
		MEMMAN_API_FreeStaticP (gPYMSL_MemoryPool, ptr);
	}
}

char           *MSL_SRV_PYTHON_Strdup (const char *str)
{
	if (str != NULL)
	{
		register char  *copy = MSL_SRV_PYTHON_Malloc (strlen (str) + 1);

		if (copy != NULL)
		{
			return strcpy (copy, str);
		}
	}
	return NULL;
}

void           *PythonMainThread (void *args)
{
	DIAG_DECLARE_FUNCTION ("PythonMainThread");

	(void) args;

	DIAG_LOG_INFO (MslSrvPythonDiagSeg, ("init python interpeter"));

	static char    *var1 = "PYTHONVERBOSE=1";
	static char    *var2 = "PYTHONDEBUG=1";
	static char    *var3 = "PYTHONDONTWRITEBYTECODE=1";

	int             ret;

	ret = putenv (var1);
	ret = putenv (var2);
	ret = putenv (var3);

	DIAG_LOG_INFO (MslSrvPythonDiagSeg, ("Py_GetPythonHome=[%s]", Py_GetPythonHome ()));
	Py_SetPythonHome (MSL_PYTHON_INTERPRETER_PATH);

	DIAG_LOG_INFO (MslSrvPythonDiagSeg, ("Py_GetPythonHome=[%s]", Py_GetPythonHome ()));

	Py_Initialize ();
	PyEval_InitThreads ();

	DIAG_LOG_INFO (MslSrvPythonDiagSeg, ("init modules"));
	init_msl_services ();
	DIAG_LOG_INFO (MslSrvPythonDiagSeg, ("calling startup"));
	PyRun_SimpleString ("import os, sys\nsys.path.insert(0, '" MSL_PYTHON_PY_PATH "')\nsys.path.insert(0, '" MSL_PYTHON_PY_PATH "/site-packages')\nimport startup\nstartup.run()\n");

	Py_Finalize ();
	DIAG_LOG_FATAL (MslSrvPythonDiagSeg, ("Python thread has exited!"));
	pthread_exit (NULL);
	return 0;
}
