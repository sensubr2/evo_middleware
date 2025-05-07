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
*  Task/Module Name    :  DBManager: database access
*  File Name           :  sctesub_int.h
*  Author              :  Akash R
*  Originated          :  30/04/12
*  Description         :  SCTE subtitle class
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:     $$Author:   $$Date:    $
*
******************************************************************************/

typedef struct sub_table_scte_sub
{
    struct sub_table                       *next;
    const struct sub_table_class_scte_sub  *class;
    USHORT                                 table_id_extension_1;
    USHORT                                 table_id_extension_2;
    USHORT                                 table_id_extension_3;
    TABLE_ID_COMBINATIONS                  type;
    UBYTE                                  version_number;
    UBYTE                                  section_count;
    SECTION                                *section;
    struct table                           *parent;
    STATUS                                 status;
    UBYTE                                  priority;
    XCONNECTION                            xconnection;
    USHORT                                 pid;
    ULONG                                  request_handle;
} SUB_TABLE_SCTE_SUB;

typedef struct sub_table_class_scte_sub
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
} SUB_TABLE_CLASS_SCTE_SUB;

extern const SUB_TABLE_CLASS_SCTE_SUB sub_table_class_scte_sub;


