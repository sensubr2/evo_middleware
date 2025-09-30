/*
   Copyright (c) NDS Limited 2009

   P R O P R I E T A R Y  & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */


/*****************************************************************************\
  Include files
  \*****************************************************************************/
#include "panos.h"
#include <string.h>
#include <unistd.h>
#include "systemitc_api.h"

#include "pan_common.h"
#include "pan_main.h"

#include "panmw.h"
#include "pan_mt.h"
#include "pan_conf.h"
#include "dcf.h"
#include "rpa_man.h"
#include "pan_cmd.h"
#include "pan_utils.h"
#include "pan_db.h"
#include "pan_cmd_reboot_reset.h"
#include "pan_rnc.h"

/*****************************************************************************\
  Definitions
  \*****************************************************************************/
#define PAN_SEGMENT_NAME "PAN"

#define PAN_MEM_POOL_NAME			"PAN_MEMORY_POOL"
#define PAN_MEM_POOL_SIZE			(65536U)
#define PAN_MEM_POOL_FLAGS			(0U)


/*****************************************************************************\
  Functions prototypes
  \*****************************************************************************/

static SYSTEM_STATUS PAN_MAIN_Init(void *data);
static SYSTEM_STATUS PAN_MAIN_Term(void *args);
static void PrintVersionStrings(void);

/******************************************************************************\
  \Variables
  \******************************************************************************/

/* PAN Diagnostics handle */
PANOS_LOG_segHandle_t seg_pan;

/* version string - defined from the outside during build */

#ifndef PAN_BUILD_VER
#define PAN_BUILD_VER "NONAME"
#endif

char PAN_VER[] = "PAN_VER_"PAN_BUILD_VER"_PAN_VER";

int g_init_flag = 0;

static const PAN_MAIN_ENV_t *panMainEnv = NULL;

/******************************************************************************\
  \Functions bodies
  \******************************************************************************/

void PAN_MAIN_Setenv(const PAN_MAIN_ENV_t *env){
	panMainEnv = env;
}

PAN_STAT PAN_Init(const PAN_ATTRIB_T *attrib, uint32_t numAttrib)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;
	SYSTEM_STATUS preInitStat = PAN_STATUS_FAILURE;
	bool diag_init = false;

	PANOS_DECLARE_FUNCTION("PAN_Init");

	E_SET(g_init_flag == 0, stat, PANMW_STAT_ERR);

	/* init diag */
	stat = PANOS_LOG_Init();
	if (SYSTEM_STATUS_IS_OK(stat))
	{
	    stat = PANOS_SEG_Register((const char*)PAN_SEGMENT_NAME, &seg_pan);
	}
	
	PANOS_LOG_INFO("%s", PAN_VER);
	
	if (SYSTEM_STATUS_IS_OK(stat))
	{
	    diag_init = true;
	}

	preInitStat = PAN_CONF_PreInit_Begin(attrib, numAttrib); E_AB(preInitStat);
	stat = _PANOS_MEM_Init(); E_AB(stat);
	PAN_CONF_PreInit_End();
	preInitStat = PAN_STATUS_FAILURE;
        
	PAN_CONF_Init(attrib, numAttrib); /* Initializing set here, so the set will be available for
				 pan initializing (currently: thread priority & stacksize)*/
	/* Must be called first before any thread creation because of
	 * iOS where we need to pass the root fs to SYSTEMITC.
	 * Must be called *after* PAN_CONF_Init().
	 */
	stat = SYSTEMITC_API_Init();
	E_AB(stat);

	/* init system util library */
	stat = SYSTEMUTIL_THR_Init();
	E_AB(stat);

	stat = PAN_MT_Init(); E_AB(stat);

	stat = PAN_MT_Deasnychronize(PAN_MAIN_Init, NULL); E(stat);

	PANOS_LOG_INFO("ended. stat=0x%x", stat);

	stat = PAN_STATUS_OK;

