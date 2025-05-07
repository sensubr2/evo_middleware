/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core4
*  Task/Module Name    :  XTV. Record
*  File Name           :  recmain.h
*  Author              :  Lee Edwards
*  Originated          :  15/10/03
*
*  Description         :  header file with prototypes to deal with record
*                         issues and call the drivers.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   EDWARDSL  $$Date:   Oct 20 2003 13:48:24  $
*
******************************************************************************/

#ifndef RECMAIN_HEADER
#define RECMAIN_HEADER

void InitRecordStructures(void);

STATUS RecGetRecordFile(XCONNECTION xconnection, UBYTE *file_name,  BOOLEAN drm_protected);

STATUS ActionDeleteFile(void *payload);
STATUS ActionOpenRecord(void *payload);
STATUS ActionStartRecord(void *payload);
STATUS ActionStopRecord(void *payload);
STATUS ActionCloseRecordFile(void *payload);
STATUS ActionResetRemux(void *payload);

#ifdef ENABLE_BDL_SUPPORT
void RegisterCnpmonSkipRecordRequest(void);
#endif

#ifdef ENABLE_LP64_SUPPORT
STATUS SetRecXconnection(XCONNECTION xconnection);
STATUS ClearRecXconnection(XCONNECTION xconnection);
#endif /* ENABLE_LP64_SUPPORT */

#endif /* RECMAIN_HEADER */
