/*
  Copyright (C) 2020  : Synamedia Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in Synamedia Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: contains type, event and callback function declarations which are
            shared by VIDEO_ESP and AUDIO_ESP.
  ===========================================================================


\*****************************************************************************/

#ifndef SWESP_H
#define SWESP_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */

#ifdef __cplusplus
extern "C" {
#endif
#include "xdebug.h" /* Needed for XDEBUG_CONFIG_COMPILE_LEVEL, can cause segmentation fault without it because size of class can change depending on header include */
#include "ms_types.h"
#ifdef __cplusplus
}
#endif


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


#ifdef __cplusplus

namespace MSCPP
{

    /* Source of PES data used by SWESP (VIDEO_ESP/AUDIO_ESP) for DECODER */
    typedef enum _SWESP_SOURCE_TYPE
    {
        SWESP_SOURCE_TYPE_INVALID,
        SWESP_SOURCE_TYPE_ESFILTER,
        SWESP_SOURCE_TYPE_DEMUXED_PES_SRC,
        SWESP_SOURCE_TYPE__LAST,
    } SWESP_SOURCE_TYPE;

    typedef enum _MS_SWESP_TRIGGER_TYPE
    {
        MS_SWESP_TRIGGER_TYPE_INVALID         = 0,
        MS_SWESP_TRIGGER_TYPE_PTS             = 1, /* Process Until/From given trigger PTS */
        MS_SWESP_TRIGGER_TYPE_IMMEDIATE       = 2, /* Immediately Satisfied. Only valid with ProcessFrom */
        MS_SWESP_TRIGGER_TYPE_SRC_REACHED_EOF = 3, /* Process Until source reaches Edge of File. Only valid with ProcessUntil */
        MS_SWESP_TRIGGER_TYPE_LAST            = 4
    } MS_SWESP_TRIGGER_TYPE;

    /* Notifications sent to registered client */
    typedef enum _SWESP_NOTIFY_TYPE
    {
        E_SWESP_NOTIFY_TYPE_INVALID = 0,
        E_SWESP_NOTIFY_TYPE_PROCESSUNTIL_SATISFIED, /* Trigger set by SetProcessUntil satisfied               */
        E_SWESP_NOTIFY_TYPE_PROCESSFROM_SATISFIED,  /* Trigger set by SetProcessFrom satisfied                */
        E_SWESP_NOTIFY_TYPE_ESP_RESET_DONE,         /* EspReset API request is completed                      */
        E_SWESP_NOTIFY_TYPE_UNEXPECTED_ERROR,       /* An unexpected unsolicited error has occured            */
        E_SWESP_NOTIFY_TYPE_DECODER_ERROR,          /* anyone of audio or video decoder error has occured     */
        E_SWESP_NOTIFY_TYPE_INJECTION_STOPPED,      /* anyone of audio or video swesp injection stopped       */
        E_SWESP_NOTIFY_TYPE_ESP_SWITCH_SOURCE_DONE, /* SelectSource API request is completed                  */
        E_SWESP_NOTIFY_TYPE_LAST
    } SWESP_NOTIFY_TYPE;

    /* Parameter to be sent to the client in the callback function (on the event manager thread)*/
    struct SWESP_NOTIFY_INFO
    {
        SWESP_NOTIFY_TYPE       type;           /* Indication for the user about the type of the clbk */
        void                   *p_user_data;    /* pointer to data passed back to client              */
        MS_STATUS               ms_status;      /* Status of notification                             */
        MS_SWESP_TRIGGER_TYPE   trigger_type;   /* for PROCESSUNTIL_SATISFIED / PROCESSFROM_SATIFIED  */
    };

    /* Callback definition for registered handler */
    typedef void (*SWESP_NOTIFY_FUNC)(SWESP_NOTIFY_INFO *p_nfy_info);

}

#endif /* __cplusplus */
#endif /* SWESP_H */

