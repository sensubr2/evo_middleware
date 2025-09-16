/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "conflict_factory.h"
#include "disk_book_conf.h"
#include "array_list.h"
#include "plugin_factories.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* Debug information */
XDEBUG_DEFINE_FILE("disk_book_factory.c", RCM)

#define DBC_FACTORY_NAME "DBC Factory"
/*****************************************************************************\
  \Constants	
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/* Disk Booking Conflict Factory (singleton) */
static CONFLICT_FACTORY disk_book_factory;

/* Define the disk conflict container */
static ARRAY_LIST disk_conf_container;
#ifdef RCM_PATCHES
/* temporary increase conflict instances num until isRelevant API is added */
AL_PRE_INIT_MACRO (DISK_BOOK_CONFLICT, (MAX_CLIENT_INSTANCES + 1),
				   disk_book_conf_buffer)
#endif

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS DBC_FACTORY_IsNewConfRequired(
	_in_	CONFLICT_FACTORY		*p_conf_factory,
	_in_	EXTENDED_CONFLICT_INFO	*p_info,
	_out_	XBOOL					*p_is_new_conf_required);
PRVFUNC void DISK_BOOK_FACTORY_InitFactory(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC void DISK_BOOK_FACTORY_GetFactory(
		_out_		CONFLICT_FACTORY			**p_factory)
{
	DISK_BOOK_FACTORY_InitFactory();
	*p_factory = &disk_book_factory;
	return;
}

/*===========================================================================*/
PRVFUNC void DISK_BOOK_FACTORY_InitFactory(void)
{
	XDEBUG_DEFINE_FUNC(InitFactory)

	/* Init disk conflicts container */
	AL_INIT_MACRO(disk_conf_container, DISK_BOOK_CONFLICT, \
        (MAX_CLIENT_INSTANCES + 1), disk_book_conf_buffer);

	disk_book_factory.is_new_conf_required = DBC_FACTORY_IsNewConfRequired;
	disk_book_factory.p_conflicts_al = &disk_conf_container;

	DISK_BOOK_InitVT(&disk_book_factory.conflict_vt);

    XDEBUG_ASSERT(strlen(DBC_FACTORY_NAME) < CF_NAME_LENGTH);
    strcpy((char *)disk_book_factory.name, DBC_FACTORY_NAME);

	return;
}


/*****************************************************************************/
/* Private functions implementation */
/*****************************************************************************/

PRVFUNC XSTATUS DBC_FACTORY_IsNewConfRequired(
	_in_	CONFLICT_FACTORY		*p_conf_factory,
			_in_		EXTENDED_CONFLICT_INFO		*p_info,
	_out_	XBOOL					*p_is_new_conf_required)
{
	XDEBUG_DEFINE_FUNC(DBC_FACTORY_IsNewConfRequired)

	XDEBUG_ASSERT(p_is_new_conf_required);

	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conf_factory;
	p_rcm_un_used_var = (char*)p_info;

	*p_is_new_conf_required = XTRUE;

	return X_OK;	
}

