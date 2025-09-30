/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  CA Generic Interface
*  File Name           :  CaErr.h
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  H for NDS Jupiter N3T009 based error handling
*			           :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*	08.01.96 - v1.0		Initial version.
*
*  $Revision:   1.6  $$Author:   EDWARDSL  $$Date:   Oct 13 2003 11:37:52  $
*
******************************************************************************/
#ifndef CAERR_H
#define CAERR_H

/**************
*  Prototypes *  
**************/

#ifdef CA_DEBUG
void CaAssert(USHORT error_code);
void CaInfo(const char *msg_str, ...);
#else
#define CaAssert(ushort)
#endif 

/**************
*  Defines    *  
**************/

/*Chaing errors*/
#define CA_CHAIN_JUPITER_ERROR                          0x0101

/*Config errors*/
#define CA_CONFIG_JUPITER_READ_REGION_ERROR             0x0201
#define CA_CONFIG_JUPITER_SET_LANG                      0x0202
#define CA_CONFIG_UNKNOWN_LANG                          0x0203
#define CA_CONFIG_JUPITER_GET_LANG_ERROR                0x0204
#define CA_CONFIG_JUPITER_GET_DIAG_ERROR                0x0205
#define CA_CONFIG_UNKNOWN_CARD_TYPE_ERROR               0x0206
#define CA_CONFIG_UNKNOWN_CARD_STATUS_ERROR             0x0207

/*Email errors*/
#define CA_EMAIL_JUPITER_LOCK_EMAIL_ERROR               0x0301
#define CA_EMAIL_JUPITER_UNLOCK_EMAIL_ERROR             0x0302
#define CA_EMAIL_JUPITER_GET_NUM_ERROR                  0x0303
#define CA_EMAIL_JUPITER_GET_EMAIL_ERROR                0x0304
#define CA_EMAIL_JUPITER_GET_EMAIL_TEXT_ERROR           0x0305
#define CA_EMAIL_JUPITER_DELETE_EMAIL_ERROR             0x0306
#define CA_EMAIL_JUPITER_MARK_AS_READ_ERROR             0x0307

/*Message errors*/  
#define CA_MSG_BUFFER_ERROR                             0x0401
#define CA_MSG_MEMORY_ERROR                             0x0402
#define CA_MSG_SLOT_ERROR                               0x0403

/*Os errors*/
#define CA_OS_JUPITER_GET_EVENT_ERROR                   0x0501
#define CA_OS_MEMORY_ERROR                              0x0502
#define CA_OS_NULL_PAYLOAD_ERROR                        0x0503
#define CA_OS_JUPITER_GET_PAYLOAD_ERROR                 0x0504
#define CA_OS_UNKNOWN_EVENT_ERROR                       0x0505
#define CA_OS_POST_ERROR                                0x0506

/*Ppv errors*/
#define CA_PPV_JUPITER_READ_ACCOUNT_SLOT_ERROR          0x0601
#define CA_PPV_SLOT_TYPE_ERROR                          0x0602
#define CA_PPV_INVALID_ACCOUNT_TAG_ERROR                0x0603
#define CA_PPV_INVALID_DESCRIPTOR_TAG                   0x0604    
#define CA_PPV_UNKNOWN_LIMIT_ERROR                      0x0605
#define CA_PPV_UNKNOWN_STREAM_OP_ERROR                  0x0606
#define CA_PPV_UNHANDLED_ENT_TYPE_ERROR                 0x0607
#define CA_PPV_UNKNOWN_COST_TYPE_ERROR                  0x0608
#define CA_PPV_UNKNOWN_DESC_ERROR                       0x0609
#define CA_PPV_CONFIG_DESC_NOT_FOUND_ERROR              0x060a  
#define CA_PPV_EVENT_STATUS_DESCS_NOT_FOUND_ERROR       0x060b
#define CA_PPV_PURCHASE_OPTION_DESC_NOT_FOUND_ERROR     0x060c
#define CA_PPV_PURCHASE_FAILED_DESC_NOT_FOUND_ERROR     0x060d
#define CA_PPV_DECODE_STORE_RECORD_DESC_NOT_FOUND_ERROR 0x060e
#define CA_PPV_CARD_SLOT_UPDATE_DESC_NOT_FOUND_ERROR    0x060f
#define CA_PPV_CREATE_SEM_ERROR                         0x0610
#define CA_PPV_SUB_SET_ERROR                            0x0611
#define CA_PPV_SET_ERROR                                0x0612
#define CA_PPV_UNMATCHED_EVENT_REF_ERROR                0x0613
#define CA_PPV_SEM_PEND_ERROR                           0x0614
#define CA_PPV_SET_SLOT_UNUSED_ERROR                    0x0615
#define CA_PPV_LOCATE_NEXT_OPTION_ERROR                 0x0616
#define CA_PPV_INVALID_OPTION_TAG_ERROR                 0x0617
#define CA_PPV_JUPITER_GET_NUMBER_OPTIONS_ERROR         0x0618
#define CA_PPV_JUPITER_GET_OPTIONS_DATA_ERROR           0x0619  
#define CA_PPV_JUPITER_PURCHASE_ACTION_ERROR            0x061a
#define CA_PPV_BUFFER_ERROR                             0x061b
#define CA_PPV_DATA_EXCHANGE_ERROR                      0x061c
#define CA_PPV_PRICE_TYPE_ACCESS_ERROR                  0x061d
#define CA_PPV_COST_DESC_NUMBER_ERROR                   0x061e
#define CA_PPV_FECM_INCORRECT_STATE                     0x061f
#define CA_PPV_STORE_PAYLOAD_ERROR                      0x0620
#define CA_PPV_GET_STORED_PAYLOAD_ERROR                 0x0621
  
