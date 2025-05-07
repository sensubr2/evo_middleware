/****************************************************************************
*  Copyright (c) 2005  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*****************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svmccaps.c
*  Author              :  Galen Joseph
*  Originated          :  17/04/2005
*
*  Description         :  Closed captions control and monitoring
*                      :
*
*****************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.32  $$Author:   parsonsn  $$Date:   Aug 03 2007 15:09:34  $
*
*****************************************************************************/

#ifdef CLOSED_CAPTIONS_USED
/*lint -e607 */
/* ANSI includes */
#include <string.h> /* for memcpy */
#include <stdarg.h>


/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "device.h"
#include "hditype.h"
#include "hdifront.h"
#include "hdidemux.h"
#include "hdivideo.h"


/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apigui.h"
#include "apicc.h"
#include "apisienq.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "apirtc.h"

/* External includes */
#include "ca_core.h"
#include "xt_t048.h"

/* Intermodule includes */
#include "database.h"
#include "sienq.h"
#include "xconn.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "svmevent.h"
#include "dvb.h"
#include "svmccaps.h"
#include "cc.h"
#include "rtc.h"
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "servctrl.h"
#include "sienq.h"
#include "coretask.h"
#include "coredbg.h"
#include "notifctl.h"
#include "ed_edid.h"
#include "hdtv.h"

/* Intramodule includes */
#include "compctrl.h"
#include "svmvideo.h"
#include "svmdiags.h"
#include "svmmain.h"
#include "svmsub.h"
/*lint +e607 */

/**********************************************************************

    Const, struc and enum declarations

 **********************************************************************/

/* SERVICE MODE indicates the type of service update that is in progress. */
typedef enum {
    SVM_CC_FOUND_SERVICES=1,
    SVM_CC_SET_SERVICES,
    SVM_CC_CLEAR_SERVICES
} SVM_CC_SET_SERVICE_MODE;


/**********************************************************************

    Forward declarations

 **********************************************************************/

STATUS smccStartDecoding(MODULE *self);
STATUS smccStopDecoding(MODULE *self);
static STATUS   smccSetService(MODULE *self, SVM_CC_SET_SERVICE_MODE service_change_mode);

/*******************************************************************************
 *
 *  Function Name : ActionSMCCServicesFound
 *  Description   : Respond to event SVM_EV_CC_SERVICES_FOUND
 *                         Set the caption types for the set Services IDs found in
 *                         the current stream.
 *
 *  Parameters    : payload - type of CC_SERVICE_SELECTION
 *  Changes       :
 *  Returns       : OK - good return
 *
 ******************************************************************************/
STATUS ActionSMCCServicesFound(void *payload)
{
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : ActionSMCCPresent
 *  Description   : Respond to event SVM_EV_CC_PRESENT
                    If state is CS_WAITING_RUNNING, change to CS_RUNNING,
                    else do nothing
 *
 *  Parameters    : payload - type of CC_SERVICE_SELECTION (ignored)
 *  Changes       :
 *  Returns       : OK - good return
 *
 ******************************************************************************/
STATUS ActionSMCCPresent(void *payload)
{
    STATUS status = OK;
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ActionSMCCNotPresent
 *  Description   : Respond to event SVM_EV_CC_NOT_PRESENT
                    If state is CS_RUNNING, change to CS_WAITING_RUNNING,
                    else do nothing

 *
 *  Parameters    : payload - type of CC_SERVICE_SELECTION
 *  Changes       :
 *  Returns       : OK - good return
 *
 ******************************************************************************/
STATUS ActionSMCCNotPresent(void *payload)
{
    STATUS status = OK;
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ActionSMCCError
 *  Description   : Respond to event SVM_EV_CC_ERROR
                    Change state to CS_NOT_RUNNING
 *
 *  Parameters    : payload - ignored
 *  Changes       :
 *  Returns       : OK - good return
 *
 ******************************************************************************/
STATUS ActionSMCCError(void *payload)
{
    STATUS status = OK;
    return status;
}

/* *********************************************************************

    Static functions.

 **********************************************************************/
/*******************************************************************************
 *
 *  Function Name : smccStartDecoding
 *  Description   : starts closed captions decoding and enables the display thereof
 *
 *  Parameters    : self- ptr to module
 *  Changes       : CC display state
 *                  defaults to 708 if CC service disabled
 *  Returns       : OK -  good return
 *
 ******************************************************************************/

STATUS smccStartDecoding(MODULE *self)
{
    STATUS status = OK;
    HDI_STATUS hdi_status;

    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"smccStartDecoding","ENTRY"));

    hdi_status = HDIEnableVideoUserDataXt(self->pdc->cons.cons_device.dev_no, VIDEO_USER_DATA_3, FALSE);

    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"smccStartDecoding","HDIEnableVideoUserDataXt status = 0x%x", hdi_status));

    if ((hdi_status == OK) ||
/* NOT_OK actually means the service is already running */
        (hdi_status == NOT_OK))
    {
        status = smccSetService(self, SVM_CC_SET_SERVICES);
    }

    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"smccStartDecoding","EXIT status = 0x%x", status));
    return status;
}


