/*****************************************************************************
*  Copyright (c) 2013  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : MHSI
*  Task/Module Name         : Internal tool functions
*  File Name                : mhsi_qc_tools.h
*  Author                   : Andrew Kirillov
*  Originated               : 26/07/2013
*
*  Description              : Header file for some internal MH.SI QC tool functions.
*
******************************************************************************/
#ifndef __INC_MHSI_QC_TOOLS__
#define __INC_MHSI_QC_TOOLS__

/*! \file mhsi_qc_tools.h
 *  \brief  Header file for MH.SI QC internal tool functions (helpers).
 */

#include "apimhsi_common_ext.h"
#include "mhsi_qc_internal.h"
#include "binxml_api.h"
#include "mhsi_qc_binxml_hlpr.h"

/**
 * QC Internal Function Prototypes
 */



#ifdef MHSI_ENABLE_SYSTEMSTRING

MHSI_INT_STATUS MHSI_QC_TOOLS_CopyBytesFromSystemString(
                                SYSTEMSTRING_Handle  system_string,
                                char                *p_plain_string_buffer,
                                uint32_t             buffer_length,
                                uint32_t            *p_bytes_copied_count);

MHSI_INT_STATUS MHSI_QC_TOOLS_GetBytesFromSystemString(
                                SYSTEMSTRING_Handle   system_string,
                                char                **p_plain_string_buffer,
                                uint32_t             *p_plain_string_length);

#endif /* MHSI_ENABLE_SYSTEMSTRING */

MHSI_INT_STATUS MHSI_QC_TOOLS_CopyBytesFromStringData(
                                const MHSI_API_STRING_DATA *p_string_data,
                                char                       *p_plain_string_buffer,
                                uint32_t                    buffer_length,
                                uint32_t                   *p_bytes_copied_count);

void MHSI_QC_TOOLS_GetPreferredLangMediaListIndex(const MHSI_QC_MEDIA_LIST_FIELDS *media_lists,
                                                  int32_t num_desc,
                                                  int32_t *matching_desc_indx);
#endif /* __INC_MHSI_QC_TOOLS__ */

