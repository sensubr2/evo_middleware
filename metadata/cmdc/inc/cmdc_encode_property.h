/*
   Copyright (c) Cisco Video Technologies Limited 2014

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

#ifndef _CMDC_ENCODE_PROPERTY_H
#define _CMDC_ENCODE_PROPERTY_H

#include "cmdc_property.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

typedef void* CMDC_API_Encode_Object_Handle;  /*!< @brief Handle for a CMDC Object */
#define CMDC_API_INVALID_OBJECT_HANDLE NULL   /*!< @brief invalid handle */


#define CMDC_API_ROOT_OBJECT_HANDLE                  0xFFFFFFFFU


/**  @brief - List of Encode Objects in CMDC Client */

/**  @brief - Object ID to be used wherein there are no sub objects for encoding */
#define CMDC_API_ENCODE_OBJECT_ID_ROOT_OBJECT      (100)/*!< @brief - OBJECT ID for Root Object */
#define CMDC_API_ENCODE_OBJECT_ID_CONTENT_RATING   (101)/*!< @brief - OBJECT ID for Content rating object */
#define CMDC_API_ENCODE_OBJECT_ID_LIKE             (102)/*!< @brief - OBJECT ID for Like object */
#define CMDC_API_ENCODE_OBJECT_ID_STAR_RATING      (103)/*!< @brief - OBJECT ID for Star rating object */




/**  @brief - Content rating object */
#define CMDC_API_ENCODE_PROPERTY_CONTENT_RATING_OBJECT              CMDC_API_CREATE_ID(CMDC_API_ENCODE_OBJECT_ID_CONTENT_RATING,0)                  /*!< @brief - OBJECT - Content rating Resource type and its properties */
#define CMDC_API_ENCODE_PROPERTY_CONTENT_RATING_OBJECT_LIKE         CMDC_API_CREATE_ID(CMDC_API_ENCODE_OBJECT_ID_CONTENT_RATING,1)                  /*!< @brief - OBJECT - Like, can have two values true or false, Indicates if the user liked the refered content*/
#define CMDC_API_ENCODE_PROPERTY_CONTENT_RATING_OBJECT_STAR_RATING  CMDC_API_CREATE_ID(CMDC_API_ENCODE_OBJECT_ID_CONTENT_RATING,2)                  /*!< @brief - OBJECT - Provides a star rating of between 1 and 5 stars*/

#define CMDC_API_ENCODE_PROPERTY_LIKE_OBJECT                        CMDC_API_CREATE_ID(CMDC_API_ENCODE_OBJECT_ID_LIKE,0)                            /*!< @brief - OBJECT - Like Resource type and its properties */
#define CMDC_API_ENCODE_PROPERTY_LIKE_B_VALUE                       CMDC_API_CREATE_ID(CMDC_API_ENCODE_OBJECT_ID_LIKE,1)                            /*!< @brief - Boolean - Like, can have two values true or false, Indicates if the user liked the refered content*/

#define CMDC_API_ENCODE_PROPERTY_STAR_RATING_OBJECT                 CMDC_API_CREATE_ID(CMDC_API_ENCODE_OBJECT_ID_STAR_RATING,0) /*!< @brief - OBJECT - Start rating Resource type and its properties */
#define CMDC_API_ENCODE_PROPERTY_STAR_RATING_I_VALUE                CMDC_API_CREATE_ID(CMDC_API_ENCODE_OBJECT_ID_STAR_RATING,1) /*!< @brief - Int - Provides a star rating of between 1 and 5 stars*/


#ifdef __cplusplus
}
/* @} */
#endif

#endif/* _CMDC_ENCODE_PROPERTY_H */



