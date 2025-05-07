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
*  File Name           : dlddbm.h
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
*  $Revision:   1.0  $$Author:   COXD  $$Date:   Oct 07 1996 10:25:26  $
*
******************************************************************************/

#ifndef _DLDDBM_H
#define _DLDDBM_H

#define DLD_DBMTABLE_TIMEOUT    (6000)  /* Wait 1 minute for DBM table lock */    

extern STATUS LockDbmTable(TABLE_TYPE table_type, USHORT table_id_ext, 
                           UBYTE section_number, 
                           DB_ACCESS_CONTROL *access, UBYTE **data);
extern STATUS UnlockDbmTable(DB_ACCESS_CONTROL *access);

#endif /* #ifndef _DLDDBM_H */
