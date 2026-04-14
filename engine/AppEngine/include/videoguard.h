/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  CA Video Guard Module                               *
*  File Name           :  videoGuard.h                                        *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with CA Video Guard               *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.18  $$Author:   pramodk  $$Date:   Jun 13 2007 21:05:24  $ *
*                                                                             *
******************************************************************************/

#ifndef _VIDEOGUARD_H_
#define _VIDEOGUARD_H_

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#define INVALID_COMPONENT_TYPE              (0xFF)

#define MAX_ZIPCODE_STRING_LENGTH         (8)

/* Over ride user CA Restrictions options */
#define BLOCKED_SERVICE_MASK                        (0x01)
#define PARENTAL_SPENDING_LIMIT_MASK        (0x02)
#define TIME_BASED_BLOCK_MASK                      (0x04)

#define EPGE_MAX_ACCOUNT_BALANCE_PACKAGE_NAME (255)

/* Invalid BOUQUET ID */
#define  INVALID_BOUQUET_ID     (0xFFFF)

/* Default region ID to be set to NVRAM_REGION_INFO.region_id
   The NVRAM_REGION_INFO.region id value is used to select proper TOT.
*/
#define INVALID_REGION_ID (0xFF)


/* Invalid info byte */
#define INVALID_INFO_BYTE (0xFF)

/*Card activation status*/
#define CARD_ACTIVATION_STATUS_BIT (1)

/* Invalid network ID */
#define INVALID_NETWORK_ID      (0xFFFF)
/* Application ca msg buffer size */
#define APP_CA_MSG_TEXT_MAX_SIZE               (128)

#define APP_CA_EXTENDED_MSG_TEXT_MAX_SIZE      (303)

/* MAX UNKNOWN CASYSTEM ID's size*/
/*  Value is sync with the core define  MAX_COUNT_UNKNOWN_CASYSID MPEG_DVB.c*/
#define APP_MAX_NUM_OF_UNKNOWN_CA_SYSTEM_ID      (16)

/* It should be defined in the CASM header files */
#define CA_MSG_CLEAR_MODE_NOT_ALLOWED          (0x8)

/* Personal and Region Area block index */
#define CARD_PERSONAL_AREA_A            (0)
#define CARD_PERSONAL_AREA_B            (1)
#define CARD_PERSONAL_AREA_C            (2)
#define CARD_PERSONAL_AREA_D            (3)

/* Personal and Region Area block length */
#define CARD_PERSONAL_AREA_A_SIZE         (32)
#define CARD_PERSONAL_AREA_B_SIZE         (32)
#define CARD_PERSONAL_AREA_SIZE             (32)
/* Maximum number of requests to cache in table,
Here size is taken as 3, since CASM is also maintaining 3 slots*/
#define MAX_NUM_OF_REQUESTS          (5)

/* Invalid Request ID */
#define INVALID_REQUEST_ID          (0)

/* Application ca msg numbers */
#define APP_CA_MSG_CLEAR                            (0)
#define APP_CA_MSG_INSERT_CARD                      (1)
#define APP_CA_MSG_CARD_INVALID                     (2)
#define APP_CA_MSG_SERVICE_BLOCKED                  (4)
#define APP_CA_MSG_INVALID_VIEWING_CA_PACKET        (5)
#define APP_CA_MSG_CARD_NOT_AUTHORISED              (6)
#define APP_CA_MSG_HARDWARE_FAILURE                 (7)
#define APP_CA_MSG_VIEWING_NOT_ALLOWED              (8)
#define APP_CA_MSG_SERVICE_BLACKED_OUT              (9)
#define APP_CA_MSG_SERVICE_EXPIRED                  (10)
#define APP_CA_MSG_SECURITY_PROBLEM                 (11)
#define APP_CA_MSG_NO_ACCOUNT_SLOTS                 (12)
#define APP_CA_MSG_INSUFFICIENT_CREDIT              (13)
#define APP_CA_MSG_WRONG_VIEWING_CARD               (14)
#define APP_CA_MSG_NO_CALLBACK_ABILITY              (15)
#define APP_CA_MSG_USE_NEW_CARD                     (16)
#define APP_CA_MSG_END_OF_PURCHASE_WINDOW           (17)
#define APP_CA_MSG_NO_PPV_CAPABILITY                (18)
#define APP_CA_MSG_OSD_19                           (19)
#define APP_CA_MSG_OSD_20                           (20)
#define APP_CA_MSG_BAD_IPPV_PACKET                  (21)
#define APP_CA_MSG_SPECIAL                          (22)
#define APP_CA_MSG_OSD_23                           (23)
#define APP_CA_MSG_OSD_24                           (24)
#define APP_CA_MSG_WRONG_CARD_TYPE                  (25)
#define APP_CA_MSG_CHAINING_IN_PROGRESS             (26)
#define APP_CA_MSG_OSD_27                           (27)
#define APP_CA_MSG_CARD_INITIALISING                (28)
#define APP_CA_MSG_WAITING_FOR_APROVAL              (29)
#define APP_CA_MSG_TPPV_NOT_AUTHORISED              (31)
#define APP_CA_MSG_OLD_VIEWING_CARD                 (32)
#define APP_CA_MSG_NO_IPPV_PURCHASE_ALLOWED         (33)
#define APP_CA_MSG_DISK_CONFLICT                    (37)
#define APP_CA_MSG_TUNER_CONFLICT                   (38)
#define APP_CA_MSG_THIRD_RECORDING_TUNER_CONFLICT   (39)
#define APP_CA_MSG_VGS_NO_MATCHING_VEMM             (50)
#define APP_CA_MSG_VGS_DNS_ERROR                    (53)
#define APP_CA_MSG_VGS_DHCP_ERROR                   (54)
#define APP_CA_MSG_VGS_HW_ERROR                     (55)
#define APP_CA_MSG_VGS_FIRST_REG_ERROR              (56)
#define APP_CA_MSG_VGS_SECOND_REG_ERROR             (57)
#define APP_CA_MSG_VGS_SENDING_DATA_ERROR           (58)
#define APP_CA_MSG_VGS_UNKNOWN_STB_ERROR            (59)
#define APP_CA_MSG_VGS_UNKNOWN_ERROR                (60)
#define APP_CA_MSG_VGS_FROM_HEADEND_ERROR           (61)
#define APP_CA_MSG_VGS_PUBID_NOT_EXIST_IN_EMMG      (61)
#define APP_CA_MSG_VGS_PUBID_NOT_ACTIVE_IN_EMMG     (62)
#define APP_CA_MSG_VGS_INVALID_DNONCE               (63)
#define APP_CA_MSG_VGS_EMMG_COMM_ERROR              (64)
#define APP_CA_MSG_VGS_NO_VGS_SERVER                (65)
#define APP_CA_MSG_VGS_ERROR_IN_VGS_SERVER          (66)
#define APP_CA_MSG_VGS_INVALID_REQUEST_FORM         (67)
#define APP_CA_MSG_VGS_BAD_SIGNATURE                (68)
#define APP_CA_MSG_VGS_PUBID_NOT_EXIST_IN_VGS       (69)
#define APP_CA_MSG_VGS_NO_MATCHING_VECM             (71) /* originally was 51 */
#define APP_CA_MSG_VGS_NO_HEARTEAT                  (72) /* originally was 52 */
#define APP_CA_MSG_VGS_NO_DATA                      (73)
#define APP_CA_MSG_NO_MASTER_STB_AUTH               (80)
#define APP_CA_MSG_MASTER_STB_NOT_DEFINED           (81)
#define APP_CA_MSG_PARENTAL_RATING_EXCEEDED         (201)
#define APP_CA_MSG_SPENDING_LIMIT_EXCEEDED          (202)
#define APP_CA_MSG_CHANNEL_BLOCKED                  (203)
#define APP_CA_MSG_OFFER_PPV                        (204)
#define APP_CA_MSG_OFFER_FREE_PREVIEW               (205)
#define APP_CA_MSG_OFFER_ISU                        (206)
#define APP_CA_MSG_NO_PURCHASE_INFO                 (207)
#define APP_CA_MSG_CUM_SPENDING_LIMIT_EXCEEDED      (208)
#define APP_CA_MSG_INVALID_FINAL_EXPIRY_DATE        (209)
#define APP_CA_MSG_TIME_BASED_BLOCK                 (210)
#define APP_CA_MSG_INDIVIDUAL_FREE_PREVIEW          (211)

#define APP_CA_MSG_CARD_CHAIN_INITIATING            (215)
#define APP_CA_MSG_CARD_CHAIN_ONE_MOMENT            (216)
#define APP_CA_MSG_CARD_CHAIN_NEED_NEW_CARD         (217)
#define APP_CA_MSG_CARD_CHAIN_NEED_OLD_CARD         (218)
#define APP_CA_MSG_CARD_CHAIN_WRONG_CARD_NEED_NEW   (219)
#define APP_CA_MSG_CARD_CHAIN_WRONG_CARD_NEED_OLD   (220)
#define APP_CA_MSG_CARD_CHAIN_FAILED                (221)
#define APP_CA_MSG_CARD_CHAIN_COMPLETED             (222)
#define APP_CA_MSG_SCROLLING_TEXT_OSD               (252)
#define APP_CA_MSG_OVER_AIR_OSD                     (253)
#define APP_CA_MSG_UNKNOWN_CA_SYSTEM_ID             (100)
#define APP_CA_MSG_UNKNOWN                          (255)

/* DRM viewing errors */
#define APP_VGDRM_LICENSE_STATUS_FLAGS_FLAGS_LOCALIZ_NOT_ALLOWED    (301)
#define APP_VGDRM_LICENSE_STATUS_FLAGS_CONTENT_NOT_ENTITLED         (302)
#define APP_VGDRM_LICENSE_STATUS_FLAGS_ENTITLEMENT_EXPIRED          (303)
#define APP_VGDRM_LICENSE_STATUS_FLAGS_ONLINE_REQUIRED              (304)
#define APP_VGDRM_LICENSE_STATUS_FLAGS_COM_ERROR                    (305)
#define APP_VGDRM_LICENSE_STATUS_FLAGS_SERVER_ERROR                 (306)
#define APP_VGDRM_LICENSE_STATUS_FLAGS_CA_ERROR                     (307)
#define APP_VGDRM_LICENSE_STATUS_FLAGS_PLAYBACK_NOT_ALLOWED         (308)
#define APP_VGDRM_LICENSE_STATUS_FLAGS_DOMAIN_ERROR                 (309)
#define APP_VGDRM_LICENSE_STATUS_FLAGS_INVALID_ENCRYPTION_SCHEME    (310)
#define APP_VGDRM_LICENSE_STATUS_FLAGS_MISSING_SUBLICENSE           (311)
#define APP_VGDRM_LICENSE_STATUS_FLAGS_INVALID_TEMPLATE             (312)
#define APP_VGDRM_LICENSE_STATUS_FLAGS_ACCESS_DENIAL                (313)
#define APP_VGDRM_LICENSE_STATUS_FLAGS_CDN_ERROR                    (314)
#define APP_VGDRM_LICENSE_STATUS_FLAGS_CONCURRENCY_ALERT            (315)
#define APP_VGDRM_LICENSE_STATUS_FLAGS_TEMPLATE_NOT_AVAILABLE       (316)
#define APP_VGDRM_LICENSE_STATUS_FLAGS_SEC_DEVICE_ERROR             (317)
#define APP_VGDRM_LICENSE_STATUS_FLAGS_LAUNCH_SDLL_FAIL             (318)
#define APP_VGDRM_LICENSE_STATUS_FLAGS_MISSING_ACTIVATION_DATA      (319)
#define APP_VGDRM_LICENSE_STATUS_FLAGS_NO_DEVICE_ERROR              (320)

/* DRM errors raised because of CA*/
#define APP_CA_VGDRM_MSG_PARENTAL_RATING_EXCEED                     (500)
#define APP_CA_VGDRM_MSG_SERVICE_NOT_AUTHORISED                     (501)

/* SAC errors */
#define APP_VGDRM_SAC_OK                                (400)
#define APP_VGDRM_SAC_USER_CREDENTIALS_ERROR            (401)
#define APP_VGDRM_SAC_COMMUNICATION_ERROR               (402)
#define APP_VGDRM_SAC_INVALID_CREDENTIALS_ERROR         (403)
#define APP_VGDRM_SAC_SECURITY_ERROR                    (404)
#define APP_VGDRM_SAC_DEVICE_PROBLEM_ERROR              (405)
#define APP_VGDRM_SAC_NUM_OF_DEVICES_EXCEED_ERROR       (406)
#define APP_VGDRM_SAC_SERVER_ERROR                      (407)
#define APP_VGDRM_SAC_SEC_DEVICE_ERROR                  (408)
#define APP_VGDRM_SAC_TIMEOUT_ERROR                     (409)
#define APP_VGDRM_SAC_OUT_OF_RESOURCES                  (410)
#define APP_VGDRM_SAC_SERVER_BUSY                       (411)
#define APP_VGDRM_SAC_CHECK_ACTIVATION                  (412)
#define APP_VGDRM_SAC_DOWN                              (413)
#define APP_VGDRM_SAC_UNKNOWN_ERROR                     (414)

/* Support for OSD by NUMBER, Standard OSDs */
#define STANDARD_OSD_MSG_CLEAR                              (0x00)
#define STANDARD_OSD_MSG_INSERT_CARD                        (0x01)
#define STANDARD_OSD_MSG_CARD_INVALID                       (0x02)
#define STANDARD_OSD_MSG_SERVICE_BLOCKED                    (0x04)
#define STANDARD_OSD_MSG_INVALID_VIEWING_CA_PACKET          (0x05)
#define STANDARD_OSD_MSG_CARD_NOT_AUTHORISED                (0x06)
#define STANDARD_OSD_MSG_HARDWARE_FAILURE                   (0x07)
#define STANDARD_OSD_MSG_VIEWING_NOT_ALLOWED                (0x08)
#define STANDARD_OSD_MSG_SERVICE_BLACKED_OUT                (0x09)
#define STANDARD_OSD_MSG_SERVICE_EXPIRED                    (0x0A) /* 10 */
#define STANDARD_OSD_MSG_SECURITY_PROBLEM                   (0x0B) /* 11 */
#define STANDARD_OSD_MSG_NO_ACCOUNT_SLOTS                   (0x0C) /* 12 */
#define STANDARD_OSD_MSG_INSUFFICIENT_CREDIT                (0x0D) /* 13 */
#define STANDARD_OSD_MSG_WRONG_VIEWING_CARD                 (0x0E) /* 14 */
#define STANDARD_OSD_MSG_NO_CALLBACK_ABILITY                (0x0F) /* 15 */
#define STANDARD_OSD_MSG_USE_NEW_CARD                       (0x10) /* 16 */
#define STANDARD_OSD_MSG_END_OF_PURCHASE_WINDOW             (0x11) /* 17 */
#define STANDARD_OSD_MSG_NO_PPV_CAPABILITY                  (0x12) /* 18 */

#define STANDARD_OSD_MSG_OSD_19                             (0x13) /* 19 */
#define STANDARD_OSD_MSG_OSD_20                             (0x14) /* 20 */
#define STANDARD_OSD_MSG_BAD_IPPV_PACKET                    (0x15) /* 21 */
#define STANDARD_OSD_MSG_SPECIAL                            (0x16) /* 22 */
#define STANDARD_OSD_MSG_OSD_23                             (0x17) /* 23 */
#define	STANDARD_OSD_MSG_OSD_24                             (0x18) /* 24 */

#define STANDARD_OSD_MSG_WRONG_CARD_TYPE                    (0x19) /* 25 */
#define STANDARD_OSD_MSG_CHAINING_IN_PROGRESS               (0x1A) /* 26 */
#define STANDARD_OSD_MSG_OSD_27                             (0x1B) /* 27 */
#define STANDARD_OSD_MSG_PREPARATION_IN_PROGRESS            (0x1C) /* 28 */
#define STANDARD_OSD_MSG_WAITING_FOR_APROVAL                (0x1D) /* 29 */
#define STANDARD_OSD_MSG_OFFER_ISU                          (0x1E) /* 30 */

#define STANDARD_OSD_MSG_UNKNOWN                            (0xFF) /* handling for Unknown error */
#define STANDARD_OSD_MSG_NO_MASTER_STB_AUTH                 (0x50)
#define STANDARD_OSD_MSG_MASTER_STB_NOT_DEFINED             (0x51)

#define STANDARD_OSD_MSG_PROXIMITY_WARNING                  (0x8C) /* 140 */
#define STANDARD_OSD_MSG_PROXIMITY_ERROR                    (0x8D) /* 141 */

/* Application ca msg list size */

#define APP_CA_MSG_MAP_TABLE_SIZE                   (118)

#define EPG_REPORT_BACK_TITLE_NAME_LENGTH (20)

#define MAX_COUNTRY_CODE_LENGTH (3)
/*As the map table macro is uge, Lint compilation is get stuck. To avoid this
  new macro is define when the Lint compilation is start.
  This  is defined in options.lnt file. For project, this define is undefined */
