/*****************************************************************************
*  Copyright (c) 2019  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV Core
*  Task/Module Name    :  DBManager: SKEVTB SCHEDULE SUB-TABLE
*  File Name           :  skevtb_st.h
*  Author              :  Surya Bhagavan Surampudi
*  Originated          :  23/12/2019
*
*  Description         :  SKEVTB-SCH subtable definition.
*                      :
******************************************************************************/

#ifndef SKEVT_B_SC_ST_INCLUDED
#define SKEVT_B_SC_ST_INCLUDED

#define SECTION_RANDOM_LENGTH 100
typedef struct sub_table_skevtb_sc
{
    struct sub_table *next;
    const struct sub_table_class_skevtb_sc *class;
    USHORT table_id_extension_1;
    USHORT table_id_extension_2;
    USHORT table_id_extension_3;
    TABLE_ID_COMBINATIONS type;
    UBYTE version_number;
    UBYTE section_count;
    SECTION *section;
    struct table *parent;
    STATUS status;
    UBYTE priority;
    XCONNECTION xconnection;
} SUB_TABLE_SKEVTB_SC;

typedef struct sub_table_class_skevtb_sc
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
} SUB_TABLE_CLASS_SKEVTB_SC;

extern const SUB_TABLE_CLASS_SKEVTB_SC sub_table_class_skevtb_sc;

STATUS SKEVTBScScheduleSubTable(SUB_TABLE_SKEVTB_SC *self);
STATUS SKEVTBScDescheduleSubTable(SUB_TABLE_SKEVTB_SC *self);

extern STATUS DistillSectionSKEVTB (DB_ACCESS_CONTROL *access, UBYTE *section);
extern void printSKEVTBSectionData(unsigned char *ptr, int size);
#endif


