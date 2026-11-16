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
*  File Name           :  ApiCaGen.h
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Include file for Generic Application - CA Interface
*                       :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*    08.01.96 - v1.0        Initial version.
*
*  $Revision:   1.28  $$Author:   prakashk  $$Date:   Jul 26 2007 09:42:40  $
*
******************************************************************************/

#ifndef APICAGEN_H
#define APICAGEN_H

/*! \file apicagen.h
 *  \brief API for Generic Application - CA Interface.
 */

#ifndef GCA_STATUS_DEFINED
#include <stdint.h>
/**************
 *  Defines         *
 **************/

/*! \ingroup apicagen_defines
 * @{
 */
#define GCA_STATUS_DEFINED /*!<  Status of Generic Conditional Access(GCA) defined */
/*! @} */

/*! \ingroup apicagen_typedefs
 * @{
 */
/*! \brief  Return Status*/
typedef int GCA_STATUS;
/*! @} */
#endif

/*! \ingroup apicagen_events
 * @{
 */
/*** CA event IDs ***/
#define EV_CA_EVENT                                 (0x00061000UL)
        /*!< Conditional Access(CA) Event */
#define EV_CA_EVENT_MSK                             (0xFFFFF000UL)
        /*!< Event for Conditional Access(CA) mask  */
#define EV_CA_EVENT_ACCOUNT_CONFIG                  (0x00061001UL)
        /*!< Event for Conditional Access(CA) account configuration  */
#define EV_CA_EVENT_VIEWING_STATUS                  (0x00061002UL)
        /*!< Event for Conditional Access(CA) viewing status  */
#define EV_CA_EVENT_PURCHASE_STATUS                 (0x00061003UL)
        /*!< EVent for Conditional Access(CA) purchase status */
#define EV_CA_EVENT_ACCOUNT_SLOT_UPDATE             (0x00061004UL)
        /*!< Event for Conditional Access(CA) updation of account slot */
#define EV_CA_CARD_STATUS                           (0x00061005UL)
        /*!< Event for Conditional Access(CA) status */
#define EV_CA_CARD_VIEWING_CONFIG                   (0x00061006UL)
        /*!< Event for Conditional Access(CA) viewing configuration */
#define EV_CA_VERSION                               (0x00061007UL)
        /*!< Event for Conditional Access(CA) version */
#define EV_CA_MSG_DISPLAY                           (0x00061008UL)
        /*!< Event for Conditional Access(CA) display of message */
#define EV_CA_CARD_CONFIG_EX                        (0x00061009UL)
        /*!< Event for Conditional Access(CA) card configuration */
#define EV_CA_PERSONAL_BIT_MODIFIED           (0x00061010UL)

#define EV_CA_EXTENDED_MSG_DISPLAY            (0x00061106UL)
        /*!< Event for Conditional Access(CA) modification of personal bit */
#define EV_CA_EVENT_CHANGE_IN_CARD_DATA             (0x0006101EUL)
        /*!< Event for change in card data */

/* CAUTION: Please refer apicaprv.h before introducing new CASM event */

#define EV_CA_EVENT_VIEWING_STATUS_EX               (0x00061102UL)
        /*!< Event for Master/Slave status and Conditional Access(CA) viewing status  */
#define EV_CA_PURCHASE_COMPLETED                    (0x00061103UL)/* CQ989672-HEP Implementation */
/*!< Event for purchase request is completed  */
#define EV_CA_GET_PURCHASE_HISTORY_COMPLETED        (0x00061104UL)/* ULive01144254-Head End Purchase history implementation needs to be done */
/*!< Event for report view completed  */
#define EV_CA_VIEW_REPORT_COMPLETED                 (0x00061105UL)

/* Common interface events */
#define EV_CA_CAM_ASKED_TO_TUNE                     (0x0006100AUL)
        /*!< Event for Conditional Access Module(CAM) request to tune */
#define EV_CA_CAM_STATUS                            (0x0006100BUL)
        /*!< Event for Conditional Access Module(CAM) status */
#define EV_CA_CAM_MSG_DISPLAY                       (0x0006100CUL)
        /*!< Event for Conditional Access Module(CAM) message display */
#define EV_CA_OVERT_FINGER_PRINT_DISPLAY_STATUS     (0x0006100DUL)
        /*!< Event for displaying status of overt finger print */

/*
 * Data to IRD and EPG events
 */
#define EV_CA_RAW_DATA_TO_EPG                       (0x0006100EUL)
        /*!< Event to send raw data to Electronic Program Guide(EPG) */
#define EV_CA_RAW_DATA_TO_IRD                       (0x0006100FUL)
        /*!< Event to send raw data to Integrated Receiver and Decoder(IRD) */

/*
 * Any IVG_EV_CA_STATUS events received from the verifier are
 * forwarded directly to the application using this event ID
 * Note: Only IVG events must start with 0x00061100
 */
#define EV_CA_IVG               (0x00061100UL)
        /*!<  Event for Conditional Access(CA) Integrated Video Guard(IVG) */
#define EV_CA_IVG_STATUS        (0x00061101UL)
        /*!<  Event for Conditional Access(CA) to display status of Integrated Video Guard(IVG)    */

/*
 * BISS event to EPG.
 * Note: Only BISS events must start with 0x00061200
 */
#define EV_CA_NEW_BISS_PROGRAM  (0x00061200UL)
        /*!< Event for Conditional Access(CA) for new Basic Interoperable
                        Scrambling System(BISS) program  */

#define EV_CA_UNKNOWN_CAS  (0x00061201UL)
        /*!< Event for Application to notify if the service is non NDS scrambled  */

#define EV_CA_NEW_PMT_UPDATE  (0x00061202UL)
        /*!< Event for Application to notify when the box receives new PMT  */

/* This event will be posted to application for GPRS related information */
#define EV_CA_MIDDLEWARE_PROBLEM                (0x00061203UL)
        /*!< Event to send middleware problem to app */


#define EV_CA_QR_CODE_BITMAP_STATUS  (0x00061400UL)
        /*!< Event for Application to notify when QR Code bitmap is prepared  */

        /*!< Event for Application to notify authorizatio status response  */
#define EV_CA_ATHORIZATION_CHECK_RESPONSE      (0x00061500UL)

#define EV_CA_PROXIMITY_STATE     (0x00061600UL)
        /*!< Event for get the state of Proximity feature */

        /*!< Event for Conditional Access(CA) oppv expiry date from uccs rced data field */
#define EV_CA_SET_OPPV_EXPIRY_FROM_UCCS_RCED        (0x00061700UL)

       /*!< Event for Conditional Access(CA) CGMS-A and HDCP bit received from uccs rced data field */
#define EV_CA_SET_CGMSA_HDCP_FROM_UCCS_RCED         (0x00061701UL)

#define MAX_SIZE_OF_QR_CODE_BM_DATA      (1024 )
        /*!< Minimum size from APP for QR Code bitmap  */

#define MIN_SIZE_OF_PALETTE              (2)
        /*!< Minimum size from APP for palette */
/*
*DRM events to EPG
*/
#define EV_CA_CADRM_SAC_STATUS              (0x00061300UL)
#define EV_CA_CADRM_DRMA_STATUS_UPDATED     (0x00061301UL)
/*!< Event for Application to notify the SAC status*/

#define	EV_CADRM_VIEWING_STATUS		        (0x00061302UL)

#define EV_CADRM_DSAM_INIT_STATUS           (0x00061303UL)

#define EV_CA_PMT_RESPONSE_STATUS           (0x00061304UL)
/*!< Event for Application to notify the DSAM init status*/

/*
*Slot change events to EPG
*/
#define EV_CA_SLOT_TYPE_VERSION_CHANGE          (0x00061800UL)

/*! @} */

/*! \ingroup apicagen_return_status
 * @{
 */
#define GCA_OK                                  (OK)
        /*!<  Generic Conditional Access(GCA) is OK  */
#define GCA_CARD_ERROR                          (0xCA01)
        /*!<  Generic Conditional Access(GCA) card error */
#define GCA_ACTION_FAILED                       (0xCA02)
        /*!< Generic Conditional Access(GCA) action failure */
#define GCA_NOT_SUPPORTED                       (0xCA03)
        /*!< Generic Conditional Access(GCA) not supported */
#define GCA_INVALID_PARAMETERS                  (0xCA04)
        /*!< Invalid parameters of Generic Conditional Access(GCA) */
#define GCA_OK_NO_MORE_OPTIONS_AVAILABLE        (0xCA05)
        /*!< Generic Conditional Access(GCA) OK, but no more options available */
#define GCA_OK_MORE_OPTIONS_AVAILABLE           (0xCA06)
        /*!< Generic Conditional Access(GCA), other options are available */
#define GCA_INVALID_PASSWORD                    (0xCA07)
        /*!< Invalid password for Generic Conditional Access(GCA) */
#define GCA_INVALID_USER                        (0xCA08)
        /*!< Invalid user for Generic Conditional Access(GCA) */
#define GCA_UNKNOWN_HANDLE                      (0xCA09)
        /*!< Unknown handler for Generic Conditional Access(GCA) */
#define GCA_UNSPECIFIED                         (0xCA0A)
        /*!< Generic Conditional Access(GCA) is not specified */
#define GCA_SIGNATURE_FAIL                      (0xCA0B)
        /*!< Signature failure for Generic Conditional Access(GCA) */
#define GCA_NOT_AVAILABLE                       (0xCA0C)
        /*!< Generic Conditional Access(GCA) unavailable */
#define GCA_CALLBACK_NOT_ENABLED                (0xCA0D)
        /*!< Generic Conditional Access(GCA) callback is not available */
#define GCA_CALLBACK_MODULE_BUSY                    (0xCA0E)
        /*!< Generic Conditional Access(GCA) callback module is busy */
#define GCA_CARD_NOT_INSERTED                   (0xCA0F)
        /*!< card not insterted for Generic Conditional Access(GCA) */
#define GCA_CARD_NOT_ANSWERED                   (0xCA10)
        /*!< no answer from card for Generic Conditional Access(GCA) */
#define GCA_CARD_NOT_VALID                      (0xCA11)
        /*!< invalid card for Generic Conditional Access(GCA) */
#define GCA_CARD_NOT_READY_YET                  (0xCA12)
        /*!< card not ready for Generic Conditional Access(GCA) */
#define GCA_GENERAL_FAILURE                     (0xCA13)
        /*!< general failure for Generic Conditional Access(GCA) */

#define GCA_TIMEOUT                             (0xCA14)
        /*!<  failure for timeout from HEPC(GCA) */
#define GCA_PARTIAL_RESPONSE                     (0xCA15)
        /*!< failure for in case of partial retrieval of response from HEPC(GCA) */
#define GCA_MEMORY_UNAVAILABLE                     (0xCA16)
        /*!< failure for memory not available from HEPC(GCA) */
#define GCA_REQUEST_IN_PROGRESS                     (0xCA17)
        /*!< failure request is already in progress for the same request handle(GCA) */

/*! @} */

/*! \ingroup apicagen_defines
 * @{
 */
/*** Time Not Provided ***/
#define CA_TIME_NOT_PROVIDED                    (0xFFFFFFFF)
        /*!< Conditional Access(CA) time is not provided */

/*** Card Types ***/
#define CA_VIEWING_CARD                         (0x00)
        /*!< Conditional Access(CA) card for viewing */
#define CA_INTERACTIVE_CARD                     (0x01)
        /*!< Interactive card */
#define CA_AUXILIARY_CARD                       (0x02)
        /*!< Auxiliary card  */
#define CA_OLD_VIEWING_CARD                     (0x03)
        /*!< Conditional Access(CA) old card for viewing */
/* Other types defined in ApiCaPrv.h */


/** Card Paired status **/
#define CA_CARD_PAIRED                            (0x01)
#define CA_CARD_NOT_PAIRED                   (0x00)
        /*!< Conditional Access(CA) card pair status */

/*** Message Types (msg_number in PL_CA_OSD_MSG) ***/
#define CA_MSG_CLEAR_SCREEN                     (0x00)
        /*!< Conditional Access(CA) message to clear screen */
#define CA_MSG_OVER_AIR_OSD                     (0xFD)
        /*!< Conditional Access(CA) message over air for
                        On Screen display(OSD) */
#define CA_MSG_SCROLLING_TEXT_OSD               (0xFC)
/*!< Conditional Access(CA) scrolling message over air for
                On Screen display(OSD) */
/* All other numbers to be defined by CA Vendor */

/*** Restriction Status (restriction_status returned by APICaUserRequestRestrictionStatus) ***/
#define CA_USER_RESTRICTIONS_ENABLED            (0x01)
        /*!< Conditional Access(CA) user restriction enable */
#define CA_USER_RESTRICTIONS_DISABLED           (0x00)
        /*!< Conditional Access(CA) user restriction disable */

/*** User IDs ***/
#define CA_SUPER_USER_ID                        (0x00)
        /*!< Conditional Access(CA) super user identifier  */
#define CA_NO_LOGGED_USER_ID                    (0xFF)
        /*!< Conditional Access(CA) does not have any logged user identifier */

/*** No Subscriber ID (subscriber_id in PL_CA_CARD_VIEWING_CONFIG) ***/
#define CA_CARD_NO_SUBSCRIBER_ID                (0x00000000)
        /*!< Conditional Access(CA) card has no subscriber identifier */

/*** Card Cofing type ***/
#define CA_CARD_CONFIG_TYPE_1                    (0x01)
        /*!< Conditional Access(CA) card configuration type 1 */
#define CA_CARD_INFO_TAG                              (0x02)
        /*!< Conditional Access(CA) card info tag */

/*** Card_Status (card_status in PL_CA_CARD_STATUS) ***/
#define CA_CARD_REMOVED                         (0x00)
        /*!< Conditional Access(CA) card is removed */
#define CA_CARD_READY                           (0x01)
        /*!< Conditional Access(CA) is ready */
#define CA_CARD_FAILURE                         (0x02)
        /*!< Conditional Access(CA) card failure */
#define CA_CARD_INVALID                         (0x03)
        /*!< Conditional Access(CA) is invalid */
#define CA_CARD_CLOSED                          (0x04)
        /*!< Conditional Access(CA) is closed  */
#define CA_CARD_IN_TRANSITION                   (0x05)
        /*!< Conditional Access(CA) isin transition  */
#define CA_CARD_INSERTED                        (0x06)
        /*!< Conditional Access(CA) card is inserted */
/* VGS Card Status */
#define CA_VGS_DNS_ERROR                  (0x07)
        /* The DNS server DNS cannot provide a relevant address*/
#define CA_VGS_DHCP_ERROR                 (0x08)
        /*STB did not receive an IP address from DHCP server*/
#define CA_VGS_HW_ERROR                   (0x09)
        /*Chip ID cannot be retrieved correctly*/
#define CA_VGS_FIRST_REG_ERROR            (0x10)
        /*No response from VGS server while executing initial registration*/
#define CA_VGS_SECOND_REG_ERROR           (0x11)
        /*No response from VGS server while executing a subsequent registration*/
#define CA_VGS_SENDING_DATA_ERROR         (0x12)
        /*STB could not send datagram through socket layer*/
#define CA_VGS_UNKNOWN_STB_ERROR          (0x13)
        /*STB is not recognized by VGS server*/
#define CA_VGS_PUBID_NOT_EXIST_IN_EMMG    (0x14)
        /*Public ID does not recognized by the EMMG*/
#define CA_VGS_PUBID_NOT_ACTIVE_IN_EMMG   (0x15)
        /*EMMG communication error*/
#define CA_VGS_EMMG_COMM_ERROR            (0x16)
        /*Decryption nonce is invalid*/
#define CA_VGS_INVALID_DNONCE             (0x17)
        /*Public ID inactive in the EMMG*/
#define CA_VGS_NO_VGS_SERVER              (0x18)
        /*VGS server is not available*/
#define CA_VGS_ERROR_IN_VGS_SERVER        (0x19)
        /*Error in the VGS server*/
#define CA_VGS_INVALID_REQUEST_FORMAT     (0x20)
        /*Request format is invalid*/
#define CA_VGS_BAD_SIGNATURE              (0x21)
        /*Signature on packet is incorrect*/
#define CA_VGS_PUBID_NOT_EXIST_IN_VGS     (0x22)
        /*Public ID is not recognized by VGS*/
#define CA_CARD_IDL                       (0x23)
        /*Card is undergoing image download */
#define CA_VGS_SERVER_BUSY                (0x24)
        /* VGS server is busy */
#define CA_VGS_PUBID_DELETED              (0x25)
        /*VGS subscriber was deleted*/

/*** Account Slot Type (account_slot_type in  PL_CA_EVENT_ACCOUNT_SLOT_UPDATE) ***/
#define CA_ACCOUNT_SLOT_SUBSCRIPTION            (0x00)
        /*!< Conditional Access(CA) account slot for subscription */
#define CA_ACCOUNT_SLOT_PPV                     (0x01)
        /*!< Conditional Access(CA) account slot for pay per view(PPV) */
#define CA_ACCOUNT_SLOT_SERIES_ACCOUNT          (0x02)
        /*!< Conditional Access(CA) account slot for series account */
#define CA_ACCOUNT_SLOT_SERVICE_BITMAP_BLOCK	(0x03)
		/*!< Conditional Access(CA) account slot for service bitmap */
#define CA_ACCOUNT_SLOT_OPPV_TABLE              (0x04)
		/*!< Conditional Access(CA) account slot for OPPV table */

/*** Extra Authorisation (extra_authorisation in PL_CA_EVENT_STATUS_PURCHASE) ***/
#define CA_EXTRA_AUTH_ANALOG_TAPING_MASK        (0x01)        /*Bit 0*/
        /*!< Conditional Access(CA) extra authorisation for analog taping mask  */

/*** Purchasable (purchasable in PL_CA_EVENT_STATUS_PURCHASE) ***/
#define CA_EVENT_STATUS_NO_PURCHASE_INFO        (0x01)        /*Bit 1*/
        /*!< Conditional Access(CA) status of no purcahse information */
#define CA_EVENT_STATUS_PURCHASE_AVAILABLE_MASK (0x80)        /*Bit 7*/
        /*!< Event for Conditional Access(CA) status of purchase availabiltiy mask */

