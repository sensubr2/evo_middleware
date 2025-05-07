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
*  Project Name        :  MHC SDLM                                        *
*  Task/Module Name    :  MHC SDLM Client Events                                 *
*  File Name           :  sdlmevent.h                                           *
*  Author              :  SHIV KEDIA                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with events of MHC SDLM Client       *
*                                                                             *
******************************************************************************/

#ifndef _SDLM_EVENT_H_
#define _SDLM_EVENT_H_

/* need to think what to do */
#define SDLM_EV_APPLICATION                       0x00090000UL

#define SDLM_EV_BASE                              (SDLM_EV_APPLICATION | 0x0000E000UL)
#define SDLM_EV_BASE_MASK                         (SDLM_EV_APPLICATION | 0xFFFFE000UL)


#define SDLM_EV_MHC_CLIENT_AC_FOUND               (SDLM_EV_BASE | 0x00000001UL)
#define SDLM_EV_MHC_SESSION_AC_ACQUIRED           (SDLM_EV_BASE | 0x00000002UL)
#define SDLM_EV_VERSION_CHANGED                   (SDLM_EV_BASE | 0x00000003UL)
#define SDLM_EV_MHC_SESSION_SUSPEND               (SDLM_EV_BASE | 0x00000004UL)
#define SDLM_EV_MODULE_ACQUIRE                    (SDLM_EV_BASE | 0x00000005UL)
#define SDLM_EV_ACQUISITION_INIT                  (SDLM_EV_BASE | 0x00000006UL)
#define SDLM_EV_STANDBY                           (SDLM_EV_BASE | 0x00000007UL)
#define SDLM_EV_NEW_LANGUAGE                      (SDLM_EV_BASE | 0x00000008UL)
#define SDLM_EV_AD_ACQUISITION_EVENT              (SDLM_EV_BASE | 0x00000009UL)// PAIT
#define SDLM_EV_AUTO_AD_EVENT                     (SDLM_EV_BASE | 0x0000000AUL) // PAIT & CVT
#define SDLM_EV_RESOLUTION_CHANGED                (SDLM_EV_BASE | 0x0000000BUL)
#define SDLM_EV_PERSIST_AD_DATA                   (SDLM_EV_BASE | 0x0000000CUL) // FFS
#define SDLM_EV_CARD_DATA_CHANGE                  (SDLM_EV_BASE | 0x0000000DUL)
#define SDLM_EV_RESUME_POSTPONED_JOB              (SDLM_EV_BASE | 0x0000000EUL)
#define SDLM_EV_CREATE_CLIENT                     (SDLM_EV_BASE | 0x0000000FUL)

#define SDLM_EV_NONE                              0xFFFFFFFFUL
#define SDLM_EVENT_MASK_NONE                      0xFFFFFFFFUL

typedef struct _SDLM_PAYLOAD_ACQUISITION_INIT
{
    ULONG module_type;
    BOOLEAN request_status;
}SDLM_PAYLOAD_ACQUISITION_INIT;

typedef struct _SDLM_PAYLOAD_MODULE
{
    ULONG module_type;
    ULONG handle;
    BOOLEAN request_status;
    UBYTE version;
    ULONG size;
    UBYTE *data;
}SDLM_PAYLOAD_MODULE;

typedef struct _SDLM_PAYLOAD_STANDBY
{
    ULONG   mode;
}SDLM_PAYLOAD_STANDBY;

typedef struct _SDLM_PAYLOAD_LANGUAGE
{
    ISO639   language;
}SDLM_PAYLOAD_LANGUAGE;

#endif /*_SDLM_EVENT_H_*/

