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
*  Task/Module Name    :  NDS CA Private Interface
*  File Name           :  ApiCaPrv.h
*  Author              :  Nicholas Howroyd
*  Originated          :  02 July 2001
*
*  Description         :  Include file for NDS Private Application - CA Interface
*			           :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*	08.01.96 - v1.0		Initial version.
*
*  $Revision:   1.22  $$Author:   aravindan  $$Date:   Jul 06 2006 01:39:10  $
*
******************************************************************************/

#ifndef APICAPRV_H
#define APICAPRV_H

/*! \file apicaprv.h
 *  \brief API for NDS Private Application - CA Interface.
 */

/**************
 *  Defines   *
 **************/
#ifndef GCA_STATUS_DEFINED
/*! \ingroup apicaprv_defines
 * @{
 */
#define GCA_STATUS_DEFINED
/*! @} */

/*! \brief  Return status */
typedef int GCA_STATUS;

/*! \brief  Return status */
/*! @} */
#endif

/*! \ingroup apicaprv_typedefs
 * @{
 */
typedef enum _CA_EVENT
{
    CA_EVENT_CARD_VIEWING_CONFIG = 0,
    CA_EVENT_CARD_CONFIG,
    CA_EVENT_CARD_INFO,
    CA_EVENT_PERSONAL_BIT_MODIFIED,
    CA_EVENT_EVENT_ACCOUNT_SLOT_UPDATE,
    CA_EVENT_EVENT_CARD_STATUS
} CA_EVENT;
/*! @} */

/*! \ingroup apicaprv_events
 * @{
 */
/*** Events that should be in an an event header ***/
#define EV_CA_CARD_PAIRED                       (0x00061011UL)
        /*!< Event for card being paired */
#define EV_CA_SYSTEM_CONFIG                     (0x00061012UL)
        /*!< Event for system configuration */
#define EV_CA_REGION_CONFIG                     (0x00061013UL)
        /*!< Event for region configuration  */
#define EV_CA_USER_PARAMETER_UPDATE             (0x00061014UL)
        /*!< Event for updation of user parameter */
#define EV_CA_EMAIL_CHANGE_IN_STATUS            (0x00061015UL)
        /*!< Event for status change of email */
#define EV_CA_EMAIL_NEW_EMAIL                   (0x00061016UL)
        /*!< Event for new business-mail */
#define EV_CA_CHAIN_STATUS                      (0x00061017UL)
        /*!< Event for chain status */
#define EV_CA_EXTENDED_CONFIG                   (0x00061018UL)
        /*!< Event for extended configuration */
#define EV_CA_REMOTE_DELETE						(0x00061019UL)
        /*!<  Event for remote deletions */
#define EV_CA_CARD_IMAGE_VERSION                (0x0006101AUL)
        /*!< Event to send card image version  */
#define EV_CA_USER_PARAMETERS_READY             (0x0006101BUL)
        /*!< Event for notifying app if user parametera ready */

#define EV_CA_MASTER_SLAVE_DETAILS              (0x0006101CUL)
        /*!< Event to send master slave details to app */

/* This event will be posted to application on bootup and on smart card reinsertion */
#define EV_CA_OPPV_LOW_BALANCE_ENABLER			(0x0006101DUL)
        /*!< Event to send low balance viewing enabler details to app */
#define EV_CA_TP_VIEWING_ENABLER_STATUS         (0x0006101FUL)
		/*!< Event to send FTA enabler status to app */

#define EV_CA_KEEP_ALIVE_REQUEST                (0x00061020UL)
        /*!< Event to send keep alive request to app */
#define EV_CA_PHONE_SLOT_VIEWING_ENABLER		(0x00061021UL)
        /*!< Event to send phone slot viewing enabler details to app */

/* CAUTION: Please refer apicagen.h before introducing new CASM event */

/*Other types defined in ApiCaGen.h*/
/*! @} */

/*! \ingroup apicaprv_return_status
 * @{
 */
#define GCA_WRONG_CARD_NEED_NEW                 (0xCA81)
        /*!< Wrong card has been entered.so need new card  */
#define GCA_WRONG_CARD_NEED_OLD                 (0xCA82)
        /*!< Wrong card has been entered.so need old card   */
#define GCA_CARD_NOT_CHAINABLE                  (0xCA83)
        /*!<  Card is unavailable */
#define GCA_INSUFFICIENT_MEMORY_AVAILABLE       (0xCA84)
        /*!< Sufficient memory is unavailable  */
#define GCA_INVALID_MAIL_MESSAGE_NUMBER         (0xCA85)
        /*!< Mail message number is invalid  */
#define GCA_UNDELETABLE_EMAIL                   (0xCA86)
        /*!< mail is not deletable */
#define GCA_INVALID_LANGUAGE                    (0xCA87)
        /*!< Language is not valid */
#define GCA_INVALID_CUSTOMER_ID                 (0xCA88)
        /*!< Customer identifier is invalid */
/*! @} */

/*Other types defined in ApiCaGen.h*/

/*! \ingroup apicaprv_defines
 * @{
 */
#define CA_XCONNECTION_INVALID                  (0x00)
        /*!<  An invalid X Connection  */
#define CA_INVALID_FINAL_EXPIRY_DATE           (0X00)
        /*!<  An invalid Final Expiry Date */

/*Other types defined in ApiCaGen.h*/

/*** Chaining Stage states (chaining_stage in PL_CA_CHAINING_STATUS) ***/
#define CA_CHAIN_STAGE_INITIATING               (0x00)
        /*!< Initiation of chaining stage */
#define CA_CHAIN_STAGE_COMPLETED                (0x01)
        /*!< Completion of chaining stage */
#define CA_CHAIN_STAGE_SWITCH_TO_NEW_CARD       (0x02)
        /*!< Event for switching chain stage to new card */
#define CA_CHAIN_STAGE_SWITCH_TO_OLD_CARD       (0x03)
        /*!< Event for switching chain stage to old card  */
#define CA_CHAIN_STAGE_FAILED                   (0x04)
        /*!< Event for failure of chain stage */

