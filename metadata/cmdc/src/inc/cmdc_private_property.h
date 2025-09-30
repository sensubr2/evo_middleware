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

#ifndef _CMDC_PRIVATE_PROPERTY_H
#define _CMDC_PRIVATE_PROPERTY_H

/* This file declares private properties that are used in CMDC but are not exposed to clients */


/* Header and Error properties for the OOB Config response */
#define CMDC_API_PROPERTY_OOB_CONFIG_OBJECT_HEADER                    (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OOB_CONFIG_RESPONSE,1))     /** @brief - OBJECT  - HEADER Object */
#define CMDC_API_PROPERTY_OOB_CONFIG_OBJECT_ERROR                     (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_OOB_CONFIG_RESPONSE,2))     /** @brief - OBJECT  - Error Object */


/**  @brief - Header Resource Type and its properties */
#define CMDC_API_PROPERTY_HEADER_OBJECT                             (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_HEADER,0))     /** @brief - OBJECT   - HEADER */
#define CMDC_API_PROPERTY_HEADER_I_TOTAL                            (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_HEADER,1))     /** @brief - INTEGER  - Total */

/**  @brief - Error Resource Type and its properties */
#define CMDC_API_PROPERTY_ERROR_OBJECT                              (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_ERROR,0))     /** @brief - OBJECT  - ERROR */
#define CMDC_API_PROPERTY_ERROR_S_DESCRIPTIONS                      (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_ERROR,1))     /** @brief - STRING  - Descriptions */
#define CMDC_API_PROPERTY_ERROR_S_ID                                (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_ERROR,2))     /** @brief - STRING  - ID */
#define CMDC_API_PROPERTY_ERROR_S_SOURCE                            (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_ERROR,3))     /** @brief - STRING  - Source  */

/* Header and Error properties for the Grid List response */
#define CMDC_API_PROPERTY_GRID_LIST_RESPONSE_OBJECT_HEADER                    (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_GRID_LIST_RESPONSE,1))     /** @brief - OBJECT  - HEADER Object */
#define CMDC_API_PROPERTY_GRID_LIST_RESPONSE_OBJECT_ERROR                     (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_GRID_LIST_RESPONSE,2))     /** @brief - OBJECT  - Error Object */

#define CMDC_API_PROPERTY_RECMND_KEYVAL_RESPONSE_OBJECT_HEADER               (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_RECMND_KEYVAL_RESPONSE,1))     /** @brief - OBJECT  - HEADER Object */
#define CMDC_API_PROPERTY_RECMND_KEYVAL_RESPONSE_OBJECT_ERROR                (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_RECMND_KEYVAL_RESPONSE,2))     /** @brief - OBJECT  - Error Object */

#define CMDC_API_PROPERTY_RECMND_STND_RESPONSE_OBJECT_HEADER                 (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_RECMND_STND_RESPONSE,1))        /** @brief - OBJECT  - HEADER Object */
#define CMDC_API_PROPERTY_RECMND_STND_RESPONSE_OBJECT_ERROR                  (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_RECMND_STND_RESPONSE,2))        /** @brief - OBJECT  - Error Object */

#define CMDC_API_PROPERTY_MULTIWORD_SUGGESTION_OBJECT_HEADER                 (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MULTIWORD_SUGGESTION,1))     /** @brief - OBJECT  - HEADER Object */
#define CMDC_API_PROPERTY_MULTIWORD_SUGGESTION_OBJECT_ERROR                  (CMDC_API_CREATE_ID(CMDC_API_OBJECT_ID_MULTIWORD_SUGGESTION,2))    /** @brief - OBJECT  - Error Object */

#endif /* _CMDC_PRIVATE_PROPERTY_H */





