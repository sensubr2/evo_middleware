/*****************************************************************************
*  Copyright (c) 2009  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Evolution MetaData
*  Task/Module Name    : EMD
*  File Name           : crc_db.h
*  Author              : D.G. Patel
*  Creation Date       : 13-Feb-2014
*
*  Description         :
*
******************************************************************************/
#ifndef _CRC_DB_INCLUDED_
#define _CRC_DB_INCLUDED_

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apidbm.h"
#include "apixdbg.h"
#include "apicdb.h"
#include "apisienq.h"

/* Intermodule includes */
#include "sqlite3.h"
#include "cdbconfig.h"
#include "cdbcomn.h"

/* Intramodule includes */
#include "dp_db_event.h"

#define MAX_SECTION_IN_SEGEMENT  ( 8 )

#define SEGMENT_START_SECTION_NUMBER(section_number) (section_number / MAX_SECTION_IN_SEGEMENT )

STATUS DBE_CRC_Init(void);

STATUS DBE_CRC_AddNewEntry(
                SERVICE_REF *   service_ref,
                UBYTE           sub_table_number,
                UBYTE           section_number,
                ULONG           crc);

STATUS DBE_CRC_GetCRC(
                SERVICE_REF *   service_ref,
                UBYTE           sub_table_number,
                UBYTE           section_number,
                ULONG *         p_crc);

STATUS DBE_CRC_UpdateCRC(
                SERVICE_REF *   service_ref,
                UBYTE           sub_table_number,
                UBYTE           section_number,
                ULONG           crc);

STATUS DBE_CRC_DeleteSegementCrcData(
                    SERVICE_REF *     service_ref,
                    UBYTE             sub_table_number,
                    UBYTE             section_number,
                    UBYTE             seg_last_sec_no);

STATUS DBE_CRC_Begin_Transaction(void);

STATUS DBE_CRC_Commit_Transaction(void);

STATUS DBE_CRC_DeleteFirstDayData(void);

STATUS DBE_CRC_DeleteAll(void);

STATUS DBE_CRC_ReduceSectionNumberBy64(void);

STATUS DBE_CRC_DeleteFirstDayData(void);

#endif /* _CRC_DB_INCLUDED_ */