#ifndef ENABLE_LINT_COMPILE
/* Application ca message table (it should go to client CFG files ). The priority number is ignored, as the index of the message is used as its priority. */
#define APP_CA_MSG_MAP_TABLE_VALUE                                                                              \
{                                                                                                               \
    /* CA (OSD) MSG number */                           /*CA message number */                                  \
    { APP_CA_MSG_UNKNOWN,                               (UBYTE *)"APP_CA_MSG_UNKNOWN"                       },  \
    /* EPGE OSD */                                                                                              \
    { APP_CA_MSG_TPPV_NOT_AUTHORISED,                   (UBYTE *)"APP_CA_MSG_TPPV_NOT_AUTHORISED"           },  \
    { APP_CA_MSG_OSD_19,                                (UBYTE *)"APP_CA_MSG_OSD_19"                        },  \
    { APP_CA_MSG_OSD_20,                                (UBYTE *)"APP_CA_MSG_OSD_20"                        },  \
    { APP_CA_MSG_OSD_27,                                (UBYTE *)"APP_CA_MSG_OSD_27"                        },  \
    { APP_CA_MSG_OFFER_FREE_PREVIEW,                    (UBYTE *)"APP_CA_MSG_OFFER_FREE_PREVIEW"            },  \
    { APP_CA_MSG_INDIVIDUAL_FREE_PREVIEW,               (UBYTE *)"APP_CA_MSG_INDIVIDUAL_FREE_PREVIEW"       },  \
    /* EPG OSD */                                                                                               \
    { APP_CA_MSG_THIRD_RECORDING_TUNER_CONFLICT,        (UBYTE *)"APP_CA_MSG_PURCHASE_SUCCESSFUL"           },  \
    { APP_CA_MSG_TUNER_CONFLICT,                        (UBYTE *)"APP_CA_MSG_PURCHASE_SUCCESSFUL"           },  \
    { APP_CA_MSG_DISK_CONFLICT,                         (UBYTE *)"APP_CA_MSG_PURCHASE_SUCCESSFUL"           },  \
    { APP_CA_MSG_OSD_23,                                (UBYTE *)"APP_CA_MSG_PURCHASE_SUCCESSFUL"           },  \
    { APP_CA_MSG_OSD_24,                                (UBYTE *)"APP_CA_MSG_PURCHASE_FAILED"               },  \
    { APP_CA_MSG_NO_PPV_CAPABILITY,                     (UBYTE *)"APP_CA_MSG_NO_PPV_CAPABILITY"             },  \
    { APP_CA_MSG_SERVICE_EXPIRED,                       (UBYTE *)"APP_CA_MSG_SERVICE_EXPIRED"               },  \
    { APP_CA_MSG_HARDWARE_FAILURE,                      (UBYTE *)"APP_CA_MSG_HARDWARE_FAILURE"              },  \
    { APP_CA_MSG_OFFER_ISU,                             (UBYTE *)"APP_CA_MSG_OFFER_ISU"                     },  \
    { APP_CA_MSG_OFFER_PPV,                             (UBYTE *)"APP_CA_MSG_OFFER_PPV"                     },  \
    /* EPGE OSD */                                                                                              \
    { APP_CA_MSG_WAITING_FOR_APROVAL,                   (UBYTE *)"APP_CA_MSG_WAITING_FOR_APROVAL"           },  \
    { APP_CA_MSG_NO_PURCHASE_INFO,                      (UBYTE *)"APP_CA_MSG_NO_PURCHASE_INFO"              },  \
    /* Unknwon CA System ID */                                                                                  \
    { APP_CA_MSG_UNKNOWN_CA_SYSTEM_ID,                  (UBYTE *)"APP_CA_MSG_UNKNOWN_CA_SYSTEM_ID"          },  \
    /*DRM viewing error*/                                                                                       \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_FLAGS_LOCALIZ_NOT_ALLOWED,             (UBYTE *)"APP_VGDRM_LICENSE_STATUS_FLAGS_FLAGS_LOCALIZ_NOT_ALLOWED"},  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_CONTENT_NOT_ENTITLED,                  (UBYTE *)"APP_VGDRM_LICENSE_STATUS_FLAGS_CONTENT_NOT_ENTITLED"     },  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_ENTITLEMENT_EXPIRED,                   (UBYTE *)"APP_VGDRM_LICENSE_STATUS_FLAGS_ENTITLEMENT_EXPIRED"      },  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_ONLINE_REQUIRED,                       (UBYTE *)"APP_VGDRM_LICENSE_STATUS_FLAGS_ONLINE_REQUIRED"          },  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_COM_ERROR,                             (UBYTE *)"APP_VGDRM_LICENSE_STATUS_FLAGS_COM_ERROR"                },  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_SERVER_ERROR,                          (UBYTE *)"APP_VGDRM_LICENSE_STATUS_FLAGS_SERVER_ERROR"             },  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_CA_ERROR,                              (UBYTE *)"APP_VGDRM_LICENSE_STATUS_FLAGS_CA_ERROR"                 },  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_PLAYBACK_NOT_ALLOWED,                  (UBYTE *)"APP_VGDRM_LICENSE_STATUS_FLAGS_PLAYBACK_NOT_ALLOWED"     },  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_DOMAIN_ERROR,                          (UBYTE *)"APP_VGDRM_LICENSE_STATUS_FLAGS_DOMAIN_ERROR"             },  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_INVALID_ENCRYPTION_SCHEME,             (UBYTE *)"APP_VGDRM_LICENSE_STATUS_FLAGS_INVALID_ENCRYPTION_SCHEME"},  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_MISSING_SUBLICENSE,                    (UBYTE *)"APP_VGDRM_LICENSE_STATUS_FLAGS_MISSING_SUBLICENSE"       },  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_INVALID_TEMPLATE,                      (UBYTE *)"APP_VGDRM_LICENSE_STATUS_FLAGS_INVALID_TEMPLATE"         },  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_ACCESS_DENIAL,                         (UBYTE *)"APP_VGDRM_LICENSE_STATUS_FLAGS_ACCESS_DENIAL"            },  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_CDN_ERROR,                             (UBYTE *)"APP_VGDRM_LICENSE_STATUS_FLAGS_CDN_ERROR"                },  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_CONCURRENCY_ALERT,                     (UBYTE *)"APP_VGDRM_LICENSE_STATUS_FLAGS_CONCURRENCY_ALERT"        },  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_TEMPLATE_NOT_AVAILABLE,                (UBYTE *)"APP_VGDRM_LICENSE_STATUS_FLAGS_TEMPLATE_NOT_AVAILABLE"   },  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_SEC_DEVICE_ERROR,                      (UBYTE *)"APP_VGDRM_LICENSE_STATUS_FLAGS_SEC_DEVICE_ERROR"         },  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_LAUNCH_SDLL_FAIL,                      (UBYTE *)"APP_VGDRM_LICENSE_STATUS_FLAGS_LAUNCH_SDLL_FAIL"         },  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_MISSING_ACTIVATION_DATA,               (UBYTE *)"APP_VGDRM_LICENSE_STATUS_FLAGS_MISSING_ACTIVATION_DATA"  },  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_NO_DEVICE_ERROR,                       (UBYTE *)"APP_VGDRM_LICENSE_STATUS_FLAGS_NO_DEVICE_ERROR"          },  \
    /* Purchase/Viewing problem OSD */                                                                          \
    { APP_CA_MSG_VGS_NO_HEARTEAT,                   (UBYTE *)"APP_CA_MSG_VGS_NO_HEARTEAT"                   },  \
    { APP_CA_VGDRM_MSG_SERVICE_NOT_AUTHORISED,      (UBYTE *)"APP_CA_VGDRM_MSG_SERVICE_NOT_AUTHORISED"      },  \
    { APP_CA_MSG_SERVICE_BLOCKED,                   (UBYTE *)"APP_CA_MSG_SERVICE_BLOCKED"                   },  \
    { APP_CA_MSG_BAD_IPPV_PACKET,                   (UBYTE *)"APP_CA_MSG_BAD_IPPV_PACKET"                   },  \
    { APP_CA_MSG_END_OF_PURCHASE_WINDOW,            (UBYTE *)"APP_CA_MSG_END_OF_PURCHASE_WINDOW"            },  \
    { APP_CA_MSG_SPECIAL,                           (UBYTE *)"APP_CA_MSG_MSG_SPECIAL"                       },  \
    { APP_CA_MSG_NO_CALLBACK_ABILITY,               (UBYTE *)"APP_CA_MSG_NO_CALLBACK_ABILITY"               },  \
    { APP_CA_MSG_INSUFFICIENT_CREDIT,               (UBYTE *)"APP_CA_MSG_INSUFFICIENT_CREDIT"               },  \
    { APP_CA_MSG_NO_IPPV_PURCHASE_ALLOWED,          (UBYTE *)"APP_CA_MSG_NO_IPPV_PURCHASE_ALLOWED"          },  \
    { APP_CA_MSG_NO_ACCOUNT_SLOTS,                  (UBYTE *)"APP_CA_MSG_NO_ACCOUNT_SLOTS"                  },  \
    { APP_CA_MSG_SPENDING_LIMIT_EXCEEDED,           (UBYTE *)"APP_CA_MSG_SPENDING_LIMIT_EXCEEDED"           },  \
    { APP_CA_MSG_CUM_SPENDING_LIMIT_EXCEEDED,       (UBYTE *)"APP_CA_MSG_CUM_SPENDING_LIMIT_EXCEEDED"       },  \
    { APP_CA_MSG_SERVICE_BLACKED_OUT,               (UBYTE *)"APP_CA_MSG_SERVICE_BLACKED_OUT"               },  \
    { APP_CA_MSG_MASTER_STB_NOT_DEFINED,            (UBYTE *)"APP_CA_MSG_MASTER_STB_NOT_DEFINED"            },  \
    { APP_CA_MSG_NO_MASTER_STB_AUTH,                (UBYTE *)"APP_CA_MSG_NO_MASTER_STB_AUTH"                },  \
    { APP_CA_MSG_WRONG_VIEWING_CARD,                (UBYTE *)"APP_CA_MSG_WRONG_VIEWING_CARD"                },  \
    { APP_CA_MSG_INVALID_VIEWING_CA_PACKET,         (UBYTE *)"APP_CA_MSG_INVALID_VIEWING_CA_PACKET"         },  \
    { APP_CA_MSG_VGS_NO_DATA,                       (UBYTE *)"APP_CA_MSG_VGS_NO_DATA"                       },  \
    { APP_CA_MSG_VGS_NO_MATCHING_VECM,              (UBYTE *)"APP_CA_MSG_VGS_NO_MATCHING_VECM"              },  \
    { APP_CA_MSG_CARD_NOT_AUTHORISED,               (UBYTE *)"APP_CA_MSG_CARD_NOT_AUTHORISED"               },  \
    { APP_CA_MSG_USE_NEW_CARD,                      (UBYTE *)"APP_CA_MSG_USE_NEW_CARD"                      },  \
    { APP_CA_VGDRM_MSG_PARENTAL_RATING_EXCEED,      (UBYTE *)"APP_CA_VGDRM_MSG_PARENTAL_RATING_EXCEED"      },  \
    { APP_CA_MSG_PARENTAL_RATING_EXCEEDED,          (UBYTE *)"APP_CA_MSG_PARENTAL_RATING_EXCEEDED"          },  \
    { APP_CA_MSG_CHANNEL_BLOCKED,                   (UBYTE *)"APP_CA_MSG_CHANNEL_BLOCKED"                   },  \
    { APP_CA_MSG_TIME_BASED_BLOCK,                  (UBYTE *)"APP_CA_MSG_TIME_BASED_BLOCK"                  },  \
    { APP_CA_MSG_INVALID_FINAL_EXPIRY_DATE,         (UBYTE *)"APP_CA_MSG_INVALID_FINAL_EXPIRY_DATE"         },  \
    { APP_CA_MSG_OLD_VIEWING_CARD,                  (UBYTE *)"APP_CA_MSG_OLD_VIEWING_CARD"                  },  \
    /* EMM OSD */                                                                                               \
    { APP_CA_MSG_VGS_NO_MATCHING_VEMM,              (UBYTE *)"APP_CA_MSG_VGS_NO_MATCHING_VEMM"              },  \
    { APP_CA_MSG_VIEWING_NOT_ALLOWED,               (UBYTE *)"APP_CA_MSG_VIEWING_NOT_ALLOWED"               },  \
    { APP_CA_MSG_OVER_AIR_OSD,                      (UBYTE *)"APP_CA_MSG_OVER_AIR_OSD"                      },  \
    { APP_CA_MSG_SCROLLING_TEXT_OSD,                (UBYTE *)"APP_CA_MSG_SCROLLING_TEXT_OSD"                },  \
    /*SAC errors*/                                                                                              \
    { APP_VGDRM_SAC_USER_CREDENTIALS_ERROR,         (UBYTE *)"APP_VGDRM_SAC_USER_CREDENTIALS_ERROR"         },  \
    { APP_VGDRM_SAC_COMMUNICATION_ERROR,            (UBYTE *)"APP_VGDRM_SAC_COMMUNICATION_ERROR"            },  \
    { APP_VGDRM_SAC_INVALID_CREDENTIALS_ERROR,      (UBYTE *)"APP_VGDRM_SAC_INVALID_CREDENTIALS_ERROR"      },  \
    { APP_VGDRM_SAC_SECURITY_ERROR,                 (UBYTE *)"APP_VGDRM_SAC_SECURITY_ERROR"                 },  \
    { APP_VGDRM_SAC_DEVICE_PROBLEM_ERROR,           (UBYTE *)"APP_VGDRM_SAC_DEVICE_PROBLEM_ERROR"           },  \
    { APP_VGDRM_SAC_NUM_OF_DEVICES_EXCEED_ERROR,    (UBYTE *)"APP_VGDRM_SAC_NUM_OF_DEVICES_EXCEED_ERROR"    },  \
    { APP_VGDRM_SAC_SERVER_ERROR,                   (UBYTE *)"APP_VGDRM_SAC_SERVER_ERROR"                   },  \
    { APP_VGDRM_SAC_SEC_DEVICE_ERROR,               (UBYTE *)"APP_VGDRM_SAC_SEC_DEVICE_ERROR"               },  \
    { APP_VGDRM_SAC_TIMEOUT_ERROR,                  (UBYTE *)"APP_VGDRM_SAC_TIMEOUT_ERROR"                  },  \
    { APP_VGDRM_SAC_OUT_OF_RESOURCES,               (UBYTE *)"APP_VGDRM_SAC_OUT_OF_RESOURCES"               },  \
    { APP_VGDRM_SAC_SERVER_BUSY,                    (UBYTE *)"APP_VGDRM_SAC_SERVER_BUSY"                    },  \
    { APP_VGDRM_SAC_CHECK_ACTIVATION,               (UBYTE *)"APP_VGDRM_SAC_CHECK_ACTIVATION"               },  \
    { APP_VGDRM_SAC_DOWN,                           (UBYTE *)"APP_VGDRM_SAC_DOWN"                           },  \
    { APP_VGDRM_SAC_UNKNOWN_ERROR,                  (UBYTE *)"APP_VGDRM_SAC_UNKNOWN_ERROR"                  },  \
    /* VGS OSD */                                                                                               \
    {APP_CA_MSG_VGS_PUBID_NOT_EXIST_IN_VGS,         (UBYTE *)"APP_CA_MSG_VGS_PUBID_NOT_EXIST_IN_VGS"        },  \
    {APP_CA_MSG_VGS_BAD_SIGNATURE,                  (UBYTE *)"APP_CA_MSG_VGS_BAD_SIGNATURE"                 },  \
    {APP_CA_MSG_VGS_INVALID_REQUEST_FORM,           (UBYTE *)"APP_CA_MSG_VGS_INVALID_REQUEST_FORM"          },  \
    {APP_CA_MSG_VGS_ERROR_IN_VGS_SERVER,            (UBYTE *)"APP_CA_MSG_VGS_ERROR_IN_VGS_SERVER"           },  \
    {APP_CA_MSG_VGS_NO_VGS_SERVER,                  (UBYTE *)"APP_CA_MSG_VGS_NO_VGS_SERVER"                 },  \
    {APP_CA_MSG_VGS_INVALID_DNONCE,                 (UBYTE *)"APP_CA_MSG_VGS_INVALID_DNONCE"                },  \
    {APP_CA_MSG_VGS_EMMG_COMM_ERROR,                (UBYTE *)"APP_CA_MSG_VGS_EMMG_COMM_ERROR"               },  \
    {APP_CA_MSG_VGS_PUBID_NOT_ACTIVE_IN_EMMG,       (UBYTE *)"APP_CA_MSG_VGS_PUBID_NOT_ACTIVE_IN_EMMG"      },  \
    {APP_CA_MSG_VGS_PUBID_NOT_EXIST_IN_EMMG,        (UBYTE *)"APP_CA_MSG_VGS_PUBID_NOT_EXIST_IN_EMMG"       },  \
    {APP_CA_MSG_VGS_FROM_HEADEND_ERROR,             (UBYTE *)"APP_CA_MSG_VGS_FROM_HEADEND_ERROR"            },  \
    {APP_CA_MSG_VGS_UNKNOWN_ERROR,                  (UBYTE *)"APP_CA_MSG_VGS_UNKNOWN_ERROR"                 },  \
    {APP_CA_MSG_VGS_UNKNOWN_STB_ERROR,              (UBYTE *)"APP_CA_MSG_VGS_UNKNOWN_STB_ERROR"             },  \
    {APP_CA_MSG_VGS_SENDING_DATA_ERROR,             (UBYTE *)"APP_CA_MSG_VGS_SENDING_DATA_ERROR"            },  \
    {APP_CA_MSG_VGS_SECOND_REG_ERROR,               (UBYTE *)"APP_CA_MSG_VGS_SECOND_REG_ERROR"              },  \
    {APP_CA_MSG_VGS_FIRST_REG_ERROR,                (UBYTE *)"APP_CA_MSG_VGS_FIRST_REG_ERROR"               },  \
    {APP_CA_MSG_VGS_HW_ERROR,                       (UBYTE *)"APP_CA_MSG_VGS_HW_ERROR"                      },  \
    {APP_CA_MSG_VGS_DHCP_ERROR,                     (UBYTE *)"APP_CA_MSG_VGS_DHCP_ERROR"                    },  \
    {APP_CA_MSG_VGS_DNS_ERROR,                      (UBYTE *)"APP_CA_MSG_VGS_DNS_ERROR"                     },  \
    /* CARD OSD */                                                                                              \
    { APP_CA_MSG_CARD_CHAIN_COMPLETED,              (UBYTE *)"APP_CA_MSG_CARD_CHAIN_COMPLETED"              },  \
    { APP_CA_MSG_CARD_CHAIN_FAILED,                 (UBYTE *)"APP_CA_MSG_CARD_CHAIN_FAILED"                 },  \
    { APP_CA_MSG_CARD_CHAIN_WRONG_CARD_NEED_OLD,    (UBYTE *)"APP_CA_MSG_CARD_CHAIN_WRONG_CARD_NEED_OLD"    },  \
    { APP_CA_MSG_CARD_CHAIN_WRONG_CARD_NEED_NEW,    (UBYTE *)"APP_CA_MSG_CARD_CHAIN_WRONG_CARD_NEED_NEW"    },  \
    { APP_CA_MSG_CARD_CHAIN_NEED_OLD_CARD,          (UBYTE *)"APP_CA_MSG_CARD_CHAIN_NEED_OLD_CARD"          },  \
    { APP_CA_MSG_CARD_CHAIN_NEED_NEW_CARD,          (UBYTE *)"APP_CA_MSG_CARD_CHAIN_NEED_NEW_CARD"          },  \
    { APP_CA_MSG_CARD_CHAIN_ONE_MOMENT,             (UBYTE *)"APP_CA_MSG_CARD_CHAIN_ONE_MOMENT"             },  \
    { APP_CA_MSG_CARD_CHAIN_INITIATING,             (UBYTE *)"APP_CA_MSG_CARD_CHAIN_INITIATING"             },  \
    { APP_CA_MSG_WRONG_CARD_TYPE,                   (UBYTE *)"APP_CA_MSG_MSG_WRONG_CARD_TYPE"               },  \
    { APP_CA_MSG_CARD_INITIALISING,                 (UBYTE *)"APP_CA_MSG_CARD_INITIALISING"                 },  \
    { APP_CA_MSG_CARD_INVALID,                      (UBYTE *)"APP_CA_MSG_CARD_INVALID"                      },  \
    { APP_CA_MSG_SECURITY_PROBLEM ,                 (UBYTE *)"APP_CA_MSG_SECURITY_PROBLEM"                  },  \
    { APP_CA_MSG_CHAINING_IN_PROGRESS,              (UBYTE *)"APP_CA_MSG_CHAINING_IN_PROGRESS"              },  \
    { APP_CA_MSG_INSERT_CARD,                       (UBYTE *)"APP_CA_MSG_INSERT_CARD"                       },  \
    { APP_CA_MSG_CLEAR,                             (UBYTE *)"APP_CA_MSG_CLEAR"                             }  \
}
#else
#define APP_CA_MSG_MAP_TABLE_VALUE                                         \
{                                                                          \
    /* CA (OSD) MSG number */                       /*CA message number */ \
    { APP_CA_MSG_UNKNOWN,                                   (UBYTE *)""},  \
    /* EPGE OSD */                                                         \
    { APP_CA_MSG_TPPV_NOT_AUTHORISED,                       (UBYTE *)""},  \
    { APP_CA_MSG_OSD_19,                                    (UBYTE *)""},  \
    { APP_CA_MSG_OSD_20,                                    (UBYTE *)""},  \
    { APP_CA_MSG_OSD_27,                                    (UBYTE *)""},  \
    { APP_CA_MSG_OFFER_FREE_PREVIEW,                        (UBYTE *)""},  \
    { APP_CA_MSG_INDIVIDUAL_FREE_PREVIEW,                   (UBYTE *)""},  \
    /* EPG OSD */                                                          \
    { APP_CA_MSG_THIRD_RECORDING_TUNER_CONFLICT,            (UBYTE *)""},  \
    { APP_CA_MSG_TUNER_CONFLICT,                            (UBYTE *)""},  \
    { APP_CA_MSG_DISK_CONFLICT,                             (UBYTE *)""},  \
    { APP_CA_MSG_OSD_23,                                    (UBYTE *)""},  \
    { APP_CA_MSG_OSD_24,                                    (UBYTE *)""},  \
    { APP_CA_MSG_NO_PPV_CAPABILITY,                         (UBYTE *)""},  \
    { APP_CA_MSG_SERVICE_EXPIRED,                           (UBYTE *)""},  \
    { APP_CA_MSG_HARDWARE_FAILURE,                          (UBYTE *)""},  \
    { APP_CA_MSG_OFFER_ISU,                                 (UBYTE *)""},  \
    { APP_CA_MSG_OFFER_PPV,                                 (UBYTE *)""},  \
    /* EPGE OSD */                                                         \
    { APP_CA_MSG_WAITING_FOR_APROVAL,                       (UBYTE *)""},  \
    { APP_CA_MSG_NO_PURCHASE_INFO,                          (UBYTE *)""},  \
    /* Unknwon CA System ID */                                             \
    { APP_CA_MSG_UNKNOWN_CA_SYSTEM_ID,                      (UBYTE *)""},  \
    /* DRM OSDs*/                                                          \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_FLAGS_LOCALIZ_NOT_ALLOWED, (UBYTE *)""},  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_CONTENT_NOT_ENTITLED,      (UBYTE *)""},  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_ENTITLEMENT_EXPIRED,       (UBYTE *)""},  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_ONLINE_REQUIRED,           (UBYTE *)""},  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_COM_ERROR,                 (UBYTE *)""},  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_SERVER_ERROR,              (UBYTE *)""},  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_CA_ERROR,                  (UBYTE *)""},  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_PLAYBACK_NOT_ALLOWED,      (UBYTE *)""},  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_DOMAIN_ERROR,              (UBYTE *)""},  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_INVALID_ENCRYPTION_SCHEME, (UBYTE *)""},  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_MISSING_SUBLICENSE,        (UBYTE *)""},  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_INVALID_TEMPLATE,          (UBYTE *)""},  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_ACCESS_DENIAL,             (UBYTE *)""},  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_CDN_ERROR,                 (UBYTE *)""},  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_CONCURRENCY_ALERT,         (UBYTE *)""},  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_TEMPLATE_NOT_AVAILABLE,    (UBYTE *)""},  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_SEC_DEVICE_ERROR,          (UBYTE *)""},  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_LAUNCH_SDLL_FAIL,          (UBYTE *)""},  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_MISSING_ACTIVATION_DATA,   (UBYTE *)""},  \
    { APP_VGDRM_LICENSE_STATUS_FLAGS_NO_DEVICE_ERROR,           (UBYTE *)""},  \
    /* Purchase/Viewing problem OSD */                                 \
    {APP_CA_MSG_VGS_NO_HEARTEAT,                        (UBYTE *)""},  \
    { APP_CA_VGDRM_MSG_SERVICE_NOT_AUTHORISED,          (UBYTE *)""},  \
    { APP_CA_MSG_SERVICE_BLOCKED,                       (UBYTE *)""},  \
    { APP_CA_MSG_BAD_IPPV_PACKET,                       (UBYTE *)""},  \
    { APP_CA_MSG_END_OF_PURCHASE_WINDOW,                (UBYTE *)""},  \
    { APP_CA_MSG_SPECIAL,                               (UBYTE *)""},  \
    { APP_CA_MSG_NO_CALLBACK_ABILITY,                   (UBYTE *)""},  \
    { APP_CA_MSG_INSUFFICIENT_CREDIT,                   (UBYTE *)""},  \
    { APP_CA_MSG_NO_IPPV_PURCHASE_ALLOWED,              (UBYTE *)""},  \
    { APP_CA_MSG_NO_ACCOUNT_SLOTS,                      (UBYTE *)""},  \
    { APP_CA_MSG_SPENDING_LIMIT_EXCEEDED,               (UBYTE *)""},  \
    { APP_CA_MSG_CUM_SPENDING_LIMIT_EXCEEDED,           (UBYTE *)""},  \
    { APP_CA_MSG_SERVICE_BLACKED_OUT,                   (UBYTE *)""},  \
    { APP_CA_MSG_MASTER_STB_NOT_DEFINED,                (UBYTE *)""},  \
    { APP_CA_MSG_NO_MASTER_STB_AUTH,                    (UBYTE *)""},  \
    { APP_CA_MSG_WRONG_VIEWING_CARD,                    (UBYTE *)""},  \
    { APP_CA_MSG_INVALID_VIEWING_CA_PACKET,             (UBYTE *)""},  \
    { APP_CA_MSG_VGS_NO_DATA,                           (UBYTE *)""},  \
    {APP_CA_MSG_VGS_NO_MATCHING_VECM,                   (UBYTE *)""},  \
    { APP_CA_MSG_CARD_NOT_AUTHORISED,                   (UBYTE *)""},  \
    { APP_CA_MSG_USE_NEW_CARD,                          (UBYTE *)""},  \
    { APP_CA_VGDRM_MSG_PARENTAL_RATING_EXCEED,          (UBYTE *)""},  \
    { APP_CA_MSG_PARENTAL_RATING_EXCEEDED,              (UBYTE *)""},  \
    { APP_CA_MSG_CHANNEL_BLOCKED,                       (UBYTE *)""},  \
    { APP_CA_MSG_TIME_BASED_BLOCK,                      (UBYTE *)""},  \
    { APP_CA_MSG_INVALID_FINAL_EXPIRY_DATE,             (UBYTE *)""},  \
    { APP_CA_MSG_OLD_VIEWING_CARD,                      (UBYTE *)""},  \
    /* EMM OSD */                                                      \
    {APP_CA_MSG_VGS_NO_MATCHING_VEMM,                   (UBYTE *)""},  \
    { APP_CA_MSG_VIEWING_NOT_ALLOWED,                   (UBYTE *)""},  \
    { APP_CA_MSG_OVER_AIR_OSD,                          (UBYTE *)""},  \
    { APP_CA_MSG_SCROLLING_TEXT_OSD,                    (UBYTE *)""},  \
    /* SAC OSDs*/                                                      \
    { APP_VGDRM_SAC_USER_CREDENTIALS_ERROR,             (UBYTE *)""},  \
    { APP_VGDRM_SAC_COMMUNICATION_ERROR,                (UBYTE *)""},  \
    { APP_VGDRM_SAC_INVALID_CREDENTIALS_ERROR,          (UBYTE *)""},  \
    { APP_VGDRM_SAC_SECURITY_ERROR,                     (UBYTE *)""},  \
    { APP_VGDRM_SAC_DEVICE_PROBLEM_ERROR,               (UBYTE *)""},  \
    { APP_VGDRM_SAC_NUM_OF_DEVICES_EXCEED_ERROR,        (UBYTE *)""},  \
    { APP_VGDRM_SAC_SERVER_ERROR,                       (UBYTE *)""},  \
    { APP_VGDRM_SAC_SEC_DEVICE_ERROR,                   (UBYTE *)""},  \
    { APP_VGDRM_SAC_TIMEOUT_ERROR,                      (UBYTE *)""},  \
    { APP_VGDRM_SAC_OUT_OF_RESOURCES,                   (UBYTE *)""},  \
    { APP_VGDRM_SAC_SERVER_BUSY,                        (UBYTE *)""},  \
    { APP_VGDRM_SAC_CHECK_ACTIVATION,                   (UBYTE *)""},  \
    { APP_VGDRM_SAC_DOWN,                               (UBYTE *)""},  \
    { APP_VGDRM_SAC_UNKNOWN_ERROR,                      (UBYTE *)""},  \
    {APP_CA_MSG_VGS_PUBID_NOT_EXIST_IN_VGS,             (UBYTE *)""},  \
    {APP_CA_MSG_VGS_BAD_SIGNATURE,                      (UBYTE *)""},  \
    {APP_CA_MSG_VGS_INVALID_REQUEST_FORM,               (UBYTE *)""},  \
    {APP_CA_MSG_VGS_ERROR_IN_VGS_SERVER,                (UBYTE *)""},  \
    {APP_CA_MSG_VGS_NO_VGS_SERVER,                      (UBYTE *)""},  \
    {APP_CA_MSG_VGS_INVALID_DNONCE,                     (UBYTE *)""},  \
    {APP_CA_MSG_VGS_EMMG_COMM_ERROR,                    (UBYTE *)""},  \
    {APP_CA_MSG_VGS_PUBID_NOT_ACTIVE_IN_EMMG,           (UBYTE *)""},  \
    {APP_CA_MSG_VGS_PUBID_NOT_EXIST_IN_EMMG,            (UBYTE *)""},  \
    {APP_CA_MSG_VGS_FROM_HEADEND_ERROR,                 (UBYTE *)""},  \
    {APP_CA_MSG_VGS_UNKNOWN_ERROR,                      (UBYTE *)""},  \
    {APP_CA_MSG_VGS_UNKNOWN_STB_ERROR,                  (UBYTE *)""},  \
    {APP_CA_MSG_VGS_SENDING_DATA_ERROR,                 (UBYTE *)""},  \
    {APP_CA_MSG_VGS_SECOND_REG_ERROR,                   (UBYTE *)""},  \
    {APP_CA_MSG_VGS_FIRST_REG_ERROR,                    (UBYTE *)""},  \
    {APP_CA_MSG_VGS_HW_ERROR,                           (UBYTE *)""},  \
    {APP_CA_MSG_VGS_DHCP_ERROR,                         (UBYTE *)""},  \
    {APP_CA_MSG_VGS_DNS_ERROR,                          (UBYTE *)""},  \
    /* CARD OSD */                                                     \
    { APP_CA_MSG_CARD_CHAIN_COMPLETED,                  (UBYTE *)""},  \
    { APP_CA_MSG_CARD_CHAIN_FAILED,                     (UBYTE *)""},  \
    { APP_CA_MSG_CARD_CHAIN_WRONG_CARD_NEED_OLD,        (UBYTE *)""},  \
    { APP_CA_MSG_CARD_CHAIN_WRONG_CARD_NEED_NEW,        (UBYTE *)""},  \
    { APP_CA_MSG_CARD_CHAIN_NEED_OLD_CARD,              (UBYTE *)""},  \
    { APP_CA_MSG_CARD_CHAIN_NEED_NEW_CARD,              (UBYTE *)""},  \
    { APP_CA_MSG_CARD_CHAIN_ONE_MOMENT,                 (UBYTE *)""},  \
    { APP_CA_MSG_CARD_CHAIN_INITIATING,                 (UBYTE *)""},  \
    { APP_CA_MSG_WRONG_CARD_TYPE,                       (UBYTE *)""},  \
    { APP_CA_MSG_CARD_INITIALISING,                     (UBYTE *)""},  \
    { APP_CA_MSG_CARD_INVALID,                          (UBYTE *)""},  \
    { APP_CA_MSG_SECURITY_PROBLEM ,                     (UBYTE *)""},  \
    { APP_CA_MSG_CHAINING_IN_PROGRESS,                  (UBYTE *)""},  \
    { APP_CA_MSG_INSERT_CARD,                           (UBYTE *)""},  \
    { APP_CA_MSG_CLEAR,                                 (UBYTE *)""}  \
}
#endif
/* Various ca message tables size */
#define CARD_CA_MSG_MAP_TABLE_SIZE              (25)
#define CA_DISPLAY_CA_MSG_MAP_TABLE_SIZE        (36)
#define DRM_VIEWING_PROBLEM_DRM_MSG_MAP_TABLE_SIZE       (24)
#define CA_VIEWING_PROBLEM_CA_MSG_MAP_TABLE_SIZE         (27)
#define CA_PURCHASE_PROBLEM_CA_MSG_MAP_TABLE_SIZE        (23)
#define CA_PROBLEM_VIEWING_PROBLEM_SIZE         (1)  /* Num of ULONG's*/
#define DRM_PROBLEM_VIEWING_PROBLEM_SIZE            (1)  /* Num of ULONG's*/
#define SAC_MSG_MAP_TABLE_SIZE (15)