/*** Purchase Methods (purchase_method in CA_EXTRA_PURCHASE_INFO) ***/
#define CA_PURCHASE_VIA_ACCOUNT_SLOT            (0x00)
        /*!< Purcahse via account slot */
#define CA_PURCHASE_VIA_CREDIT_CARD             (0x01)
        /*!< Purchase via credit card */
#define CA_PURCHASE_VIA_BONUS_POINTS            (0x02)
        /*!< Purcahse via bonus points   */

/*** Entitlement Type (entitlement_type in APICaEventGetFirstPurchaseOption) ***/
#define CA_ENTITLEMENT_XTV_RENT                 (0x08)
        /*!< Entitlement done by rent */
/*Others defined in ApiCaGen.h*/

/*** Price Type (price_type in CA_EXTRA_PURCHASE_OPTION_DETAIL) ***/
#define CA_VIEW_ONLY                            (0x00)
        /*!< Event for view-alone permission */
#define CA_VIEW_AND_TAPE                        (0x01)
        /*!< Event for view and tape permission */
#define CA_HEADEND_PURCHASE                         (0x02)/* CQ989672-HEP Implementation */
        /*!< Event for HEP permission */

/*** Extra Authorisation (extra_authorisation in PL_CA_EVENT_STATUS_PURCHASE) ***/
#define CA_EXTRA_AUTH_DIGITAL_TAPING_MASK       (0x02)          /*Bit 1*/
          /*!<  Event mask for extra authorisation of digital taping */
/*Other bits defined in ApiCaGen.h*/

          /*!<  Maximum number of bytes used for problem in extended structure extra purchase options for OPPV*/
#define CA_MAX_NUM_PROBLEM_BYTES                (16)

/*** Purchase Method Offer (purchase_method in CA_EXTRA_PURCHASE_OPTION_DETAIL) ***/
#define CA_PURCHASABLE_VIA_ACCOUNT_SLOT_MASK    (0x00000001)    /*Bit 0*/
        /*!< Purchase via account slot */
#define CA_PURCHASABLE_VIA_CREDIT_CARD_MASK     (0x00000002)    /*Bit 1*/
        /*!< Purchase via credit card  */
#define CA_PURCHASABLE_VIA_BONUS_POINTS_MASK    (0x00000004)    /*Bit 2*/
        /*!< Purchase via bonus points */

/*** Problem parameter***/
  /*Viewing Problem*/
#define CA_PROBLEM_NO_AUTH_FROM_MASTER_STB_MASK (0x00000002)    /*Bit 1 = 1*/ /*Added for CQ 10130  IB */
        /*!< Absence of authorisation from Master set top box    */
#define CA_PROBLEM_MASTER_STB_NOT_DEFINED_MASK  (0x00000004)    /*Bit 2 = 1*/ /*Added for CQ 10130  IB */
        /*!< Master set top box is not defined */
#define CA_PROBLEM_CARD_ALREADY_CHAINED_MASK    (0x00000010)    /*Bit 4 = 1*/
        /*!< Card is already chained */
#define CA_PROBLEM_BLACKOUT_ACTIVE_MASK         (0x00000020)    /*Bit 5 = 1*/
        /*!< Event for activation of black-out */
#define CA_PROBLEM_CARD_NOT_PAIRED_MASK         (0x00000040)    /*Bit 6 = 1*/
        /*!< Event for card is not paired */
#define CA_PROBLEM_NO_IPPV_PURCHASE_ALLOWED_MASK (0x00000080)   /*Bit 7 = 1*/
        /*!< Impulse pay per view(IPPV) purchase is not allowed */
#define CA_PROBLEM_CONSUMMATION_WARNING_MASK    (0x00000100)    /*Bit 8 = 1*/
        /*!< Event for consumation warning */
#define CA_PROBLEM_SERVICE_NOT_AUTHORISED_MASK  (0x00000200)    /*Bit 9 = 1*/
        /*!< Event for service unauthorised */
#define CA_PROBLEM_DEEP_FREEZE_MASK             (0x00000400)    /*Bit 10 = 1*/
        /*!< Event for deep freeze mask */
#define CA_PROBLEM_POWER_UP_CALLBACK_MASK       (0x00000800)    /*Bit 11 = 1*/
        /*!< Calback on power up */
#define CA_PROBLEM_BELOW_MINIMUM_PRICE_MASK     (0x00001000)    /*Bit 12 = 1*/
        /*!< Event for price being below minimum */
#define CA_PROBLEM_NOT_VIEWABLE_WAIT_APPROVAL_MASK (0x00002000) /*Bit 13 = 1*/
        /*!< Content not viewable, wait for approval */
#define CA_PROBLEM_BAD_PRICING_TABLE_INDEX_MASK   (0x00004000)    /*Bit 14 = 1*/
        /*!< Event for bad pricing of table index  */
#define CA_PROBLEM_INVALID_VIEWING_CA_PACKET_MASK (0x00040000)    /*Bit 18 = 1*/ /* added for CQ10078 */
        /*!< Event for invalid viewing of Conditional Access(CA) packet   */
  /*Purchasing User Restriction*/
#define CA_PROBLEM_CUM_SPEND_LIMIT_EXCEED_MASK  (0x00010000)    /*Bit 16 = 1*/
        /*!<  Spend limit is exceeded  */
#define CA_PROBLEM_IND_SPEND_LIMIT_EXCEED_MASK  (0x00020000)    /*Bit 17 = 1*/
        /*!<  Restriction on individual spend limit due to limit exceed */

/*Same bitmask value is used for both the purchase and viewing problem notification to ENGINE.
ENGINE uses the Macros accordingly for the purchase and viewing problems seperately*/
#define CA_PROBLEM_FINAL_EXPIRATION_PASSED_MASK   (0x00080000)  /*Bit 19 = 1*/

/*Same bitmask value is used for both the purchase and viewing problem notification to ENGINE.
ENGINE uses the Macros accordingly for the purchase and viewing problems seperately*/
/*mw specific Problem for Viewing problems */
#define CA_PROBLEM_MW_SPECIFIC_MASK             (0x00100000)  /*Bit 20= 1*/


