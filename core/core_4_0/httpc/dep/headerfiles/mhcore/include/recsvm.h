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
*  File Name           :  recsvm.h
*  Author              :  Lee Edwards
*  Originated          :  15/10/03
*
*  Description         :  Record interface for Service Monitor
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   EDWARDSL  $$Date:   Oct 20 2003 13:52:24  $
*
******************************************************************************/ 

#ifndef RECSVM_HEADER
#define RECSVM_HEADER

STATUS RecOpenRecord(XCONNECTION xconnection, UBYTE *file_name, BOOLEAN drm_protected);
STATUS RecStartRecord(XCONNECTION xconnection);
STATUS RecStopRecord(XCONNECTION xconnection);
STATUS RecCloseFile(XCONNECTION xconnection);

#endif /* RECSVM_HEADER */
