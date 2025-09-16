/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Implementation of a Reminder Booking Conflict
  Factory.

  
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
#include "reminder_book_conf.h"
#include "jobs_api.h"
#include "job.h"
#include "recording_job.h"
#include "plugin_factories.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* Debug information */
XDEBUG_DEFINE_FILE("reminder_book_factory.c", RCM)

#define RBC_FACTORY_NAME "RBC Factory"
/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/* Reminder Booking Conflict Factory (singleton) */
static CONFLICT_FACTORY reminder_book_factory;

/* Define the reminder conflict container */
static ARRAY_LIST reminder_conf_container;
/* temporary increase conflict instances num until isRelevant API is added */
AL_PRE_INIT_MACRO (REMINDER_BOOK_CONFLICT, (MAX_CLIENT_INSTANCES + 1),
				   reminder_book_conf_buffer)
			  
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS RBC_FACTORY_IsNewConfRequired(
	_in_	CONFLICT_FACTORY		*p_conf_factory,
			_in_		EXTENDED_CONFLICT_INFO		*p_info,
	_out_	XBOOL					*p_is_new_conf_required);
PRVFUNC void REMINDER_BOOK_FACTORY_InitFactory(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC void REMINDER_BOOK_FACTORY_GetFactory(
		_out_		CONFLICT_FACTORY			**p_factory)
{
	REMINDER_BOOK_FACTORY_InitFactory();
	*p_factory = &reminder_book_factory;
	return;
}

/*****************************************************************************/
/* Private functions implementation */
/*****************************************************************************/

/*===========================================================================*/
PRVFUNC void REMINDER_BOOK_FACTORY_InitFactory(void)
{
	XDEBUG_DEFINE_FUNC(InitFactory)

	/* Init disk conflicts container */
	AL_INIT_MACRO(reminder_conf_container, REMINDER_BOOK_CONFLICT, \
        (MAX_CLIENT_INSTANCES + 1), reminder_book_conf_buffer);

	reminder_book_factory.is_new_conf_required = RBC_FACTORY_IsNewConfRequired;
	reminder_book_factory.p_conflicts_al = &reminder_conf_container;

	REMINDER_BOOK_InitVT(&reminder_book_factory.conflict_vt);

    XDEBUG_ASSERT(strlen(RBC_FACTORY_NAME) < CF_NAME_LENGTH);
    strcpy((char *)reminder_book_factory.name, RBC_FACTORY_NAME);

	return;
}


PRVFUNC XSTATUS RBC_FACTORY_IsNewConfRequired(
	_in_	CONFLICT_FACTORY		*p_conf_factory,
			_in_		EXTENDED_CONFLICT_INFO		*p_info,
	_out_	XBOOL					*p_is_new_conf_required)
{
	XDEBUG_DEFINE_FUNC(RBC_FACTORY_IsNewConfRequired)

	XDEBUG_ASSERT(p_is_new_conf_required);

	
	/* Next line is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conf_factory;
	p_rcm_un_used_var = (char*)p_info;

	*p_is_new_conf_required = XTRUE;

	return X_OK;
}


