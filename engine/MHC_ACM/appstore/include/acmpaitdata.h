/******************************************************************************
*           Copyright (c) 2026      : Synamedia
*
*            P R O P R I E T A R Y      C O N F I D E N T I A L
*******************************************************************************
* The copyright of this document is vested in Synamedia Ltd.
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name        :  MHC_ACM
*  Task/Module Name    :  ACM PAIT Data
*  File Name           :  acmpaitdata.h
*  Author              :
*  Originated          :
*
*  Description         :  Exposes APIs to read PAIT.xml transponder list data
*
*******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
******************************************************************************/

#ifndef _ACMPAITDATA_H_
#define _ACMPAITDATA_H_

#ifdef FEATURE_APPSTORE

/* Annotation macros — empty by design; defined here if not already available */
#ifndef _in_
#define _in_
#endif
#ifndef _out_
#define _out_
#endif
#ifndef _in_out_
#define _in_out_
#endif

#include "appcatalog.h"

/*
 * MhcAcmApiPaitGetDefaultTuningData
 *
 * Reads default tuning data for all entry points from PAIT.xml.
 *
 * Parameters:
 *   is_super_lnb_active [in]  - Identify caller requesting for superlnb or
 *                               universallnb data
 *   entrypoint_count    [in]  - Expected number of entry points (capacity)
 *   default_entry_point [out] - Array of SATELLITE_DELIVERY to be populated
 *
 * Returns:
 *   PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS           - data read successfully
 *   PAIT_TRNSPONDER_PARSE_STATUS_EP_COUNT_MISMATCH - PAIT.xml transponder
 *       entry count does not match entrypoint_count
 *   PAIT_TRNSPONDER_PARSE_STATUS_MISSING_EP_DATA   - incomplete tuning-data
 *       properties (TUNING_DATA_PROP_TYPE_MAX_COUNT condition)
 *   PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER        - all other failures
 */
PAIT_TRNSPONDER_PARSE_STATUS MhcAcmApiPaitGetDefaultTuningData(
    _in_     BOOLEAN            is_super_lnb_active,
    _in_     USHORT             entrypoint_count,
    _out_    SATELLITE_DELIVERY *default_entry_point);

/*
 * MhcAcmApiPaitGetDefaultEntryPointName
 *
 * Reads default entry point names for all entry points from PAIT.xml.
 * Names are stored as a flat buffer: entry_point_names[i * EPGE_NV_MAX_SATELLITE_NAME]
 * gives the name for entry point i (NUL-terminated, zero-padded to
 * EPGE_NV_MAX_SATELLITE_NAME bytes).
 *
 * Parameters:
 *   is_super_lnb_active [in]  - Identify caller requesting for superlnb or
 *                               universallnb data
 *   entrypoint_count    [in]  - Expected number of entry points (capacity)
 *   entry_point_names   [out] - Flat byte buffer allocated by the caller.
 *                               Must be at least
 *                               (entrypoint_count * EPGE_NV_MAX_SATELLITE_NAME)
 *                               bytes in size before calling this function.
 *
 * Returns:
 *   PAIT_TRNSPONDER_PARSE_STATUS_SUCCESS          - names read successfully
 *   PAIT_TRNSPONDER_PARSE_STATUS_MISSING_EP_NAME  - PAIT.xml transponder
 *       entries do not match entrypoint_count or expected naming data is missing
 *   PAIT_TRNSPONDER_PARSE_STATUS_ERROR_OTHER      - all other failures
 */
PAIT_TRNSPONDER_PARSE_STATUS MhcAcmApiPaitGetDefaultEntryPointName(
    _in_     BOOLEAN  is_super_lnb_active,
    _in_     USHORT   entrypoint_count,
    _out_    UBYTE   *entry_point_names);

/*
 * MhcAcmApiPaitGetDefaultEntryPointIndex
 *
 * Reads the default startup entry point index from PAIT.xml.
 *
 * Parameters:
 *   startup_entry_point_index [out] Startup entry point index
 *
 * Returns:
 *   OK    - index read successfully
 *   ERROR - failed to read index
 */
STATUS MhcAcmApiPaitGetDefaultEntryPointIndex(
    _out_ USHORT *startup_entry_point_index);

#endif /* FEATURE_APPSTORE */

#endif /* _ACMPAITDATA_H_ */