E_EXIT:
	
	if(PAN_STATUS_FAILURE != preInitStat){
	    PAN_CONF_PreInit_End();
	}

	if(PAN_STATUS_OK != stat){
		if(diag_init == true){
			PANOS_LOG_FATAL("failed. stat=0x%x", stat);
		}
		PAN_Term();
		stat = PANMW_STAT_ERR;
	}
	else{
		stat = PANMW_STAT_OK;
	}

	return stat;
}

/*===========================================================================*/
static void PrintVersionStrings(void)
{
}

PAN_STAT PAN_Term(void)
{
    SYSTEM_STATUS stat = PAN_STATUS_OK; 
	PANOS_DECLARE_FUNCTION("PAN_Term");

	E_CND(g_init_flag);

    stat = PAN_MT_Deasnychronize(PAN_MAIN_Term, NULL); E(stat);       

	PAN_MT_Term();
	
	/* from this point on:
	if we are in MT then it is on other mempool since the thread hasn't been created by MT
	else the previous call returned after MT has exited (using join())
	*/

	(void)SYSTEMUTIL_THR_Term();

	PAN_CONF_Term();

	_PANOS_MEM_Term();

	PANOS_LOG_INFO("bye bye");

	PANOS_SEG_Unregister(seg_pan);
	(void)PANOS_LOG_Term();
	seg_pan = 0U;
E_EXIT:
	return PANMW_STAT_OK;
}

static SYSTEM_STATUS PAN_MAIN_Init(void* data)
{
	SYSTEM_STATUS stat = PAN_STATUS_OK;

	PANOS_DECLARE_FUNCTION("PAN_MAIN_Init");

	PrintVersionStrings();

	stat = PANDB_Init(); E(stat);
	stat = DCF_Init(); E(stat);
	stat = PAN_RNC_Init(); E(stat);

	g_init_flag = 1;

	PANOS_LOG_INFO("success");

	stat = PAN_STATUS_OK;

E_EXIT:
	return stat;
	PANOS_LOG_INFO("exit");
}

static SYSTEM_STATUS PAN_MAIN_Term(void *args)
{
	PANOS_DECLARE_FUNCTION("PAN_MAIN_Term");
	PAN_RNC_Term();
	PANDB_Term();
	DCF_Term();
	PANOS_LOG_INFO("PAN MAIN TERM FINISHED");
	g_init_flag = 0;
	return PAN_STATUS_OK;
}

typedef struct PAN_CMD_CB_Tag 
{
	panRebootHandler reboot;
	PAN_CMD_Reset  reset;
} PAN_MAIN_CMD_CB;

static PAN_MAIN_CMD_CB g_PAN_CMD_CB;

/*************************************************************************************************
 * pan_cmd_reboot_reset implementation
 *************************************************************************************************/
static void PAN_CMD_RegisterRebootFunc_cb( void *data )
{
	g_PAN_CMD_CB.reboot = data; 
}

PAN_STAT PAN_RegisterRebootFunc(panRebootHandler handler)
{
        PAN_CMD_RegisterRebootFunc_cb(handler);
	return PAN_STAT_OK;
}

void PAN_CMD_UnRegisterRebootFunc(void)
{
	(void)PAN_MT_CallByRef( PAN_CMD_RegisterRebootFunc_cb, NULL  );
}

static void PAN_CMD_RegisterResetFunc_cb( void *data )
{
	g_PAN_CMD_CB.reset = data;	
}
void PAN_CMD_RegisterResetFunc(PAN_CMD_Reset resetFunc)
{
    PAN_CMD_RegisterResetFunc_cb(resetFunc );
}

void PAN_CMD_UnRegisterResetFunc(void)
{
	(void)PAN_MT_CallByRef( PAN_CMD_RegisterResetFunc_cb, NULL );
}

PANMW_STAT PAN_MAIN_Cmd_Reset( const PAN_CMD_ResetOptions *opt )
{
	if ( NULL != g_PAN_CMD_CB.reset )
	{
		return g_PAN_CMD_CB.reset( opt );
	}
	return PANMW_STAT_ERR;
}

PANMW_STAT PAN_MAIN_Cmd_Reboot( void )
{
	if ( NULL != g_PAN_CMD_CB.reboot )
	{
		return g_PAN_CMD_CB.reboot();
	}
	return PANMW_STAT_ERR;
}


