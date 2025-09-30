/*
   Copyright (c) Cisco Video Technologies Limited 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   Cisco Video Technologies Limited and
   may not be used except in accordance with the terms
   of the licence that you have entered into with Cisco Video Technologies Limited.
   Use of this material without an express licence from
   Cisco Video Technologies Limited shall be an infringement
   of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _CMDC_HEP_PROPERTY_H
#define _CMDC_HEP_PROPERTY_H

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/**  @brief - 32-bit Create ID - Presently the first 8 bits are reserved for future use. 4 Bits for Module Id, 10 Bits for  Object name and 10 bits for each
of the propert in  Object name */

#define CMDC_HEP_API_CREATE_ID(OBJECTID,PROPERTYID) \
    ((uint32_t)(( ((uint32_t)CMDC_HEP_COMP_ID & (uint32_t)0xF) << 20) | (((uint32_t)(OBJECTID) & (uint32_t)0x3FF) << 10) \
    | ((uint32_t)(PROPERTYID) & (uint32_t)0x3FF) ))

/** @brief - Internal to retrieve */
#define CMDC_HEP_API_GET_MODULE_ID(IDENTIFIER) \
     (((uint32_t)(IDENTIFIER) & 0x00F00000U) >> 20 )

#define CMDC_HEP_API_GET_OBJECT_ID(IDENTIFIER) \
     (((uint32_t)(IDENTIFIER) & 0x000FFD00U) >> 10 )


#define CMDC_HEP_API_GET_PROPERTY_ID(IDENTIFIER) \
    ((uint32_t)(IDENTIFIER) & 0x000003FFU)

/**  @brief - List of Objects in HEP Client */

/**  @brief - In future the below defines would be referred from the property.h */
#define CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_TRANSACTION   (1)/*!< @brief - OBJECT ID for purchaseTransaction object */
#define CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE               (2)/*!< @brief - OBJECT ID for purchase object */
#define CMDC_HEP_API_ENCODE_OBJECT_ID_OFFER                  (3)/*!< @brief - OBJECT ID for offer object */
#define CMDC_HEP_API_ENCODE_OBJECT_ID_DEVICE                 (4)/*!< @brief - OBJECT ID for device object */
#define CMDC_HEP_API_ENCODE_OBJECT_ID_METADATA               (5)/*!< @brief - OBJECT ID for metadata object */
#define CMDC_HEP_API_ENCODE_OBJECT_ID_SET_VIEWED_EVENT       (6)/*!< @brief - OBJECT ID for setViwedEvent object */
#define CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_OPTION        (7)/*!< @brief - OBJECT ID for purchaseOption object */
#define CMDC_HEP_API_ENCODE_OBJECT_ID_MONETARY               (8)/*!< @brief - OBJECT ID for monetary object */
#define CMDC_HEP_API_ENCODE_OBJECT_ID_PAYMENT_INFO           (9)/*!< @brief - OBJECT ID for paymentInfo object */

/*The below object IDs are not handled completely , kindly take care of these */
#define CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_INFO          (10)/*!< @brief - OBJECT ID for purchaseInfo object */
#define CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_OPTIONS       (11)/*!< @brief - OBJECT ID for purchaseOptions object */

/**  @brief - Get Purchase Options related objects in HEP Client */
#define CMDC_HEP_API_ENCODE_OBJECT_ID_GET_PURCHASE_OPTIONS   (12)/*!< @brief - OBJECT ID for purchaseHistory object */

/**  @brief - Object ID to be used wherein there are no sub objects for encoding */
#define CMDC_HEP_API_ENCODE_OBJECT_ID_ROOT_OBJECT            (13)/*!< @brief - OBJECT ID for Root Object */


/** @brief - Encoder properties for CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_TRANSACTION */

/**  @brief - Purchase transaction object */
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT                   CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_TRANSACTION,0) /*!< @brief - OBJECT - purchaseTransaction Resource Type and its properties */
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_S_HOUSEHOLD_ID           CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_TRANSACTION,1)/*!< @brief - STRING -  household, is used so the HEP Shim can calculate the device's catalogue correctly.*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_DEVICE            CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_TRANSACTION,2)/*!< @brief - OBJECT - device object shall be included.*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_OBJECT_PURCHASE          CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_TRANSACTION,3)/*!< @brief - OBJECT - purchase object shall be included.*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_TRANSACTION_D_PRICE                  CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_TRANSACTION,4)/*!< @brief - DECIMAL -  product price, is used to pass the purchased product price info to HEP server.*/