#define CA_PROBLEM_NON_IPPV_SUBSCRIBER_MASK 	  (0x00800000)    /*Bit 23 = 1*/
        /*!< Event for non-Impulse pay per view(IPPV) subscriber */
#define CA_PROBLEM_NO_CSS_CONNECTION_MASK       (0x01000000)    /*Bit 24 = 1*/
        /*!< No connection of CSS */
#define CA_PROBLEM_NO_CALL_BACK_ABILITY_MASK    (0x02000000)    /*Bit 25 = 1*/
        /*!< No call back ability allowed */
#define CA_PROBLEM_INVALID_CA_PACKET_MASK       (0x04000000)    /*Bit 26 = 1*/
         /*!< Conditional Access(CA) packet is invalid */
#define CA_PROBLEM_PASS_MAX_TRANSACTION_ID_MASK (0x08000000)    /*Bit 27 = 1*/
        /*!< Maximum transaction identifier passed */
#define CA_PROBLEM_XTV_RECORD_NOT_ALLOWED       (0x10000000)    /*Bit 28 = 1*/
        /*!< record of Extended television not allowed  */
/*Other bits defined in ApiCaGen.h*/

/*** Bit format of parameters in CA_EMAIL_RECORD ***/
#define CA_EMAIL_RECORD_READ_MASK               (0x00000001)    /*Bit 0*/
        /*!< Event for read email */
#define CA_EMAIL_RECORD_PASSWORD_CONTROL_MASK   (0x00000004)    /*Bit 2*/
        /*!< Event for password control */
#define CA_EMAIL_RECORD_SPECIAL_MESSAGE_MASK    (0x00000008)    /*Bit 3*/
        /*!< Event for special message */
#define CA_EMAIL_RECORD_UNICODE_MASK            (0x00000010)    /*Bit 4*/
        /*!< Event for unicode */
#define CA_EMAIL_RECORD_URGENT_MASK             (0x00000020)    /*Bit 5*/
        /*!< Event for urgent requirements   */
#define CA_EMAIL_RECORD_DELETE_WHEN_READ_MASK   (0x00000040)    /*Bit 6*/
        /*!< Event for deletion after being read */
#define CA_EMAIL_RECORD_UNDELETABLE_MASK        (0x00000080)    /*Bit 7*/
        /*!< Event for undeletable details */
#define CA_EMAIL_RECORD_BROADCAST_TYPE_MASK     (0x00000700)    /*Bits 8-10*/
        /*!< Event for broadcast type */

/*** Bit format of customer_params in CA_EMAIL_RECORD ***/
#define CA_EMAIL_RECORD_ACCOUNT_INQUIRY_MASK    (0x20)          /*Bit 5*/
        /*!< Event for enquiring account details */
#define CA_EMAIL_RECORD_COLOUR_MASK             (0xC0)          /*Bits 6-7*/
        /*!< Event for colour details */

/*** Bit format of compression_dictionary in CA_EMAIL_RECORD ***/
#define CA_EMAIL_RECORD_DICTIONARY_MASK         (0x3F)          /*Bits 0-5*/
        /*!< Eevnt for dictionary */
#define CA_EMAIL_RECORD_COMPRESSION_MASK        (0xC0)          /*Bits 6-7*/
        /*!< Event for compression */
#define CA_EMAIL_RECORD_NO_COMPRESSION          (0x00)
        /*!<  Event for no compression  */
#define MAX_REMOTE_DELETE_DATA_LENGTH (63)
        /*!< maximum Data length of remote delete allowed  */

#ifndef MAX_NUM_HOUSEHOLD_DEVICES
    #define MAX_NUM_HOUSEHOLD_DEVICES    (8)
#endif
        /*!< maximum number of Household devices.  */
#ifndef MAX_EXTRA_INFO_DATA_LENGTH
    #define MAX_EXTRA_INFO_DATA_LENGTH    (100)
#endif
        /*!< maximum length of the extra info text.  */
/*! @} */

/**************
 *  structs   *
 **************/
/*! \ingroup apicaprv_structs
 * @{
 */
/*! \brief  Structure giving details about extra purchase options */
typedef struct ca_extra_purchase_option_detail
{
  ULONG expiration_date;
  ULONG rent_duration;
  ULONG end_of_blackout;
  ULONG purchase_method;
  ULONG stream_types;
  UBYTE no_of_components;
  UBYTE price_type;
}CA_EXTRA_PURCHASE_OPTION_DETAIL;

/*! \brief   Structure giving extended details about extra purchase options  */
typedef struct ca_extra_purchase_option_detail_ex
{
  ULONG expiration_date;
  ULONG rent_duration;
  ULONG end_of_blackout;
  ULONG purchase_method;
  ULONG stream_types;
  ULONG ca_service_id;
  UBYTE no_of_components;
  UBYTE price_type;
}CA_EXTRA_PURCHASE_OPTION_DETAIL_EX;

/*! \brief   Structure giving details about extra purchase options for Token Pay per view(TPPV) */
typedef struct ca_extra_purchase_option_detail_tppv
{
  ULONG  expiration_date;
  ULONG  rent_duration;
  ULONG  end_of_blackout;
  ULONG  purchase_method;
  ULONG  stream_types;
  ULONG  ca_service_id;
  USHORT series_slot_id;
  UBYTE  no_of_components;
  UBYTE  price_type;
  UBYTE  threshold_exceeded;            /* From Notification descriptor */
  UBYTE  ppv_slot_table_almost_full;    /* From Notification descriptor */
}CA_EXTRA_PURCHASE_OPTION_DETAIL_TPPV;

/*! \brief   Structure giving details about extra purchase options for Order-ahead Pay per view(OPPV) */
typedef struct ca_extra_purchase_option_detail_oppv
{
  ULONG  expiration_date;
  ULONG  rent_duration;
  ULONG  end_of_blackout;
  ULONG  purchase_method;
  ULONG  stream_types;
  ULONG  ca_service_id;
  ULONG  oppv_expiration_date;          /* From Entitlement specific info descriptor */
  USHORT series_slot_id;
  USHORT entitlement_slot_number;       /* From Entitlement specific info descriptor */
  UBYTE  entitlement_location;          /* From Entitlement specific info descriptor */
  UBYTE  no_of_components;
  UBYTE  price_type;
  UBYTE  threshold_exceeded;            /* From Notification descriptor */
  UBYTE  ppv_slot_table_almost_full;    /* From Notification descriptor */
} CA_EXTRA_PURCHASE_OPTION_DETAIL_OPPV;

