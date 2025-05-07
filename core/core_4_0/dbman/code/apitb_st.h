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
*  Project Name        :  XTV Core
*  Task/Module Name    :  DBManager: Code Download Subtable acquisition
*  File Name           :  cdt_st.h
*  Author              :  Jason Cui
*  Originated          :  16/02/96
*
*  Description         :  Definition of CDT subtable and methods.
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   EDWARDSL  $$Date:   Aug 26 2003 13:59:26  $
*
******************************************************************************/

#ifndef APITB_ST_INCLUDED
#define APITB_ST_INCLUDED

/* apit SUB-TABLE class : derived from SUB_TABLE */
typedef enum _STORE_SECTION_STATUS_
{
    STORE_SECTION_OK,
    STORE_SECTION_MAX_SECTIONS_COLLECTED,
    STORE_SECTION_INVALID_TAG,
    STORE_SECTION_NOT_OK
} STORE_SECTION_STATUS;

typedef struct sub_table_apit
{
    struct sub_table_apit *next;
    /* methods */
    const struct sub_table_class_apit *class;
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
    USHORT timeout;
    TAG tag;
    USHORT num_of_sections;
    FILTER_TYPE filter_request_type;
    FILTER_PARAMS acq_params;
    REQUEST_NOTIFICATION notify;
}SUB_TABLE_APIT;

typedef struct sub_table_class_apit
{
    BOOLEAN (*Lock)(SUB_TABLE *self, USHORT wait_time);
    BOOLEAN (*Unlock)(SUB_TABLE *self);
    void (*SetNextSubTable)(SUB_TABLE *self, SUB_TABLE *next);
    SUB_TABLE * (*GetNextSubTable)(SUB_TABLE *self);
    void (*SetExtensions)(SUB_TABLE *self, TID_EXTENSIONS *tid_extensions);
    void (*GetExtensions)(SUB_TABLE *self, TID_EXTENSIONS *tid_extensions);
    void (*AllocationState)(SUB_TABLE *self, UBYTE allocation_state);
    void (*SubTableParams)(SUB_TABLE *self, SUB_TABLE_PARAMS *sub_table_params);
    void (*AcquisitionParams)(SUB_TABLE *self, ACQUISITION_PARAMETERS *acquisition_params, USHORT *timeout);
    void (*SectionAcquired)(SUB_TABLE *self, BOOLEAN new_version, SECTION *section, XCONNECTION xconnection);
    BOOLEAN (*Status)(SUB_TABLE *self, STATUS field);
    void (*FreeSections)(SUB_TABLE *self);
    SECTION * (*GetFirstSection)(SUB_TABLE *self);
    void (*SetPriority)(SUB_TABLE *self, UBYTE priority);
    UBYTE (*GetPriority)(SUB_TABLE *self);
    void (*SetXconnection)(SUB_TABLE *self, XCONNECTION xconnection);
    XCONNECTION (*GetXconnection)(SUB_TABLE *self);
    SUB_TABLE *(*GetNextXlink)(SUB_TABLE *self);
    void (*SetAcquisitionParams)(SUB_TABLE *self, TAG tag, FILTER_PARAMS *acq_params, USHORT timeout, REQUEST_NOTIFICATION callback);
}SUB_TABLE_CLASS_APIT;

extern const SUB_TABLE_CLASS_APIT sub_table_class_apit;

STORE_SECTION_STATUS SetSectionSlot(TAG tag, SECTION *section, USHORT *slot_number);
void ResetAllSectionSlots(TAG tag);
#endif

