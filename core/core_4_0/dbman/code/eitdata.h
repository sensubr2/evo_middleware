/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Core 3.1
*  Task/Module Name    :    DBMAN
*  File Name           :    eitdata.h
*  Author              :    Lee Edwards 
*  Creation Date       : 29/01/03
*
*  Description         :    
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.0  $$Author:   blands  $$Date:   Sep 08 2004 13:50:34  $
*
******************************************************************************/

#ifndef _EIT_DATA_HEADER_
#define _EIT_DATA_HEADER_

#define SECONDS_IN_DAY              (86400UL)
#define DIS_START_TIME_OFFSET       (2)

BOOLEAN TryToLoseSomeSynopsis(TABLE *table);
BOOLEAN TryToShrinkEvents(TABLE *table);
void UnlinkNvodRefEvent(SUB_TABLE *subtable, EIT_EVT_NVOD *event);
void AddNvodRefEvent(SUB_TABLE *subtable,
                     EIT_EVT_NVOD *event, 
                     USHORT event_offset,
                     EIT_NVOD_DATA_HEADER *header_to,
                     USHORT start_day,
                     MEMORY_TAG this_data_tag);

STATUS EitDataLock(SUB_TABLE *subtable, void **header);
STATUS EitDataUnlock(SUB_TABLE *subtable);
void EitReleaseData(SUB_TABLE *subtable);
STATUS EitSetSubtableDataTag(SERVICE_REF *service_ref, 
                             USHORT start_date, 
                             MEMORY_TAG new_tag); /* CQ772137 */
/* from eitinter.c */
STATUS EitInter2Comp(SUB_TABLE *subtable);
void EitReleaseInter(SUB_TABLE *subtable);
void EitDecMemUsage(ULONG num_bytes);
void EitIncMemUsage(ULONG num_bytes);
STATUS EitInterDataLock(SUB_TABLE *subtable, void **ptr);
STATUS EitInterDataUnLock(SUB_TABLE *subtable);

#endif /* _EIT_DATA_HEADER_ */

