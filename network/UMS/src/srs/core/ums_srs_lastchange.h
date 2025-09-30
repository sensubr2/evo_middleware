/*
 * Copyright (c) NDS Limited 2012
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#ifndef UMS_SRS_LASTCHANGE_H_
#define UMS_SRS_LASTCHANGE_H_

#include <stdint.h>

#include "system_common.h"
#include "systemutil_xml.h"

#include "ums_common.h"



/** @cond PRIVATE_API */

/** @defgroup UMS_SRS_LAST_CHANGE SRS LastChange Helper
 * @ingroup UMS_SRS_SERVER
 *
 * This is a helper module that is used to construct a SRS LastChange XML
 * document.
 */

/** @addtogroup UMS_SRS_LAST_CHANGE
 * @{
 */

/** Creates a SRS LastChange document with an empty \<StateEvent\> element.
 *
 * @param[out] doc - SRS LastChange document.
 *
 * @retval #UMS_STATUS_OK - successfully created document.
 * @retval #UMS_STATUS_FAILED - failed to create document.
 */
SYSTEM_STATUS UMS_SRSS_LC_Create(SYSTEMUTIL_XML_Document_t *doc);

/** Adds a \<RecordScheduleCreated\> element to the supplied document.
 *
 * @param[in,out] doc - SRS LastChange document.
 *
 * @param[in] srs_id - SRS object id.
 *
 * @param[in] update_id - StateUpdateID value.
 *
 * @retval #UMS_STATUS_OK - successfully added element.
 * @retval #UMS_STATUS_FAILED - failed to add element.
 */
SYSTEM_STATUS UMS_SRSS_LC_RSAdd(SYSTEMUTIL_XML_Document_t doc,
                                const UMS_String srs_id,
                                uint32_t update_id);

/** Adds a \<RecordScheduleModified\> element to the supplied document.
 *
 * @param[in,out] doc - SRS LastChange document.
 *
 * @param[in] srs_id - SRS object id.
 *
 * @param[in] update_id - StateUpdateID value.
 *
 * @retval #UMS_STATUS_OK - successfully added element.
 * @retval #UMS_STATUS_FAILED - failed to add element.
 */
SYSTEM_STATUS UMS_SRSS_LC_RSMod(SYSTEMUTIL_XML_Document_t doc,
                                const UMS_String srs_id,
                                uint32_t update_id);

/** Adds a \<RecordScheduleDeleted\> element to the supplied document.
 *
 * @param[in,out] doc - SRS LastChange document.
 *
 * @param[in] srs_id - SRS object id.
 *
 * @param[in] update_id - StateUpdateID value.
 *
 * @retval #UMS_STATUS_OK - successfully added element.
 * @retval #UMS_STATUS_FAILED - failed to add element.
 */
SYSTEM_STATUS UMS_SRSS_LC_RSDel(SYSTEMUTIL_XML_Document_t doc,
                                const UMS_String srs_id,
                                uint32_t update_id);

/** Adds a \<RecordTaskCreated\> element to the supplied document.
 *
 * @param[in,out] doc - SRS LastChange document.
 *
 * @param[in] srs_id - SRS object id.
 *
 * @param[in] update_id - StateUpdateID value.
 *
 * @retval #UMS_STATUS_OK - successfully added element.
 * @retval #UMS_STATUS_FAILED - failed to add element.
 */
SYSTEM_STATUS UMS_SRSS_LC_RTAdd(SYSTEMUTIL_XML_Document_t doc,
                                const UMS_String srs_id,
                                uint32_t update_id);

/** Adds a \<RecordTaskModified\> element to the supplied document.
 *
 * @param[in,out] doc - SRS LastChange document.
 *
 * @param[in] srs_id - SRS object id.
 *
 * @param[in] update_id - StateUpdateID value.
 *
 * @retval #UMS_STATUS_OK - successfully added element.
 * @retval #UMS_STATUS_FAILED - failed to add element.
 */
SYSTEM_STATUS UMS_SRSS_LC_RTMod(SYSTEMUTIL_XML_Document_t doc,
                                const UMS_String srs_id,
                                uint32_t update_id);

/** Adds a \<RecordTaskDeleted\> element to the supplied document.
 *
 * @param[in,out] doc - SRS LastChange document.
 *
 * @param[in] srs_id - SRS object id.
 *
 * @param[in] update_id - StateUpdateID value.
 *
 * @retval #UMS_STATUS_OK - successfully added element.
 * @retval #UMS_STATUS_FAILED - failed to add element.
 */
SYSTEM_STATUS UMS_SRSS_LC_RTDel(SYSTEMUTIL_XML_Document_t doc,
                                const UMS_String srs_id,
                                uint32_t update_id);

/** @} */

/** @endcond */

#endif /* UMS_SRS_LASTCHANGE_H_ */

