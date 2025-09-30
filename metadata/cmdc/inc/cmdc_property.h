/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _CMDC_PROPERTY_H
#define _CMDC_PROPERTY_H

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif


/**
  *@addtogroup  CMDC_Property
  *
  @par Overview
    A library to handle properties
  *@{
*/

/**  @brief  EXAMPLE:


CONTENT

   CONTENT
 ---------------
| id - STRING
| content_expiry - LONG
| type - INT
| adult - bool
| source - STRING
| instance_id - STRING
| uri - STRING
| duration - LONG
| MEDIA - Object[array]
| CREDITS - Object[array]
|
|
|
|
|
|---------------



MEDIA
----------------------
|uri - STRING
|classification - STRING
|
----------------------

CREDITS
--------------------
|classification - STRING
|personTitle - STRING
|personGivenName - STRING
|personFamilyName - STRING
| organisation - STRING
| MEDIA - Object[array]
---------------------
*/


/**  @brief CMDC Property Identifier
 *
 * A unique ID for each property that can come from CMDC.
 * 1)
 * for example, if there is NAME in Media and also a NAME in Content, there
 * would be two properties, like CONTENT_NAME and MEDIA_NAME
 *
 * 2)
 * Also, an object within another (parent) object is considered a property
 * of the parent. For example, if Content contains Media, and Media
 * contains Name, there would be a property like CONTENT_MEDIA
 * (but not CONTENT_MEDIA_NAME)
 */


#define CMDC_API_COMP_ID        1


/**  @brief - 32-bit Create ID - Presently the first 8 bits are reserved for future use. 4 Bits for Module Id, 10 Bits for  Object name and 10 bits for each
of the propert in  Object name */

#define CMDC_API_CREATE_ID(OBJECTID,PROPERTYID) \
    ((uint32_t)(( ((uint32_t)CMDC_API_COMP_ID  & (uint32_t)0xF) << 20) | (((uint32_t)(OBJECTID)  & (uint32_t)0x3FF) << 10)  \
    | ((uint32_t)(PROPERTYID) & (uint32_t)0x3FF) ))

/**  @brief - Internal to retrieve  */
#define CMDC_API_GET_MODULE_ID(IDENTIFIER) \
     ( ( (uint32_t)(IDENTIFIER) &  0x00F00000U) >> 20 )

/**  @brief - object id to retrieve  */
#define CMDC_API_GET_OBJECT_ID(IDENTIFIER) \
     ( ( (uint32_t)(IDENTIFIER) &  0x000FFD00U) >> 10 )

/**  @brief - property id to retrieve  */
#define CMDC_API_GET_PROPERTY_ID(IDENTIFIER ) \
    ( (uint32_t)(IDENTIFIER) &  0x000003FFU)

/** @brief - Object Identifier to create property ID for all properties. */

#define CMDC_API_OBJECT_ID_CLASSIFICATION                      (1)     /*!< @brief - OBJECT ID for classification object */
#define CMDC_API_OBJECT_ID_MEDIA                               (2)     /*!< @brief - OBJECT ID for media object */
#define CMDC_API_OBJECT_ID_MATERIAL                            (3)     /*!< @brief - OBJECT ID for material object */
#define CMDC_API_OBJECT_ID_SERVICE_DELIVERY                    (4)     /*!< @brief - OBJECT ID for service delivery object */
#define CMDC_API_OBJECT_ID_CONTENT_INSTANCE_DELIVERY           (5)     /*!< @brief - OBJECT ID for content instance delivery object */
#define CMDC_API_OBJECT_ID_SERVICE_GENRE                       (6)     /*!< @brief - OBJECT ID for service genre object */
#define CMDC_API_OBJECT_ID_SERVICE                             (7)     /*!< @brief - OBJECT ID for service object */
#define CMDC_API_OBJECT_ID_CONTENT                             (8)     /*!< @brief - OBJECT ID for content object */
#define CMDC_API_OBJECT_ID_CREDIT                              (9)     /*!< @brief - OBJECT ID for credit object */
#define CMDC_API_OBJECT_ID_OFFER                               (10)    /*!< @brief - OBJECT ID for offer object */
#define CMDC_API_OBJECT_ID_TIME_OFFSET                         (11)    /*!< @brief - OBJECT ID for time offset object */
#define CMDC_API_OBJECT_ID_CONTENT_MEDIA                       (12)    /*!< @brief - OBJECT ID for content media object */
#define CMDC_API_OBJECT_ID_SUGGESTION                          (13)    /*!< @brief - OBJECT ID for suggestion object */
#define CMDC_API_OBJECT_ID_KEYWORD                             (14)    /*!< @brief - OBJECT ID for keyword object */
#define CMDC_API_OBJECT_ID_EXTENDED_PARENTAL_RATING            (15)    /*!< @brief - OBJECT ID for extended parental rating object */
#define CMDC_API_OBJECT_ID_CONTENT_NDS_DRM_ATTRIBUTES          (16)    /*!< @brief - OBJECT ID for CONTENT NDS DRM ATTRIBUTES object */
#define CMDC_API_OBJECT_ID_OFFER_NDS_DRM_ATTRIBUTES            (17)    /*!< @brief - OBJECT ID for OFFER NDS DRM ATTRIBUTES object */
#define CMDC_API_OBJECT_ID_CATALOGUE_ID_OBJECT                 (18)    /*!< @brief - OBJECT ID for catalogue id object */
#define CMDC_API_OBJECT_ID_FACET                               (19)    /*!< @brief - OBJECT ID for facet object */
#define CMDC_API_OBJECT_ID_PROVIDER_GROUP                      (20)    /*!< @brief - OBJECT ID for provider group object */
#define CMDC_API_OBJECT_ID_SOURCE_FACET_VALUE                  (21)    /*!< @brief - OBJECT ID for source facet object */
#define CMDC_API_OBJECT_ID_CHANNEL_FACET_VALUE                 (22)    /*!< @brief - OBJECT ID for channel facet object */
#define CMDC_API_OBJECT_ID_BROADCASTER_FACET_VALUE             (23)    /*!< @brief - OBJECT ID for broadcaster facet object */
#define CMDC_API_OBJECT_ID_GENRE_FACET_VALUE                   (24)    /*!< @brief - OBJECT ID for genre facet object */
#define CMDC_API_OBJECT_ID_PRICE_FACET_VALUE                   (25)    /*!< @brief - OBJECT ID for price facet object */
#define CMDC_API_OBJECT_ID_VIDEO_FORMAT_FACET_VALUE            (26)    /*!< @brief - OBJECT ID for video format facet object */
#define CMDC_API_OBJECT_ID_BROADCAST_DATETIME_FACET_VALUE      (27)    /*!< @brief - OBJECT ID for broadcast datetime facet object */
#define CMDC_API_OBJECT_ID_AUDIO_LANGUAGE_FACET_VALUE          (28)    /*!< @brief - OBJECT ID for audio language facet object */
#define CMDC_API_OBJECT_ID_PROVIDER_GROUP_FACET_VALUE          (29)    /*!< @brief - OBJECT ID for provider group facet object */
#define CMDC_API_OBJECT_ID_OPERATOR_SPECIFIC_DATA_TYPE         (30)    /*!< @brief - OBJECT ID for operator specific data type object */
#define CMDC_API_OBJECT_ID_MARKETING_TARGET                    (31)    /*!< @brief - OBJECT ID for marketing target object */
#define CMDC_API_OBJECT_ID_CONTENT_MEDIA_CHUNK                 (32)    /*!< @brief - OBJECT ID for content media chunk object */
#define CMDC_API_OBJECT_ID_EXTENDED_DESCRIPTION                (33)    /*!< @brief - OBJECT ID for extended description object */
#define CMDC_API_OBJECT_ID_OOB_TUNNEL                          (34)    /*!< @brief - OBJECT ID for oob tunnel object */
#define CMDC_API_OBJECT_ID_IPADDRESS                           (35)    /*!< @brief - OBJECT ID for IP address object */
#define CMDC_API_OBJECT_ID_MPEGTABLE                           (36)    /*!< @brief - OBJECT ID for mpeg table object */
#define CMDC_API_OBJECT_ID_ON_DEMAND_SERVER                    (37)    /*!< @brief - OBJECT ID for on demand server object */
#define CMDC_API_OBJECT_ID_OOB_CONFIG_RESPONSE                 (38)    /*!< @brief - OBJECT ID for oob config response object */
#define CMDC_API_OBJECT_ID_HEADER                              (39)    /*!< @brief - OBJECT ID for header object */
#define CMDC_API_OBJECT_ID_ERROR                               (40)    /*!< @brief - OBJECT ID for error object */
#define CMDC_API_OBJECT_ID_SERVICE_NDS_DRM_ATTRIBUTES          (41)    /*!< @brief - OBJECT ID for SERVICE NDS DRM ATTRIBUTES object */
#define CMDC_API_OBJECT_ID_RELATED_SERVICE                     (42)    /*!< @brief - OBJECT ID for related service object */
#define CMDC_API_OBJECT_ID_REGION                              (43)    /*!< @brief - OBJECT ID for region object */
#define CMDC_API_OBJECT_ID_STATUS                              (44)    /*!< @brief - OBJECT ID for status object */
#define CMDC_API_OBJECT_ID_TEXT_FACET_VALUE                    (45)    /*!< @brief - OBJECT ID for text facet value object */
#define CMDC_API_OBJECT_ID_RECMND_KEYVAL_OBJECT                (46)    /*!< @brief - OBJECT ID for recommend keyvalue object */
#define CMDC_API_OBJECT_ID_RECMND_KEYVAL_RESPONSE              (47)    /*!< @brief - OBJECT ID for recommend keyvalue response object */
#define CMDC_API_OBJECT_ID_RECMND_STND_RESPONSE                (48)    /*!< @brief - OBJECT ID for recommend standard object */
#define CMDC_API_OBJECT_ID_MULTIWORD_SUGGESTION                (49)    /*!< @brief - OBJECT ID for multiWord suggestion object */

/** @brief - Object Identifier to create property ID for all properties. */
#define CMDC_HEP_API_OBJECT_ID_PURCHASE_OPTIONS                (50)   /*!< @brief - OBJECT ID for 'purchaseOption' object */
#define CMDC_HEP_API_OBJECT_ID_PURCHASE_OPTION                 (51)   /*!< @brief - OBJECT ID for 'purchaseOptions' object */
#define CMDC_HEP_API_OBJECT_ID_MONETARY                        (52)   /*!< @brief - OBJECT ID for 'monetory' object */
#define CMDC_HEP_API_OBJECT_ID_PROMOTION                       (53)   /*!< @brief - OBJECT ID for 'promotion' object */
#define CMDC_API_OBJECT_ID_STAR_RATINGS                        (54)   /*!< @brief - OBJECT ID for 'starRatings' object */
#define CMDC_API_OBJECT_ID_CA_PARAMETER                        (55)   /*!< @brief - OBJECT ID for 'caParameter' object */
#define CMDC_API_OBJECT_ID_GROUP_REFERENCE                     (56)   /*!< @brief - OBJECT ID for 'GroupReference' object */

#define CMDC_API_OBJECT_ID_AWARDS_INFO                         (57)   /*!< @brief - OBJECT ID for 'awardsInfo' object */
#define CMDC_API_OBJECT_ID_CHAPTER                             (58)   /*!< @brief - OBJECT ID for 'chapters' object*/
#define CMDC_API_OBJECT_ID_SERVICE_ID_FACET_VALUE              (59)    /*!< @brief - OBJECT ID for serviceId facet value object */

#define CMDC_API_OBJECT_ID_LABELED_MULTIWORD_SUGGESTION        (60)    /*!< @brief - OBJECT ID for 'labelledSuggestions' for multi word suggestion */
#define CMDC_API_OBJECT_ID_CLASSIFICATION_ID_MAPPING           (61)   /*!< @brief - OBJECT ID for 'classificationIdMapping' object */
#define CMDC_API_OBJECT_ID_NODE_MAPPING                        (62)   /*!< @brief - OBJECT ID for 'nodeMapping' object */

/* 4K IPMC: Below one is added to support retriving of offer payload/fecm for linear events: IP_CMDC_LINEAR_OFFERS */
/** @brief - Object Identifier to create property ID for all linear offer properties. */
#define CMDC_API_OBJECT_ID_LINEAR_OFFER                        (63)    /*!< @brief - OBJECT ID for offer object */


/**  @brief - Classification Resource Type and its properties */