/*** also Entitlement Status (entitlement_status in APICaEventGetFirstPurchaseOption) ***/
#define CA_EVENT_STATUS_VIEWED_MASK             (0x01)        /*Bit 0*/
        /*!<  Conditional Access(CA) mask status: viewed */
#define CA_EVENT_STATUS_CANCELLED_MASK          (0x02)        /*Bit 1*/
        /*!< Conditional Access(CA) mask status: cancelled */
#define CA_EVENT_STATUS_REPORTED_MASK           (0x04)        /*Bit 2*/
        /*!< Conditional Access(CA) mask status: reported  */
#define CA_EVENT_STATUS_AUTHORISED_MASK         (0x10)        /*Bit 4*/
        /*!< Conditional Access(CA) mask status: authorised */
#define CA_EVENT_STATUS_VIEWING_PURCHASED_MASK  (0x20)        /*Bit 5*/
        /*!< Conditional Access(CA) mask status: viewing purchased */
#define CA_EVENT_STATUS_TAPING_PURCHASED_MASK   (0x40)        /*Bit 6*/
        /*!< Conditional Access(CA) mask status: Taping purchased */
#define CA_EVENT_STATUS_PURCHASE_POSSIBLE_MASK  (0x80)        /*Bit 7*/
        /*!< Conditional Access(CA) mask status: purchase possible */

/*** Entitlement Type (entitlement_type in APICaEventGetFirstPurchaseOption) ***/
#define CA_ENTITLEMENT_SUBSCRIPTION             (0x01)
        /*!< Conditional Access(CA) subscription for entitlement  */
#define CA_ENTITLEMENT_PPV                      (0x02)
        /*!< Conditional Access(CA) entitlement for pay per view(PPV) */
#define CA_ENTITLEMENT_FREE_PREVIEW             (0x04)
        /*!< Conditional Access(CA) free preview of entitlement *//* 0x08 is defined in apicaprv.h */
#define CA_ENTITLEMENT_OPPV                     (0x10)
     /*!< Conditional Access(CA) entitlement for individual free preview */
#define CA_ENTITLEMENT_INDIVIDUAL_FREE_PREVIEW  (0x20)

        /*!< Conditional Access(CA) entitlement for     */
#define CA_ENTITLEMENT_TYPE_NOT_AVAILABLE       (0xFF)
        /*!< Entitlement type is inavailable  */

/*** Oppv Purchased (oppv_flag in CA_EVENT_SUBSCRIPTION_ACCOUNT_SLOT_DATA) ***/
#define CA_OPPV_PURCHASED                       (0x01)
        /*!< Conditional Access(CA) Order-ahead Pay per view(OPPV) purchased */
#define CA_SUBSCRIPTION_PURCHASED               (0x00)
        /*!<  Conditional Access(CA) subscription purchased */

/*Exended Diagnostic String Length*/
#define EXT_DIAG_STRING_LEN 256

/*** Problem parameter***/
  /*Viewing Restrictions*/
#define CA_PROBLEM_PARENTAL_LIMIT_EXCEED_MASK   (0x00000001)  /*Bit 0 = 1*/
        /*!< Conditional Access(CA) restriction: mask for parental limit exceeded  */  /*Viewing Problem*/
#define CA_PROBLEM_CARD_NOT_AUTHORISED_MASK     (0x00000008)  /*Bit 3 = 1*/
        /*!< mask for Conditional Access(CA) not authorised */
#define CA_PROBLEM_PURCHASE_WINDOW_CLOSED       (0x00008000)  /*Bit 15 = 1*/
        /*!< Conditional Access(CA) purchase window closed  */
/*Viewing problems for VGS systems*/
#define CA_PROBLEM_VGS_NO_VECM                   (0x00400000) /*Bit 22 =1*/
        /*!< Conditional Access(CA) restriction on viewing : No VECM */
#define CA_PROBLEM_VGS_NO_VEMM                   (0x00800000) /*Bit 23 = 1*/
        /*!< Conditional Access(CA) restriction on viewing : No VEMM */
#define CA_PROBLEM_VGS_NO_HEARTBEAT              (0x01000000) /*Bit 24 = 1*/
        /*!< Conditional Access(CA) restriction on viewing : No Hearbeat*/
#define CA_PROBLEM_VGS_NO_DATA                   (0x02000000) /*Bit 25 = 1*/
        /*!< Conditional Access(CA) restriction on viewing : No Data */
#define CA_PROBLEM_CARD_PROBLEM                  (0x04000000) /*Bit 26 = 1*/
        /*!< Conditional Access(CA) restriction on viewing : Card problem,
             please check card status to know the exact card problem,
             previously CA_PROBLEM_UNSPECIFIED_MASK was sent to EPG for card problem,
             now added a new bit mask for card problem and sending this information to EPG,
             Also sending this information to IP Client for media gateway project */


  /*Purchasing Problem*/
#define CA_PROBLEM_CREDIT_LIMIT_EXCEEDED_MASK   (0x00080000)  /*Bit 19 = 1*/
        /*!< Conditional Access(CA) problem: mask for credit line has been exceeded  */
#define CA_PROBLEM_TPPV_NOT_AUTHORISED_MASK        (0x00100000)  /*Bit 20 = 1*/
        /*!< Conditional Access(CA)  problem: mask for Token Pay per view(TPPV) not being authorised */
#define CA_PROBLEM_ALL_ACCOUNT_SLOTS_FULL_MASK  (0x00200000)  /*Bit 21 = 1*/
        /*!< Conditional Access(CA) problem: mask for all account slots being full */
#define CA_PROBLEM_NOT_RELEVANT_OPTION_MASK     (0x00400000)  /*Bit 22 = 1*/
        /*!< Mask for Conditional Access(CA) irrelevant option */
#define CA_PROBLEM_CURRENCY_INFO_UNAVAILABLE    (0x20000000)  /*Bit 29 = 1*/
        /*!< Conditional Access(CA) problem: currecy information is not available */

  /*Unspecified*/
#define CA_PROBLEM_UNSPECIFIED_LIMIT_MASK       (0x40000000)  /*Bit 30 = 1*/
        /*!< mask for unspecified limit of Conditional Access(CA) */
#define CA_PROBLEM_UNSPECIFIED_MASK             (0x80000000)  /*Bit 31 = 1*/
        /*!< mask for unspecified  problem of Conditional Access(CA) */

/*** Bit format for stream_types in PL_CA_EVENT_VIEWING_STATUS ***/
#define CA_STREAM_TYPE_VIDEO_MASK               (0x00000001)    /*Bit 0*/
        /*!<Mask for video stream type */
#define CA_STREAM_TYPE_AUDIO_MASK               (0x00000002)    /*Bit 1*/
        /*!< Mask for audio stream type  */
#define CA_STREAM_TYPE_LOWSPEED_MASK            (0x00000004)    /*Bit 2*/
        /*!< Mask for low-speed stream type */
#define CA_STREAM_TYPE_SUBTITLES_MASK           (0x00000008)    /*Bit 3*/
        /*!< Mask for sub-title stream type    */
#define CA_STREAM_TYPE_TELETXT_MASK             (0x00000010)    /*Bit 4*/
        /*!< Mask for teletext stream type    */
#define CA_STREAM_TYPE_DSMCC_MASK               (0x00000020)    /*Bit 5*/
        /*!< Mask for DSMCC(Digital Storage Media-Component and Carousel) stream type    */
#define CA_STREAM_TYPE_TRIGGER_MASK             (0x00000040)    /*Bit 6*/
        /*!< Mask for trigger stream type    */
#define CA_STREAM_TYPE_UNKNOWN_MASK             (0x80000000)    /*Bit 31*/
        /*!< Mask for unknown stream type   */
#define CA_UL_INDEX1_PROBLEM_FINAL_EXPIRY_DATE_MASK   (0x00000001)  /*Bit 0  of BYTE 5*/
        /*!< Mask for final expiry date got expired
             Bit 0 of BYTE 5 of the problem will be set for Purchase Problem
             UL_BYTE1 represents the extended problem[1] similarly
             UL_BYTE2 represents the extended problem[2]  and
             UL_BYTE3 represents the extended problem[3]. */


/** XTV subscriber bit in extended config descriptor **/
#define CA_XTV_SUBSCRIBER_MASK                  (0x80)          /*bit 7 = 1*/
        /*!< Set by verifier when XTV services are enabled */
#define CA_VALID_PECM_KEY_AVAILABLE_MASK        (0x40)          /*bit 6 = 1*/
        /*!< Set by verifier when PECM key is available in card */

/* extra_info parameter types - purchase options */
#define TYPE_EXTRA_PURCHASE_OPTION_DATA                    0x01
        /*!< Data for extra purchase option */
#define TYPE_EXTRA_PURCHASE_OPTION_DATA_MPPV            0x02
        /*!< Multioffer  Pay per view(MPPV)  Data for extra purchase option  */
#define TYPE_EXTRA_PURCHASE_OPTION_DATA_TPPV            0x03
        /*!< Token Pay per view(TPPV) :Data for extra  purchase option */
#define TYPE_EXTRA_PURCHASE_OPTION_DATA_OPPV                0x04
        /*!< Order-ahead Pay per view (OPPV) Data for purchase option for extra information     */
#define TYPE_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA            (0x05)
        /*!< Entitlement specific data  */
/* extra_info parameter types - card slot data */
#define TYPE_EXTRA_ACCOUNT_SLOT_DATA                    0x04
        /*!< Parameter types for extra information on card account slot data */
#define TYPE_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID        0x05
        /*!< Parameter types for extra information on card account slot data with series identifier  */

/*
* Maximum length for CA_STB_ID data
*/
#define CA_STB_MAX_DATA_LENGTH                             (128)
        /*!< Maximum length of data of Set top box */
#define CASM_MAX_PURCHASE_BUNDLE_SIZE                    (1024)
        /*!< Maximum size of the purchase bundle  */
/*** defines for pre and post symbol ***/
#define PRE_SYMBOL_LENGTH   5
        /*!< Maximum length of pre symbol */
#define POST_SYMBOL_LENGTH  5
        /*!< Maximum length of post symbol */

#define CA_MAX_CARD_INFO_BYTES       (7)
        /*!< Maximum number of info bytes */

#define CA_MAX_CARD_SLOT_TYPES       (4)


/* CQ978520 */
#define INVALID_CA_SERVICE_ID             ((ULONG)-1)
        /*!< Invalid CA Service ID */
/*! @} */

/* CQ989672-HEP Implementation */
#define SMARTCARD_PURCHASE_TAG              0
#define HEADEND_PURCHASE_TAG                1
#define HEP_PURCHASE_TAG                    2 /* donoting the direct hep purchase data, not via verifier*/
#define MAX_SERVER_PATH_LENGTH              (256)
#define MAX_PURCHASE_REQUEST_DESC_LENGTH    (512)
#define MAX_PURCHASE_RECEIPT_LENGTH			(60)

#define MAX_URI_DESCRIPTOR_LENGTH           (MAX_SERVER_PATH_LENGTH + 2) /* By considering descriptor tag and length field */


/* Domain ID length for SAC */
#ifndef VGDRM_DOMAIN_ID_LENGTH
#define VGDRM_DOMAIN_ID_LENGTH              (36)
#endif

/* Device ID length. */
#define VGDRM_DEVICE_ID_LENGTH              VGDRM_DOMAIN_ID_LENGTH

/*! \brief drma status used for maintenace object
     -arranged as bitmask below*/
typedef int VGDRM_DRMA_STATUS;

#define VGDRM_DRMA_STATUS_ERROR             (0x00000000U)
        /*!<DRM initialization failed*/
#define VGDRM_DRMA_STATUS_OK                (0x00000001U)
        /*!<DRM Initialisation finished*/
#define VGDRM_DRMA_STATUS_ACTIVATED         (0x00000002U)
        /*!<DRM is activated*/
#define VGDRM_DRMA_STATUS_ONLINE_REQUIRED   (0x00000004U)
        /*!<Communication with server is needed*/
#define VGDRM_DRMA_STATUS_SERVER_ERROR      (0x00000008U)
        /*!<DRM cannot get its information from server*/
#define VGDRM_DRMA_STATUS_NOT_ACTIVE        (0x00000010U)
        /*!<DRM cannot get its information from server*/


typedef ULONG VGDRM_ACTIVE_SERVICE;

#define VGDRM_ACTIVE_SERVICE_NONE        0x00000000U /*!< no service is active. */
#define VGDRM_ACTIVE_SERVICE_PVR         0x00000001U /*!< PVR (Live, Recording, Playback etc.) */
#define VGDRM_ACTIVE_SERVICE_HN_SAC      0x00000002U /*!< Secure channel communication between devices in home network */
#define VGDRM_ACTIVE_SERVICE_HEADEND_SAC 0x00000004U /*!< Secure channel communication between device and VGDRM headend */
#define VGDRM_ACTIVE_SERVICE_GW         (0x00000008U | VGDRM_ACTIVE_SERVICE_HN_SAC) /*!< Gateway functionality - ability to securely send broadcast content to another device, in addition to PVR functionality. */
#define VGDRM_ACTIVE_SERVICE_OTT        (0x00000010U | VGDRM_ACTIVE_SERVICE_HEADEND_SAC) /*!< Over-The-Top functionality - ability to securely acquire content from the headend */

/*! \brief dsam init status used to inform Engine */
typedef int VGDRM_DSAM_INIT_STATUS;

#define VGDRM_DSAM_INIT_FAIL                (0x00000000U)
        /*!<DSAM initialization failed*/
#define VGDRM_DSAM_INIT_OK                  (0x00000001U)
        /*!<DSAM Initialisation successful*/

#define MAX_SIZE_RESERVED_IN_WORDS          (1)
#define CASM_INVALID_REQUEST_TAG            (0xFFFFFFFF)

/*Data2IRD action type for Remote booking*/
#define CA_DATA2IRD_ACTION_TYPE_REMOTE_BOOKING       (0xBB)
/*Data2IRD action type for targeted xpush booking*/
#define CA_DATA2IRD_ACTION_TYPE_TARGET_XPUSH         (0x13)
/*Data2IRD action type for targeted stb reset request */
#define CA_DATA2IRD_ACTION_TYPE_TARGET_RESET_REQUEST (0x11)

#define NUM_WHITELIST_FTA_SERVICES          (5)

/**************
 *  typedefs  *
 **************/

/*! \brief   used in case of unified casm interface */
typedef  ULONG   PURCHASE_DEVICE_INFO;
/*! \brief   used in case of unified casm interface */
typedef ULONG    CASM_REQUEST_TAG;
/*! \brief   used in case of unified casm interface */
typedef void*    CASM_USER_TAG;

/*! \ingroup apicagen_typedefs
 * @{
 */
/* same values defined under CHECK_REASON in n3t008.h */
/*! \brief   Reasons for Conditional Access(CA) check  */
typedef enum {
   CA_SW_RUNTIME,           /*!< Runtime software */
   CA_SW_APPLICATION_TYPE1, /*!< Resident */
   CA_SW_APPLICATION_TYPE2, /*!< Autoexec, App certficates */
   CA_SW_APPLICATION_TYPE3,  /*!< Interactive app */
   CA_SW_RUNTIME_S64,      /*!< Runtime software - fixed 64+8 byte signature */
   CA_SW_RUNTIME_S128      /*!< Runtime software - fixed 128+8 byte signature */
}CA_SW_CHECK_REASON;

/*! \brief   Information for Conditional Access(CA) */
typedef enum ca_info_type
{
    CA_INFO_TYPE_CURRENCY_ID = 0
}CA_INFO_TYPE;

/*! \brief   mediashare ca_service authorization status */
/* CQ978520 */
typedef enum
{
    CA_INVALID_SUBSCRIPTION = 0,
    CA_VALID_SUBSCRIPTION = 1
}SUBSCRIPTION_STATUS;

/*! \brief   Control of FTA content viewing when it is blocked by CA */
typedef enum
{
    CA_USE_CA_CLEAR_MODE_PERMISSION, /*!< Use CA permission to view/block FTA content*/
    CA_ALLOW_CLEAR_MODE_VIEWING,     /*!< Allow FTA content to be viewed*/
    CA_ALLOW_SELECTIVE_SERVICE_VIEWING   /*!< Allow Specified FTA content to view irrespective of CA clear mode and subscription status */
}CA_CONTROL_CLEAR_MODE_VIEWING;

/*ULive00890931*/
/*! \brief   type of algorithm to be used to calculate hash */
typedef enum
{
    SHA_ALGORITHM_0,
    SHA_ALGORITHM_1,
    MD5_ALGORITHM
}HASH_ALGORITHM_TYPE;

typedef enum
{
    CADRM_DIAGNOSTIC_TYPE_SAC_STATUS
}CADRM_DIAGNOSTIC_TYPE;

typedef enum ca_dsam_operation_type
{
    CA_DSAM_OPERATION_TYPE_UNKNOWN,
    CA_DSAM_OPERATION_TYPE_ACTIVATE, /*Cancels any earlier DEACTIVATE_AND_SUSPEND, and enables H/E communication */
    CA_DSAM_OPERATION_TYPE_FULL_DEACTIVATE_AND_SUSPEND, /*Removes all DRM activation data. DRM ceases all functions including communication with H/E until ACTIVATE is performed */
    CA_DSAM_OPERATION_TYPE_MAX
}CA_DSAM_OPERATION_TYPE;

typedef enum vgdrm_sac_status
{
    VGDRM_SAC_STATUS_OK,                                /*STB is registered successfully with Head-end*/
    VGDRM_SAC_STATUS_USER_CREDENTIALS_ERROR,            /*User credentials are not setup in the head-end*/
    VGDRM_SAC_STATUS_COMMUNICATION_ERROR,               /*STB isn't able to connect to secure gateway*/
    VGDRM_SAC_STATUS_INVALID_CREDENTIALS_ERROR,         /*STB chipId not understood by head-end*/
    VGDRM_SAC_STATUS_SECURITY_ERROR,                    /*Head-end doesn't understand the STB identity*/
    VGDRM_SAC_STATUS_DEVICE_PROBLEM_ERROR,              /*There is an internal device problem*/
    VGDRM_SAC_STATUS_NUM_OF_DEVICES_EXCEED_ERROR,       /*The limit for the maximum number of devices associated within a domain has been reached*/
    VGDRM_SAC_STATUS_SERVER_ERROR,                      /*DRM can't get it's information from server because of server error*/
    VGDRM_SAC_STATUS_SEC_DEVICE_ERROR,                  /*Session can't be established without the security device, which is not found or malfunctioning*/
    VGDRM_SAC_STATUS_TIMEOUT_ERROR,                     /*Session failed b/c response wasn't received in the required time*/
    VGDRM_SAC_STATUS_OUT_OF_RESOURCES,                  /*Not enough resources for this session to function properly*/
    VGDRM_SAC_STATUS_SERVER_BUSY,                       /*Server is busy*/
/* ULive01952785-[CASM self raised] Adding more SAC statuses */
    VGDRM_SAC_STATUS_CHECK_ACTIVATION,                  /*Drm was deactivated, consult DSAM activation object for details*/
    VGDRM_SAC_STATUS_DOWN,                              /*SAC is down because of network connection*/
    VGDRM_SAC_STATUS_UNKNOWN_ERROR                      /*Other error types which application is not interested in*/
}VGDRM_SAC_STATUS;

