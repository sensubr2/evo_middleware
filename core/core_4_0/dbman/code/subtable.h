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
*  Task/Module Name    :  DB Manager: Sub-table
*  File Name           :  subtable.h
*  Author              :  J L Cunningham
*  Originated          :  19/12/95 10:43:12
*
*  Description         :  Section definitions and generic methods prototypes.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.7  $$Author:   prakashk  $$Date:   Apr 03 2007 14:13:14  $
*
******************************************************************************/

#ifndef SUB_TABLE_INCLUDED
#define SUB_TABLE_INCLUDED

#ifdef ENABLE_LP64_SUPPORT
#include "stdint.h"
#endif /* ENABLE_LP64_SUPPORT */

/* allocation states */

#define ALLOCATION_GRANTED          0
#define ALLOCATION_SUSPENDED        1
#define ALLOCATION_TIMEOUT          2
#define ALLOCATION_CANCELLED        3

/* sub-table status */

#define ST_EMPTY                    (0x0001)    /* bit settings */
#define ST_COMPLETE                 (0x0002)
#define ST_NEW_VERSION              (0x0004)
#define ST_ALLOCATED                (0x0008)
#define ST_UPDATING                 (0x0010)
#define ST_UNAVAILABLE              (0x0020)
#define ST_FULL_DEPTH_SCHEDULE      (0x0040)
#define ST_SCHEDULED_FOR_ACQ        (0x0080)    /* Recently introduced, not utilized for all the tables,
                                                   currently only for EITSC and SDTO. Moreover, this flag
                                                   is used only during the Open filter monitoring state*/
#define ST_NO_CRC_CHECK         (0x0100)
#define ST_SUPPLEMENTARY        (0x0200)
#define ST_NO_SI_ACQUIRE        (0x0400)
#define ST_ACQUISITION_STOPPED  (0x0800)
#define ST_CACHE                (0x1000)
#define ST_CONVERT_ACTUAL_TO_OTHERS        (0x2000)         /* Flag used to copy SDT-A to SDT-O */

/* sub-table mask access macros */

#define SET_STATUS(status, field) (status |= (field))       /* sets a status field */
#define RESET_STATUS(status, field) (status &= ~(field))    /* reset a status field */
#define STATUS_SET(status, field) (status & (field))        /* inspects a status field */

#define SET_FLAG        SET_STATUS
#define RESET_FLAG      RESET_STATUS
#define FLAG_STATUS     STATUS_SET

/* Callback function when table requested using CASM arrives */

#define FREE_OF_DEPENDENCIES    OK
#define DEPENDENCY_ON_SUB_TABLE NOT_OK

#define MAX_NUM_ST_CLBCK_FNS 2

/* Section Filter control Acquisition params*/
#define ACQUISITION_PARAMS_TYPE_ACQ_PARAMS      (0x00)
#ifdef CDI
#define ACQUISITION_PARAMS_TYPE_SEC_FILT_PARAMS (0x01)
#endif /* #ifdef CDI */

#define ACQUISITION_PARAMS_SECT_FILTER_CW_ONE_SHOT            0x01
#define ACQUISITION_PARAMS_SECT_FILTER_CW_IS_CRC_REQUIRED     0x02
#define ACQUISITION_PARAMS_SECT_FILTER_CW_IS_CRC_FAILURE_NOTIFY_REQUIRED  0x04

/* Non standard private section version field offset value, 
    it is 14th byte from sectio start in case of Telmex project */
#define NON_STANDARD_PRIVATE_SECTION_VERSION_FIELD        (0x0D)

typedef struct
{
    union
    {
        ACQUISITION_PARAMS acq_params;
#ifdef CDI
        SECTION_FILTER_PARAMS sec_filt;
#endif /* #ifdef CDI */
    } params;
    UBYTE   type;
} ACQUISITION_PARAMETERS;

typedef void(* ST_AVAILABLE_FN_CLBCK)(TAG);


