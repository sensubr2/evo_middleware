/*****************************************************************************
*  Copyright (c) 2003  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    NDS Core
*  Task/Module Name    :    Digital Emergency Alert
*  File Name           :    apideas.h
*  Author              :    Ian Walker
*  Originated          :    03-07-2003
*
*  Description         :    Interface between Core and application for DEA.
*
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.0  $$Author:   blands  $$Date:   Sep 08 2004 13:52:28  $
*
******************************************************************************/

#ifndef DEA_API_H_INCLUDED
#define DEA_API_H_INCLUDED

/* Miscellaneous Events */
#define EV_NEW_DEA_SECTION    0x00070001UL


typedef struct new_dea_section
{
    ULONG   dea_tag;                      /* Use this in all DEA calls to Core - identifies *this* DEA section */
    USHORT  alert_text_len;       /* Size in bytes of the alert_text field - use this to acquire the right amount of memory */
    UBYTE   alert_priority;          /* 0..15 as per DEA documents */
} PL_NEW_DEA_SECTION;

typedef struct dea_details
{
    SERVICE_REF  NDS_details_service_ref;       /* 'details' field of NDS descriptor */
    SERVICE_REF NDS_audio_service_ref;          /* 'audio' field of NDS descriptor */
    ULONG   event_start_time;      /* number of SECONDS since 00:00:00 UTC, 6th Jan 1980 */
    USHORT event_duration;         /* number of MINUTES that the event will last */
    UBYTE   alert_message_time_remaining;    /* 0..120 seconds */
    UBYTE   NDS_exception_count;       /* Number of exception_service_ref in NDS descriptor */
} DEA_DETAILS;

STATUS APIGetDeaDetails(ULONG tag, DEA_DETAILS *details, UBYTE *alert_text);
STATUS APIGetExceptionServiceRef(ULONG tag, UBYTE index, SERVICE_REF*ref);

#endif /* DEA_API_H_INCLUDED */