/*Viewing problem is an array of words. WORD_0 defines 0th index of
viewing problem array*/
#define VIEWING_PROBLEM_WORD_0 (0)

/* Card problem ca msg map table value */
#define CARD_CA_MSG_MAP_TABLE_VALUE                                                     \
{                                                                                       \
    /* PL_CA_CARD_STATUS */             /* Application ca osd message number */         \
    {CA_CARD_REMOVED,                   APP_CA_MSG_INSERT_CARD                   },     \
    {CA_CARD_READY,                     APP_CA_MSG_CLEAR                         },     \
    {CA_CARD_FAILURE,                   APP_CA_MSG_CARD_INVALID                  },     \
    {CA_CARD_INVALID,                   APP_CA_MSG_WRONG_CARD_TYPE               },     \
    {CA_CARD_CLOSED,                    APP_CA_MSG_SECURITY_PROBLEM              },     \
    {CA_CARD_IN_TRANSITION,             APP_CA_MSG_CHAINING_IN_PROGRESS          },     \
    {CA_CARD_INSERTED,                  APP_CA_MSG_CARD_INITIALISING             },      \
    {CA_VGS_DNS_ERROR,                  APP_CA_MSG_VGS_DNS_ERROR                 },     \
    {CA_VGS_DHCP_ERROR,                 APP_CA_MSG_VGS_DHCP_ERROR                },     \
    {CA_VGS_HW_ERROR,                   APP_CA_MSG_VGS_HW_ERROR                  },     \
    {CA_VGS_FIRST_REG_ERROR,            APP_CA_MSG_VGS_FIRST_REG_ERROR           },     \
    {CA_VGS_SECOND_REG_ERROR,           APP_CA_MSG_VGS_SECOND_REG_ERROR          },     \
    {CA_VGS_SENDING_DATA_ERROR,         APP_CA_MSG_VGS_SENDING_DATA_ERROR        },     \
    {CA_VGS_UNKNOWN_STB_ERROR,          APP_CA_MSG_VGS_UNKNOWN_STB_ERROR         },     \
    {CA_VGS_PUBID_NOT_EXIST_IN_EMMG,    APP_CA_MSG_VGS_PUBID_NOT_EXIST_IN_EMMG   },     \
    {CA_VGS_PUBID_NOT_ACTIVE_IN_EMMG,   APP_CA_MSG_VGS_PUBID_NOT_ACTIVE_IN_EMMG  },     \
    {CA_VGS_EMMG_COMM_ERROR,            APP_CA_MSG_VGS_EMMG_COMM_ERROR           },     \
	{CA_VGS_INVALID_DNONCE,             APP_CA_MSG_VGS_INVALID_DNONCE            },     \
    {CA_VGS_NO_VGS_SERVER,              APP_CA_MSG_VGS_NO_VGS_SERVER             },     \
    {CA_VGS_ERROR_IN_VGS_SERVER,        APP_CA_MSG_VGS_ERROR_IN_VGS_SERVER       },     \
    {CA_VGS_INVALID_REQUEST_FORMAT,    	APP_CA_MSG_VGS_INVALID_REQUEST_FORM      },     \
    {CA_VGS_BAD_SIGNATURE,              APP_CA_MSG_VGS_BAD_SIGNATURE             },     \
    {CA_VGS_PUBID_NOT_EXIST_IN_VGS,     APP_CA_MSG_VGS_PUBID_NOT_EXIST_IN_VGS    },     \
    {CA_VGS_SERVER_BUSY,                APP_CA_MSG_VGS_FROM_HEADEND_ERROR        },     \
    {CA_VGS_PUBID_DELETED,              APP_CA_MSG_VGS_FROM_HEADEND_ERROR        }      \
}

/* SAC problem ca msg map table value */
#define SAC_MSG_MAP_TABLE_VALUE                                                     \
{                                                                                       \
    /* PL_VGDRM_SAC_STATUS */                          /* Application ca osd message number */      \
    {VGDRM_SAC_STATUS_OK,                              APP_CA_MSG_CLEAR                          }, \
    {VGDRM_SAC_STATUS_USER_CREDENTIALS_ERROR,          APP_VGDRM_SAC_USER_CREDENTIALS_ERROR      }, \
    {VGDRM_SAC_STATUS_COMMUNICATION_ERROR,             APP_VGDRM_SAC_COMMUNICATION_ERROR         }, \
    {VGDRM_SAC_STATUS_INVALID_CREDENTIALS_ERROR,       APP_VGDRM_SAC_INVALID_CREDENTIALS_ERROR   }, \
    {VGDRM_SAC_STATUS_SECURITY_ERROR,                  APP_VGDRM_SAC_SECURITY_ERROR              }, \
    {VGDRM_SAC_STATUS_DEVICE_PROBLEM_ERROR,            APP_VGDRM_SAC_DEVICE_PROBLEM_ERROR        }, \
    {VGDRM_SAC_STATUS_NUM_OF_DEVICES_EXCEED_ERROR,     APP_VGDRM_SAC_NUM_OF_DEVICES_EXCEED_ERROR }, \
    {VGDRM_SAC_STATUS_SERVER_ERROR,                    APP_VGDRM_SAC_SERVER_ERROR                }, \
    {VGDRM_SAC_STATUS_SEC_DEVICE_ERROR,                APP_VGDRM_SAC_SEC_DEVICE_ERROR            }, \
    {VGDRM_SAC_STATUS_TIMEOUT_ERROR,                   APP_VGDRM_SAC_TIMEOUT_ERROR               }, \
    {VGDRM_SAC_STATUS_OUT_OF_RESOURCES,                APP_VGDRM_SAC_OUT_OF_RESOURCES            }, \
    {VGDRM_SAC_STATUS_SERVER_BUSY,                     APP_VGDRM_SAC_SERVER_BUSY                 }, \
    {VGDRM_SAC_STATUS_CHECK_ACTIVATION,                APP_VGDRM_SAC_CHECK_ACTIVATION            }, \
    {VGDRM_SAC_STATUS_DOWN,                            APP_VGDRM_SAC_DOWN                        }, \
    {VGDRM_SAC_STATUS_UNKNOWN_ERROR,                   APP_VGDRM_SAC_UNKNOWN_ERROR               }  \
}

/* CA display ca msg map table value */
#define CA_DISPLAY_CA_MSG_MAP_TABLE_VALUE                                              \
{                                                                                      \
    /* PL_CA_OSD_MSG */                 /* Application ca osd message number */        \
    {CA_MSG_CLEAR_SCREEN,                               APP_CA_MSG_CLEAR                            }, \
    {CA_MSG_CLEAR_MODE_NOT_ALLOWED,                     APP_CA_MSG_VIEWING_NOT_ALLOWED              }, \
    {CA_MSG_OVER_AIR_OSD,                               APP_CA_MSG_OVER_AIR_OSD                     }, \
    {CA_MSG_SCROLLING_TEXT_OSD,                         APP_CA_MSG_SCROLLING_TEXT_OSD               }, \
    {STANDARD_OSD_MSG_INSERT_CARD,                      APP_CA_MSG_INSERT_CARD                      }, \
    {STANDARD_OSD_MSG_PREPARATION_IN_PROGRESS,          APP_CA_MSG_CARD_INITIALISING                }, \
    {STANDARD_OSD_MSG_SECURITY_PROBLEM,                 APP_CA_MSG_SECURITY_PROBLEM                 }, \
    {STANDARD_OSD_MSG_CARD_INVALID,                     APP_CA_MSG_CARD_INVALID                     }, \
    {STANDARD_OSD_MSG_CHAINING_IN_PROGRESS,             APP_CA_MSG_CHAINING_IN_PROGRESS             }, \
    {STANDARD_OSD_MSG_USE_NEW_CARD,                     APP_CA_MSG_USE_NEW_CARD                     }, \
    {STANDARD_OSD_MSG_CARD_NOT_AUTHORISED,              APP_CA_MSG_CARD_NOT_AUTHORISED              }, \
    {STANDARD_OSD_MSG_WRONG_VIEWING_CARD,               APP_CA_MSG_WRONG_VIEWING_CARD               }, \
    {STANDARD_OSD_MSG_WRONG_CARD_TYPE,                  APP_CA_MSG_WRONG_CARD_TYPE                  }, \
    {STANDARD_OSD_MSG_NO_MASTER_STB_AUTH,               APP_CA_MSG_NO_MASTER_STB_AUTH               }, \
    {STANDARD_OSD_MSG_MASTER_STB_NOT_DEFINED,           APP_CA_MSG_MASTER_STB_NOT_DEFINED           }, \
    {STANDARD_OSD_MSG_SERVICE_BLACKED_OUT,              APP_CA_MSG_SERVICE_BLACKED_OUT              }, \
    {STANDARD_OSD_MSG_SERVICE_BLOCKED,                  APP_CA_MSG_SERVICE_BLOCKED                  }, \
    {STANDARD_OSD_MSG_NO_ACCOUNT_SLOTS,                 APP_CA_MSG_NO_ACCOUNT_SLOTS                 }, \
    {STANDARD_OSD_MSG_NO_CALLBACK_ABILITY,              APP_CA_MSG_NO_CALLBACK_ABILITY              }, \
    {STANDARD_OSD_MSG_INSUFFICIENT_CREDIT,              APP_CA_MSG_INSUFFICIENT_CREDIT              }, \
    {STANDARD_OSD_MSG_SPECIAL,                          APP_CA_MSG_SPECIAL                          }, \
    {STANDARD_OSD_MSG_END_OF_PURCHASE_WINDOW,           APP_CA_MSG_END_OF_PURCHASE_WINDOW           }, \
    {STANDARD_OSD_MSG_BAD_IPPV_PACKET,                  APP_CA_MSG_BAD_IPPV_PACKET                  }, \
    {STANDARD_OSD_MSG_INVALID_VIEWING_CA_PACKET,        APP_CA_MSG_INVALID_VIEWING_CA_PACKET        }, \
    {STANDARD_OSD_MSG_OSD_27,                           APP_CA_MSG_OSD_27                           }, \
    {STANDARD_OSD_MSG_OFFER_ISU,                        APP_CA_MSG_OFFER_ISU                        }, \
    {STANDARD_OSD_MSG_HARDWARE_FAILURE,                 APP_CA_MSG_HARDWARE_FAILURE                 }, \
    {STANDARD_OSD_MSG_VIEWING_NOT_ALLOWED,              APP_CA_MSG_VIEWING_NOT_ALLOWED              }, \
    {STANDARD_OSD_MSG_SERVICE_EXPIRED,                  APP_CA_MSG_SERVICE_EXPIRED                  }, \
    {STANDARD_OSD_MSG_NO_PPV_CAPABILITY,                APP_CA_MSG_NO_PPV_CAPABILITY                }, \
    {STANDARD_OSD_MSG_WAITING_FOR_APROVAL,              APP_CA_MSG_WAITING_FOR_APROVAL              }, \
    {STANDARD_OSD_MSG_OSD_23,                           APP_CA_MSG_OSD_23                           }, \
    {STANDARD_OSD_MSG_OSD_24,                           APP_CA_MSG_OSD_24                           }, \
    {STANDARD_OSD_MSG_OSD_19,                           APP_CA_MSG_OSD_19                           }, \
    {STANDARD_OSD_MSG_OSD_20,                           APP_CA_MSG_OSD_20                           }, \
    {STANDARD_OSD_MSG_UNKNOWN,                          APP_CA_MSG_UNKNOWN                          } \
}

typedef enum _EPGE_CADRM_MSG{
    EPGE_CADRM_MSG_READY                       = CADRM_LICENSE_STATUS_FLAGS_READY,
    EPGE_CADRM_MSG_LOCALIZ_NOT_ALLOWED         = CADRM_LICENSE_STATUS_FLAGS_FLAGS_LOCALIZ_NOT_ALLOWED,
    EPGE_CADRM_MSG_CONTENT_NOT_ENTITLED        = CADRM_LICENSE_STATUS_FLAGS_CONTENT_NOT_ENTITLED,
    EPGE_CADRM_MSG_ENTITLEMENT_EXPIRED         = CADRM_LICENSE_STATUS_FLAGS_ENTITLEMENT_EXPIRED,
    EPGE_CADRM_MSG_ONLINE_REQUIRED             = CADRM_LICENSE_STATUS_FLAGS_ONLINE_REQUIRED,
    EPGE_CADRM_MSG_COM_ERROR                   = CADRM_LICENSE_STATUS_FLAGS_COM_ERROR,
    EPGE_CADRM_MSG_SERVER_ERROR                = CADRM_LICENSE_STATUS_FLAGS_SERVER_ERROR,
    EPGE_CADRM_MSG_CA_ERROR                    = CADRM_LICENSE_STATUS_FLAGS_CA_ERROR,
    EPGE_CADRM_MSG_PLAYBACK_NOT_ALLOWED        = CADRM_LICENSE_STATUS_FLAGS_PLAYBACK_NOT_ALLOWED,
    EPGE_CADRM_MSG_DOMAIN_ERROR                = CADRM_LICENSE_STATUS_FLAGS_DOMAIN_ERROR,
    EPGE_CADRM_MSG_INVALID_ENCRYPTION_SCHEME   = CADRM_LICENSE_STATUS_FLAGS_INVALID_ENCRYPTION_SCHEME,
    EPGE_CADRM_MSG_MISSING_SUBLICENSE          = CADRM_LICENSE_STATUS_FLAGS_MISSING_SUBLICENSE,
    EPGE_CADRM_MSG_INVALID_TEMPLATE            = CADRM_LICENSE_STATUS_FLAGS_INVALID_TEMPLATE,
    EPGE_CADRM_MSG_ACCESS_DENIAL               = CADRM_LICENSE_STATUS_FLAGS_ACCESS_DENIAL,
    EPGE_CADRM_MSG_CDN_ERROR                   = CADRM_LICENSE_STATUS_FLAGS_CDN_ERROR,
    EPGE_CADRM_MSG_CONCURRENCY_ALERT           = CADRM_LICENSE_STATUS_FLAGS_CONCURRENCY_ALERT,
    EPGE_CADRM_MSG_TEMPLATE_NOT_AVAILABLE      = CADRM_LICENSE_STATUS_FLAGS_TEMPLATE_NOT_AVAILABLE,
    EPGE_CADRM_MSG_SEC_DEVICE_ERROR            = CADRM_LICENSE_STATUS_FLAGS_SEC_DEVICE_ERROR,
    EPGE_CADRM_MSG_REDISTRIBUTION_NOT_ALLOWED  = CADRM_LICENSE_STATUS_FLAGS_REDISTRIBUTION_NOT_ALLOWED,
    EPGE_CADRM_MSG_LAUNCH_SDLL_FAIL            = CADRM_LICENSE_STATUS_FLAGS_LAUNCH_SDLL_FAIL,
    EPGE_CADRM_MSG_DRMS_REFUSE_CREATE_SDLL     = CADRM_LICENSE_STATUS_FLAGS_DRMS_REFUSE_CREATE_SDLL,
    EPGE_CADRM_MSG_SDLL_SESSION_TIMEOUT        = CADRM_LICENSE_STATUS_FLAGS_SDLL_SESSION_TIMEOUT,
    EPGE_CADRM_MSG_BAD_SESSION_STATUS          = CADRM_LICENSE_STATUS_FLAGS_BAD_SESSION_STATUS,
    EPGE_CADRM_MSG_CONCURRENCY_REFUSED         = CADRM_LICENSE_STATUS_FLAGS_CONCURRENCY_REFUSED,
    EPGE_CADRM_MSG_3RD_PARTY_SERVER_ERROR      = CADRM_LICENSE_STATUS_FLAGS_3RD_PARTY_SERVER_ERROR,
    EPGE_CADRM_MSG_MISSING_ACTIVATION_DATA     = CADRM_LICENSE_STATUS_FLAGS_MISSING_ACTIVATION_DATA,
    EPGE_CADRM_MSG_NO_DEVICE_ERROR             = CADRM_LICENSE_STATUS_FLAGS_NO_DEVICE_ERROR,
    EPGE_CADRM_MSG_PARENTAL_RATING_EXCEED      = (0x08000000),   /*Defined locally be engine.  This mask value can be
                                                                    changes(increased) once casm defines new mask value with same value*/
    EPGE_CADRM_MSG_SERVICE_NOT_AUTHORISED      = (0x10000000)
}EPGE_CADRM_MSG;

    /* ULONG CA_Problem[0] */
    /* CA problems */                               /* Application ca osd message number */
/* CA problem(viewing) msg map table value */
#define DRM_VIEWING_PROBLEM_DRM_MSG_MAP_TABLE_VALUE                                                          \
{                                                                                                  \
    {EPGE_CADRM_MSG_LOCALIZ_NOT_ALLOWED,         APP_VGDRM_LICENSE_STATUS_FLAGS_FLAGS_LOCALIZ_NOT_ALLOWED              },  \
    {EPGE_CADRM_MSG_CONTENT_NOT_ENTITLED,        APP_VGDRM_LICENSE_STATUS_FLAGS_CONTENT_NOT_ENTITLED          },  \
    {EPGE_CADRM_MSG_ENTITLEMENT_EXPIRED,         APP_VGDRM_LICENSE_STATUS_FLAGS_ENTITLEMENT_EXPIRED             },  \
    {EPGE_CADRM_MSG_ONLINE_REQUIRED,             APP_VGDRM_LICENSE_STATUS_FLAGS_ONLINE_REQUIRED                    },  \
    {EPGE_CADRM_MSG_COM_ERROR,                   APP_VGDRM_LICENSE_STATUS_FLAGS_COM_ERROR             },  \
    {EPGE_CADRM_MSG_SERVER_ERROR,                APP_VGDRM_LICENSE_STATUS_FLAGS_SERVER_ERROR},\
    {EPGE_CADRM_MSG_CA_ERROR,                    APP_VGDRM_LICENSE_STATUS_FLAGS_CA_ERROR              },  \
    {EPGE_CADRM_MSG_PLAYBACK_NOT_ALLOWED,        APP_VGDRM_LICENSE_STATUS_FLAGS_PLAYBACK_NOT_ALLOWED                         },  \
    {EPGE_CADRM_MSG_DOMAIN_ERROR,                APP_VGDRM_LICENSE_STATUS_FLAGS_DOMAIN_ERROR                 },  \
    {EPGE_CADRM_MSG_INVALID_ENCRYPTION_SCHEME,   APP_VGDRM_LICENSE_STATUS_FLAGS_INVALID_ENCRYPTION_SCHEME             },  \
    {EPGE_CADRM_MSG_MISSING_SUBLICENSE,          APP_VGDRM_LICENSE_STATUS_FLAGS_MISSING_SUBLICENSE                         },  \
    {EPGE_CADRM_MSG_INVALID_TEMPLATE,            APP_VGDRM_LICENSE_STATUS_FLAGS_INVALID_TEMPLATE                         },  \
    {EPGE_CADRM_MSG_ACCESS_DENIAL,               APP_VGDRM_LICENSE_STATUS_FLAGS_ACCESS_DENIAL             },  \
    {EPGE_CADRM_MSG_CDN_ERROR,                   APP_VGDRM_LICENSE_STATUS_FLAGS_CDN_ERROR                         },  \
    {EPGE_CADRM_MSG_CONCURRENCY_ALERT,           APP_VGDRM_LICENSE_STATUS_FLAGS_CONCURRENCY_ALERT          },  \
    {EPGE_CADRM_MSG_TEMPLATE_NOT_AVAILABLE,      APP_VGDRM_LICENSE_STATUS_FLAGS_TEMPLATE_NOT_AVAILABLE     },  \
    {EPGE_CADRM_MSG_SEC_DEVICE_ERROR,            APP_VGDRM_LICENSE_STATUS_FLAGS_SEC_DEVICE_ERROR     },  \
    {EPGE_CADRM_MSG_LAUNCH_SDLL_FAIL,            APP_VGDRM_LICENSE_STATUS_FLAGS_LAUNCH_SDLL_FAIL     },  \
    {EPGE_CADRM_MSG_MISSING_ACTIVATION_DATA,     APP_VGDRM_LICENSE_STATUS_FLAGS_MISSING_ACTIVATION_DATA     },  \
    {EPGE_CADRM_MSG_NO_DEVICE_ERROR,             APP_VGDRM_LICENSE_STATUS_FLAGS_NO_DEVICE_ERROR     },  \
    {EPGE_CADRM_MSG_PARENTAL_RATING_EXCEED,      APP_CA_VGDRM_MSG_PARENTAL_RATING_EXCEED     },  \
    {EPGE_CADRM_MSG_SERVICE_NOT_AUTHORISED,      APP_CA_VGDRM_MSG_SERVICE_NOT_AUTHORISED     },  \
}

