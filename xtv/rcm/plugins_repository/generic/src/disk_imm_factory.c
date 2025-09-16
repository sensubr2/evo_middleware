/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Implementation of a disk immediate conflict factory.

  A conflict is detected as a Disk Immediate Conflict in two cases:
  1. When it is created due to a system update indicating 
  insufficient disk space.
  2. When RM decides that a job's assignment request for Disk is denied.

  Each concrete factory is responsible for creating relevant conflicts,
  and supplies the appropriate callbacks for the conflict.
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "rcm_common.h"
#include "array_list.h"
#include "conflict.h"
#include "conflict_factory.h"
#include "conflict_session.h"
#include "disk_imm_conf.h"
#include "plugin_factories.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* Debug information */
XDEBUG_DEFINE_FILE("disk_imm_factory.c", RCM)

#define DIC_FACTORY_NAME "DIC Factory"
/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* Disk Booking Conflict Factory (singleton) */
static CONFLICT_FACTORY disk_imm_factory;

/* Define the disk conflict container */
static ARRAY_LIST disk_imm_conf_container;
#ifdef RCM_PATCHES
/* temporary increase conflict instances num until isRelevant API is added */
AL_PRE_INIT_MACRO (DISK_IMM_CONFLICT, (MAX_DISK_IMM_INSTANCES + 1),
				   disk_imm_conf_buffer)
#endif

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS DIC_FACTORY_IsNewConfRequired(
	_in_	CONFLICT_FACTORY		*p_conf_factory,
	_in_	EXTENDED_CONFLICT_INFO	*p_info,
	_out_	XBOOL					*p_is_new_conf_required);
PRVFUNC void DISK_IMM_FACTORY_InitFactory(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC void DISK_IMM_FACTORY_GetFactory(
		_out_		CONFLICT_FACTORY			**p_factory)
{
	DISK_IMM_FACTORY_InitFactory();
	*p_factory = &disk_imm_factory;
	return;
}

/*****************************************************************************/
/* Private functions implementation */
/*****************************************************************************/

PRVFUNC void DISK_IMM_FACTORY_InitFactory(void)
{
	XDEBUG_DEFINE_FUNC(InitFactory)

	/* All User quota conflicts are handled by one insnntace (triggered either
	* by job assignment or resource update)
	* All Network quota conflicts are handled by another instance.
	* Total # of required instances: 2 */

#ifdef RCM_PATCHES
	/* temporary increase conflict instances num until isRelevant API is added */
#endif
	AL_INIT_MACRO(disk_imm_conf_container, DISK_IMM_CONFLICT, \
		(MAX_DISK_IMM_INSTANCES + 1), disk_imm_conf_buffer);

	disk_imm_factory.is_new_conf_required = DIC_FACTORY_IsNewConfRequired;
	disk_imm_factory.p_conflicts_al = &disk_imm_conf_container;

	DISK_IMM_InitVT(&disk_imm_factory.conflict_vt);
	DISK_IMM_Init();


	XDEBUG_ASSERT(strlen(DIC_FACTORY_NAME) < CF_NAME_LENGTH);
	strcpy((char *)disk_imm_factory.name, DIC_FACTORY_NAME);

	return;
}


PRVFUNC XSTATUS DIC_FACTORY_IsNewConfRequired(
	_in_	CONFLICT_FACTORY		*p_conf_factory,
			_in_		EXTENDED_CONFLICT_INFO		*p_info,
	_out_	XBOOL					*p_is_new_conf_required)
{
	XDEBUG_DEFINE_FUNC(DIC_FACTORY_IsNewConfRequired)

	XSTATUS stat = X_OK;
	int list_size;
	AL_ITERATOR			*p_itr = XNULL;
    CONFLICT            *p_conflict = XNULL;
	ARRAY_LIST_HANDLE	conf_handle;
    XBOOL               is_relevant_instance;


	XDEBUG_ASSERT(p_conf_factory);
	XDEBUG_ASSERT(p_is_new_conf_required);

	/* return value init */
	*p_is_new_conf_required = XTRUE;
    is_relevant_instance = XFALSE;

	if ((p_info->coordinator_info.cause == F_RCM_CONFLICT_CAUSE_RESOURCE_UPDATE) &&
		((p_info->rm_info.p_resource_update_info->event == E_RCM_RESOURCE_UPDATE_EVENT_DISABLED) ||
		(p_info->rm_info.p_resource_update_info->event == E_RCM_RESOURCE_UPDATE_EVENT_ENABLED)))
	{
		/* If this is an update-resource event - of enabling/disabling disk-instance - no new conflict should be created.
		Such update-events are relevant only for existing conflicts. */
		*p_is_new_conf_required = XFALSE;
	}
	else {
		stat = AL_GetSize(p_conf_factory->p_conflicts_al, &list_size);
		XERR_OK_AB(stat);

		if(list_size > 0)
		{
			/* check if there update is handled by current instance */
			stat = AL_GetIterator(p_conf_factory->p_conflicts_al, &p_itr);
			XERR_AB(stat == X_OK && p_itr);

			do{
				p_conflict = XNULL;

				/* get next handle from iterator */
				stat = AL_Iterator_GetNext(p_itr, &conf_handle);
				XERR_OK_AB(stat);

				/* process only if valid handle */
				if(conf_handle != AL_ILLEGAL_HANDLE)
				{
					/* get conflict object */
					stat = AL_GET_ELEM(p_conf_factory->p_conflicts_al,
									  conf_handle, &p_conflict);
					XERR_AB(stat == X_OK && p_conflict);

					/* check if current update is relevant for instance */
					stat = DISK_IMM_IsRelevantForInstance(p_conflict, p_info,
														  &is_relevant_instance);
					XERR_OK_AB(stat);

					if ( is_relevant_instance ) {
						/* update already handled by existing instance */
						break;
					}
				}
			}while(conf_handle != AL_ILLEGAL_HANDLE);

			/* new instance required only if no current one can handle the update*/
			*p_is_new_conf_required = CAST2BOOL(XFALSE == is_relevant_instance);
		}
	}

	XDEBUG_EXIT_POINT;

    if(p_itr)
	{
        AL_CloseIterator(p_itr);
	}

	return X_OK;	
}