/*User errors*/
#define CA_USER_SUPPORTED_NON_ERROR                     0x0701
#define CA_USER_JUPITER_SET_CURRENT_USER_ERROR          0x0702
#define CA_USER_JUPITER_SET_PIN_ERROR                   0x0703
#define CA_USER_JUPITER_ENABLE_RESTRICTION_ERROR        0x0704
#define CA_USER_JUPITER_DISABLE_RESTRICTION_ERROR       0x0705
#define CA_USER_JUPITER_GET_LOCK_STATUS_ERROR           0x0706
#define CA_USER_JUPITER_GET_LIMIT_VALUE_ERROR           0x0707
#define CA_USER_JUPITER_SET_LIMIT_VALUE_ERROR           0x0708
#define CA_USER_JUPITER_LIMIT_LENGTH_ERROR              0x0709
#define CA_USER_LOG_ON_INVALID_ERROR                    0x070a
#define CA_USER_LOG_OFF_INVALID_ERROR                   0x070b
#define CA_USER_INVALID_USER_ERROR                      0x070c
#define CA_USER_INVALID_PASSWORD_LENGTH_ERROR           0x070d
#define CA_USER_UNKNOWN_LIMIT_TYPE_ERROR                0x070e
#define CA_USER_INVALID_PARENTAL_RATING_ERROR           0x070f 
#define CA_USER_JUPITER_GET_LIMIT_PROPERTIES_ERROR      0x0710
#define CA_USER_JUPITER_LOCK_CARD_ERROR                 0x0711

/*Utility errors*/
#define CA_UTIL_CAPRICE_TO_CURRENCY_ERROR               0x0801
#define CA_UTIL_BUFFER_ERROR                            0x0802
#define CA_UTIL_PRICE_STR_ERROR                         0x0803
#define CA_UTIL_UNITS_TO_PRICE_ERROR                    0x0804
#define CA_UTIL_CREATE_SEM_ERROR                        0x0805

/*PDT errors*/
#define CA_TABLE_LOCK_FECM_ERROR                        0x0901
#define CA_TABLE_LOCK_CURRENCY_ERROR                    0x0902
#define CA_TABLE_ACQUIRE_CURRENCY_ERROR                 0x0903
#define CA_TABLE_ACQUIRE_FECM_ERROR                     0x0904
#define CA_TABLE_ACQUIRE_FECM_TIMEOUT_ERROR             0x0905
#define CA_TABLE_SEMAPHORE_PEND_ERROR                   0x0906
#define CA_TABLE_SEMAPHORE_POST_ERROR                   0x0907
#define CA_TABLE_NO_CURRENCY_TABLE_ERROR                0x0908
#define CA_TABLE_LOCATE_FECM_ERROR                      0x0909
#define CA_TABLE_GET_TOKEN_ERROR                        0x090a
#define CA_TABLE_GET_PRICE_ERROR                        0x090b
#define CA_TABLE_LOCK_PF_ERROR                          0x090c
#define CA_TABLE_NO_PF_TABLE_ERROR                      0x090d


#endif /*CAERR_H*/