/**  @brief - Set viewed event object */
#define CMDC_HEP_API_ENCODE_PROPERTY_SET_VIEWED_EVENT_OBJECT                       CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_SET_VIEWED_EVENT,0)/*!< @brief - OBJECT - Resource Type and its properties */
#define CMDC_HEP_API_ENCODE_PROPERTY_SET_VIEWED_EVENT_S_HOUSEHOLD_ID               CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_SET_VIEWED_EVENT,1)/*!< @brief - INTEGER - Device, rather than household, is used so the HEP Shim can calculate the device's catalogue correctly.*/
#define CMDC_HEP_API_ENCODE_PROPERTY_SET_VIEWED_EVENT_OBJECT_DEVICE                CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_SET_VIEWED_EVENT,2)/*!< @brief - OBJECT - device object shall be included.*/
#define CMDC_HEP_API_ENCODE_PROPERTY_SET_VIEWED_EVENT_S_PURCHASE_ID                CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_SET_VIEWED_EVENT,3)/*!< @brief - STRING -  Unique purchase ID of this purchase. Generated by HEP if not provided..*/

/**  @brief - Purchase Object */
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OBJECT                               CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE,0)/*!< @brief - OBJECT - Resource Type and its properties */
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OBJECT_OFFER                         CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE,1)/*!< @brief - OBJECT - offer object shall be included.*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OBJECT_METADATA                      CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE,2)/*!< @brief - OBJECT - metadata object shall be included.*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_S_PURCHASE_OPTION_ID                 CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE,3)/*!< @brief - OBJECT - purchaseOption object shall be included.*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OBJECT_OFFER_COOKIE                  CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE,4)/*!< @brief - STRING -  to send option cookie data with the purchase request if in use.*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OBJECT_PURCHASE_OPTION               CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE,5)/*!< @brief - OBJECT - purchaseOption object shall be included.*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OBJECT_PAYMENT_INFO                  CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE,6)/*!< @brief - OBJECT - paymentInfo object shall be included.*/

/**  @brief - Offer Object */
#define CMDC_HEP_API_ENCODE_PROPERTY_OFFER_OBJECT                                  CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_OFFER,0)/*!< @brief - OBJECT - Resource Type and its properties */
#define CMDC_HEP_API_ENCODE_PROPERTY_OFFER_S_OFFER_ID                              CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_OFFER,1)/*!< @brief - OBJECT -  offerCookie object shall be included.*/

/**  @brief - Metadata Object */
#define CMDC_HEP_API_ENCODE_PROPERTY_METADATA_OBJECT                               CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_METADATA,0)/*!< @brief - OBJECT - Resource Type and its properties */
#define CMDC_HEP_API_ENCODE_PROPERTY_METADATA_S_AUTHORIZATION_TYPE                 CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_METADATA,1)/*!< @brief - STRING - the TVOD or SVOD offer ID that the household is entitled to.This is equal to product "id" in the get-product-list response from Xstream*/
#define CMDC_HEP_API_ENCODE_PROPERTY_METADATA_S_PRODUCT_NAME                       CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_METADATA,2)/*!< @brief - STRING - the productName - offerTitle or Asset title*/
#define CMDC_HEP_API_ENCODE_PROPERTY_METADATA_S_ASSET_TITLE                        CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_METADATA,3)/*!< @brief - STRING - the assetTitle - Asset title*/

/**  @brief - Device Object */
#define CMDC_HEP_API_ENCODE_PROPERTY_DEVICE_OBJECT                                 CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_DEVICE,0)/*!< @brief - OBJECT - Resource Type and its properties*/
#define CMDC_HEP_API_ENCODE_PROPERTY_DEVICE_S_DEVICE_ID                            CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_DEVICE,1)/*!< @brief - STRING - NDS Device ID, i.e. chip ID for STBs or DRM derived device ID (for iPad).*/

/**  @brief -Generic Root Object */
#define CMDC_HEP_API_ENCODE_PROPERTY_ROOT_OBJECT                                   CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_ROOT_OBJECT,0) /*!< @brief - OBJECT - purchaseTransaction Resource Type and its properties */


/**  @brief - PurchaseOptions CMDC-C'S HEP Resource Type and its properties */
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTIONS_OBJECT                    CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_OPTIONS,0)/*!< @brief - OBJECT -  Resource Type and its properties*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTIONS_OBJECT_PURCHASE_INFO      CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_OPTIONS,1)/*!< @brief - OBJECT - purchaseInfo object shall be included.*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTIONS_S_COOKIE                  CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_OPTIONS,2)/*!< @brief - STRING -  to send option cookie data with the purchase request if in use.*/