#define CMDC_API_PROPERTY_CLASSIFICATION_OBJECT                                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,0)   /*!< @brief - OBJECT - Classification Resource Type and its properties */
#define CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_IDENTIFIER                          CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,1)   /*!< @brief - SYSTEMLOCATOR - Classification Identifier: Unique string identifier */
#define CMDC_API_PROPERTY_CLASSIFICATION_I_SORT                                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,2)   /*!< @brief - INTEGER - sort types refer #CMDC_API_PB_Sort_Type_t*/
#define CMDC_API_PROPERTY_CLASSIFICATION_B_LEAF                                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,3)   /*!< @brief - BOOLEAN - Is Classification a leaf classification. Refer #CMDC_API_Boolean_Type_t */
#define CMDC_API_PROPERTY_CLASSIFICATION_I_TYPE                                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,4)   /*!< @brief - STRING - Classification type. Refer CMDC_API_CLASSIFICATION_TYPE_ */
#define CMDC_API_PROPERTY_CLASSIFICATION_B_ADULT                                    CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,5)   /*!< @brief - BOOLEAN - Is Classification an adult classification. Refer #CMDC_API_Boolean_Type_t */
#define CMDC_API_PROPERTY_CLASSIFICATION_S_NAME                                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,6)   /*!< @brief - STRING - Name of the Classification. */
#define CMDC_API_PROPERTY_CLASSIFICATION_S_FILTERS                                  CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,7)   /*!< @brief - STRING - A filter is a string with the following format: displayName,queryParameter */
#define CMDC_API_PROPERTY_CLASSIFICATION_B_HIDDEN                                   CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,8)   /*!< @brief - BOOLEAN - Is Classification hidden. Refer #CMDC_API_Boolean_Type_t */
#define CMDC_API_PROPERTY_CLASSIFICATION_B_DEFAULT                                  CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,9)   /*!< @brief - BOOLEAN - Is Classification a default classification for a catalogue. Refer #CMDC_API_Boolean_Type_t */
#define CMDC_API_PROPERTY_CLASSIFICATION_S_ROOT_TYPE                                CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,10)  /*!< @brief - STRING - Identifies entry points for the classification schemes */
#define CMDC_API_PROPERTY_CLASSIFICATION_S_BARKER_URL                               CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,11)  /*!< @brief - STRING - Barker URL*/
#define CMDC_API_PROPERTY_CLASSIFICATION_S_DESCRIPTION                              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,12)  /*!< @brief - STRING - Description about the classification */
#define CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_EXTENDED_PARENTAL_RATING            CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,13)  /*!< @brief - OBJECT - Parental Rating of the classification */
#define CMDC_API_PROPERTY_CLASSIFICATION_I_NUMOFCONTENT                             CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,14)  /*!< @brief - INTEGER - Number of Contents in the classification */
#define CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_PARENT_CLASSIFICATION_ID            CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,15)  /*!< @brief - Deprecated SYSTEMLOCATOR - Parent Classification Identifier: Unique string identifier */
#define CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_MEDIA                               CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,16)  /*!< @brief - OBJECT - Media within the classification. Refer #CMDC_API_PROPERTY_MEDIA_OBJECT */
#define CMDC_API_PROPERTY_CLASSIFICATION_S_SHORT_NAME                               CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,17)  /*!< @brief - STRING - short name for the classification */
#define CMDC_API_PROPERTY_CLASSIFICATION_S_SOFT_KEY_NAME                            CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,18)  /*!< @brief - STRING - RCU Color key / Soft key name associated for the classification */
#define CMDC_API_PROPERTY_CLASSIFICATION_S_KEY                                      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,19)  /*!< @brief - STRING - Classification Key. */
#define CMDC_API_PROPERTY_CLASSIFICATION_I_ROOT_TYPE                                CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,20)  /*!< @brief - INTEGER - Is now deprecated Please use CMDC_API_PROPERTY_CLASSIFICATION_S_ROOT_TYPE */
#define CMDC_API_PROPERTY_CLASSIFICATION_S_RENG_ATTRIBUTES                          CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,21)  /*!< @brief - STRING - Attributes to use whn requesting recommendations */
#define CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_RELATED_MATERIAL                    CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,22)  /*!< @brief - OBJECT - Material associated to this classification. Refer #CMDC_API_PROPERTY_MATERIAL_OBJECT */
#define CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_CLASSIFICATION                      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,23)  /*!< @brief - OBJECT - Classification object within classification object.Refer #CMDC_API_PROPERTY_CLASSIFICATION_OBJECT*/
#define CMDC_API_PROPERTY_CLASSIFICATION_B_HAS_CONTENT                              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,24)  /*!< @brief - BOOLEAN - indicating if the classification has any content associated with it or not. Refer #CMDC_API_Boolean_Type_t */
#define CMDC_API_PROPERTY_CLASSIFICATION_I_SORT_DIRECTION                           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION,25)  /*!< @brief - INTEGER - sort direction, refer CMDC_API_PB_DIRECTION_ */

/**  @brief - Media Resource Type and its properties */

#define CMDC_API_PROPERTY_MEDIA_OBJECT                                              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MEDIA,0)  /*!< @brief - OBJECT - Media Resource Type and its properties */
#define CMDC_API_PROPERTY_MEDIA_S_URI                                               CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MEDIA,1)  /*!< @brief - STRING - Media URI */
#define CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE                               CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MEDIA,2)  /*!< @brief - INTEGER - Media Classification Type- Refer CMDC_API_MEDIA_CLASSIFICATION_TYPE_ */
#define CMDC_API_PROPERTY_MEDIA_S_MIME_TYPE                                         CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MEDIA,3)  /*!< @brief - STRING - Mime type for the media */
#define CMDC_API_PROPERTY_MEDIA_OBJECT_EXTENDED_PARENTAL_RATING                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MEDIA,4)  /*!< @brief - OBJECT - Parental Rating of the Media */
#define CMDC_API_PROPERTY_MEDIA_B_ADULT                                             CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MEDIA,5)  /*!< @brief - OBJECT - Adult flag for the Media */
#define CMDC_API_PROPERTY_MEDIA_I_HEIGHT                                            CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MEDIA,6)  /*!< @brief - INTEGER - Height of media (Y resolution) */
#define CMDC_API_PROPERTY_MEDIA_I_WIDTH                                             CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MEDIA,7)  /*!< @brief - INTEGER - Width of Media (X resolution) */

/**  @brief - Material Resource Type and its properties */

#define CMDC_API_PROPERTY_MATERIAL_OBJECT                                           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MATERIAL,0) /*!< @brief - OBJECT - Material Resource Type and its properties */
#define CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE                           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MATERIAL,1) /*!< @brief - INT - Material Classification type. Refer CMDC_API_PB_MATERIAL_CLASSIFICATION_*/
#define CMDC_API_PROPERTY_MATERIAL_I_TYPE                                           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MATERIAL,2) /*!< @brief - INT - Type of the material. Refer CMDC_API_PB_MATERIAL_TYPE_ */
#define CMDC_API_PROPERTY_MATERIAL_SYSLOC_ID                                        CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MATERIAL,3) /*!< @brief - SYSLOC - Material Id */
#define CMDC_API_PROPERTY_MATERIAL_SYSLOC_INSTANCE_ID                               CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MATERIAL,4) /*!< @brief - SYSLOC - Material instance id */
#define CMDC_API_PROPERTY_MATERIAL_S_OTHER_IDENTIFIER                               CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MATERIAL,5) /*!< @brief - STRING - Material otherIdentifier */
/* This property is used only for canal digital for click through use case , for all other projects use CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE */
#define CMDC_API_PROPERTY_MATERIAL_S_CLASSSIFICATION_TYPE                           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MATERIAL,6) /*!< @brief - STRING - Material Classification type. */


/**  @brief - Service Delivery Resource Type and its properties */

#define CMDC_API_PROPERTY_SERVICE_DELIVERY_OBJECT                                   CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_DELIVERY,0)   /*!< @brief - OBJECT - Service Delivery Resource Type and its properties */
#define CMDC_API_PROPERTY_SERVICE_DELIVERY_S_URI                                    CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_DELIVERY,1)   /*!< @brief - STRING - ABR Delivery URI  */
#define CMDC_API_PROPERTY_SERVICE_DELIVERY_I_RESTART_TYPE                           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_DELIVERY,2)   /*!< @brief - INT - Delivery type. Refer CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_ */
#define CMDC_API_PROPERTY_SERVICE_DELIVERY_I_RESTART_WINDOW                         CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_DELIVERY,3)   /*!< @brief - INT - Restart Window duration */
#define CMDC_API_PROPERTY_SERVICE_DELIVERY_I_TYPE                                   CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_DELIVERY,4)   /*!< @brief - INT - Identifies the derived delivery type . Refer CMDC_API_PB_SERVICE_DELIVERY_TYPE from #CMDC_API_PB_SERVICE_DELIVERY_TYPE_UNDEF to #CMDC_API_PB_SERVICE_DELIVERY_TYPE_MULTICAST. */
#define CMDC_API_PROPERTY_SERVICE_DELIVERY_I_MODE                                   CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_DELIVERY,5)   /*!< @brief - INT - Defines the type of ABR/Multicast .Refer CMDC_API_PB_CONTENT_DELIVERY_TYPE_ from #CMDC_API_PB_CONTENT_INSTANCE_DELIVERY_TYPE_DVB to #CMDC_API_PB_CONTENT_INSTANCE_DELIVERY_TYPE_VOD. */
#define CMDC_API_PROPERTY_SERVICE_DELIVERY_I_ADDR_TYPE                              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_DELIVERY,6)   /*!< @brief - INT - contains the addressing type in use.Refer CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE from #CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_UNDEF to #CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_IPV6SSM. */
#define CMDC_API_PROPERTY_SERVICE_DELIVERY_S_GROUP_ADDR                             CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_DELIVERY,7)   /*!< @brief - STRING - Contains the group IP for the multicast stream*/
#define CMDC_API_PROPERTY_SERVICE_DELIVERY_S_SOURCE_ADDR                            CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_DELIVERY,8)   /*!< @brief - STRING - Contains the source specific IP for addrType ipv4ssm/ipv6ssm */
#define CMDC_API_PROPERTY_SERVICE_DELIVERY_I_PORT                                   CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_DELIVERY,9)   /*!< @brief - INT - Contains the UDP port */
#define CMDC_API_PROPERTY_SERVICE_DELIVERY_S_EXTERNAL_SERVICE_ID                    CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_DELIVERY,10)  /*!< @brief - STRING - Externally assigned identifier for this service */

/*Deprecated Use CMDC_API_PROPERTY_SERVICE_DELIVERY_ instead*/
/**  @brief - ABR NDS Delivery Resource Type and its properties */
#define CMDC_API_PROPERTY_ABR_NDS_DELIVERY_OBJECT                                   (CMDC_API_PROPERTY_SERVICE_DELIVERY_OBJECT)             /*!< @brief - OBJECT - ABR NDS Delivery Resource Type and its properties */
#define CMDC_API_PROPERTY_ABR_NDS_DELIVERY_S_URI                                    (CMDC_API_PROPERTY_SERVICE_DELIVERY_S_URI)              /*!< @brief - STRING - ABR Delivery URI */
#define CMDC_API_PROPERTY_ABR_NDS_DELIVERY_I_RESTART_TYPE                           (CMDC_API_PROPERTY_SERVICE_DELIVERY_I_RESTART_TYPE)     /*!< @brief - INT - Delivery type. Refer CMDC_API_PB_SERVICE_ABR_NDS_DELIVERY_RESTART_TYPE_ */
#define CMDC_API_PROPERTY_ABR_NDS_DELIVERY_I_RESTART_WINDOW                         (CMDC_API_PROPERTY_SERVICE_DELIVERY_I_RESTART_WINDOW)   /*!< @brief - INT - Restart Window duration */


/*@End Deprecated*/


/**  @brief - Content Instance Delivery Resource Type and its properties */

#define CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_OBJECT                          CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_INSTANCE_DELIVERY,0)   /*!< @brief - OBJECT  - Content Instance Delivery Resource Type and its properties */
#define CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_SYSLOC_INSTANCE_ID              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_INSTANCE_DELIVERY,1)   /*!< @brief - SYSLOC  - Content Instance ID */
#define CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_URI                           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_INSTANCE_DELIVERY,2)   /*!< @brief - STRING  - Content Delivery URI */
#define CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE                 CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_INSTANCE_DELIVERY,3)   /*!< @brief - INT     - Content Delivery type. Refer CMDC_API_PB_CONTENT_DELIVERY_TYPE_ */
#define CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_PHYSICAL_CONTENT_ID           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_INSTANCE_DELIVERY,4)   /*!< @brief - STRING  - Id for the content file associated with the offer */
#define CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_KEY_FILE_URL                  CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_INSTANCE_DELIVERY,5)   /*!< @brief - STRING  - URI for the keyfile associated with content/licence */
#define CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I64_FILE_SIZE                   CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_INSTANCE_DELIVERY,6)   /*!< @brief - INT64   - For file based delivery, this is the size of the file in bytes Typically returned for PDL */
#define CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_DRM_TOKEN                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_INSTANCE_DELIVERY,7)   /*!< @brief - STRING  - Base64 encoded, DRM token, returned if DRM requires token to provided to access content. Only returned if offerid provided in the request */
#define CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_B_DRM_FREE                      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_INSTANCE_DELIVERY,8)   /*!< @brief - BOOLEAN - Set to true if the content is not DRM protected */