typedef enum proximity_config_state                /* Proximity control Defines */
{
    PROXIMITY_STATE_DISABLED,
    PROXIMITY_STATE_ENABLED
} PROXIMITY_CONFIG_STATE;

#define	CADRM_LICENSE_STATUS_FLAGS_READY						(0x00000001)
#define	CADRM_LICENSE_STATUS_FLAGS_FLAGS_LOCALIZ_NOT_ALLOWED	(0x00000002)
#define CADRM_LICENSE_STATUS_FLAGS_CONTENT_NOT_ENTITLED			(0x00000004)
#define CADRM_LICENSE_STATUS_FLAGS_ENTITLEMENT_EXPIRED			(0x00000008)
#define CADRM_LICENSE_STATUS_FLAGS_ONLINE_REQUIRED				(0x00000010)
#define CADRM_LICENSE_STATUS_FLAGS_COM_ERROR					(0x00000020)
#define CADRM_LICENSE_STATUS_FLAGS_SERVER_ERROR					(0x00000040)
#define CADRM_LICENSE_STATUS_FLAGS_CA_ERROR						(0x00000080)
#define CADRM_LICENSE_STATUS_FLAGS_PLAYBACK_NOT_ALLOWED			(0x00000100)
#define CADRM_LICENSE_STATUS_FLAGS_DOMAIN_ERROR					(0x00000200)
#define CADRM_LICENSE_STATUS_FLAGS_INVALID_ENCRYPTION_SCHEME	(0x00000400)
#define CADRM_LICENSE_STATUS_FLAGS_MISSING_SUBLICENSE			(0x00000800)
#define CADRM_LICENSE_STATUS_FLAGS_INVALID_TEMPLATE				(0x00001000)
#define CADRM_LICENSE_STATUS_FLAGS_ACCESS_DENIAL				(0x00002000)
#define CADRM_LICENSE_STATUS_FLAGS_CDN_ERROR					(0x00004000)
#define CADRM_LICENSE_STATUS_FLAGS_CONCURRENCY_ALERT			(0x00008000)
#define CADRM_LICENSE_STATUS_FLAGS_TEMPLATE_NOT_AVAILABLE		(0x00010000)
#define CADRM_LICENSE_STATUS_FLAGS_SEC_DEVICE_ERROR             (0x00020000)
#define CADRM_LICENSE_STATUS_FLAGS_REDISTRIBUTION_NOT_ALLOWED   (0x00040000)
#define CADRM_LICENSE_STATUS_FLAGS_LAUNCH_SDLL_FAIL             (0x00080000)
#define CADRM_LICENSE_STATUS_FLAGS_DRMS_REFUSE_CREATE_SDLL      (0x00100000)
#define CADRM_LICENSE_STATUS_FLAGS_SDLL_SESSION_TIMEOUT         (0x00200000)
#define CADRM_LICENSE_STATUS_FLAGS_BAD_SESSION_STATUS           (0x00400000)
#define CADRM_LICENSE_STATUS_FLAGS_CONCURRENCY_REFUSED          (0x00800000)
#define CADRM_LICENSE_STATUS_FLAGS_3RD_PARTY_SERVER_ERROR       (0x01000000)
#define CADRM_LICENSE_STATUS_FLAGS_MISSING_ACTIVATION_DATA      (0x02000000)
#define CADRM_LICENSE_STATUS_FLAGS_NO_DEVICE_ERROR              (0x04000000)

typedef enum hep_completed_event_codes
{
    EV_HEP_COMPLETED_EVENT_NONE = 0,
    EV_PURCHASE_COMPLETED,
    EV_VIEW_REPORT_COMPLETED,
    EV_HEP_COMPLETED_EVENT_MAX
}HEP_COMPLETED_EVENT_CODES;

typedef enum hep_completed_reason
{
    VIEWING_STATUS_UPDATED = 0,
    VIEWING_STATUS_ALREADY_UPDATED,
    VIEWING_STATUS_COMMUNICATION_ERROR = 0x10,
    VIEWING_STATUS_INVALID_PACKET,
    VIEWING_STATUS_BAD_OFFER,
    VIEWING_STATUS_REGISTRATION_PROBLEM,
    VIEWING_STATUS_ACCOUNT_NOT_IN_SERVICE,
    VIEWING_STATUS_INSUFFICIENT_CREDIT,
    VIEWING_STATUS_SYSTEM_BUSY,
    VIEWING_STATUS_TIMEOUT,
    VIEWING_STATUS_CARD_OUT,
    VIEWING_STATUS_NO_EMM,
    VIEWING_STATUS_BUFFER_TOO_SMALL, /* 0x1A */
    VIEWING_STATUS_SMS_ERROR1,
    VIEWING_STATUS_SMS_ERROR2,
    VIEWING_STATUS_SMS_ERROR3,
    VIEWING_STATUS_SMS_ERROR4,
    VIEWING_STATUS_SMS_ERROR5,
    VIEWING_STATUS_SMS_ERROR6,
    VIEWING_STATUS_SMS_ERROR7,
    VIEWING_STATUS_SMS_ERROR8,
    VIEWING_STATUS_SMS_ERROR9,
    VIEWING_STATUS_SMS_ERROR10,
    VIEWING_STATUS_SMS_ERROR11,
    VIEWING_STATUS_SMS_ERROR12,
    VIEWING_STATUS_SMS_ERROR13,
    VIEWING_STATUS_CONTENT_ALREADY_EXPIRED,
    VIEWING_STATUS_UNKOWN_ERROR = 0xFF
}HEP_COMPLETED_REASON;


typedef enum hep_view_report_update_status
{
    VIEW_REPORT_UPDATE_STATUS_SUCCESS = 0,
    VIEW_REPORT_UPDATE_STATUS_SUCCESS_FAILED
}HEP_VIEW_REPORT_UPDATE_STATUS;

typedef enum temp_clear_mode_viewing_permission
{
    TEMP_CLEAR_MODE_VIEWING_NOT_ALLOWED = 0,
    TEMP_CLEAR_MODE_VIEWING_ALLOWED
}TEMP_CLEAR_MODE_VIEWING_PERMISSION;

typedef enum
{
    CA_DEPLOYMENT_MODE_DTH,
    CA_DEPLOYMENT_MODE_IPMDU,
    CA_DEPLOYMENT_MODE_UNICAST,
    CA_DEPLOYMENT_MODE_INVALID = 0xff
} CA_DEPLOYMENT_MODE;

/*! @} */

#ifndef GCA_DVB_EVENT_REF_DEFINED
/*! \ingroup apicagen_defines
 * @{
 */
#define GCA_DVB_EVENT_REF_DEFINED
            /*!< Event reference for Generic CA Digital Video Broadcasting(DVB) defined */
/*! @} */

/**************
 *  structs   *
 **************/
/*! \ingroup apicagen_structs
 * @{
 */
/*! \brief   Event reference for  Digital Video Broadcasting(DVB) */
typedef struct dvb_event_ref
{
  USHORT event_id;
  USHORT service_id;
  USHORT transport_stream_id;
  USHORT original_network_id;
}DVB_EVENT_REF;
#endif

/*! \brief   Generic structure for data transfer */
typedef struct ca_data
{
    UBYTE *buffer;
    ULONG buffer_length;
  ULONG data_length;
}CA_DATA;

/*! \brief  The price display format  */
typedef struct ca_price_display
{
  UBYTE pre_symbol[PRE_SYMBOL_LENGTH];
  UBYTE post_symbol[POST_SYMBOL_LENGTH];
  UBYTE decimal_char;
  UBYTE thousands_char;
  BYTE decimal_places;
}CA_PRICE_DISPLAY;

/*! \brief  Price format */
typedef struct ca_price
{
  ULONG mantissa;
  BYTE exponent;
}CA_PRICE;

/*! \brief  Signal contents of Impulse Pay Per View(IPPV) account slot */
typedef struct ca_ippv_account_slot_data
{
  ULONG expiration_date;
  UBYTE viewed;
  UBYTE cancelled;
  UBYTE reported;
  UBYTE extra_authorisation;
}CA_IPPV_ACCOUNT_SLOT_DATA;

/*! \brief  Signals contents of subscription account slot */
typedef struct ca_subscription_account_slot_data
{
  ULONG expiration_date;
  UBYTE oppv_flag;
  UBYTE extra_authorisation;
}CA_SUBSCRIPTION_ACCOUNT_SLOT_DATA;

/*! \brief  Signals contents of Series account slot (Credit line) */
typedef struct ca_series_account_slot_data
{
  ULONG  account_limit;
  ULONG  account_balance;
  ULONG  bonus_points_balance;
  USHORT currency_id;
  USHORT decimal_point_place;
}CA_SERIES_ACCOUNT_SLOT_DATA;

/*! \brief  Structure to get the data for CA_STB_ID(Conditional Access Set top box identifier) */
typedef struct _CA_STB_IDENTITY_
{
    UBYTE CA_STB_ID[CA_STB_MAX_DATA_LENGTH];
    UBYTE numOfDigits; /* number of digits with valid data in CA_STB_ID[] */
}CA_STB_IDENTITY;

/*! \brief  Structure to get the data for STB and CHIP ID */
typedef struct _CA_STB_IDENTITY_EX_
{
    UBYTE ca_stb_id[CA_STB_MAX_DATA_LENGTH];
    UBYTE num_stb_digits; /* total length of the STB ID */
    UBYTE ca_chip_id [CA_STB_MAX_DATA_LENGTH];
    UBYTE num_chip_digits; /* the total length of the Chip ID */
    UBYTE chip_checkdigit;
} CA_STB_IDENTITY_EX;

typedef struct _CA_STB_IDENTITY_INFO_
{
    CA_STB_IDENTITY_EX ca_stb_identity_ex;
    ULONG chip_id; /* decimal value of chip ID, extracted from ca_chip_id */
    ULONG stb_id; /*  decimal value of stb ID, extracted from ca_chip_id */
    UBYTE reserved[8];
} CA_STB_IDENTITY_INFO;



/*! \brief  Card Configuration data*/
typedef struct card_config_type1
{
    ULONG card_id;
    ULONG subscriber_id;
    UBYTE card_type;
    UBYTE card_id_check_digit;
}CA_CARD_CONFIG_TYPE1;

/*! \brief  Card Information */
typedef struct card_info
{
    UBYTE card_authorised;          /* 0x01 - card authorised otherwise card not authorised. */
    UBYTE card_info_length;
    UBYTE card_paired;              /* 0x00 - card not paired otherwise paired*/
    UBYTE info_bytes[CA_MAX_CARD_INFO_BYTES]; /* To keep size same across members of union(card_config), info_bytes is given size of 8*/
}CA_CARD_INFO;

/*! \brief  CA(Conditional Access) Information */
typedef struct ca_info
{
    CA_INFO_TYPE type;

    union
    {
        USHORT currency_id;
    }data;
}CA_INFO;
/*! @} */

/**************
 *  payloads  *
 **************/
/*! \ingroup apicagen_structs
 * @{
 */

/*! \brief  Signals the account slot configuration */
typedef struct pl_ca_event_account_config
{
  USHORT number_of_ippv_records;
  USHORT number_of_sub_records;
  USHORT number_of_account_slots;
}PL_CA_EVENT_ACCOUNT_CONFIG;

/*! \brief Signals that stored account information has changed */
typedef struct pl_ca_event_account_slot_data
{
  TAG account_tag;
  UBYTE account_slot_type;
}PL_CA_EVENT_ACCOUNT_SLOT_UPDATE;

/*! \brief  Signals the viewing status of an elementary stream */
typedef struct pl_ca_event_viewing_status
{
  DVB_EVENT_REF event_ref;
  void *extra_info;
  ULONG stream_types;
  ULONG viewing_problem;
  UBYTE entitlement_type;
  UBYTE entitlement_status;
  UBYTE extra_authorisation;
} PL_CA_EVENT_VIEWING_STATUS;

typedef struct pl_ca_event_viewing_status_ex
{
  DVB_EVENT_REF event_ref;
  void   *extra_info;
  ULONG   stream_types;
  ULONG   viewing_problem;
  UBYTE   entitlement_type;
  UBYTE   entitlement_status;
  UBYTE   extra_authorisation;
  UBYTE   master_slave_status;
  /*CQ 992370 - CLONE of 971174: [SKYLA] Notification of Prepaid Services Recharge*/
  ULONG   ca_service_id;
} PL_CA_EVENT_VIEWING_STATUS_EX;


/*! \brief  Signals whether an event is purchasable or not */
typedef struct pl_ca_event_purchase_status
{
  DVB_EVENT_REF event_ref;
  void *extra_info;
  UBYTE purchasable;
}PL_CA_EVENT_PURCHASE_STATUS;

/*! \brief  Signals valid expiry date for OPPV events from RCED field*/
typedef struct pl_ca_ev_oppv_expiry_from_uccs_rced
{
    DVB_EVENT_REF   event_ref;
    ULONG           expiry_date;
}PL_CA_EV_OPPV_EXPIRY_FROM_UCCS_RCED;

/*! \brief Type of uccs data for CGMS-A and HDCP events from RCED field*/
typedef enum uccs_data_type
{
    UCCS_DATA_TYPE_UNDEFINED = 0,
    UCCS_DATA_TYPE_HDCP,
    UCCS_DATA_TYPE_CGMSA
}UCCS_DATA_TYPE;

/*! \brief Payload for CGMS-A and HDCP generate event EV_CA_SET_CGMSA_HDCP_FROM_UCCS_RCED    */
typedef struct pl_ca_ev_cgmsa_hdcp_from_uccs_rced
{
    UCCS_DATA_TYPE data_type;
    UBYTE attr_value;
}PL_CA_EV_CGMSA_HDCP_FROM_UCCS_RCED;

/*! \brief  Signals the status of a smart card in the STB has changed */
typedef struct pl_ca_card_status
{
  UBYTE card_type;
  UBYTE card_status;
}PL_CA_CARD_STATUS;

/*! \brief  Signals the configuration of the Conditional Access(CA) Module and the smart card */
typedef struct pl_ca_card_viewing_config
{
  ULONG card_id;
  ULONG subscriber_id;
  UBYTE card_type;
/* BEGIN_IRIS_DATA_TMS_PAM */
/* PURPOSE: Unchecked Card id information from vgc */
  ULONG unchecked_card_id;
/* END_IRIS_DATA_TMS_PAM */
}PL_CA_CARD_VIEWING_CONFIG;

/*! \brief  Signals the configuration of the Conditional Access(CA) card */
typedef struct pl_ca_card_config_ex
{
    UBYTE tag;
    union
    {
        CA_CARD_CONFIG_TYPE1 card_config_type1;
        CA_CARD_INFO  card_info;
    } card_config;
}PL_CA_CARD_CONFIG_EX;

/*! \brief  Signals the version of the CA system */
typedef struct pl_ca_version
{
  ULONG ca_api_version;
}PL_CA_VERSION;

/*! \brief   Signals the request of an OSD message display */
typedef struct pl_ca_osd_msg
{
  void *extra_info;
  ULONG msg_handle;
  UBYTE msg_number;
  ULONG msg_text_length;
}PL_CA_OSD_MSG;

/*! \brief  Signals the status of the overt finger print display */
typedef struct pl_ca_fp_msg
{
  USHORT x;
  USHORT y;
  USHORT width;
  USHORT height;
  UBYTE  fp_display_status;
}PL_CA_FP_MSG;

/*! \brief  Payload for the event: EV_CA_NEW_PMT_UPDATE */
typedef struct pl_ca_new_pmt_update
{
    DVB_EVENT_REF event_ref;
    TAG xconnection;
}PL_CA_NEW_PMT_UPDATE;

/*! \brief  Added for BISS(Basic Interoperable Scrambling System) Support */
typedef struct pl_ca_new_biss_program
{
    DVB_EVENT_REF event_ref;
    TAG xconnection;
}PL_CA_NEW_BISS_PROGRAM;

/*! \brief  Payload for personal bit modification signalled
                 thro' CA_EV_CA_MODULE_CONFIG  */
typedef struct pl_ca_personal_bit
{
  UBYTE reserved;           /* This bit is reserved for future use.
                                            Currently, this is not required */
}PL_CA_PERSONAL_BIT;

#ifdef ENABLE_FP_MONITORING
typedef struct pl_ca_pmt_response_status	
{
  UBYTE reserved;           /* This bit is reserved for future use.Currently, this is not required */
}PL_CA_PMT_RESPONSE_STATUS;	
#endif

/*! \brief Payload for notifying application if service is non NDS scrambled */
typedef struct pl_ca_non_nds_scrambled
{
    USHORT *ca_system_id;
    USHORT no_of_unknown_CAsysID;
    TAG    xconnection; /*Added the xconnection for context based implementation*/
}PL_UNKNOWN_CAS;

/* CQ989672-HEP Implementation */

typedef struct smartcard_purchase_info
{
    UBYTE purchase_method;      /*purchase method is must pass from engine for this implementation*/
    UBYTE *pin;			/*optional parameter*/
    UBYTE pin_length;	/* 0 if pin is not used
							4 if valid pin is used
For any other value invalid param error is returned*/
    UBYTE reserved[24];
}SMARTCARD_PURCHASE_INFO;