/* CA problem(viewing) msg map table value */
#define CA_VIEWING_PROBLEM_CA_MSG_MAP_TABLE_VALUE                                                          \
{                                                                                                  \
    /* ULONG CA_Problem[0] */                                                                      \
    /* CA problems */                               /* Application ca osd message number */        \
    {CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK,         APP_CA_MSG_PARENTAL_RATING_EXCEEDED        },  \
    {CA_PROBLEM_NO_AUTH_FROM_MASTER_STB_MASK,       APP_CA_MSG_NO_MASTER_STB_AUTH              },  \
    {CA_PROBLEM_MASTER_STB_NOT_DEFINED_MASK,        APP_CA_MSG_MASTER_STB_NOT_DEFINED          },  \
    {CA_PROBLEM_CARD_NOT_AUTHORISED_MASK,           APP_CA_MSG_CARD_NOT_AUTHORISED             },  \
    {CA_PROBLEM_CARD_ALREADY_CHAINED_MASK,          APP_CA_MSG_USE_NEW_CARD                    },  \
    {CA_PROBLEM_BLACKOUT_ACTIVE_MASK,               APP_CA_MSG_SERVICE_BLACKED_OUT             },  \
    {CA_PROBLEM_CARD_NOT_PAIRED_MASK,               APP_CA_MSG_WRONG_VIEWING_CARD              },  \
    {CA_PROBLEM_NO_IPPV_PURCHASE_ALLOWED_MASK,      APP_CA_MSG_INSUFFICIENT_CREDIT             },  \
    {CA_PROBLEM_CONSUMMATION_WARNING_MASK,          APP_CA_MSG_UNKNOWN                         },  \
    {CA_PROBLEM_SERVICE_NOT_AUTHORISED_MASK,        APP_CA_MSG_SERVICE_BLOCKED                 },  \
    {CA_PROBLEM_DEEP_FREEZE_MASK,                   APP_CA_MSG_NO_IPPV_PURCHASE_ALLOWED             },  \
    {CA_PROBLEM_POWER_UP_CALLBACK_MASK,             APP_CA_MSG_UNKNOWN                         },  \
    {CA_PROBLEM_BELOW_MINIMUM_PRICE_MASK,           APP_CA_MSG_SPECIAL                         },  \
    {CA_PROBLEM_NOT_VIEWABLE_WAIT_APPROVAL_MASK,    APP_CA_MSG_WAITING_FOR_APROVAL             },  \
    {CA_PROBLEM_BAD_PRICING_TABLE_INDEX_MASK,       APP_CA_MSG_SPECIAL                         },  \
    {CA_PROBLEM_PURCHASE_WINDOW_CLOSED,             APP_CA_MSG_END_OF_PURCHASE_WINDOW          },  \
    {CA_PROBLEM_CUM_SPEND_LIMIT_EXCEED_MASK,        APP_CA_MSG_CUM_SPENDING_LIMIT_EXCEEDED     },  \
    {CA_PROBLEM_IND_SPEND_LIMIT_EXCEED_MASK,        APP_CA_MSG_SPENDING_LIMIT_EXCEEDED         },  \
    {CA_PROBLEM_INVALID_VIEWING_CA_PACKET_MASK,     APP_CA_MSG_INVALID_VIEWING_CA_PACKET       },  \
    {CA_PROBLEM_ALL_ACCOUNT_SLOTS_FULL_MASK,        APP_CA_MSG_NO_ACCOUNT_SLOTS                },  \
    {CA_PROBLEM_XTV_RECORD_NOT_ALLOWED,             APP_CA_MSG_UNKNOWN                         },  \
    {CA_PROBLEM_UNSPECIFIED_LIMIT_MASK,             APP_CA_MSG_UNKNOWN                         },  \
    {CA_PROBLEM_UNSPECIFIED_MASK,                   APP_CA_MSG_UNKNOWN                         },  \
    /*VGS*/ \
    {CA_PROBLEM_VGS_NO_VECM,                        APP_CA_MSG_VGS_NO_MATCHING_VECM            },  \
    {CA_PROBLEM_VGS_NO_VEMM,                        APP_CA_MSG_VGS_NO_MATCHING_VEMM            },  \
    {CA_PROBLEM_VGS_NO_HEARTBEAT,                   APP_CA_MSG_VGS_NO_HEARTEAT                 },  \
    {CA_PROBLEM_VGS_NO_DATA,                        APP_CA_MSG_VGS_NO_DATA                     }   \
}
/* CA problem(purchase) msg map table value */
#define CA_PURCHASE_PROBLEM_CA_MSG_MAP_TABLE_VALUE                                                          \
{                                                                                                  \
    /* ULONG CA_Problem[0] */                                                                      \
    /* CA problems */                               /* Application ca osd message number */        \
    {CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK,         APP_CA_MSG_PARENTAL_RATING_EXCEEDED        },  \
    {CA_PROBLEM_CARD_NOT_AUTHORISED_MASK,           APP_CA_MSG_CARD_NOT_AUTHORISED             },  \
    {CA_PROBLEM_CARD_ALREADY_CHAINED_MASK,          APP_CA_MSG_USE_NEW_CARD                    },  \
    {CA_PROBLEM_BLACKOUT_ACTIVE_MASK,               APP_CA_MSG_SERVICE_BLACKED_OUT             },  \
    {CA_PROBLEM_CARD_NOT_PAIRED_MASK,               APP_CA_MSG_WRONG_VIEWING_CARD              },  \
    {CA_PROBLEM_NO_IPPV_PURCHASE_ALLOWED_MASK,      APP_CA_MSG_INSUFFICIENT_CREDIT             },  \
    {CA_PROBLEM_BAD_PRICING_TABLE_INDEX_MASK,       APP_CA_MSG_SPECIAL                         },  \
    {CA_PROBLEM_PURCHASE_WINDOW_CLOSED,             APP_CA_MSG_END_OF_PURCHASE_WINDOW          },  \
    {CA_PROBLEM_CUM_SPEND_LIMIT_EXCEED_MASK,        APP_CA_MSG_CUM_SPENDING_LIMIT_EXCEEDED     },  \
    {CA_PROBLEM_IND_SPEND_LIMIT_EXCEED_MASK,        APP_CA_MSG_SPENDING_LIMIT_EXCEEDED         },  \
    {CA_PROBLEM_CREDIT_LIMIT_EXCEEDED_MASK,         APP_CA_MSG_INSUFFICIENT_CREDIT             },  \
    {/*CA_PROBLEM_TPPV_NOT_AUTHORISED_MASK*/ 34 ,   APP_CA_MSG_TPPV_NOT_AUTHORISED             },  \
    {CA_PROBLEM_ALL_ACCOUNT_SLOTS_FULL_MASK,        APP_CA_MSG_NO_ACCOUNT_SLOTS                },  \
    {CA_PROBLEM_NOT_RELEVANT_OPTION_MASK,           APP_CA_MSG_UNKNOWN                         },  \
    {CA_PROBLEM_NON_IPPV_SUBSCRIBER_MASK,           APP_CA_MSG_NO_PPV_CAPABILITY               },  \
    {CA_PROBLEM_NO_CSS_CONNECTION_MASK,             APP_CA_MSG_INSUFFICIENT_CREDIT             },  \
    {CA_PROBLEM_NO_CALL_BACK_ABILITY_MASK,          APP_CA_MSG_NO_CALLBACK_ABILITY             },  \
    {CA_PROBLEM_INVALID_CA_PACKET_MASK,             APP_CA_MSG_BAD_IPPV_PACKET                 },  \
    {CA_PROBLEM_PASS_MAX_TRANSACTION_ID_MASK,       APP_CA_MSG_UNKNOWN                         },  \
    {CA_PROBLEM_CURRENCY_INFO_UNAVAILABLE,          APP_CA_MSG_UNKNOWN                         },  \
    {CA_PROBLEM_UNSPECIFIED_LIMIT_MASK,             APP_CA_MSG_UNKNOWN                         },  \
    {CA_PROBLEM_UNSPECIFIED_MASK,                   APP_CA_MSG_UNKNOWN                         },  \
    /* ULONG CA_Problem[1] */                                                                      \
    {CA_UL_INDEX1_PROBLEM_FINAL_EXPIRY_DATE_MASK,   APP_CA_MSG_INVALID_FINAL_EXPIRY_DATE       }   \
}


/* Application CA message category */
#define APP_CA_MESSAGE_TYPE_CARD_CHAINING           0
#define APP_CA_MESSAGE_TYPE_CARD_PROBLEM            1
#define APP_CA_MESSAGE_TYPE_VIEWING_PROBLEM         2
#define APP_CA_MESSAGE_TYPE_DISPLAY                 3
#define APP_CA_MESSAGE_TYPE_PPV                     4
#define APP_CA_MESSAGE_TYPE_CHANNEL_BLOCKED         5
#define APP_CA_MESSAGE_TYPE_TIME_BASED_BLOCKED      6

/*Extended Diagnostic descriptor Tag*/
#define EXTENDED_DIAGNOSTIC_REQUEST_008_DESCRIPTOR_TAG 	(0x35)
#define EXTENDED_DIAGNOSTIC_RESPONSE_008_DESCRIPTOR_TAG (0x36)

/* Engine default preferred components, should take values from APP_COMPONENT_TYPE.*/
#define ENGINE_DEFAULT_PREFERRED_COMPONENTS         \
{                                                   \
    {SRVC_TYPE_DIGITAL_TV, 1, {APP_CT_VIDEO}},          \
    {SRVC_TYPE_MPEG2_HD_DIGITAL_TV, 1, {APP_CT_VIDEO}}, \
    {SRVC_TYPE_DIGITAL_RADIO, 1, {APP_CT_AUDIO}},       \
    {SRVC_TYPE_FM_RADIO, 1, {APP_CT_AUDIO}},            \
    {SRVC_TYPE_PURE_INTERACTIVE, 1, {APP_CT_DSMCC}},     \
    {SRVC_TYPE_RECORDABLE_INTERACTIVE, 1, {APP_CT_DSMCC}}, \
    {SRVC_TYPE_BROADCASTER_DOWNLOAD, 1, {APP_CT_DATA}},   \
}

#define CATALOG_ID_MAX_NUM_BYTES                    4

/* Enums used to notify type of an event thru VideoGuard status listener to APP*/
typedef enum _VG_STATUS_EVENT_TYPE
{
    VG_EVENT_TYPE_CARD_STATUS,
    VG_EVENT_TYPE_CA_SYSTEM_STATUS,
    VG_EVENT_TYPE_SAC_STATUS,
    VG_EVENT_TYPE_FUTURE_PURCHASE_STATUS,
    VG_EVENT_TYPE_NONE
}VG_STATUS_EVENT_TYPE;

typedef enum
{
    FUTURE_EVENT_RESTRICTIONS_ACTION_BEGIN,
    FUTURE_EVENT_RESTRICTIONS_ACTION_END
}FUTURE_EVENT_RESTRICTIONS_ACTION;

/*! Important :
 *  This enum duplicated in LPS as LPS_CARD_ERR_STATE for doing precheck in booking
 *  scenario. So please do the changes in LPS also if any changes done in this enum
 *
 *  Note:: Duplicaion in LPS will be avoided by getting CARD status directly from
 *         CASM, as of now it is not done.
 */
typedef enum _VIDEOGUARD_CARD_ERR_STATE
{
  VIDEOGUARD_CARD_ERR_STATE_NONE   = 0,
  VIDEOGUARD_CARD_ERR_STATE_NOT_INSERTED = -1,
  VIDEOGUARD_CARD_ERR_STATE_NOT_PAIRED = -2,
  VIDEOGUARD_CARD_ERR_STATE_XTV_NOT_SUPPORTED = -3
}VIDEOGUARD_CARD_ERR_STATE;

typedef enum _CA_SYSTEM_NOTIFICATION
{
    CA_SYSTEM_NOTIFICATION_PERSONAL_BIT_MODIFIED = 1,
    CA_SYSTEM_NOTIFICATION_CA_CARD_CONFIG_EX     = 2 ,
    CA_SYSTEM_NOTIFICATION_XTV_SUBSCRIPTION_BIT_MODIFIED = 3,
    CA_SYSTEM_NOTIFICATION_TP_FTA_SUBSCRIPTION_MODIFIED = 4
}CA_SYSTEM_NOTIFICATION;

typedef enum _PROBLEM_TYPE
{
    PT_VIEWING_PROBLEM = 1,
    PT_PURCHASE_PROBLEM = 2 ,
}PROBLEM_TYPE;

/* Card chaining status enum */
typedef enum
    _CARD_PROXIMITY_ENFORCEMENT_EVENT
    {
        CARD_PROXIMITY_ENFORCEMENT_EVENT_CLEAR                          = 0,
        CARD_PROXIMITY_ENFORCEMENT_EVENT_SLAVE_EXPIRED                  = 1,
        CARD_PROXIMITY_ENFORCEMENT_EVENT_SLAVE_EXPIRATION_GRACE_PERIOD  = 2,
        CARD_PROXIMITY_ENFORCEMENT_EVENT_MASTER_CARD_MISMATCH           = 3,
        CARD_PROXIMITY_ENFORCEMENT_EVENT_WARNING                        = 4,
        CARD_PROXIMITY_ENFORCEMENT_EVENT_ERROR                          = 5
    }CARD_PROXIMITY_ENFORCEMENT_EVENT;

/* APP_CA_MSG_PRIORITY_AND_TEXT structure */
typedef struct
{
    ULONG   msg_number;     /* msg number   */
/*  ULONG   msg_priority;     msg priority  */  /*  The index of the message will be used as priority, instead of a seperate priority number    */
    UBYTE   *msg_text;      /* msg text     */
}APP_CA_MSG_PRIORITY_AND_TEXT ;


/* CORE_TO_APP_SAC_MSG structure */
typedef struct
{
    ULONG   sac_payload_message;     /* pay load from CASM     */
    ULONG   msg_number;             /* Engine Map number                        */
}CORE_TO_APP_SAC_MSG;

/* CORE_TO_APP_CA_MSG structure */
typedef struct
{
    ULONG   ca_payload_message;     /* pay load from CASM or Purchase Module    */
    ULONG   msg_number;             /* Engine Map number                        */
}CORE_TO_APP_CA_MSG;

/* CORE_TO_APP_DRM_MSG structure */
typedef struct
{
    ULONG   drm_payload_message;     /* pay load from CASM    */
    ULONG   msg_number;             /* Engine Map number                        */
}CORE_TO_APP_DRM_MSG;

typedef struct _APP_CA_SECONDARY_COMPONENT_STATUS
{
    ULONG           ca_viewing_problem[MAX_NUM_COMPONENTS];
    UBYTE           ca_current_viewing_problem_component;
} APP_CA_SECONDARY_COMPONENT_VIEWING_STATUS;

typedef struct _APP_CA_COMPONENT_VIEWING_STATUS
{
    union
    {
        ULONG drm[MAX_DRM_VIEWING_STATUS_WORDS][MAX_NUM_COMPONENTS];
        ULONG ca[MAX_CA_VIEWING_STATUS_WORDS][MAX_NUM_COMPONENTS];
    }comp_viewing_problem;
    UBYTE ca_current_primary_component;
    UBYTE ca_current_secondary_component;
} APP_CA_COMPONENT_VIEWING_STATUS;

/* VIDEOGUARD_CA_STATUS structure */
typedef struct
{
    USHORT          encryption_type;
    ULONG           card_status;
    LOCATOR         locator;
    ULONG           is_purchasable;
    ULONG           msg_number;
    BOOLEAN         clear_mode_allowed;
    UBYTE           msg_text[APP_CA_EXTENDED_MSG_TEXT_MAX_SIZE];
    ULONG           msg_text_len;
    UBYTE           entitlement_status;
    UBYTE           entitlement_type;
    USHORT          unknown_ca_system_id[APP_MAX_NUM_OF_UNKNOWN_CA_SYSTEM_ID];
    USHORT          number_of_unknown_ca_system_id;
    ULONG           ca_viewing_problem_stream_type;
    APP_CA_COMPONENT_VIEWING_STATUS ca_component_viewing_status;
    ULONG   viewing_problem;
} VIDEOGUARD_CA_STATUS;

typedef struct _APP_CA_SERVICE_PREFERRED_COMPONENTS
{
    SERVICE_TYPE service_type;
    UBYTE num_components;
    APP_COMPONENT_TYPE ca_component[MAX_NUM_COMPONENTS];
} APP_CA_SERVICE_PREFERRED_COMPONENTS;

/* To read project default configuration details of subscription expiration (low balance info) */
typedef struct _SUBSCRIPTION_EXPIRATION_INFO
{
    UBYTE threshold_type;       /* o == safe; 1 == warning; 2 == critical */
    UBYTE threshold_format;     /* o == Days remaining; 1 == balance amount */
    USHORT days_remaining;      /* Number of days remaining from current date to subscription expiration date*/
    USHORT min_recharge_amount; /* Minimum recharge amount required for subscription */
    USHORT balance_amount;      /* Balance amount of subscription */
	USHORT time_of_day; 		 /* Time of day to show OSD. Format is 0800 for 8AM, 2000 for 8 PM*/
    UBYTE notification_reason;  /* Notified reason */
    UBYTE feature_active;       /* Feature active state */
    UBYTE display_duration;     /* Duration of Expiration date of the service on OSD -> For Prepaid Service Exp Feature*/
    UBYTE notification_type;    /* Gets the Notification type. Low balance/Prepaid Service expiration. */
    ULONG ca_service_id;        /* Ca service id of the current viewing service */
    UBYTE currency_code[CURRENCY_CODE_STR_LEN]; /* currency code of the account balance amount */
}SUBSCRIPTION_EXPIRATION_INFO;

typedef struct _SUBSCRIPTION_EXPIRATION_PARAMS
{
	ULONG expiration_date;
	USHORT warning_threshold;
	USHORT critical_threshold;
	USHORT min_recharge_amount; /* Minimum recharge amount required for subscription */
	USHORT time_of_day; 		 /* Time of day to show OSD. Format is 0800 for 8AM, 2000 for 8 PM*/
	USHORT periodicity;
	UBYTE feature_active;       /* Feature active state */
}SUBSCRIPTION_EXPIRATION_PARAMS;

#ifdef FEATURE_ACCOUNT_BALANCE
typedef struct  _ACCOUNT_BALANCE_INFO
{
    ULONG balance_generation_date; /* date of account balance generation in MJD */
    ULONG previous_recharge_date; /* date of previous recharge in MJD */
    ULONG next_recharge_date; /* date of next recharge in MJD */
    ULONG original_balance; /* account balance(corresponding to the balance_generation_date) as received in the EMM in local currency/Unique token value in terms of multiple currency support */
    ULONG current_balance; /* CAB = OAB  (No. of days that have passed since the date of accountbalance generation)*DailyBurnRate */
    ULONG daily_burn_rate; /* amount deducted per day in local currency/Unique token value in terms of multiple currency support */
    ULONG previous_recharge_amount; /* amount of previous recharge in local currency/Unique token value in terms of multiple currency support */
    ULONG monthly_rent; /* monthly rental in local currency/Unique token value in terms of multiple currency support */
    UBYTE currency_code[CURRENCY_CODE_STR_LEN]; /* currency code of the account balance amount */
}ACCOUNT_BALANCE_INFO;
#endif /* FEATURE_ACCOUNT_BALANCE */

typedef enum _LOWBALANCE_FEATURE_STATE
{
    FEATURE_ACTIVE = 1,
    FEATURE_DEACTIVE = 2
}LOWBALANCE_FEATURE_STATE;

typedef struct _CA_CALLBACK_FOR_LIMIT_EXCEED
{
    USHORT ca_account_id;
    ULONG ca_service_id;
    ULONG program_id;
    UBYTE title_name[MW_MAX_EVENT_NAME];
}CA_CALLBACK_FOR_LIMIT_EXCEED;

typedef struct _CA_CALLBACK_FOR_REMOTE_BOOK_STATUS
{
    UBYTE booking_status;
    USHORT catalog_id;
    ULONG program_id;
    UBYTE title_name[MW_MAX_EVENT_NAME];
}CA_CALLBACK_FOR_REMOTE_BOOK_STATUS;

/* master card id detail structure */
typedef struct _MASTER_CARD_DETAIL
{
    ULONG card_id;
    UBYTE check_digit;
}MASTER_CARD_DETAIL;

typedef void
    (*PurchaseStatusCb)(ULONG tag, LOCATOR *locator, USHORT purchase_status);

/* Purchase status callback structure */
typedef struct _PURCHASE_STATUS_CB_INFO
{
    ULONG               tag;
    PurchaseStatusCb    callback;
}PURCHASE_STATUS_CB_INFO;

/* Structure holding Request Id and Locator information*/
typedef struct _REQUEST_TABLE
{
    ULONG                   request_id;
    LOCATOR                 locator;
    BOOLEAN                 in_use;
    PURCHASE_STATUS_CB_INFO cb_info;
} REQUEST_TABLE;

typedef struct _CATALOG_ID_CARD_CONFIG
{
    UBYTE region_block_index;
    UBYTE read_index;   //
    UBYTE no_of_bytes;  //no_of_bytes should be <= CATALOG_ID_MAX_NUM_BYTES
}CATALOG_ID_CARD_CONFIG;

#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
#define MAX_SKIP_BITS_CONFIG 2
typedef struct _SKIP_CH_BIT_INFO
{
    UBYTE region_block_index;
    UBYTE region_bit_location;
    UBYTE region_bit_value;
}SKIP_CH_BIT_INFO;