/**  @brief - Service Genre Resource Type and its properties */

#define CMDC_API_PROPERTY_SERVICE_GENRE_OBJECT                                      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_GENRE,0)   /*!< @brief - OBJECT - Genre Resource Type and its properties */
#define CMDC_API_PROPERTY_SERVICE_GENRE_I_ID                                        CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_GENRE,1)   /*!< @brief - INT - 1 Byte genre ID. First Nibble represents Genre. Second Nibble represents Sub-Genre. Eg., 0xF2 means 0xF is Genre 0x2 is Sub-Genre. */
#define CMDC_API_PROPERTY_SERVICE_GENRE_S_TYPE                                      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_GENRE,2)   /*!< @brief - STRING- Type of the Genre */

/**  @brief - Service Resource Type and its properties */

#define CMDC_API_PROPERTY_SERVICE_OBJECT                                            CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,0)    /*!< @brief - OBJECT - Service Resource Type and its properties */
#define CMDC_API_PROPERTY_SERVICE_S_ID                                              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,1)    /*!< @brief - STRING - Service ID */
#define CMDC_API_PROPERTY_SERVICE_S_NAME                                            CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,2)    /*!< @brief - STRING - Service name */
#define CMDC_API_PROPERTY_SERVICE_S_DESCRIPTION                                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,3)    /*!< @brief - STRING - Description about the service */
#define CMDC_API_PROPERTY_SERVICE_S_PROVIDER                                        CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,4)    /*!< @brief - STRING - Service Provider name */
#define CMDC_API_PROPERTY_SERVICE_I_LOGICAL_CHANNEL_NUM                             CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,5)    /*!< @brief - INT - Logical channel number of the service */
#define CMDC_API_PROPERTY_SERVICE_SYSLOC_CHANNEL                                    CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,6)    /*!< @brief - SYSLOC - Channel URI */
#define CMDC_API_PROPERTY_SERVICE_B_RUNNING_STATUS                                  CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,7)    /*!< @brief - BOOL - Is service on broadcast? */
#define CMDC_API_PROPERTY_SERVICE_B_DRM_PROTECTED                                   CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,8)    /*!< @brief - BOOL - Is service DRM protected? */
#define CMDC_API_PROPERTY_SERVICE_B_SCHEDULE_AVAILABLE                              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,9)    /*!< @brief - BOOL - Is Schedule available? */
#define CMDC_API_PROPERTY_SERVICE_B_NOW_NEXT_AVAILABLE                              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,10)   /*!< @brief - BOOL - Is now & next available? */
#define CMDC_API_PROPERTY_SERVICE_B_HIDDEN                                          CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,11)   /*!< @brief - BOOL - Is this hidden service? */
#define CMDC_API_PROPERTY_SERVICE_I_RECORD_CONTROL                                  CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,12)   /*!< @brief - INT - Info about how the events on this service are controlled for record. Refer CMDC_API_PB_SERVICE_RECORD_CONTROL_ */
#define CMDC_API_PROPERTY_SERVICE_I_REPLAY_CONTROL                                  CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,13)   /*!< @brief - INT - Info about how the events on this service are controlled for playback. Refer CMDC_API_PB_SERVICE_REPLAY_CONTROL_ */
#define CMDC_API_PROPERTY_SERVICE_S_TYPE                                            CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,14)   /*!< @brief - STRING - Service type */
#define CMDC_API_PROPERTY_SERVICE_OBJECT_MEDIA                                      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,15)   /*!< @brief - OBJECT - List of Media associated to the service. Refer #CMDC_API_PROPERTY_MEDIA_OBJECT */
#define CMDC_API_PROPERTY_SERVICE_OBJECT_GENRE                                      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,16)   /*!< @brief - OBJECT - List of Genre for this service. Refer #CMDC_API_PROPERTY_SERVICE_GENRE_OBJECT */
#define CMDC_API_PROPERTY_SERVICE_OBJECT_SERVICE_DELIVERY                           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,17)   /*!< @brief - OBJECT - List of Service Delivery for this service. Refer #CMDC_API_PROPERTY_SERVICE_DELIVERY_OBJECT */
/*Deprecated Use CMDC_API_PROPERTY_SERVICE_OBJECT_SERVICE_DELIVERY instead */
#define CMDC_API_PROPERTY_SERVICE_OBJECT_ABR_NDS_DELIVERY                           (CMDC_API_PROPERTY_SERVICE_OBJECT_SERVICE_DELIVERY) /*!< @brief - OBJECT - Deprecated Use CMDC_API_PROPERTY_SERVICE_OBJECT_SERVICE_DELIVERY */
#define CMDC_API_PROPERTY_SERVICE_S_LOCATOR                                         CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,18)   /*!< @brief - STRING - Opaque string used to indicate position of this service in a response to a query supporting paging */
#define CMDC_API_PROPERTY_SERVICE_OBJECT_CONTENT                                    CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,19)   /*!< @brief - OBJECT - List of events(content) scheduled against the service. Refer #CMDC_API_PROPERTY_CONTENT_OBJECT */
#define CMDC_API_PROPERTY_SERVICE_SYSLNG_COUNTRY_OF_ORIGIN                          CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,20)   /*!< @brief - STRING - 3 byte country code */
#define CMDC_API_PROPERTY_SERVICE_OBJECT_OPERATOR_SPECIFIC_DATA                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,21)   /*!< @brief - OBJECT - List of Operator specific data. Refer CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_OBJECT */
#define CMDC_API_PROPERTY_SERVICE_OBJECT_NDS_DRM_ATTRIBUTES                         CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,22)   /*!< @brief - OBJECT - Refer #CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_OBJECT */
#define CMDC_API_PROPERTY_SERVICE_OBJECT_EXTENDED_PARENTAL_RATING                   CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,23)   /*!< @brief - OBJECT - Service parental rating.Refer #CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_OBJECT */
#define CMDC_API_PROPERTY_SERVICE_I_OFFER_IDS                                       CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,24)   /*!< @brief - INT - Array of OTT Service Offer Ids */
#define CMDC_API_PROPERTY_SERVICE_B_CATCHUP_AVAILABLE                               CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,25)   /*!< @brief - BOOL - Is catch up available */
#define CMDC_API_PROPERTY_SERVICE_B_VOD_STORE_AVAILABLE                             CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,26)   /*!< @brief - BOOL - Is VOD Store available */
#define CMDC_API_PROPERTY_SERVICE_B_RELATED_RECOMMENDATIONS_AVAILABLE               CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,27)   /*!< @brief - BOOL - Is related recommendation available*/
#define CMDC_API_PROPERTY_SERVICE_B_RESTART_AVAILABLE                               CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,28)   /*!< @brief - BOOL - The service supports restart TV*/
#define CMDC_API_PROPERTY_SERVICE_B_CDVR_AVAILABLE                                  CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,29)   /*!< @brief - BOOL - The service supports cDVR*/
#define CMDC_API_PROPERTY_SERVICE_B_ADULT                                           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,30)   /*!< @brief - BOOL - Adult flag for the service*/
#define CMDC_API_PROPERTY_SERVICE_S_STREAMING_POLICY                                CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,31)   /*!< @brief - STRING - The streaming policy associated with this service */
#define CMDC_API_PROPERTY_SERVICE_OBJECT_RELATED_MATERIAL                           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,32)   /*!< @brief - OBJECT - List of material related to the service.Refer #CMDC_API_PROPERTY_MATERIAL_OBJECT */
#define CMDC_API_PROPERTY_SERVICE_S_SERVICE_EQUIVALENCE_KEY                         CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,33)   /*!< @brief - STRING - Identifier of the equivalent services set. It is unique and constant over time (not subject to changes). */
#define CMDC_API_PROPERTY_SERVICE_B_IS_PLAYABLE                                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,34)   /*!< @brief - BOOL - Indicates if the content is playable (consumable) in the context of the clients catalogue*/
#define CMDC_API_PROPERTY_SERVICE_B_IS_TIMESHIFT_AVAILABLE                                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE,35)   /*!< @brief - BOOL - Indicates if the service supports timeshift option*/

/**  @brief - Content Resource Type and its properties */