/*! \brief  Structure giving information about auxiliary data for purchase
*           Used by the application to perform a HeadEnd purchase-related action for timebeing
*           and it is expected to be used for IPPV purchase also.
*
*  \member[in]         purchase_method          purchase method used
*  \member[in]         offer_id                 Offer id of the asset to be purchased
*  \member[in]         purchase_type            0x00 - domain
*                                               0x01 - device
*  \member[in]         purchasable_entity       0x00 ppv event
*                                               0x01 pvod asset
*                                               0x02 pdl asset
*                                               0x03 service package
*                                               0x04 iapp
*                                               0x05 reserved
*  \member[in]         action                   Action to represent head end purchase or not
*  \member[in]         display_price_length     price string length
*  \member[in]         display_price            price string
*/
typedef struct headend_purchase_info
{
    UBYTE purchase_method;
    ULONG offer_id;
    UBYTE purchase_type; /*DOMAIN or DEVICE purchase*/
    UBYTE purchasable_entity;
    UBYTE price_length;
    UBYTE *price; 	/*Application to allocate and store the price value and pass on the pointer to the API*/
    UBYTE *pin;		/*optional parameter*/
    UBYTE pin_length;		 /* 0 if pin is not used	4 if valid pin is used For any other value invalid param error is returned*/
    UBYTE reserved[12];

}HEADEND_PURCHASE_INFO;

typedef struct hep_metadata_tag_value
{
    UBYTE *tag;
    UBYTE *value;
}HEP_METADATA_TAG_VALUE;

typedef struct ca_purchase_info
{
    UBYTE tag;
    union
    {
        SMARTCARD_PURCHASE_INFO          sc_purchase_info;
        HEADEND_PURCHASE_INFO            hep_info;
    }info;
}CA_PURCHASE_INFO;

typedef struct purchase_history_request
{
    UBYTE *filter;				/*filter string */
    ULONG filter_length;
    UBYTE purchaseType;			/*domain or device purchase*/
    UBYTE tag;	/* value represents the purchase HEP or normal IPPV or silent IPPV*/
}PURCHASE_HISTORY_REQUEST;

/*! \brief  Signals the status of purchase request to application */

typedef struct head_end_purchase_status_desc
{
    ULONG offer_id;
    UBYTE purchase_status;
    UBYTE purchase_error_code;
    /*Purchase reciept is no longer used to identify the purchase;
    This is still kept for future use*/
    UBYTE purchase_receipt_length;
    UBYTE purchase_receipt[MAX_PURCHASE_RECEIPT_LENGTH];
}HEAD_END_PURCHASE_STATUS_DESC;

typedef struct view_report_status_desc
{
    ULONG offer_id;
    HEP_VIEW_REPORT_UPDATE_STATUS view_report_update_status;
    HEP_COMPLETED_REASON view_report_error_code;
    ULONG expiration_date;
}VIEW_REPORT_STATUS_DESC;

typedef struct smartcard_purchase_status_desc
{
    DVB_EVENT_REF event_ref;
    USHORT slot_number;
    ULONG problem;
    UBYTE reserved_bytes[4];
}SMARTCARD_PURCHASE_STATUS_DESC;


/*! \brief  Signals the status of purchase history completed to application */
typedef struct pl_ev_ca_purchase_history_completed
{
    ULONG history_handle;
    UBYTE history_status;
    UBYTE history_status_reason;
    ULONG actual_buffer_size;
}PL_CA_GET_PURCHASE_HISTORY_COMPLETED;

/*! \brief  Payload for change in card data */
typedef struct pl_ca_change_in_card_data
{
    ULONG payload_handle;
    ULONG size;
} PL_CA_CHANGE_IN_CARD_DATA;

/*! \brief   Type of the QR Code purchase */
typedef enum qr_code_req_type
{
    QR_CODE_REQ_TYPE_UNDEFINED        = 0,
    QR_CODE_REQ_TYPE_PURCHASE_HISTORY_IPPV,
    QR_CODE_REQ_TYPE_PURCHASE_HISTORY_OPPV,
    QR_CODE_REQ_TYPE_MAX_VALUE
    /* New members can be added in future and it should be added before
     * QR_CODE_REQ_TYPE_MAX_VALUE
     */
} QR_CODE_REQ_TYPE;

/*! \brief qr code request info for purchase */
typedef struct qr_code_purchase_info
{
    DVB_EVENT_REF event_ref;
    TAG           *purchase_option_tag;
} QR_CODE_PURCHASE_INFO;

/*! \brief qr code request info */
typedef struct qr_code_req_info
{
    QR_CODE_REQ_TYPE req_type;
    union
    {
        QR_CODE_PURCHASE_INFO *purchase_info;
    }req;
} QR_CODE_REQ_INFO;

/*! \brief  Payload for QR code bitmap generate event EV_CA_QR_CODE_BITMAP_STATUS */
typedef struct pl_app_qr_code_msg
{
    UBYTE      *buffer;
    QR_CODE_REQ_TYPE  req_type;
    GCA_STATUS            ret_status;
} PL_APP_QR_CODE_MSG;

/*! \brief  Finger print(FP) display status */
typedef enum {
    FP_REMOVED = 0,
    FP_DISPLAYED,
    FP_RECEIVED
} FP_DISPLAY_STATUS;

typedef struct _POSITION{
    int32_t xPos;
    int32_t yPos;
}FP_ANIM_POSITION;

typedef struct _fp_anim_props
{
    FP_ANIM_POSITION start_pos;
    FP_ANIM_POSITION end_pos;
    USHORT width;
    USHORT height;
    LONG anim_duration;
}FP_ANIM_PROPS;

/*! \brief   Overt Fingerprint CLUT sizes */
typedef enum  {
    FP_CLUT_FOUR_COLORS=4,
    FP_CLUT_SIXTEEN_COLORS=16,
    FP_CLUT_TWO_FIFTY_FIVE_COLORS=255
} FP_CLUT_COLOR_DEPTH;

/*! \brief   SAC Status */
typedef struct vgdrm_sac_status_info
{
    VGDRM_SAC_STATUS                 sac_error_type;
} VGDRM_SAC_STATUS_INFO;

/*! \brief   CADRM diagnostic parameters */
typedef union
{
    VGDRM_SAC_STATUS_INFO   *sgw_sac_info;            /*SGW SAC information */
} CADRM_DIAGNOSTIC_PARAMETER;

/*! \brief   Payload SAC Status */
typedef struct pl_vgdrm_sac_status
{
    VGDRM_SAC_STATUS_INFO    sac_status;
} PL_VGDRM_SAC_STATUS;

typedef struct pl_vgdrm_drma_status
{
    VGDRM_DRMA_STATUS   drma_status;
} PL_VGDRM_DRMA_STATUS;

typedef struct pl_vgdrm_dsam_init_status
{
    VGDRM_DSAM_INIT_STATUS dsam_init_status;
} PL_VGDRM_DSAM_INIT_STATUS;


#ifndef MAX_CA_VIEWING_STATUS_WORDS
    #define MAX_CA_VIEWING_STATUS_WORDS     (1)
#endif

#ifndef MAX_DRM_VIEWING_STATUS_WORDS
    #define MAX_DRM_VIEWING_STATUS_WORDS  (1)
#endif

#if ((MAX_CA_VIEWING_STATUS_WORDS + MAX_DRM_VIEWING_STATUS_WORDS) > (8))
    #error PL_CADRM_VIEWING_STATUS crossed maximum limit
#endif

/*For HDI projects MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN should not be defined in project config file.
Even if it is defined it should not exceed 1 */
#ifdef MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN

#if ((MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN) > (192))
    #error MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN exceeding 192 and will result in crossing payload PL_CADRM_VIEWING_STATUS max limit
#endif

#define CASM_MAX_CONTENT_IDENTIFIER_LEN                  (MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)
                                                /*!< @brief Maximum length of Content identifier */
#else
#define CASM_MAX_CONTENT_IDENTIFIER_LEN                  (1U)     /*!< @brief Maximum Default length of Content identifier */
#endif /* MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN */

typedef enum
{
    CADRM_ENCRYPTION_TYPE_INVALID,
    CADRM_ENCRYPTION_TYPE_CA,
    CADRM_ENCRYPTION_TYPE_DRM
}CADRM_ENCRYPTION_TYPE;

typedef enum
{
    CADRM_EVENT_REF_TYPE_DVB_EVENT = 0,
    CADRM_EVENT_REF_TYPE_CONTENT_ID = 1
}CADRM_EVENT_REF_TYPE;

/*! \brief Generic event reference*/
typedef struct generic_cadrm_event_ref
{
    CADRM_EVENT_REF_TYPE type; /*!< Event reference type */
    union
    {
        DVB_EVENT_REF dvb_ref;
        UBYTE content_identifier[CASM_MAX_CONTENT_IDENTIFIER_LEN];
    }event_ref;
}CADRM_EVENT_REF;

typedef struct pl_cadrm_viewing_status
{
    CADRM_EVENT_REF generic_event_ref;
    void   *xconnection ;
    ULONG   stream_types;
    UBYTE   entitlement_type;
    UBYTE   entitlement_status;
    UBYTE   extra_authorisation;
    UBYTE   master_slave_status;
    ULONG   ca_service_id;
    CADRM_ENCRYPTION_TYPE  encryption_type;
    ULONG viewing_problem_ca[MAX_CA_VIEWING_STATUS_WORDS];
    ULONG viewing_problem_drm[MAX_DRM_VIEWING_STATUS_WORDS];
} PL_CADRM_VIEWING_STATUS;

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
typedef struct pl_gateway_client_cadrm_viewing_status
{
    ULONG           xconnection;
    ULONG           ca_viewing_problem;
    ULONG           drm_viewing_problem;
    ULONG           ca_card_error;
    DVB_EVENT_REF   dvb_ref;
}PL_GATEWAY_CLIENT_CADRM_VIEWING_STATUS;
#endif

typedef struct hep_purchase_property_type_string
{
    USHORT      length;
    UBYTE       *ptr;
}HEP_PURCHASE_PROPERTY_TYPE_STRING;

typedef ULONG                                       PURCHASE_OFFER_ID;
typedef ULONG                                       PURCHASE_ASSET_ID;
typedef HEP_PURCHASE_PROPERTY_TYPE_STRING           PURCHASE_ID;
typedef HEP_PURCHASE_PROPERTY_TYPE_STRING           PURCHASE_HOUSE_HOLD_ID;
typedef HEP_PURCHASE_PROPERTY_TYPE_STRING           HEP_PURCHASE_UNIQUE_ID;
typedef HEP_PURCHASE_PROPERTY_TYPE_STRING           HEP_PURCHASE_CURRENCY_CODE;
typedef HEP_PURCHASE_PROPERTY_TYPE_STRING           HEP_OPTION_DATA_BUFFER;
typedef ULONG                                       RESERVED_BYTES_DATA_TYPES;
typedef HEP_PURCHASE_PROPERTY_TYPE_STRING           PURCHASE_PRODUCT_NAME;
typedef HEP_PURCHASE_PROPERTY_TYPE_STRING           PURCHASE_PRODUCT_PRICE;
typedef ULONG                                       PURCHASE_PAYMENT_TYPE;


typedef enum casm_purchase_type
{
    CASM_PURCHASE_TYPE_INVALID,
    CASM_PURCHASE_TYPE_SMART_CARD,
    CASM_PURCHASE_TYPE_CA_HEP_PURCHASE,
    CASM_PURCHASE_TYPE_HEP_PURCHASE,
    CASM_PURCHASE_TYPE_MAX
}CASM_PURCHASE_TYPE;

typedef enum authorization_req_param_type
{
    AUTHORIZATION_REQUEST_PARAM_TYPE_INVALID,
    AUTHORIZATION_REQUEST_PARAM_TYPE_DEVICE_INFO,
    AUTHORIZATION_REQUEST_PARAM_TYPE_OFFERID_LIST,
    AUTHORIZATION_REQUEST_PARAM_TYPE_ASSETID_LIST,
    AUTHORIZATION_REQUEST_PARAM_TYPE_LAST
}AUTHORIZATION_REQUEST_PARAM_TYPE;

typedef enum authorization_status_param_type
{
    AUTHORIZATION_STATUS_PARAM_TYPE_INVALID,
    AUTHORIZATION_STATUS_PARAM_TYPE_HEP_DATA,
    AUTHORIZATION_STATUS_PARAM_TYPE_LAST
}AUTHORIZATION_STATUS_PARAM_TYPE;

typedef enum casm_offer_id_authorization_status
{
    CASM_OFFER_ID_AUTHORIZATION_STATUS_UNKNOWN,
    CASM_OFFER_ID_AUTHORIZATION_STATUS_AUTHORIZED,
    CASM_OFFER_ID_AUTHORIZATION_STATUS_NOT_AUTHORIZED,
    CASM_OFFER_ID_AUTHORIZATION_STATUS_MAX
}CASM_OFFER_ID_AUTHORIZATION_STATUS;

typedef enum casm_check_authorization_res_param_type
{
    CASM_CHECK_AUTHORIZATION_RES_PARAM_TYPE_INVALID,
    CASM_CHECK_AUTHORIZATION_RES_PARAM_TYPE_HEP,
    CASM_PURCHASE_OPTION_RES_PARAM_TYPE_LAST
}CASM_CHECK_AUTHORIZATION_RES_PARAM_TYPE;

typedef enum casm_purchase_response_param_type
{
    CASM_PURCHASE_RESPONSE_PARAM_TYPE_INVALID,
    CASM_PURCHASE_RESPONSE_PARAM_TYPE_CARD,
    CASM_PURCHASE_RESPONSE_PARAM_TYPE_CA_HEP,
    CASM_PURCHASE_RESPONSE_PARAM_TYPE_HEP,
    CASM_PURCHASE_OPTION_PARAM_TYPE_LAST
}CASM_PURCHASE_RESPONSE_PARAM_TYPE;

typedef enum casm_view_report_resp_param_type
{
    CASM_VIEW_REPORT_RESP_PARAM_TYPE_INVALID,
    CASM_VIEW_REPORT_RESP_PARAM_TYPE_HEP,
    CASM_VIEW_REPORT_RESP_PARAM_TYPE_LAST
}CASM_VIEW_REPORT_RESP_PARAM_TYPE;


typedef enum casm_purchase_req_param_type
{
    CASM_PURCHASE_REQ_PARAM_TYPE_INVALID,
    CASM_PURCHASE_OPTION_PARAM_TYPE_DVB_EVENT_REF,
    CASM_PURCHASE_REQ_PARAM_TYPE_CA_OPTION_TAG,
    CASM_PURCHASE_REQ_PARAM_TYPE_CA_SC_PUR_INFO,
    CASM_PURCHASE_REQ_PARAM_TYPE_CA_HE_PUR_INFO,
    CASM_PURCHASE_REQ_PARAM_TYPE_HOUSE_HOLD_ID,
    CASM_PURCHASE_REQ_PARAM_TYPE_DEVICE_INFO,
    CASM_PURCHASE_REQ_PARAM_TYPE_OFFER_ID,
    CASM_PURCHASE_REQ_PARAM_TYPE_FECM_BUNDLE,
    CASM_PURCHASE_REQ_PARAM_TYPE_PRODUCT_NAME,
    CASM_PURCHASE_REQ_PARAM_TYPE_PRODUCT_PRICE,
    CASM_PURCHASE_REQ_PARAM_TYPE_PAYMENT_TYPE,
    CASM_PURCHASE_REQ_PARAM_TYPE_LAST
}CASM_PURCHASE_REQ_PARAM_TYPE;

typedef enum casm_offerid_list_request_type
{
    CASM_OFFERID_LIST_REQUEST_TYPE_ONE,
    CASM_OFFERID_LIST_REQUEST_TYPE_GROUP,
    CASM_OFFERID_LIST_REQUEST_TYPE_ALL,
    CASM_OFFERID_LIST_REQUEST_TYPE_LAST
}CASM_OFFERID_LIST_REQUEST_TYPE;

typedef enum casm_authorization_response_status
{
    CASM_REQUEST_STATUS_OK,
    CASM_REQUEST_STATUS_NOT_OK,
    CASM_REQUEST_STATUS_TIMEOUT,
    CASM_REQUEST_STATUS_SESSION_UNAVAILABLE,
    CASM_REQUEST_STATUS_PARTIAL,
    CASM_REQUEST_STATUS_MEMORY_UNAVAILABLE,
    CASM_REQUEST_STATUS_INVALID_PARMETER,
    CASM_REQUEST_STATUS_LAST
    /* add any other types of error here */
}CASM_AUTHORIZATION_REPONSE_STATUS;

typedef enum casm_crypto_operation_type
{
    CASM_CRYPTO_OPERATION_TYPE_ENCRYPT,
    CASM_CRYPTO_OPERATION_TYPE_DECRYPT,
    CASM_CRYPTO_OPERATION_TYPE_HASH_CALC,
    CASM_CRYPTO_OPERATION_TYPE_MINI_ENCRYPT,
    CASM_CRYPTO_OPERATION_TYPE_MINI_DECRYPT
}CASM_CRYPTO_OPERATION_TYPE;

typedef enum casm_crypto_operation_key_type
{
    CASM_CRYPTO_OPERATION_KEY_TYPE_INDEX,
    CASM_CRYPTO_OPERATION_KEY_TYPE_SEED,
    CASM_CRYPTO_OPERATION_KEY_TYPE_CLEAR
}CASM_CRYPTO_OPERATION_KEY_TYPE;

typedef enum casm_viewed_report_req_param_type
{
    CASM_VIEWED_REPORT_REQ_PARAM_TYPE_INVALID,
    CASM_VIEWED_REPORT_REQ_PARAM_TYPE_HOUSE_HOLD_ID,
    CASM_VIEWED_REPORT_REQ_PARAM_TYPE_DEVICE_INFO,
    CASM_VIEWED_REPORT_REQ_PARAM_TYPE_OFFER_ID,
    CASM_VIEWED_REPORT_REQ_PARAM_TYPE_VIEW_REPORT_META_INFO,
    CASM_VIEWED_REPORT_REQ_PARAM_TYPE_PURCHASE_METADATA,
    CASM_VIEWED_REPORT_REQ_PARAM_TYPE_LAST
}CASM_VIEWED_REPORT_REQ_PARAM_TYPE;

typedef enum casm_purchase_metadata_type
{
    CASM_PURCHASE_METADATA_TYPE_ASSET_INVALID,
    CASM_PURCHASE_METADATA_TYPE_ASSET_TITLE,
    CASM_PURCHASE_METADATA_TYPE_ASSET_LAST
}CASM_PURCHASE_METADATA_TYPE;