/*! \brief   Extended structure giving details about extra purchase options for Order-ahead Pay per view(OPPV) along with problem bytes */
typedef struct ca_extra_purchase_option_ent_spec_data
{
  ULONG  expiration_date;
  ULONG  rent_duration;
  ULONG  end_of_blackout;
  ULONG  purchase_method;
  ULONG  stream_types;
  ULONG  ca_service_id;
  ULONG  oppv_expiration_date;         /* From Entitlement specific info descriptor */
  USHORT series_slot_id;
  USHORT entitlement_slot_number;      /* From Entitlement specific info descriptor */
  UBYTE  entitlement_location;         /* From Entitlement specific info descriptor */
  UBYTE  no_of_components;
  UBYTE  price_type;
  UBYTE  threshold_exceeded;           /* From Notification descriptor */
  UBYTE  ppv_slot_table_almost_full;   /* From Notification descriptor */
  UBYTE  rating;                       /* Parental rating while purchase*/
  ULONG  final_expiry_date;             /* Final date after when content entitlement expires */
  ULONG problem[(CA_MAX_NUM_PROBLEM_BYTES/sizeof(ULONG))];/* problem bytes to be set for various problems */
} CA_EXTRA_PURCHASE_OPTION_ENT_SPEC_DATA;



/*! \brief  Structure giving information about extra purchase */
typedef struct ca_extra_purchase_info
{
  UBYTE purchase_method;
}CA_EXTRA_PURCHASE_INFO;

/*! \brief  Structure giving data about extra account slot  */
typedef struct ca_extra_account_slot_data
{
  ULONG purchase_method;    /*only applicable to PPV */
  ULONG purchase_date;      /*only applicable to PPV */
  ULONG cancellation_date;  /*only applicable to PPV */
  ULONG ca_service_id;
}CA_EXTRA_ACCOUNT_SLOT_DATA;

/*! \brief  Structure giving data about extra account slot  with series identifier */
typedef struct ca_extra_account_slot_data_with_series_id
{
  ULONG  purchase_method;    /*only applicable to PPV */
  ULONG  purchase_date;      /*only applicable to PPV */
  ULONG  cancellation_date;  /*only applicable to PPV */
  ULONG  ca_service_id;
  USHORT series_slot_id;	 /*only applicable to PPV */
}CA_EXTRA_ACCOUNT_SLOT_DATA_WITH_SERIES_ID;

/*! \brief  Parameters for recording via email */
typedef struct ca_email_record
{
  ULONG deletion_date;
  ULONG transmission_date;
  ULONG total_text_length;
  ULONG parameters;
  USHORT email_id;
  UBYTE customer_params;
  UBYTE compression_dictionary;
}CA_EMAIL_RECORD;

/*! \brief  Structure giving IS0639 languages */
typedef struct
{
  UBYTE lang[3];
} CA_ISO639;

/*! \brief  Enumeration giving details about Test status values. */
typedef enum _PROXIMITY_TEST_STATUS_
{
    PROXIMITY_TEST_STATUS_OK = 0,
    PROXIMITY_TEST_STATUS_FAIL,
    PROXIMITY_TEST_STATUS_BAD_TIMING
} PROXIMITY_TEST_STATUS;

/*! \brief  Structure giving details about peer HouseHold device */
typedef struct _PEER_DEVICE_DIAGNOSTICS_INFO_
{
   ULONG last_test_time;                    /* Last time when proximity test was performed with this peer device. Time in seconds from 1st Jan 1970. */
   ULONG last_successful_test_time;         /* Last time when successful proximity test was performed with this peer device. Time in seconds from 1st Jan 1970. */
   USHORT last_rtt;                         /* Last Round Trip Time. */
   UBYTE last_reported_proximity_status;    /* Last reported Proximity Status for this device. Refer #PROXIMITY_TEST_STATUS */
   UBYTE device_id[VGDRM_DEVICE_ID_LENGTH]; /* DRM Device Id of the peer device. */
   UBYTE extra_info[MAX_EXTRA_INFO_DATA_LENGTH]; /* Extra info. */
} PEER_DEVICE_DIAGNOSTICS_INFO;

/*! \brief  Structure giving diagnostics details about proximity checks. */
typedef struct _PROXIMITY_DIAGNOSTICS_DATA_
{
    UBYTE proximity_state;                  /* Proximity State - Refer #PROXIMITY_CONFIG_STATE */
    UBYTE num_of_devices;                   /* Number of peer Devices. */
    PEER_DEVICE_DIAGNOSTICS_INFO device_info[MAX_NUM_HOUSEHOLD_DEVICES];
} PROXIMITY_DIAGNOSTICS_DATA;

/**************
 *  payloads  *
 **************/
/*! \brief  Payload for conditional access(CA) user updates */
typedef struct pl_ca_user_parameter_update
{
  UBYTE user_id;
} PL_CA_USER_PARAMETER_UPDATE;

/*! \brief  Payload for conditional access(CA) card ready */
typedef struct pl_ca_user_parameter_ready
{
  UBYTE user_id;
} PL_CA_USER_PARAMETERS_READY;

/*! \brief  Payload for conditional access(CA) card to be paired */
typedef struct pl_ca_card_paired
{
  UBYTE card_type;
}PL_CA_CARD_PAIRED;

/*! \brief  Payload for configuring the system */
typedef struct pl_ca_system_config
{
  USHORT ca_system_id;
  USHORT si_filtering;
}PL_CA_SYSTEM_CONFIG;

/*! \brief Payload for notifying application of Master Card ID */
typedef struct pl_ca_master_slave_details
{
    ULONG master_card_id;
    UBYTE mater_card_id_check_digit;
    ULONG reserved;
}PL_CA_MASTER_SLAVE_DETAILS;


