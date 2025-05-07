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
*  File Name           : proccds.h
*  Author              : David Cox
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.1  $$Author:   COXD  $$Date:   Sep 30 1997 14:01:44  $
*
******************************************************************************/

#ifndef _PROCCDS_H
#define _PROCCDS_H

extern STATUS ProcessCds(UBYTE *cds, CURRENT_SECTION_INFO *current_section_info, SUBTABLE_INFO *subtable_info);
extern ULONG GetCdsBytesProgrammed(void);

#endif /* ifndef _PROCCDS_H */