typedef struct hep_offer_id_list
{
    ULONG               num_of_offer_id;
    PURCHASE_OFFER_ID*  offer_id;
}OFFER_ID_LIST;

typedef struct hep_asset_id_list
{
    ULONG               num_of_asset_id;
    PURCHASE_ASSET_ID*  asset_id;
}ASSET_ID_LIST;

typedef struct casm_authorize_check_param
{
    AUTHORIZATION_REQUEST_PARAM_TYPE    param_type;
    union
    {
        /* OTT -DRM- PURCHASE related */
        PURCHASE_DEVICE_INFO    device_info;
        OFFER_ID_LIST           oid_list;
        ASSET_ID_LIST           aid_list;
    }data;
}CASM_PURCHASE_AUTHORIZE_CHECK_PARAM;

typedef struct casm_authorization_check_request
{
    CASM_PURCHASE_TYPE                  purchase_type;
    CASM_PURCHASE_AUTHORIZE_CHECK_PARAM *param;
    ULONG                               number_of_params;
    RESERVED_BYTES_DATA_TYPES           Reserved[MAX_SIZE_RESERVED_IN_WORDS];
}CASM_AUTHORIZATION_CHECK_REQUEST;

typedef struct casm_authorize_status_data
{
    CASM_OFFER_ID_AUTHORIZATION_STATUS  status;
    ULONG                               expiration_date;
    PURCHASE_OFFER_ID                   offer_id;
    PURCHASE_ASSET_ID                   asset_id;
}CASM_AUTHORIZE_STATUS_DATA;

typedef struct casm_authorize_status_param
{
    AUTHORIZATION_STATUS_PARAM_TYPE     param_type;
    union
    {
        /*  Introduce new structure here if anything required, to handle future use case,
            and add corresponding param type also in AUTHORIZATION_STATUS_PARAM_TYPE */
        CASM_AUTHORIZE_STATUS_DATA  hep;
    }data;
}CASM_PURCHASE_AUTHORIZE_STATUS_PARAM;

typedef struct casm_get_authorization_status
{
    CASM_PURCHASE_TYPE                      purchase_type;
    CASM_PURCHASE_AUTHORIZE_STATUS_PARAM    *param;
    ULONG                                   number_of_params;
    RESERVED_BYTES_DATA_TYPES               Reserved[MAX_SIZE_RESERVED_IN_WORDS];
}CASM_GET_AUTHORIZATION_STATUS;

typedef struct casm_authorization_response_hep
{
    /* OTT -DRM- PURCHASE related */
    ULONG                               num_of_results;
    CASM_AUTHORIZATION_REPONSE_STATUS   status;

}CASM_AUTHORIZATION_RESPONSE_HEP;

typedef struct casm_check_authorization_response
{
    CASM_CHECK_AUTHORIZATION_RES_PARAM_TYPE param_type;
    union
    {
        CASM_AUTHORIZATION_RESPONSE_HEP     hep;
    }data;
}CASM_CHECK_AUTHORIZATION_RESPONSE;

typedef struct casm_purchase_response_data_sc
{
    DVB_EVENT_REF       event_ref;
    USHORT              slot_number;
    ULONG               problem;

}CASM_EV_PURCHASE_RESPONSE_DATA_SC;

typedef struct casm_purchase_response_data_ca_hep
{
    ULONG       offer_id;
    UBYTE       purchase_status;
    UBYTE       purchase_error_code;
    UBYTE       purchase_receipt_length;
    UBYTE       purchase_receipt[MAX_PURCHASE_RECEIPT_LENGTH];
}CASM_EV_PURCHASE_RESPONSE_DATA_CA_HEP;


typedef struct casm_purchase_response_data_hep
{
    PURCHASE_OFFER_ID       offer_id;
/* Caller should copy the data (CMI memory ) to their own buffer because pointer given will be freed once the control returns back to CASM_TASK */
    PURCHASE_ID             purchase_id;
    ULONG                   rental_period;
    ULONG                   error_code;
    ULONG                   request_tag;
    ULONG                   expiration_date;
}CASM_EV_PURCHASE_RESPONSE_DATA_HEP;

typedef struct casm_viewed_response_data_hep
{
    ULONG                   request_tag;
    VIEW_REPORT_STATUS_DESC msg_info;
}CASM_EV_VIEWED_RESPONSE_DATA_HEP;


typedef struct PurchaseCompleteDescriptor
{
    UBYTE tag;
    union
    {
        HEAD_END_PURCHASE_STATUS_DESC hep_status_descriptor;
        SMARTCARD_PURCHASE_STATUS_DESC sc_purchase_status_descriptor;
        CASM_EV_PURCHASE_RESPONSE_DATA_HEP hep_data; /* donoting the direct hep purchase data, not via verifier*/
    }purchase_status_descriptor;
}PL_CA_PURCHASE_COMPLETED;

typedef struct casm_ev_purchase_response
{
    CASM_PURCHASE_RESPONSE_PARAM_TYPE       param_type;
    union
    {
        CASM_EV_PURCHASE_RESPONSE_DATA_SC       sc;     /* CA SC purchase related */
        CASM_EV_PURCHASE_RESPONSE_DATA_CA_HEP   ca_hep; /* CA HEP purchase related */
        CASM_EV_PURCHASE_RESPONSE_DATA_HEP      hep;    /* HEP purchase related */
    }data;
}CASM_PURCHASE_RESPONSE;

typedef struct casm_ev_pullemm_response
{
    PURCHASE_OFFER_ID       offer_id;
    ULONG                   error_code;
}CASM_PULLEMM_RESPONSE;

typedef struct casm_view_report_response
{
    CASM_VIEW_REPORT_RESP_PARAM_TYPE       param_type;
    union
    {
       CASM_EV_VIEWED_RESPONSE_DATA_HEP      hep;    /* HEP purchase related */
    /* for CA HEP & SC related purchase respose will be posted by EV_CA_VIEW_REPORT_COMPLETED */
    }data;
}CASM_VIEW_REPORT_RESPONSE;

typedef struct casm_purchase_bundle_info
{
    USHORT      bundle_length;
    UBYTE       *purchase_bundle;
}CASM_PURCHASE_BUNDLE_INFO;

typedef struct casm_purchase_req_param
{
    CASM_PURCHASE_REQ_PARAM_TYPE        param_type;
    union
    {
        DVB_EVENT_REF                   event_ref;
        TAG                             option_tag;
        SMARTCARD_PURCHASE_INFO         sc_purchase_info;
        HEADEND_PURCHASE_INFO           ca_hep_info;
        PURCHASE_HOUSE_HOLD_ID          household;
        PURCHASE_DEVICE_INFO            device_info;
        PURCHASE_OFFER_ID               offer_id;
        CASM_PURCHASE_BUNDLE_INFO       hfecm;
        PURCHASE_PRODUCT_NAME           product_name;
        PURCHASE_PRODUCT_PRICE          product_price;
        PURCHASE_PAYMENT_TYPE           payment_type;
    }data;

}CASM_PURCHASE_REQUEST_PARAM;

typedef struct casm_purchase_req_buy
{
    CASM_PURCHASE_TYPE              purchase_type;
    CASM_PURCHASE_REQUEST_PARAM     *param;
    ULONG                           number_of_params;
    RESERVED_BYTES_DATA_TYPES       Reserved[MAX_SIZE_RESERVED_IN_WORDS];
}CASM_PURCHASE_REQ_BUY;

typedef struct purchase_viewed_content_info
{
    ULONG                           number_of_params;
    HEP_METADATA_TAG_VALUE          params_data;
}PURCHASE_VIEWED_CONTENT_INFO;

typedef struct purchase_metadata_type_value
{
    CASM_PURCHASE_METADATA_TYPE metadata_type;
    UBYTE *value;
}PURCHASE_METADATA_TYPE_VALUE;

typedef struct purchase_metadata_info
{
    ULONG  number_of_params;
    PURCHASE_METADATA_TYPE_VALUE *meta_data_value;
} PURCHASE_METADATA_INFO;

typedef struct casm_purchase_view_report_param
{
    CASM_VIEWED_REPORT_REQ_PARAM_TYPE   param_type;
    union
    {
        PURCHASE_HOUSE_HOLD_ID          household;
        PURCHASE_DEVICE_INFO            device_info;
        PURCHASE_OFFER_ID               offer_id;
        PURCHASE_ID                     purchase_id;
        /* content instance id to be added if really required */
        PURCHASE_VIEWED_CONTENT_INFO    content_details;
        PURCHASE_METADATA_INFO           meta_data;
    }data;
}CASM_PURCHASE_VIEW_REPORT_PARAM;

typedef struct casm_purchase_viewed_info
{
    CASM_PURCHASE_TYPE                  purchase_type;
    CASM_PURCHASE_VIEW_REPORT_PARAM     *param;
    ULONG                               number_of_params;
    RESERVED_BYTES_DATA_TYPES           Reserved[MAX_SIZE_RESERVED_IN_WORDS];
}CASM_PURCHASE_VIEWED_INFO;

/* Engine related. Need to conclude during review */
#define CASM_HEP_INVALID_OFFER_ID                               0
/* Purchase related callbacks */
typedef GCA_STATUS (*CASM_API_AUTHORIZATION_RESPONSE_LISTENER) (CASM_REQUEST_TAG request_tag, CASM_USER_TAG user_tag, CASM_CHECK_AUTHORIZATION_RESPONSE *response);
typedef GCA_STATUS (*CASM_API_MAKE_PURCHASE_RESPONSE_LISTENER)(CASM_REQUEST_TAG request_tag,CASM_USER_TAG user_tag,CASM_PURCHASE_RESPONSE *response);
typedef GCA_STATUS (*CASM_API_VIEWED_REPORT_RESPONSE_LISTENER)(CASM_REQUEST_TAG request_tag,CASM_USER_TAG user_tag,CASM_VIEW_REPORT_RESPONSE *response);

/* Pullemm related callback
   User_tag can be used for future reference if required*/
typedef GCA_STATUS (*CASM_API_PULLEMM_RESPONSE_LISTENER)(CASM_USER_TAG user_tag,CASM_PULLEMM_RESPONSE *response);

typedef struct ca_pullemm_request_pl
{
    PURCHASE_OFFER_ID                           offer_id;
    CASM_API_PULLEMM_RESPONSE_LISTENER          call_back;
}CA_PULLEMM_REQUEST_PL;

typedef struct ca_pullemm_timer_expiry_pl
{
    void*         timer_handle;
}CA_PULLEMM_TIMER_EXPIRY_PL;

/* Structure holding required field for authorization response cb*/
typedef struct _PL_AUTHORIZATION_RESPONSE
{
    CASM_REQUEST_TAG    request_tag;
    CASM_AUTHORIZATION_REPONSE_STATUS error_status;
    ULONG   num_of_results;
} PL_AUTHORIZATION_RESPONSE;

typedef struct pl_ca_proximity_state
{
    PROXIMITY_CONFIG_STATE pxm_state;
} PL_CA_PROXIMITY_STATE;

typedef struct casm_crypto_key_data
{
    CASM_CRYPTO_OPERATION_KEY_TYPE  key_type;
    UBYTE                           key_length;
    UBYTE                           *key_data;
}CASM_CRYPTO_KEY_DATA;

typedef struct casm_crypto_control_info
{
    CASM_CRYPTO_OPERATION_TYPE      operation_type;
    CASM_CRYPTO_KEY_DATA            *key_data;
    RESERVED_BYTES_DATA_TYPES       Reserved[MAX_SIZE_RESERVED_IN_WORDS];
}CASM_CRYPTO_CONTROL_INFO;

typedef struct casm_key_data_set
{
    UBYTE                             key_length;
    UBYTE                             *key_data;
}CASM_KEY_DATA_SET;
typedef struct casm_key_seed_data_set
{
    ULONG                             seed_length;
    UBYTE                             *seed_data;
    ULONG                             key_length;
    UBYTE                             *key_data;
}CASM_KEY_SEED_DATA_SET;
typedef union {
    CASM_KEY_DATA_SET key_data_set;
    CASM_KEY_SEED_DATA_SET key_seed_data_set;
}CASM_APPKEY_KEY_SET;
typedef struct casm_crypto_appkey_key_data
{
    CASM_CRYPTO_OPERATION_KEY_TYPE    key_type;
    CASM_APPKEY_KEY_SET               key_set;
}CASM_CRYPTO_APPKEY_KEY_DATA;

typedef struct casm_crypto_appkey_control_info
{
    CASM_CRYPTO_OPERATION_TYPE      operation_type;
    CASM_CRYPTO_APPKEY_KEY_DATA     *key_data;
    RESERVED_BYTES_DATA_TYPES       Reserved[MAX_SIZE_RESERVED_IN_WORDS];
}CASM_CRYPTO_APPKEY_CONTROL_INFO;

typedef struct casm_crypto_data_info
{
    UBYTE                           *input_data;
    ULONG                           input_data_size;
    UBYTE                           *output_data;
    ULONG                           *output_data_size;
    RESERVED_BYTES_DATA_TYPES       Reserved[MAX_SIZE_RESERVED_IN_WORDS];
}CASM_CRYPTO_DATA_INFO;

typedef struct ca_purchase_data_req
{
    UBYTE   price_length;
    UBYTE   *price;
    ULONG   offer_id;
}CA_PURCHASE_DATA_REQ;

typedef enum ca_purchase_req_type
{
    CA_PURCHASE_REQ_TYPE_HEP_AUTHORIZATION_DATA,
    CA_PURCHASE_REQ_TYPE_UPDATE_CUMULATIVE_BALANCE
}CA_PURCHASE_REQ_TYPE;

typedef struct ca_ext_diag_service_request_desc
{
    UBYTE        descriptor_tag;
    UBYTE        descriptor_length;
    USHORT       parameter_type;
}CA_EXTENDED_DIAGNOSTIC_REQUEST_DESCRIPTOR;

typedef struct ca_ext_diag_service_response_desc
{
    UBYTE       descriptor_tag;
    UBYTE       descriptor_length;
    UBYTE       request_status;
    UBYTE       diagnostic_string[EXT_DIAG_STRING_LEN];
}CA_EXTENDED_DIAGNOSTIC_RESPONSE_DESCRIPTOR;

/* SRVICE_BITMAP_SLOT_DESCRIPTOR */
typedef struct ca_service_bitmap_slot_desc
{
   UBYTE   descriptor_tag;
   UBYTE   descriptor_length;
   UBYTE   base_service_id[4];
   UBYTE   expiration_date[12];
   UBYTE   flags;
   UBYTE   bitmap_len;
   UBYTE   bitmap[32];
}CA_SERVICE_BITMAP_SLOT_DESCRIPTOR;



/*! @} */


 /**************
  * prototypes *
  **************/
/*! \ingroup apicagen_functions
  * @{
  */

/***************************************************************************************************
*
*  Function Name : APICaEventStatusDisable
*
****************************************************************************************************/
/*!
*  \brief         Enable the posting of event status information to
*                  the application. It is expected that the EPG invoke this
*                  function on entry to an interactive application in order to
*                  silence viewing and purchase info events.
*
*  \param[]         none
*
*  \return            GCA_STATUS                OK
*
****************************************************************************************************/
GCA_STATUS APICaEventStatusDisable(void);

/***************************************************************************************************
*
*  Function Name : APICaEventStatusEnable
*
****************************************************************************************************/
/*!
*  \brief         Disable the posting of event status information to
*                   the application. It is expected that the EPG invoke this
*                   functon whenever an interactive applications exits.
*
*  \param[]    none
*
*  \return       GCA_STATUS            OK
*
****************************************************************************************************/
GCA_STATUS APICaEventStatusEnable(void);

/***************************************************************************************************
*
*  Function Name : APICaEventFreezePurchaseOffer
*
****************************************************************************************************/
/*!
*  \brief               Requests that all the necessary data is held in order to allow the application to proceed with
*                         the last purchase offer.
*
*  \param[in]          *event_ref                  event reference
*  \param[in]          freeze
*                           TRUE: Freeze the purchase offer associated to the event described
*                           FASLE: Release the purchase offer associated to the event described
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaEventFreezePurchaseOffer(const DVB_EVENT_REF *event_ref, BOOLEAN freeze);

/***************************************************************************************************
*
*  Function Name : APICaEventEnquiry
*
****************************************************************************************************/
/*!
*  \brief               Called by the application to perform a future or present purchase-related enquiry.
*
*  \param[in]       *event_ref                    Unique reference to the event
*
*  \return            GCA_STATUS
*                        GCA_OK                         On success
*                        GCA_ACTION_FAILED      On failure
*                        GCA_INVALID_PARAMETERS
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaEventEnquiry(const DVB_EVENT_REF *event_ref);

/***************************************************************************************************
*
*  Function Name : APICaEventGetFirstPurchaseOption
*
****************************************************************************************************/
/*!
*  \brief                 Called by the application to get the purchase option detail (future or present)
*
*  \param[in]           *event_ref                     Unique reference to the event
*  \param[out]         *option_tag                    Tag that should be used if purchase of this option required
*  \param[out]         *type                             This is the entitlement type of the option available for purchase
*  \param[out]         *status                           Entitlement status
*  \param[out]         *price                            This indicates whether an analog taping can be made
*  \param[out]         *problem                       This parameter may also convey viewing restrictions/problems
*                                                                 as well as any purchase restriction/problems
*  \param[in,out]     *extra_info                     Extra purchase option details.Set to NULL unless extra
*                                                                 purchase option detail required
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_OK_MORE_OPTIONS_AVAILABLE
*                        GCA_OK_NO_MORE_OPTIONS_AVAILABLE
*                        GCA_INVALID_PARAMETERS
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaEventGetFirstPurchaseOption(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *type, UBYTE *status, CA_DATA *price, ULONG *problem, void *extra_info);

/***************************************************************************************************
*
*  Function Name : APICaEventGetFirstPurchaseOptionEx
*
****************************************************************************************************/
/*!
*  \brief               Called by the application to get purchase option detail (future or present), this is extended version of
*                          APICaEventGetFirstPurchaseOption
*
*  \param[in]           *event_ref                      Unique reference to the event
*  \param[out]         *option_tag                    Tag that should be used if purchase of this option required
*  \param[out]         *type                             This is the entitlement type of the option available for purchase
*  \param[out]         *status                           Entitlement status
*  \param[out]         *price                            Price information
*  \param[out]         *problem                       Problems
*  \param[out]         *extra_info                     Extra purchase option details
*
*  \return           GCA_STATUS
*                       GCA_OK_NO_MORE_OPTIONS_AVAILABLE
*                       GCA_OK_MORE_OPTIONS_AVAILABLE
*                       GCA_ACTION_FAILED
*                       GCA_INVALID_PARAMETERS
*                       GCA_NOT_SUPPORTED
*
****************************************************************************************************/