#define CMDC_API_PROPERTY_CONTENT_OBJECT                                            CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,0)    /*!< @brief - OBJECT - Content Resource Type and its properties */
#define CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER                                 CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,1)    /*!< @brief - SYSLOC - Content identifier.*/
#define CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME                            CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,2)    /*!< @brief - SYSTIME - Content Expiry time */
#define CMDC_API_PROPERTY_CONTENT_I_TYPE                                            CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,3)    /*!< @brief - INTEGER - Content type. Refer CMDC_API_CONTENT_TYPE_ */
#define CMDC_API_PROPERTY_CONTENT_B_ADULT                                           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,4)    /*!< @brief - BOOLEAN - Is Adult Content. Refer #CMDC_API_Boolean_Type_t */
#define CMDC_API_PROPERTY_CONTENT_I_SOURCE                                          CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,5)    /*!< @brief - INTEGER - Content source. Refer Different Content source types  from #CMDC_API_PB_CONTENT_SOURCE_UNDEF to CMDC_API_PB_CONTENT_SOURCE_LAST.*/
#define CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER                        CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,6)    /*!< @brief - SYSLOC - Content instance identifier.*/
#define CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING                   CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,7)    /*!< @brief - INTEGER - Parental rating of the content */
#define CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA                                      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,8)    /*!< @brief - OBJECT - Medialist in the Content. Refer #CMDC_API_PROPERTY_MEDIA_OBJECT */
#define CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID                                    CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,9)    /*!< @brief - STRING - DVB Event ID triplet of the content */
#define CMDC_API_PROPERTY_CONTENT_I_USAGE_TYPE                                      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,10)   /*!< @brief - INT - Content usage classification/type. Refer CMDC_API_PB_CONTENT_USAGE_TYPE_ */
#define CMDC_API_PROPERTY_CONTENT_S_URI                                             CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,11)   /*!< @brief - STRING - Content URI */
#define CMDC_API_PROPERTY_CONTENT_S_TITLE                                           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,12)   /*!< @brief - STRING - Content Title */
#define CMDC_API_PROPERTY_CONTENT_I_SCORE                                           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,13)   /*!< @brief - INTEGER - Content score */
#define CMDC_API_PROPERTY_CONTENT_S_GENRE                                           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,14)   /*!< @brief - STRING - genre/subgenre associated to the content. */
#define CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES                                    CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,15)   /*!< @brief - STRING - User nibble of the content. Shall be used for broadcast contents. 2 Characters String in the format of Hexadecimal. */
#define CMDC_API_PROPERTY_CONTENT_S_LOCATOR                                         CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,16)   /*!< @brief - STRING - Locator for the result/response. Can be used for the next request */
#define CMDC_API_PROPERTY_CONTENT_I_SERIES_ID                                       CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,17)   /*!< @brief - INT - Series ID */
#define CMDC_API_PROPERTY_CONTENT_SYSTIME_SERIES_ID_EXPIRY_TIME                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,18)   /*!< @brief - SYSTIME - Series ID Expiry time */
#define CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL                                    CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,19)   /*!< @brief - SYSLOC- Channel */
#define CMDC_API_PROPERTY_CONTENT_I_DURATION                                        CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,20)   /*!< @brief - INT - Duration */
#define CMDC_API_PROPERTY_CONTENT_B_MIX_SOURCE                                      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,21)   /*!< @brief - BOOL - Is mixed source type? */
#define CMDC_API_PROPERTY_CONTENT_I_GROUP_TYPE                                      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,22)   /*!< @brief - INT - Group type - Refer CMDC_API_PB_CONTENT_GROUP_TYPE_ */
#define CMDC_API_PROPERTY_CONTENT_S_EPISODE_TITLE                                   CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,23)   /*!< @brief - STRING - Series Episode title */
#define CMDC_API_PROPERTY_CONTENT_I_SEASON_NUMBER                                   CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,24)   /*!< @brief - INT - Season number of the Series */
#define CMDC_API_PROPERTY_CONTENT_B_MIX_CONTENT_ID                                  CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,25)   /*!< @brief - BOOL - Mixed content ID type */
#define CMDC_API_PROPERTY_CONTENT_I_EPISODE_NUMBER                                  CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,26)   /*!< @brief - INT - Episode number of the season */
#define CMDC_API_PROPERTY_CONTENT_S_CHANNEL_LOGO_URL                                CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,27)   /*!< @brief - STRING - Channel Logo URL for the content */
#define CMDC_API_PROPERTY_CONTENT_I_NO_OF_MEMBERS                                   CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,28)   /*!< @brief - INT - Number of members for this group */
#define CMDC_API_PROPERTY_CONTENT_S_COLLAPSING_LOCATOR                              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,29)   /*!< @brief - STRING - Collapsing locator for the event */
#define CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME                        CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,30)   /*!< @brief - SYSTIME - Broadcast date & time of the content */
#define CMDC_API_PROPERTY_CONTENT_S_BROADCAST_LOGO_URL                              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,31)   /*!< @brief - STRING - Broadcaster Logo URL */
#define CMDC_API_PROPERTY_CONTENT_SYSLOC_PARENT_GROUP_ID                            CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,32)   /*!< @brief - SYSLOC - Parent Group ID of this content */
#define CMDC_API_PROPERTY_CONTENT_OBJECT_NDS_DRM_ATTRIBUTES                         CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,33)   /*!< @brief - OBJECT - Refer #CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_OBJECT */
#define CMDC_API_PROPERTY_CONTENT_B_HDCP                                            CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,34)   /*!< @brief - BOOL - HDCP Enabled bool */
#define CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS                                        CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,35)   /*!< @brief - STRING - Regular Synops for the content */
#define CMDC_API_PROPERTY_CONTENT_S_SHORT_SYNOPSIS                                  CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,36)   /*!< @brief - STRING - Short synopsis of the content */
#define CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS                                   CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,37)   /*!< @brief - STRING - Long synopsis of the content */
#define CMDC_API_PROPERTY_CONTENT_S_MARKETING_MSG                                   CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,38)   /*!< @brief - STRING - Marketing message for the content */
#define CMDC_API_PROPERTY_CONTENT_I_STAR_RATING                                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,39)   /*!< @brief - INT - Star rating for the content */
#define CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE                                      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,40)   /*!< @brief - INT - Audio type of the content. Refer CMDC_API_PB_AUDIO_TYPE_ */
#define CMDC_API_PROPERTY_CONTENT_B_MACRO_VISION                                    CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,41)   /*!< @brief - BOOL - Macro vision enabled for this content */
#define CMDC_API_PROPERTY_CONTENT_I_ASPECT_RATIO                                    CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,42)   /*!< @brief - INT - Aspect ratio of the content. Refer CMDC_API_PB_ASPECT_RATIO_ */
#define CMDC_API_PROPERTY_CONTENT_S_BROADCASTER                                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,43)   /*!< @brief - STRING - Broadcaster title */
#define CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT                                    CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,44)   /*!< @brief - INT - Video format of the content. Refer CMDC_API_PB_CONTENT_VIDEO_FORMAT_ */
#define CMDC_API_PROPERTY_CONTENT_SYSTIME_END_AVAILABILITY                          CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,45)   /*!< @brief - TIME - End availability of the content */
#define CMDC_API_PROPERTY_CONTENT_I_COPY_PROTECTION                                 CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,46)   /*!< @brief - INT - Copy protection flags. Refer CMDC_API_COPY_PROTECTION_ */
#define CMDC_API_PROPERTY_CONTENT_I_PRODUCTION_YEAR                                 CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,47)   /*!< @brief - INT - Production / Release year of this content */
#define CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS                                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,48)   /*!< @brief - STRING - List of Audio languages */
#define CMDC_API_PROPERTY_CONTENT_B_AUDIO_DESCRIPTION                               CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,49)   /*!< @brief - BOOLEAN - Is Audio Description available?. Refer #CMDC_API_Boolean_Type_t */
#define CMDC_API_PROPERTY_CONTENT_S_SUBTITLE_LANGS                                  CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,50)   /*!< @brief - STRING - List of subtitle Languages */
#define CMDC_API_PROPERTY_CONTENT_S_PRODUCTION_LOCATION                             CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,51)   /*!< @brief - STRING - Production Location/place of the content */
#define CMDC_API_PROPERTY_CONTENT_OBJECT_CREDIT                                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,52)   /*!< @brief - OBJECT - List of Credit in the Content. Refer #CMDC_API_PROPERTY_CREDIT_OBJECT */
#define CMDC_API_PROPERTY_CONTENT_S_KEYWORDS                                        CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,53)   /*!< @brief - STRING - List of keywords associated to this content */
#define CMDC_API_PROPERTY_CONTENT_S_AWARDS_INFO                                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,54)   /*!< @brief - STRING - Awards information related to this content */
#define CMDC_API_PROPERTY_CONTENT_S_CRITICS_REVIEW                                  CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,55)   /*!< @brief - STRING - Critics review about this content */
#define CMDC_API_PROPERTY_CONTENT_B_CATCH_UP                                        CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,56)   /*!< @brief - BOOL - Is catch-up enabled for this content? */
#define CMDC_API_PROPERTY_CONTENT_OBJECT_MATERIAL                                   CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,57)   /*!< @brief - OBJECT - Material associated to this Content. Refer #CMDC_API_PROPERTY_MATERIAL_OBJECT */
#define CMDC_API_PROPERTY_CONTENT_I_ORDER_NUM                                       CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,58)   /*!< @brief - INT - Order Num / Rank associated with the content. Only applicable when requested sort is SEQ. */
#define CMDC_API_PROPERTY_CONTENT_B_HOH_SUBTITLE                                    CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,59)   /*!< @brief - BOOL - Is subtitle Hard of Hearing supported? .*/
#define CMDC_API_PROPERTY_CONTENT_S_SORT_TITLE                                      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,60)   /*!< @brief - STRING - Content title used for sorting.*/
#define CMDC_API_PROPERTY_CONTENT_S_PROVIDER                                        CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,61)   /*!< @brief - STRING - Provider of the content.*/
#define CMDC_API_PROPERTY_CONTENT_S_PROVIDER_GROUP_ID                               CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,62)   /*!< @brief - STRING - Array of Ids of provider groups the content is associated with. */
#define CMDC_API_PROPERTY_CONTENT_SYSTIME_EXHIBITION_DATETIME                       CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,63)   /*!< @brief - SYSTIME - This is the date and time the content was first aired on the platform. */
#define CMDC_API_PROPERTY_CONTENT_S_SERIES_DISPLAY_STRING                           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,64)   /*!< @brief - STRING - This is information about the series which can be displayed by the client. */
#define CMDC_API_PROPERTY_CONTENT_S_EPISODE_DISPLAY_STRING                          CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,65)   /*!< @brief - STRING - This is information about the episode which can be displayed by the client. */
#define CMDC_API_PROPERTY_CONTENT_I_DELIVERY_TYPE                                   CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,66)   /*!< @brief - INT - This is information about delivery types available for this content. Refer CMDC_API_PB_CONTENT_DELIVERY_TYPE_ */
#define CMDC_API_PROPERTY_CONTENT_S_SHOW_DISPLAY_STRING                             CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,67)   /*!< @brief - STRING - This is information about series which can be displayed by the client. */
#define CMDC_API_PROPERTY_CONTENT_B_LIVE                                            CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,68)   /*!< @brief - BOOL - Only included for ltv source to identify the content as being a live event */
#define CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_DESCRIPTION                       CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,69)   /*!< @brief - OBJECT - Key value pairs Refer #CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_OBJECT */
#define CMDC_API_PROPERTY_CONTENT_S_CLASSIFICATION_KEY                              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,70)   /*!< @brief - STRING - List of classification key for this content */
#define CMDC_API_PROPERTY_CONTENT_I_PUSH_ID                                         CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,71)   /*!< @brief - INT - Push ID */
#define CMDC_API_PROPERTY_CONTENT_SYSTIME_PUSH_ID_EXPIRY_TIME                       CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,72)   /*!< @brief - SYSTIME - Push ID Expiry time */
#define CMDC_API_PROPERTY_CONTENT_SYSLOC_RECORDING_ID                               CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,73)   /*!< @brief - SYSLOC - Recoding ID returned PPS server */
#define CMDC_API_PROPERTY_CONTENT_S_SIMPLE_ACCESS_URL                               CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,74)   /*!< @brief - STRING - Access URL for this application content when no complex delivery information is required to be managed */
#define CMDC_API_PROPERTY_CONTENT_OBJECT_OPERATOR_SPECIFIC_DATA                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,75)   /*!< @brief - OBJECT - List of Operator specific data. Refer CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_OBJECT */
#define CMDC_API_PROPERTY_CONTENT_SYSTIME_DATE_TIME_ADDED                           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,76)   /*!< @brief - SYSTIME - date and time asset added to system */
#define CMDC_API_PROPERTY_CONTENT_I_OFFER_IDS                                       CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,77)   /*!< @brief - INT - List of content offfer ids*/
#define CMDC_API_PROPERTY_CONTENT_B_FIRST_RUN                                       CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,78)   /*!< @brief - BOOL - Flag indicating whether this content is being shown for the first time.*/
#define CMDC_API_PROPERTY_CONTENT_OBJECT_STAR_RATINGS                               CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,79)   /*!< @brief - OBJECT - Key value pairs where the key is the tag identifying the star rating source and the value is the star rating refer CMDC_API_PROPERTY_STAR_RATINGS_OBJECT*/
#define CMDC_API_PROPERTY_CONTENT_B_RESTART_AVAILABLE                               CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,80)   /*!< @brief - BOOL - The event supports restart TV */
#define CMDC_API_PROPERTY_CONTENT_B_CATCH_UP_AVAILABLE                              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,81)   /*!< @brief - BOOL - The event is available as catchup */
#define CMDC_API_PROPERTY_CONTENT_B_CDVR_AVAILABLE                                  CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,82)   /*!< @brief - BOOL - The event supports cDVR */
#define CMDC_API_PROPERTY_CONTENT_I_EMI                                             CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,83)   /*!< @brief - INTEGER - Encryption Mode Indicator type. Refer CMDC_API_EMI_TYPE_ */
#define CMDC_API_PROPERTY_CONTENT_B_ICT                                             CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,84)   /*!< @brief - BOOL - Image constraint token. */
#define CMDC_API_PROPERTY_CONTENT_S_SERVICE_ID                                      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,85)   /*!< @brief - STRING - Unique identifier of the service resource associated with this content resource.*/
#define CMDC_API_PROPERTY_CONTENT_OBJECT_CA_PARAMETER                               CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,86)   /*!< @brief - OBJECT - Key value pairs where the key is the tag identifying the type of description and the value is the description. refer CMDC_API_PROPERTY_CA_PARAMETER_OBJECT*/
#define CMDC_API_PROPERTY_CONTENT_B_HAS_CHAPTERS                                    CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,87)   /*!< @brief - BOOL - Flag that indicates if this content has associated chapter metadata*/
#define CMDC_API_PROPERTY_CONTENT_OBJECT_PARENT_GROUPS                              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,88)   /*!< @brief - OBJECT - A list of the parent and grandparent groups to which the content is linked. refer CMDC_API_PROPERTY_GROUP_REFERENCE_OBJECT*/
#define CMDC_API_PROPERTY_CONTENT_S_STREAMING_POLICY                                CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,89)   /*!< @brief - STRING - The streaming policy associated with this content.*/
#define CMDC_API_PROPERTY_CONTENT_I_CMDC_PROGRAM_ID                                 CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT,90)   /*!< @brief - INT - ProgramId */


/**  @brief - Credit Resource Type and its properties */

#define CMDC_API_PROPERTY_CREDIT_OBJECT                                             CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CREDIT,0)    /*!< @brief - OBJECT - Credit Resource Type and its properties */
#define CMDC_API_PROPERTY_CREDIT_I_CLASSIFICATION                                   CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CREDIT,1)    /*!< @brief - INT - Credit Classification type. Refer CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_ */
#define CMDC_API_PROPERTY_CREDIT_S_PERSON_TITLE                                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CREDIT,2)    /*!< @brief - STRING - Person's title */
#define CMDC_API_PROPERTY_CREDIT_S_PERSON_GIVEN_NAME                                CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CREDIT,3)    /*!< @brief - STRING - Person's Given name */
#define CMDC_API_PROPERTY_CREDIT_S_PERSON_FAMILY_NAME                               CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CREDIT,4)    /*!< @brief - STRING - Person's family name */
#define CMDC_API_PROPERTY_CREDIT_S_ORGANISATION                                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CREDIT,5)    /*!< @brief - STRING - Organization's name */
#define CMDC_API_PROPERTY_CREDIT_OBJECT_MEDIA                                       CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CREDIT,6)    /*!< @brief - OBJECT - List of Media associated to this credit. Refer #CMDC_API_PROPERTY_MEDIA_OBJECT */
#define CMDC_API_PROPERTY_CREDIT_OBJECT_RELATED_MATERIAL                            CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CREDIT,7)    /*!< @brief - OBJECT - Material associated to this credit. Refer #CMDC_API_PROPERTY_MATERIAL_OBJECT  */
#define CMDC_API_PROPERTY_CREDIT_S_CONTRIBUTOR_ID                                   CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CREDIT,8)    /*!< @brief - STRING - Contributor identifier*/

/**  @brief - Offer Resource Type and its properties */

