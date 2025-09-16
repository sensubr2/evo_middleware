/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Stubs for XDAT

  ===========================================================================
  \*****************************************************************************/

/*****************************************************************************\
  \Include files
  \*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdarg.h>

/* project include files */
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "xtvser_common.h"
#include "xdat.h"
#include "general.h"
#include "xdat_version.h"

#ifndef XTVSER_CONFIG_XDAT_ON

/*****************************************************************************\
  \Definitions
  \*****************************************************************************/

XDEBUG_DEFINE_VAR(XDAT)

XDEBUG_DEFINE_FILE("stubs.c",XDAT)

    /*****************************************************************************\
      \Global variables
      \*****************************************************************************/
    /* Arrays with the names of the tests / components */
#define STRINGIFY(x) #x

#undef XDAT_COMP
#define XDAT_COMP(c) STRINGIFY(c),
    char           *XDAT_component_names[] = {
	"FIRST",
#include "xdat_config_components.h"
	"LAST"
    };

#undef XDAT_TEST
//#define XDAT_TEST(c,t) STRINGIFY(c##_##t),
/* Since this is always printed with the component name, we'll only print the actual test name */
#define XDAT_TEST(c,t) STRINGIFY(t),
char           *XDAT_test_names[] = {
    "FIRST",
#include "xdat_config_tests.h"
    "LAST"
};

XBOOL           XDAT_Initialized = XFALSE;

const char *XDAT_version_str = XTVSER_VERSION_STRING("XDAT_STUB", XDAT_VERSION);

/*****************************************************************************\
  \Functions prototypes
  \*****************************************************************************/

/*===========================================================================*/
PUBFUNC         XSTATUS XDAT_Init(void)
{
    (void) XDEBUG_REGISTER(XDAT,XTRUE,EXTRA_DEBUG,XDAT_version_str,XDEBUG_UNIT_TEST_NONE);
    XDAT_Initialized = XTRUE;
    return XSTATUS_ERROR;
}

/*===========================================================================*/
PUBFUNC         XSTATUS XDAT_LOG_Store(_out_ XLONG * handle, _out_ XLONG * test_handle, _in_ XDAT_COMPONENT component, _in_ XDAT_TEST test, _in_ XDAT_LOG_LEVEL level, _in_ char *format, ...)
{
    return XSTATUS_ERROR;
}

/* XDEBUG Support function */
XSTATUS RUNTIME_GetCompId(const char *comp_name, XUCHAR * comp_id);

PRVFUNC void	GetGroupId(XDAT_COMPONENT component, XUCHAR * group)
{
    switch(component) {
#ifdef XDEBUG_LEVEL_FATAL_ENABLED
	case E_XDAT_COMPONENT_XTVFS:
	    RUNTIME_GetCompId("XFS", group);
	    break;
	case E_XDAT_COMPONENT_XCATALOG:
	    RUNTIME_GetCompId("CTLG", group);
	    break;
	case E_XDAT_COMPONENT_MDI:
	    RUNTIME_GetCompId("MDI", group);
	    break;
	case E_XDAT_COMPONENT_XDB:
	    RUNTIME_GetCompId("XDB", group);
	    break;
	case E_XDAT_COMPONENT_XDAT:
	    RUNTIME_GetCompId("XDAT", group);
	    break;
	default:
	    RUNTIME_GetCompId("XDAT", group);
	    break;
#else
	    *group = 0;
#endif
    }
    return;
}


/*===========================================================================*/
PUBFUNC         XSTATUS XDAT_LOG_Store2(_in_ XDAT_COMPONENT component, _in_ XDAT_TEST test, _in_ XDAT_LOG_LEVEL level, _in_ char *format, ...)
{
    /* We'll print this to XDebug so that components can use the same API */
    // xdebug_define_func_info ("XDAT_LOG_Store2");
    char            buffer[XDAT_LOG_LINE_SIZE];
    va_list         argp;
    int             bytes_written;
    XUCHAR _GROUP_ID_;
    XDEBUG_DEFINE_FUNC("XDAT_LOG_Store2")
	;
    CHECK_INIT;

    va_start(argp, format);
    bytes_written = vsprintf(buffer, format, argp);
    XDEBUG_ASSERT(bytes_written <= XDAT_LOG_LINE_SIZE);
    va_end(argp);

    GetGroupId(component, &_GROUP_ID_);

    switch (level) {
	case E_XDAT_LOG_LEVEL_TRACE:
#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
	    XDEBUG_FullPrintf(_GROUP_ID_,NULL, NULL, 0, XDEBUG_RAW_MSG_FLAG | XDEBUG_LEVEL_LOW_REPORT, "%s", buffer);
#endif
	    break;
	case E_XDAT_LOG_LEVEL_WARN:
#ifdef XDEBUG_LEVEL_WARNING_ENABLED
	    XDEBUG_FullPrintf(_GROUP_ID_,NULL, NULL, 0, XDEBUG_RAW_MSG_FLAG | XDEBUG_LEVEL_WARNING, "%s", buffer);
#endif
	    break;
	case E_XDAT_LOG_LEVEL_ERR:
#ifdef XDEBUG_LEVEL_ERROR_ENABLED
	    XDEBUG_FullPrintf(_GROUP_ID_,NULL, NULL, 0, XDEBUG_RAW_MSG_FLAG | XDEBUG_LEVEL_ERROR, "%s", buffer);
#endif
	    break;
	default:
	    break;
    }

    return XSTATUS_ERROR;
}

#define _GROUP_ID_ XDEBUG_G_XDAT

/*===========================================================================*/
PUBFUNC         XSTATUS XDAT_LOG_SetTestResult(_in_ XDAT_TEST test, _in_ XDAT_STATUS status, _in_ XULONG private_data)
{
    return XSTATUS_ERROR;
}

/*===========================================================================*/
PUBFUNC         XSTATUS XDAT_LOG_SetTestText(_in_ XDAT_TEST test, _in_ char *format, ...)
{
    return XSTATUS_ERROR;
}

/*===========================================================================*/
PUBFUNC         XSTATUS XDAT_LOG_GetSummary(_out_ XLONG * status, _out_ char *string)
{
    return XSTATUS_ERROR;
}

/*===========================================================================*/
PUBFUNC         XSTATUS XDAT_LOG_PrintResults(void)
{
    return XSTATUS_ERROR;
}

/*===========================================================================*/
PUBFUNC         XSTATUS XDAT_ENGINE_Run(XDAT_TEST initial)
{
    return XSTATUS_ERROR;
}

/*===========================================================================*/
PUBFUNC         XSTATUS XDAT_ENGINE_IsTestRelevant(XDAT_TEST test, XBOOL * relevant)
{
    *relevant = XFALSE;
    return XSTATUS_ERROR;
}

/*===========================================================================*/
PUBFUNC         XSTATUS XDAT_ENGINE_IsComponentRelevant(XDAT_COMPONENT component, XBOOL * relevant)
{
    *relevant = XFALSE;
    return XSTATUS_ERROR;
}

/*============================================================================*/
PUBFUNC XSTATUS XDAT_LOG_GetTestResult(XDAT_TEST test, XDAT_COMPONENT * component, XDAT_STATUS * status, XULONG * private_data)
{
    *component = (XDAT_COMPONENT) 0;
    *status = XDAT_STATUS_NOT_RUN;
    *private_data = 0;
    return XSTATUS_ERROR;
}
#else

#endif											 /* #ifndef _XDAT_H_ */
