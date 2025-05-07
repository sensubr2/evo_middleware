/*****************************************************************************
*  Copyright (c) 1996-99  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : CORE
*  Task/Module Name    : Forground Download
*  File Name           : ndldver.h
*  Author              : Mike Ertl
*  Originated          : dld_emm.h
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   prathimak  $$Date:   Jul 25 2007 10:47:10  $
*
******************************************************************************/

#ifndef NDLDVER_INCLUDED
#define NDLDVER_INCLUDED

#define LOWER_8_BIT_MASK (0xFF)
#define LOWER_3_BIT_MASK (0x07)

#ifndef _COREID_H
#include "coreid.h"
#endif /* #ifndef _COREID_H */



typedef struct switchcode_emm {
    RX_IDENT receiver_id;
    USHORT  new_ird_core_version;       /* The new sw version to switch */
} SWITCHCODE_EMM;

/* Verifier events to download in range 0x58000090 - 0x5800009f */

#define DLD_EV_SWITCH_CODE              (0x58000090UL)

typedef struct
{
    SWITCHCODE_EMM info;
} DLD_PL_SWITCH_CODE;




#define SWITCH_EV_REBOOT_FAIL           (0x58000092UL)
#define SWITCH_EV_ALREADY_RUNNING       (0x58000093UL)
#define SWITCH_EV_WRONG_VERSION         (0x58000094UL)
#define SWITCH_EV_NO_INACTIVE           (0x58000095UL)

extern STATUS InstructDownload(DOWNLOAD_EMM *dld_params);
extern STATUS SwitchCode(SWITCHCODE_EMM *switchcode_params);

#endif /* ! NDLDVER_INCLUDED */

