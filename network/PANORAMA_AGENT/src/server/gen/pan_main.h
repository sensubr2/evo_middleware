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

#ifndef PAN_MAIN_H
#define PAN_MAIN_H

/*****************************************************************************\
  Include files
\*****************************************************************************/
#include <sys/types.h>
#include <semaphore.h>

#include "system_common.h"
#include "memman_api.h"
#include "systemutil_thread.h"

#include "panmw_common.h"
#include "pan_common.h"
#include "pan_cmd_reboot_reset.h"
#include "panos.h"

/*****************************************************************************\
  Definitions
\*****************************************************************************/

/******************************************************************************\
  \Variables
\******************************************************************************/

/* PAN memory pool handle */
extern MEMMAN_API_MemoryPoolHandle  *g_pan_mem_pool_handle;

/* PAN context */
extern SYSTEMUTIL_CTX_Context g_pan_ctx;

/* if non-zero means that Panorama has been started successfully */
extern int g_init_flag;

/* a struct that provides PAN-GEN with info regarding the enviornment it is running in */
typedef struct PAN_MAIN_ENV_Tag{
	/* segment handle */
	PANOS_LOG_segHandle_t segmentH;
	/* a flag indicating a thread has been created outside of Panorama-gen */
	bool externalThread;
} PAN_MAIN_ENV_t;

/*****************************************************************************\
  Functions prototypes
\*****************************************************************************/

/* provides PAN-GEN with the environment data. 
   If called - PAN-GEN will use the provided objects (e.g. mempool, segment)
   else PAN-GEn will create those objects by itself

   The given structure is expected to be valid at least until PANMW_M2P_PanTerm()
*/
void PAN_MAIN_Setenv(const PAN_MAIN_ENV_t * env);

/* Provide a set of function to call a MW specific registerd callback */
PANMW_STAT PAN_MAIN_Cmd_Reset( const PAN_CMD_ResetOptions *opt );
PANMW_STAT PAN_MAIN_Cmd_Reboot( void );


#endif /* PAN_MAIN_H */
