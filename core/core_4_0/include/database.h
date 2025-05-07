/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  Include: DBManager database public prototypes
*  File Name           :  database.h
*  Author              :  J L Cunningham
*  Originated          :  15/01/96
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   dharmendrap  $$Date:   Jul 03 2007 15:49:44  $
*
******************************************************************************/

#ifndef DATABASE_INCLUDED
#define DATABASE_INCLUDED

#include "hditype.h"
#include "xtvtypes.h"

/* status return */

#define DB_TABLE_OPEN               OK
#define DB_TABLE_CLOSED             OK
#define DB_TABLE_INVALID            (0xDB10)      /* api uses error codes 0xDB00 to 0xDB0F */
#define DB_TABLE_TIMEOUT            (0xDB11)
#define DB_TABLE_STILL_OPEN         (0xDB12)


#define DB_SUB_TABLE_AVAILABLE      OK
#define DB_SUB_TABLE_UNAVAILABLE    (0xDB13)
#define DB_DATE_UNAVAILABLE         (0xDB14)   /* eit schedule status return */

#define DB_SECTION_AVAILABLE        OK
#define DB_SECTION_UNAVAILABLE      (0xDB15)

#define DB_SEGMENT_AVAILABLE        OK
#define DB_SEGMENT_UNAVAILABLE      (0xDB16)

#define DB_REQUEST_SI_ON_DEMAND     (0xDB17)

/* database access control class */
typedef struct db_access_control
{
    struct table *table;
    struct sub_table *sub_table;
    struct section *section;
/* eit specific */
    USHORT day_offset;
    USHORT start_date;
} DB_ACCESS_CONTROL;
/* database navigation routines */

/* Subtable Acquisition states */
typedef enum acquisition_state
{
    SDTFL_ACQ_NOT_STARTED  = 0,
    SDTFL_ACQ_STARTED = 1,
    SDTFL_ACQ_STOPPED = 2,
    SDTFL_ACQ_COMPLETED = 3
}SDTFL_ACQUISITION_STATE;

/* Subtable Acquisition states */
typedef enum sdt_openfltr_acquisition_state
{
    SDTOFM_FTA_NOT_STARTED      = 0,
    SDTOFM_FTA_STARTED          = 1,
    SDTOFM_MONITORING_STARTED   = 2,
    SDTOFM_MONITORING_STOPPED   = 3
}SDTOFM_ACQUISITION_STATE;

/* EIT Schedule data storage forms */
typedef enum _eitsc_data_form
{
    NORM_EITSC_DATA  = 0,
    INTER_EITSC_DATA = 1
} EITSC_DATA_FORM;

extern STATUS OpenTable(DB_ACCESS_CONTROL *access_ctrl, TABLE_TYPE table, USHORT timeout, XCONNECTION xconnection);
extern STATUS CloseTable(DB_ACCESS_CONTROL *access_ctrl);

extern STATUS LocateSubTable(DB_ACCESS_CONTROL *access_ctrl, TID_EXTENSIONS *tid_extensions);
extern STATUS LocateNextSubTable(DB_ACCESS_CONTROL *access_ctrl, TID_EXTENSIONS *tid_extensions);

extern STATUS LocateFirstSection(DB_ACCESS_CONTROL *access_ctrl, UBYTE **section_data);
extern STATUS LocateSection(DB_ACCESS_CONTROL *access_ctrl, UBYTE section_number, UBYTE **section_data);
extern STATUS LocateDsmccSection(DB_ACCESS_CONTROL *access_ctrl, USHORT module_block_number, UBYTE **mod_block_data);
extern STATUS LocateNextSection(DB_ACCESS_CONTROL *access_ctrl, UBYTE **section_data);

