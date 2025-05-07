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
*  Task/Module Name    :  DB Manager: Table
*  File Name           :  table.h
*  Author              :  J L Cunningham
*  Originated          :  26/01/96 18:04:49
*
*  Description         :  TABLE definitions and generic methods.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.15  $$Author:   rameshbabup  $$Date:   Jun 22 2007 17:27:36  $
*
******************************************************************************/

#ifndef TABLE_INCLUDED
#define TABLE_INCLUDED

/* table identities */

#define TID_PAT                       (UBYTE)0x00
#define TID_CAT                       (UBYTE)0x01
#define TID_PMT                       (UBYTE)0x02
#define TID_NIT_ACTUAL                (UBYTE)0x40
#define TID_NIT_OTHER                 (UBYTE)0x41
#define TID_SDT_ACTUAL                (UBYTE)0x42
#define TID_SDT_OTHER                 (UBYTE)0x46
#define TID_BAT                       (UBYTE)0x4A
#define TID_EIT_PF_ACTUAL             (UBYTE)0x4E
#define TID_EIT_PF_OTHER              (UBYTE)0x4F
#define TID_EIT_REF_ACTUAL            (UBYTE)0x4E
#define TID_EIT_REF_OTHER             (UBYTE)0x4F
#define TID_EIT_SC_DAYS_0_3_ACTUAL    (UBYTE)0x50
#define TID_EIT_SC_DAYS_4_7_ACTUAL    (UBYTE)0x51
#define TID_EIT_SC_DAYS_8_11_ACTUAL   (UBYTE)0x52
#define TID_EIT_SC_DAYS_12_15_ACTUAL  (UBYTE)0x53
#define TID_EIT_SC_DAYS_16_19_ACTUAL  (UBYTE)0x54
#define TID_EIT_SC_DAYS_20_23_ACTUAL  (UBYTE)0x55
#define TID_EIT_SC_DAYS_24_27_ACTUAL  (UBYTE)0x56
#define TID_EIT_SC_DAYS_28_31_ACTUAL  (UBYTE)0x57
#define TID_EIT_SC_DAYS_0_3_OTHER     (UBYTE)0x60
#define TID_EIT_SC_DAYS_4_7_OTHER     (UBYTE)0x61
#define TID_EIT_SC_DAYS_8_11_OTHER    (UBYTE)0x62
#define TID_EIT_SC_DAYS_12_15_OTHER   (UBYTE)0x63
#define TID_EIT_SC_DAYS_16_19_OTHER   (UBYTE)0x64
#define TID_EIT_SC_DAYS_20_23_OTHER   (UBYTE)0x65
#define TID_EIT_SC_DAYS_24_27_OTHER   (UBYTE)0x66
#define TID_EIT_SC_DAYS_28_31_OTHER   (UBYTE)0x67
#define TID_TDT                       (UBYTE)0x70
#define TID_CDT                       (UBYTE)0xA0        /* code download table */
#define TID_TOT                       (UBYTE)0x73
#define TID_SCTE_SUB                  (UBYTE)0xC6   /* Standard SCTE-27 */
#define TID_TVCT                      (UBYTE)0xC8   /* Standard ATSC(A-65)*/
#define TID_SCTE_35_RULE_SPLICE       (UBYTE)0xFC   /* Standard SCTE-35 */
#define TID_TMS_PAM                   (UBYTE)0xBB   /* Standard TMS PAM */
#define INVALID_TABLE_ID              (UBYTE)0xFF
#ifdef HBBTV_AIT_SUPPORT
#define TID_AIT                       (UBYTE)0x74
#endif /* HBBTV_AIT_SUPPORT */

#ifdef OCT_USED
#define TID_OCT                      ((UBYTE)0x80)
#endif /* OCT_USED */

#define TID_DEA                       (UBYTE)(0xD8)

#ifdef PPV_MULTIOFFER_SUPPORT
#define TID_MOE                       (UBYTE)(0xB8)
#define TID_MOX                       (UBYTE)(0xB9)
#define TID_MOO                       (UBYTE)(0xBA)
#define TID_MOC                       (UBYTE)(0xBB)
#endif /* PPV_MULTIOFFER_SUPPORT */

#define TID_MHC                       (UBYTE)(0x9E)

#ifdef SKEVT_B_SCHEDULE
#define TID_SKEVTB              (UBYTE)0xA0
#endif /*SKEVT_B_SCHEDULE*/


#ifdef AZ_MODULE
#define TID_LMT						((UBYTE)0x94)
#define TID_SMT						((UBYTE)0x94)
#define TID_EMT						((UBYTE)0x94)

#define LANGUAGE_MODULE_ID			((USHORT)0x0000)
#define SERVICE_MODULE_ID			((USHORT)0x0001)

#define AZ_TABLE_ID_EXTENTION		((USHORT)0xFBFF)
#endif
/* private data table ids */
#define TID_FIRST_FECM                ((UBYTE)0xB0)
#define TID_MULTI_PRICING             ((UBYTE)0x93)

/* 'user defined' range of table id's (0x80 to 0xFE) are reserved by DVB for
user allocation */
#define MIN_USER_TABLE_ID           (0x80)
#define MAX_USER_TABLE_ID           (0xFE)

/* parent table lock timeout */
#define DB_MAN_LOCK_TIMEOUT     10  /* 100ms */

/* ABSTRACT acquisition controller class */
typedef struct acquisition_controller_class
{
    STATUS (*ScheduleSubTable)(SUB_TABLE *sub_table, UBYTE priority);
    STATUS (*DescheduleSubTable)(SUB_TABLE *sub_table);

    void (*AllocationGranted)(SUB_TABLE *sub_table, UBYTE priority);
    void (*AllocationSuspended)(SUB_TABLE *sub_table, UBYTE priority);
    void (*AllocationComplete)(SUB_TABLE *sub_table, UBYTE priority, struct table *table);
}ACQUISITION_CONTROLLER_CLASS;

