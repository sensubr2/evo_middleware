/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 4.5
*  Task/Module Name    :  DBManager: MHC Sub-table
*  File Name           :  mhc_st.h
*  Author              :  Ramesh babu P
*  Originated          :  17/12/2008
*
*  Description         :  MHC subtable and methods description.
*
******************************************************************************/

#ifndef MHC_ST_INCLUDED
#define MHC_ST_INCLUDED

/* mhc SUB-TABLE class : derived from SUB_TABLE */

typedef struct sub_table_mhc
{
    struct sub_table_mhc *next;
    /* methods */
    const struct sub_table_class_mhc *class;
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
    /* mhc extended fields */
    USHORT pid;
    UBYTE table_id;
    ULONG timeout;
    ULONG user_tag;
    ULONG request_handle;
    MHC_SECTION_LISTENER mhc_section_listener;
    BOOLEAN open_filter_enabled;    
    BOOLEAN controlled_open_filter_enabled;
} SUB_TABLE_MHC;

typedef struct sub_table_class_mhc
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
    void (*SetPid)(SUB_TABLE *self, USHORT mhc_pid);
    void (*SetTableId)(SUB_TABLE *self, UBYTE table_id);
    void (*SetTimeout)(SUB_TABLE *self, ULONG timeout);
    void (*SetUserTag)(SUB_TABLE *self, ULONG user_tag);
    void (*SetRequestHandle)(SUB_TABLE *self, ULONG request_handle);
    void (*SetSectionListener)(SUB_TABLE *self, MHC_SECTION_LISTENER mhc_section_listener);
    void (*SetOpenFilterMode)(SUB_TABLE *self, BOOLEAN open_filter_enabled);
    void (*SetControlledOpenFilterMode)(SUB_TABLE *self, BOOLEAN controlled_open_filter_enabled);
} SUB_TABLE_CLASS_MHC;

/* mhc class object */

extern const SUB_TABLE_CLASS_MHC sub_table_class_mhc;

#endif /* MHC_ST_INCLUDED */