typedef struct _SKIP_CH_BY_SUBSCRIPTION_STATUS_CONFIG
{
    UBYTE num_of_bits;
    SKIP_CH_BIT_INFO skip_ch_bit_info[MAX_SKIP_BITS_CONFIG];
}SKIP_CH_BY_SUBSCRIPTION_STATUS_CONFIG;
#endif

typedef void
    (*CAStatusHandler)(USHORT notification_type, LOCATOR* locator,
        USHORT purchase_status);

typedef void
    (*VGStatusHandler)(VG_STATUS_EVENT_TYPE event_type, USHORT status,
        USHORT msg_number);

/* These values should match with those in NotificationEvent.java */

typedef void
    (*CASystemHandler)(ULONG notification_event);

typedef void (*ProximityEnforcementHandler)(ULONG notification_event);

typedef void (*WatermarkHandler)(ULONG wm_api,ULONG wm_error);

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
typedef void (*QRCodeResponseHandler)(USHORT ret_status, USHORT type, ULONG native_canvas_handler);

typedef void (*PurchaseCredentialUpdateHandler)(UBYTE update_status, PPV_TYPE ppv_type);
#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */

#ifdef FEATURE_ENABLE_HEP_SUPPORT
typedef void (*PurchaseHEPAuthorizationUpdateHandler)(ULONG request_tag,
                                               CASM_AUTHORIZATION_REPONSE_STATUS response_status, ULONG num_of_result);
#endif /* FEATURE_ENABLE_HEP_SUPPORT */

typedef void (*TMSCAStatusHandler)(USHORT context_id, ULONG msgnumber);
typedef void (*VCCAStatusHandler)(USHORT context_id, ULONG msgnumber);

typedef void (*TMSCASystemHandler)(VG_STATUS_EVENT_TYPE event_type, USHORT notification_event, const void* payload);

typedef void (*CASettingsChangeTMSCallback)(ULONG settings_type, void* payload);

/* RTN update specific macros */
typedef enum _RTN_ACTION
{
    RTN_ACTION_NEW      = 0x01, /* values are from dvernpnc.h on NP actions - ADDED */
    RTN_ACTION_CHANGED  = 0x02  /* values are from dvernpnc.h on NP actions - UPDATED */
} RTN_ACTION;

/* Notified when RTN (Registered Telephone Number) updated */
typedef void (*RTNUpdateHandler)(UBYTE *customer_id, UBYTE *rtn, RTN_ACTION action);

#define SUBSCRIBER_URI_MAX_LENGTH                 (48)
#define RTN_LENGTH                                (10) /* Registered Telephone Number */

/* notification type should be any one from CAMessage.java*/

typedef enum
    _NOTIFICATION_TYPE
    {
        EVENT_FUTURE  = 0,
        EVENT_CURRENT = 1
    } NOTIFICATION_TYPE;

typedef enum _BOUQUET_ID_ACTION
{
    BOUQUET_ID_ACTION_ENABLE = 0,
    BOUQUET_ID_ACTION_DISABLE = 1
} BOUQUET_ID_ACTION;

typedef enum _EPG_REPORT_BACK_COMMAND
{
    EPG_REPORT_BACK_COMMAND_INVALID = 0xFF,
    EPG_REPORT_BACK_COMMAND_RESUME  = 0x00,
    EPG_REPORT_BACK_COMMAND_DELETE  = 0x01
} EPG_REPORT_BACK_COMMAND;

typedef enum
    _EPG_REPORTBACK_TYPE
{
    EPG_REPORTBACK_TYPE_NONE                    = 0,
    EPG_REPORTBACK_TYPE_CREDIT_LIMIT_EXCEEDED   = 1,
    EPG_REPORTBACK_TYPE_REMOTE_BOOKING_STATUS   = 2,
    EPG_REPORTBACK_TYPE_MAX
}EPG_REPORTBACK_TYPE;

typedef enum
    _CA_REGION_PROPERTY
    {
        CA_REGION_PROPERTY_CATALOGUE_ID     = 1,
        CA_REGION_PROPERTY_SUB_BOUQUET_ID   = 2
    } CA_REGION_PROPERTY;

typedef struct _CA_REGION_BASED_PROPERTY_INPUT_DATA
{
    CA_REGION_PROPERTY property_type;
    UBYTE region_block_index;
    UBYTE start_position;
    UBYTE num_of_byte;
} CA_REGION_BASED_PROPERTY_INPUT_DATA;

/* CARD_PERSONAL_BIT_NAME in config file should follow this ENUM */
typedef enum _CA_PERSONAL_PROPERTY
{
    CA_PERSONAL_PROPERTY_NONE                   = 0,
    CA_PERSONAL_PROPERTY_IS_COMMERICAL          = 1,
    CA_PERSONAL_PROPERTY_IS_PARTIAL_DISCONNECT  = 2,
    CA_PERSONAL_PROPERTY_MAX_VALUE       /* Max personal bits supported */
} CA_PERSONAL_PROPERTY;

/* CLIENT_CARD_PERSONAL_BITS section in config file should follow this struct */
typedef struct _CA_PERSONAL_BASED_PROPERTY_CONFIG_DATA
{
    /* Refer ENUM CA_PERSONAL_PROPERTY */
    CA_PERSONAL_PROPERTY property_type;
    /* CARD_PERSONAL_AREA_A=0, CARD_PERSONAL_AREA_B=1, CARD_PERSONAL_AREA_C=2*/
    UBYTE region_block_index;
    /* Position from where we can start reading the byte */
    UBYTE start_position;
    /* Bit Value */
    UBYTE bit_value;
    /* Default value as per project */
    UBYTE cfg_default_value;
} CA_PERSONAL_BASED_PROPERTY_CONFIG_DATA;

typedef enum _IGNORE_CARD_MESSAGES_CONFIG
{
    IGNORE_CARD_MESSAGES_NONE            = 0x00,
    IGNORE_CARD_MESSAGES_ON_ALL_SERVICES = 0x01,
    IGNORE_CARD_MESSAGES_ON_FTA_SERVICES = 0x02
} IGNORE_CARD_MESSAGES_CONFIG;

typedef enum _CARD_AUTHORIZATION_STATUS
{
    CARD_NOT_AUTHORIZED            = 0x00,
    CARD_AUTHORIZED                = 0x01
} CARD_AUTHORIZATION_STATUS;

/*Algorithm Id's for calculating the Low Balance OSD notifications.
  The default is  SE_NOTIFICATION_ALGO_1*/
typedef enum _SE_NOTIFICATION_ALGO
{
    SE_NOTIFICATION_ALGO_1,
    SE_NOTIFICATION_ALGO_2
} SE_NOTIFICATION_ALGO;

/*Extended Diagnostics*/
typedef enum ext_diag_parameter_type
{
	DIAG_EMM_ACQUISITION_CONTROL = 1,
	DIAG_ECM_ACQUISITION_CONTROL,
	DIAG_CARD_COUNTERS_CONTROL,
	DIAG_CARD_TIME_CONTROL
}EXT_DIAG_PARAMETER_TYPE;

typedef enum _LOWBALNCE_THRESHOLD_TYPE
{
    THRESHOLD_TYPE_INVALID,
    THRESHOLD_TYPE_SAFE,
    THRESHOLD_TYPE_WARNING,
    THRESHOLD_TYPE_CRITICAL,
    THRESHOLD_TYPE_ELAPSED
}LOWBALNCE_THRESHOLD_TYPE;

/*********************External Functions exposed***********************/

/*********************************************************************/
/* Function: ENGAPIVideoguardRegisterCAStatusHandler                 */
/*                                                                   */
/* Description: Notification Handler for CA  Event Updates,          */
/*                                                                   */
/* Returns:                                                          */
/*    void                                                           */
/* Parameters: Handler : Function pointer to handler.                */
/*********************************************************************/
void
    ENGAPIVideoguardRegisterCAStatusHandler(_in_ CAStatusHandler handler);

/*********************************************************************/
/* Function: ENGAPIVideoguardRegisterTMSCAStatusHandler              */
/*                                                                   */
/* Description: Notification Handler for CA  Event Updates to TMS    */
/*                                                                   */
/* Returns:                                                          */
/*    void                                                           */
/* Parameters: Handler : Function pointer to handler.                */
/*********************************************************************/
void ENGAPIVideoguardRegisterTMSCAStatusHandler(_in_ TMSCAStatusHandler handler);

/***************************************************************************/
/* Function: ENGAPIVideoguardRegisterTMSCASystemHandler                    */
/*                                                                         */
/* Description: Notification Handler for CA System Event Updates to TMS    */
/*                                                                         */
/* Returns:                                                                */
/*    void                                                                 */
/* Parameters: Handler : Function pointer to handler.                      */
/***************************************************************************/
void ENGAPIVideoguardRegisterTMSCASystemHandler(_in_ TMSCASystemHandler handler);



/***************************************************************************/
/* Function: ENGAPIVideoguardRegisterTMSSettingsChangeHandler                    */
/*                                                                         */
/* Description: Notification Handler for CA settings Updates to TMS    */
/*                                                                         */
/* Returns:                                                                */
/*    void                                                                 */
/* Parameters: Handler : Function pointer to handler.                      */
/***************************************************************************/
void ENGAPIVideoguardRegisterTMSSettingsChangeHandler(_in_ CASettingsChangeTMSCallback handler);

/*******************************************************************************
 *
 *  Function Name   : ENGAPIVideoguardRegisterVGStatusHandler
 *  Description         : Notification handler for video guard status update of an event.
 *  Video guard status include CARD status, CA status and SAC status
 *  Parameters          : _in_ VGStatusHandler handler
 *  Changes             :
 *  Returns             : STATUS, OK on success, ERROR on failure
 *
 ******************************************************************************/
 void
    ENGAPIVideoguardRegisterVGStatusHandler(_in_ VGStatusHandler handler );

/*********************************************************************/
/* Function: ENGAPIVideoguardVerifyPassword                          */
/*                                                                   */
/* Description: Verifies the Password                                */
/*                                                                   */
/* Returns:                                                          */
/*    void                                                           */
/* Parameters: Handler : Function pointer to handler.                */
/*********************************************************************/
STATUS
    ENGAPIVideoguardVerifyPassword(_in_ UBYTE user_id, _in_ UBYTE *password_data,
        _in_ UBYTE password_length);

/********************************************************************/
/* Function: ENGAPIVideoguardGetCAMsgNumber                                     */
/*                                                                  */
/* Description: copy the current high priorityCA message from CA status for     */
/*              given CA message category from infrastructure to nat            */
/*                                                                                              */
/* Returns:                                                                                     */
/*   STATUS                      .                                                              */
/*                                                                                                  */
/* Parameters:                                                                              */
/* ULONG    caMessageType :ca message category                          */
/* CONTEXT_ID context id                                                                            */
/* ULONG * ca_message : ca message data for application                     */
/* USHORT * encryption_type : encryption type : CA or DRM                   */
/*********************************************************************/
STATUS
    ENGAPIVideoguardGetCAMsgNumber(_in_ USHORT caMessageType,
                _in_ CONTEXT_ID context_id, _out_ ULONG *ca_message, _in_ ULONG problem_type, _out_ USHORT *encryption_type);


/*********************************************************************
* Function: ENGAPIVideoGuardGetCurrentEventPurchaseStatus
*
* Description:
*          get status of current event is purchaseable or not
*
* Returns:
*   OK if successful. ERROR otherwise.
*
* Parameters:
*   _in_ CONTEXT_ID context_id
*   _out_ UBYTE *purchase_status
*
*********************************************************************/

STATUS
    ENGAPIVideoGuardGetCurrentEventPurchaseStatus( _in_ CONTEXT_ID context_id, _out_ UBYTE *purchase_status );


/*********************************************************************/
/* Function: ENGAPIVideoguardGetCAStatus                             */
/*                                                                   */
/* Description: copy the CA info from infrastructure to nat          */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS                      .                                   */
/*                                                                   */
/* Parameters:                                                       */
/*  VIDEOGUARD_CA_STATUS * ca_status :ca status data for application */
/*********************************************************************/
STATUS
    ENGAPIVideoguardGetCAStatus (_in_ CONTEXT_ID context_id, _in_ VIDEOGUARD_CA_STATUS * ca_status);

/*********************************************************************/
/* Function: ENGAPIVideoguardOverrideParentalRating                  */
/*                                                                   */
/* Description: Overrides the parental rating set by viewer          */
/*                                                                   */
/* Returns:                                                          */
/*   BOOLEAN TRUE if successful                                      */
/*           FALSE otherwise.                                        */
/*                                                                   */
/* Parameters:                                                       */
/*      NONE                                                         */
/*********************************************************************/
BOOLEAN
    ENGAPIVideoguardOverrideParentalRating(void);

/*********************************************************************/
/* Function: ENGAPIVideoguardGetCAMessageNumberFromProblem           */
/*                                                                   */
/* Description:                                                      */
/*          get a CA Mesage  from the specified CA Problem           */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/*                                                                   */
/*                                                                   */
/* Parameters:                                                       */
/*                                                                   */
/*********************************************************************/
STATUS
    ENGAPIVideoguardGetCAMessageNumberFromProblem(_in_ ULONG* problem,
                        _out_ ULONG* message_number,_in_ ULONG problem_type);

/*********************************************************************/
/* Function: ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber     */
/*                                                                   */
/* Description:                                                      */
/*          get a CA Mesage text for the specified CA Message number */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/*                                                                   */
/*                                                                   */
/* Parameters:                                                       */
/*                                                                   */
/*********************************************************************/
STATUS
    ENGAPIVideoguardGetCAMessageTextFromCAMessageNumber(_in_ ULONG message_number,
        _out_ UBYTE* message);

/*********************************************************************
* Function: ENGAPIVideoguardGetTextCharacterSetFromCAMessageNumber
*
* Description:
*          get CA Mesage text character set type for the specified CA Message number
*
* Returns:
*   OK if successful. ERROR otherwise.
*
* Parameters:
*   ULONG message_number IN: CAMessage number
*   UBYTE* character_set OUT : character set type for given CAMessage number
*
*********************************************************************/
STATUS
    ENGAPIVideoguardGetTextCharacterSetFromCAMessageNumber(_in_ ULONG message_number,
        _out_ UBYTE* character_set);

/*********************************************************************/
/* Function: ENGAPIVideoguardStartCaCardChain                        */
/*                                                                   */
/* Description:                                                      */
/*          Interface is called by the application at each stage     */
/*          in the data transfer for chaining                        */
/* Returns:                                                          */
/*                                                                   */
/*                                                                   */
/*                                                                   */
/* Parameters:                                                       */
/*                                                                   */
/*********************************************************************/
void ENGAPIVideoguardStartCaCardChain(void);

/*********************************************************************/
/* Function: ENGAPIVideoguardFinishCaCardChain                       */
/*                                                                   */
/* Description:                                                      */
/*          Interface is called by the application at end stage of   */
/*          card chaining. It is mandatory to call this function at  */
/*          end of card chaining                                     */
/* Returns:                                                          */
/*                                                                   */
/*                                                                   */
/*                                                                   */
/* Parameters:                                                       */
/*                                                                   */
/*********************************************************************/
void ENGAPIVideoguardFinishCaCardChain(void);

/**************************************************************************************************
 *  Function: ENGAPIVideoguardFutureEventEnquiry
 *
 *  Description:
 *          Make CA Enquiry for a future event.
 * Returns:
 *          OK if successful. ERROR otherwise.
 *
 * Parameters:
 *      LOCATOR* locator IN: The event for which enquiry is to be made.
 *                           This call will result in EV_PURCHASE_STATUS event.
 *
 *************************************************************************************************/

STATUS ENGAPIVideoguardFutureEventEnquiry(_in_ LOCATOR* locator);

/**************************************************************************************************
 * Function: ENGAPIVideoguardFutureEventEnquiryFECM
 *
 * Description:
 *          Make CA Enquiry for a future event.
 * Returns:
 *          OK if successful. ERROR otherwise.
 *
 * Parameters:
 *      LOCATOR* locator IN: The event for which enquiry is to be made.
 *                           This call will result in EV_PURCHASE_STATUS event.
 *
 *************************************************************************************************/

STATUS ENGAPIVideoguardFutureEventEnquiryFECM(_in_ LOCATOR* locator, _in_ UBYTE* FECM);

/**************************************************************************************************
 * Function: ENGAPIVideoguardCancelFutureEventEnquiryFECM
 *
 * Description:
 *          Cancel the request of CA Enquiry for a future event made through the API ENGAPIVideoguardFutureEventEnquiryFECM.
 * Returns:
 *          OK if successful. ERROR otherwise.
 *
 * Parameters:
 *      LOCATOR* locator IN: The event for which has to cancel the enquiry was already made.
 *
 *************************************************************************************************/
STATUS ENGAPIVideoguardCancelFutureEventEnquiryFECM(_in_ LOCATOR* locator);

/*********************************************************************/
/* Function: DVBEIM_GetOPPVContentIdentifier                         */
/*                                                                   */
/* Description: Get the 5 digit identifier for OPPV events           */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :                                            */
/*             ERROR    :                                            */
/* Parameters:                                                       */
/*********************************************************************/

STATUS
    ENGAPIVideoguardGetOPPVEventIdentifier(_in_ LOCATOR* locator, UBYTE* oppv_id);


/*********************************************************************/
/* Function: ENGAPIVideoguardGetCardStatus                           */
/*                                                                   */
/* Description: Get the current status of smart card                 */
/*                                                                   */
/* Returns:                                                          */
/*   STATUS     OK      :                                            */
/*                                                                   */
/* Parameters:                                                       */
/*      UBYTE* card_status OUT: smart card status values(ApiCaGen.c) */
/*                      i.e. CA_CARD_REMOVED, CA_CARD_READY etc.     */
/*                                                                   */
/*********************************************************************/

STATUS
    ENGAPIVideoguardGetCardStatus(UBYTE* card_status);

/*********************************************************************/
/* Function:  ENGAPIVideoguardIsXtvSupported                         */
/*                                                                   */
/* Description: is XTV features are allowed on the box or not        */
/*                                                                   */
/* Returns:                                                          */
/*    TRUE if XTV features are allowed, FALSE otherwise              */
/********************************************************************/
BOOLEAN
    ENGAPIVideoguardIsXtvSupported(void);

/*********************************************************************/
/* Function:  ENGAPIVideoguardSetCountryAndRegion                           */
/*                                                                   */
/* Description: Set the Country and Region                                   */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/********************************************************************/
STATUS
    ENGAPIVideoguardSetCountryAndRegion(_in_ COUNTRY_CODE country, _in_ UBYTE region);

/*********************************************************************/
/* Function:  ENGAPIVideoguardGetCountryAndRegion                    */
/*                                                                   */
/* Description:Get the country code and region ID persisted in NVRAM */
/*                                                                   */
/* Parameters: OUT: COUNTRY_CODE *,  UBYTE *                         */
/* Returns:  OK on success, ERROR on failure                         */
/*                                                                   */
/********************************************************************/
STATUS ENGAPIVideoguardGetCountryAndRegion(_out_ COUNTRY_CODE *country_code, _out_ UBYTE *regionID);

/*********************************************************************/
/* Function:  ENGAPIVideoguardSetBouquetID                           */
/*                                                                   */
/* Description: Set the Bouquet ID                                   */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/********************************************************************/
STATUS
    ENGAPIVideoguardSetBouquetID(_in_ USHORT bouquet_id);

/*********************************************************************/
/* Function:  ENGAPIVideoguardGetBouquetID                           */
/*                                                                   */
/* Description: Get the Bouquet ID                                   */
/*                                                                   */
/* Returns:                                                          */
/*    Bouquet ID                                                     */
/********************************************************************/
STATUS
    ENGAPIVideoguardGetBouquetID(_in_ USHORT *bouquet_id);

/*********************************************************************/
/* Function:  ENGAPIVideoguardGetCASystemId                                          */
/*                                                                                              */
/* Description: Get the System ID                                           */
/*                                                                                              */
/* Returns:                                                                                     */
/*    System ID                                                             */
/********************************************************************/
STATUS
    ENGAPIVideoguardGetCASystemId(_out_ USHORT* arg_ca_system_id);

/*********************************************************************/
/* Function:  ENGAPIVideoguardGetSiFilteringId                                          */
/*                                                                                              */
/* Description: Get the SI filtering ID                                           */
/*                                                                                              */
/* Returns:                                                                                     */
/*    System ID                                                             */
/********************************************************************/
STATUS
    ENGAPIVideoguardGetSiFilteringId(_out_ USHORT* si_filtering);

/*********************************************************************/
/* Function:  ENGAPIVideoguardGetCARegionBlockProperty               */
/*                                                                   */
/* Description: Get the RegionBlockProperty from CASM                */
/*                                                                   */
/* Returns:                                                          */
/*    TRUE if the Read operation is allowed, FALSE otherwise         */
/********************************************************************/
STATUS
    ENGAPIVideoguardGetCARegionBlockProperty(_out_ UBYTE* region_block_count,
                                             _out_ UBYTE* region_block_size);

/*********************************************************************/
/* Function:  ENGAPIVideoguardReadCARegionBlock                      */
/*                                                                   */
/* Description: Read the Region block Data from CASM                 */
/*                                                                   */
/* Returns:                                                          */
/*     TRUE if the Read operation is allowed, FALSE otherwise        */
/********************************************************************/

STATUS
    ENGAPIVideoguardReadCARegionBlock(_in_ UBYTE region_block_index ,
                                      _out_ UBYTE* region_data_block);

/*********************************************************************/
/* Function:  ENGAPIVideoguardReadCARegionBlockEx                    */
/*                                                                   */
/* Description: Read the Region block Data from CASM                 */
/*                                                                   */
/* Parameters: _in_ UBYTE region_block_index                         */
/*      ,_out_ UBYTE* region_data_block,_in_ UBYTE region_block_size */
/*     whereas   ENGAPIVideoguardReadCARegionBlock takes only two    */
/*            parameters                                             */
/* Returns:                                                          */
/*         OK on success, ERROR on failure                           */
/********************************************************************/
STATUS
    ENGAPIVideoguardReadCARegionBlockEx(_in_ UBYTE region_block_index,_out_ UBYTE* region_data_block,
                                        _in_ UBYTE region_block_size);

/*********************************************************************/
/* Function:  ENGAPIVideoguardReadCaPersonalProperty                 */
/*                                                                   */
/* Description: Read the CA Personal Bits Info                       */
/*                                                                   */
/* Parameters: _in_ CA_PERSONAL_PROPERTY property_type               */
/*             _out_ UBYTE *property_value                           */
/*                                                                   */
/* Returns:                                                          */
/*         OK on success                                             */
/*         ILLEGAL_FEATURE if property not supported                 */
/*         ERROR on failure                                          */
/********************************************************************/
STATUS
    ENGAPIVideoguardReadCaPersonalProperty(
            _in_ CA_PERSONAL_PROPERTY property_type, _out_ UBYTE *property_value);

/*********************************************************************/
/* Function:  ENGAPIVideoguardGetCurrencyID                          */
/*                                                                   */
/* Description: Read the Currency ID Data from CASM                  */
/*                                                                   */
/* Returns:                                                          */
/*     TRUE if the Read operation is allowed, FALSE otherwise        */
/********************************************************************/

STATUS
    ENGAPIVideoguardGetCurrencyID(_out_ USHORT *currency_id);


