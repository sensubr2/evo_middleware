/*****************************************************************************
*  Copyright (c) 2007  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name			:	PDL
*  Task/Module Name		:	Common Utils
*  File Name			:	inittasks.c
*  Author				:	R.Vijay
*  Originated			:	20/07/2007
*
*  Description			:	Service Layer initialisation module
*
******************************************************************************
*
*  Modification History
*  ---------------------------------------------------------------------------
*  Date				Version		Author			Changes
*  ---------------------------------------------------------------------------
*  July 20, 2007		1.00		vijayr			Initial version
*  Jan  23, 2009        1.01        abduls          DLNA Support added
******************************************************************************/
#ifdef ENABLE_PDL_SUPPORT
#define CTM_TASK_PRIORITY	(88)	/* xosglue priority */
#endif

#if (defined(ENABLE_FLM_SUPPORT) || defined(ENABLE_PDL_SUPPORT))
#define FLM_TASK_PRIORITY	(132)
#define FLM_STACK_SIZE      (2048 * 3)
#endif
#ifdef ENABLE_DLNA_SUPPORT
#define DLNA_TASK_PRIORITY      (235)
#define DLNA_STACK_SIZE         (2048 * 3)
#endif

#ifdef ENABLE_LP64_SUPPORT
void ServiceLayerInit (void);
#endif /* ENABLE_LP64_SUPPORT */

void ServiceLayerInit (void)
{

#if (defined(ENABLE_DLNA_SUPPORT) || defined(ENABLE_PDL_SUPPORT) || defined (ENABLE_SYNC_AND_GO))

    InitMemHelper ();

#endif

#ifdef ENABLE_PDL_SUPPORT

    CTM_Run ();

#endif

#if (defined(ENABLE_PDL_SUPPORT) || defined (ENABLE_SYNC_AND_GO))

    MSP_Init ();

#endif

#if (defined(ENABLE_FLM_SUPPORT) || defined(ENABLE_PDL_SUPPORT))

    FLM_Run (FLM_TASK_PRIORITY, FLM_STACK_SIZE);

#endif
}