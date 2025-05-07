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
*  Task/Module Name    :  DBManager: AIT Sub-table
*  File Name           :  ait_st.h
*  Author              :  Tuttu Sunny
*  Originated          :  11/04/11
*
*  Description         :  AIT subtable definition.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   0.1  $$Author:   tuttus  $$Date:   Apr 11 2011 14:06:08  $
*
******************************************************************************/
#ifndef AIT_ST_INCLUDED
#define AIT_ST_INCLUDED

/* ait SUB-TABLE class : derived from SUB_TABLE */

typedef struct sub_table_ait
{
    struct sub_table_ait *next;
    /* methods */
    const struct sub_table_class_ait *class;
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
    /* extended fields */
	USHORT pid;
} SUB_TABLE_AIT;

typedef struct sub_table_class_ait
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
    void (*SetPid)(SUB_TABLE *self, USHORT pid);
    void (*ResetPid)(SUB_TABLE *self);
} SUB_TABLE_CLASS_AIT;

/* ait class object */

extern const SUB_TABLE_CLASS_AIT sub_table_class_ait;

#endif

