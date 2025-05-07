/*****************************************************************************
*  Copyright (c) 1996  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : Download
*  File Name           : dld_emm.h
*  Author              : Mike Ertl
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   WOZNYB  $$Date:   Mar 05 1997 09:28:54  $
*
******************************************************************************/

#ifndef _DLD_EMM_H
#define _DLD_EMM_H

#define OKAY_STATUS                     (0x00)
#define NOT_OKAY_STATUS                 (0x01)

#ifndef _COREID_H
#include "coreid.h"
#endif /* #ifndef _COREID_H */

typedef struct download_emm {               
    RX_IDENT receiver_id;              
    USHORT  new_ird_core_version;       /* The new software version to be 
                                           downloaded */
    UBYTE   download_version_id;        /* Version number of SI table 
                                           containing the download */
    UBYTE   user_acceptance;            /* 0 = immediate commencement
                                           1 = get user permission */
    UBYTE   switch_on_completion;       /* 0 = wait for switch EMM
                                           1 = switch once dowload completed */
    UBYTE   high_priority;              /* 0 = no
                                           1 = yes */
} DOWNLOAD_EMM;
        
typedef struct switchcode_emm {             
    RX_IDENT receiver_id;              
    USHORT  new_ird_core_version;       /* The new sw version to switch */                         
} SWITCHCODE_EMM;

/* verifier events to download in range 0x58000090 - 0x5800009f */ 

#define DLD_EV_SWITCH_CODE              (0x58000090UL)

typedef struct
{
	SWITCHCODE_EMM info;
} DLD_PL_SWITCH_CODE;

#define DLD_EV_INSTRUCT_DLD             (0x58000091UL)

typedef struct
{
	DOWNLOAD_EMM info;
} DLD_PL_INSTRUCT_DLD;

#define SWITCH_EV_REBOOT_FAIL           (0x58000092UL)
#define SWITCH_EV_ALREADY_RUNNING       (0x58000093UL)
#define SWITCH_EV_WRONG_VERSION         (0x58000094UL)
#define SWITCH_EV_NO_INACTIVE           (0x58000095UL)

extern STATUS InstructDownload(DOWNLOAD_EMM *dld_params);
extern STATUS SwitchCode(SWITCHCODE_EMM *switchcode_params);

#endif /* #ifndef _DLD_EMM_H */