/* database eit schedule navigation routines */
extern STATUS LocateEitSchedSubTable(DB_ACCESS_CONTROL *access_ctrl, TID_EXTENSIONS *tid_extensions, USHORT date, EITSC_DATA_FORM data_form);
extern STATUS LocateFirstEitScSubTable(DB_ACCESS_CONTROL *access_ctrl, TID_EXTENSIONS *tid_extensions);
extern STATUS LocateNextEitScSubTable(DB_ACCESS_CONTROL *access_ctrl, TID_EXTENSIONS *tid_extensions);
#ifdef ENABLE_EITDB_SUPPORT
extern STATUS LocateLastEitScSubTable(DB_ACCESS_CONTROL *access_ctrl, TID_EXTENSIONS *tid_extensions);
extern STATUS LocatePrevEitScSubTable(DB_ACCESS_CONTROL *access_ctrl, TID_EXTENSIONS *tid_extensions);
#endif
#ifdef ENABLE_SECTION_FILTER_SUPPORT
STATUS LocateAPITSubtable(DB_ACCESS_CONTROL *access_ctrl, TAG tag);
#endif

/* database eit schedule data access routines */
STATUS LockEitSubtableData(DB_ACCESS_CONTROL *access_ctrl, void** norm_data_header, USHORT *start_date);
void UnlockEitSubtableData(DB_ACCESS_CONTROL *access_ctrl);
STATUS GetEitScSubtableDataTag(DB_ACCESS_CONTROL *access_ctrl, TAG *memory_tag, USHORT *start_day );
STATUS LockEitSubtableInterData(DB_ACCESS_CONTROL *access_ctrl, void **norm_inter_header, USHORT *start_date);
void UnlockEitSubtableInterData(DB_ACCESS_CONTROL *access_ctrl);
STATUS GetEitScSubtableDays(DB_ACCESS_CONTROL *access_ctrl, USHORT *days);


/* NVOD Reference */
STATUS GetEitScSubtableServiceRef(DB_ACCESS_CONTROL *access_ctrl, SERVICE_REF *service_ref);

#ifdef DSMCC_USED
/* DSM-CC */
STATUS LocateDsmccSubTable(DB_ACCESS_CONTROL *access_ctrl, TID_EXTENSIONS *tid_extensions, USHORT es_pid, UBYTE dsmcc_msg_type);
STATUS LocateNextDsmccSubTable(DB_ACCESS_CONTROL *access_ctrl, TID_EXTENSIONS *tid_extensions, USHORT es_pid, UBYTE dsmcc_msg_type);
#endif /*(DSMCC_USED)*/

HDI_STATUS DBMAN_SetDemuxCapabilities(  DEVICE_NO total_no_demuxes,
                                            DEVICE_NO demux_no,
                                            USHORT     demux_group_no,
                                            USHORT     section_filters_in_demux_group,
                                            UBYTE section_filters_available,
                                            BOOLEAN hardware_crc,
                                            BOOLEAN negative_filtering_supported);

STATUS NotifyPATTimedOut(XCONNECTION xconnection);

UBYTE ConvertDVBFecInnerToCoreFecInner(UBYTE fec_inner);

/* Functions to manage the xconnection used to acquire all the SI
tables shared between all the xconnections */
XCONNECTION GetCommonXconnectionNumber(void);
void SetCommonXconnectionNumber(XCONNECTION xconnection);


BOOLEAN GetResendTimeNotification(void);
void SetResendTimeNotification(BOOLEAN resend);

/*******************************************************************************
 *
 *  Function Name : CopyCorePmtBuffer
 *  Description   : This function will copy data from a buffer (p_new_pmt) to
 *                : the memory tag dest_tag, then unlock the associated buffer.
 *
 *  Parameters    : MEMORY_TAG *dest_tag        IN
 *                : UBYTE *p_new_pmt            IN
 *                : USHORT new_pmt_length       IN
 *  Chenges       : dest_tag
 *  Returns       : OK: if success
 *                  ERROR: if failed
 *
 ******************************************************************************/
STATUS CopyCorePmtBuffer(void **dest_tag, UBYTE *p_new_pmt, USHORT new_pmt_length);
ULONG GenerateHashKey(UBYTE *key, size_t key_len);

#endif

