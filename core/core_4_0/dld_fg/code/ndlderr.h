/*****************************************************************************
*  Copyright (c)1996-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : CORE
*  Task/Module Name    : DLD
*  File Name           : NDLDERR.H
*  Author              : Martin Finn
*  Originated          :
*
*  Description         : Download errors and diagnostics
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   HOWROYDN  $$Date:   Jun 18 1999 16:50:06  $
*
******************************************************************************/

#ifndef _DLDERROR_H
#define _DLDERROR_H

#ifndef _APIDLDDG_H
#include "apidlddg.h"
#endif /* ifndef _APIDLDDG_H */

extern void DldError(DLD_DIAG_TYPE diag_type,DLD_ERROR_NUMBER error_number);
extern void SetDiagnosticStatus(DLD_DIAG_TYPE diag_type,DLD_CURRENT_STATUS current_status);
extern void SetDiagnosticVersion(DLD_DIAG_TYPE diag_type,USHORT new_version);
extern void InitDldDiagnostics(void);
extern STATUS GetDldDiagnostics(DLD_DIAG_TYPE diag_type,DLD_DIAGNOSTIC *dld_diagnostic);
extern STATUS GetSoftwareDownloadScheduleInfo(ULONG *time_to_start, BOOLEAN *is_available);
#endif /* #ifndef _DLDERROR_H */
