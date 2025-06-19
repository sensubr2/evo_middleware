/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Dynamic Lite                                        *
*  Task/Module Name    :  Dyanlic Lite Events                                 *
*  File Name           :  dlevent.h                                           *
*  Author              :  Ashish Gupta                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with events of dynamic Lite       *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.40  $$Author:   ashishg   $$Date:   apr 25 2011 15:57:44  $ *
*                                                                             *
******************************************************************************/

#ifndef _DL_EVENT_H_
#define _DL_EVENT_H_

/* need to think what to do */
#define DL_EV_APPLICATION                       0x00090000UL

#define DL_EV_BASE                              (DL_EV_APPLICATION | 0x0000E000UL)
#define DL_EV_BASE_MASK                         (DL_EV_APPLICATION | 0xFFFFE000UL)


#define DL_EV_MHC_CLIENT_AC_FOUND               (DL_EV_BASE | 0x00000001UL)
#define DL_EV_MHC_SESSION_AC_ACQUIRED           (DL_EV_BASE | 0x00000002UL)
#define DL_EV_VERSION_CHANGED                   (DL_EV_BASE | 0x00000003UL)
#define DL_EV_MHC_SESSION_SUSPEND               (DL_EV_BASE | 0x00000004UL)
#define DL_EV_MODULE_ACQUIRE                    (DL_EV_BASE | 0x00000005UL)
#define DL_EV_ACQUISITION_INIT                  (DL_EV_BASE | 0x00000006UL)
#define DL_EV_STANDBY                           (DL_EV_BASE | 0x00000007UL)
#define DL_EV_NEW_LANGUAGE                      (DL_EV_BASE | 0x00000008UL)
#define DL_EV_AD_ACQUISITION_EVENT              (DL_EV_BASE | 0x00000009UL)
#define DL_EV_AUTO_AD_EVENT                     (DL_EV_BASE | 0x0000000AUL)
#define DL_EV_RESOLUTION_CHANGED                (DL_EV_BASE | 0x0000000BUL)
#define DL_EV_PERSIST_AD_DATA                   (DL_EV_BASE | 0x0000000CUL)
#define DL_EV_CARD_DATA_CHANGE                  (DL_EV_BASE | 0x0000000DUL)
#define DL_EV_RESUME_POSTPONED_JOB              (DL_EV_BASE | 0x0000000EUL)
#define DL_EV_CREATE_CLIENT                     (DL_EV_BASE | 0x0000000FUL)

#define DL_EV_NONE                              0xFFFFFFFFUL
#define DL_EVENT_MASK_NONE                      0xFFFFFFFFUL

typedef struct _DL_PAYLOAD_ACQUISITION_INIT
{
    ULONG module_type;
    BOOLEAN request_status;
}DL_PAYLOAD_ACQUISITION_INIT;

typedef struct _DL_PAYLOAD_MODULE
{
    ULONG module_type;
    ULONG handle;
    BOOLEAN request_status;
    UBYTE version;
    ULONG size;
    UBYTE *data;
}DL_PAYLOAD_MODULE;

typedef struct _DL_PAYLOAD_STANDBY
{
    ULONG   mode;
}DL_PAYLOAD_STANDBY;

typedef struct _DL_PAYLOAD_LANGUAGE
{
    ISO639   language;
}DL_PAYLOAD_LANGUAGE;

#endif