GCA_STATUS APICaEventGetFirstPurchaseOptionEx(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *type, UBYTE *status, CA_DATA *price, ULONG *problem, void *extra_info);


/*CQ:863468*/

/***************************************************************************************************
*
*  Function Name : APICaContentEnquiry
*
****************************************************************************************************/
/*!
*  \brief
*                       Returns Purchase options from Purchase bundle for given event reference
*

*  \param[in]           xconnection
*  \param[in]           *event_ref
*  \param[in]           *purchase_bundle
*
*  \return           GCA_STATUS
*                       GCA_OK_NO_MORE_OPTIONS_AVAILABLE
*                       GCA_OK_MORE_OPTIONS_AVAILABLE
*                       GCA_ACTION_FAILED
*                       GCA_INVALID_PARAMETERS
*                       GCA_NOT_SUPPORTED
*
****************************************************************************************************/


GCA_STATUS APICaContentEnquiry(TAG xconnection, const DVB_EVENT_REF* event_ref, UBYTE* purchase_bundle);


/***************************************************************************************************
*
*  Function Name : APICaEventGetFirstPurchaseOptionByType
*
****************************************************************************************************/
/*!
*  \brief                   To get first purchase option details, this is extended version of
*                             APICaEventGetFirstPurchaseOptionEx
*

*  \param[in]           *event_ref                     Unique reference to the event
*  \param[out]         *option_tag                    Tag that should be used if purchase of this option required
*  \param[out]         *type                             This is the entitlement type of the option available for purchase
*  \param[out]         *status                           Entitlement status
*  \param[out]         *price                            Price information
*  \param[out]         *problem                       Problems
*  \param[in]          extra_info_type             Extra information on purchase options
*  \param[out]          *extra_info                    Extra purchase option details
*
*  \return           GCA_STATUS
*                       GCA_OK_NO_MORE_OPTIONS_AVAILABLE
*                       GCA_OK_MORE_OPTIONS_AVAILABLE
*                       GCA_ACTION_FAILED
*                       GCA_INVALID_PARAMETERS
*                       GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaEventGetFirstPurchaseOptionByType(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *type, UBYTE *status, CA_DATA *price, ULONG *problem, UBYTE extra_info_type, void *extra_info);

/***************************************************************************************************
 *
 *  Function Name : APICaEventGetFirstPurchaseOptionByTypeEx
*
****************************************************************************************************/
/*!
*  \brief           To get first purchase option details along with FED, this is extended version of
 *                  APICaEventGetFirstPurchaseOptionByType
 *

*  \param[in]          *event_ref                    Unique reference to the event
*  \param[out]         *option_tag                   Tag that should be used if purchase of this option required
*  \param[out]         *type                         This is the entitlement type of the option available for purchase
*  \param[out]         *status                       Entitlement status
*  \param[out]         *price                        Price information
*  \param[in]          extra_info_type               Extra information on purchase options
*  \param[out]         *extra_info                   Extra purchase option details
*
*  \return           GCA_STATUS
 *      GCA_OK_NO_MORE_OPTIONS_AVAILABLE
 *      GCA_OK_MORE_OPTIONS_AVAILABLE
 *      GCA_ACTION_FAILED
 *      GCA_INVALID_PARAMETERS
 *      GCA_NOT_SUPPORTED
 *
****************************************************************************************************/
GCA_STATUS APICaEventGetFirstPurchaseOptionByTypeEx(const DVB_EVENT_REF *event_ref,
                                                    TAG *option_tag,
                                                    UBYTE *type,
                                                    UBYTE *status,
                                                    CA_DATA *price,
                                                    UBYTE extra_info_type,
                                                    void *extra_info);

/***************************************************************************************************
*
*  Function Name : APICaEventGetNextPurchaseOption
*
****************************************************************************************************/
/*!
*  \brief                 Called by the application to get purchase option detail (future or present)
*
*  \param[in]           *event_ref                     Unique reference to the event
*  \param[out]         *option_tag                    Tag that should be used if purchase of this option required
*  \param[out]         *type                             This is the entitlement type of the option available for purchase
*  \param[out]         *status                          Entitlement status
*  \param[out]         *price                            Price information
*  \param[out]         *problem                       Problems
*  \param[out]         *extra_info                    Extra purchase option details
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_OK_MORE_OPTIONS_AVAILABLE
*                        GCA_OK_NO_MORE_OPTIONS_AVAILABLE
*                        GCA_INVALID_PARAMETERS
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaEventGetNextPurchaseOption(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *type, UBYTE *status, CA_DATA *price, ULONG *problem, void *extra_info);

/***************************************************************************************************
*
*  Function Name : APICaEventGetNextPurchaseOptionEx
*
****************************************************************************************************/
/*!
*  \brief                      To get next purchase option details, this is extended version of
*                               APICaEventGetNextPurchaseOption
*
*
*  \param[in]           *event_ref                 Unique reference to the event
*  \param[out]         *option_tag                Tag that should be used if purchase of this option required
*  \param[out]         *type                         This is the entitlement type of the option available for purchase
*  \param[out]         *status                       Entitlement status
*  \param[out]         *price                        Price information
*  \param[out]         *problem                   Problems
*  \param[out]         *extra_info                Extra purchase option details
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_OK_MORE_OPTIONS_AVAILABLE
*                        GCA_OK_NO_MORE_OPTIONS_AVAILABLE
*                        GCA_INVALID_PARAMETERS
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaEventGetNextPurchaseOptionEx(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *type, UBYTE *status, CA_DATA *price, ULONG *problem, void *extra_info);

/***************************************************************************************************
*
*  Function Name : APICaEventGetNextPurchaseOptionByType
*
****************************************************************************************************/
/*!
*  \brief                 To get next purchase option details, this is extended version of
*                          APICaEventGetNextPurchaseOptionEx
*
*  \param[in]         *event_ref                 Unique reference to the event
*  \param[out]       *option_tag               Tag that should be used if purchase of this option required
*  \param[out]      *type                        This is the entitlement type of the option available for purchase
*  \param[out]      *status                      Entitlement status
*  \param[out]      *price                        Price information
*  \param[out]       *problem                   Problems
*  \param[in]        extra_info_type         Extra information on purchase options
*  \param[out]      *extra_info                Extra purchase option details
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_OK_MORE_OPTIONS_AVAILABLE
*                        GCA_UNSPECIFIED
*                        GCA_UNKNOWN_HANDLE
*
****************************************************************************************************/
GCA_STATUS APICaEventGetNextPurchaseOptionByType(const DVB_EVENT_REF *event_ref, TAG *option_tag, UBYTE *type, UBYTE *status, CA_DATA *price, ULONG *problem, UBYTE extra_info_type, void *extra_info);

/***************************************************************************************************
 *
 *  Function Name : APICaEventGetNextPurchaseOptionByTypeEx
*
****************************************************************************************************/
/*!
*  \brief           To get next purchase option details along with FED, this is extended version of
 *                  APICaEventGetNextPurchaseOptionByType
 *
*  \param[in]       *event_ref                 Unique reference to the event
*  \param[out]      *option_tag                Tag that should be used if purchase of this option required
*  \param[out]      *type                      This is the entitlement type of the option available for purchase
*  \param[out]      *status                    Entitlement status
*  \param[out]      *price                     Price information
*  \param[in]       extra_info_type            Extra information on purchase options
*  \param[out]      *extra_info                Extra purchase option details
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
 *      GCA_OK_MORE_OPTIONS_AVAILABLE
*                        GCA_UNSPECIFIED
*                        GCA_UNKNOWN_HANDLE
 *
****************************************************************************************************/
GCA_STATUS APICaEventGetNextPurchaseOptionByTypeEx(const DVB_EVENT_REF *event_ref,
                                                   TAG *option_tag,
                                                   UBYTE *type,
                                                   UBYTE *status,
                                                   CA_DATA *price,
                                                   UBYTE extra_info_type,
                                                   void *extra_info);


/***************************************************************************************************
*
*  Function Name : APICaEventPurchase
*
****************************************************************************************************/
/*!
*  \brief                Called by the application to perform a purchase-related action, present or future.This routine is called
*                         in order to perform a purchase as a result of a subscriber selection to purchase a current or future event
*
*  \param[in]         *event_ref                 Unique reference to the event
*  \param[in]         *option_tag                Tag that should be used if purchase of this option required
*  \param[out]       *account_tag             Tag that can be used for accessing this account's details, only valid if CA_OK returned.
*  \param[out]         *problem                       This parameter may also convey viewing restrictions/problems
*                                                                 as well as any purchase restriction/problems
*  \param[in]         *extra_info                Extra purchase option details.Set to NULL for standard purchase of event.
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_INVALID_PARAMETERS
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaEventPurchase(const DVB_EVENT_REF *event_ref, TAG option_tag, TAG *account_tag, ULONG *problem, void *extra_info);

/***************************************************************************************************
*
*  Function Name : APICaEventPurchaseEx
*
****************************************************************************************************/
/*!
*  \brief                Called by the application to perform a HeadEnd purchase-related action for timebeing
*                        and it is expected to be used for IPPV purchase also.
*                        This routine is called in order to perform a purchase as a result of a subscriber selection to purchase event
*
*  \param[in]         *event_ref                 Unique reference to the event
*  \param[in]         *option_tag                Tag that should be used if purchase of this option required
*                                                                 as well as any purchase restriction/problems
*  \param[in]         ca_purchase_data    offer id and purchase type details for both normal IPPV and HEP
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_INVALID_PARAMETERS
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/

GCA_STATUS APICaEventPurchaseEx(const DVB_EVENT_REF *event_ref, TAG option_tag, CA_PURCHASE_INFO *ca_purchase_data);

/*******************************************************************************
 *
 *  Function Name : APICaActionRequestPurchaseData
 *  Description   : This API set the Asset price to Verifier to update
                    cumulative Spending Limit
 *
 *  Parameters    : [IN] param: purchase_req structure which contains price and
                    offer ID details

 *  Changes       : None
 *  Returns       : GCA_INVALID_PARAMETERS: If invalid params passed
                    GCA_MEMORY_UNAVAILABLE: If memory allocation failed
                    GCA_OK: If this API succeeded to post to camtask
 *
 ******************************************************************************/
GCA_STATUS APICaActionRequestPurchaseData(CA_PURCHASE_DATA_REQ *purchase_req);

/***************************************************************************************************
*
*  Function Name : APICaGetPurchaseHistory
*
****************************************************************************************************/
/*!
*  \brief                This API initiates the purchase history request
*
*  \param[in]         history_request     filter info for the history request
*  \param[in]         history_handle      handle for the history request
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_INVALID_PARAMETERS
*
****************************************************************************************************/

GCA_STATUS APICaGetPurchaseHistory(PURCHASE_HISTORY_REQUEST *history_request, ULONG *history_handle);


/***************************************************************************************************
*
*  Function Name : APICaGetPurchaseHistoryData
*
****************************************************************************************************/
/*!
*  \brief                This API is used to get the purchase history data queried
*
*  \param[in]         history_handle                      handle for the history request
*  \param[in]         buffer                              buffer to fill the history data
*  \param[in]         purchase_history_buffer_size        size of the buffer
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_INVALID_PARAMETERS
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/

GCA_STATUS APICaGetPurchaseHistoryData(ULONG history_handle, UBYTE *buffer, ULONG *purchase_history_buffer_size);


/***************************************************************************************************
*
*  Function Name : APICaEventCancelPurchase
*
****************************************************************************************************/
/*!
*  \brief               Used to cancel an IPPV purchase
*
*  \param[in]        account_tag            Tag that can be used for accessing this account's details, only valid if CA_OK returned.
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_CARD_ERROR
*                        GCA_ACTION_FAILED
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaEventCancelPurchase(TAG account_tag);

/***************************************************************************************************
*
*  Function Name : APICaEventReadAccountSlotByTag
*
****************************************************************************************************/
/*!
*  \brief                Called by application to read an authorization account slot by reference Tag.
*
*  \param[in]        account_slot_type       Type of account slots
*  \param[in]        account_tag               Tag for this account slot.
*  \param[out]      *account_slot_data     The buffer where the particular account slot's data will be copied to. The format
*                                                          of the data contained in the account slot data depends on the account slot type.
*  \param[out]   *extra_info                Set to NULL unless extra account slot data required - then this should be a
*                                                           pointer to a structure of type CA_EXTRA_ACCOUNT_SLOT_DATA
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaEventReadAccountSlotByTag(UBYTE account_slot_type, TAG account_tag, void *account_slot_data, void *extra_info);

/***************************************************************************************************
*
*  Function Name : APICaReadCardSlot
*
****************************************************************************************************/
/*!
*  \brief                This function is used to read slot information from the card
*
*  \param[in]        account_slot_type       Type of account slot
*  \param[in]        account_tag               User account identifier
*  \param[out]      *account_slot_data     Data of user account slot
*  \param[in]        extra_info_type          Extra information on purchase options
*  \param[out]      *extra_info                Tag for extra informationform slot
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_UNSPECIFIED
****************************************************************************************************/
GCA_STATUS APICaReadCardSlot(UBYTE account_slot_type, TAG account_tag, void *account_slot_data, UBYTE extra_info_type, void *extra_info);

/***************************************************************************************************
*
*  Function Name : APICaUserGetNumberSupported
*
****************************************************************************************************/
/*!
*  \brief             Allows application to determine the number of users supported by the CA Module.
*
*  \param[out]     *number_users        The number of users supported by this CA Module including the "super user".
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaUserGetNumberSupported(UBYTE *number_users);

/***************************************************************************************************
*
*  Function Name : APICaUserLogOn
*
****************************************************************************************************/
/*!
*  \brief               Allows the application to log a user on
*
*  \param[in]         user_id                   The ID for the user that is to be logged on.
*  \param[in]         *password              The password for this user.
*  \param[in]         password_length     The length of the password in bytes
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_INVALID_USER
*                        GCA_INVALID_PASSWORD
*                        GCA_INVALID_USER
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaUserLogOn(UBYTE user_id, UBYTE *password, UBYTE password_length);

/***************************************************************************************************
*
*  Function Name : APICaUserLogOff
*
****************************************************************************************************/
/*!
*  \brief              Allows the application to log a user off
*
*  \param[]         none
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaUserLogOff(void);

/***************************************************************************************************
*
*  Function Name : APICaUserSetPassword
*
****************************************************************************************************/
/*!
*  \brief                Allows application to set or change the user password
*
*  \param[in]         user_id                   The ID for the user that is to be logged on.
*  \param[in]         *password              The password for this user.
*  \param[in]         password_length     The length of the password in bytes
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_INVALID_USER
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaUserSetPassword(UBYTE user_id, UBYTE *password, UBYTE password_length);

/***************************************************************************************************
*
*  Function Name : APICaUserSetPasswordWithMasterPin
*
****************************************************************************************************/
/*!
*  \brief             Method to change the pin using master pin to be used only when old pin is not known and
*                     local smart card pin has to be updated with pin set in cloud
*                     USE CASE: When cloud and card pin are different, and user enters cloud pin,
*                     DCTAP validates cloud pin and on success calls for updation of card pin with it using this API.
*                     So the same pin can be used in case of box not connected to network.
*  \param[in]         user_id                   The ID for the user that is to be logged on.
*  \param[in]         *password              The password for this user.
*  \param[in]         password_length     The length of the password in bytes
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_INVALID_USER
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaUserSetPasswordWithMasterPin(UBYTE user_id, UBYTE *password, UBYTE password_length,
                                                            UBYTE *magic_pin, UBYTE magic_pin_len);


/***************************************************************************************************
*
*  Function Name : APICaUserVerifyPassword
*
****************************************************************************************************/
/*!
*  \brief               Allows application to verify the password of a user
*
*  \param[in]         user_id                   The ID for the user that is to be logged on.
*  \param[in]         *password              The password for this user.
*  \param[in]         password_length      The length of the password in bytes
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_INVALID_USER
*                        GCA_INVALID_PASSWORD
*                        GCA_INVALID_USER
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaUserVerifyPassword(UBYTE user_id, UBYTE *password, UBYTE password_length);

/***************************************************************************************************
*
*  Function Name : APICaUserEnableRestrictions
*
****************************************************************************************************/
/*!
*  \brief              Allows the application to enable the restrictions for the "super user"
*
*  \param[]         none
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_INVALID_USER
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaUserEnableRestrictions(void);

/***************************************************************************************************
*
*  Function Name : APICaUserDisableRestrictions
*
****************************************************************************************************/
/*!
*  \brief               This call is only applicable to the "super user". A successful call to APICaUserVerifyPassword() must
*                         have been made prior to this call!
*
*  \param[]         none
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_INVALID_USER
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaUserDisableRestrictions(void);

/***************************************************************************************************
*
*  Function Name : APICaUserDisableRestrictionWithMasterPin
*
****************************************************************************************************/
/*!
*  \brief               Disables the Parental Lock with out taking the PIN from User
*
*  \param[]         none
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_INVALID_PARAMETERS
*                        GCA_INVALID_PASSWORD
*                        GCA_INVALID_USER
*                        GCA_UNKNOWN_HANDLE
*                        GCA_WRONG_CARD_NEED_NEW
*                        GCA_WRONG_CARD_NEED_OLD
*                        GCA_CARD_NOT_CHAINABLE
*                        GCA_INSUFFICIENT_MEMORY_AVAILABLE
*                        GCA_INVALID_MAIL_MESSAGE_NUMBER
*                        GCA_UNDELETABLE_EMAIL
*                        GCA_UNSPECIFIED
*
****************************************************************************************************/
GCA_STATUS APICaUserDisableRestrictionWithMasterPin(void);

