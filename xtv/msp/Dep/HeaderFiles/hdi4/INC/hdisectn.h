/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    : HDI/CORE
*  File Name           : hdisectn.h
*  Author              :
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.3  $$Author:   jhlee  $$Date:   Aug 11 2008 16:48:12  $
*
******************************************************************************/

#ifndef _HDISECTN_H
#define _HDISECTN_H

typedef struct sub_table_params
{
    UBYTE  table_id;
    USHORT table_id_extension_1;
    USHORT table_id_extension_2;
    USHORT table_id_extension_3;
    TABLE_ID_COMBINATIONS sub_table_id_mask;
} SUB_TABLE_PARAMS;

typedef enum acquisition_combinations
{
    ACQUIRE_SUB_TABLE                   = 0,
    ACQUIRE_SUB_TABLE_VERSION           = 1,
    ACQUIRE_SECTIONS                    = 2,
    ACQUIRE_SECTIONS_VERSION            = 3,
    ACQUIRE_SUB_TABLE_VERSION_NEGATIVE  = 4
} ACQUISITION_COMBINATIONS;

typedef struct acquisition_params
{
    USHORT pid;
    UBYTE  first_section_number;
    UBYTE  last_section_number;
    UBYTE  version_number;
    ACQUISITION_COMBINATIONS acquisition_mask;
} ACQUISITION_PARAMS;

#define NO_SECTION_FILTER     16
#define NO_ACQUISITION        17
#define BUFFER_NOT_AVAILABLE  18
#define BUFFER_NOT_ALLOCATED  19

extern HDI_STATUS COREGetSectionBufferEx (TAG  request_tag,
                                        UBYTE  *section_header_p,
                                        UBYTE  section_header_length,
                                        UBYTE  **buffer_data_ptr_p,
                                        USHORT *copy_offset_p,
                                        USHORT *copy_length_p,
                                        TAG    *section_buffer_id_p);

extern HDI_STATUS COREGetSectionBuffer (USHORT section_size,
                                        UBYTE  **buffer_data_ptr_p,
                                        TAG    *section_buffer_id_p);
extern HDI_STATUS COREFreeSectionBuffer (TAG section_buffer_id);

extern HDI_STATUS HDIRequestSectionAcquisitionXt (DEVICE_NO device_no,
                                                SUB_TABLE_PARAMS   *sub_table_filter_params_p,
                                                ACQUISITION_PARAMS *acquisition_filter_params_p,
                                                USHORT             event_qualifier,
                                                TAG                request_tag,
                                                TAG                *acquisition_tag_p);

extern HDI_STATUS HDICancelSectionAcquisitionXt (DEVICE_NO device_no,
                                               TAG acquisition_tag);

#endif /* #ifndef _HDISECTN_H */
