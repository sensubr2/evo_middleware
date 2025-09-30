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

#ifndef UMS_SRS_XML_H_
#define UMS_SRS_XML_H_

#include <stdint.h>

#include "system_common.h"
#include "systemutil_xml.h"
#include "systemstring.h"
#include "systemtime.h"
#include "systemlocator.h"

#include "nds/xstd.h"

#include "ums_common.h"
#include "ums_srs_props.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_SRS_XML ScheduleRecording XML formatter
 * @ingroup UMS_SERVER
 *
 * This module provides functions that write XML output for the SRS
 * service.
 */

/** @addtogroup UMS_SRS_XML
 * @{
 */

/* forward declaration */
struct UMS_BM_Mdate;

/** Used with UMS_SRSS_XML_AddTimeProp() */
#define UMS_TIME_NOW ((SYSTEMTIME_TIMEDATE)0u)

/** Create an empty SRS document including a proprietary Vx Namespace.
 *
 * This document can be used for a RecordTask, RecordSchedule,
 * or RecordScheduleParts.
 *
 * @param[in] nds_ns - NDS proprietary namespace.
 *
 * @param[out] doc - The created document will be returned in this
 * pointer. The caller should call SYSTEMUTIL_XML_Document_free to
 * release the document.
 *
 * @retval #UMS_STATUS_OK - Document created.
 *
 * @retval #UMS_STATUS_FAILED - Generic error.
 */
SYSTEM_STATUS UMS_SRSS_XML_CreateVxNs(const UMS_String nds_ns,
                                     SYSTEMUTIL_XML_Document_t *doc);

/** Create an empty SRS document.
 *
 * This document can be used for a RecordTask, RecordSchedule,
 * or RecordScheduleParts.
 *
 * @param[out] doc - The created document will be returned in this
 * pointer. The caller should call SYSTEMUTIL_XML_Document_free to
 * release the document.
 *
 * @retval #UMS_STATUS_OK - Document created.
 *
 * @retval #UMS_STATUS_FAILED - Generic error.
 */
SYSTEM_STATUS UMS_SRSS_XML_Create(SYSTEMUTIL_XML_Document_t *doc);

/** Add a booking to the SRS document.
 *
 * @param[in] doc - SRS XML document.
 *
 * @param[in] srs_id - booking identifier.
 *
 * @param[out] item - reference to the added node.
 *
 * @retval #UMS_STATUS_OK - Booking added.
 *
 * @retval #UMS_STATUS_FAILED - Generic error.
 */
SYSTEM_STATUS UMS_SRSS_XML_AddBooking(SYSTEMUTIL_XML_Document_t doc,
                                     const UMS_String srs_id,
                                     SYSTEMUTIL_XML_Element_t *item);

/** Add encapsulated CDS properties, with an appropriate link to the
 * source CDS object.
 *
 * The XML document containing the CDS properties is escaped and added
 * to a cdsReference node. A link attribute on this node is used to
 * associate the reference with a particular CDS object. The link is not added
 * if \p doc is NULL.
 *
 * This allows CDS metadata to be referenced on:
 * - the associated schedule object in the EPG hierarchy
 *   (scheduledCDSObjectID)
 * - the recording associated with the task
 *   (recordedCDSObjectID)
 *
 * @param[in] item - SRS item to add the CDS reference to.
 *
 * @param[in] doc - Rendered XML string of CDS properties.
 *
 * @param[in] cds_id - Source CDS object identifier.
 *
 * @param[in] obj_prop - The SRS property to export this CDS data
 * with. Should be one of the SRS xxxCDSObjectID properties.
 *
 * @param[in] link_id - Identifier to use to link the cdsReference to
 * xxxCDSObjectID.
 *
 * @retval #UMS_STATUS_OK - CDS properties encapsulated and added.
 *
 * @retval #UMS_STATUS_FAILED - Generic error.
 */
SYSTEM_STATUS UMS_SRSS_XML_AddCDSRefProps(SYSTEMUTIL_XML_Element_t item,
                                          const UMS_String doc,
                                          const UMS_String cds_id,
                                          const UMS_String obj_prop,
                                          const UMS_String link_id);