/***************************************************************************************************
*
*  Function Name : APICaUserRequestRestrictionsStatus
*
****************************************************************************************************/
/*!
*  \brief              This API allows the application to request the restriction status of the "super user"
*
*  \param[out]     *restriction_status          Pointer to restriction status for user requests
*                                                             = 1 Restriction enabled else Restriction disabled
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_INVALID_USER
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaUserRequestRestrictionsStatus(UBYTE *restriction_status);

/***************************************************************************************************
*
*  Function Name : APICaUserSetParentalRating
*
****************************************************************************************************/
/*!
*  \brief                This API allows the application to set the parental rating parameter of a user.This API allows the
*                          application to set the parental rating parameter of a user
*
*  \param[in]         user_id                 User identifier
*  \param[in]         param_value         Value of parental rating
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_INVALID_USER
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaUserSetParentalRating(UBYTE user_id, UBYTE param_value);

/***************************************************************************************************
*
*  Function Name : APICaUserGetParentalRating
*
****************************************************************************************************/
/*!
*  \brief               This API allows the application to get the parental rating parameter of a user
*
*  \param[in]         user_id                 The ID of the user that is to have its parental rating retrieved
*  \param[out]         param_value         The parental rating that should be stored (between 0 and 15 inc.)
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_INVALID_USER
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaUserGetParentalRating(UBYTE user_id, UBYTE *param_value);

/***************************************************************************************************
*
*  Function Name : APICaUserGetPriceDisplayFormat
*
****************************************************************************************************/
/*!
*  \brief               This API allows the application to determine the format prices should be displayed with.
*
*  \param[out]     *price_display          The price display format will be returned using CA_PRICE_DISPLAY structure
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaUserGetPriceDisplayFormat(CA_PRICE_DISPLAY *price_display);

/***************************************************************************************************
*
*  Function Name : APICaMessageGetText
*
****************************************************************************************************/
/*!
*  \brief                Called by the application to copy the message text into its own area.
*
*  \param[in]          msg_handle            Value received in EV_CA_MSG_DISPLAY event .The message will be
*                                                           returned using the CA_DATA structure
*  \param[in,out]    *msg_data              Pointer to details about the message
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_UNKNOWN_HANDLE
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaMessageGetText(ULONG msg_handle, CA_DATA *msg_data);

/***************************************************************************************************
*
*  Function Name : APICaMessageCancel
*
****************************************************************************************************/
/*!
*  \brief              Called by the application to notify the CA Module that it is removing the referenced message from the screen
*
*  \param[in]        msg_handle           Value received in EV_CA_MSG_DISPLAY event
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_UNKNOWN_HANDLE
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaMessageCancel(ULONG msg_handle);

/***************************************************************************************************
*
*  Function Name : APICaCardDataRead
*
****************************************************************************************************/
/*!
*  \brief               A card may support several read commands that originate from the application level. The CA Module
*                         will reject any commands that are not allowed
*
*  \param[in]         card_type             Possible type values for the card
*  \param[in]         data_type             Type of data to transfer. (Card specific)
*  \param[in]         data_index            Index into this data area
*  \param[in]         *buffer                 Ptr to buffer where the data should be copied to
*  \param[in]         buffer_size            Ptr to buffer where the data should be copied to
*  \param[in]         timeout                Timeout value for this read in milliseconds
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_CARD_ERROR
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaCardDataRead(UBYTE card_type, UBYTE data_type, USHORT data_index, UBYTE *buffer, USHORT buffer_size, USHORT timeout);

/***************************************************************************************************
*
*  Function Name : APICaCardDataWrite
*
****************************************************************************************************/
/*!
*  \brief              Requests data write to card.A card may support several write commands that originate from the
*                        application level. The CA Module will reject any commands that are not allowed by the card .
*
*  \param[in]         card_type             Possible type values for the card
*  \param[in]         data_type             Type of data to transfer. (Card specific)
*  \param[in]         data_index            Index into this data area
*  \param[in]           *data_ptr              Ptr to where data should be written from
*  \param[in]            data_size              Size of data that should be written
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_CARD_ERROR
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaCardDataWrite(UBYTE card_type, UBYTE data_type, USHORT data_index, UBYTE *data_ptr, USHORT data_size);

/***************************************************************************************************
*
*  Function Name : APICaIsCurrentServiceScrambledEx
*
****************************************************************************************************/
/*!
*  \brief                This API call is to tell the application if the current
*                          service is scrambled.
*
*  \param[in,out]   *scrambledStreams        Stream to be checked for scrambling
*					 connection       		 xconnection
*  \return             GCA_STATUS
*                         GCA_OK
*                         GCA_INVALID_PARAMETERS
*                         GCA_NOT_AVAILABLE
*
****************************************************************************************************/
/*CQ1275635-Context based xconnection -Core and CASM changes for PIP-WP2*/
GCA_STATUS APICaIsCurrentServiceScrambledEx(ULONG *scrambledStreams, TAG connection);


/***************************************************************************************************
*
*  Function Name : APICaIsCurrentServiceScrambled
*
****************************************************************************************************/
/*!
*  \brief                This API call is to tell the application if the current
*                          service is scrambled.
*
*  \param[in,out]   *scrambledStreams        Stream to be checked for scrambling
*
*  \return             GCA_STATUS
*                         GCA_OK
*                         GCA_INVALID_PARAMETERS
*                         GCA_NOT_AVAILABLE
*
****************************************************************************************************/
GCA_STATUS APICaIsCurrentServiceScrambled(ULONG *scrambledStreams);

/***************************************************************************************************
*
*  Function Name : APICaGetPriceString
*
****************************************************************************************************/
/*!
*  \brief                 Converts a token price to a price string using the currently
*                           acquired currency table
*
*  \param[in]          token_price              Price in tokens
*  \param[in,out]    *price_string            Pointer to a CA_DATA structure for storing the  price string
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_INVALID_PARAMETERS
*
****************************************************************************************************/
GCA_STATUS APICaGetPriceString(ULONG token_price, CA_DATA *price_string);

/***************************************************************************************************
*
*  Function Name : APICaGetCaApiVersion
*
****************************************************************************************************/
/*!
*  \brief               Sets the data pointed to by ca_version to be set to the
*                         verifier version.  MSB = Version, LSB = revision
*
*  \param[in,out]  *ca_version         Pointer to Version of Conditional Access(CA)
*
*  \todo               Data pointed to by ca_version
*  \return            GCA_STATUS
*                        GCA_OK if successful
*                        GCA_INVALID_PARAMETERS if NULL pointer passed in.
*
****************************************************************************************************/
GCA_STATUS APICaGetCaApiVersion(USHORT *ca_version);

/***************************************************************************************************
*
*  Function Name : APICaGetCaSTBID
*
****************************************************************************************************/
/*!
*  \brief               This function allows the application to get the new descriptor CA_STB_ID (Tag = 0x53) descriptor value.
*
*  \param[out]     *ca_stb_identity       Pointer to CA_STB_IDENTITY
*
*  \return            GCA_STATUS
*                        GCA_OK if successful
*                        GCA_INVALID_PARAMETERS if NULL pointer passed in.
*
****************************************************************************************************/
GCA_STATUS APICaGetCaSTBID(CA_STB_IDENTITY *ca_stb_identity);

/***************************************************************************************************
*
*  Function Name : APICaGetCaSTBIDEx
*
****************************************************************************************************/
/*!
*  \brief       This function allows the application to get the STB ID and CHIP ID used for
*               Diganostic Display
*
*  \param[out]  *ca_stb_identity_ex       Pointer to CA_STB_IDENTITY
*
*  \return      GCA_STATUS
*               GCA_OK if successful
*               GCA_INVALID_PARAMETERS if NULL pointer passed in.
*
****************************************************************************************************/
GCA_STATUS APICaGetCaSTBIDEx(CA_STB_IDENTITY_EX *ca_stb_identity_ex);

/***************************************************************************************************
*
*  Function Name : APICAGetSTBIdentity
*
****************************************************************************************************/
/*!
*  \brief       This function allows the application to get the STB ID and CHIP ID used for
*               STB authentication with UHE
*
*  \param[out]  *ca_stb_identity_info       Pointer to CA_STB_IDENTITY_INFO
*
*  \return      GCA_STATUS
*               GCA_OK if successful
*               GCA_INVALID_PARAMETERS if NULL pointer passed in.
*
****************************************************************************************************/
GCA_STATUS APICAGetSTBIdentity(CA_STB_IDENTITY_INFO *ca_stb_identity_info);



/***************************************************************************************************
*
*  Function Name : APICaGetInformation
*
****************************************************************************************************/
/*!
*  \brief                This function will pass the required
*                          CA information to Application
*
*  \param[out]      *ca_info           pointer to the buffer to be filled in
*                                                 based on the CA INFO type passed by application
*
*  \return              GCA_STATUS
*                          GCA_OK - if successful
*                          GCA_ACTION_FAILED - if information is not available
*                          GCA_INVALID_PARAMETERS - if NULL pointer is passsed
*
****************************************************************************************************/
GCA_STATUS APICaGetInformation(CA_INFO *ca_info);

 /***************************************************************************************************
 *
 *  Function Name : APICaRegisterOvertFingerprintCLUT
 *
 ****************************************************************************************************/
 /*!
 *  \brief              This API is used by EPG to register the customer specific color lookup table
 *                        with the CASM.
 *
 *  \param[in]       *overt_fp_clut                  Registers the customer specific color lookup table with CASM
 *                                                                for the display of Overt FP.
 *  \param[in]       fp_clut_color_depth          Number  of entries in the CLUT. It can be FP_CLUT_FOUR_COLORS
 *                                                               or FP_CLUT_SIXTEEN_COLORS.
 *
 *  \return            GCA_STATUS
 *                        GCA_OK - if successful
 *                         GCA_INVALID_PARAMETERS - if NULL pointer is passsed
 ****************************************************************************************************/
GCA_STATUS APICaRegisterOvertFingerprintCLUT(const OSDYUVCOLOUR *overt_fp_clut, UBYTE fp_clut_color_depth);

/* Added For BISS Support */
/***************************************************************************************************
*
*  Function Name : APICaSetBISSSessionWord
*
****************************************************************************************************/
/*!
*  \brief                 This function set the BISS session Word to the Verifier.
*
*  \param[in]        session_word            Pointer to a 48 bit BISS session word
*  \param[in]        event_ref                  event to which the BISS(Basic Interoperable Scrambling System) Session
*                                                         word corresponds to. Currently the event id is treated as DON'T CARE
*  \param[in]        connection                Xconnection
*
*  \return            GCA_STATUS
*                        GCA_NOT_SUPPORTED, NOT_OK, OK
*
****************************************************************************************************/
GCA_STATUS APICaSetBISSSessionWord(UBYTE session_word[6],DVB_EVENT_REF event_ref,TAG connection);

/***************************************************************************************************
*
*  Function Name : APICaCheckSwSignature
*
****************************************************************************************************/
/*!
*  \brief                   This will pass the FS-signed certificate to verifier
*
*  \param[in]           reason                Identifies the type of data for signature check
*  \param[in]           *data                  Pointer to data to check
*  \param[in]           data_length         Length of data for signature check
*  \param[in]         *security_field     Pointer to security data,which contains the signature
*
*  \return            GCA_STATUS
*                        GCA_OK if successful
*                        GCA_SIGNATURE_FAIL if Signature fail.
*                        GCA_INVALID_PARAMETERS if Invalid Parameters supplied.
*                        GCA_NOT_SUPPORTED if signature is not supported
*
****************************************************************************************************/
GCA_STATUS APICaCheckSwSignature(CA_SW_CHECK_REASON reason, UBYTE *data, ULONG data_length, UBYTE *security_field);
/* To support purchase w/o RF */
/***************************************************************************************************
*
*  Function Name : APICaSetDefaultCurrencyTable
*
****************************************************************************************************/
/*!
*  \brief                  Set default hard coded currency table to use when booted w/o RF.
*
*  \param[in]          *default_cpt           Byte array of default currency table section
*  \param[in]          size                       Size of memory
*
*  \return                none
*
****************************************************************************************************/
void APICaSetDefaultCurrencyTable(UBYTE *default_cpt, ULONG size);

/***************************************************************************************************
*
*  Function Name : APICaFormPriceString
*
****************************************************************************************************/
/*!
*  \brief               Form a price string with the price and currency that are provided by EPG.
*
*  \param[in]           price            price value
*  \param[in]           currency_format  pointer to a CA_PRICE_DISPLAY structure which
*                                           provides currency format
*  \param[in/out]       price_str        Pointer to a CA_DATA structure for storing the price string
*
*  \return              NOT_OK - if invalid parameter
*                       GCA_OK - if successful
*                       GCA_INVALID_PARAMETERS - if supplied buffer is too short
*
****************************************************************************************************/
GCA_STATUS APICaFormPriceString(ULONG price, CA_PRICE_DISPLAY *currency_format, CA_DATA *price_str);

/***************************************************************************************************
*
*  Function Name : APICaSetSafetyPreferences
*
****************************************************************************************************/
/*!
*  \brief               Called by the Application to set the maximum number of wrong pin entry
                        attempts and the locking duration of smart card once the limit is reached.
*
*  \param[in]           flag                          : other settings.
*  \param[in]           max_wrong_attempts_allowed    : maximum number of attempts given to user
*                                                       for wrong pin entry.
*  \param[in]           freeze_time                   : duration in seconds for which the smart card
*                                                       is to be locked when maximum attempts are
*                                                       reached.
*
*  \return              GCA_CARD_ERROR - if invalid parameter
*                       GCA_OK - if successful
*
****************************************************************************************************/
GCA_STATUS APICaSetSafetyPreferences (USHORT flag, UBYTE max_wrong_attempts_allowed, USHORT freeze_time);

/***************************************************************************************************
*
*  Function Name : APICaGetNumPinTriesLeft
*
****************************************************************************************************/
/*!
*  \brief               Called by the Application to get the number of wrong pin entry attempts
*                       before the card is locked for the specified duration of time.
 *
*
*  \param[in]           num_wrong_attempts_left  : number of attempts left before card is locked.
*
*  \return              GCA_CARD_ERROR - if invalid parameter
*                       GCA_OK - if successful
*
****************************************************************************************************/
GCA_STATUS APICaGetNumPinTriesLeft (UBYTE *num_wrong_attempts_left);

/***************************************************************************************************
*
*  Function Name : APICaDoCaCallBack
*
****************************************************************************************************/
/*!
*  \brief               Called by the Application to enable the verifier to trigger a
*   					callback.
*
*  \param[in]           callback_type		Indicates what type of callback to perform
*						data_length			Length of the data to be sent in callback
*						*data				Pointer to the data to be passed to the SMS during the session
*
*  \return              GCA_STATUS
*						GCA_OK        					On success
*						GCA_CALLBACK_NOT_ENABLED        If callback is not enabled
*						GCA_CALLBACK_MODULE_BUSY       	If callback module is busy
*						GCA_ACTION_FAILED        		If action is failed
*
****************************************************************************************************/
GCA_STATUS APICaDoCaCallBack (UBYTE callback_type, LONG data_length, void *data);

/***************************************************************************************************
*
*  Function Name : APICaAuthenticate
*
****************************************************************************************************/
/*!
*  \brief               Called by the Application to get the user_name and response which shall be used by
*                       the browser to build a correct HTTP header for the request sent to the server
*
*  \param[in]           nonce       The authentication challenge
*  \param[in/out]       user_name   The user credentials string
*                       response    The authentication response generated by the smart card
*
*  \return              GCA_AUTH_OK
*                       GCA_CARD_NOT_INSERTED
*                       GCA_CARD_NOT_ANSWERED
*                       GCA_CARD_NOT_VALID
*                       GCA_CARD_NOT_READY_YET
*                       GCA_GENERAL_FAILURE
*                       GCA_INVALID_PARAMETERS
****************************************************************************************************/
GCA_STATUS APICaAuthenticate(UBYTE *nonce, UBYTE *user_name, UBYTE *response);


/*CQ:867886: Introduced this API to cancel the content enquiry*/
/***************************************************************************************************
*
*  Function Name : APICaCancelContentEnquiry
*
****************************************************************************************************/
/*!
*  \brief            Called by the Application to cancel the ongoing content enquiry for particular event.
*
*  \param[in]        event_ref       The event reference for which the content enquiry needs to be cancelled.
*
*  \return           OK: For Successful cancellation
*                    NOT_OK: For Unsuccessful cancellation
*                    GCA_INVALID_PARAMETERS: If the event ref is a NULL pointer
****************************************************************************************************/

GCA_STATUS APICaCancelContentEnquiry(const DVB_EVENT_REF* event_ref);

/********************************************************************************
 *
 *  Function Name : APICaControlClearModePermission
 *  Description   : Called by Application to control the ca clear mode viewing
 *                  permission. Allow viewing ignores the ca permission, thus
 *                  allowing user to view FTA contennt, while Use ca permission
 *                  considers it.
 *                  This api is used only when ca does not allow FTA viewing.
 *
 *  Parameters    : state
 *
 *  Returns       : None
 *
 *******************************************************************************/
void APICaControlClearModePermission (CA_CONTROL_CLEAR_MODE_VIEWING state);

/********************************************************************************
 *
 *  Function Name : APICaControlClearModePermissionEx
 *  Description   : Called by Application to set the list of FTA services to allow viewing irrespective of the CA clear mode bit.
 *
 *  Parameters    : state
 *                  event_ref - list of FTA services.
 *                  no_of_services - list count
 *  Returns       : GCA_STATUS : GCA_OK on success,
 *                              others on failure
 *
 *******************************************************************************/
GCA_STATUS APICaControlClearModePermissionEx (CA_CONTROL_CLEAR_MODE_VIEWING state, DVB_EVENT_REF* event_ref, UBYTE no_of_services);

/* CQ978520 */
/***************************************************************************************************
*
*  Function Name : APICaGetCaServiceSubscriptionStatus
*
****************************************************************************************************/
/*!
*  \brief            This function is used to get the subscription status for a given ca service id.
*
*  \param[in]        ca_service_id       service id for which the subscrition needs to be
*  \param[in\out]    subscription_status   out parameter indicating the subscription
*                    status of the service.
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_UNSPECIFIED
****************************************************************************************************/
GCA_STATUS APICaGetCaServiceSubscriptionStatus(ULONG ca_service_id,SUBSCRIPTION_STATUS* subscription_status);