/*! \brief Payload for notifying application of viewing enabler desc */
typedef struct pl_ca_viewing_enabler_desc
{
    UBYTE enabler_type;
    UBYTE flags;
    ULONG expiration_date;
}PL_CA_VIEWING_ENABLER_DESCRIPTOR;


/*! \brief   Payload for configuring the region */
typedef struct pl_ca_region_config
{
  UBYTE zipcode[8];
  UBYTE country_code[3];
  UBYTE region_code;
}PL_CA_REGION_CONFIG;

/*! \brief  Payload for status of emails */
typedef struct pl_ca_email_status
{
  UBYTE num_unread_email;
  UBYTE total_num_email;
}PL_CA_EMAIL_STATUS;

/*! \brief  Payload for email identifer */
typedef struct pl_ca_email_new_email
{
  USHORT email_id;
}PL_CA_EMAIL_NEW_EMAIL;

/*! \brief  Payload for chaining status */
typedef struct pl_ca_chaining_status
{
  UBYTE chaining_stage;
}PL_CA_CHAINING_STATUS;

/*! \brief  payload for extanded configuration */
typedef struct pl_ca_extended_config
{
  UBYTE info;
}PL_CA_EXTENDED_CONFIG;

/*! \brief  Payload for remote delete options */
typedef struct pl_ca_remote_delete
{
    UBYTE rem_del_data[MAX_REMOTE_DELETE_DATA_LENGTH];
} PL_CA_REMOTE_DELETE;

/*! \brief  Payload for card image version */
typedef struct pl_ca_card_image_version
{
  USHORT current_image_version;
  USHORT reserved; /* For future use */
}PL_CA_CARD_IMAGE_VERSION;

/*! \brief  Payload for middleware problem */
typedef struct pl_ca_middleware_problem
{
  UBYTE mw_generated_exception; /* Equal to 0 if not specified differently */
  UBYTE problem_byte;
}PL_CA_MIDDLEWARE_PROBLEM;

/*! \brief  Payload for keep alive request */
typedef struct pl_ca_keep_alive_request
{
    ULONG request_id;
}PL_CA_KEEP_ALIVE_REQUEST;

/*! \brief CA event information structure for card viewing config */
typedef struct _CA_EVENT_CARD_VIEWING_CONFIG
{
  ULONG     card_id;
  ULONG     subscriber_id;
  UBYTE     card_type;
  ULONG     unchecked_card_id;
}CA_EVENT_INFO_CARD_VIEWING_CONFIG;

/*! \brief CA event information structure for card info */
typedef struct _CA_EVENT_INFO_CARD_INFO
{
    UBYTE   valid;
    UBYTE   card_authorised;          /* 0x01 - card authorised otherwise card not authorised. */
    UBYTE   card_info_length;
    UBYTE   card_paired;              /* 0x00 - card not paired otherwise paired*/
    UBYTE   info_bytes[CA_MAX_CARD_INFO_BYTES]; /* To keep size same across members of union(card_config), info_bytes is given size of 8*/
}CA_EVENT_INFO_CARD_INFO;

/*! \brief CA event information structure for card config */
typedef struct _CA_EVENT_INFO_CARD_CONFIG
{
    ULONG   card_id;
    ULONG   subscriber_id;
    UBYTE   card_type;
    UBYTE   card_id_check_digit;
}CA_EVENT_INFO_CARD_CONFIG;

/*! \brief CA event information structure for personal bits */
typedef struct _CA_EVENT_INFO_PERSONAL_BIT
{
  UBYTE     reserved;               /* This bit is reserved for future use. */
}CA_EVENT_INFO_PERSONAL_BIT;

/*! \brief CA event information structure for card slot update */
typedef struct _CA_EVENT_INFO_ACCOUNT_SLOT_UPDATE
{
    TAG     account_tag;
    UBYTE   account_slot_type;
}CA_EVENT_INFO_ACCOUNT_SLOT_UPDATE;

/*! \brief CA event information structure for card status */
typedef struct _CA_EVENT_INFO_CARD_STATUS
{
    UBYTE   card_type;
    UBYTE   card_status;
}CA_EVENT_INFO_CARD_STATUS;

/*! \brief CA event information structure */
typedef struct _CA_EVENT_INFO
{
    CA_EVENT event;
    union
    {
        CA_EVENT_INFO_CARD_VIEWING_CONFIG   viewing_config;
        CA_EVENT_INFO_CARD_INFO             card_info;
        CA_EVENT_INFO_PERSONAL_BIT          personal_bits;
        CA_EVENT_INFO_ACCOUNT_SLOT_UPDATE   slot;
        CA_EVENT_INFO_CARD_STATUS           card_status;
    }config;
}CA_EVENT_INFO;

typedef struct _CA_PL_SLOT_TYPE_VERSION
{
    UBYTE       slot_type;
    UBYTE       version_number;
}CA_PL_SLOT_TYPE_VERSION;

/*! \brief CA event slot type version info structure */
typedef struct _CA_EVENT_SLOT_TYPE_VERSION_INFO
{
    UBYTE       number_of_slots;
    CA_PL_SLOT_TYPE_VERSION slot_status_data[CA_MAX_CARD_SLOT_TYPES];
}CA_EVENT_SLOT_TYPE_VERSION_INFO;


/*! @} */


/*******************
 * Function prototypes  *
 *******************/
/*! \ingroup apicaprv_functions
 * @{
 */

/****************************************************************************
 *
 *  Function Name : CA_EVENT_CALLBACK
 *
 ******************************************************************************/
/*!
 *  \brief              callback for CA events
 *
 *  \param[in]          event_type                      CA event
 *  \param[in]          payload                         Payload for the events
 *  \param[in]          payload_size                    Payload size
 *
 *
 *  \return             void
 *
 ******************************************************************************/

typedef void (*CA_EVENT_CALLBACK)(CA_EVENT_INFO *payload);

/****************************************************************************
 *
 *  Function Name : APICaRegisterCallback
 *
 ******************************************************************************/
