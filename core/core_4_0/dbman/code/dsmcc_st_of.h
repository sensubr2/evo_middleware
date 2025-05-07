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
*  Task/Module Name    :  DBManager: DSM-CC Sub-table
*  File Name           :  dsmcc_st.h
*  Author              :  Chris Power
*  Originated          :  27/6/01
*
*  Description         :  DSMCC subtable and methods description.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   EDWARDSL  $$Date:   Aug 26 2003 14:00:54  $
*
******************************************************************************/

#ifndef DSMCC_ST_INCLUDED
#define DSMCC_ST_INCLUDED

/* dsmcc SUB-TABLE class : derived from SUB_TABLE */

typedef struct sub_table_dsmcc
{
    struct sub_table_dsmcc *next;
    /* methods */
    const struct sub_table_class_dsmcc *class;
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
    UBYTE *p_mod_block_count_info;/* this field will be used when DSMCC module contains greater than 256 module */
    USHORT pid;
    USHORT timeout;
    BOOLEAN update;
    UBYTE table_id;
} SUB_TABLE_DSMCC;

typedef struct sub_table_class_dsmcc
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
    void (*SetPid)(SUB_TABLE *self, USHORT dsmcc_pid);
    void (*SetTableId)(SUB_TABLE *self, UBYTE dsmcc_msg_type);
    void (*SetTimeout)(SUB_TABLE *self, USHORT timeout);
    void (*SetUpdate)(SUB_TABLE *self, BOOLEAN update);
} SUB_TABLE_CLASS_DSMCC;

/* dsmcc class object */

extern const SUB_TABLE_CLASS_DSMCC sub_table_class_dsmcc;

#endif

