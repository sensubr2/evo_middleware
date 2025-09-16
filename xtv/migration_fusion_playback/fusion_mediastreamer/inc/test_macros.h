/*****************************************************************************\
  Copyright (C) 2006  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================

\*****************************************************************************/

#ifndef MS_EVENTS_LOG_H
#define MS_EVENTS_LOG_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


#if MS_TEST_HOOKS_ENABLED && !(defined PC_COMPILATION)
#include "ms_test_hooks.h"

#define MS_TEST_HOOKS_ASSERT(condition) if (!(condition)) MS_TEST_HOOKS_NotifyAssert(__FILE__, __LINE__, #condition)
#define MS_TEST_HOOKS_ASSERT_ZERO(message) MS_TEST_HOOKS_NotifyAssert(__FILE__, __LINE__, message)
#define MS_TEST_HOOKS_NOTIFY_ERROR(message) MS_TEST_HOOKS_NotifyError(__FILE__, __LINE__, message)
#define MS_TEST_HOOKS_NOTIFY_VALUE(var, value) MS_TEST_HOOKS_NotifyValue(var, value)
#define MS_TEST_HOOKS_UPDATE_VALUE(var, p_value) MS_TEST_HOOKS_UpdateValue(var, p_value)

#else

#define MS_TEST_HOOKS_ASSERT(condition) do {} while(0)
#define MS_TEST_HOOKS_ASSERT_ZERO(message) do {} while(0)
#define MS_TEST_HOOKS_NOTIFY_ERROR(message) do {} while(0)
#define MS_TEST_HOOKS_NOTIFY_VALUE(var, value) do {} while(0)
#define MS_TEST_HOOKS_UPDATE_VALUE(var, p_value) do {} while(0)

#endif

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



#endif /* MS_EVENTS_LOG_H */