/** Add 32 bit integer property.
 *
 * Properties representing durations may be set to #UMS_DURATION_INF to
 * indicate infinite duration.
 *
 * @param[in] item - Booking object node.
 *
 * @param[in] prop - Property to add.
 *
 * @param[in] val - Value of property.
 *
 * @retval UMS_STATUS_OK - Property written.
 *
 * @retval UMS_STATUS_FAILED - Generic error.
 */
SYSTEM_STATUS UMS_SRSS_XML_AddUintProp(SYSTEMUTIL_XML_Element_t item,
                                       enum ums_srs_property prop,
                                       uint32_t val);

/** Add 64 bit integer property.
 *
 * @param[in] item - Booking object node.
 *
 * @param[in] prop - Property to add.
 *
 * @param[in] val - Value of property.
 *
 * @retval UMS_STATUS_OK - Property written.
 *
 * @retval UMS_STATUS_FAILED - Generic error.
 */
SYSTEM_STATUS UMS_SRSS_XML_AddUint64Prop(SYSTEMUTIL_XML_Element_t item,
                                         enum ums_srs_property prop,
                                         xuint64_t val);

/** Add property specified by UMS_String.
 *
 * @param[in] item - Booking object node.
 *
 * @param[in] prop - Property to add.
 *
 * @param[in] upnp_val - Value of property.
 *
 * @retval UMS_STATUS_OK - Property written.
 *
 * @retval UMS_STATUS_FAILED - Generic error.
 */
SYSTEM_STATUS UMS_SRSS_XML_AddUMSStringProp(SYSTEMUTIL_XML_Element_t item,
                                            enum ums_srs_property prop,
                                            const UMS_String upnp_val);

/** Add locator property.
 *
 * @param[in] item - Booking object node.
 *
 * @param[in] prop - Property to add.
 *
 * @param[in] val - Value of property.
 *
 * @retval UMS_STATUS_OK - Property written.
 *
 * @retval UMS_STATUS_FAILED - Generic error.
 */
SYSTEM_STATUS UMS_SRSS_XML_AddLocatorProp(SYSTEMUTIL_XML_Element_t item,
                                          enum ums_srs_property prop,
                                          SYSTEMLOCATOR_Handle val);

/** Add time property specified as SYSTEMTIME_TIMEDATE.
 *
 * \p val may be set to #UMS_TIME_NOW to indicate the current time.
 *
 * @param[in] item - Booking object node.
 *
 * @param[in] prop - Property to add.
 *
 * @param[in] val - Value of property.
 *
 * @retval UMS_STATUS_OK - Property written.
 *
 * @retval UMS_STATUS_FAILED - Generic error.
 */
SYSTEM_STATUS UMS_SRSS_XML_AddTimeProp(SYSTEMUTIL_XML_Element_t item,
                                       enum ums_srs_property prop,
                                       SYSTEMTIME_TIMEDATE val);

/** Add time property specified as multidate time.
 *
 * @param[in] item - Booking object node.
 *
 * @param[in] prop - Property to add.
 *
 * @param[in] val - Value of property.
 *
 * @retval UMS_STATUS_OK - Property written.
 *
 * @retval UMS_STATUS_FAILED - Generic error.
 */
SYSTEM_STATUS UMS_SRSS_XML_AddMdateProp(SYSTEMUTIL_XML_Element_t item,
                                        enum ums_srs_property prop,
                                        const struct UMS_BM_Mdate *val);

/** Verifies that the supplied node has the expected element with the expected
 *  namespace.
 *
 * @param[in] node - node to validate.
 *
 * @param[in] ns_uri_exp - expected namespace URI.
 *
 * @param[in] ele_name_exp - expected element name.
 *
 * @retval #UMS_STATUS_OK - node valid.
 *
 * @retval #UMS_STATUS_FAILED - node invalid.
 */
SYSTEM_STATUS UMS_SRSS_XML_ValidateNode(SYSTEMUTIL_XML_Node_t node,
                                        const UMS_String ns_uri_exp,
                                        const UMS_String ele_name_exp);

/** @} */

/** @endcond */

#endif /* UMS_SRS_XML_H_ */