#define CMDC_API_PROPERTY_OFFER_OBJECT                                              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER,0)    /*!< @brief - OBJECT - Offer Resource Type and its properties */
#define CMDC_API_PROPERTY_OFFER_I_ID                                                CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER,1)    /*!< @brief - INT - Offer Identifier */
#define CMDC_API_PROPERTY_OFFER_OBJECT_NDS_DRM_ATTRIBUTES                           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER,2)    /*!< @brief - OBJECT - NDS DRM Attributes for this offer. Refer #CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_OBJECT */
#define CMDC_API_PROPERTY_OFFER_SYSTIME_START_DATETIME                              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER,3)    /*!< @brief - TIME - Offer Start date & time */
#define CMDC_API_PROPERTY_OFFER_SYSTIME_EXPIRY_DATETIME                             CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER,4)    /*!< @brief - TIME - Offer Expiry date & time */
#define CMDC_API_PROPERTY_OFFER_I_PLANNER_RETENTION_DAYS                            CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER,5)    /*!< @brief - INT - Number of days - the Planner should retain this offer */
#define CMDC_API_PROPERTY_OFFER_S_DESCRIPTION                                       CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER,6)    /*!< @brief - STRING - Description about the Offer */
#define CMDC_API_PROPERTY_OFFER_S_OFFER_PAYLOAD                                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER,7)    /*!< @brief - STRING - Base64 encoded - offer payload */
#define CMDC_API_PROPERTY_OFFER_I_OFFER_PAYLOAD_SIZE                                CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER,8)    /*!< @brief - INT - offer payload size*/
#define CMDC_API_PROPERTY_OFFER_S_LOCATOR                                           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER,9)    /*!< @brief - STRING - Opaque string used to indicate position of this offer in a response of a query supporting paging.*/
#define CMDC_API_PROPERTY_OFFER_S_NAME                                              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER,10)   /*!< @brief - STRING - Name of offer.*/
#define CMDC_API_PROPERTY_OFFER_OBJECT_MEDIA                                        CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER,11)   /*!< @brief - OBJECT - Refer #CMDC_API_PROPERTY_MEDIA_OBJECT.*/
#define CMDC_API_PROPERTY_OFFER_I_PRIORITY                                          CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER,12)   /*!< @brief - STRING - relative priority of this offer with respect to others for sorting .*/
#define CMDC_API_PROPERTY_OFFER_OBJECT_PURCHASE_OPTIONS                             CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER,13)   /*!< @brief - OBJECT - PurchaseOption Hep object have been introduced within CMDC-C offer, Refer #CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_OBJECT*/
#define CMDC_API_PROPERTY_OFFER_SYSTIME_LASTBUY_DATETIME                           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER,14)   /*!< @brief - INT    - */

/* 4K IPMC: Below ones are added to support retriving of offer payload/fecm for linear events: IP_CMDC_LINEAR_OFFERS */
#define CMDC_API_PROPERTY_LINEAR_OFFER_OBJECT                                       CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_LINEAR_OFFER,0)    /*!< @brief - OBJECT - Offer Resource Type and its properties */
#define CMDC_API_PROPERTY_LINEAR_OFFER_I_ID                                         CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_LINEAR_OFFER,1)    /*!< @brief - INT - Offer Identifier */
#define CMDC_API_PROPERTY_LINEAR_OFFER_OBJECT_NDS_DRM_ATTRIBUTES                    CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_LINEAR_OFFER,2)    /*!< @brief - OBJECT - NDS DRM Attributes for this offer. Refer #CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_OBJECT */
#define CMDC_API_PROPERTY_LINEAR_OFFER_SYSTIME_START_DATETIME                       CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_LINEAR_OFFER,3)    /*!< @brief - TIME - Offer Start date & time */
#define CMDC_API_PROPERTY_LINEAR_OFFER_SYSTIME_EXPIRY_DATETIME                      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_LINEAR_OFFER,4)    /*!< @brief - TIME - Offer Expiry date & time */
#define CMDC_API_PROPERTY_LINEAR_OFFER_I_PLANNER_RETENTION_DAYS                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_LINEAR_OFFER,5)    /*!< @brief - INT - Number of days - the Planner should retain this offer */
#define CMDC_API_PROPERTY_LINEAR_OFFER_S_DESCRIPTION                                CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_LINEAR_OFFER,6)    /*!< @brief - STRING - Description about the Offer */
#define CMDC_API_PROPERTY_LINEAR_OFFER_S_OFFER_PAYLOAD                              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_LINEAR_OFFER,7)    /*!< @brief - STRING - Base64 encoded - offer payload */
#define CMDC_API_PROPERTY_LINEAR_OFFER_I_OFFER_PAYLOAD_SIZE                         CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_LINEAR_OFFER,8)    /*!< @brief - INT - offer payload size*/
#define CMDC_API_PROPERTY_LINEAR_OFFER_S_LOCATOR                                    CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_LINEAR_OFFER,9)    /*!< @brief - STRING - Opaque string used to indicate position of this offer in a response of a query supporting paging.*/
#define CMDC_API_PROPERTY_LINEAR_OFFER_S_NAME                                       CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_LINEAR_OFFER,10)   /*!< @brief - STRING - Name of offer.*/
#define CMDC_API_PROPERTY_LINEAR_OFFER_OBJECT_MEDIA                                 CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_LINEAR_OFFER,11)   /*!< @brief - OBJECT - Refer #CMDC_API_PROPERTY_MEDIA_OBJECT.*/
#define CMDC_API_PROPERTY_LINEAR_OFFER_I_PRIORITY                                   CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_LINEAR_OFFER,12)   /*!< @brief - STRING - relative priority of this offer with respect to others for sorting .*/
#define CMDC_API_PROPERTY_LINEAR_OFFER_OBJECT_PURCHASE_OPTIONS                      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_LINEAR_OFFER,13)   /*!< @brief - OBJECT - PurchaseOption Hep object have been introduced within CMDC-C offer, Refer #CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_OBJECT*/
#define CMDC_API_PROPERTY_LINEAR_OFFER_SYSTIME_LASTBUY_DATETIME                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_LINEAR_OFFER,14)   /*!< @brief - INT    - */
/* 4K IPMC: Above ones are added to support retriving of offer payload/fecm for linear events: IP_CMDC_LINEAR_OFFERS */


/**  @brief - Time Offset Resource Type and its properties */

#define CMDC_API_PROPERTY_TIME_OFFSET_OBJECT                                        CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_TIME_OFFSET,0)    /*!< @brief - OBJECT - Time Offset Resource Type and its properties */
#define CMDC_API_PROPERTY_TIME_OFFSET_S_COUNTRY                                     CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_TIME_OFFSET,1)    /*!< @brief - STRING - 3 byte country code */
#define CMDC_API_PROPERTY_TIME_OFFSET_I_COUNTRY_REGION                              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_TIME_OFFSET,2)    /*!< @brief - INT - Region ID */
#define CMDC_API_PROPERTY_TIME_OFFSET_I_LOCAL_TIME_OFFSET                           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_TIME_OFFSET,3)    /*!< @brief - INT - Local time offset */
#define CMDC_API_PROPERTY_TIME_OFFSET_SYSTIME_TIME_OF_CHANGE                        CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_TIME_OFFSET,4)    /*!< @brief - TIME - Time of change incase of DST - Daylight savings time */

/**  @brief - Content Media Resource Type and its properties */

#define CMDC_API_PROPERTY_CONTENT_MEDIA_OBJECT                                      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_MEDIA,0)   /*!< @brief - OBJECT - Media Resource Type and its properties */
#define CMDC_API_PROPERTY_CONTENT_MEDIA_SYSLOC_CONTENT_ID                           CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_MEDIA,1)   /*!< @brief - SYSLOC - Content Identifier */
#define CMDC_API_PROPERTY_CONTENT_MEDIA_SYSLOC_CONTENT_INSTANCE_ID                  CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_MEDIA,2)   /*!< @brief - STRING - Content Instance Identifier */
#define CMDC_API_PROPERTY_CONTENT_MEDIA_SYSTIME_LAST_REF_TIME                       CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_MEDIA,3)   /*!< @brief - SYSTIME - Last referred time of the content */
#define CMDC_API_PROPERTY_CONTENT_MEDIA_OBJECT_MEDIA                                CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_MEDIA,4)   /*!< @brief - OBJECT - Media list associated to the content. Refer #CMDC_API_PROPERTY_MEDIA_OBJECT */

/**  @brief - Suggestion Resource Type and its properties */

#define CMDC_API_PROPERTY_SUGGESTION_OBJECT                            (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SUGGESTION,0))         /*!< @brief - OBJECT - Suggestion Resource Type and its properties */
#define CMDC_API_PROPERTY_SUGGESTION_S_NEXT_POSSIBLE_LETTERS           (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SUGGESTION,1))         /*!< @brief - STRING - List of next possible letters */
#define CMDC_API_PROPERTY_SUGGESTION_OBJECT_KEYWORD                    (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SUGGESTION,2))         /*!< @brief - OBJECT - List of Keywords. Refer #CMDC_API_PROPERTY_KEYWORD_OBJECT */


/**  @brief - Keyword Resource Type and its properties */

#define CMDC_API_PROPERTY_KEYWORD_OBJECT                            (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_KEYWORD,0))          /*!< @brief - OBJECT - Keyword Resource Type and its properties */
#define CMDC_API_PROPERTY_KEYWORD_S_KEY                             (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_KEYWORD,1))          /*!< @brief - STRING - Key for the content */
#define CMDC_API_PROPERTY_KEYWORD_I_VALUE                           (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_KEYWORD,2))          /*!< @brief - INT - Number of contents associated to this Key */


/**  @brief - Extended Parental Rating Type and its properties */
#define CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_OBJECT           (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_EXTENDED_PARENTAL_RATING, 0))        /*!< @brief - OBJECT - Facet Resource Type and its properties */
#define CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME         (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_EXTENDED_PARENTAL_RATING, 1))        /*!< @brief - INT - The parental rating scheme the rating and advisories are administered by. Refer CMDC_API_EXTENDED_PARENTAL_RATING_SCHEME_ */
#define CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_RATING         (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_EXTENDED_PARENTAL_RATING, 2))        /*!< @brief - INT - The parental rating */
#define CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_ADVISORIES     (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_EXTENDED_PARENTAL_RATING, 3))        /*!< @brief - INT - A bit mask specifying the advisories which have been set. */

/**  @brief - Content NDS DRM Attributes Resource Type and its properties */

#define CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_OBJECT                                 CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_NDS_DRM_ATTRIBUTES,0)   /*!< @brief - OBJECT - CONTENT NDS DRM Flags Resource Type and its properties */
#define CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_IPPV                                 CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_NDS_DRM_ATTRIBUTES,1)   /*!< @brief - BOOL - Does content has IPPV offer? */
#define CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_OPPV                                 CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_NDS_DRM_ATTRIBUTES,2)   /*!< @brief - BOOL - Does content has OPPV offer? */
#define CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION                         CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_NDS_DRM_ATTRIBUTES,3)   /*!< @brief - BOOL - Does content has Subscriptional offer? */
#define CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_ISU                                  CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_NDS_DRM_ATTRIBUTES,4)   /*!< @brief - BOOL - Identifies whether ISU subscription is available or not */
#define CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_DRM_FREE                             CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_NDS_DRM_ATTRIBUTES,5)   /*!< @brief - BOOL - Is content not encrypted at all? */
#define CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_I64_PRICE                              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_NDS_DRM_ATTRIBUTES,6)   /*!< @brief - INT64 - List price of the offer */
#define CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL                      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_NDS_DRM_ATTRIBUTES,7)   /*!< @brief - STRING - Currency symbol for the price */
#define CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_SYSTIME_LAST_OFFER_ENDDATETIME         CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_NDS_DRM_ATTRIBUTES,8)   /*!< @brief - SYSTIME - The end date and time of the latest current offer associated with the content. */
#define CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_SYSTIME_RENTAL_DURATION                CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_NDS_DRM_ATTRIBUTES,9)   /*!< @brief - INT  - Product rental duration in milliseconds. Only present for PPV */



/**  @brief - Offer NDS DRM Attributes Resource Type and its properties */

