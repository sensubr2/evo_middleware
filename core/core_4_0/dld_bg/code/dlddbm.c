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
*  File Name           : dlddbm.c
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
*  $Revision:   1.6  $$Author:   CERQUEIA  $$Date:   Oct 22 2002 13:48:48  $
*
******************************************************************************/

#include "type.h"

#include "apitype.h"

#include "database.h"

#include "dldtype.h"
#include "dlddbm.h"

STATUS LockDbmTable(TABLE_TYPE table_type, USHORT table_id_ext, 
                    UBYTE section_number, 
                    DB_ACCESS_CONTROL *access, UBYTE **data)
{
  STATUS status;
  STATUS return_status = DBM_TABLE_LOST;
  TID_EXTENSIONS tid_ext;

  /* For download, we don't need to provide xconn. number */
  if (OpenTable(access, table_type, DLD_DBMTABLE_TIMEOUT, XCONNECTION_INVALID) == DB_TABLE_OPEN)
  {
    tid_ext.table_id_extension_1 = table_id_ext;
    tid_ext.sub_table_id_mask = EXTENSIONS_1;
    status = LocateSubTable(access, &tid_ext);
    if (status == DB_SUB_TABLE_AVAILABLE)
    {
      status = LocateSection(access, section_number, data);
      if (status == DB_SECTION_AVAILABLE)
      {
        return_status = DBM_TABLE_LOCKED;
      }
    }
    if (return_status != DBM_TABLE_LOCKED)
    {
      CloseTable(access);
    }
  }

  return (return_status);
}  

STATUS UnlockDbmTable(DB_ACCESS_CONTROL *access)
{
  STATUS status;

  status = CloseTable(access);
 
  return (status);
}
