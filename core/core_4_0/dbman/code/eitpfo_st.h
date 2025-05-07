/*****************************************************************************
*  Copyright (c) 2009  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 4.5
*  Task/Module Name    :  DBManager: EIT Present/Following Others Subtable
*  File Name           :  eitpfo_st.h
*  Author              :  Goutham J
*  Originated          :  10/02/2009
*
*  Description         :  EITPF Others specific subtable description. 
*                      :
*
******************************************************************************/

#ifndef EITPFO_ST_INCLUDED
#define EITPFO_ST_INCLUDED

typedef struct sub_table_eit_pfo
{
    struct sub_table *next;
    /* methods */
    const struct sub_table_class_eit_pfo *class;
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
    UBYTE table_id; /* Used when actual and others are present */
} SUB_TABLE_EIT_PFO;

typedef struct sub_table_class_eit_pfo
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
} SUB_TABLE_CLASS_EIT_PFO;

extern const SUB_TABLE_CLASS_EIT_PFO sub_table_class_eit_pfo;


typedef struct _svc_data_eitpfo
{
    USHORT                      service_id;
    struct _svc_data_eitpfo     *next;
    SUB_TABLE_EIT_PFO           *sub_table;
} SVC_DATA_EITPFO;

typedef SVC_DATA_EITPFO* SVC_DATA_EITPFO_P;

#endif
