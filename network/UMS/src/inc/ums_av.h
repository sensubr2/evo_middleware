/*
 * Copyright (c) NDS Limited 2011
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

#ifndef UMS_AV_H_
#define UMS_AV_H_

/* This file defines constants shared across the AV services.
 *
 * Definitions that affect what gets defined:
 *
 * RELAX_URI - if defined, namespace checking is disabled (XML reading).
 *             Note that this will break output XML, so only define on
 *             input only source code.
 */

/** @cond PRIVATE_API */

/** @defgroup UMS_DEV_ARCH_ERRORS Generic UPNP errors.
 * @ingroup  UMS_TYPES
 *
 * These generic error codes are defined in the UPnP Device Architecture
 * specification and so may be returned in response to any action.
 *
 *  @{
 */

/** An argument with an invalid value was passed
 */
#define UPNP_SOAP_E_ARG_VALUE_INVALID   600

/** An argument value is less than the minimum or more than the
 * maximum value of the allowed value range, or is not in the allowed
 * value list. */
#define UPNP_SOAP_E_ARG_VALUE_OOR       601

/** The action failed because there was not sufficient memory available to
 * complete the action.
 */
#define UPNP_SOAP_E_OUT_OF_MEMORY       603

/** @} */

/** @defgroup AV_NAMESPACES AV namespaces
 * @ingroup UMS_TYPES
 *
 * The following macros specify the various XML namespaces used by the
 * AV services.
 *
 * @{
 */
#ifdef RELAX_URI
 #define NSURI_XML_SCHEMA "*"
 #define NSURI_XSI_SCHEMA "*"
 #define NSURI_UPNP_EVENT "*"
 #define NSURI_UPNP_CDS_V1 "*"
 #define NSURI_UPNP_CDS_V2 "*"
 #define NSURI_UPNP_SRS_V2 "*"
 #define NSURI_UPNP_SERVICE "*"
 #define NSURI_UPNP_DEVICE "*"
 #define NSURI_UPNP_CDS_MD "*"
 #define NSURI_DIDL_LITE "*"
 #define NSURI_DUBLIN_CORE "*"
 #define NSURI_AV_CDS_EVENT "*"
 #define NSURI_AV_SRS_EVENT "*"
 #define NSURI_AV_AVS "*"
 #define NSURI_AV_SRS "*"
 #define NSURI_AV_AVDT "*"
 #define NSURI_AV_CDS_AV_STRR "*"
 #define NSURI_AV_CDS_AV_SAT  "*"
#else

 /** Namespace URI for XML Schema Language 1.0 */
 #define NSURI_XML_SCHEMA "http://www.w3.org/2001/XMLSchema"

 /** Namespace URI for XML Schema Instance Document schema */
 #define NSURI_XSI_SCHEMA "http://www.w3.org/2001/XMLSchema-instance"

 /** Namespace URI for UPNP device architecture event.
  *
  * This is used in the event responses.
  */
 #define NSURI_UPNP_EVENT "urn:schemas-upnp-org:event-1-0"

 /** Namespace URI root for UPNP ContentDirectory services */
 #define NSURI_UPNP_CDS_ROOT "urn:schemas-upnp-org:service:ContentDirectory:"

 /** Namespace URI for UPNP ContentDirectory V1 service
  *
  * This is used in CDS action responses.
  */
 #define NSURI_UPNP_CDS_V1 NSURI_UPNP_CDS_ROOT "1"

 /** Namespace URI for UPNP ContentDirectory V2 service
  *
  * This is used in CDS action responses.
  */
 #define NSURI_UPNP_CDS_V2 NSURI_UPNP_CDS_ROOT "2"

 /** Namespace URI for UPNP ScheduledRecording service, excluding version
  */
 #define NSURI_UPNP_SRS_ROOT "urn:schemas-upnp-org:service:ScheduledRecording:"

 /** Namespace URI for UPNP ScheduledRecording V2 service
  *
  * This is used in SRS action responses.
  */
 #define NSURI_UPNP_SRS_V2 NSURI_UPNP_SRS_ROOT "2"

 /** Namespace URI for UPNP device architecture service.
  *
  * This is used in the service description XML.
  */
 #define NSURI_UPNP_SERVICE "urn:schemas-upnp-org:service-1-0"

 /** Namespace URI for UPNP device architecture service.
  *
  * This is used in the device description XML.
  */
#define NSURI_UPNP_DEVICE "urn:schemas-upnp-org:device-1-0"

 /** Namespace URI for UPNP CDS metadata.
  *
  * Used for metadata, including \<upnp:rating\>.
  */
 #define NSURI_UPNP_CDS_MD "urn:schemas-upnp-org:metadata-1-0/upnp/"

 /** Namespace URI for DIDL-Lite.
  *
  * Used for structure and metadata, including \<container\>,
  * \<item\>, \<res\>
  */
 #define NSURI_DIDL_LITE "urn:schemas-upnp-org:metadata-1-0/DIDL-Lite/"

 /** Namespace URI for Dublin Core.
  *
  * Used for metadata such as \<dc:title\>
  */
 #define NSURI_DUBLIN_CORE "http://purl.org/dc/elements/1.1/"

 /** Namespace URI for AV CDS event.
  *
  * Used by LastChange variable events.
  */
 #define NSURI_AV_CDS_EVENT "urn:schemas-upnp-org:av:cds-event"

 /** Namespace URI for AV SRS event.
  *
  * Used by LastChange variable events.
  */
 #define NSURI_AV_SRS_EVENT "urn:schemas-upnp-org:av:srs-event"

/** Namespace URI for AV Schema.
  *
  * Common structures for use in AV Schemas.
  * Used when accessing CDS features.
  */
 #define NSURI_AV_AVS "urn:schemas-upnp-org:av:avs"

 /** Namespace URI for SRS metadata and structure.
  *
  * Used in SRS responses.
  */
 #define NSURI_AV_SRS "urn:schemas-upnp-org:av:srs"

 /** Namespace URI for Datastructure Template.
  *
  * Used in SRS allowed value responses.
  */
 #define NSURI_AV_AVDT "urn:schemas-upnp-org:av:avdt"


/** Namespace URI for Datastructure Template.
  *
  * Used in CDS transform result, transform status elements
  */
#define NSURI_AV_CDS_AV_STRR "urn:schemas-upnp-org:av:strr"

/** Namespace URI for Datastructure Template.
  *
  * Used in CDS TransformList element
  */
#define NSURI_AV_CDS_AV_SAT  "urn:schemas-upnp-org:av:sat"

#endif /* RELAX_URI */

/** @} */

/** @endcond */

#endif /* UMS_AV_H_ */

