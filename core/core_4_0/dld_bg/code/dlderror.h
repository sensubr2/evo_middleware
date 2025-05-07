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
*  File Name           : dlderror.h
*  Author              : Martin Finn
*  Originated          :
*
*  Description         : download errors and diagnostics
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   CoxD  $$Date:   Dec 18 1997 15:37:44  $
*
******************************************************************************/

#ifndef _DLDERROR_H
#define _DLDERROR_H

#ifndef _APIDLDDG_H
#include "apidlddg.h"
#endif /* ifndef _APIDLDDG_H */

extern void DldError(DLD_ERROR_LEVEL  error_level,
                     DLD_ERROR_TYPE   error_type, 
                     DLD_ERROR_NUMBER error_number,
                     char*            error_comment);

extern void SetDiagnosticStatus(DLD_CURRENT_STATUS current_status);
extern void SetDiagnosticTimeout(USHORT minute_timeout);
extern void SetDiagnosticTimeCompleted(void);
extern void SetDiagnosticPercentage(UBYTE percent);
extern void InitDldDiagnostics(void);
extern void ResetDldDiagnostics(DLD_CURRENT_STATUS reset_status);
extern STATUS GetDldDiagnostics(DLD_DIAGNOSTIC *dld_diagnostic, USHORT timeout);

#endif /* #ifndef _DLDERROR_H */