/*********************************************************************/
/* Function:  ENGAPIVideoguardGetPriceStringFromToken                          */
/*                                                                   */
/* Description: Converts a token price into a price string using the */
/*              currently acquired currency table                    */
/*                                                                   */
/* Returns:                                                          */
/*     GCA_OK, if the Read operation is allowed,                      */
/*     GCA ERROR message,otherwise                                   */
/********************************************************************/

STATUS
    ENGAPIVideoguardGetPriceStringFromToken(CA_DATA* Price_string, int Token_price);


/***********************************************************************/
/* Function:  ENGAPIVideoguardGetImageVersionInSmartCard               */
/*                                                                     */
/* Description: Gets the image version                                 */
/*              The o digit of the version number is stored in the oth */
/*index of array and so on.                                            */
/*                                                                     */
/* Returns:                                                            */
/*     OK   If byte array pointer passed in not NULL                   */
/*     ERROR message,otherwise                                         */
/***********************************************************************/

STATUS
    ENGAPIVideoguardGetImageVersionInSmartCard(_out_ UBYTE* image_version);

/************************************************************************************************************************
 * Function:        ENGAPIGetExpirationDateFromCAServiceId
 *
 * Description:     Gets the expiration date of OPPV events/packages by the ca service id
 *                  from the card slots.
 *
 * Returns:         OK    - If the card status is CA_CARD_READY.
 *                  ERROR - Otherwise.
 *
 *
 * Parameters:      _IN_ ca_service_id  : Array of ca service id's by which the expiration dates will be retrieved.
                    _IN_ size           : Number of ca service id's in the array ca_service_id.
                    _OUT_ exp_date      : Array of Expiration date corresponding to the queried ca service id's.
 ************************************************************************************************************************/
STATUS
   ENGAPIGetExpirationDateFromCAServiceId(_in_ uint32_t* ca_service_id, ULONG _in_ size, _out_ ULONG* exp_date);

/***********************************************************************************************************
 * Function:        ENGAPIVideoguardGetOPPVEventPriceInfo
 *
 * Description:     Gets the price information for the specified
 *                  OPPV event in a service from MHSI
 *
 * Returns:         OK    - On sucess.
 *                  ERROR - Retrieving the information has failed.
 *
 * Parameters:      _IN_ LOCATOR* locator : The event for which enquiry is to be made
 *                  _IN_OUT_ EVENT_PRICE_INFO *price_info : price info structure.
 *
 *************************************************************************************************************/
STATUS ENGAPIVideoguardGetOPPVEventPriceInfo(_in_ LOCATOR* locator,
                                    _in_out_ EVENT_PRICE_INFO *price_info);

/**********************************************************************
 * Function: ENGAPIVideoguardInitiateSilentPurchaseProcess
 *
 * Description:
 *          Make CA Enquiry for a future event and purchase it
 * Returns:
 *          OK if successful. ERROR otherwise.
 *
 * Parameters:
 *      LOCATOR* locator IN: The event for which enquiry is to be made.
 *      UBYTE*   strFECM IN: FECM data will be used if locator is IP
 *      Once the in EV_PURCHASE_STATUS event comes the event will
 *      be purchased.
 *
 ***********************************************************************/
STATUS
    ENGAPIVideoguardInitiateSilentPurchaseProcess(_in_ LOCATOR* locator,
                                                  _in_ UBYTE* strFECM);

/*********************************************************************/
/* Function:  ENGAPIVideoguardInitiateCACallback                       */
/*                                                                     */
/* Description: Initiate the CA callback to HeadEnd(HE) for readjust */
/*              the IPPV balance                                     */
/*                                                                     */
/* Returns:    status. OK in success case and ERROR in failure       */
/*                                                                     */
/* Parameters: _in_ ULONG report_type, _in_ ULONG ca_service_id,     */
/*             _in_ USHORT ca_account_id, _in_ ULONG program_id,      */
/*             _in_ UBYTE *title_name, _out_ ULONG *casm_status      */
/*********************************************************************/
STATUS
    ENGAPIVideoguardInitiateCACallback(
        _in_ ULONG report_type, _in_ void *call_back, _out_ USHORT *casm_status);

/***********************************************************************/
/* Function:  ENGAPIVideoguardGetSubscriptionExpiryInfo                */
/*                                                                     */
/* Description: Method read persistent subscription expiration info values*/
/*                                                                     */
/* Parameters: OUT: SUBSCRIPTION_EXPIRATION_INFO *expiry_info*/
/*                                                                     */
/* Returns: OK  on success                 */
/*          ERROR otherwise                                            */
/***********************************************************************/
STATUS ENGAPIVideoguardGetSubscriptionExpiryInfo(_out_
    SUBSCRIPTION_EXPIRATION_INFO *expiry_info);

/***************************************************************************/
/* Function:  ENGAPIVideoguardGetSubscriptionExpirationParams              */
/*                                                                         */
/* Description: Method reads persistent subscription expiration info values*/
/*                                                                         */
/* Parameters: OUT: SUBSCRIPTION_EXPIRATION_PARAMS expiry_info             */
/*                                                                         */
/* Returns: OK  on success                                                 */
/*          ERROR otherwise                                                */
/***************************************************************************/
STATUS ENGAPIVideoguardGetSubscriptionExpirationParams(
    _out_ SUBSCRIPTION_EXPIRATION_PARAMS *expiry_info);

#ifdef FEATURE_ACCOUNT_BALANCE
/***********************************************************************
 * Function:  ENGAPIVideoguardGetAccountBalanceData
 *
 * Description: Method to read persisted account balance info values
 *
 * Parameters:
 *             _IN_ byte_num
 *                  the byte num >0  &&  byte_num <2
 *             _IN_ bit_num
 *                  bit_num >0 && bit_num<7
 *             _OUT_  *data
 *                     the byte array stored in NVRAM.
 *             _OUT_ length
 *                  lenght of the byte array.
 *
 * Returns: OK  on success
 *          ERROR otherwise
 ***********************************************************************/

STATUS ENGAPIVideoguardGetAccountBalanceData(_in_ USHORT byte_num,_in_ USHORT bit_num,
                                     _in_out_ UBYTE*data,_in_out_ UBYTE *length);
/***********************************************************************
 * Function:  ENGAPIVideoguardGetAccountBalanceInfo
 *
 * Description: Method to read persisted account balance info values
 *
 * Parameters: OUT: ACCOUNT_BALANCE_INFO *account_balance_info
 *
 * Returns: OK  on success
 *          ERROR otherwise
 ***********************************************************************/
STATUS ENGAPIVideoguardGetAccountBalanceInfo(_out_
    ACCOUNT_BALANCE_INFO *account_balance_info);

/***********************************************************************
 * Function:  ENGAPIVideoguardGetPackageName
 *
 * Description: Method to parse a given data and get the package name
 *             for given package ID
 *
 * Parameters:
 *              _IN_ file_name
 *                  Input file_name which needs to be parsed
 *              _IN_ package_id
 *                  Input package_id for which package name required
 *             OUT: package_name *account_balance_info
 *
 * Returns: OK  on success
 *          ERROR otherwise
 ***********************************************************************/

STATUS ENGAPIVideoguardGetPackageName(_in_ UBYTE *file_name,
                                      _in_ ULONG package_id,
                                      _in_out_ UBYTE *package_name);

#endif /* FEATURE_ACCOUNT_BALANCE */

/***********************************************************************
 * Function:  ENGAPIVideoGuardGetFutureEventLocator
 *
 * Description: Method to get event locator of future events
 *
 * Parameters: _out_ LOCATOR *locator
 *
 * Returns: OK	on success
 *			ERROR otherwise
 ***********************************************************************/
STATUS ENGAPIVideoGuardGetFutureEventLocator( _out_ LOCATOR *locator );

/***********************************************************************
 * Function:  ENGAPIVideoGuardGetCurrentEventPurchaseStatus
 *
 * Description: Method to get current event purchase status
 *
 * Parameters: _in_ CONTEXT_ID context_id, _out_ UBYTE *purchase_status
 *
 * Returns: OK	on success
 *			ERROR otherwise
 ***********************************************************************/
STATUS
    ENGAPIVideoGuardGetCurrentEventPurchaseStatus( _in_ CONTEXT_ID context_id, _out_ UBYTE *purchase_status );

/*******************************************************************************
 *
 *  Function Name       : ENGAPIVideoguardGetSubscriberId
 *  Description         : Returns the subscriber id.
 *  Parameters          : None
 *  Changes             :
 *  Returns             : Subscriber Id value.
 *
 ******************************************************************************/
ULONG ENGAPIVideoguardGetSubscriberId (void);

/*******************************************************************************
 *
 *  Function Name       : ENGAPIVideoguardGetProximityControlState
 *  Description            : Returns the state of Proximity feature.
 *  Parameters            : None
 *  Changes                :
 *  Returns                 :   PROXIMITY_STATE_ENABLED : If proximity is enabled.
 *                                  PROXIMITY_STATE_DISABLED : If proximity is disabled.
 *
 ******************************************************************************/
PROXIMITY_CONFIG_STATE ENGAPIVideoguardGetProximityControlState (void);


/*********************************************************************/
/* Function: ENGAPIVideoguardGetSmartCardNumber                      */
/*                                                                   */
/* Description: This will return the SmartCard Number to TMS         */
/*                                                                   */
/* Returns:  SmartCard Number to TMS Settings                        */
/*                                                                   */
/* Parameters:  Card Id as output                                    */
/*                                                                   */
/*********************************************************************/
STATUS ENGAPIVideoguardGetSmartCardNumber(_out_ ULONG* card_id);

/*********************************************************************/
/* Function: ENGAPIVideoguardGetSmartCardIDCheckDigit                      */
/*                                                                   */
/* Description: This will return the SmartCard check id              */
/*                                                                   */
/* Returns:  SmartCard check id to TMS Settings                      */
/*                                                                   */
/* Parameters:  Card checkId as output                                    */
/*                                                                   */
/*********************************************************************/
STATUS ENGAPIVideoguardGetSmartCardIDCheckDigit(_out_ UBYTE* card_id_checkdigit);


#ifdef FEATURE_DRM_SUPPORT
/*******************************************************************************
 *
 *  Function Name       : ENGAPIVideoguardGetDRMActiveServices
 *  Description         : Returns DRM Active Services.
 *  Parameters          : VGDRM_ACTIVE_SERVICE active_services
 *
 *  Returns             :   Returns: OK	on success
 *                              ERROR otherwise.
 ******************************************************************************/

STATUS ENGAPIVideoguardGetDRMActiveServices(_out_ VGDRM_ACTIVE_SERVICE *active_services);
#endif /* FEATURE_DRM_SUPPORT*/


/**********************************************************************/
/* Function: VIDEOGUARD_GetCardAuthorisationStatus                                          */
/*                                                                                                                      */
/* Description: returns the current smart card authorisation status                          */
/*                                                                                                                      */
/* Returns:                                                                                                         */
/*   OK if successful                                                                                            */
/*                                                                                                                      */
/* Parameters:                                                                                                   */
/*      card_authorised                                                                                         */
/*                              - 0 if not authorised                                                           */
/*                              - 1 if authorised                                                                */
/*********************************************************************/
STATUS ENGAPIVideoguardGetCardAuthorisationStatus(_out_ UBYTE* card_authorised);

/*********************************************************************/
/* Function: VIDEOGUARD_GetCARegionData                              */
/*                                                                   */
/* Description: This function will get the CA region data from the   */
/*              smart card for the specified region                  */
/*                                                                   */
/* Returns:     CA Region Data                                       */
/*                                                                   */
/* Parameters: Region index for which data is required, It can be    */
/*             either CARD_PERSONAL_AREA_A or CARD_PERSONAL_AREA_B   */
/*                                                                   */
/*********************************************************************/
STATUS ENGAPIVideoguardGetCARegionData(_in_ UBYTE region_block_index, _out_ UBYTE **region_data);

/*********************************************************************/
/* Function: ENGAPIVideoguardSetLowBalanceBmailAsRead                        */
/*                                                                   */
/* Description: This function will mark the low balance as read    */
/*                                                                   */
/* Returns:     None                                                 */
/*                                                                   */
/* Parameters:  OK - SUCCESS                                         */
/*              ERROR - Failure                                      */
/*                                                                   */
/*********************************************************************/
STATUS ENGAPIVideoguardSetLowBalanceBmailAsRead(void);

/*********************************************************************/
/* Function: ENGAPIVideoguardGetLowBalanceBmailReadStatus               */
/*                                                                   */
/* Description: This function returns low balance bmail info         */
/*                                                                   */
/* Returns:     BOOLEAN - bmail read status                          */
/*                                                                   */
/* Parameters:  OK - SUCCESS                                         */
/*              ERROR - Failure                                      */
/*********************************************************************/
STATUS ENGAPIVideoguardGetLowBalanceBmailReadStatus(BOOLEAN *bmail_status);

/*******************************************************************************
 *
 *  Function Name       : VIDEOGUARD_IsDRMAStatusActive
 *  Description            : Returns the state of Proximity feature.
 *  Parameters            : None
 *  Changes                :
 *  Returns                 :   PROXIMITY_STATE_ENABLED : If proximity is enabled.
 *                                  PROXIMITY_STATE_DISABLED : If proximity is disabled.
 *
 ******************************************************************************/
BOOLEAN VIDEOGUARD_IsDRMAStatusActive (void);

/*******************************************************************************
 *
 *  Function Name       : VIDEOGUARD_IsDomainIdAvailable
 *  Description         : Checks if the domain id is available or not
 *  Parameters          : None
 *  Changes             : None
 *  Returns             : TRUE/FALSE
 *
 ******************************************************************************/
BOOLEAN VIDEOGUARD_IsDomainIdAvailable(void);

/*********************************************************************
 * Function: ENGAPIVideoguardGetDRMAStatus                                *
 *                                                                   *
 * Description: This function returns DRMA status                    *
 *                                                                   *
 * Returns:     STATUS  OK - Success                                 *
 *                      ERROR - On failure                           *
 * Parameters:  drma_status                                          *
 *********************************************************************/
STATUS ENGAPIVideoguardGetDRMAStatus(_out_ VGDRM_DRMA_STATUS *drma_status);

/*********************************************************************
 * Function: ENGAPIVideoGuardGetDRMDomainId                          *
 *                                                                   *
 * Description: This function returns Domain Id                      *
 *                                                                   *
 * Returns:     STATUS  OK - Success                                 *
 *                      ERROR - On failure                           *
 * Parameters:  domain_id                                            *
 *              domain_id_len                                        *
 *********************************************************************/
STATUS ENGAPIVideoGuardGetDRMDomainId(_out_ UBYTE *domain_id, _in_out_ USHORT *domain_id_len);

/****************Functions Internal To AppEngine *********************/

/******************************************************************************************
 *  Function: VIDEOGUARD_SetBlockedStatus
 *
 *  Description:
 *          Set the state of blocking i.e., the variable f_current_channel_blocked. This
 *          function should be used by blocked.c to set an appropriate value, so that
 *          this value is updated at all times.
 *
 * Returns: STATUS: OK
 *
 * Parameters:
 *      BOOLEAN blocked IN: whether the current channel is blocked(TRUE) or not(FALSE)
 *
 ******************************************************************************************/

STATUS
    VIDEOGUARD_SetBlockedStatus(_in_ TAG private_data, _in_ BOOLEAN blocked);

/******************************************************************************************
 *  Function: VIDEOGUARD_GetBlockedStatus
 *
 *  Description:
 *          Get the state of blocking i.e., the variable f_current_channel_blocked. This
 *          function can be used to get the blocked status of current service.
 *
 * Returns: BOOLEAN: FALSE if overridden/non-blocked, TRUE otherwise.
 *
 * Parameters:
 *      NONE
 *
 ******************************************************************************************/
BOOLEAN VIDEOGUARD_GetBlockedStatus(_in_ CONTEXT_ID context_id);

/*********************************************************************/
/* Function: VIDEOGUARD_Handler                                      */
/*                                                                   */
/* Description:  Main Handler for all the CA related events          */
/*               which calls functions for respective events         */
/*                                                                   */
/* Returns:                                                          */
/*   OK                   If the event is consumed                   */
/*   STATUS_DEFER_DEFAULT pass the event to the default handler list */
/*   STATUS_CONTINUE    pass the event on for further handlers       */
/*   ERROR              otherwise.                                   */
/*                                                                   */
/* Parameters:                                                       */
/*  ULONG           event  the event id.                             */
/*  void*           payload  the events payload.                     */
/*********************************************************************/
STATUS
    VIDEOGUARD_Handler (_in_ ULONG event, _in_ void* payload);

/*********************************************************************/
/* Function: VIDEOGUARD_GetSmartCardID                               */
/*                                                                   */
/* Description: returns the current smart card id                    */
/*                                                                   */
/* Returns:                                                          */
/*   BOOLEAN TRUE if successful                                      */
/*           FALSE otherwise.                                        */
/*                                                                   */
/* Parameters:                                                       */
/*      NONE                                                         */
/*********************************************************************/
STATUS
    VIDEOGUARD_GetSmartCardID(_out_ ULONG* card_id);

/*********************************************************************/
/* Function: VIDEOGUARD_GetMasterSmartCardIDDetails                  */
/*                                                                   */
/* Description: returns the Master smart card id and the check digit.*/
/*      The master card id will be fetched from the CA diagnostics   */
/*      data and if not available then returned from the cached value*/
/*      which got from the EV_CA_MASTER_SLAVE_DETAILS event.         */
/* Returns:                                                          */
/*   STATUS OK if successful                                         */
/*          ERROR otherwise.                                         */
/*                                                                   */
/* Parameters:                                                       */
/*      _out_ MASTER_CARD_DETAIL                                     */
/*********************************************************************/
STATUS VIDEOGUARD_GetMasterSmartCardIDDetails(_out_ MASTER_CARD_DETAIL *master_card_detail);

/*********************************************************************/
/* Function: VIDEOGUARD_GetSmartCardIDCheckDigit                     */
/*                                                                   */
/* Description: returns the current smart card id check digit        */
/*                                                                   */
/* Returns:                                                          */
/*   BOOLEAN TRUE if successful                                      */
/*           FALSE otherwise.                                        */
/*                                                                   */
/* Parameters:                                                       */
/*      NONE                                                         */
/*********************************************************************/
STATUS
    VIDEOGUARD_GetSmartCardIDCheckDigit(_out_ UBYTE* card_id_checkdigit);

/**********************************************************************/
/* Function: VIDEOGUARD_GetCardAuthorisationStatus                                          */
/*                                                                                                                      */
/* Description: returns the current smart card authorisation status                          */
/*                                                                                                                      */
/* Returns:                                                                                                         */
/*   OK if successful                                                                                            */
/*                                                                                                                      */
/* Parameters:                                                                                                   */
/*      card_authorised                                                                                         */
/*                              - 0 if not authorised                                                           */
/*                              - 1 if authorised                                                                */
/*********************************************************************/
STATUS
    VIDEOGUARD_GetCardAuthorisationStatus(_out_ UBYTE* card_authorised);

/*********************************************************************/
/* Function: VIDEOGUARD_ChannelChangeHandler                         */
/*                                                                   */
/* Description: CA problems (currently viewing and purchase) needs to*/
/*              be invalidated when tuning to a different channel.   */
/*              It will solve the old notification-information flow  */
/*              to the EPG application.                              */
/*                                                                   */
/* Returns:                                                          */
/*   BOOLEAN TRUE                                                    */
/*                                                                   */
/*                                                                   */
/* Parameters:SERVICE_REF   *service_ref sent from Stream module     */
/*                                                                   */
/*********************************************************************/
STATUS
      VIDEOGUARD_ChannelChangeHandler(_in_ CONTEXT_ID context_id, _in_ LOCATOR  *locator);

/*********************************************************************/
/* Function: VIDEOGUARD_GetBouquetID                                 */
/*                                                                   */
/* Description:                                                      */
/*              Get the bouquet id from the smart card               */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters:bouquet_id                                             */
/*                                                                   */
/*********************************************************************/
STATUS
    VIDEOGUARD_GetBouquetID(_out_ USHORT *bouquet_id);

/*********************************************************************/
/* Function: VIDEOGUARD_GetRegionID                                 */
/*                                                                   */
/* Description:                                                      */
/*              Get the region id from the smart card      */
/*     or nvram if application overrides the value from card*/
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters:region_id                                             */
/*                                                                   */
/*********************************************************************/

STATUS
    VIDEOGUARD_GetRegionID(_out_ UBYTE *region_id);

/*********************************************************************/
/* Function: VIDEOGUARD_GetBouquetIDFromFrontEndType                 */
/*                                                                   */
/* Description: Gets the bouquet id based on the input param         */
/*              front_end_type.                                      */
/*                                                                   */
/* Parameters: _in_ FRONTEND_TYPE front_end_type                     */
/*             _out_ USHORT *bouquet_id                              */
/*                                                                   */
/* Returns: STATUS - OK if success else ERROR.                       */
/*********************************************************************/
STATUS VIDEOGUARD_GetBouquetIDFromFrontEndType(
    _in_ FRONTEND_TYPE front_end_type, _out_ USHORT *bouquet_id);

/*********************************************************************/
/* Function: VIDEOGUARD_SetBouquetIDFromFrontEndType                 */
/*                                                                   */
/* Description: Sets the bouquet id based on the input param         */
/*              front_end_type.                                      */
/*                                                                   */
/* Parameters: _in_ FRONTEND_TYPE front_end_type                     */
/*             _in_ USHORT bouquet_id                              */
/*                                                                   */
/* Returns: STATUS - OK if success else ERROR.                       */
/*********************************************************************/
STATUS VIDEOGUARD_SetBouquetIDFromFrontEndType(
    _in_ FRONTEND_TYPE front_end_type, _in_ USHORT bouquet_id);


/*********************************************************************/
/* Function: ENGAPIVideoguardIsCurrentServiceComponentScrambled      */
/*                                                                   */
/* Description:                                                      */
/*              To get the scrambiling status of the current service */
/*                                                                   */
/* Returns:   TRUE/FALSE                                                       */
/*                                                                   */
/* Parameters:componenttype                                             */
/*                                                                   */
/*********************************************************************/

STATUS
    ENGAPIVideoguardIsCurrentServiceComponentScrambled( _in_ USHORT componenttype, _out_ BOOLEAN *is_scrambled );

/*******************************************************************************
 *Handle the Events that are of interest to Parental module. NOTE: Earlier this*
 *                                                                             *
 * was being done by message posting, but now it is a function call.           *
 *******************************************************************************/
STATUS
    VIDEOGUARD_HandleParentalRatingEvent(_in_ PL_PARENTAL_EVENT *payload);

void
    VIDEOGUARD_Init(void);

/****************************************************************************************/
/* Function: VIDEOGUARD_RegisterForXDebug                                                   */
/*                                                                                      */
/* Description: Init function to register VIDEOGUARD component with XDebug                      */
/*                                                                                      */
/* Returns: None                                                                            */
/*                                                                                      */
/*Parameters:                                                                           */
/*                                                                                      */
/*****************************************************************************************/
void
    VIDEOGUARD_RegisterForXDebug(void);