/*******************************************************************************
 *
 *  Function Name : smccStopDecoding
 *  Description   : stops closed captions
 *
 *  Parameters    : self is pointer MODULE
 *  Changes       : disables the CC state
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS smccStopDecoding(MODULE *self)
{
    STATUS status = NOT_OK;
    HDI_STATUS hdi_status;

   CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"smccStopDecoding","ENTRY"));

   hdi_status = HDIDisableVideoUserDataXt(self->pdc->cons.cons_device.dev_no, VIDEO_USER_DATA_3);

   CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"smccStopDecoding","HDIDisableVideoUserDataXt status = 0x%x", hdi_status));

    if (hdi_status == OK)
    {
        if(OK == (STATUS)CCS_Reset())
        {
            status = OK;
        }
    }

    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"smccStopDecoding","EXIT status = 0x%x", status));
    return status;
}

/*******************************************************************************
 *
 *  Function Name : smccSetService
 *  Description   : Choose the most suitable service and
                    call the CC stack to decode and render it
 *
 *  Parameters    : self is pointer to MODULE
 *  Changes       : current CC service
 *  Returns       : OK -  good return
 *                  ILLEGAL_PARAMETER - unitialised module structure
 *                  ERROR - problem setting service id in CC stack
 *
 ******************************************************************************/
static STATUS smccSetService(MODULE *self, SVM_CC_SET_SERVICE_MODE service_change_mode)
{
    STATUS status = OK;
    struct SubtitlesData *pCCD = NULL;
    ClosedCaptions_ErrorCodeT ccRet = eOK;

    if ((self == NULL) ||
        (self->extra_module_data.subtitles_data == NULL))
    {
        CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"smccSetService","ILLEGAL_PARAMETER"));
        return ILLEGAL_PARAMETER;
    }

    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"smccSetService","service_change_mode = %d", service_change_mode));

    if (service_change_mode == SVM_CC_SET_SERVICES)
    {
        pCCD = self->extra_module_data.subtitles_data;

        CCDEC_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "smccSetService",
                    "service_type %d serviceIdForThisServiceType %d aspect_ratio %d user_selected_service_708 %d user_selected_service_608 %d",
                    pCCD->page_info.stream_data.closed_caption.cc_service_type,
                    pCCD->page_info.stream_data.closed_caption.cc_service_id,
                    pCCD->page_info.stream_data.closed_caption.aspect_ratio,
                    pCCD->page_info.stream_data.closed_caption.cc_service_id,
                    pCCD->page_info.stream_data.closed_caption.cc_service_id));

        ccRet = CCS_SetServiceId((CC_SERVICE_TYPE)pCCD->page_info.stream_data.closed_caption.cc_service_type,
                             pCCD->page_info.stream_data.closed_caption.cc_service_id,
                             (CC_ASPECT_RATIO)pCCD->page_info.stream_data.closed_caption.aspect_ratio,
                             pCCD->page_info.stream_data.closed_caption.cc_service_id,
                             pCCD->page_info.stream_data.closed_caption.cc_service_id);
            }
    else if(service_change_mode == SVM_CC_CLEAR_SERVICES)
            {
        ccRet = CCS_SetServiceId(CC_SERVICE_DISABLED,
                            0,
                            CC_ASPECT_UNKNOWN,
                            0,
                            0);
            }

    if (ccRet == eOK)
            {
                status = OK;
            }
            else
            {
                status = ERROR;
            }

    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"smccSetService","EXIT status = %d", status));
    return status;
}

#ifdef HDTV
/****************************************************************************
 *
 * Function: smccSetAspectRatio
 *
 * Description: Sets the Aspect Ratio for the CC Stack
 *
 * Parameters: tAspectRatio - The Aspect Ratio of the display
 *             tDisplayFormat - The physical display format [Letterbox etc.]
 *
 * Returns: OK if the CCS could be informed
 *
 * Changes: the layout of the CC graphics, the module param aspect_ratio
 *
 *
 ****************************************************************************/

STATUS smccSetAspectRatio(ASPECT_RATIOS tAspectRatio, DISPLAY_MODE tDisplayFormat)
{
    STATUS rv = OK;
    CCDEC_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"smccSetAspectRatio","ENTRY"));
#if 0
    MODULE *self  = &closed_caption_module;
    CLOSED_CAPTIONS_DATA *pCCD = self->extra_module_data.cc_data;

    switch (tAspectRatio)
    {
        case AR4_3:
            pCCD->selected_service.aspect_ratio = CC_ASPECT_4_3;
            break;
        case AR16_9:
            pCCD->selected_service.aspect_ratio = CC_ASPECT_16_9;
            break;
        default:
            pCCD->selected_service.aspect_ratio = CC_ASPECT_UNKNOWN;
            break;
    }
    if (CCS_SetAspectRatio(pCCD->selected_service.aspect_ratio) != eOK)
    {
        rv = ERROR;
    }
#endif
    return rv;
}

#endif


#endif /* CLOSED_CAPTIONS_USED */

