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
#include "tuner_imm_conf.h"
#include "resource_uses.h"
#include "conflict_factory.h"
#include "plugin_factories.h"

/*****************************************************************************\
\Constants
\*****************************************************************************/
/* Debug information */
XDEBUG_DEFINE_FILE("tuner_imm_factory.c", RCM)

#define TIC_FACTORY_NAME "TIC Factory"
/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char		*p_rcm_un_used_var;
extern XULONG	rcm_un_used_var;

/* Tuner Immediate Conflict Factory (singleton) */
static CONFLICT_FACTORY tuner_imm_factory;

/* Define the tuner immediate conflict container */
static ARRAY_LIST tuner_imm_conf_container;
AL_PRE_INIT_MACRO (TUNER_IMM_CONFLICT, TUNER_IMM_CONF_MAX_CONCURRENT, 
				   tuner_imm_conf_buffer)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS TIC_FACTORY_IsNewConfRequired(
	_in_	CONFLICT_FACTORY		*p_conf_factory,
	_in_	EXTENDED_CONFLICT_INFO	*p_info,
	_out_	XBOOL					*p_is_new_conf_required);
PRVFUNC void TUNER_IMM_FACTORY_InitFactory(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC void TUNER_IMM_FACTORY_GetFactory(
		_out_		CONFLICT_FACTORY			**p_factory)
{
	TUNER_IMM_FACTORY_InitFactory();
	*p_factory = &tuner_imm_factory;
	return;
}

/*****************************************************************************/
/* Private functions implementation */
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC void TUNER_IMM_FACTORY_InitFactory(void)
/*!<
  \Description: Initialize the facotry
  \Parameters: 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(InitFactory)
	
	/* Init disk conflicts container */
	AL_INIT_MACRO(tuner_imm_conf_container, TUNER_IMM_CONFLICT, \
		TUNER_IMM_CONF_MAX_CONCURRENT, tuner_imm_conf_buffer);

	tuner_imm_factory.is_new_conf_required = TIC_FACTORY_IsNewConfRequired;
	tuner_imm_factory.p_conflicts_al = &tuner_imm_conf_container;

	TICF_Init(&tuner_imm_factory.conflict_vt);

    XDEBUG_ASSERT(strlen(TIC_FACTORY_NAME) < CF_NAME_LENGTH);
	strcpy((char *)tuner_imm_factory.name, TIC_FACTORY_NAME);

	return;
}

PRVFUNC XSTATUS TIC_FACTORY_IsNewConfRequired(
	_in_	CONFLICT_FACTORY		*p_conf_factory,
	_in_	EXTENDED_CONFLICT_INFO	*p_info,
	_out_	XBOOL					*p_is_new_conf_required)
{
	/*XDEBUG_DEFINE_FUNC(TIC_FACTORY_IsNewConfRequired)*/

		
	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var = (char*)p_conf_factory;
	p_rcm_un_used_var = (char*)p_info;

	*p_is_new_conf_required = XTRUE;

	return X_OK;
}