/**  @brief - purchase info: containing details of the purchase option for specified offer, Resource Type*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_INFO_OBJECT                       CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_INFO,0)/*!< @brief - OBJECT - Resource Type and its properties*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_INFO_S_OFFER_ID                   CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_INFO,1)/*!< @brief - STRING -  Identifies the offer to be purchased*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_INFO_B_IS_AUTHORIZED              CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_INFO,2)/*!< @brief - BOOLEAN - Specifies whether the offer is already authorized to the household. If true, no purchase options will be returned.*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_INFO_OBJECT_PURCHASE_OPTION       CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_INFO,3)/*!< @brief - OBJECT - purchaseInfo object shall be included.*/

/**  @brief - PurchaseOption Resource Type and its properties */
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_OBJECT                     CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_OPTION,0)/*!< @brief - OBJECT - Resource Type and its properties*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_S_UID                      CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_OPTION,1)/*!< @brief - STRING -  Unique ID of the purchase option*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_S_DESCRIPTION              CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_OPTION,2)/*!< @brief - STRING -  Purchase Option description*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_I_MESSAGE_REFERENCE        CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_OPTION,3)/*!< @brief - INTEGER - Reference ID of the message to be displayed by the EPG*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_S_OFFERID                  CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_OPTION,4)/*!< @brief - STRING -  Original offer ID provided in the request*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_I_LISTED_PRICE             CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_OPTION,5)/*!< @brief - INTEGER - Offer catalog price*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_S_CURRENCY                 CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_OPTION,6)/*!< @brief - STRING -  Currency code of the listed price (ISO 4217).*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_OBJECT_BUNDLE_RESELECT     CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_OPTION,7)/*!< @brief - OBJECT - bundleReselect object shall be included.*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_OBJECT_SWAP_OFFER          CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_OPTION,8)/*!< @brief - OBJECT - swapOffer object shall be included.*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_OBJECT_NEW_BUNDLE          CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_OPTION,9)/*!< @brief - OBJECT - newBundle object shall be included.*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PURCHASE_OPTION_OBJECT_MONETARY            CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PURCHASE_OPTION,10)/*!< @brief - OBJECT - Monetary object shall be included.*/

/**  @brief - monetory - Resource Type and its properties */
#define CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_OBJECT                            CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_MONETARY,0)/*!< @brief - OBJECT - Resource Type and its properties*/
#define CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_S_TYPE                            CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_MONETARY,1)/*!< @brief - STRING -  The type of monetary option. Either "DISCOUNT" (percentage) or "NEW_PRICE" (scalar price value)*/
#define CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_SYSTEMTIME_EXPIRATION             CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_MONETARY,2)/*!< @brief - INTEGER - The expiration date of the option*/
#define CMDC_HEP_API_ENCODE_PROPERTY_MONETARY_I_PROMOTION                       CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_MONETARY,3)/*!< @brief - INTEGER - The price or percentage discount as applicable*/

/** @brief - Encoder properties for CMDC_HEP_API_RETRIEVAL_TYPE_PURCHASE_OPTIONS */


/**  @brief - Get Purchase Options - Object */
#define CMDC_HEP_API_ENCODE_PROPERTY_GET_PURCHASE_OPTIONS_OBJECT                CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_GET_PURCHASE_OPTIONS,0) /*!< @brief - OBJECT - Get Purchase Options Resource Type and its properties */
#define CMDC_HEP_API_ENCODE_PROPERTY_GET_PURCHASE_OPTIONS_S_OFFER_ID            CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_GET_PURCHASE_OPTIONS,1) /*!< @brief - STRING - Offer ID */

/**  @brief - PaymentInfo Resource Type and its properties */
#define CMDC_HEP_API_ENCODE_PROPERTY_PAYMENT_INFO_OBJECT                        CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PAYMENT_INFO,0)/*!< @brief - OBJECT - Resource Type and its properties*/
#define CMDC_HEP_API_ENCODE_PROPERTY_PAYMENT_INFO_S_PAYMENT_TYPE                CMDC_HEP_API_CREATE_ID(CMDC_HEP_API_ENCODE_OBJECT_ID_PAYMENT_INFO,1)/*!< @brief - STRING - payment type*/

#ifdef __cplusplus
}
/* @} */
#endif

#endif/* _CMDC_HEP_PROPERTY_H */