/*********************************************************************/
/* Function: Videoguard_CA_FECM_QUERY                                                 */
/*                                                                                                */
/* Description:                                                                                   */
/*             If the purchase info is not updated for the recorded event             */
/*         then query for the FECM                                                */
/*                                                                                                    */
/* Returns:                                                                                       */
/*                                                                                                    */
/* Parameters: prog_id - for which xtv program FECM query required   */
/*********************************************************************/
void Videoguard_CA_FECM_QUERY(XPROGRAM_ID prog_id);

/*********************************************************************/
/* Function: VIDEOGUARD_GetTotalSlotNumber                           */
/*                                                                   */
/* Description: returns total number of ippv slots and               */
/*                sub slots on smart card                            */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters:total_slots                                            */
/*                                                                   */
/*********************************************************************/
STATUS
    VIDEOGUARD_GetTotalSlotNumber(_out_ UBYTE *total_ippv_slots, _out_ UBYTE *total_sub_slots );

/*******************************************************************************
 *  *
 *                                                                             *
 *******************************************************************************/

STATUS
    VIDEOGUARD_GetCAInformation(CA_INFO *ca_info);

STATUS
    VIDEOGUARD_GetCAPriceDisplayFormat(_out_ CA_PRICE_DISPLAY* displayFormat);

/**************************************************/
/* Function: VIDEOGUARD_HandleParentalRatingChange*/
/*                                                */
/* Description: Handles change in parental rating */
/*                            by user             */
/* Returns:                                       */
/*               OK on success                    */
/*               ERROR otherwise                  */
/**************************************************/

STATUS
    VIDEOGUARD_HandleParentalRatingChange(UBYTE newRating);

/************************************************************************/
/* Function: VIDEOGUARD_PostClearScreenMessage                          */
/*                                                                      */
/* Description: To post the clear screen message to videoguard handler. */
/*                                                                      */
/* Returns:  VOID                                                       */
/*                                                                      */
/************************************************************************/
void
    VIDEOGUARD_PostClearScreenMessage(_in_ TAG tag);

/****************************************************************************/
/* Function: VIDEOGUARD_SetSIParentalViewingProblem                         */
/*                                                                          */
/* Description: To update the viewing status with SI parental problem.      */
/*                                                                          */
/* Returns:  STATUS                                                         */
/*                                                                          */
/* Parameters:_in_ PL_CA_EVENT_VIEWING_STATUS *payload                      */
/* Parameters:_in_ PL_CADRM_VIEWING_STATUS *payload			    			*/
/****************************************************************************/
STATUS
    VIDEOGUARD_SetSIParentalViewingProblem(_in_ TAG tag,
                            _in_ PL_CADRM_VIEWING_STATUS *payload);

/****************************************************************************/
/* Function: VIDEOGUARD_MonitorSE                           */
/*                                                                          */
/* Description: Monitors and notify Subscrption expiration                  */
/*                                                                          */
/* Returns:  None                                                           */
/*                                                                          */
/* Parameters:None                      */
/****************************************************************************/
void VIDEOGUARD_MonitorSE(void);

/**************************************************/
/* Function:     ENGAPIVideoguardGetZipCode       */
/*                                                */
/* Description:  Gets the ZipCode                 */
/*                                                */
/* Returns:                                       */
/*               OK on success                    */
/*               ERROR otherwise                  */
/**************************************************/

STATUS
    ENGAPIVideoguardGetZipCode(UBYTE* zipcode_string);


/*********************************************************************/
/* Function: ENGAPIVideoguardRegisterCASystemHandler                 */
/*                                                                   */
/* Description: Notification Handler for CA  Event Updates,          */
/*                                                                   */
/* Returns:                                                          */
/*    void                                                           */
/* Parameters: Handler : Function pointer to handler.                */
/*********************************************************************/
void
    ENGAPIVideoguardRegisterCASystemHandler(_in_ CASystemHandler handler);

#ifdef FEATURE_HDMI_ENABLER
/*********************************************************************/
/* Function: ENGAPIVideoguardIsHDMIServiceAuthorized                 */
/*                                                                   */
/* Description: Get the staus of the HDMI Service Authorized Bit     */
/*                                                                   */
/* Returns:                                                          */
/*        staus of the HDMI Service Authorized Bit                   */
/* Parameters: Handler : NONE                                        */
/*********************************************************************/
BOOLEAN
    ENGAPIVideoguardIsHDMIServiceAuthorized(void);

/*********************************************************************/
/* Function: VIDEOGUARD_ReadHDMIServiceAuthorizedBit                 */
/*                                                                   */
/* Description: Read the HDMI Service Authorized Bit from Smart Card */
/*                                                                   */
/* Returns:                                                          */
/*        staus of HDMI Service Authorized Bit                       */
/* Parameters: Handler : NONE                                        */
/*********************************************************************/
BOOLEAN
    VIDEOGUARD_ReadHDMIServiceAuthorizedBit(void);

/*********************************************************************/
/* Function: VIDEOGUARD_IsEnableHDMIService                          */
/*                                                                   */
/* Description: Get the staus of the HDMI Service                    */
/*                                                                   */
/* Returns:                                                          */
/*        staus of the HDMI Service                                  */
/* Parameters: Handler : NONE                                        */
/*********************************************************************/
BOOLEAN
    VIDEOGUARD_IsEnableHDMIService(void);

/*********************************************************************/
/* Function: VIDEOGUARD_UpdateHDMIServiceAuthorizedStatus            */
/*                                                                   */
/* Description: Set The HDMI Service Authorized Status               */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters: Handler : HDMI Service Authorized Status              */
/*********************************************************************/
void
    VIDEOGUARD_UpdateHDMIServiceAuthorizedStatus(_in_ BOOLEAN hdmi_service_authorized_status);

/*********************************************************************/
/* Function: VIDEOGUARD_UpdateHDMIHotPlugStatus                      */
/*                                                                   */
/* Description: Get The HDMIT Hot Plug Status                        */
/*                                                                   */
/* Returns:    HDMIT Hot Plug Status                                 */
/*                                                                   */
/* Parameters: Handler : NONE                                        */
/*********************************************************************/
BOOLEAN
    VIDEOGUARD_IsHDMIHotPlug(void);

/*********************************************************************/
/* Function: VIDEOGUARD_UpdateHDMIHotPlugStatus                      */
/*                                                                   */
/* Description: Set The HDMIT Hot Plug Status                        */
/*                                                                   */
/* Returns:                                                          */
/*                                                                   */
/* Parameters: Handler : HDMIT Hot Plug Status                       */
/*********************************************************************/
void
    VIDEOGUARD_UpdateHDMIHotPlugStatus(_in_ BOOLEAN hdmi_hotplug_status);

#endif /* FEATURE_HDMI_ENABLER */

#ifdef FEATURE_EPG_COLOURING
void VIDEOGUARD_GetCaPersonalBits(void);

void VIDEOGUARD_ResetCaPersonalBits(void);
#endif

/*********************************************************************/
/* Function: VIDEOGUARD_CheckAndUpdateSkipRegionBlock                                             */
/*                                                                                                                         */
/* Description: Check if there is any change in Skip Region Block and update the same         */
/*                                                                                                                         */
/* Returns:                                                                                                             */
/*                                                                                                                         */
/* Parameters: Boolean: if FALSE: Directly update the skip region block cache without checking*/
/*                    if TRUE: Check if there is any change in the skip region block and then       */
/*                          update the cache if modified.                                                       */
/*********************************************************************/
#ifdef FEATURE_SKIP_CHANNEL_BY_CARDBIT
void VIDEOGUARD_CheckAndUpdateSkipRegionBlock(BOOLEAN is_check_for_updation_required);
#endif

/******************************************************************************/
/* Function: ENGAPIVideoguardGetComponentViewingProblem                       */
/*                                                                            */
/* Description: API to get the viewing problem for the given component type.  */
/*                                                                            */
/* Returns:    STATUS                                                         */
/*                                                                            */
/* Parameters: _in_ ULONG stream_types                                        */
/*             _out_ ULONG* viewing_problem                                   */
/******************************************************************************/
STATUS ENGAPIVideoguardGetComponentViewingProblem(_in_ CONTEXT_ID context_id,
                            _in_ ULONG stream_types,_out_ ULONG* viewing_problem);

/*********************************************************************/
/* Function: VIDEOGUARD_GetCurrentEventViewingStatus                 */
/*                                                                   */
/* Description: API to get the current viewing status                */
/*                                                                   */
/* Returns:    STATUS                                                */
/*                                                                   */
/* Parameters: PL_CADRM_VIEWING_STATUS                               */
/*                                                                   */
/*********************************************************************/
STATUS
    VIDEOGUARD_GetCurrentEventViewingStatus(_in_ TAG private_data, PL_CADRM_VIEWING_STATUS  *pl_ca_event_viewing_status);

/*********************************************************************/
/* Function: VIDEOGUARD_GetCARegionData                              */
/*                                                                   */
/* Description: This function will get the CA region data from the   */
/*              smart card for the specified region                  */
/*                                                                   */
/* Returns:     CA Region Data                                       */
/*                                                                   */
/* Parameters: Region index for which data is required, It can be    */
/*             either CARD_PERSONAL_AREA_A or CARD_PERSONAL_AREA_B   */
/*                                                                   */
/*********************************************************************/
STATUS
    VIDEOGUARD_GetCARegionData(_in_ UBYTE region_block_index, _out_ UBYTE **region_data);

/************************************************************************/
/* Function: ENGAPIVideoguardGetSmartCardPairedStatus                   */
/*                                                                      */
/* Description: API to know whether smartcard is paired to STB          */
/*                                                                      */
/* Returns:     STATUS                                                  */
/* Parameters: _out_ BOOLEAN -  TRUE if card paired                     */
/*                              FALSE if not paired                     */
/************************************************************************/

STATUS
    ENGAPIVideoguardGetSmartCardPairedStatus(_out_ BOOLEAN *is_paired);

/************************************************************************/
/* Function: ENGAPIVideoguardRegistertProximityEnforcementHandler       */
/*                                                                      */
/* Description: API to remove the ProximityEnforcementHandler handler   */
/*                                                                      */
/* Returns:     void                                                    */
/* Parameters: _in_    ProximityEnforcementHandler                      */
/*                                                                      */
/************************************************************************/
void ENGAPIVideoguardRegistertProximityEnforcementHandler(_in_ ProximityEnforcementHandler handler);

/*********************************************************************/
/* Function:  ENGAPIVideoguardGetCASubscriptionStatus                */
/*                                                                   */
/* Description: Get the CA subscription status for the given CA      */
/*              Service ID.                                          */
/*                                                                   */
/* Parameters: _IN_ ca_service_id : ca service id whose subscription */
/*                                  status has to be fetched.        */
/*             _OUT_ subscription_status : CA subsscription status   */
/*              CA_INVALID_SUBSCRIPTION or CA_VALID_SUBSCRIPTION.    */
/* Returns:    STATUS - OK on success                                */
/*                      ERROR, otherwise.                            */
/*********************************************************************/
STATUS ENGAPIVideoguardGetCASubscriptionStatus(_in_ USHORT ca_service_id,
                                _out_ SUBSCRIPTION_STATUS *subscription_status);

/************************************************************************/
/* Function: ENGAPIVideoguardRegisterSEHandler                          */
/*                                                                      */
/* Description: API to remove the SubscriptionExpirationHandler handler   */
/*                                                                      */
/* Returns:     void                                                    */
/* Parameters: _in_    SubscriptionExpirationHandler                      */
/*                                                                      */
/************************************************************************/
void ENGAPIVideoguardRegisterSEHandler(_in_ SubscriptionExpirationHandler handler);

/************************************************************************/
/* Function: ENGAPIVideoguardRegisterTMSSEHandler                       */
/*                                                                      */
/* Description: API to remove the SubscriptionExpirationHandler handler   */
/*                                                                      */
/* Returns:     void                                                    */
/* Parameters: _in_    SubscriptionExpirationHandler                      */
/*                                                                      */
/************************************************************************/
void ENGAPIVideoguardRegisterTMSSEHandler(_in_ SubscriptionExpirationHandler handler);

/************************************************************************/
/* Function: ENGAPIVideoguardGetSubscriptionEndDate                     */
/*                                                                      */
/* Description: Get subscription(aka low balance date) end date  of  OPPV */
/*              Enable service                                          */
/*                                                                      */
/* Returns: ULONG - End date in seconds                                 */
/* Parameters: void                                                     */
/*                                                                      */
/************************************************************************/
ULONG ENGAPIVideoguardGetSubscriptionEndDate(void);

/************************************************************************/
/* Function: ENGAPIVideoguardSetExpirationDetailsViewed                 */
/*                                                                      */
/* Description: Function to inform Engine that user has watched         */
/*              Expiration details of the current service. The Prepaid  */
/*              notification will not be sent to EPG for the same       */
/*              service for "D days" (which is specified in the Data2IRD*/
/*              EMM by broadcaster) or duration specified by user, once */
/*              this function is called.                                */
/*                                                                      */
/* Returns: void                                                        */
/* Parameters: void                                                     */
/*                                                                      */
/************************************************************************/
void ENGAPIVideoguardSetExpirationDetailsViewed(void);

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
/*********************************************************************/
/* Function: ENGAPIVideoGuardRegisterQRCodeResponseHandler           */
/*                                                                   */
/* Description: Notification Handler for QR code response            */
/*                                                                   */
/* Returns:                                                          */
/*    void                                                           */
/* Parameters: handler : Function pointer to handler.                */
/*********************************************************************/
void ENGAPIVideoGuardRegisterQRCodeResponseHandler(_in_ QRCodeResponseHandler handler);

/*********************************************************************/
/* Function: ENGAPIVideoguardRequestQRCode                           */
/*                                                                   */
/* Description: QR code generate function                            */
/*                                                                   */
/* Returns: STATUS. OK in success case and ERROR in failure          */
/*                                                                   */
/* Parameters: request_type : Generate QR code request type          */
/*             option_tag   : Option tag                             */
/*             evt_ref      : event reference                        */
/*********************************************************************/
STATUS ENGAPIVideoguardRequestQRCode(_in_ USHORT request_type, _in_ TAG *option_tag,
                                     _in_ DVB_EVENT_REF evt_ref);

/*********************************************************************/
/* Function: ENGAPIVideoguardRegrPurchaseCredentialsUpdateCb         */
/*                                                                   */
/* Description: Notification Handler for purchase credential updates */
/*                                                                   */
/* Returns:    void                                                  */
/*                                                                   */
/* Parameters: _in_ handler                                          */
/*********************************************************************/
void ENGAPIVideoguardRegrPurchaseCredentialsUpdateCb(
    _in_ PurchaseCredentialUpdateHandler handler);
#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */

/************************************************************************/
/* Function: VIDEOGUARD_IsSEMonitorStartRequired                        */
/*                                                                      */
/* Description:                                                         */
/*                                                                      */
/* Returns: BOOLEAN - True:Required False:Not Required                  */
/* Parameters: void                                                     */
/*                                                                      */
/************************************************************************/
BOOLEAN VIDEOGUARD_IsSEMonitorStartRequired(void);

/******************************************************************************/
/* Function: VIDEOGUARD_IsPreferredComponent                                  */
/*                                                                            */
/* Description: API to know whether the given CA component is preferred       */
/*              component for the given service.                              */
/*                                                                            */
/* Parameters: _in_ LOCATOR - Service Locator.                                */
/*             _in_ ULONG   - stream_type in PL_CADRM_VIEWING_STATUS          */
/*                            sent by CASM.                                   */
/* Returns:     BOOLEAN: TRUE, if it is a preferred component.                */
/*                       FALSE Otherwise.                                     */
/******************************************************************************/
BOOLEAN VIDEOGUARD_IsPreferredComponent(_in_ LOCATOR *loc, _in_ ULONG stream_type);

/******************************************************************************/
/* Function: VIDEOGUARD_GetXTVCapabilityStatus                                */
/*                                                                            */
/* Description: API to know current XTV capability status                     */
/*                                                                            */
/* Parameters: VOID                                                           */

/* Returns:     BOOLEAN: TRUE, If card is support the XTV functionality.      */
/*                       FALSE Otherwise.                                     */
/******************************************************************************/
BOOLEAN VIDEOGUARD_GetXTVCapabilityStatus(void);

/******************************************************************************/
/* Function: VIDEOGUARD_IsCurrentServiceScrambled                             */
/*                                                                    ......  */
/* Description: API to get current event is scrambled or not                  */
/*                                                                            */
/* Parameters: VOID                                                           */

/* Returns:     BOOLEAN: TRUE, if current event is scrambled      */
/*                       FALSE Otherwise.                                     */
/******************************************************************************/
BOOLEAN VIDEOGUARD_IsCurrentServiceScrambled(void);

/******************************************************************************/
/* Function: VIDEOGUARD_GetCardErrorStatus                                                         */
/*                                                                            */
/* Description: API to get the  card error status for current tuned scrambled event        */
/*                                                                            */
/* Parameters: VIDEOGUARD_CARD_ERR_STATE - card not inserted/not paired/xtv not support   */
/* Returns: STATUS                                                            */
/******************************************************************************/
STATUS VIDEOGUARD_GetCardErrorStatus(_out_ VIDEOGUARD_CARD_ERR_STATE *card_err_status);

/******************************************************************************/
/* Function: VIDEOGUARD_TriggerLastCAStatus                                   */
/*                                                                            */
/* Description: API to trigger the last CA Status to Application.             */
/*                                                                            */
/*                                                                            */
/* Parameters: void                                                           */
/*                                                                            */
/*                                                                            */
/* Returns: OK if success else ERROR.                                         */
/*                                                                            */
/******************************************************************************/
STATUS VIDEOGUARD_TriggerLastCAStatus(void);

/******************************************************************************/
/* Function: VIDEOGUARD_PropagateEvent                                        */
/*                                                                            */
/* Description: API to propagate the system event which is handled by the     */
/*              ITV Engine.                                                   */
/*                                                                            */
/*                                                                            */
/* Parameters: _in_ ULONG event                                               */
/*             _in_ void *payload                                             */
/*                                                                            */
/* Returns: OK if success else ERROR.                                         */
/*                                                                            */
/******************************************************************************/
STATUS
    VIDEOGUARD_PropagateEvent (_in_ ULONG event, _in_ void *payload);


/******************************************************************************/
/* Function: VIDEOGUARD_HandleStreamStop                                           */
/*                                                                            */
/* Description: Function clears viewing status, purchase status and unknown ca system ID */
/*                                                                            */
/* Parameters: void                                                           */
/* Returns: void                                                              */
/******************************************************************************/
void VIDEOGUARD_HandleStreamStop (_in_ CONTEXT_ID context_id);

/************************************************************************************/
/*                                                                                  */
/*  Function    : VIDEOGUARD_IsCAPersonalBitSet                                     */
/*                                                                                  */
/*  Description : Function checks given bit is set or not in the specified Region   */
/*                block                                                             */
/*                                                                                  */
/*  Parameters  : _in_ UBYTE- region_block_index                                    */
/*                _in_ UBYTE- region_bit_location                                   */
/*                                                                                  */
/*  Returns     : BOOLEAN - returns TRUE if bit is set                              */
/*                          FALSE Otherise                                          */
/*                                                                                  */
/************************************************************************************/
BOOLEAN
    VIDEOGUARD_IsCAPersonalBitSet(_in_ UBYTE region_block_index , _in_ USHORT region_bit_location);

/************************************************************************************/
/*                                                                                  */
/*  Function    : VIDEOGUARD_GetCatalogId                                           */
/*                                                                                  */
/*  Description : Function provides catalog id from smart card                      */
/*                                                                                  */
/*                                                                                  */
/*  Parameters  : _out_ ULONG*- catalog_Id                                          */
/*                                                                                  */
/*                                                                                  */
/* Returns: STATUS                                                            */
/******************************************************************************/
STATUS VIDEOGUARD_GetCatalogId(_out_ ULONG *catalog_Id);

/******************************************************************************/
/* Function: VIDEOGUARD_GetVGViewingProblemMsgPriority                        */
/*                                                                            */
/* Description: Function to get the highest priority problem priority         */
/*                    and message number                                      */
/*                                                                            */
/* Parameters:  _in_ ULONG* ca_problem                                        */
/*              _in_ USHORT type                                              */
/*              _out_ ULONG *msg_priority                                     */
/*              _out_ ULONG *msg_number                                       */
/*                                                                            */
/* Returns: STATUS                                                            */
/******************************************************************************/
STATUS VIDEOGUARD_GetVGViewingProblemMsgPriority( _in_ ULONG* ca_problem,
    _in_ USHORT type, _out_ ULONG *msg_priority, _out_ ULONG *msg_number);


/******************************************************************************/
/* Function: VIDEOGUARD_GetCAPurchaseProblemCAMsgPriority                     */
/*                                                                            */
/* Description: Function to get the highest priority purchase problem priority*/
/*                    and message number                                      */
/*                                                                            */
/* Parameters:  _in_ ULONG* ca_problem                                        */
/*              _in_ UBYTE ca_problem_len                                     */
/*              _out_ ULONG *msg_priority                                     */
/*              _out_ ULONG *msg_number                                       */
/*                                                                            */
/* Returns: STATUS                                                            */
/******************************************************************************/
STATUS VIDEOGUARD_GetCAPurchaseProblemCAMsgPriority(_in_ ULONG* ca_problem,
            _in_ UBYTE ca_problem_len,_out_ ULONG *msg_priority, _out_ ULONG *msg_number);

/*********************************************************************/
/* Function: VIDEOGUARD_HandleBouquetOffsetEMM                       */
/*                                                                   */
/* Description:update teh bouquet offset sent by EMM                 */
/*                                                                   */
/* Returns:    status                                                */
/*                                                                   */
/* Parameters: payload from EMM                                      */
/*********************************************************************/
STATUS VIDEOGUARD_HandleBouquetOffsetEMM(_in_ void* payload);

/*********************************************************************/
/* Function: VIDEOGUARD_EnableIPBouquetFromUPM                       */
/*                                                                   */
/* Description: Method enables the bouquet with CORE.                */
/*              following sequence.                                  */
/*              This method is only called for IP BAT to collect     */
/*              QAM and alternate IP services from CMDC for          */
/*              network live pause feature. This IP BAT is received  */
/*              from UPM as part of provisioing information.         */
/*                                                                   */
/* Parameters: _in_ USHORT new_bouquet_id                            */
/*                                                                   */
/* Returns: STATUS - OK if success else ERROR.                       */
/*********************************************************************/
STATUS VIDEOGUARD_EnableIPBouquetFromUPM(_in_ USHORT new_bouquet_id);


/*********************************************************************/
/* Function: VIDEOGUARD_EnableBouquet                                */
/*                                                                   */
/* Description: Method enables the bouquet with CORE in the          */
/*              following sequance.                                  */
/*              1. It disables the old bouquet which is stored in    */
/*                 global variable f_active_bouquet_ids. If the box  */
/*                 type is hybrid(SAT & IP) i.e. the number of front */
/*                 ends are two then it disables both the bouquet    */
/*                 ( actual bouquet & actual bouquet + offset).      */
/*              2. It sets the new_bouquet_id in the global variable */
/*                 f_active_bouquet_ids,if input param is_new_bouquet*/
/*                 value is TRUE.                                    */
/*              3. It enables the new bouquet id which is now stored */
/*                 in global variable f_active_bouquet_ids as well.  */
/*                 If the box type is hybrid(SAT & IP) i.e. the      */
/*                 number of front ends are two then it enables both */
/*                 bouquets(actual bouquet & actual bouquet+offset). */
/*              Note : Above sequences are required to maintain the  */
/*                     old behaviour of enabling the bouquet.        */
/*                                                                   */
/* Parameters: _in_ USHORT new_bouquet_id                            */
/*             _in_ BOOLEAN is_new_bouquet                           */
/*                                                                   */
/* Returns: STATUS - OK if success else ERROR.                       */
/*********************************************************************/
STATUS VIDEOGUARD_EnableBouquet(_in_ USHORT new_bouquet_id,
    _in_ BOOLEAN is_new_bouquet);