/*!
 *  \brief              Register callback for CA events
 *
 *  \param[in]          callback             Callback function to receive CA events
 *
 *  \return             GCA_STATUS
 *                        GCA_OK
 *                        GCA_ACTION_FAILED
 *                        GCA_CARD_ERROR
 *                        GCA_INVALID_PARAMETERS
 *                        GCA_UNSPECIFIED
 *
 ******************************************************************************/
GCA_STATUS APICaRegisterCallback(CA_EVENT_CALLBACK callback);

/****************************************************************************
 *
 *  Function Name : APICaUnRegisterCallback
 *
 ******************************************************************************/
/*!
 *  \brief              UnRegister callback for CA events
 *
 *  \param[in]          callback             Callback function to receive CA events
 *
 *  \return             GCA_STATUS
 *                        GCA_OK
 *                        GCA_ACTION_FAILED
 *                        GCA_CARD_ERROR
 *                        GCA_INVALID_PARAMETERS
 *                        GCA_UNSPECIFIED
 *
 ******************************************************************************/
GCA_STATUS APICaUnRegisterCallback(CA_EVENT_CALLBACK callback);

/***************************************************************************************************
*
*  Function Name : APIGetCardInfo
*  Description        Called by the Application to get the service bit map info
*  param[in]          none
*  param[out]        card_info - card information
*
*  Return              In case of success - OK,
*                         Failure case - NOT_OK,
*                         Information not available - GCA_ACTION_FAILED
****************************************************************************************************/
GCA_STATUS APIGetCardInfo(CA_EVENT_INFO_CARD_INFO *card_info);

/***************************************************************************************************
*
*  Function Name : APIGetCardViewingConfigInfo
*  Description        Called by the Application(RNC) to get the Smart Card Subscriber Value
*  param[in]          none
*  param[out]        card_viewing_config - card information
*
*  Return              In case of success - OK,
*                         Information not available - GCA_ACTION_FAILED
****************************************************************************************************/
GCA_STATUS APIGetCardViewingConfigInfo(CA_EVENT_INFO_CARD_VIEWING_CONFIG *card_viewing_config);

/****************************************************************************
 *
 *  Function Name : APICaRegionGetProperties
 *
 ******************************************************************************/
/*!
 *  \brief               Called to get the region blocks properties which includes number of
 *                         region blocks and length of individual blocks.
 *
 *  \param[out]      *num_of_region_blocks             Pointer to number of local region blocks
 *  \param[out]      *individual_block_lengths          Pointer to length of the individual block
 *
 *  \return            GCA_STATUS
 *                        GCA_OK
 *                        GCA_ACTION_FAILED
 *                        GCA_CARD_ERROR
 *                        GCA_INVALID_PARAMETERS
 *                        GCA_UNSPECIFIED
 *
 ******************************************************************************/
GCA_STATUS APICaRegionGetProperties(UBYTE *num_of_region_blocks, UBYTE *individual_block_lengths);

/****************************************************************************
 *
 *  Function Name : APICaRegionBlockRead
 *
 ******************************************************************************/
/*!
 *  \brief              Requests the region bytes data from the card.
 *
 *  \param[in]        region_block           Specifies the sequential number of the region block.
 *                                                       The contents of this block is Broadcast specified.
 *  \param[out]      *region_data           Pointer to application buffer where data to be copied to.
 *
 *  \return            GCA_STATUS
 *                        GCA_OK
 *                        GCA_ACTION_FAILED
 *                        GCA_INVALID_PARAMETER
 *                        GCA_NOT_SUPPORTED
 *
 ******************************************************************************/
GCA_STATUS APICaRegionBlockRead(UBYTE region_block, UBYTE *region_data);

/****************************************************************************
 *
 *  Function Name : APICaLanguageSetCurrent
 *
 ******************************************************************************/
/*!
 *  \brief             Sets the subscriber-preferred language for OSDs and for mail message
 *                      reception. This routine should be called upon startup and when the user
 *                      selects or changes the STB language.
 *
 *  \param[in]      *ca_ird_language          The CA STB Language. The format of this language
 *                                                           code does not conform to the DVB standard
 *
 *  \return            GCA_STATUS
 *                        GCA_OK
 *                        GCA_INVALID_LANGUAGE
 *                        GCA_NOT_SUPPORTED
 *
 ******************************************************************************/
GCA_STATUS APICaLanguageSetCurrent(CA_ISO639 *ca_ird_language);

/****************************************************************************
 *
 *  Function Name : APICaLanguageGetCurrent
 *
 ******************************************************************************/
/*!
 *  \brief              Gets the current language for OSDs and for mail message reception.
 *                        This routine is called when an application needs to know which character
 *                        set to use for display purposes.
 *
 *  \param[out]      *ca_ird_language          The CA STB Language. The format of this language
 *                                                           code does not conform to the DVB standard
 *
 *  \return            GCA_STATUS
 *                        GCA_OK
 *                        GCA_INVALID_LANGUAGE
 *                        GCA_NOT_SUPPORTED
 *
 ******************************************************************************/
GCA_STATUS APICaLanguageGetCurrent(CA_ISO639 *ca_ird_language);

/****************************************************************************
 *
 *  Function Name : APICaCustomerIdSet
 *
 ******************************************************************************/
/*!
 *  \brief              Sets Customer/Broadcaster identification number. This routine is called upon startup.
 *
 *  \param[in]      customer_id            Sets Customer/Broadcaster identification number.
 *                                                      This routine is called upon startup.
 *
 *  \return            GCA_STATUS
 *                        GCA_OK
 *                        GCA_INVALID_CUSTOMER_ID
 *                        GCA_NOT_SUPPORTED
 *
 ******************************************************************************/
GCA_STATUS APICaCustomerIdSet(USHORT customer_id); /*TBD*/

/****************************************************************************
 *
 *  Function Name : APICaUserSetIndividualSpendingLimit
 *
 ******************************************************************************/
/*!
 *  \brief             This API allows the application to set a user individual spending limit.
 *                       Only the "super user" is permitted to set the individual spending limits for the users
 *
 *  \param[in]      user_id                  The ID of the user that is to have its spending limit set.
 *  \param[in]      *individual             The individual spending limit that should be stored
 *
 *  \return            GCA_STATUS
 *                        GCA_OK
 *                        GCA_ACTION_FAILED
 *                        GCA_INVALID_USER
 *                        GCA_NOT_SUPPORTED
 *
 ******************************************************************************/
