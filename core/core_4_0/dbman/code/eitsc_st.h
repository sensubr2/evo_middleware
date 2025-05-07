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
*  Task/Module Name    :  DBManager: EIT SCHEDULE SUB-TABLE
*  File Name           :  eitsc_st.h
*  Author              :  J L Cunningham
*  Originated          :  20/02/96
*
*  Description         :  EIT-SCH subtable definition.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.10  $$Author:   blands  $$Date:   Sep 08 2004 12:16:38  $
*
******************************************************************************/

#ifndef EIT_SC_ST_INCLUDED
#define EIT_SC_ST_INCLUDED

/* 4 days per sub-table, 8 segments per day */
typedef enum {DAY_0, DAY_1, DAY_2, DAY_3} EIT_SCHED_DAY;

#define DATE_NOT_IN_SUB_TABLE   (0x7fff)

/* initialisation for segments */
#define EMPTY_SEGMENT(acquired, segment) (acquired[segment] = 0xFF)
#define EMPTY_SEGMENT_RANGE(acquired, segment, num_bytes) memset(&(acquired[segment]), 0xFF, num_bytes)

/* segment out of range */
#define SEGMENT_OUT_OF_RANGE(acquired, segment) (acquired[segment] = 0x00)

/* compressed status's */
#define EIT_COMPRESSED          (0x00)
#define EIT_COMPRESS_RUNNING    (0x01) /* so we don't delete synopsis or events during compression */
#define EIT_UNCOMPRESSED        (0x02)

/*
* EIT SC SUBTABLE holds events for upto 4 days where
* each day is theoretically split into 8 segments
*/
#define NUM_OF_DAYS                     (4)
#define DAY_SEGMENT_SIZE                (8)
#define HOURS_IN_DAY                    (24)
#define SEGMENT_SECTION_SIZE            (8)
#define NUM_OF_SEGMENTS                 (NUM_OF_DAYS * DAY_SEGMENT_SIZE)
#define MAX_SEGMENT_NUMBER              (NUM_OF_SEGMENTS - 1)
#define DB_MAX_NUMBER_EVENT_SEGMENTS    ((NUM_OF_SEGMENTS * NUM_OF_4_DAYS) - 1)

/* eit and sdt staus macros in eitsc subtable.*/

#define SDT_ACQUIRED        (0x01) /* This flag can be used to set if the SDT
                                        of a particular service is acquired*/
#define EITSC_AVAILABLE     (0x02) /* This flag can used to set if the EITSC
                                    flag of a particular service in SDT is
                                    True or not.*/
#define EITSC_ST_SCHEDULED  (0x04) /* This flag is used to indicate if it has
                                    been scheduled or not*/

/* eit schedule SUB-TABLE class */
typedef struct sub_table_eit_sc
{
    struct sub_table *next;
    /* methods */
    const struct sub_table_class_eit_sc *class;
    /* sub-table params */
    USHORT table_id_extension_1;
    USHORT table_id_extension_2;
    USHORT table_id_extension_3;
    TABLE_ID_COMBINATIONS type;
    UBYTE version_number;
    /* section association */
    UBYTE section_count;
    SECTION *section;
    /* table association */
    struct table *parent;
    STATUS status;
    UBYTE priority;
    XCONNECTION xconnection;

    /* eit sc specific */
    UBYTE sections_acquired[NUM_OF_SEGMENTS];
    EIT_INTERMEDIATE_DATA_HEADER *inter;
    MEMORY_TAG data;
    EIT_SCHED_DAYS days;
    USHORT inter_start_date;    /*MJD start date representing for Inter EIT data and CDB database */
    USHORT norm_start_date;    /* MJD start date representing for norm EIT data */
    UBYTE max_segment_number;
    UBYTE comp_status;
    UBYTE last_table_id;

#if defined (EITSC_FAST_LOAD) || defined (EITSC_OPEN_FILTER_MONITORING)
    UBYTE table_id;
#endif /* #if defined (EITSC_FAST_LOAD) || defined (EITSC_OPEN_FILTER_MONITORING) */

#ifdef TRUST_EITSC_FLAG_FROM_SDT
    UBYTE eitsc_flag_in_sdt;
    /* 0000 0XYZ
    Z - Indicates whether the SDT of the particular service is acquired( = 1) or not
    Y - Indicates whether the EITSC flag under the SDT is true(= 1) for a particular service or not
    X - Indicates whether EITSC subtable has been scheduled(= 1) ot not
    */
#endif /* TRUST_EITSC_FLAG_FROM_SDT */
#ifdef CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS
    STATUS full_schedule_collection_status;
#endif /* CORE_SUPPORT_ONEDAY_SCH_IN_NON_HOMETS */
} SUB_TABLE_EIT_SC;