/******************************************************************************
Function    :   VIDEOGUARD_CaOverrideClearModePermission

Description :   This function is used to override CA clear mode permission on FTA
                content. Changes will be applicable to new xconnection created
                after call is made. If set CASM ignores varifier clear status and
                allows FTA playback. If reset it considers varifier status.

Parameters  :   _in_ BOOLEAN waiver

Returns     :   void

******************************************************************************/
void VIDEOGUARD_CaOverrideClearModePermission(_in_ BOOLEAN waiver);

/*********************************************************************/
/* Function: VIDEOGUARD_HandleSubscriptionExpirationEMM              */
/*                                                                   */
/* Description: Update the subscription expiration config params     */
/*                                                                   */
/* Returns:    STATUS                                                 */
/*                                                                   */
/* Parameters: payload from Data2IRD EMM                             */
/*********************************************************************/
STATUS VIDEOGUARD_HandleSubscriptionExpirationEMM(_in_ void* payload);

/*********************************************************************/
/* Function: VIDEOGUARD_HandlePurchaseDenialEMM                      */
/*                                                                   */
/* Description: Handling the purchase denial EMM request for retrying*/
/*              the purchase request for the failed items and        */
/*              resuming the suspended session                       */
/*                                                                   */
/* Returns:    status. OK in success case and ERROR in failure       */
/*                                                                   */
/* Parameters: _in_ UBYTE *payload                                   */
/*********************************************************************/
STATUS VIDEOGUARD_HandlePurchaseDenialEMM(_in_ UBYTE *payload);

/*********************************************************************/
/* Function: VIDEOGUARD_HandlePrepaidServiceExpirationEMM            */
/*                                                                   */
/* Description: Handling the prepaid service expiration EMM request  */
/*              and update to NVRMA                                  */
/*                                                                   */
/* Returns:    status. OK in success case and ERROR in failure       */
/*                                                                   */
/* Parameters: _in_ UBYTE *payload                                   */
/*********************************************************************/
STATUS VIDEOGUARD_HandlePrepaidServiceExpirationEMM(_in_ void* payload);

#ifdef FEATURE_HYBRID_SERVICE_LIST
/******************************************************************************
Function : VIDEOGUARD_ChangeBouquet

Description : Method to changes the bouquet based on the old front ends (stored
              in the NVRAM/CORE) and new front ends (requested by application
              to store in NVRAM).

Parameters : _in_ ULONG *old_front_end_types
             _in_ USHORT old_num_of_front_end
             _in_ ULONG *new_front_end_type
             _in_ USHORT new_num_of_front_end

Returns : void
******************************************************************************/
void VIDEOGUARD_ChangeBouquet(_in_ ULONG *old_front_end_types,
    _in_ USHORT old_num_of_front_end, _in_ ULONG *new_front_end_type,
    _in_ USHORT new_num_of_front_end);
#endif /*FEATURE_HYBRID_SERVICE_LIST*/

/*********************************************************************/
/* Function: VIDEOGUARD_NotifyPurchaseStatus                         */
/*                                                                   */
/* Description: Notify the purchase status                           */
/*                                                                   */
/* Returns:   : None                                                 */
/*                                                                   */
/* Parameters : _in_ ULONG     xprog_id,                             */
/*              _in_ USHORT    purchase_type,                        */
/*              _in_ BOOLEAN   purchase_status                       */
/*********************************************************************/
void VIDEOGUARD_NotifyPurchaseStatus(_in_ ULONG     xprog_id,
                                     _in_ USHORT    purchase_type,
                                     _in_ BOOLEAN   purchase_status);

/*********************************************************************/
/* Function: VIDEOGUARD_UpdatePurchaseStatus                         */
/*                                                                   */
/* Description: To update purchase status on Xpush purchase        */
/*                                                                   */
/* Returns:   : None                                                 */
/*                                                                   */
/* Parameters : _in_ DVB_EVENT_REF *event_ref                        */
/*********************************************************************/
void VIDEOGUARD_UpdatePurchaseStatus(_in_ DVB_EVENT_REF *event_ref);


/*********************************************************************/
/* Function: VIDEOGUARD_SetBouquetId                                */
/*                                                                   */
/* Description:  Sets the bouquet id i.e., f_active_bouquet_ids    */
/*                                                      */
/*                                                                   */
/* Returns:                                                          */
/*            nothing                                                       */
/* Parameters:                                                       */
/*  USHORT           bouquet_id.                             */
/*********************************************************************/
void VIDEOGUARD_SetBouquetId(_in_ USHORT bouquet_id);

/******************************************************************************
Function : VIDEOGUARD_GetBouquetOffsetForHybrid

Description : Method gets the bouquet offset for hybrid build.

Parameters :  Nil

Returns : USHORT
******************************************************************************/

USHORT VIDEOGUARD_GetBouquetOffsetForHybrid (void);

/******************************************************************************
Function : VIDEOGUARD_EnableBouquetID

Description : Method gets the bouquet id for hybrid build.

Parameters :  Nil

Returns : USHORT
******************************************************************************/
STATUS VIDEOGUARD_EnableBouquetID( _in_ USHORT bouquet_id );

/*******************************************************************************
 *
 *  Function Name   : VIDEOGUARD_GetDefaultPrivateData
 *  Description         : Gets the Default private data, currently thisis the context ID
 *  Parameters          : _in_ TAG *data
 *  Changes             :
 *  Returns             : STATUS, OK on success, ERROR on failure
 *
 ******************************************************************************/
STATUS
    VIDEOGUARD_GetDefaultPrivateData(_in_ TAG *data);

/*******************************************************************************
 *
 *  Function Name   : VIDEOGUARD_IsSystemStateUpdateRequired
 *  Description         : Chenks whether system state needs to be updated
 *  Parameters          : _in_ TAG *tag, _out_ BOOLEAN update
 *  Changes             :
 *  Returns             : STATUS, OK on success, ERROR on failure
 *
 ******************************************************************************/
STATUS VIDEOGUARD_IsSystemStateUpdateRequired(_in_ TAG tag, _out_ BOOLEAN *update);

#ifdef FEATURE_ENABLE_QR_CODE_SUPPORT
/*********************************************************************/
/* Function: VIDEOGUARD_HandleQRCodeCallbackEMM                      */
/*                                                                   */
/* Description: Handling purchase credential update status           */
/*                                                                   */
/* Returns:    status. OK in success case and ERROR in failure       */
/*                                                                   */
/* Parameters: _in_ void *payload                                    */
/*********************************************************************/
STATUS VIDEOGUARD_HandleQRCodeCallbackEMM(_in_ void *payload);
#endif /* FEATURE_ENABLE_QR_CODE_SUPPORT */

/******************************************************************************/
/* Function: VIDEOGUARD_MapRequestIdToEventRef                                */
/*                                                                            */
/* Description: To function maps the given Request Id to Event Reference      */
/*                                                                            */
/* Returns:   : None                                                          */
/*                                                                            */
/* Parameters : _out_ DVB_EVENT_REF *event_ref                                */
/*              _in_ USHORT request_id                                        */
/******************************************************************************/
STATUS VIDEOGUARD_MapRequestIdToEventRef(_in_ USHORT request_id, _out_ DVB_EVENT_REF* event_ref);

/******************************************************************************/
/* Function: VIDEOGUARD_IsLocatorPresentInRequestTable                        */
/*                                                                            */
/* Description: This function gets request id of passed locator, if present   */
/*                                                                            */
/* Returns:   : BOOLEAN                                                       */
/*                                                                            */
/* Parameters : _in_ LOCATOR *locator                                         */
/*              _out_ USHORT *request_id                                      */
/*              _out_ USHORT *slot_index                                      */
/******************************************************************************/
BOOLEAN VIDEOGUARD_IsLocatorPresentInRequestTable(_in_ LOCATOR *locator,
    _out_ USHORT *request_id, _out_ USHORT *slot_index);

/******************************************************************************/
/* Function: VIDEOGUARD_AddEntryInRequestTable                             	  */
/*                                                                            */
/* Description: This function add an entry into the request table             */
/*                                                                            */
/* Returns:   : STATUS                                                        */
/*                                                                            */
/* Parameters : _in_ LOCATOR *loc                                             */
/*              _in_ PURCHASE_STATUS_CB_INFO *cb_info                          */
/*              _out_ DVB_EVENT_REF *evt_ref                                  */
/******************************************************************************/
STATUS VIDEOGUARD_AddEntryInRequestTable(_in_ LOCATOR                 *loc,
                                         _in_ PURCHASE_STATUS_CB_INFO *cb_info,
                                         _out_ DVB_EVENT_REF          *evt_ref);

/******************************************************************************/
/* Function: VIDEOGUARD_CheckAndUpdateCSB                                   */
/*                                                                            */
/* Description: This function is the used to reset the Cumulative spending    */
/*              balance auto reset                                            */
/*                                                                            */
/* Returns:   : STATUS                                                        */
/*                                                                            */
/* Parameters : void                                                          */
/******************************************************************************/
STATUS VIDEOGUARD_CheckAndUpdateCSB(void);

/**************************************************************************/
/* Function: VIDEOGUARD_HandlePassiveStandby                              */
/*                                                                        */
/* Description: Function to reset and re-initialize the VIDEOGUARD module */
/*              data on entering to and resuming from passive standby     */
/*              suspend mode.                                             */
/*                                                                        */
/* Returns: returns OK if success, else ERROR on failure                  */
/*                      :                                                 */
/* Parameters:  _in_ OPERATING_MODES stb operating mode                   */
/**************************************************************************/
STATUS VIDEOGUARD_HandlePassiveStandby(_in_ OPERATING_MODES mode);

/*******************************************************************************
 *
 *  Function Name   : ENGAPIVideoguardGetTPFTASubscriptionStatus
 *  Description     : This function is used to pass information parameters from the
 *                    CA Module to application about the TP Viewing enabled/disabled status.
 *  Returns         : BOOLEAN TRUE - If user has subscribed to watch third party FTA
 *                   services,FALSE - if not subscribed/on expiration of subscription.
 ******************************************************************************/
BOOLEAN ENGAPIVideoguardGetTPFTASubscriptionStatus(void);


#ifdef FEATURE_ACCOUNT_BALANCE
#if EPGE_NV_ENABLE_ACCOUNT_BALANCE_EX
/*******************************************************************************
 *
 *  Function Name   : VIDEOGUARD_HandleAccountBalanceUpdateEMMEx
 *  Description         : Handles the EMM recieved for generic account
 *                  balance info update
 *  Parameters          : _in_ void* payload
 *  Changes             :
 *  Returns             : STATUS, OK on success, ERROR on failure
 *
 ******************************************************************************/
STATUS VIDEOGUARD_HandleAccountBalanceUpdateEMMEx(_in_ void* payload);
#endif
/*******************************************************************************
 *
 *  Function Name   : VIDEOGUARD_HandleAccountBalanceUpdateEMM
 *  Description         : Handles the EMM recieved for account balance info upate
 *  Parameters          : _in_ void* payload
 *  Changes             :
 *  Returns             : STATUS, OK on success, ERROR on failure
 *
 ******************************************************************************/
STATUS VIDEOGUARD_HandleAccountBalanceUpdateEMM(_in_ void* payload);
#endif /* FEATURE_ACCOUNT_BALANCE */

#ifdef FEATURE_ENABLE_HEP_SUPPORT

/*****************************************************************************************
 * Function:        ENGAPIVideoguardRegrHEPAuthorizationUpdateHandler
 * Description:     Notification Handler for authorization status updates.
 * Returns:          None.
 * Parameters:      _in_ handler  the CB method to be invoked on receiving notification from low level layer .
 *****************************************************************************************/

void ENGAPIVideoguardRegrHEPAuthorizationUpdateHandler(_in_ PurchaseHEPAuthorizationUpdateHandler handler);

#endif /* FEATURE_ENABLE_HEP_SUPPORT */


/*********************************************************************/
/* Function:  ENGAPIVideoguardGetServiceBitmapBlock                      */
/*                                                                   */
/* Description: Read the Service Bitmap Data from CASM                 */
/*                                                                   */
/* Returns:                                                          */
/*     TRUE if the Read operation is allowed, FALSE otherwise        */
/********************************************************************/

STATUS
    ENGAPIVideoguardGetServiceBitmapBlock(_in_ USHORT slot,
    _out_ UBYTE* output_data, _out_ ULONG* output_data_size);

/*********************************************************************/
/* Function:  ENGAPIVideoguardGetPPVSeries                      */
/*                                                                   */
/* Description: PPV series Data from CASM                 */
/*                                                                   */
/* Returns:                                                          */
/*     TRUE if the Read operation is allowed, FALSE otherwise        */
/********************************************************************/

STATUS
    ENGAPIVideoguardGetPPVSeries(_in_ USHORT slot,
    _out_ UBYTE* output_data, _out_ ULONG* output_data_size);

/*********************************************************************/
/* Function:  ENGAPIVideoguardGetOPPVTable                      */
/*                                                                   */
/* Description: OPPV table Data from CASM                 */
/*                                                                   */
/* Returns:                                                          */
/*     TRUE if the Read operation is allowed, FALSE otherwise        */
/********************************************************************/

STATUS
	ENGAPIVideoguardGetOPPVTable(_in_ USHORT slot,
	_out_ UBYTE* output_data, _out_ ULONG* output_data_size);

/*********************************************************************/
/* Function:  ENGAPIVideoguardReadExtDiagData                      */
/*                                                                   */
/* Description: Read the Diagnostic Data from CASM                 */
/*                                                                   */
/* Returns:                                                          */
/*     TRUE if the Read operation is allowed, FALSE otherwise        */
/********************************************************************/

STATUS
    ENGAPIVideoguardReadExtDiagData(_in_ USHORT parameter_type,
    _out_ UBYTE* output_data, _out_ ULONG* output_data_size);

#ifdef FEATURE_GENIE_SUPPORT
/*********************************************************************/
/* Function: VIDEOGUARD_SetSmartCardIDForGenieSimulation             */
/*                                                                   */
/* Description: set the current smart card id                        */
/*                                                                   */
/* Returns: void                                                     */
/*                                                                   */
/* Parameters: card_id                                               */
/*                                                                   */
/*********************************************************************/

void VIDEOGUARD_SetSmartCardIDForGenieSimulation(_in_ ULONG card_id);
#endif /* FEATURE_GENIE_SUPPORT */


/**********************************************************************/
/* Function:        VIDEOGUARD_GetCardActivatedStatus                 */
/*                                                                    */
/* Description:     Get the card activated status .                   */
/*                                                                   */
/* Returns:         BOOLEAN TRUE: if card is activated                */
/*                  BOOLEAN FALSE if card is Not active               */
/**********************************************************************/

BOOLEAN ENGAPIVideoguardIsCardActivated(void);

#if (defined FEATURE_IP_CMDC_CLIENT && defined SELECT_CMDC_HOST_USING_CA_SERVICE)

/**********************************************************************/
/* Function:        VIDEOGUARD_HandleCMDCHostHeaderOverride           */
/*                                                                    */
/* Description:     Handle Host header changes for CMDC.              */
/*                                                                    */
/* Returns:         Void                                              */
/**********************************************************************/
void VIDEOGUARD_HandleCMDCHostHeaderOverride(void);
#endif /* FEATURE_IP_CMDC_CLIENT && SELECT_CMDC_HOST_USING_CA_SERVICE */

/**********************************************************************/
/* Function:        VIDEOGUARD_GetParentalRating                      */
/*                                                                    */
/* Description:     Fetches the parental rating for videoguard moulde */
/*                                                                    */
/* Returns:         Void                                              */
/**********************************************************************/
STATUS VIDEOGUARD_GetParentalRating(_in_ TAG private_data , UBYTE *parental_rating);
CADRM_ENCRYPTION_TYPE VIDEOGUARD_GetEnryptionType(CONTEXT_ID context_id);

#ifdef FEATURE_EPGE_UPNP_DEVICE_SETTINGS
/**********************************************************************/
/* Function:        VIDEOGUARD_ResetCachedDomainID                    */
/*                                                                    */
/* Description:     Reset the cached domainID                         */
/*                                                                    */
/* Returns:         Void                                              */
/**********************************************************************/
void VIDEOGUARD_ResetCachedDomainID(void);

#endif /* FEATURE_EPGE_UPNP_DEVICE_SETTINGS */

/**********************************************************************/
/* Function:        VIDEOGUARD_GetDomainId                            */
/*                                                                    */
/* Description:     Fetches the domain ID from DRMA/NVRAM             */
/*                                                                    */
/* Returns:         STATUS, OK on success, ERROR on failure           */
/**********************************************************************/
STATUS VIDEOGUARD_GetDomainId(_out_ UBYTE *domain_id, _in_out_ USHORT *domain_id_len);

/*********************************************************************/
/* Function:  ENGAPIVideoguardGetCASubscriptionMonitoringStatus      */
/*                                                                   */
/* Description: Get the CA subscription status for overall slot      */
/*                                                                   */
/* Parameters:  SUBSCRIPTION_STATUS - CA_INVALID_SUBSCRIPTION or     */
/*                      CA_VALID_SUBSCRIPTION                        */
/*                                                                   */
/* Returns:    STATUS - OK on success or                             */
/*                      NOT_OK on failure                            */
/*********************************************************************/
STATUS ENGAPIVideoguardGetCASubscriptionMonitoringStatus(SUBSCRIPTION_STATUS *subscription_status);

/*********************************************************************/
/* Function:  ENGAPIVideoguardSetWhitelistedFTAServices              */
/*                                                                   */
/* Description: Set the Whitelist FTA list to casm to allow          */
/*                       irrespective of CA clear mode bit           */
/* Parameters:  DVB_EVENT_REF - DVB Event triplet information        */
/*              no_of_services - number of service information passed*/
/*                                                                   */
/* Returns:    STATUS - OK on success or                             */
/*                      NOT_OK on failure                            */
/*********************************************************************/
STATUS ENGAPIVideoguardSetWhitelistedFTAServices(DVB_EVENT_REF* event_ref, UBYTE no_of_services);

/**************************************************************************************************
 * Function: VIDEOGUARD_FutureEventEnquiryWithCb
 *
 * Description:
 *          Make CA Enquiry for a future event and the specified callback will be called.
 * Returns:
 *          OK if successful. ERROR otherwise.
 *
 * Parameters:
 *      LOCATOR* locator IN: The event for which enquiry is to be made.
 *      UBYTE* str_fecm IN: FECM buffer
 *      PURCHASE_STATUS_CB_INFO *cb_info IN: callback details
 *
 *************************************************************************************************/
STATUS VIDEOGUARD_FutureEventEnquiryWithCb(_in_ LOCATOR                 *locator,
                                           _in_ UBYTE                   *str_fecm,
                                           _in_ PURCHASE_STATUS_CB_INFO *cb_info);

/*********************************************************************/
/* Function: VIDEOGUARD_UpdateSkipChannelsBySubscriptionStatus                                             */
/*                                                                                                                         */
/* Description: Update if there is any change in Skip channels due to change in bit or
/*                                            subscription status  and update the same         */
/*                                                                                                                         */
/* Returns:                                                                                                             */
/*                                                                                                                         */
/* Parameters:                                                         */
/*                                                                     */
/*********************************************************************/
#ifdef FEATURE_SKIP_CHANNEL_BY_SUBSCRIPTION_STATUS
void VIDEOGUARD_UpdateSkipChannelsBySubscriptionStatus();

/*********************************************************************/
/* Function:  VIDEOGUARD_UpdateDiagnosticInfo              */
/*                                                                   */
/* Description: Updates the diagnostic info with Browse Subscribed   */
/*                       Channel List Bit set/not set info           */
/* Parameters:  UBYTE *  diaginfo_bufferF                            */
/*              USHORT - buffer_size                                 */
/*                                                                   */
/*********************************************************************/
void VIDEOGUARD_UpdateDiagnosticInfo(UBYTE *diaginfo_buffer, USHORT buffer_size);
#endif

/*********************************************************************/
/* Function:  ENGAPIVideoGuardRegisterRtnUpdateHandler               */
/*                                                                   */
/* Description: Method to register for getting RTN update notification*/
/*                                                                   */
/* Parameters:  RTNUpdateHandler handler                             */
/*                                                                   */
/*********************************************************************/
void ENGAPIVideoGuardRegisterRtnUpdateHandler(_in_ RTNUpdateHandler handler);

/*********************************************************************/
/* Function:  ENGAPIVideoGuardGetCustomerInfo                        */
/*                                                                   */
/* Description: Method to get the customer info and RTN from iVG.    */
/*              customer_id of size SUBSCRIBER_URI_MAX_LENGTH        */
/*              rtn_string of size RTN_LENGTH                        */
/*                                                                   */
/* Parameters:  UBYTE   *customer_id                                 */
/*              UBYTE   *rtn_string                                  */
/*********************************************************************/
STATUS ENGAPIVideoGuardGetCustomerInfo(_out_ UBYTE *customer_id, _out_ UBYTE *rtn_string);

/*********************************************************************/
/* Function:  VIDEOGUARD_HandleRtnUpdated                            */
/*                                                                   */
/* Description: Handling on RTN update                               */
/* Parameters:  void    *payload                                     */
/*                                                                   */
/*********************************************************************/
void VIDEOGUARD_HandleRtnUpdated(_in_ void *payload);
/************************************************************************/
/* Function: ENGAPIVideoguardRegisterWatermarkHandler                   */
/*                                                                      */
/* Description: API to register the watermark event handler             */
/*                                                                      */
/* Returns:     void                                                    */
/* Parameters: _in_    WatermarkHandler                                 */
/*                                                                      */
/************************************************************************/
void ENGAPIVideoguardRegisterWatermarkHandler(_in_ WatermarkHandler handler);

/******************************************************************************/
/* Function: VIDEOGUARD_TriggerLastWatermarkEvent                             */
/*                                                                            */
/* Description: API to trigger the last Watermark event to Application.       */
/*                                                                            */
/*                                                                            */
/* Parameters: void                                                           */
/*                                                                            */
/*                                                                            */
/* Returns:  void                                                             */
/*                                                                            */
/******************************************************************************/
void VIDEOGUARD_TriggerLastWatermarkEvent(void);

/******************************************************************************/
/* Function: VIDEOGUARD_GetLowBalanceType                                     */
/*                                                                            */
/* Description: Get current low balance type                          .       */
/*                                                                            */
/*                                                                            */
/* Parameters: _in_ threshold_type                                            */
/*                                                                            */
/*                                                                            */
/* Returns:  STATUS                                                            */
/*                                                                            */
/******************************************************************************/
STATUS VIDEOGUARD_GetLowBalanceType(_in_ LOWBALNCE_THRESHOLD_TYPE *threshold_type);


#endif /*_VIDEOGUARD_H_*/

