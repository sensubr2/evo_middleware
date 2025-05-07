/*****************************************************************************
*  Copyright (c) 2008  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core 4.0
*  Task/Module Name    :  DBManager: Multioffer PPV offer
*  File Name           :  moo_st.h
*  Author              :  Goutham J
*  Originated          :  17/04/2008
*
*  Description         :  MOO subtable definition.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef MOO_ST_INCLUDE
#define MOO_ST_INCLUDE

#define MAX_MOO_SECTIONS_BIT_FLAG 8 /* 8 byte * 8 bit = 256 bits. 1 bit for each section */	

/* ppv multioffer event SUB-TABLE class */
typedef struct sub_table_moo
{
    struct sub_table *next;
    /* methods */
    const struct sub_table_class_moo *class;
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

    /* ppv multioffer event specific */
    ULONG moo_section_rcvd_bitmask [ MAX_MOO_SECTIONS_BIT_FLAG ];	/* Maximum 256 sections */
} SUB_TABLE_MOO;

typedef struct sub_table_class_moo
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
} SUB_TABLE_CLASS_MOO;

extern const SUB_TABLE_CLASS_MOO sub_table_class_moo; 
#endif /* MOO_ST_INCLUDE */

