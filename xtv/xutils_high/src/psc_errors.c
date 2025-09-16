/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  \File       : psc_errors.c
  \Created    : March 20, 2005 11:16:25
  \Author     : S.Starik
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  $History: $
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "xutils_common.h"
#include "pscser_common.h"
#include "xt_t048.h"
#include "xutils.h"
#if defined (XTVSER_CONFIG_MW_OPENTV) || defined (__OPTVX_H__) /* OpenTv compilation */
#include "ocp.h"
#endif


XDEBUG_DEFINE_FILE(__FILE__, UTLH)


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* local ( static ) */

static XSTATUS Psc_fatal_stat = X_OK;
static XUCHAR Psc_fatal_str [XUTIL_FATAL_ERROR_STRING_MAX_LEN];


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/* local ( static ) */

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS PSC_SetFatalErrorInfo (XSTATUS status, XSTRING str) // 
{
	XDEBUG_DEFINE_FUNC(PSC_SetFatalErrorInfo)

    XSTATUS stat = X_OK;
    /*same state*/
    if (Psc_fatal_stat == status)
        return stat;
    /*another fatal error*/
    if ((Psc_fatal_stat != X_OK) && (status != X_OK)) {
        XDEBUG_ERROR_2(0u,"MORE-FATAL-ERROR:%s [0x%x]\n", str, status);
        return stat;
    }

    if (status != X_OK) {
        Psc_fatal_stat = status;
        if (str != XNULL)
            strncpy ((char*)Psc_fatal_str, (char*)str, XUTIL_FATAL_ERROR_STRING_MAX_LEN);
        XDEBUG_HIGH_REPORT_2(0u,"QC:FATAL-ERROR:%s [0x%x]\n", str, status);
		stat = XUTIL_SetFatalErrorInfo (Psc_fatal_stat, Psc_fatal_str);
    }
    else {
        Psc_fatal_stat = X_OK;
        if (str != XNULL)
            strncpy ((char*)Psc_fatal_str, (char*)str, XUTIL_FATAL_ERROR_STRING_MAX_LEN);
        XDEBUG_ERROR_2(0u,"FATAL-SOLVED:%s [%d]\n", str, status);
    }
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSC_GetFatalErrorInfo (XSTATUS *status, XSTRING str)
{
	XDEBUG_DEFINE_FUNC(PSC_GetFatalErrorInfo)

    XSTATUS stat = X_OK;
    *status = Psc_fatal_stat;
    strncpy ((char*)str, (char*)Psc_fatal_str, XUTIL_FATAL_ERROR_STRING_MAX_LEN);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSC_GetFatalError (void)
{
	XDEBUG_DEFINE_FUNC(PSC_GetFatalError)

#ifdef DEBUG
    if (Psc_fatal_stat != X_OK) {
        XDEBUG_ERROR_3(0u,"PSC IN FATAL ERROR:%s [%d=0x%x]\n", Psc_fatal_str,
			Psc_fatal_stat, Psc_fatal_stat);
    }
#endif
    return Psc_fatal_stat;

}


/*===========================================================================*/




 


/* EOF */