typedef struct sub_table_class_eit_sc
{
    BOOLEAN (*Lock)(SUB_TABLE *self, USHORT wait_time);
    BOOLEAN (*Unlock)(SUB_TABLE *self);
    void (*SetNextSubTable)(SUB_TABLE *self, SUB_TABLE *next);
    SUB_TABLE * (*GetNextSubTable)(SUB_TABLE *self);
    void (*SetExtensions)(SUB_TABLE *self, TID_EXTENSIONS *tid_extensions);
    void (*GetExtensions)(SUB_TABLE *self, TID_EXTENSIONS *tid_extensions);
    void (*AllocationState)(SUB_TABLE *self, UBYTE allocation_state);
    void (*SubTableParams)(SUB_TABLE *self, SUB_TABLE_PARAMS *sub_table_params);
    void (*AcquisitionParams)(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout);
    void (*SectionAcquired)(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
    BOOLEAN (*Status)(SUB_TABLE *self, STATUS field);
    void (*FreeSections)(SUB_TABLE *self);
    SECTION * (*GetFirstSection)(SUB_TABLE *self);
    void (*SetPriority)(SUB_TABLE *self, UBYTE priority);
    UBYTE (*GetPriority)(SUB_TABLE *self);
    void (*SetXconnection)(SUB_TABLE *self, XCONNECTION xconnection);
    XCONNECTION (*GetXconnection)(SUB_TABLE *self);
    SUB_TABLE *(*GetNextXlink)(SUB_TABLE *self);
    /* EIT_SC_SUB_TABLE specific... */
    USHORT (*GetDaySegmentOffset)(SUB_TABLE *self, USHORT date, EITSC_DATA_FORM data_form);
    EIT_SCHED_DAYS (*GetDays)(SUB_TABLE *self);
} SUB_TABLE_CLASS_EIT_SC;

typedef struct _eit_sec_identity
{
    SERVICE_REF svc_ref;
    UBYTE       table_id;
    UBYTE       ver_no;
    UBYTE       section_number;
} EIT_SEC_IDENTITY;

#ifdef EITSC_OPEN_FILTER_MONITORING
typedef struct _eitsc_db_data
{
    SUB_TABLE_EIT_SC        *sub_table;
    struct _eitsc_db_data   *next;
} EITSC_DB_DATA;

typedef struct _svc_data_eitsc
{
    USHORT                      service_id;
    struct _svc_data_eitsc      *next;
    EITSC_DB_DATA               *eitsc_db_data;
} SVC_DATA_EITSC;

typedef SVC_DATA_EITSC* SVC_DATA_EITSC_P;
#endif /* #ifdef EITSC_OPEN_FILTER_MONITORING */

extern const SUB_TABLE_CLASS_EIT_SC sub_table_class_eit_sc;

#ifdef TRUST_EITSC_FLAG_FROM_SDT
/*******************************************************************************
 *
 *  Function Name : ConfigureEitscSubtable
 *  Description   : Configures the field eitsc_flag_in_sdt in the
 *                :      SUB_TABLE_EIT_SC
 *  Parameters    : SUB_TABLE *self, BOOLEAN eitsc_flag
 *  Changes       : eitsc_flag_in_sdt
 *  Returns       : NONE
 *
 ******************************************************************************/
void ConfigureEitscSubtable(SUB_TABLE *self, BOOLEAN eitsc_flag);
#endif /* TRUST_EITSC_FLAG_FROM_SDT */

STATUS EitscScheduleSubTable(SUB_TABLE_EIT_SC *self);
STATUS EitscDescheduleSubTable(SUB_TABLE_EIT_SC *self);
/* eit schedule sub-table class instantiation */
void EitExtractSectionIdentity(UBYTE *sec_data, EIT_SEC_IDENTITY *eit_sec_identity);

#endif