GCA_STATUS APICaUserSetIndividualSpendingLimit(UBYTE user_id, CA_PRICE *individual);

/****************************************************************************
 *
 *  Function Name : APICaUserGetIndividualSpendingLimit
 *
 ******************************************************************************/
/*!
 *  \brief              This API allows the application to get a user individual spending limit.
 *
 *  \param[in]       user_id                The ID of the user that is to have its spending limit retrieved
 *  \param[out]      *individual          The individual spending limit string will be returned in
 *                                                   a CA_DATA structure.
 *
 *  \return            GCA_STATUS
 *                        GCA_OK
 *                        GCA_ACTION_FAILED
 *                        GCA_INVALID_USER
 *                        GCA_NOT_SUPPORTED
 *
 ******************************************************************************/
GCA_STATUS APICaUserGetIndividualSpendingLimit(UBYTE user_id, CA_DATA *individual);

/****************************************************************************
 *
 *  Function Name : APICaUserSetCumulativeSpendingLimit
 *
 ******************************************************************************/
/*!
 *  \brief              This API allows the application to set the user cumulative spending limit
 *
 *  \param[in]      user_id                   The ID of the user that is to have its spending limit set
 *  \param[in]      *cumulative             The cumulative spending limit that should be stored
 *  \param[in]      *user_pin               This PIN is used to reset the CUMULATIVE spending limit
 *  \param[in]      pin_len                 Length of user pin
 *
 *  \return            GCA_STATUS
 *                        GCA_OK
 *                        GCA_ACTION_FAILED
 *                        GCA_INVALID_USER
 *                        GCA_NOT_SUPPORTED
 *
 ******************************************************************************/
GCA_STATUS APICaUserSetCumulativeSpendingLimit(UBYTE user_id, CA_PRICE *cumulative,
                                                              UBYTE *user_pin, UBYTE pin_len);

/****************************************************************************
 *
 *  Function Name : APICaUserGetCumulativeSpendingLimit
 *
 ******************************************************************************/
/*!
 *  \brief              This API allows the application to get a user cumulative spending limit.
 *
 *  \param[in]      user_id                   The ID of the user that is to have its spending limit retrieved
 *  \param[out]      *cumulative            The cumulative spending limit will be returned in CA_DATA structure
 *  \param[in]      *user_pin               This PIN is used to reset the CUMULATIVE spending limit
 *  \param[in]      pin_len                 Length of user pin
 *
 *  \return            GCA_STATUS
 *                        GCA_OK
 *                        GCA_ACTION_FAILED
 *                        GCA_INVALID_USER
 *                        GCA_NOT_SUPPORTED
 *
 ******************************************************************************/
GCA_STATUS APICaUserGetCumulativeSpendingLimit(UBYTE user_id, CA_DATA *cumulative,
                                                      UBYTE *user_pin, UBYTE pin_len);

/****************************************************************************
 *
 *  Function Name : APICaDiagnosticGetData
 *
 ******************************************************************************/
/*!
 *  \brief              Retrieves CA data for the diagnostic screen.Data returned by this routine is
 *                        displayed as diagnostic information for use by technical personnel.
 *
 *  \param[out]        *diag_data                  Pointer to ASCII string of diagnostic text, null terminated.
 *                                                     maximum length of this string is 510 bytes plus null termination.
 *  \param[out]        *card_sw_version        Smart Card software version number
 *
 *  \return            GCA_STATUS
 *                        GCA_OK
 *                        GCA_CARD_ERROR
 *                        GCA_NOT_SUPPORTED
 *
 ******************************************************************************/
GCA_STATUS APICaDiagnosticGetData(UBYTE *diag_data, USHORT *card_sw_version);

/****************************************************************************
 *
 *  Function Name : APICaProximityDiagnosticGetData
 *
 ******************************************************************************/
/*!
 *  \brief       Retrieves Proximity result data for the diagnostic screen.
 *               Data returned by this routine is displayed as diagnostic
 *               information for use by technical personnel.
 *
 *  \param[out]  *diag_data     Pointer where diagnostics data will be filled.
 *
 *  \return 	 	GCA_OK: Success.
 *			 	GCA_INVALID_PARAMETERS: If invalid input parameters are provided.
 *			 	GCA_ACTION_FAILED: Failed to get the info.
 *			 	GCA_NOT_SUPPORTED: If feature not supported.
 *
 ******************************************************************************/
GCA_STATUS APICaProximityDiagnosticGetData(PROXIMITY_DIAGNOSTICS_DATA* diag_data);

/****************************************************************************
 *
 *  Function Name : APICaGetMasterCardIDAndCheckDigit
 *
 ******************************************************************************/
/*!
 *  \brief              Gives the master card id and check digit from the CA diagnostic string
 *
 *  \param[out]        *masterCardID      Master card id extracted from CA Diagnostic string
 *
 *  \param[out]        *checkdigit        check digit
 *
 *  \return            GCA_STATUS
 *                        GCA_OK
 *                        GCA_CARD_ERROR
 *                        GCA_UNSPECIFIED
 *                        GCA_INVALID_PARAMETERS
 *
 ******************************************************************************/
GCA_STATUS APICaGetMasterCardIDAndCheckDigit (ULONG * masterCardID, USHORT * checkdigit);

/****************************************************************************
 *
 *  Function Name : APICaEmailLockDB
 *
 ******************************************************************************/
/*!
 *  \brief              Called by the application when opening mail message menu.
 *
 *  \param[]         none
 *
 *  \return            GCA_STATUS
 *                        GCA_OK
 *                        GCA_ACTION_FAILED
 *                        GCA_NOT_SUPPORTED
 *
 ******************************************************************************/
GCA_STATUS APICaEmailLockDB(void);

/****************************************************************************
 *
 *  Function Name : APICaEmailUnlockDB
 *
 ******************************************************************************/
/*!
 *  \brief               Called by an application when the mail message interaction with subscriber is complete.
 *
 *  \param[]          none
 *
 *  \return            GCA_STATUS
 *                        GCA_OK
 *                        GCA_ACTION_FAILED
 *
 ******************************************************************************/
