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
#include "decoder_imm_conf.h"
#include "resource_uses.h"
#include "conflict_factory.h"
#include "plugin_factories.h"

/*****************************************************************************\
   \Constants
\*****************************************************************************/
/* Debug information */
XDEBUG_DEFINE_FILE("decoder_imm_factory.c", RCM)

#define DECIC_FACTORY_NAME    "DECIC Factory"
/*****************************************************************************\
   \Variables
\*****************************************************************************/

/* Next 2 lines is only for warning removal 'unused variable'*/
extern char             *p_rcm_un_used_var;
extern XULONG rcm_un_used_var;

/* Decoder Immediate Conflict Factory (singleton) */
static CONFLICT_FACTORY decoder_imm_factory;

/* Define the tuner immediate conflict container */
static ARRAY_LIST decoder_imm_conf_container;
AL_PRE_INIT_MACRO(DECODER_IMM_CONFLICT, DECODER_IMM_CONF_MAX_CONCURRENT,
				  decoder_imm_conf_buffer)

/*****************************************************************************\
   \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS DECIC_FACTORY_IsNewConfRequired(
	_in_ CONFLICT_FACTORY                *p_conf_factory,
	_in_ EXTENDED_CONFLICT_INFO  *p_info,
	_out_ XBOOL                                   *p_is_new_conf_required);
PRVFUNC void DECODER_IMM_FACTORY_InitFactory(void);

/*****************************************************************************\
   \Functions bodies
\*****************************************************************************/

PUBFUNC void DECODER_IMM_FACTORY_GetFactory(
	_out_ CONFLICT_FACTORY                        **p_factory)
{
	DECODER_IMM_FACTORY_InitFactory();
	*p_factory = &decoder_imm_factory;
	return;
}

/*****************************************************************************/
/* Private functions implementation */
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC void DECODER_IMM_FACTORY_InitFactory(void)
/*!<
   \Description: Initialize the facotry
   \Parameters:
   \Returns:
 \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(InitFactory)

	/* Init disk conflicts container */
	AL_INIT_MACRO(decoder_imm_conf_container, DECODER_IMM_CONFLICT,	\
				  DECODER_IMM_CONF_MAX_CONCURRENT, decoder_imm_conf_buffer);

	decoder_imm_factory.is_new_conf_required	= DECIC_FACTORY_IsNewConfRequired;
	decoder_imm_factory.p_conflicts_al			= &decoder_imm_conf_container;

	DECODER_IMM_CONF_Init(&decoder_imm_factory.conflict_vt);

	XDEBUG_ASSERT(strlen(DECIC_FACTORY_NAME) < CF_NAME_LENGTH);
	strcpy((char *) decoder_imm_factory.name, DECIC_FACTORY_NAME);

	return;
}

PRVFUNC XSTATUS DECIC_FACTORY_IsNewConfRequired(
	_in_ CONFLICT_FACTORY                *p_conf_factory,
	_in_ EXTENDED_CONFLICT_INFO  *p_info,
	_out_ XBOOL                                   *p_is_new_conf_required)
{
	/*XDEBUG_DEFINE_FUNC(DECIC_FACTORY_IsNewConfRequired)*/


	/* Next 2 lines is only for warning removal 'unused variable'*/
	p_rcm_un_used_var	= (char *) p_conf_factory;
	p_rcm_un_used_var	= (char *) p_info;

	*p_is_new_conf_required = XTRUE;

	return X_OK;
}



