/* project include files */
#include "xdebug_ng.h"
#include "resource_uses.h"
#include "conflict_factory.h"
#include "plugin_factories.h"
#include "rcc.h"

/*****************************************************************************\
\Constants
\*****************************************************************************/
/* Debug information */
XDEBUG_DEFINE_FILE("rcc_factory.c", RCM)

#define RCC_FACTORY_NAME    "RCC_Factory"

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* Next 2 lines is only for warning removal 'unused variable'*/
extern char*            p_rcm_un_used_var;
extern XULONG           rcm_un_used_var;

/* Tuner Immediate Conflict Factory (singleton) */
static CONFLICT_FACTORY rcc_factory;

/* Define the tuner immediate conflict container */
static ARRAY_LIST       rcc_container;
AL_PRE_INIT_MACRO(ResCheckConf_t, RIC_MAX_CONCURRENT, rcc_buffer)
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC XSTATUS RCC_FACTORY_IsNewConfRequired(_in_ CONFLICT_FACTORY*          p_conf_factory,
                                              _in_ EXTENDED_CONFLICT_INFO*    p_info,
                                              _out_ XBOOL*                    p_is_new_conf_required);

PRVFUNC void    RCC_FACTORY_InitFactory(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
PUBFUNC void RCC_FACTORY_GetFactory(_out_ CONFLICT_FACTORY **    p_factory)
{
    RCC_FACTORY_InitFactory();

    *p_factory = &rcc_factory;
    return;
}

/*****************************************************************************/
/* Private functions implementation */
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC void RCC_FACTORY_InitFactory(void)
/*!<
  \Description: Initialize the facotry
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(RCC_FACTORY_InitFactory)
    /* Init disk conflicts container */
    AL_INIT_MACRO(rcc_container, ResCheckConf_t, RIC_MAX_CONCURRENT, rcc_buffer);

    rcc_factory.is_new_conf_required = RCC_FACTORY_IsNewConfRequired;

    rcc_factory.p_conflicts_al = &rcc_container;

    RCC_Init(&rcc_factory.conflict_vt);

    XDEBUG_ASSERT(strlen(RCC_FACTORY_NAME) < CF_NAME_LENGTH);
    strcpy((char*) rcc_factory.name, RCC_FACTORY_NAME);

    return;
}

PRVFUNC XSTATUS RCC_FACTORY_IsNewConfRequired(_in_ CONFLICT_FACTORY*          p_conf_factory,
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