/*ULive00890931*/
/***************************************************************************************************
*
*  Function Name : APICalculateHash
*
****************************************************************************************************/
/*!
*  \brief            This function is used by the Application to calculate Hash
*
*  \param[in]        : *data                    - Data itself
*                    : data_len                 - Length of the data
*                    : *result                  - SHA hash result buffer
*                    : algorithm_type           - Type of the hashing algorithm
*
*  \param[out]       : *result                  - hash result buffer
*  \return           GCA_OK: For Successful
*                    GCA_UNSPECIFIED: For Unsuccessful
*                    GCA_INVALID_PARAMETERS: If the input data is a NULL pointer
****************************************************************************************************/
GCA_STATUS APICalculateHash( UBYTE *data, ULONG data_len, UBYTE *result, HASH_ALGORITHM_TYPE algorithm_type );

/***************************************************************************************************
*
*  Function Name : APICaGetVerifierEventPayload
*
****************************************************************************************************/
/*!
*  \brief               Called by the Application to get the payload of the CA event which is of
*                       variable length.
*  \param[in]           event_id       verifier event_id.
*  \param[in]           payload_handle Handle for the payload that was received by application when
*                                      event was posted.
*  \param[in]           buffer_size    Size of data buffer allocated by application.
*  \param[out]          data_length    Length of the actual data returned(in bytes).
*  \param[out]          data_buffer    Pointer to the application buffer.
*
*  \return              GCA_OK
*                       NOT_OK
****************************************************************************************************/

GCA_STATUS APICaGetVerifierEventPayload (ULONG event_id, ULONG payload_handle,
                                         ULONG buffer_size, ULONG *data_length, UBYTE *data_buffer);

/***************************************************************************************************
*
*  Function Name : APICaDrmGetDiagnosticParam
*
****************************************************************************************************/
/*!
*  \brief               Called by the Application to get the CADRM diagnostics data
*  \param[in]            diagnostic_type             Type of the diagnostics.
*  \param[out]          diagnostic_parameter    Actual CADRM diagnsotics data corresponding to dianostics type.
*
*  \return              GCA_OK
*                          NOT_OK
****************************************************************************************************/
GCA_STATUS APICaDrmGetDiagnosticParam(CADRM_DIAGNOSTIC_TYPE diagnostic_type,
                                                                                 CADRM_DIAGNOSTIC_PARAMETER* diagnostic_parameter);

/***************************************************************************************************
*
*  Function Name : APICaGenerateQRCodeBM
*
****************************************************************************************************/
/*!
*  \brief               Called by the Application to generate QR Code.
*  \param[in]           *req_info      QR Code generate request informations.
*  \param[in]           *bm_image_buff Buffer for the bit map image.
*  \param[in]           data_size      Size of bitmap buffer allocated by application.
*  \param[in]           palette_size   Size of the palette
*  \param[in]           event_ref      dvb event reference
*
*  \return              GCA_OK         on success
*                       NOT_OK         on failure
****************************************************************************************************/
GCA_STATUS APICaGenerateQRCodeBM
                            (QR_CODE_REQ_INFO *req_info,
                             UBYTE *bm_image_buff,
                             ULONG data_size,
                             UBYTE palette_size);

/***************************************************************************************************
*
*  Function Name : APICASetContentViewStatus
*
****************************************************************************************************/
/*!
*  \brief               Called by the Application to set the content  viewed  status
*  \param[in]           offer_id :
                        pHep_metadata_info:    pointer to metadata
*
*  \return              GCA_OK,GCA_NOT_SUPPORTED
****************************************************************************************************/

GCA_STATUS APICASetContentViewStatus(ULONG offer_id, UBYTE no_of_params,
                                HEP_METADATA_TAG_VALUE *pHep_metadata_info);
/***************************************************************************************************
*
*  Function Name : APIDRMGetDRMAStatus
*  Description        Called by the Application to get the DRMA status
*  param[in]          none
*  param[out]        drma_status - drma status.
*
*  Return              GCA_OK
*                         GCA_ACTION_FAILED,  GCA_NOT_SUPPORTED
****************************************************************************************************/
GCA_STATUS APIDRMGetDRMAStatus(VGDRM_DRMA_STATUS *drma_status);

/***************************************************************************************************
*
*  Function Name : APIDRMGetActiveServices
*  Description        Called by the Application to get the Active Services
*  param[in]          none
*  param[out]        active_services - active services.
*
*  Return              GCA_OK
*                         GCA_ACTION_FAILED,  GCA_NOT_SUPPORTED
****************************************************************************************************/
GCA_STATUS APIDRMGetActiveServices(VGDRM_ACTIVE_SERVICE *active_services);


/***************************************************************************************************
*
*  Function Name : APIDRMSetListenerProperties
*  Description        Called by the Application to set listener properties
*  param[in]          local_host - NULL terminated ASCII string in IPV4 format(x.x.x.x) representing local STB IP address.
*  param[in]          port_num  - port number to open the listener on.
*
*  Return              GCA_OK
*                         GCA_ACTION_FAILED,  GCA_NOT_SUPPORTED
****************************************************************************************************/
GCA_STATUS APIDRMSetListenerProperties(UBYTE *local_host, USHORT port_num);

/***************************************************************************************************
*
*  Function Name    : APIDRMTriggerSACConnection
*  Description      : Called by the Application to get trigger the SAC connection.
*  param            : None
*
*  Return           :   GCA_OK
*                      GCA_ACTION_FAILED,  GCA_NOT_SUPPORTED
****************************************************************************************************/
GCA_STATUS APIDRMTriggerSACConnection(void);

/***************************************************************************************************
*
*  Function Name : APIDRMGetDomainId
*  Description        Called by the Application to get domain id.
*  param[in & out]  domain_id_len  - length of domain id.
*  param[out]        domain_id  - NULL terminated ASCII string of length VGDRM_DOMAIN_ID_LENGTH bytes.
*
*  Return              GCA_OK
*                         GCA_ACTION_FAILED,  GCA_NOT_SUPPORTED
****************************************************************************************************/
GCA_STATUS APIDRMGetDomainId(UBYTE *domain_id, USHORT *domain_id_len);

/********************************************************************************
*
*  Function Name : APIDRMGetDRMDeviceId
*  Description   : This method returns the device id configured by the DRM Server.
*  param[in & out] device_id_len - length of device id.
*  param[out]      device_id     - NULL terminated ASCII string of length
*                                  VGDRM_DEVICE_ID_LENGTH bytes.
*
*  Return        : GCA_STATUS, GCA_OK - if fetching is successful.
*                              GCA_ACTION_FAILED - If error while fetching.
*                              GCA_NOT_SUPPORTED - If API not supported.
*********************************************************************************/
GCA_STATUS APIDRMGetDRMDeviceId(UBYTE *device_id, USHORT *device_id_len);


/***************************************************************************************************
*
*  Function Name : APIDRMPerformOperation
*  Description        Called by the Application to perform DSAM activation/deactivation.
*  param[in]  dsam_operation  - dsam operation type.
*
*  Return              GCA_OK
*                         GCA_ACTION_FAILED,  GCA_NOT_SUPPORTED
****************************************************************************************************/
GCA_STATUS APIDRMPerformOperation(CA_DSAM_OPERATION_TYPE dsam_operation);

/***************************************************************************************************
*
*  Function Name : APICasmCheckAuthorization
*
****************************************************************************************************/
/*!
*  \brief               Requests for the authorization status of an array of offer IDS.
*  \param[in]           authorize_data  - authorization request data.
*  \param[in]           call_back  - callback for the authorization response.
*  \param[out]          request_tag  - tag for this request.
*
*  \return              GCA_OK                      on success
*                       GCA_ACTION_FAILED           on failure
*                       GCA_NOT_SUPPORTED           on feature not supported
*                       GCA_INVALID_PARAMETERS      on invalid parameter
****************************************************************************************************/
GCA_STATUS APICasmCheckAuthorization(const CASM_AUTHORIZATION_CHECK_REQUEST *authorize_data,
                                     CASM_API_AUTHORIZATION_RESPONSE_LISTENER call_back,
                                     CASM_REQUEST_TAG *request_tag);

/***************************************************************************************************
*
*  Function Name : APICasmGetAuthorizationStatus
*
****************************************************************************************************/
/*!
*  \brief             Requests for the authorization status of an array of offer IDS.
*  \param[in]         request_tag  - tag for this request.
*  \param[in]         type  - offer list request type.
*  \param[in]         req_list  - list of offer ID's.
*  \param[out]        authorize_status  - authorization status.
*
*  \return              GCA_OK                      on success
*                       GCA_ACTION_FAILED           on failure
*                       GCA_NOT_SUPPORTED           on feature not supported
*                       GCA_INVALID_PARAMETERS      on invalid parameter
****************************************************************************************************/
GCA_STATUS APICasmGetAuthorizationStatus(const CASM_REQUEST_TAG request_tag,
                                         const CASM_OFFERID_LIST_REQUEST_TYPE type,
                                         const OFFER_ID_LIST *req_list,
                                         CASM_GET_AUTHORIZATION_STATUS *authorize_status);

/***************************************************************************************************
*
*  Function Name : APICasmDestoryAuthorizationStatus
*
****************************************************************************************************/
/*!
*  \brief             Requests for destroying the authorization request.
*  \param[in]         request_tag  - tag for this request.
*
*  \return            GCA_OK                      on success
*                     GCA_INVALID_PARAMETERS      on invalid parameter
****************************************************************************************************/
GCA_STATUS APICasmDestoryAuthorizationStatus(const CASM_REQUEST_TAG request_tag);

/***************************************************************************************************
*
*  Function Name : APICasmDoPurchase
*
****************************************************************************************************/
/*!
*  \brief             Requests for Requests for purchase.
*  \param[in]         pur_req_info  - purchase request data.
*  \param[in]         call_back  - callback for the purchase response.
*  \param[out]        request_tag  - tag for this request.
*
*  \return            GCA_OK                      on success
*                     GCA_ACTION_FAILED           on failure
*                     GCA_INVALID_PARAMETERS      on invalid parameter
****************************************************************************************************/
GCA_STATUS APICasmDoPurchase(const CASM_PURCHASE_REQ_BUY *pur_req_info,
                             CASM_API_MAKE_PURCHASE_RESPONSE_LISTENER call_back,
                             CASM_REQUEST_TAG *request_tag);



/***************************************************************************************************
*
*  Function Name : CaResetECMSet
*
****************************************************************************************************/
/*!
*  \brief           Called by the application to perform reset ECM set while channel change.
*
*  \param[in]
*
*  \return            GCA_STATUS
*                        NOT_OK, OK
*
****************************************************************************************************/
GCA_STATUS CaResetECMSet(void);

/*******************************************************************************
 *
 *  Function Name : APICaSetHEPHostHeader
 *  Description   :This API Set the host header for the HEP transaction
 *
 *  Parameters    : [in] host_hdr: Host header string to set. It's value can be NULL.
 *  Changes       :
 *  Returns       : INVALID_PARAMETER on invalid parameter
 *                      GCA_OK on success
 *
 ******************************************************************************/
GCA_STATUS APICaSetHEPHostHeader(UBYTE *host_hdr);

/*******************************************************************************
 *
 *  Function Name : APICasmRequestPullEmm
 *  Description   :This API triggers to retry for EMM
 *
 *  Parameters    : [in] offer_id: offer id of the asset.
 *  \return            GCA_OK                      on success
 *                     GCA_INVALID_PARAMETERS      on invalid parameter
 *
 ******************************************************************************/
GCA_STATUS APICasmRequestPullEmm ( ULONG offer_id , CASM_API_PULLEMM_RESPONSE_LISTENER callback);

/*******************************************************************************
 *
 *  Function Name : ApiCaSetTempClearmodeViewingPermission
 *  Description   :This API Set the clearmode viewing permission
 *
 *  Parameters    : [in] clear_mode_view_permission: variable to set
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void ApiCaSetTempClearmodeViewingPermission(TEMP_CLEAR_MODE_VIEWING_PERMISSION clear_mode_view_permission);

/*********************************************************************
 * Function: APICasmPerformCrypto
 *
 * Description: API to perform encryption and decryption on
 *                  given data
 *
 * Parameters:
 * VERIFIER_OPERATION_TYPE - CA Operation required
 * VERIFIER_OPERATION_CRYPTO_KEY_DATA - encryption key information
 * input_data                        -  Input to be encrypted/decrypted
 * input_data_size                  - Size of input data
 * output_data                      - Output data
 * output_data_size               - Size of output (bytes)
 *
 * Returns:
 *   GCA_OK                  - on successful completion
 *   GCA_INVALID_PARAMETERS   - if one of the parameters was incorrect.
*********************************************************************/
GCA_STATUS APICasmPerformCrypto(const CASM_CRYPTO_CONTROL_INFO *ctrl_msg,
                                        CASM_CRYPTO_DATA_INFO *data_buffer);

/***************************************************************************************************
*
*  Function Name    : APICasmSetContentViewStatus
*  Description      : update the content viewed status to remote server (HEP)
*  param            : [IN] view_report- purchase request data
*                     [IN] call_back- callback for the update response
*                     [OUT] request_tag- tag for this request
*  Return           : GCA_OK
*                     GCA_INVALID_PARAMETERS
*                     GCA_ACTION_FAILED
****************************************************************************************************/
GCA_STATUS APICasmSetContentViewStatus(const CASM_PURCHASE_VIEWED_INFO *view_report,
                             CASM_API_VIEWED_REPORT_RESPONSE_LISTENER call_back,
                             CASM_REQUEST_TAG *request_tag);
/***************************************************************************************************
*
*  Function Name : APICaGetAccountSlotDataByTag
*
****************************************************************************************************/
/*!
*  \brief            Called by application to get the account slot data by reference Tag.
*
*  \param[in]        account_slot_type       Type of account slots
*  \param[in]        account_tag               Tag for this account slot.
*  \param[out]      *account_slot_data     The buffer where the particular account slot's data will be copied to. The format
*                                                          of the data contained in the account slot data depends on the account slot type.
*  \param[out]      *acc_slot_data_size     Account slot data size.
*
*  \return            GCA_STATUS
*                        GCA_OK
*                        GCA_ACTION_FAILED
*                        GCA_NOT_SUPPORTED
*
****************************************************************************************************/
GCA_STATUS APICaGetAccountSlotDataByTag(UBYTE account_slot_type,
                         TAG account_tag, UBYTE *account_slot_data, ULONG *acc_slot_data_size);

/***************************************************************************************************
*
*  Function Name : APICaGetExtDiagnosticData
*  Description
*  param[in]  -
*
*  Return              OK
*                      NOT_OK
****************************************************************************************************/
GCA_STATUS APICaGetExtDiagnosticData(UBYTE *input_data,
												ULONG input_data_size,
                                        		UBYTE *output_data,
                                        		ULONG *output_data_size);

/***************************************************************************************************
*
*  Function Name : APICaGetCaSubscriptionMonitoringStatus
*  Description   : Called by the application to get any subscription is valid in card
*  Param         : SUBSCRIPTION_STATUS -
*                         CA_VALID_SUBSCRIPTION, CA_INVALID_SUBSCRIPTION
*  return        : GCA_STATUS  -  GCA_OK on success
****************************************************************************************************/
GCA_STATUS APICaGetCaSubscriptionMonitoringStatus(SUBSCRIPTION_STATUS *subscription_status);

/***************************************************************************************************
*
*  Function Name : APIDRMGetActivationStatus
*  Description        Called by the Application to get the CASM DRMA Status
*  param[in]          none
*  param[out]        activation_status - CASM DRMA Status
*
*  Return              In case of success - OK,
*                         Failure case - NOT_OK,
*                         Feature not supported - GCA_NOT_SUPPORTED
****************************************************************************************************/
GCA_STATUS APIDRMGetActivationStatus(VGDRM_DRMA_STATUS *activation_status);

/***************************************************************************************************
*
*  Function Name : APIDRMGetReceptionData
*  Description        Called by the Application to get the activation time and activation type info from DSAM
*  param[in]          none
*  param[out]        type - activation type
*  param[out]        timedate - activation time
*
*  Return              In case of success - OK,
*                         Failure case - NOT_OK,
*                         Feature not supported - GCA_NOT_SUPPORTED
****************************************************************************************************/
GCA_STATUS APIDRMGetReceptionData(uint32_t *type, uint32_t *timedate);


/***************************************************************************************************
*
*  Function Name : APIGetServiceBitmapRecords
*  Description        Called by the Application to get the service bit map info
*  param[in]          none
*  param[out]        number_of_service_bitmap_blocks - maximum no of service subscrption slots
*  param[out]        service_bitmap_block_record_length - length of each block
*
*  Return              In case of success - OK,
*                         Failure case - NOT_OK,
*                         Feature not supported - GCA_NOT_SUPPORTED
****************************************************************************************************/
GCA_STATUS APIGetServiceBitmapRecords(USHORT *number_of_service_bitmap_blocks,
                                      USHORT *service_bitmap_block_record_length);


/***************************************************************************************************
*
*  Function Name  :    APIcaSetDeploymetMode
*  Description    :    Called by the Application to set current the deploment mode
*  param[in]      :    deployment mode value set with storage
*  Returns        :    GCA_OK
*                      GCA_ACTION_FAILED

****************************************************************************************************/
GCA_STATUS APICaSetDeploymentMode(CA_DEPLOYMENT_MODE deployment_mode);

/***************************************************************************************************
*
*  Function Name  :    APISetFPAnimProperties
*  Description    :    Called by the AppEngine to set the FP scrolling(animation) properties
*  param[in]      :    fp_anim_props
*  Returns        :    GCA_OK
*                      GCA_ACTION_FAILED

****************************************************************************************************/
GCA_STATUS APISetFPAnimProperties(FP_ANIM_PROPS *fp_anim_props);

#ifdef COVERT_FP_EX
/***************************************************************************************************
*
*  Function Name  :    APICAUpdateInputResolution
*  Description    :    Called by the AppEngine to set the updated resolution to CovertFP client and Verifier
*  param[in]      :    none
*  Returns        :    none

****************************************************************************************************/
void APICAUpdateInputResolution(void);
#endif /*COVERT_FP_EX*/

/***************************************************************************************************
*
*  Function Name  :    APICAHandleResolutionUpdateForScrollFP
*  Description    :    Notifies CASM about ITV enter or exit
*  param[in]      :    none
*  Returns        :    none

****************************************************************************************************/
void APICAHandleResolutionUpdateForScrollFP(void);

#endif /*#ifdef APICAGEN_H*/

