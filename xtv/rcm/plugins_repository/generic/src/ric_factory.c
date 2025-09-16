/* project include files */
#include "xdebug_ng.h"
#include "tuner_imm_conf.h"
#include "ric.h"
#include "resource_uses.h"
#include "conflict_factory.h"
#include "plugin_factories.h"

/*****************************************************************************\
\Constants
\*****************************************************************************/
/* Debug information */
XDEBUG_DEFINE_FILE("ric_factory.c", RCM)

#define RIC_FACTORY_NAME    "RIC_Factory"

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* Next 2 lines is only for warning removal 'unused variable'*/
extern char*            p_rcm_un_used_var;
extern XULONG           rcm_un_used_var;

/* Tuner Immediate Conflict Factory (singleton) */
static CONFLICT_FACTORY ric_factory;

/* Define the tuner immediate conflict container */
static ARRAY_LIST       ric_container;
AL_PRE_INIT_MACRO(ResImmConf_t, RIC_MAX_CONCURRENT, ric_buffer)
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC void RIC_FACTORY_GetFactory(_out_ CONFLICT_FACTORY **    p_factory);

PRVFUNC XSTATUS RIC_FACTORY_IsNewConfRequired(_in_ CONFLICT_FACTORY*          p_conf_factory,
                                              _in_ EXTENDED_CONFLICT_INFO*    p_info,
                                              _out_ XBOOL*                    p_is_new_conf_required);

PRVFUNC void    RIC_FACTORY_InitFactory(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
PUBFUNC void RIC_FACTORY_GetFactory(_out_ CONFLICT_FACTORY **    p_factory)
{
    RIC_FACTORY_InitFactory();

    *p_factory = &ric_factory;
    return;
}

/*****************************************************************************/
/* Private functions implementation */
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC void RIC_FACTORY_InitFactory(void)
/*!<
  \Description: Initialize the facotry
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(RIC_FACTORY_InitFactory)
    /* Init disk conflicts container */
    AL_INIT_MACRO(ric_container, ResImmConf_t, RIC_MAX_CONCURRENT, ric_buffer);

    ric_factory.is_new_conf_required = RIC_FACTORY_IsNewConfRequired;

    ric_factory.p_conflicts_al = &ric_container;

    RIC_Init(&ric_factory.conflict_vt);

    XDEBUG_ASSERT(strlen(RIC_FACTORY_NAME) < CF_NAME_LENGTH);
    strcpy((char*) ric_factory.name, RIC_FACTORY_NAME);

    return;
}

PRVFUNC XSTATUS RIC_FACTORY_IsNewConfRequired(_in_ CONFLICT_FACTORY*          p_conf_factory,
                                              _in_ EXTENDED_CONFLICT_INFO*    p_info,
                                              _out_ XBOOL*                    p_is_new_conf_required)
{
    /*XDEBUG_DEFINE_FUNC(TIC_FACTORY_IsNewConfRequired)*/
    /* Next 2 lines is only for warning removal 'unused variable'*/
    p_rcm_un_used_var = (char*) p_conf_factory;
    p_rcm_un_used_var = (char*) p_info;

    *p_is_new_conf_required = XTRUE;

    return X_OK;
}
