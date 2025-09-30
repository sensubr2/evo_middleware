/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  CA diagnostics
*  File Name           :  ca_diags.h
*  Author              :  Rob Barnes
*  Originated          :  23/06/2003
*
*  Description         :  Prototypes and definitions for CA diagnostics
*                      :  Included by CASM modules wishing to log diagnostic 
*                      :  information
*                          
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.2  $$Author:   Karthickr  $$Date:   Apr 20 2007 17:59:08  $
*
******************************************************************************/
#ifndef CA_DIAGS_H
#define CA_DIAGS_H

/* Functions to set diagnostic information */
typedef enum
{
    DIAG_SMART_CARD_ID,
    DIAG_SMART_CARD_STATUS,
    DIAG_LAST_CALLBACK,
    DIAG_LAST_CALLBACK_STATUS,
    DIAG_SI_FILTERING
} DIAGNOSTIC_ATTRIBUTE;

void SetCaDiagnosticAttribute(DIAGNOSTIC_ATTRIBUTE attr_type, TAG attr_data);
void SetLastReportBackStatus(RETURNPATH_OP_TYPE rp_op_type, CBS_STATUS rp_op_status);
/* Shared Utility function between CA app module and CA core module*/
ULONG GetCheckedCardId(ULONG card_id);
UBYTE CalculateCheckDigit(ULONG card_id);

#endif

