/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Implementation of Tuner booking conflict factory.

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
#include "tuner_book_conf.h"
#include "jobs_api.h"
#include "job.h"
#include "recording_job.h"
#include "xtv1_037.h"
#include "plugin_factories.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* Debug information */
XDEBUG_DEFINE_FILE("tuner_book_factory.c", RCM)

#define TBC_FACTORY_NAME "TBC Factory"
/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/* Tuner Booking Conflict Factory (singleton) */
static CONFLICT_FACTORY tuner_book_factory;

/* Define the disk conflict container */
static ARRAY_LIST tuner_book_conf_container;
/* Nurit: temp patch until isRelevant API is added */
AL_PRE_INIT_MACRO (TUNER_BOOK_CONFLICT, (MAX_TUNER_BOOK_CONFLICTS + 1),
				   tuner_book_conf_buffer)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS TBC_FACTORY_IsNewConfRequired(
	_in_	CONFLICT_FACTORY		*p_conf_factory,
	_in_	EXTENDED_CONFLICT_INFO	*p_info,
	_out_	XBOOL					*p_is_new_conf_required);

PRVFUNC XSTATUS TUNER_BOOK_FACTORY_InitFactory(_in_ int max_conflicts);

/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

PUBFUNC XSTATUS TUNER_BOOK_FACTORY_GetFactory(
	_in_	int					max_num_conflicts,
	_out_	CONFLICT_FACTORY	**p_factory_addr)
{
	*p_factory_addr = &tuner_book_factory;
	return TUNER_BOOK_FACTORY_InitFactory(max_num_conflicts);
}

/*****************************************************************************/
/* Private functions implementation */
/*****************************************************************************/

/*===========================================================================*/
PRVFUNC XSTATUS TUNER_BOOK_FACTORY_InitFactory(_in_ int max_conflicts)
{
	XDEBUG_DEFINE_FUNC(InitFactory)
	XSTATUS stat = X_ERROR;

	XERR_AB(MAX_TUNER_BOOK_CONFLICTS >= max_conflicts);

	/* Init disk conflicts container */
	AL_INIT_MACRO(tuner_book_conf_container, TUNER_BOOK_CONFLICT, \
        (MAX_TUNER_BOOK_CONFLICTS + 1), tuner_book_conf_buffer);

	tuner_book_factory.is_new_conf_required = TBC_FACTORY_IsNewConfRequired;
	tuner_book_factory.p_conflicts_al = &tuner_book_conf_container;

	/* The factory preserves space for MAX_TUNER_BOOK_CONFLICTS + 1 conflicts
	while the effective limitation on the number of conflicts is max_conflicts,
	because when CM tries to open a conflict it iterates through all factories 
	and tries to initiate a conflict. Currently this factory does not filter the
	construction, instead it creates a new conflict that may declare itself as
	irrelevant. In such a case the allocated memory is in the factory's side 
	only. The conflict itself will allocate further resources (TST) only if 
	conflict is relevant, therefore it can use the run-time limit as is. */
	stat = TUNER_BOOK_CONF_Init(max_conflicts, 
		&(tuner_book_factory.conflict_vt));
	XERR_OK_AB(stat);

	XDEBUG_ASSERT(strlen(TBC_FACTORY_NAME) < CF_NAME_LENGTH);
	strcpy( (char*)tuner_book_factory.name, TBC_FACTORY_NAME);

	stat = X_OK;

	XDEBUG_EXIT_POINT;

	return stat;
}

PRVFUNC XSTATUS TBC_FACTORY_IsNewConfRequired(
	_in_	CONFLICT_FACTORY		*p_conf_factory,
	_in_	EXTENDED_CONFLICT_INFO	*p_info,
	_out_	XBOOL					*p_is_new_conf_required)
{
	/* XDEBUG_DEFINE_FUNC(TBC_FACTORY_IsNewConfRequired) */

	
/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conf_factory;
	p_rcm_un_used_var = (char*)p_info;

	*p_is_new_conf_required = XTRUE;

	return X_OK;
}