/* parent SUB-TABLE class */
typedef struct sub_table
{
    struct sub_table *next;
    /* methods */
    const struct sub_table_class *class;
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
    /* only used if allowed subtables from several xconnections. Otherwise, the xconnection
    is stored in the structure dbm_xconnections in dbmanger.c */
    XCONNECTION xconnection;
} SUB_TABLE;

typedef struct sub_table_class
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
    /* This is the same as GetNextSubtable in case of tables acquired in only one xconnection */
    SUB_TABLE *(*GetNextXlink)(SUB_TABLE *self);
} SUB_TABLE_CLASS;


/* Handle to manage tables requested using CASM interface */
typedef struct
{
#ifdef ENABLE_LP64_SUPPORT
	uintptr_t id;
#else
    unsigned int id;
#endif /* ENABLE_LP64_SUPPORT */

    SUB_TABLE *sub_table;
    ST_AVAILABLE_FN_CLBCK FnSTAvailable;
} SUB_TABLE_HANDLE;


/* generic sub-table class: common tables and xconn dependant tables */
extern const SUB_TABLE_CLASS sub_table_class_common;
extern const SUB_TABLE_CLASS sub_table_class_xconn;

/* TOT and TDT sub-table class */
extern const SUB_TABLE_CLASS sub_table_class_tot;
extern const SUB_TABLE_CLASS sub_table_class_tdt;

/* fixed sub-table objects */
extern SUB_TABLE sub_table_pat;
extern SUB_TABLE sub_table_cat;
extern SUB_TABLE sub_table_nit;
extern SUB_TABLE sub_table_bat;
extern SUB_TABLE sub_table_tdt;
extern SUB_TABLE sub_table_pdt;
extern SUB_TABLE sub_table_tot;

#ifdef PPV_MULTIOFFER_SUPPORT
extern const SUB_TABLE_CLASS sub_table_class_mox;
extern const SUB_TABLE_CLASS sub_table_class_moc;
#endif /* PPV_MULTIOFFER_SUPPORT */

/* generic sub-table methods */
extern BOOLEAN LockSubTable(SUB_TABLE *self, USHORT wait_time);
extern BOOLEAN UnlockSubTable(SUB_TABLE *self);

extern void SetNextSubTable(SUB_TABLE *self, SUB_TABLE *next);
extern SUB_TABLE * GetNextSubTable(SUB_TABLE *self);

extern void SetExtensions(SUB_TABLE *self, TID_EXTENSIONS *tid_extensions);
extern void GetExtensions(SUB_TABLE *self, TID_EXTENSIONS *tid_extensions);

extern void AllocationState(SUB_TABLE *self, UBYTE allocation_state);
extern void SubTableParams(SUB_TABLE *self, SUB_TABLE_PARAMS *sub_table_params);
extern void AcquisitionParams(SUB_TABLE *self, ACQUISITION_PARAMETERS *acq_params, USHORT *timeout);
extern void SubTableSectionAcquired(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);

extern BOOLEAN SubTableStatus(SUB_TABLE *self, STATUS field);

extern void FreeSections(SUB_TABLE *self);
extern SECTION * GetFirstSection(SUB_TABLE *self);

extern void SetPriority(SUB_TABLE *self, UBYTE priority);
extern UBYTE GetPriority(SUB_TABLE *self);

extern void AddSection(SUB_TABLE *self, SECTION *section);

extern void SetXconnectionSubTable(SUB_TABLE *self, XCONNECTION xconnection);
extern XCONNECTION GetXconnectionSubTable(SUB_TABLE *self);
extern void SetXconnectionCommon(SUB_TABLE *self, XCONNECTION xconnection);
extern XCONNECTION GetXconnectionCommon(SUB_TABLE *self);
extern SUB_TABLE * GetNextXlink(SUB_TABLE *self);

#ifdef ENABLE_NIT_BAT_CACHING
void Table_DeleteFromFlash( TABLE_TYPE type );
STATUS Table_WriteToFlash( SUB_TABLE* sub_table, TABLE_TYPE type, ULONG size );
STATUS Table_ReadFromFlash( SUB_TABLE* sub_table, TABLE_TYPE type, 
                            USHORT* reqd_bat_nit_id, UBYTE* version_num );
#endif

#endif