GCA_STATUS APICaEmailUnlockDB(void);

/****************************************************************************
 *
 *  Function Name : APICaEmailGetNumMsgs
 *
 ******************************************************************************/
/*!
 *  \brief             Checks number of available mail messages,The application calls this routine
 *                       at reset and at any time it needs to know the number of mail messages.
 *
 *  \param[out]        *num_unread_email       Total number of unread mail messages, returned.
 *  \param[out]        *total_num_email           Total number of mail messages now available, returned
 *
 *  \return            GCA_STATUS
 *                        GCA_OK
 *                        GCA_ACTION_FAILED
 *                        GCA_NOT_SUPPORTED
 *
 ******************************************************************************/
GCA_STATUS APICaEmailGetNumMsgs(UBYTE *num_unread_email, UBYTE *total_num_email);

/****************************************************************************
 *
 *  Function Name : APICaEmailGetProperties
 *
 ******************************************************************************/
/*!
 *  \brief          Called by the application to retrieve information about a mail message. The
 *                     text of the mail message is retrieved using the routine APICaEMailGetText.
 *
 *  \param[in]      message_index      Index of the mail message to retrieve. The first message is 0
 *  \param[out]    *email_record        email_record
 *
 *  \return            GCA_STATUS
 *                        GCA_OK
 *                        GCA_INVALID_MAIL_MESSAGE_NUMBER
 *                        GCA_NOT_SUPPORTED
 *
 ******************************************************************************/
GCA_STATUS APICaEmailGetProperties(UBYTE message_index, CA_EMAIL_RECORD *email_record);

/****************************************************************************
 *
 *  Function Name : APICaEmailGetText
 *
 ******************************************************************************/
/*!
 *  \brief          Called by the application to get the text of a mail message.
 *
 *  \param[in]        email_id            Identifier of the mail message.
 *  \param[in]        text_offset         Offset of the mail text to retrieve (first character is in offset 0).
 *  \param[in]        text_length         Indicates the length of the mail text to retrieve
 *  \param[in,out]   *email_text   Pointer to text. The memory is allocated by the application
 *                                                  and the size of the memory allocated needs to be big enough
 *                                                   to receive the data ("text_length" size).
 *
 *  \return            GCA_STATUS
 *                        GCA_OK
 *                        GCA_INVALID_MAIL_MESSAGE_NUMBER
 *                        GCA_NOT_SUPPORTED
 *
 ******************************************************************************/
GCA_STATUS APICaEmailGetText(USHORT email_id, ULONG text_offset, ULONG text_length, UBYTE *email_text);

/****************************************************************************
 *
 *  Function Name : APICaEmailDelete
 *
 ******************************************************************************/
/*!
 *  \brief          Called by application on subscriber request to delete a mail message
 *
 *  \param[in]      email_id          Mail ID of message to be deleted
 *
 *  \return            GCA_STATUS
 *                        GCA_OK
 *                        GCA_INVALID_MAIL_MESSAGE_NUMBER
 *                        GCA_NOT_SUPPORTED
 *                        GCA_UNDELETABLE_EMAIL
 *
 ******************************************************************************/
GCA_STATUS APICaEmailDelete(USHORT email_id);

/****************************************************************************
 *
 *  Function Name : APICaEmailMarkAsRead
 *
 ******************************************************************************/
/*!
 *  \brief       Requests that a specific mail message be marked as having been read by the subscriber.
 *
 *  \param[in]      email_id            Mail ID of message to mark as having been read
 *
 *  \return            GCA_STATUS
 *                        GCA_OK
 *                        GCA_INVALID_MAIL_MESSAGE_NUMBER
 *                        GCA_NOT_SUPPORTED
 *
 ******************************************************************************/
GCA_STATUS APICaEmailMarkAsRead(USHORT email_id);

/****************************************************************************
 *
 *  Function Name : APICaChainCard
 *
 ******************************************************************************/
/*!
 *  \brief          Called by the application at each stage in the data transfer for chaining to a new card.
 *
 *  \param[]      none
 *
 *  \return            GCA_STATUS
 *                        GCA_OK
 *                        GCA_CARD_ERROR
 *                        GCA_ACTION_FAILED
 *                        GCA_WRONG_CARD_NEED_NEW
 *                        GCA_WRONG_CARD_NEED_OLD
 *                        GCA_CARD_NOT_CHAINABLE
 *                        GCA_INSUFFICIENT_MEMORY_AVAILABLE
 *                        GCA_NOT_SUPPORTED
 *
 ******************************************************************************/
GCA_STATUS APICaChainCard(void);

/****************************************************************************
 *
 *  Function Name : APICaKeepAliveResponse
 *
 ******************************************************************************/
/*!
 *  \brief          Called by the application as a response to the Keep Alive request sent by CASM.
 *
 *  \param[]      request_id - This is the same request_id sent by CASM to App Task.
 *
 *  \return            GCA_STATUS
 *                     		GCA_OK
 *                     		GCA_ACTION_FAILED
 *                     		GCA_NOT_SUPPORTED
 *
 ******************************************************************************/

GCA_STATUS APICaKeepAliveResponse(ULONG request_id);

/*! @} */

/****************************************************************************
 *
 *  Function Name : APIVGVDiagnosticGetData
 *
 ******************************************************************************/
/*!
 *  \brief              Retrieves VGV data for the diagnostic screen.Data returned by this routine is
 *                        displayed as diagnostic information for use by technical personnel.
 *
 *  \param[out]        [IN/OUT] *diagStrlen     - length of diag string.
 *  \param[out]        [OUT] *diagStr           - vgv version string
 *  \param[in]         [IN]   vgv_diag_prop      VGV properties
 *  \return            GCA_STATUS
 *                        GCA_OK
 *                        GCA_NOT_SUPPORTED
 *
 ******************************************************************************/

GCA_STATUS APIVGVDiagnosticGetData (ULONG *diagStrlen, UBYTE *diagStr,ULONG vgv_diag_prop);

/*! @} */

#endif /*#ifdef APICAPRV_H */



