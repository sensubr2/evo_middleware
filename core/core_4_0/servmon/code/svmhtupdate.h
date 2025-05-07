/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : SVM
*  File Name        : svmhtupdate.h
*  Author           : Vasundhara/Thiruselvan
*  Originated       :
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.112  $$Author:   thiramar  $$Date:   May 25 2019 15:01:42  $
*
******************************************************************************/
#ifndef SVMHTUPDATE_INCLUDED
#define SVMHTUPDATE_INCLUDED

void XCCheckHomeTsOnSignalLoss(XCONNECTION xconnection);
STATUS ActionHtUpdateOnSignalLoss(void *payload);
STATUS GetSignalStrength(XCONNECTION xconnection, UBYTE*signal_quality);

#endif /* SVMHTUPDATE_INCLUDED */