#define CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_OBJECT                                 CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER_NDS_DRM_ATTRIBUTES,0)   /*!< @brief - OBJECT - OFFER NDS DRM Flags Resource Type and its properties */
#define CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_IPPV                                 CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER_NDS_DRM_ATTRIBUTES,1)   /*!< @brief - BOOL - Does content has IPPV offer? */
#define CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_OPPV                                 CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER_NDS_DRM_ATTRIBUTES,2)   /*!< @brief - BOOL - Does content has OPPV offer? */
#define CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION                         CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER_NDS_DRM_ATTRIBUTES,3)   /*!< @brief - BOOL - Does content has Subscriptional offer? */
#define CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_ISU                                  CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER_NDS_DRM_ATTRIBUTES,4)   /*!< @brief - BOOL - Identifies whether ISU subscription is available or not */
#define CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_DRM_FREE                             CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER_NDS_DRM_ATTRIBUTES,5)   /*!< @brief - BOOL - Is content not encrypted at all? */
#define CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_HAS_FECM                             CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER_NDS_DRM_ATTRIBUTES,6)   /*!< @brief - BOOL - Identifies content has at least one FECM associated with it ? */
#define CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_I64_PRICE                              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER_NDS_DRM_ATTRIBUTES,7)   /*!< @brief - INT64 - List price of the offer */
#define CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL                      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER_NDS_DRM_ATTRIBUTES,8)   /*!< @brief - STRING - Currency symbol for the price */
#define CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_BUNDLE                               CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER_NDS_DRM_ATTRIBUTES,9)   /*!< @brief - BOOL - Identifies whether Identifies a bundle offer is available or not */
#define CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_SYSTIME_RENTAL_DURATION                CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OFFER_NDS_DRM_ATTRIBUTES,10)  /*!< @brief - INT  - Product rental duration in milliseconds. Only present for PPV */

/**  @brief - Catalogue ID*/
#define CMDC_API_PROPERTY_CATALOGUE_ID_OBJECT                       (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CATALOGUE_ID_OBJECT,0))         /*!< @brief - OBJECT - Catalogue Id Object */
#define CMDC_API_PROPERTY_CATALOGUE_S_ID                            (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CATALOGUE_ID_OBJECT,1))         /*!< @brief - STRING - Catalogue ID for VOD / PDL catalogue */

/**  @brief - Facet Resource Type and its properties */
#define CMDC_API_PROPERTY_FACET_OBJECT                                      (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_FACET,0))       /*!< @brief - OBJECT - Facet Resource Type and its properties */
#define CMDC_API_PROPERTY_FACET_OBJECT_SOURCE_FACET_VALUE                   (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_FACET,1))       /*!< @brief - OBJECT - Source Facet Value Resource Type */
#define CMDC_API_PROPERTY_FACET_OBJECT_CHANNEL_FACET_VALUE                  (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_FACET,2))       /*!< @brief - OBJECT - Channel Facet Value Resource Type  */
#define CMDC_API_PROPERTY_FACET_OBJECT_BROADCASTER_FACET_VALUE              (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_FACET,3))       /*!< @brief - OBJECT - Broadcaster Facet Value Resource Type */
#define CMDC_API_PROPERTY_FACET_OBJECT_GENRE_FACET_VALUE                    (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_FACET,4))       /*!< @brief - OBJECT - Genre Facet Value Resource Type */
#define CMDC_API_PROPERTY_FACET_OBJECT_PRICE_FACET_VALUE                    (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_FACET,5))       /*!< @brief - OBJECT - Price Facet Value Resource Type */
#define CMDC_API_PROPERTY_FACET_OBJECT_VIDEO_FORMAT_FACET_VALUE             (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_FACET,6))       /*!< @brief - OBJECT - Video format Facet Value Resource Type */
#define CMDC_API_PROPERTY_FACET_OBJECT_BROADCAST_DATETIME_FACET_VALUE       (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_FACET,7))       /*!< @brief - OBJECT - BroadcastDateTime Facet Value Resource Type */
#define CMDC_API_PROPERTY_FACET_OBJECT_AUDIO_LANGUAGE_FACET_VALUE           (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_FACET,8))       /*!< @brief - OBJECT - Audio Language Facet Value Resource Type */
#define CMDC_API_PROPERTY_FACET_OBJECT_PROVIDER_GROUP_FACET_VALUE           (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_FACET,9))       /*!< @brief - OBJECT - Provider Group Facet Value Resource Type */
#define CMDC_API_PROPERTY_FACET_OBJECT_TEXT_FACET_VALUE                     (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_FACET,10))      /*!< @brief - OBJECT - Text Facet Value Resource Type */
#define CMDC_API_PROPERTY_FACET_OBJECT_SERVICEID_FACET_VALUE                (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_FACET,11))      /*!< @brief - OBJECT - serviceId Facet Value Resource Type */

/**  @brief - Provide group Resource Type and its properties */
#define CMDC_API_PROPERTY_PROVIDER_GROUP_OBJECT                                   (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_PROVIDER_GROUP,0))        /*!< @brief - OBJECT - Provider group Resource Type and its properties */
#define CMDC_API_PROPERTY_PROVIDER_GROUP_S_ID                                     (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_PROVIDER_GROUP,1))        /*!< @brief - STRING - Provider Group ID. */
#define CMDC_API_PROPERTY_PROVIDER_GROUP_S_PARENT_PROVIDER_GROUP_ID               (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_PROVIDER_GROUP,2))        /*!< @brief - STRING - Parent provider group ID. Not present if the provider group has no parent */
#define CMDC_API_PROPERTY_PROVIDER_GROUP_S_NAME                                   (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_PROVIDER_GROUP,3))        /*!< @brief - STRING - Name of the provider group.*/
#define CMDC_API_PROPERTY_PROVIDER_GROUP_S_DESCRIPTION                            (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_PROVIDER_GROUP,4))        /*!< @brief - STRING - Provider group description */
#define CMDC_API_PROPERTY_PROVIDER_GROUP_OBJECT_MEDIA                             (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_PROVIDER_GROUP,5))        /*!< @brief - OBJECT - List of media associated to this classification. Refer #CMDC_API_PROPERTY_MEDIA_OBJECT. */
#define CMDC_API_PROPERTY_PROVIDER_GROUP_S_LOCATOR                                (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_PROVIDER_GROUP,6))        /*!< @brief - STRING - Opaque string used to indicate position of this provider group in a response of a query supporting paging. */


/**  @brief - Source Facet Value Resource Type and its properties */
#define CMDC_API_PROPERTY_SOURCE_FACET_VALUE_OBJECT                             (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SOURCE_FACET_VALUE,0))             /*!< @brief - OBJECT  - Source Facet Value Resource Type */
#define CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE                           (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SOURCE_FACET_VALUE,1))             /*!< @brief - INTEGER - Source facet key value Refer from #CMDC_API_PB_CONTENT_SOURCE_UNDEF to #CMDC_API_PB_CONTENT_SOURCE_LAST. */
#define CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_NUM_OF_CONTENTS                  (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SOURCE_FACET_VALUE,2))             /*!< @brief - INTEGER - Num of contents matching the source */


/**  @brief - Channel Facet Value Resource Type and its properties */
#define CMDC_API_PROPERTY_CHANNEL_FACET_VALUE_OBJECT                            (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CHANNEL_FACET_VALUE,0))            /*!< @brief - OBJECT  - Channel Facet Value Resource Type */
#define CMDC_API_PROPERTY_CHANNEL_FACET_VALUE_SYSLOC_CHANNEL                    (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CHANNEL_FACET_VALUE,1))            /*!< @brief - SYSLOC  - Channel facet key value */
#define CMDC_API_PROPERTY_CHANNEL_FACET_VALUE_I_NUM_OF_CONTENTS                 (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CHANNEL_FACET_VALUE,2))            /*!< @brief - INTEGER - Num of contents matching the channel */

/**  @brief - Broadcaster Facet Value Resource Type and its properties */
#define CMDC_API_PROPERTY_BROADCASTER_FACET_VALUE_OBJECT                        (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_BROADCASTER_FACET_VALUE,0))        /*!< @brief - OBJECT  - Broadcaster Facet Value Resource Type */
#define CMDC_API_PROPERTY_BROADCASTER_FACET_VALUE_S_BROADCASTER                 (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_BROADCASTER_FACET_VALUE,1))        /*!< @brief - STRING  - Broadcaster facet key value */
#define CMDC_API_PROPERTY_BROADCASTER_FACET_VALUE_I_NUM_OF_CONTENTS             (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_BROADCASTER_FACET_VALUE,2))        /*!< @brief - INTEGER - Num of contents matching the Broadcaster */

/**  @brief - Genre Facet Value Resource Type and its properties */
#define CMDC_API_PROPERTY_GENRE_FACET_VALUE_OBJECT                              (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_GENRE_FACET_VALUE,0))              /*!< @brief - OBJECT  - Genre Facet Value Resource Type */
#define CMDC_API_PROPERTY_GENRE_FACET_VALUE_S_GENRE                             (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_GENRE_FACET_VALUE,1))              /*!< @brief - STRING  - Genre facet key value */
#define CMDC_API_PROPERTY_GENRE_FACET_VALUE_I_NUM_OF_CONTENTS                   (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_GENRE_FACET_VALUE,2))              /*!< @brief - INTEGER - Num of contents matching the Genre */

/**  @brief - Price Facet Value Resource Type and its properties */
#define CMDC_API_PROPERTY_PRICE_FACET_VALUE_OBJECT                              (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_PRICE_FACET_VALUE,0))              /*!< @brief - OBJECT  - Price Facet Value Resource Type */
#define CMDC_API_PROPERTY_PRICE_FACET_VALUE_I_PRICE_TYPE                        (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_PRICE_FACET_VALUE,1))              /*!< @brief - INT     - Price facet key value CMDC_API_PB_PRICE_FILTER_*/
#define CMDC_API_PROPERTY_PRICE_FACET_VALUE_I_NUM_OF_CONTENTS                   (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_PRICE_FACET_VALUE,2))              /*!< @brief - INTEGER - Num of contents matching the Price */

/**  @brief - Video format Facet Value Resource Type and its properties */
#define CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_OBJECT                       (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_VIDEO_FORMAT_FACET_VALUE,0))       /*!< @brief - OBJECT  - Video format Facet Value Resource Type */
#define CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_I_VIDEO_FORMAT               (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_VIDEO_FORMAT_FACET_VALUE,1))       /*!< @brief - INTEGER - Video format facet key value Refer #CMDC_API_PROPERTY_FACET_OBJECT_VIDEO_FORMAT_FACET_VALUE*/
#define CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_I_NUM_OF_CONTENTS            (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_VIDEO_FORMAT_FACET_VALUE,2))       /*!< @brief - INTEGER - Num of contents matching the Video format */

/**  @brief - BroadcastDateTime Facet Value Resource Type and its properties */
#define CMDC_API_PROPERTY_BROADCAST_DATETIME_FACET_VALUE_OBJECT                 (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_BROADCAST_DATETIME_FACET_VALUE,0)) /*!< @brief - OBJECT  - Broadcastdatetime Facet Value Resource Type */
#define CMDC_API_PROPERTY_BROADCAST_DATETIME_FACET_VALUE_S_BROADCAST_DATETIME   (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_BROADCAST_DATETIME_FACET_VALUE,1)) /*!< @brief - STRING  - Broadcastdatetime facet key start time */
#define CMDC_API_PROPERTY_BROADCAST_DATETIME_FACET_VALUE_I_NUM_OF_CONTENTS      (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_BROADCAST_DATETIME_FACET_VALUE,2)) /*!< @brief - INTEGER - Num of contents matching the Broadcastdatetime */

/**  @brief - Audio Language Facet Value Resource Type and its properties */
#define CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_OBJECT                     (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_AUDIO_LANGUAGE_FACET_VALUE,0))     /*!< @brief - OBJECT  - Audio language Facet Value Resource Type */
#define CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_SYSLANG_AUDIO_LANGUAGE     (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_AUDIO_LANGUAGE_FACET_VALUE,1))     /*!< @brief - SYSLANG - Audio language facet key value */
#define CMDC_API_PROPERTY_AUDIO_LANGUAGE_FACET_VALUE_I_NUM_OF_CONTENTS          (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_AUDIO_LANGUAGE_FACET_VALUE,2))     /*!< @brief - INTEGER - Num of contents matching the Audio language */

/**  @brief - Provide group Facet Value Resource Type and its properties */
#define CMDC_API_PROPERTY_PROVIDER_GROUP_FACET_VALUE_OBJECT                     (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_PROVIDER_GROUP_FACET_VALUE,0))     /*!< @brief - OBJECT  - Provider group Facet Value Resource Type */
#define CMDC_API_PROPERTY_PROVIDER_GROUP_FACET_VALUE_S_PROVIDER_GROUP           (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_PROVIDER_GROUP_FACET_VALUE,1))     /*!< @brief - STRING  - provider group facet key value */
#define CMDC_API_PROPERTY_PROVIDER_GROUP_FACET_VALUE_I_NUM_OF_CONTENTS          (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_PROVIDER_GROUP_FACET_VALUE,2))     /*!< @brief - INTEGER - Num of contents matching the Provider group */



/**  @brief - Operator Specific Data Type and its properties */
#define CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_OBJECT                    (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OPERATOR_SPECIFIC_DATA_TYPE,0))     /*!< @brief - OBJECT  - Operator Specific Data Type Resource Type */
#define CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_S_NAMESPACE               (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OPERATOR_SPECIFIC_DATA_TYPE,1))     /*!< @brief - STRING  - Operator specific data namespace */
#define CMDC_API_PROPERTY_OPERATOR_SPECIFIC_DATA_TYPE_S_DATA                    (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OPERATOR_SPECIFIC_DATA_TYPE,2))     /*!< @brief - STRING  - Operator specific data */


