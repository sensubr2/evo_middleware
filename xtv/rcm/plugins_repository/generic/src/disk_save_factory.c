/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Implementation of a disk save conflict factory.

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
#include "disk_save_conf.h"
#include "plugin_factories.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* Debug information */
XDEBUG_DEFINE_FILE("disk_save_factory.c", RCM)

#define DSC_FACTORY_NAME "DSC Factory"

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/* Disk Save Conflict Factory (singleton) */
static CONFLICT_FACTORY disk_save_factory;

/* Define the disk conflict container */
static ARRAY_LIST disk_save_container;


#ifndef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
AL_PRE_INIT_MACRO (DISK_SAVE_CONFLICT, (MAX_CLIENT_INSTANCES + 1),disk_save_conf_buffer)
#else
AL_PRE_INIT_NEW_MACRO (DISK_SAVE_CONFLICT, (MAX_CLIENT_INSTANCES + 1),disk_save_conf_buffer)
extern unsigned long rcm_memory;
#endif


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS DSC_FACTORY_IsNewConfRequired(
                        _in_    CONFLICT_FACTORY        *p_conf_factory,
                        _in_    EXTENDED_CONFLICT_INFO  *p_info,
                        _out_   XBOOL                   *p_is_new_conf_required);
PRVFUNC void DISK_SAVE_FACTORY_InitFactory(void);


#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
PUBFUNC XSTATUS FreeDiskFactoryGlobalMemory(void);
#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC void DISK_SAVE_FACTORY_GetFactory(
		_out_		CONFLICT_FACTORY			**p_factory)
{
	DISK_SAVE_FACTORY_InitFactory();
    *p_factory = &disk_save_factory;
	return;
}

/*****************************************************************************/
/* Private functions implementation */
/*****************************************************************************/

/*===========================================================================*/
PRVFUNC void DISK_SAVE_FACTORY_InitFactory(void)
{
	XDEBUG_DEFINE_FUNC(InitFactory)

#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
	headers_disk_save_conf_buffer = (ARRAY_LIST_NODE_HEADER *) xcalloc(sizeof(ARRAY_LIST_NODE_HEADER),MAX_CLIENT_INSTANCES + 1); 
	objects_disk_save_conf_buffer  = (DISK_SAVE_CONFLICT *)xcalloc( sizeof(DISK_SAVE_CONFLICT),MAX_CLIENT_INSTANCES + 1);
#endif

     /* Save pVOD conflict requires an instance for each conflict check */
    AL_INIT_MACRO(disk_save_container, DISK_SAVE_CONFLICT,
                  (MAX_CLIENT_INSTANCES + 1), disk_save_conf_buffer);

    disk_save_factory.is_new_conf_required = DSC_FACTORY_IsNewConfRequired;
    disk_save_factory.p_conflicts_al = &disk_save_container;

    DISK_SAVE_InitVT(&disk_save_factory.conflict_vt);
    DISK_SAVE_Init();

    XDEBUG_ASSERT(strlen(DSC_FACTORY_NAME) < CF_NAME_LENGTH);
    strcpy((char *)disk_save_factory.name, DSC_FACTORY_NAME);

	return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DSC_FACTORY_IsNewConfRequired(
                    _in_    CONFLICT_FACTORY        *p_conf_factory,
                    _in_    EXTENDED_CONFLICT_INFO  *p_info,
                    _out_   XBOOL                   *p_is_new_conf_required)
{
    XDEBUG_DEFINE_FUNC(DSC_FACTORY_IsNewConfRequired)

	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conf_factory;
	p_rcm_un_used_var = (char*)p_info;

	/* return value init */
	*p_is_new_conf_required = XTRUE;

	return X_OK;
}


#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
PUBFUNC XSTATUS FreeDiskFactoryGlobalMemory(void)
{

	XDEBUG_DEFINE_FUNC(FreeDiskFactoryGlobalMemory)
	XSTATUS			stat = X_OK;

      	xfree(headers_disk_save_conf_buffer);
 	headers_disk_save_conf_buffer = NULL;
       xfree(objects_disk_save_conf_buffer);	
	objects_disk_save_conf_buffer  = NULL;

	return stat;
}

#endif



