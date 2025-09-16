/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:
    Set of functions for converting of variable different types to string.
  ===========================================================================
  \File       : pvr_type2str.c
  \Created    : October 10, 2007
  \Author     : D.Feldstern
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "pvr_common.h"
#include "pscser_common.h"
#include "uplayer.h"
#include "pvr_type2str.h"
#include "xinfo.h"
#include "ctlg.h"
#include "live.h"
#include "tv_core.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("PVR_TYPECON", PVR)


#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* local ( static ) */



/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* local ( static ) */


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/* local ( static ) */


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
PUBFUNC PLAYER_ERROR_REASON Pvr_convertUplayerErrorResult(XRECORD_REASON reason)
{
	XDEBUG_DEFINE_FUNC("Pvr_convertUplayerErrorResult")

    PLAYER_ERROR_REASON player_reason;

    switch (reason)
    {
        case E_REC_ERR_REASON_OKAY:
            player_reason = PLAYER_ERROR_REASON_OK;
            break;
        case E_REC_WARN_REASON_TUNE_FAILED:
            player_reason = PLAYER_ERROR_REASON_TUNE_FAILED;
            break;
        case E_REC_WARN_REASON_SERVICE_NON_AVAILABLE:
            player_reason = PLAYER_ERROR_REASON_SERVICE_NON_AVAILABLE;
            break;
        case E_REC_WARN_REASON_SERVICE_FAILED:
            player_reason = PLAYER_ERROR_REASON_SERVICE_FAILED;
            break;
        case E_REC_ERR_SVL_INDEX_FAIL:
            player_reason = PLAYER_ERROR_REASON_SVL_INDEX_FAIL;
            break;
        case E_REC_ERR_SVL_FAIL:
            player_reason = PLAYER_ERROR_REASON_SVL_FAIL;
            break;
        case E_REC_WARN_REASON_UNKNOWN:
            player_reason = PLAYER_ERROR_REASON_UNKNOWN;
            break;
        case E_REC_ERR_REASON_NO_DISK:
            player_reason = PLAYER_ERROR_REASON_NO_DISK_SPACE;
            break;
        case E_XREC_ERR_IP_HTTP_REQUEST_TIMED_OUT:
            player_reason = PLAYER_ERROR_REASON_CONNECTION_ERROR;
            break;
        case E_XREC_ERR_IP_HTTP_BAD_REQUEST:
            player_reason = PLAYER_ERROR_REASON_IP_HTTP_BAD_REQUEST;
            break;
        case E_XREC_ERR_IP_HTTP_PROTOCOL_ERR:
            player_reason = PLAYER_ERROR_REASON_IP_HTTP_PROTOCOL_ERR;
            break;
        case E_XREC_ERR_IP_CONNECT_REQ_FAILED:
            player_reason = PLAYER_ERROR_REASON_IP_CONNECT_REQ_FAILED;
            break;
        case E_XREC_ERR_IP_CONTENT_NOT_FOUND:
            player_reason = PLAYER_ERROR_REASON_IP_CONTENT_NOT_FOUND;
            break;
        case E_XREC_ERR_IP_INVALID_URL:
            player_reason = PLAYER_ERROR_REASON_IP_INVALID_URL;
            break;
        case E_XREC_ERR_IP_OBJECT_REDIRECTED:
            player_reason = PLAYER_ERROR_REASON_IP_OBJECT_REDIRECTED;
            break;
        case E_XREC_ERR_IP_HTTP_INTERNAL_ERROR:
            player_reason = PLAYER_ERROR_REASON_IP_HTTP_INTERNAL_ERROR;
            break;
        case E_XREC_ERR_IP_SERVER_ERROR:
            player_reason = PLAYER_ERROR_REASON_IP_SERVER_ERROR;
            break;
        case E_XREC_ERR_IP_NETWORK_DOWN:
            player_reason = PLAYER_ERROR_REASON_IP_NETWORK_DOWN;
            break;
        case E_XREC_ERR_IP_CONNECTION_REFUSED:
            player_reason = PLAYER_ERROR_REASON_IP_CONNECTION_REFUSED;
            break;
        case E_XREC_ERR_IP_ACCESS_DENIED:
            player_reason = PLAYER_ERROR_REASON_IP_ACCESS_DENIED;
            break;
        case XCONN_STOP_RESULT_ERROR_NAME_LOOKUP_FAILED:
            player_reason = PLAYER_ERROR_REASON_IP_DNS_FAILED;
            break;
        case XCONN_STOP_RESULT_ERROR_HTTP_CONTENT_GONE:
            player_reason = PLAYER_ERROR_REASON_IP_CONTENT_GONE;
            break;
        case XCONN_STOP_RESULT_ERROR_UNSPECIFIED_IP_ERROR:
            player_reason = PLAYER_ERROR_REASON_IP_ERROR_UNSPECIFIED;
            break;
        case E_XREC_ERR_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE:
            player_reason = PLAYER_ERROR_REASON_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE;
            break;
        case E_XREC_ERR_ABR_META_DATA_IS_NOT_AVAILABLE:
            player_reason = PLAYER_ERROR_REASON_ABR_META_DATA_IS_NOT_AVAILABLE;
            break;
        case E_XREC_ERR_PMT_IS_NOT_AVAILABLE:
            player_reason = PLAYER_ERROR_REASON_PMT_IS_NOT_AVAILABLE;
            break;
        case E_XREC_ERR_EVENT_UNDERFLOW :
            player_reason = PLAYER_ERROR_REASON_UNDERFLOW;
            break;
        case E_XREC_WARN_DRM_LICENSE_LOCALISATION_NOT_ALLOWED:
            player_reason = PLAYER_ERROR_REASON_DRM_LICENSE_LOCALISATION_NOT_ALLOWED ;
            break;
        case E_XREC_WARN_DRM_NOT_ENTITLED:
            player_reason = PLAYER_ERROR_REASON_DRM_NOT_ENTITLED ;
            break;
        case E_XREC_WARN_DRM_ENTITLEMENT_EXPIRED:
            player_reason = PLAYER_ERROR_REASON_DRM_ENTITLEMENT_EXPIRED ;
            break;
        case E_XREC_WARN_DRM_IDENTITY_RENEWAL_FAILED:
            player_reason = PLAYER_ERROR_REASON_DRM_IDENTITY_RENEWAL_FAILED ;
            break;
        case E_XREC_WARN_DRM_CA_DESCRAMBLING_NOT_ALLOWED:
            player_reason = PLAYER_ERROR_REASON_CA_DESCRAMBLING_NOT_ALLOWED ;
            break;
        case E_XREC_WARN_DRM_SERVER_COMMUNICATION_FAILED:
            player_reason = PLAYER_ERROR_REASON_DRM_SERVER_COMMUNICATION_FAILED ;
            break;
        case E_XREC_WARN_DRM_SERVER_COMMUNICATION_TIMEDOUT:
            player_reason = PLAYER_ERROR_REASON_DRM_SERVER_COMMUNICATION_TIMEDOUT ;
            break;
        case E_XREC_WARN_DRM_CONCURRENCY_ERROR:
            player_reason = PLAYER_ERROR_REASON_DRM_CONCURRENCY_ERROR ;
            break;
        case E_XREC_WARN_DRM_ACCESS_DENIED:
            player_reason = PLAYER_ERROR_REASON_DRM_ACCESS_DENIED ;
            break;
        case E_XREC_WARN_DRM_DOMAIN_RESTRICTED:
            player_reason = PLAYER_ERROR_REASON_DRM_DOMAIN_RESTRICTED ;
            break;
        case E_XREC_WARN_DRM_LICENSE_TEMPLATE_ERROR:
            player_reason = PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_ERROR ;
            break;
        case E_XREC_WARN_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME:
            player_reason = PLAYER_ERROR_REASON_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME ;
            break;
        case E_XREC_WARN_DRM_SUBLICENSE_MISSING:
            player_reason = PLAYER_ERROR_REASON_DRM_SUBLICENSE_MISSING ;
            break;
        case E_XREC_WARN_DRM_LICENSE_TEMPLATE_MISSING :
            player_reason = PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_MISSING ;
            break;
        case XCONN_STOP_RESULT_ERROR_UNKNOWN:
        default:
            player_reason = E_REC_ERR_REASON_UNKNOWN;
            break;
    }
    XDEBUG_LOW_REPORT_2(0u,"reason %d player_reason %d",reason, player_reason);

    return player_reason;
}
/* EOF */