/**  @brief - Marketing Target and its properties */
#define CMDC_API_PROPERTY_MARKETING_TARGET_OBJECT                               (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MARKETING_TARGET,0))     /*!< @brief - OBJECT  - Marketing Target Resource Type. Market to be used by client */
#define CMDC_API_PROPERTY_MARKETING_TARGET_S_ID                                 (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MARKETING_TARGET,1))     /*!< @brief - STRING  - Marketing Target ID property*/


/**  @brief - Contetnt Media Chunk and its properties */
#define CMDC_API_PROPERTY_CONTENT_MEDIA_CHUNK_OBJECT                            (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_MEDIA_CHUNK,0))     /*!< @brief - OBJECT  - Content Media Chunck */
#define CMDC_API_PROPERTY_CONTENT_MEDIA_CHUNK_I_CHUNK_INDEX                     (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_MEDIA_CHUNK,1))     /*!< @brief - INTEGER  - The index number of the chunk being returned */
#define CMDC_API_PROPERTY_CONTENT_MEDIA_CHUNK_OBJECT_CONTENT_MEDIA              (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CONTENT_MEDIA_CHUNK,2))     /*!< @brief - OBJECT  - List of content instances and associated media */


/**  @brief - Extended Descriptions Resource Type and its properties */

#define CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_OBJECT                            (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_EXTENDED_DESCRIPTION,0))          /*!< @brief - OBJECT - Extended Description Resource Type and its properties */
#define CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_S_KEY                             (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_EXTENDED_DESCRIPTION,1))          /*!< @brief - STRING - key is the tag identifying the type of description */
#define CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_S_VALUE                           (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_EXTENDED_DESCRIPTION,2))          /*!< @brief - STRING - value is the description */


/**  @brief - OOB Tunnel Resource Type and its properties */
#define CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT                           (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OOB_TUNNEL,0))     /*!< @brief - OBJECT - OOB Tunnel Resource Type and its properties */
#define CMDC_API_PROPERTY_OOB_TUNNEL_I_USAGE                          (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OOB_TUNNEL,1))     /*!< @brief - STRING - OOB TUNNEL use of tunnel. */
#define CMDC_API_PROPERTY_OOB_TUNNEL_I_MODE                           (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OOB_TUNNEL,2))     /*!< @brief - STRING - OOB TUNNEL mode of oob operation. */
#define CMDC_API_PROPERTY_OOB_TUNNEL_I_CA_SYSTEM_ID                   (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OOB_TUNNEL,3))     /*!< @brief - INTEGER - CA Sytem ID for OOB TUNNEL. */
#define CMDC_API_PROPERTY_OOB_TUNNEL_I_HARDWARE_ID                    (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OOB_TUNNEL,4))     /*!< @brief - INTEGER - Hardware ID for OOB TUNNEL. */
#define CMDC_API_PROPERTY_OOB_TUNNEL_I_MANUFACTURER_ID                (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OOB_TUNNEL,5))     /*!< @brief - INTEGER - ManufacturerId ID for OOB TUNNEL. */
#define CMDC_API_PROPERTY_OOB_TUNNEL_I_MODEL_ID                       (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OOB_TUNNEL,6))     /*!< @brief - INTEGER - Model ID for OOB TUNNEL. */
#define CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_SRCADDRESS                (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OOB_TUNNEL,7))     /*!< @brief - OBJECT - SRC IP ADDRESS associated to this OOB Tunnel. Refer #CMDC_API_PROPERTY_IPADDRESS_OBJECT*/
#define CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_DSTADDRESS                (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OOB_TUNNEL,8))     /*!< @brief - OBJECT - DST IP ADDRESS associated to this OOB Tunnel. Refer #CMDC_API_PROPERTY_IPADDRESS_OBJECT*/
#define CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_TABLES                    (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OOB_TUNNEL,9))     /*!< @brief - OBJECT - List of Tables associated to OOB Configuration. Refer #CMDC_API_PROPERTY_MPEGTABLE_OBJECT*/


/**  @brief - IPADDRESS Resource Type and its properties */
#define CMDC_API_PROPERTY_IPADDRESS_OBJECT                            (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_IPADDRESS,0))     /*!< @brief - OBJECT - IPADDRESS Resource Type and its properties */
#define CMDC_API_PROPERTY_IPADDRESS_I_ADDRESSTYPE                     (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_IPADDRESS,1))     /*!< @brief - STRING - Type of IP Address such as ipv4, ipv6, fqdn.*/
#define CMDC_API_PROPERTY_IPADDRESS_S_ADDRESS                         (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_IPADDRESS,2))     /*!< @brief - STRING - address.*/
#define CMDC_API_PROPERTY_IPADDRESS_I_PORT                            (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_IPADDRESS,3))     /*!< @brief - INTEGER - port for protocol.*/


/**  @brief - MPEGTABLE Resource Type and its properties */
#define CMDC_API_PROPERTY_MPEGTABLE_OBJECT                            (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MPEGTABLE,0))     /*!< @brief - OBJECT - MPEGTABLE Resource Type and its properties */
#define CMDC_API_PROPERTY_MPEGTABLE_I_ID                              (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MPEGTABLE,1))     /*!< @brief - STRING - MPEG TABLE ID */
#define CMDC_API_PROPERTY_MPEGTABLE_I_PID                             (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MPEGTABLE,2))     /*!< @brief - STRING - MPEG PID for TABLE */

/**  @brief - On Demand Server Resource Type and its properties */
#define CMDC_API_PROPERTY_ON_DEMAND_SERVER_OBJECT                     (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_ON_DEMAND_SERVER,0))     /*!< @brief - OBJECT  - On Demand Server Resource Type and its properties */
#define CMDC_API_PROPERTY_ON_DEMAND_SERVER_I_TYPE                     (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_ON_DEMAND_SERVER,1))     /*!< @brief - INTEGER - Identifies the type of server. For a list of well known types please see USCBL-PRP-320 */
#define CMDC_API_PROPERTY_ON_DEMAND_SERVER_S_URI                      (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_ON_DEMAND_SERVER,2))     /*!< @brief - STRING  - The URI for the server. For a list of well known types please see USCBL-PRP-320 */
#define CMDC_API_PROPERTY_ON_DEMAND_SERVER_I_TIMEOUT                  (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_ON_DEMAND_SERVER,3))     /*!< @brief - INTEGER - The maximum time in seconds the client should wait for a response from the server when trying to establish a connection.  A value of 0 means wait forever */
#define CMDC_API_PROPERTY_ON_DEMAND_SERVER_I_RETRIES                  (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_ON_DEMAND_SERVER,4))     /*!< @brief - INTEGER - The maximum number of attempts the STB should make to establish a connection with the server */


/**  @brief - Out Of Band Configuration Response Type and its properties */
#define CMDC_API_PROPERTY_OOB_CONFIG_RESPONSE_OBJECT                  (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OOB_CONFIG_RESPONSE,0))     /*!< @brief - OBJECT  - Out Of Band Configuration Response Type and its properties */
#define CMDC_API_PROPERTY_OOB_CONFIG_OBJECT_OOB_TUNNEL                (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OOB_CONFIG_RESPONSE,3))     /*!< @brief - OBJECT  - Oob Tunnel Object */
#define CMDC_API_PROPERTY_OOB_CONFIG_OBJECT_ON_DEMAND_SERVER          (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OOB_CONFIG_RESPONSE,4))     /*!< @brief - OBJECT  - On Demand Server Object */

/**  @brief - Service NDS DRM Attributes Resource Type and its properties */

#define CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_OBJECT                                 CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_NDS_DRM_ATTRIBUTES,0)   /*!< @brief - OBJECT - SERVICE NDS DRM Flags Resource Type and its properties */
#define CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_IPPV                                 CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_NDS_DRM_ATTRIBUTES,1)   /*!< @brief - BOOL - Does content has IPPV offer? */
#define CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_OPPV                                 CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_NDS_DRM_ATTRIBUTES,2)   /*!< @brief - BOOL - Does content has OPPV offer? */
#define CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION                         CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_NDS_DRM_ATTRIBUTES,3)   /*!< @brief - BOOL - Does content has Subscriptional offer? */
#define CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_DRM_FREE                             CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_NDS_DRM_ATTRIBUTES,4)   /*!< @brief - BOOL - Is content not encrypted at all? */
#define CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_HAS_FECM                             CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_NDS_DRM_ATTRIBUTES,5)   /*!< @brief - BOOL - Identifies content has at least one FECM associated with it ? */
#define CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_I64_PRICE                              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_NDS_DRM_ATTRIBUTES,6)   /*!< @brief - INT64 - List price of the offer */
#define CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL                      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_NDS_DRM_ATTRIBUTES,7)   /*!< @brief - STRING - Currency symbol for the price */
#define CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_ISU                                  CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_NDS_DRM_ATTRIBUTES,8)   /*!< @brief - BOOL - Identifies whether ISU subscription is available or not */
#define CMDC_API_PROPERTY_SERVICE_NDS_DRM_ATTRIBUTES_B_BUNDLE                               CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_NDS_DRM_ATTRIBUTES,9)   /*!< @brief - BOOL - Identifies a bundle offer is available or not */


/**  @brief - Related Service Resource Type and its properties */
#define CMDC_API_PROPERTY_RELATED_SERVICE_OBJECT                                   (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_RELATED_SERVICE,0))        /*!< @brief - OBJECT - Related Service Resource Type and its properties */
#define CMDC_API_PROPERTY_RELATED_SERVICE_S_SERVICE_ID                             (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_RELATED_SERVICE,1))        /*!< @brief - STRING - Holds a reference to a service resource. */
#define CMDC_API_PROPERTY_RELATED_SERVICE_S_CLASSIFICATION_KEY                     (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_RELATED_SERVICE,2))        /*!< @brief - STRING - Holds a classification key that defines the purpose of the related service */
#define CMDC_API_PROPERTY_RELATED_SERVICE_S_PAYLOAD                                (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_RELATED_SERVICE,3))        /*!< @brief - STRING - Optionally defines any supporting data dependant on the classification.*/

/**  @brief - Region Resource Type and its properties */
#define CMDC_API_PROPERTY_REGION_OBJECT                                   (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_REGION,0))        /*!< @brief - OBJECT - Region Resource Type and its properties */
#define CMDC_API_PROPERTY_REGION_S_CATALOGUE_ID                           (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_REGION,1))        /*!< @brief - STRING - Identifies the online catalogue associated to this region. */
#define CMDC_API_PROPERTY_REGION_OBJECT_RELATED_SERVICE                   (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_REGION,2))        /*!< @brief - OBJECT - List of services that provide special functions for this region . Refer #CMDC_API_PROPERTY_RELATED_SERVICE_OBJECT */

/**  @brief - Status  Resource Type and its properties */
#define CMDC_API_PROPERTY_STATUS_OBJECT                                   (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_STATUS,0))        /*!< @brief - OBJECT - Status  Resource Type and its properties */
#define CMDC_API_PROPERTY_STATUS_I_CMDC                                   (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_STATUS,1))        /*!< @brief - INT - Status of CMDC. */
#define CMDC_API_PROPERTY_STATUS_I_TWC                                    (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_STATUS,2))        /*!< @brief - INT - Status of twc */

/**  @brief - Text Facet Value Resource Type and its properties */
#define CMDC_API_PROPERTY_TEXT_FACET_VALUE_OBJECT                             (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_TEXT_FACET_VALUE,0))             /*!< @brief - OBJECT  - Text Facet Value Resource Type */
#define CMDC_API_PROPERTY_TEXT_FACET_VALUE_S_TEXT                             (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_TEXT_FACET_VALUE,1))             /*!< @brief - STRING - Text facet key value*/
#define CMDC_API_PROPERTY_TEXT_FACET_VALUE_I_NUM_OF_TEXT                      (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_TEXT_FACET_VALUE,2))             /*!< @brief - INTEGER - Num of contents matching the Text */

/**  @brief - Recommendation Key Value Object Type and its properties */
#define CMDC_API_PROPERTY_RECMND_KEYVAL_OBJECT                                 (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_RECMND_KEYVAL_OBJECT,0))        /*!< @brief - Recommendation Key Value Object Type and its properties */
#define CMDC_API_PROPERTY_RECMND_KEYVAL_SYSLOC_KEY                             (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_RECMND_KEYVAL_OBJECT,1))        /*!< @brief - SYSTEMLOCATOR Key, can be of type CHANNEL, CLASSIFICATION ID, CONTENT ID*/
#define CMDC_API_PROPERTY_RECMND_KEYVAL_OBJECT_CONTENTS                        (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_RECMND_KEYVAL_OBJECT,2))        /*!< @brief - OBJECT Content Array */