typedef struct acquisition_controller
{
    struct acquisition_controller_class *class;
}ACQUISITION_CONTROLLER;

/* table class */
typedef struct table
{
    /* methods */
    const struct table_class *const class;
    /* attributes */
    TABLE_TYPE type;
    UBYTE locked;
    UBYTE task_id;
#ifdef USE_OSAL_INTERFACE_API
    OSAL_MUTEX mutex;
#else
    OS_EVENT *semaphore;
#endif
    ACQUISITION_CONTROLLER *acquisition_control;
    /* sub table list */
    SUB_TABLE *sub_table;
    /* negative filtering */
    BOOLEAN use_negative_filter;
} TABLE;

typedef struct table_class
{
    void (*Initialise)(TABLE *self);
    void (*ScheduleTable)(TABLE *self, XCONNECTION xconnection);
    void (*DescheduleTable)(TABLE *self, XCONNECTION xconnection);
    void (*XconnectionCreated)(TABLE *self, XCONNECTION xconnection);
    void (*XconnectionDestroyed)(TABLE *self, XCONNECTION xconnection);
    void (*NewTransportStream)(TABLE *self, TRANSPORT_REF *transport_reference, XCONNECTION xconnection);
    void (*SubTableComplete)(TABLE *self, SUB_TABLE *sub_table);
    SUB_TABLE * (*GetFirstSubTable)(TABLE *self, XCONNECTION xconnection);
    UBYTE (*GetTableId)(TABLE *self, SUB_TABLE *sub_table);
    USHORT (*GetTimeout)(TABLE *self, SUB_TABLE *sub_table);
    USHORT (*GetPid)(SUB_TABLE *sub_table);
#ifdef NORTH_AMERICAN_CABLE
    SUB_TABLE *(*SearchForSubTable)(TABLE *self, TID_EXTENSIONS *tid_ext, SUB_TABLE *offset, XCONNECTION xconnection);
    void (*SetAcqController)(TABLE *self, ACQUISITION_CONTROLLER *new_acq_ctrl);
    ACQUISITION_CONTROLLER *(*GetAcqController)(TABLE *self);

#endif /* NORTH_AMERICAN_CABLE */
    TABLE *(*MatchTableId)(USHORT table_id);
} TABLE_CLASS;

/* table objects */

extern TABLE table_pat;
extern TABLE table_cat;

/* generic table methods */

extern void InitialiseTable(TABLE *self);
extern BOOLEAN LockTable(TABLE *self, USHORT wait_time);
extern BOOLEAN UnlockTable(TABLE *self);
extern SUB_TABLE * GetFirstSubTable(TABLE *self, XCONNECTION xconnection);
TABLE_ID_COMBINATIONS FindIdealExtensions(TABLE *table, SUB_TABLE *sub_table, UBYTE table_id);

extern UBYTE GetTableId(TABLE *self, SUB_TABLE *sub_table);
extern USHORT GetTimeout(TABLE *self, SUB_TABLE *sub_table);
extern USHORT GetPDTTimeout(TABLE *self, SUB_TABLE *sub_table);
extern USHORT GetOtherTableTimeout(TABLE *self, SUB_TABLE *sub_table);
extern USHORT GetPid(SUB_TABLE *sub_table);

extern SUB_TABLE * GetSubTable(TABLE *self, TID_EXTENSIONS *tid_extensions, XCONNECTION xconnection);
extern SUB_TABLE * RemoveSubTable(TABLE *self, TID_EXTENSIONS *tid_extensions, XCONNECTION xconnection);
extern void RemoveThisSubTable(SUB_TABLE *prev_sub_table, SUB_TABLE *this_sub_table);
extern void AddSubTable(TABLE *self, SUB_TABLE *sub_table);

extern void InitialiseTables(void);
extern void ScheduleTable(TABLE *self, XCONNECTION xconnection);
extern void DescheduleTable(TABLE *self, XCONNECTION xconnection);
extern void XconnectionCreated(TABLE *self, XCONNECTION xconnection);
extern void XconnectionDestroyed(TABLE *self, XCONNECTION xconnection);

extern SUB_TABLE *SearchForSubTable(TABLE *self, TID_EXTENSIONS *tid_extensions, SUB_TABLE *offset, XCONNECTION xconnection);
extern void SetAcqController(TABLE *self, ACQUISITION_CONTROLLER *new_acq_ctrl);
extern ACQUISITION_CONTROLLER *GetAcqController(TABLE *self);

TABLE *DBM_GetTableFromTid(UBYTE table_id);
BOOLEAN DBM_CheckSITableFromTid(UBYTE table_id);

extern STATUS AddSupplementarySection(SECTION *section, XCONNECTION xconnection);

extern STATUS ActionStopSIAcquire(TABLE *self, TRANSPORT_REF *transport_ref);
STATUS SetTablePID(TABLE_TYPE table_type, USHORT pid);
STATUS SetTableTimeout(TABLE_TYPE table_type,BOOLEAN  Other,USHORT timeout);
STATUS SetOtherTableTimeout(TABLE_TYPE table_type,BOOLEAN  Other,USHORT timeout);
STATUS GetTableTimeout(TABLE_TYPE table_type, BOOLEAN Other, USHORT *timeout);
STATUS GetOtherTableTimeoutByTableType(TABLE_TYPE table_type, USHORT *timeout);
#endif  /*TABLE_INCLUDED*/

