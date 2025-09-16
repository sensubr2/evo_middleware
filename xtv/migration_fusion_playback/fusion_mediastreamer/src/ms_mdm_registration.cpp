/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
extern "C"{
#include "ms_xdebug.h"
#include "ms_types.h"
#include "cdi_server.h"
} /* extern "C" */

#include "event_mgr.hpp"
#include "ms_mdm_registration.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_MDM_REGISTRATION_FILE_ID, "MS_MDM_REGISTRATION");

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
void MDMRegistration::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MDMRegistration::Init");
    XDEBUG_TRACE1_0("In");
    IPTVInputInit();
}

/*===========================================================================*/
void MDMRegistration::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MDMRegistration::Term");
    XDEBUG_TRACE1_0("In");
    IPTVInputTerm();
}

/*===========================================================================*/
void MDMRegistration::RegisterIPTVInputCallback(
    _in_ CDISERVER_NFY_DATA *)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MDMRegistration::RegisterIPTVInputCallback");
    XDEBUG_TRACE1_0("In");
}

/*===========================================================================*/
void MDMRegistration::IPTVInputInit(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MDMRegistration::IPTVInputInit");
    XDEBUG_TRACE3_0("in");
    EVENTMGR::CallNfyFunc(IPTVInputInitEventManagerCallback, NULL, NULL, 0);
}

/*===========================================================================*/
void MDMRegistration::IPTVInputInitEventManagerCallback(
    _in_ EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MDMRegistration::IPTVInputInitEventManagerCallback");
    XDEBUG_TRACE3_0("in");
    CDISERVER_RegisterIPTVInput(RegisterIPTVInputCallback, NULL);
}

/*===========================================================================*/
void MDMRegistration::IPTVInputTerm(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MDMRegistration::IPTVInputTerm");
    XDEBUG_TRACE3_0("in");
    EVENTMGR::CallNfyFunc(IPTVInputTermEventManagerCallback, NULL, NULL, 0);
}

/*===========================================================================*/
void MDMRegistration::IPTVInputTermEventManagerCallback(
    _in_ EVENTMGR_NFY_DATA nfy_data)
{
    /* at the current, there is nothing to do upon termination */
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MDMRegistration::IPTVInputTermEventManagerCallback");
    XDEBUG_TRACE3_0("in");
}