/*!< @brief - Recommendation Key Val Response and its properties */
#define CMDC_API_PROPERTY_RECMND_KEYVAL_RESPONSE_OBJECT                        (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_RECMND_KEYVAL_RESPONSE,0))        /*!< @brief - Recommendation Key Value Response and its properties */
#define CMDC_API_PROPERTY_RECMND_KEYVAL_RESPONSE_OBJECT_RECMND_KEYVAL          (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_RECMND_KEYVAL_RESPONSE,3))        /*!< @brief - Object Recommendation Key Value Object Array   */


/**  @brief - Recommendation standard Response Type and its properties */

#define CMDC_API_PROPERTY_RECMND_STND_RESPONSE_OBJECT                          (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_RECMND_STND_RESPONSE,0))        /*!< @brief - Recommendation standard Response Type and its properties */
#define CMDC_API_PROPERTY_RECMND_STND_RESPONSE_OBJECT_CONTENTS                 (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_RECMND_STND_RESPONSE,3))        /*!< @brief - OBJECT - Content List */

/**  @brief - MultiWord Suggestion Resource Type and its properties */
#define CMDC_API_PROPERTY_MULTIWORD_SUGGESTION_RESPONSE_OBJECT         (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MULTIWORD_SUGGESTION,0))         /*!< @brief - OBJECT - Suggestion Resource Type and its properties */
#define CMDC_API_PROPERTY_MULTIWORD_SUGGESTION_S_SUGGESTIONS           (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MULTIWORD_SUGGESTION,3))         /*!< @brief - STRING -  List of next possible words */

/**  @brief - PurchaseOptions CMDC-C'S HEP Resource Type and its properties */
#define CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_OBJECT                                            (CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PURCHASE_OPTIONS,0))/*!< @brief - OBJECT - purchaseOptions Resource Type and its properties */
#define CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_S_OFFER_ID                                        (CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PURCHASE_OPTIONS,1))/*!< @brief - STRING - The value for offerId in the HEP "Get Purchase Options" API Request Body*/
#define CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_B_IS_AUTHORIZED                                   (CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PURCHASE_OPTIONS,2))/*!< @brief - BOOLEAN - Set to true if the Xstream response is "status":"ok" and the response has a non-empty "productOrders" array where one of the productOrder objects has a mediaObject object with this requested HEP offerID.*/
#define CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_OBJECT_PURCHASE_OPTION                            (CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PURCHASE_OPTIONS,3))/*!< @brief - OBJECT - One for each "product" with the Xstream "products" array if isAuthorized is false. */
#define CMDC_HEP_API_PROPERTY_PURCHASE_OPTIONS_S_COOKIE                                          (CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PURCHASE_OPTIONS,4))/*!< @brief - STRING - this value contains information on the already authorized product*/
/**  @brief - PurchaseOption Resource Type and its properties */
#define CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT                                            (CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PURCHASE_OPTION,0))/*!< @brief - OBJECT - pruchaseOption Resource Type and its properties */
#define CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_UID                                             (CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PURCHASE_OPTION,1))/*!< @brief - STRING - Set to the value of the Xstream "id" tag within the translated "product"*/
#define CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_DESCRIPTION                                     (CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PURCHASE_OPTION,2))/*!< @brief - STRING - Set to the value of the Xstream "title", followed by ": ", followed by the value of the Xstream "description" tag within the translated "product". */
#define CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_I_MESSAGE_REFERENCE                               (CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PURCHASE_OPTION,3))/*!< @brief - INTEGER - Reference ID of the message to be displayed by the EPG*/
#define CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_OFFERID                                         (CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PURCHASE_OPTION,4))/*!< @brief - STRING -  Original offer ID provided in the request*/
#define CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE                                    (CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PURCHASE_OPTION,5))/*!< @brief - INTEGER - Offer catalog price*/
#define CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_S_CURRENCY                                        (CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PURCHASE_OPTION,6))/*!< @brief - STRING -  Currency code of the listed price (ISO 4217).*/
#define CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT_BUNDLE_RESELECT                            (CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PURCHASE_OPTION,7))/*!< @brief - OBJECT - bundleReselect object shall be included.*/
#define CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT_SWAP_OFFER                                 (CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PURCHASE_OPTION,8))/*!< @brief - OBJECT - swapOffer object shall be included.*/
#define CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT_NEW_BUNDLE                                 (CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PURCHASE_OPTION,9))/*!< @brief - OBJECT - newBundle object shall be included.*/
#define CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT_MONETARY                                   (CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PURCHASE_OPTION,10))/*!< @brief - OBJECT - Monetary object shall be included.*/
#define CMDC_HEP_API_PROPERTY_PURCHASE_OPTION_OBJECT_PROMOTION                                   (CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PURCHASE_OPTION,11))/*!< @brief - OBJECT - Monetary object shall be included.*/

/**  @brief - monetory - Resource Type and its properties */
#define CMDC_HEP_API_PROPERTY_MONETARY_OBJECT                                                   (CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_MONETARY,0))/*!< @brief - OBJECT - Resource Type and its properties*/
#define CMDC_HEP_API_PROPERTY_MONETARY_S_TYPE                                                   (CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_MONETARY,1))/*!< @brief - STRING -  The type of monetary option. Either "DISCOUNT" (percentage) or "NEW_PRICE" (scalar price value)*/
#define CMDC_HEP_API_PROPERTY_MONETARY_SYSTEMTIME_EXPIRATION                                    (CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_MONETARY,2))/*!< @brief - INTEGER - The expiration date of the option*/
#define CMDC_HEP_API_PROPERTY_MONETARY_I_PROMOTION                                              (CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_MONETARY,3))/*!< @brief - INTEGER - The price or percentage discount as applicable*/

#define CMDC_HEP_API_PROPERTY_PROMOTION_OBJECT                            CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PROMOTION,0)/*!< @brief - OBJECT - Resource Type and its properties*/
#define CMDC_HEP_API_PROPERTY_PROMOTION_S_NAME                            CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PROMOTION,1)/*!< @brief - STRING -  The type of promotion name */
#define CMDC_HEP_API_PROPERTY_PROMOTION_I64_DISCOUNT_AMOUNT               CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PROMOTION,2)/*!< @brief - INTEGER - The discount amount option*/
#define CMDC_HEP_API_PROPERTY_PROMOTION_I_DISCOUNT_PERCENTAGE             CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PROMOTION,3)/*!< @brief - INTEGER - The discount percentage option*/
#define CMDC_HEP_API_PROPERTY_PROMOTION_I64_FINAL_PRICE                   CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PROMOTION,4)/*!< @brief - INTEGER - The final price for event*/
#define CMDC_HEP_API_PROPERTY_PROMOTION_SYSTIME_RENTAL_PERIOD             CMDC_API_CREATE_ID(CMDC_HEP_API_OBJECT_ID_PROMOTION,5)/*!< @brief - INTEGER - The rental period option*/

/**  @brief - Star Ratings Resource Type and its properties */

#define CMDC_API_PROPERTY_STAR_RATINGS_OBJECT                                   (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_STAR_RATINGS,0))          /*!< @brief - OBJECT - Star Ratings Resource Type and its properties */
#define CMDC_API_PROPERTY_STAR_RATINGS_S_KEY                                    (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_STAR_RATINGS,1))          /*!< @brief - STRING - key is the tag identifying the star rating source */
#define CMDC_API_PROPERTY_STAR_RATINGS_I_VALUE                                  (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_STAR_RATINGS,2))          /*!< @brief - INT - value is the star rating */

/**  @brief - caParameter Resource Type and its properties */

#define CMDC_API_PROPERTY_CA_PARAMETER_OBJECT                                   (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CA_PARAMETER,0))          /*!< @brief - OBJECT - caParameter Resource Type and its properties */
#define CMDC_API_PROPERTY_CA_PARAMETER_S_KEY                                    (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CA_PARAMETER,1))          /*!< @brief - STRING - key is the tag identifying the type of description  */
#define CMDC_API_PROPERTY_CA_PARAMETER_S_VALUE                                  (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CA_PARAMETER,2))          /*!< @brief - STRING - value is the description */

/**  @brief - groupReference Resource Type and its properties */

#define CMDC_API_PROPERTY_GROUP_REFERENCE_OBJECT                                (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_GROUP_REFERENCE,0))          /*!< @brief - OBJECT - groupReference Type and its properties */
#define CMDC_API_PROPERTY_GROUP_REFERENCE_I_GROUP_TYPE                          (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_GROUP_REFERENCE,1))          /*!< @brief - Integer - Type of the grou #refer CMDC_API_PB_CONTENT_GROUP_TYPE_ */
#define CMDC_API_PROPERTY_GROUP_REFERENCE_SYSLOC_GROUP_ID                       (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_GROUP_REFERENCE,2))          /*!< @brief - STRING - value is the description */

/**  @brief - awardsInfo Resource Type and its properties */
#define CMDC_API_PROPERTY_AWARDS_INFO_OBJECT                                (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_AWARDS_INFO,0))          /*!< @brief - OBJECT - awardsInfo Type and its properties */
#define CMDC_API_PROPERTY_AWARDS_INFO_S_SOURCE                              (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_AWARDS_INFO,1))          /*!< @brief - STRING - tag identifying the award source */
#define CMDC_API_PROPERTY_AWARDS_INFO_S_AWARD                               (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_AWARDS_INFO,2))          /*!< @brief - STRING - value is the award */


/**  @brief - chapters resource type and its properties */
#define CMDC_API_PROPERTY_CHAPTER_OBJECT                                    (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CHAPTER,0))          /*!< @brief - OBJECT - chapter Type and its properties */
#define CMDC_API_PROPERTY_CHAPTER_S_LOCATION                                (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CHAPTER,1))          /*!< @brief - STRING - The chapter location in SMPTE timecode format HH:MM:SS:FF */
#define CMDC_API_PROPERTY_CHAPTER_S_HEADING                                 (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CHAPTER,2))          /*!< @brief - STRING - Language specific chapter heading string */

/**  @brief - serviceId Facet Value Resource Type and its properties */
#define CMDC_API_PROPERTY_SERVICE_ID_FACET_VALUE_OBJECT                              (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_ID_FACET_VALUE,0))              /*!< @brief - OBJECT  - serviceId Facet Value Resource Type */
#define CMDC_API_PROPERTY_SERVICE_ID_FACET_VALUE_S_SERVICE_ID                        (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_ID_FACET_VALUE,1))              /*!< @brief - INT     - serviceId facet key value*/
#define CMDC_API_PROPERTY_SERVICE_ID_FACET_VALUE_I_NUM_OF_CONTENTS                   (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_SERVICE_ID_FACET_VALUE,2))              /*!< @brief - INTEGER - Num of contents matching the serviceId*/

/**  @brief - Labelled MultiWord Suggestion Resource Type and its properties */
#define CMDC_API_PROPERTY_LABELED_MULTIWORD_SUGGESTION_OBJECT                    (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_LABELED_MULTIWORD_SUGGESTION,0))         /*!< @brief - OBJECT -  Labelled MultiWord Suggestion and its properties */
#define CMDC_API_PROPERTY_LABELED_MULTIWORD_SUGGESTION_S_TITLE                   (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_LABELED_MULTIWORD_SUGGESTION,1))          /*!< @brief - STRING - suggestions for title */
#define CMDC_API_PROPERTY_LABELED_MULTIWORD_SUGGESTION_S_CAST                    (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_LABELED_MULTIWORD_SUGGESTION,2))          /*!< @brief - STRING - suggestions for cast */
#define CMDC_API_PROPERTY_LABELED_MULTIWORD_SUGGESTION_S_KEYWORD                 (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_LABELED_MULTIWORD_SUGGESTION,3))          /*!< @brief - STRING - suggestions for keyword */

/**  @brief - classification id mapping Resource Type and its properties */
#define CMDC_API_PROPERTY_CLASSIFICATION_ID_MAPPING_OBJECT                              CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION_ID_MAPPING,0)
#define CMDC_API_PROPERTY_CLASSIFICATION_ID_MAPPING_S_CLASSIFICATION_KEY        CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION_ID_MAPPING,1)
#define CMDC_API_PROPERTY_CLASSIFICATION_ID_MAPPING_OBJECT_NODE_MAPPING         CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_CLASSIFICATION_ID_MAPPING,2)

/**  @brief - node mapping Resource Type and its properties */
#define CMDC_API_PROPERTY_NODE_MAPPING_OBJECT                                   CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_NODE_MAPPING,0)
#define CMDC_API_PROPERTY_NODE_MAPPING_SYSLOC_CLASSIFICATION_ID      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_NODE_MAPPING,1)
#define CMDC_API_PROPERTY_NODE_MAPPING_S_PATH                                   CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_NODE_MAPPING,2)
#define CMDC_API_PROPERTY_NODE_MAPPING_S_NODE_ID_PATH                      CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_NODE_MAPPING,3)

/**
 *@}
 * End of group
*/

#ifdef __cplusplus
}
#endif
/* @} */


#endif/* _CMDC_PROPERTY_H */


