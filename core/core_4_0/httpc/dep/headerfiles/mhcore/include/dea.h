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
*  File Name           :    deas.h
*  Author              :    Ian Walker
*  Originated          :    03-07-2003
*
*  Description         :    Handles the digital emergency alert messages according to
*                           :    ANSI J-STD-042-2002 (Emergency Alert Message for Cable)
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

#ifndef DEA_H_INCLUDED
#define DEA_H_INCLUDED

extern void DEA_NewSection(void);
extern STATUS ProcessDeaFipsCodes(DEA_PL_FIPS_CODES *pl_FipsCodes);
extern STATUS DEAGetDeaDetails(ULONG tag, DEA_DETAILS *details, UBYTE *alert_text);
extern STATUS DEAGetExceptionServiceRef(ULONG tag, UBYTE index, SERVICE_REF *ref);

#endif

