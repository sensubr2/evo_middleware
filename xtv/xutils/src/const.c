/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: Const.c $    $Revision: 13 $
  VSS last change:    $Author: Dkharito $    $Date: 1/07/04 9:58p $    $Modtime: 1/07/04 9:06p $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xutils_common.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("CONST", XUTL)


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
const XDATA* XDATA_MakeConst (_in_ XDATA* pXdata_param)
{
	XDEBUG_DEFINE_FUNC(XDATA_MakeConst)

	const XDATA* const_xdata_param = pXdata_param;

    return const_xdata_param;
}

/*===========================================================================*/
const XCDATA* XCDATA_MakeConst (_in_ XCDATA* pXcdata_param)
{
	XDEBUG_DEFINE_FUNC(XCDATA_MakeConst)

	const XCDATA* const_xcdata_param = pXcdata_param;

    return const_xcdata_param;
}

/*===========================================================================*/
const XLOCATOR* XLOCATOR_MakeConst (_in_ XLOCATOR* pXlocator_param)
{
	XDEBUG_DEFINE_FUNC(XLOCATOR_MakeConst)

	const XLOCATOR* const_xlocator_param = pXlocator_param;

    return const_xlocator_param;
}

/*===========================================================================*/
const XLOCATOR_EVENT* XLOCATOR_EVENT_MakeConst (_in_ XLOCATOR_EVENT* pXlocator_param)
{
	XDEBUG_DEFINE_FUNC(XLOCATOR_EVENT_MakeConst)

	const XLOCATOR_EVENT* const_xlocator_param = pXlocator_param;

    return const_xlocator_param;
}

/*===========================================================================*/
const char* XCHAR_MakeConst (_in_ XCHAR* pXchar_param)
{
	XDEBUG_DEFINE_FUNC(XCHAR_MakeConst)

	const char* const_xchar_param = (char*)pXchar_param;

    return const_xchar_param;
}
