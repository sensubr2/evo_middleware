/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  CA Interface
*  File Name           :  api_ca.h
*  Author              :  David Walton DMV / Nick Holt SSL
*  Originated          :  23rd January 1996 12:10
*
*  Description         :  Include file between Application and CA Interface
*			           :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*	08.01.96 - v1.0		Initial version.
*
*  $Revision:   1.4  $$Author:   anuk  $$Date:   Mar 29 2007 17:20:28  $
*
******************************************************************************/

/*! \file api_ca.h
 *  
 * \brief  API for Conditional Access Interface.
 *
 *  It includes interface between application and CA Module
 *
 */

/**************
 *  Defines         *
 **************/

/*! \ingroup api_ca_defines 
 * @{
 */

/* The following section contains all the Message payloads for all the  */
/* CA events defined in the API document.                         */

/* message payload structure for EV_DISPLAY_MSG event to APP  */
#define MAX_OSD_LENGTH  60
                    /*!< Maximum length of the On Screen Display(OSD) */
/*! @} */

/*! \ingroup api_ca_typedefs
 * @{
 */
/*! \brief  Type of message displayed On Screen Display(OSD) */
typedef enum
{
	NON_MENU_RELATED,
	DISPLAY_MENU_CONTEXT
} OSD_MSG_TYPE;

/*! \brief  Description of On Screen messages(OSD)*/
typedef struct
{
/* enum OSD_MSG_TYPE msg_type; */
   UBYTE msg_type;
   UBYTE msg_source;
   UBYTE string_length;
   UBYTE *string;
#ifndef H_N2T009
} OSD_MSG_DESCRIPTOR;
#else
} API_OSD_MSG_DESCRIPTOR;
#endif
/*! @} */

/*! \ingroup api_ca_defines 
 * @{
 */
#define CA_OSD_MSG_TEXT1 0xFC
                        /*!< Text1 message of Conditional Access(CA) On Screen Dispaly(OSD) */
#define CA_OSD_MSG_TEXT2 0xFD
                        /*!< Text2 message of Conditional Access(CA) On Screen Dispaly(OSD)*/

/*! \brief  Display Message return codes */
#define ILLEGAL_PARAMS               1
                         /*!< illegal parameters */
#define INVALID_TEXT                 2
                         /*!< Text is not valid */
#define DISPLAY_FAILURE  			    3
                         /*!< Failure while display */
#define ILLEGAL_TEXT				       INVALID_TEXT
                         /*!< Text is invalid */
#define MESSAGE_DISPLAY_FAILURE		 DISPLAY_FAILURE
                         /*!< Failure of message display*/
/*! @} */

/*! \ingroup api_ca_typedefs
 * @{
 */
/*! \brief  message type used to send event to APPLICATION task*/
typedef struct
{
#ifndef H_N2T009
    OSD_MSG_DESCRIPTOR msg_descp;
#else
    API_OSD_MSG_DESCRIPTOR msg_descp;
#endif
}APP_PL_DISPLAY_MSG;

/*! \brief  message payload structure for EV_CARD_STATUS event to APP */
typedef struct
{
   UBYTE card_status;
} APP_PL_CARD_STATUS;
/*! @} */

/*! \ingroup api_ca_defines 
 * @{
 */
/*! \brief  used by API function GetCardStatus.it gives Smart-Card status information.*/
#define REMOVED             (0x00)
                        /*!< Smart card removed */
#define INSERTED            (0x01)
                        /*!< Smart card inserted */

#define NO_CARD_INSERTED    REMOVED
                        /*!< No smart card is inserted */
#define VALID_CARD_INSERTED INSERTED
	              /*!< A valid Card is in the IRD. It has already been reset */
#ifndef H_N2T009 /* re-definitions */
#define CARD_FAILURE        (0x02)
    /*!< A communication failure has occurred.Can retry by resetting the card */
#define CARD_INVALID        (0x03)
        /*!< Card reset retry limit exhausted. Will
                             reattempt only after Card is removed and reinserted. */
#else
#define API_CARD_FAILURE    (0x02)
                          /*!< Failure of smart card*/
#define API_CARD_INVALID    (0x03)
                         /*!< Invalid card */
#endif

#define CARD_NOT_PAIRED     INSERTED
                         /*!< Card is not paired properly on insertion */
#define CARD_PAIRED         (0x04)
                           /*!< inserted and PAIRED */

/**********************************/
/* Status Return Values.          */
/**********************************/
/*! \brief  The following values are used by ND-T008 functions such as PurchaseEvent,
   GetUserParameter, and so on.
   THe status returned are: 0 - Okay
                            1 - Card not inserted
                            2 - Card Failure
                            3 - Action failed */
#define CARD_NOT_INSERTED     	1
                            /*!< Smart card is not inserted properly*/
/* CARD_FAILURE is already defined as 2. */
#ifndef H_N2T009
#define ACTION_FAILED            3
                            /*!< Desired action failed */
#else
#define API_ACTION_FAILED        3
                            /*!< API action failed */
#endif
/*! @} */

/*! \ingroup api_ca_typedefs
 * @{
 */
/*! \brief  message payload structure for EV_CA_EVENT_STATUS event to APP */
typedef struct
{
   UBYTE programme_status;
   UBYTE ecm_stream;            /* typo change to API */
   UBYTE cw_status;
   UBYTE service_type;
} APP_PL_CA_EVENT_STATUS;
/*! @} */

/*********************************************************************/
/* Formats of CW Status, CA Status, Program Status and Taping Status */
/*********************************************************************/

/*! \ingroup api_ca_defines 
 * @{
 * \brief  Bit Format of CW status (EventCaStatus)
 */
#define CW_VALID                    0x01   /*!< Bit 0,Control word is valid. */
#define CW_TAPING_OK                0x02   /*!< Bit 1,Control word taping is ok. */
#define CAM_ACTION_TAKEN            0x04   /*!< Bit 2. No IRD intervention needed. */

#define SVC_CLEAR_BUT_NOT_PERMIT    0x08   /*!< Bit 3 */  /* CHANGED RAQUEL */
                         /*!< Service is in Clear mode, but viewing
                                              clear mode transmission is not allowed. */

/*! \brief  Bit format of Program Status (EventCaStatus and PPV record) */
#define BLACKOUT_ACTIVE_MASK			0x01	/*!< Bit 0,Active mask is blacked out. */
#define CSS_LIMIT_MASK					0x02	/*!< Bit 1,CSS limit is amsked. */
#define NO_SLOTS_MASK					0x04	/*!< Bit 2,Mask for no slots. */
#define PAIRING_ERROR_MASK		     	0x08	/*!< Bit 3,Mask for paring error. */
#define SPECIAL_REASON_MASK		    	0x10	/*!< Bit 4,Mask for special reason. */
#define SPENDING_LIMIT_MASK			    0x20	/*!< Bit 5,Mask for spending limit. */
#define RATING_MASK						0x40	/*!< Bit 6,Mask on rating. */
#define NO_CALLBACK_MASK				0x80	/*!< Bit 7,Mask on no callback. */
#define OK_TO_PURCHASE					0		/*!< No bits set,purchase is allowed. */
#define PURCHASE_WAS_SUCCESSFUL	   	    0		/*!< No bits set,Purchase is successful. */

/*! brief  Bit Format of CA Status (PPV record). */
#define VIEWED_MASK						0x01	/*!< Bit 0,Mask on viewed details. */
#define CANCELLED_MASK					0x02	/*!< Bit 1,Mask on cancelled events. */
#define REPORTED_MASK					0x04	/*!< Bit 2, Mask on reported details. */
#define FREE_PREVIEW_MASK      	        0x08	/*!< Bit 3,Mask on free preview. */    /* Changed Raquel */
#define AUTHORIZED_MASK				    0x10	/*!< Bit 4,Mask on authorised events. */
#define VIEWING_PURCHASED_MASK	        0x20	/*!< Bit 5,Mask on purchased events. */
#define TAPING_PURCHASED_MASK		    0x40	/*!< Bit 6,Mask on taping events. */
#define PPV_IS_PURCHASABLE_MASK         0x80    /*!< Bit 7,Mask if PAy per view(PPV)is allowed */
#define PURCHASE_VIEW_SUCCESSFUL		0x30	/*!< Bits 4 & 5 set,Purchase view is successful. */
#define PURCHASE_TAPE_SUCCESSFUL		0x70	/*!< Bits 4, 5, & 6 set,Purchase tape is successful. */

/*! \brief   Bit Format of Taping Status (PPV Record), Bitmap identical to Program Status. */
#define OK_TO_TAPE						0		/*!< No bits set. */
#define TAPING_PURCHASE_FAIL_MASK	    0x30	/*!< Taping purchase failed if bit
															4 or 5 set. */
/*! @} */

/*! \ingroup api_ca_typedefs
 * @{
 */
/*! \brief  message payload structure for EV_EMAIL_NUM_CHANGE event to APP */
typedef struct
{
   UBYTE message_count;				   /*!< s0 API document has this as num_email */
} APP_PL_EMAIL_NUM_CHANGE;

/*! \brief message payload structure for EV_NEW_EMAIL event to APP  */
typedef struct
{
   UBYTE mailbox_number;
} APP_PL_NEW_EMAIL;

/* message payload structure for EV_DISPLAY_MSG event to APP */
/* PPV is currently defined in verifier.h and will remain so */
/* (The structure will be used across both the verifier and the */
/* Application interfaces) */
/* message type used to send event to APPLICATION task */

/*! \brief  Time/Date format */
typedef struct DT {
   USHORT  md;             /*!< mmdd(month-month,date-date: 10) */
   USHORT  hm;             /*!< ahhmm(hour-hour,month-month: 10) */
}TIME;
/*! @} */

/*! \ingroup api_ca_defines 
 * @{
 */
#define ISU_MASK    (0x80) /*!< mask applied to the rating byte for ISU */
/*! @} */

/* This is an interface structure - be aware of aligned changes. Udi */
/* Currently it is transparent to the Verifier */

/*! \ingroup api_ca_typedefs
 * @{
 */
/*! \brief  Parameters of Pay-Per View((PPV) */
typedef struct
{
    UBYTE   rating;
    USHORT  cost;
    USHORT  tapecost;
    TIME    freetime;
    USHORT  currency;
    UBYTE   ca_status;
    UBYTE   program_status;
    UBYTE   taping_status;
    USHORT  promo_id;
} PPV;
/*! @} */

/*! \ingroup api_ca_defines 
 * @{
 */
#define sizeof_PPV 16 /*!< Size of Pay per view(PPV)*/
/*! @} */

/*! \ingroup api_ca_typedefs
 * @{
 */
/*! \brief  Payload for Pay Per View(PPV) offer */
typedef struct
{
   PPV info;                 /* as defined under Offer Pay Per View in CA section of API document */
   SERVICE_REF service_ref;
} APP_PL_OFFER_PPV;

/*! \brief message payload structure for EV_UPDATE_CA_STATUS event to APP */
typedef union
{
   USHORT expire;
   UBYTE  ca_status;
} UPDATE_INFO;

/*! \brief  Type of Update done */
typedef enum 
{
   CA_STATUS,
   EXPIRE
} UPDATE_TYPE;

/*! \brief  Payload for updating status of Conditional Access(CA) */
typedef struct
{
   UPDATE_TYPE  update_type;      		/* informs whether update is status or expire */
   UBYTE             ppv_record_slot_number;
   USHORT            new_info;         	/* it used to be UPDATE_INFO but to be
                                           on the safe side it is changed to the portable
                                           USHORT instead of the uportable union */

} APP_PL_UPDATE_CA_STATUS;

/*! \brief  message payload structure for EV_SMART_CARD_CONFIG event to APP */
typedef struct
{
   UBYTE ca_time_offset;
   UBYTE paired;
} APP_PL_SMART_CARD_CONFIG;

/*! \brief   message payload structure for EV_COPY_STATUS event to APP */
typedef struct
{
   UBYTE stage;
} APP_PL_COPY_STATUS;
/*! @} */

/*! \ingroup api_ca_defines 
 * @{
 */
/*! \brief  Parameters for CopyStat. */
#define COPY_COMPLETE                0
                            /*!< Completion of copy */
#define SWITCH_TO_NEW_CARD           1
                            /*!< Switching to new smart card */
#define SWITCH_TO_OLD_CARD           2
                            /*!< Switching back to old smart card */
#define COPY_FAILED                  3
                            /*!< Copy process failed */
#define INITIATE_COPY                4
                            /*!< Initiating the copy process */
/*! @} */

/*! \ingroup api_ca_typedefs
 * @{
 */
/*! \brief  message payload structure for EV_CARD_CONFIG_PARAMETERS event to APP.
                for API phase1 size is seven */
typedef struct
{
   UBYTE config_bits;
   UBYTE num_ppv_slots;
   UBYTE num_series_slot;
} APP_PL_CARD_CONFIG_PARAMETERS;

/*! \brief message payload structure for EV_APPL_PPV_PARAMETERS event to APP  */
typedef struct
{
   USHORT currency;
   USHORT ppv_cas_id;
} APP_PL_APPL_PPV_PARAMETERS;

/*! \brief  message payload structure for EV_DVB_COUNTRY_CODE event to APP */
typedef struct
{
   UBYTE country_code[3];
} APP_PL_DVB_COUNTRY_CODE;
/*! @} */

/*! \ingroup api_ca_defines 
 * @{
 */
#define MAX_NCP_DATA_LENGTH     (63)
               /*!< Baby Bear NCP (Network Control Protocol) message */
/*! @} */

/*! \ingroup api_ca_typedefs
 * @{
 */
/*! \brief  message payload structure for EV_NCP_MESSAGE event to APP */
typedef struct pl_ncp_message
{
    UBYTE ncp_data[MAX_NCP_DATA_LENGTH];
} PL_NCP_MESSAGE;

/*! \brief Modes of Email  */
typedef enum {
   EMAIL_IN_NVRAM = 0,
   EMAIL_IN_RAM
} EMAIL_MODE;
/*! @} */

STATUS InitEmailSystem (UBYTE email_storage, UBYTE *number_of_email_segments);

/*! \ingroup api_ca_defines 
 * @{
 */
#ifndef OKAY
#define OKAY OK
        /*!< return value of OK is defined in apitype.h 
                        STATUS is defined in apitype.h */
#endif

#define NOT_OKAY 1  /*!< Return Value on Failure */
#define OUT_OF_MEMORY  0x0001 /* USHORT */
                    /*!< Out of memory */
/*! @} */

/********************
 *  Function Prototypes   *
 ********************/
/*! \ingroup api_ca_functions 
 * @{
 */
STATUS InitPpvStorage(UBYTE *no_of_PPV_records, UBYTE size_of_PPV_record, BOOLEAN retain_previous_data);

/******************************************************************************
 *  Function Name : APIOsdAccess
 *
 ******************************************************************************/
/*!
 * \brief             This function is not used in other files.
 *
 * \param[]           osd_availability
 *
 *  \return           STATUS
 *
 *****************************************************************************/
STATUS APIOsdAccess(UBYTE osd_availability);
/*! @} */

/*! \ingroup api_ca_defines 
 * @{
 */
#define MESSAGES_NOT_ALLOWED  0  /*!< previously defined as OSD_NOT_ALLOWED */
#define MESSAGES_ALLOWED      1  /*!< previously defined as OSD_ALLOWED */

#define NO_SLOTS_LEFT         5  /*!<No slots left free */
/*! @} */

/*! \ingroup api_ca_typedefs
 * @{
 */
/*! \brief  Pay Per View(PPV)  event descriptor*/
typedef struct
{
   void        *app_description;
} PPV_EVENT_DESCRIPTOR;

/*! \brief  Parameters for Pay per view(PPV) */
typedef struct
{
   UBYTE          ca_status;
   USHORT         reserved;          /*!< mmdd(10)      */
   UBYTE          rating;            /*!< Event rating. */
   USHORT         currency;
   USHORT         cost;              /*!< Cost to view. */
   USHORT         tapecost;          /*!< Cost to tape. */
   USHORT         ppv_id;
   UBYTE          ppv_header;        /*!< Record Status */
} PPV_RECORD;
/*! @} */

/*! \ingroup api_ca_defines 
 * @{
 * \brief  Purchase Action Requests
 */
#define PURCHASE_OPTIONS_REQUEST     0
                        /*!< Options for purchase request */
#ifndef H_N2T009
#define PURCHASE_VIEWING_ONLY        1
                           /*!< Viewing allowed only on purcahse */
#define PURCHASE_VIEW_REQUEST        PURCHASE_VIEWING_ONLY
                           /*!< Request for viewing on purchase */
#else
#define API_PURCHASE_VIEWING_ONLY    1
                             /*!< viewing allowed on API purchase only*/
#define PURCHASE_VIEW_REQUEST        API_PURCHASE_VIEWING_ONLY
                             /*!< Request done for purcahse viewing */
#endif
#define PURCHASE_TAPING		         2
                             /*!< Taping of purchase made */
#define START_FREE_PREVIEW  		 3
                             /*!< Allowing free review start*/
#define PURCHASE_QUERY  			 4
                             /*!< purchase of query done */
#define SEE_INDIVIDUAL_FREE_PREVIEW  START_FREE_PREVIEW
                             /*!< free review viewed */
#define PURCHASE_TAPE_REQUEST        PURCHASE_TAPING
                             /*!< request made for purcahsing tape */
/*! @} */

/********************
 *  Function Prototypes   *
 ********************/
/*! \ingroup api_ca_functions 
 * @{
 */
/******************************************************************************
 *  Function Name : APISetCaLanguage
 *
 ******************************************************************************/
/*!
 * \brief             This function is not used in other files.
 *
 * \param[]           language
 *
 *  \return           STATUS
 *
 *****************************************************************************/
STATUS APISetCaLanguage (UBYTE language);

/******************************************************************************
 *  Function Name : APIPurchaseEvent
 *
 ******************************************************************************/
/*!
 * \brief             This function is not used in other files.
 *
 * \param[]           action
 * \param[]           *purchase_info
 * \param[]           *info
 * \param[]           *fecm
 * \param[]           *osd_message
 * \param[]           *slot_num
 *
  *  \return          STATUS 
 *
 *****************************************************************************/
STATUS APIPurchaseEvent (UBYTE action, PPV_EVENT_DESCRIPTOR *purchase_info, PPV *info, UBYTE *fecm, UBYTE *osd_message, UBYTE *slot_num);

/*STATUS APINumPpvRecords (UBYTE *number_of_ppv_records);*/
/*! @} */

/*! \ingroup api_ca_defines 
 * @{
 */
#define NO_PPV_RECORDS_AVAILABLE 0xFF
            /*!< Unavailability of Pay per view(PPV) records */
/*! @} */

/********************
 *  Function Prototypes   *
 ********************/
/*! \ingroup api_ca_functions 
 * @{
 */
/******************************************************************************
 *  Function Name : APIPpvData
 *
 ******************************************************************************/
/*!
 * \brief             This function is not used in other files.
 *
 * \param[]           slot_number
 * \param[]           *data
 * \param[]           *purchase_info
 *
 *  \return           STATUS
 *
 *****************************************************************************/
STATUS APIPpvData(UBYTE slot_number, PPV_RECORD *data, PPV_EVENT_DESCRIPTOR *purchase_info);

/*! @} */

/*! \ingroup api_ca_defines 
 * @{
 */
#define SLOT_OUT_OF_RANGE  		0x01
                         /*!< Slot is not within limit bounds */
#define SLOT_SEMI_OCCUPIED    	0xAC
                         /*!< Slot is not fully occupied */
#define SLOT_EMPTY         		0x02
                          /*!< Slot is empty */
#define RECORD_NOT_AVAILABLE  	0x03
                          /*!< Unavailability of record */
#ifndef H_N2T009
#define CARD_ERROR         		0xFF
                          /*!< Error in smart card */
#else
#define API_CARD_ERROR          0xFF
                           /*!< Error in API card */
#endif
/*! @} */

/********************
 *  Function Prototypes   *
 ********************/
/*! \ingroup api_ca_functions 
 * @{
 */
/******************************************************************************
 *  Function Name : APICancelPpvRecord
 *
 ******************************************************************************/
/*!
 * \brief             This function is not used in other files.
 *
 * \param[]           slot_number
 * \param[]           ppv_id
 *
 *  \return           STATUS
 *
 *****************************************************************************/
STATUS APICancelPpvRecord(UBYTE slot_number, USHORT ppv_id);

/******************************************************************************
 *  Function Name : APIGetCardStatus
 *
 ******************************************************************************/
/*!
 * \brief             This function is not used in other files.
 *
 * \param[]           *card_status
 *
 *  \return           STATUS
 *
  *****************************************************************************/
STATUS APIGetCardStatus (UBYTE *card_status);

/******************************************************************************
 *  Function Name : APIGetUserPasswordParameter
 *
 ******************************************************************************/
/*!
  * \brief            This function is not used in other files.
 *
 * \param[]           *param_value
 *
 *  \return           STATUS
 *
  *****************************************************************************/
STATUS APIGetUserPasswordParameter(ULONG *param_value);

/******************************************************************************
 *  Function Name : APIGetUserRatingParameter
 *
 ******************************************************************************/
/*!
 * \brief             This function is not used in other files.
 *
 * \param[]           *parental_rating
 *
 *  \return           STATUS
 *
  *****************************************************************************/
STATUS APIGetUserRatingParameter(UBYTE *parental_rating);

/******************************************************************************
 *  Function Name : APIGetUserSpendingParameter
 *
 ******************************************************************************/
/*!
 * \brief             This function is not used in other files.
 *
 * \param[]           *spending_limit
 *
 *  \return           STATUS
 *
  *****************************************************************************/
STATUS APIGetUserSpendingParameter(USHORT *spending_limit);

/******************************************************************************
 *  Function Name : APISetUserPasswordParameter
 *
 ******************************************************************************/
/*!
 * \brief             This function is not used in other files.
 *
 * \param[]           param_value
 *
 *  \return           STATUS
 *
  *****************************************************************************/
STATUS APISetUserPasswordParameter(ULONG param_value);

/******************************************************************************
 *  Function Name : APISetUserRatingParameter
 *
 ******************************************************************************/
/*!
 * \brief             This function is not used in other files.
 *
 * \param[]           parental_rating
 *
 *  \return           STATUS
 *
  *****************************************************************************/
STATUS APISetUserRatingParameter(UBYTE parental_rating);

/******************************************************************************
 *  Function Name : APISetUserSpendingParameter
 *
 ******************************************************************************/
/*!
 * \brief             This function is not used in other files.
 *
 * \param[]           spending_limit
 *
 *  \return           STATUS
 *
  *****************************************************************************/
STATUS APISetUserSpendingParameter(USHORT spending_limit);

/******************************************************************************
 *  Function Name : APIGetUserCardIDParameter
 *
 ******************************************************************************/
/*!
 * \brief             To query the application profile in the STB.
 *
 * \param[]           *card_id_str
 *
 *  \return           STATUS
 *
  *****************************************************************************/
STATUS APIGetUserCardIDParameter(UBYTE *card_id_str);

/******************************************************************************
 *  Function Name : APIRequestPasswordStatus
 *
 ******************************************************************************/
/*!
 * \brief             This function is not used in other files.
 *
 * \param[]           *param_value
 *
 *  \return           STATUS
 *
  *****************************************************************************/
STATUS APIRequestPasswordStatus(UBYTE *param_value);

/******************************************************************************
 *  Function Name : APILockUserPasswordParameter
 *
 ******************************************************************************/
/*!
 * \brief             This function is not used in other files.
 *
 * \param[]           none
 *
 *  \return           STATUS
 *
  *****************************************************************************/
STATUS APILockUserPasswordParameter(void);

/******************************************************************************
 *  Function Name : APIUnlockUserPasswordParameter
 *
 ******************************************************************************/
/*!
 * \brief             This function is not used in other files.
 *
 * \param[]           none
 *
 *  \return           STATUS
 *
  *****************************************************************************/
STATUS APIUnlockUserPasswordParameter(void);

/******************************************************************************
 *  Function Name : APIVerifyPassword
 *
 ******************************************************************************/
/*!
 * \brief             This function is not used in other files.
 *
 * \param[]           param_value
 *
 *  \return           STATUS
 *
  *****************************************************************************/
STATUS APIVerifyPassword(ULONG param_value);
/*! @} */

/*! \ingroup api_ca_defines 
 * @{
 */
#define PASSWORD_INVALID      (CARD_PAIRED + 1)
/*!< @} */

/*! \ingroup api_ca_functions 
 * @{
 */
/******************************************************************************
 *  Function Name : APIOpenEmailMenu
 *
 ******************************************************************************/
/*!
 * \brief             This function is not used in other files.
 *
 * \param[]           none
 *
 *  \return           STATUS
 *
  *****************************************************************************/
STATUS APIOpenEmailMenu(void);
/*! @} */

/*! \ingroup api_ca_defines 
 * @{
 */
#define ACCESS_DENIED         !OK
             /*!< Access is denied */
/*! @} */

/********************
 *  Function Prototypes   *
 ********************/
/*! \ingroup api_ca_functions
 * @{
 */
/******************************************************************************
 *  Function Name : APICloseEmailMenu
 *
 ******************************************************************************/
/*!
 * \brief             This function is not used in other files.
 *
 * \param[]           none 
 *
 *  \return           STATUS
 *
  *****************************************************************************/
STATUS APICloseEmailMenu(void);

/******************************************************************************
 *  Function Name : APINumEmailMsg
 *
 ******************************************************************************/
/*!
 * \brief          This function is not used in other files.
 *
 * \param[]        *number_email_messages
 *
 *  \return        STATUS
 *
  *****************************************************************************/
STATUS APINumEmailMsg(UBYTE *number_email_messages);

/*! @} */

/*! \ingroup api_ca_defines
 * @{
 */
#define EMAIL_LOCKED       0
                  /*!< Email is locked */
#define EMAIL_NOT_LOCKED   1
                   /*!< Email is not locked */
/*! @} */

/*! \ingroup api_ca_typedefs
 * @{
 */
/*! \brief  EMAIL structure Information. */
typedef struct email_struct      /* CHANGED RAQUEL */
{
    USHORT  email_id;
    UBYTE   total_segments;
    UBYTE   segment;
    USHORT  date;
    UBYTE   compression;
    UBYTE   type;
    UBYTE   ca_language;
    UBYTE   email_text [40];
} EMAIL;
/*! @} */

/*! \ingroup api_ca_defines
 * @{
 */
#define sizeof_EMAIL 49
                  /*!< Email size */
#define EMAIL_SEGMENT_SIZE sizeof_EMAIL
                      /*!< Size of E-mail segment */
#define MAX_EMAIL_TEXT_LENGTH  2550
        /*!< Maximum length of Email text */ /* ADDED RAQUEL */
/*! @} */

/*! \ingroup api_ca_functions
 * @{
 */
/******************************************************************************
 *  Function Name : APIGetEmailMsg
 *
 ******************************************************************************/
/*!
 * \brief         This function is not used in other files.
 *
 * \param[]       message
 * \param[]       segment
 * \param[]       *email
 * \param[]       email_broadcast_type
 * \param[]       use_broadcast_type
 *
 *  \return       STATUS
 *
  *****************************************************************************/
STATUS APIGetEmailMsg (UBYTE message, UBYTE segment, EMAIL *email, UBYTE email_broadcast_type, BOOLEAN use_broadcast_type);
/*! @} */

/*! \ingroup api_ca_defines
 * @{
 */
#define INVALID_EMAIL_NUMBER      1 
             /*!<  Invalid Email number. Changed from 2  (Raquel) */
#define OTHER_FAILURE         	 2
             /*!< Failure due to other reason . Changed from 4  (Raquel) */
#define API_FAILURE           	 3        
                            /*!< Failure due to API */
#define USED_SEG_NUM_ZERO  		 5
                            /*!< Number of the used segment */
/*! @} */

/*! \ingroup api_ca_functions 
 * @{
 */
/******************************************************************************
 *  Function Name : APIDeleteEmailMsg
 *
 ******************************************************************************/
/*!
 * \brief          This function is not used in other files.    
 *
 * \param[]        email_id
 *
 *  \return        STATUS
 *
  *****************************************************************************/
STATUS APIDeleteEmailMsg(USHORT email_id);
/*! @} */

/*! \ingroup api_ca_defines 
 * @{
 */
#define EMAIL_UNDELETABLE     	 2  
              /*!< Email cannot be deleted . Changed from 6 (Raquel) */
/*! @} */

/*! \ingroup api_ca_functions 
 * @{
 */
/******************************************************************************
 *  Function Name : APICopySmartCard
 *
 ******************************************************************************/
/*!
 * \brief           This function is not used in other files.     
 *
 * \param[]         none
 *
 *  \return         STATUS
 *
  *****************************************************************************/
STATUS APICopySmartCard(void);
/*! @} */

/*! \ingroup api_ca_defines 
 * @{
 */
#define WRONG_CARD_NEED_NEW          4
                             /*!< Inserted card is wrong.So insert new card*/
#define WRONG_CARD_NEED_OLD          5
                             /*!< Inserted card is wrong.So insert old card*/
#define CARD_NOT_CHAINABLE           6
                             /*!< Inserted card cannot be changed */
#define INSUFFICIENT_RAM             7
                             /*!< Insufficient memory */
/*! @} */

/*! \ingroup api_ca_functions 
 * @{
 */
/******************************************************************************
 *  Function Name : APIAbortCopySmartCard
 *
 ******************************************************************************/
/*!
 * \brief           This function is not used in other files.
 *
 * \param[]         none
 *
 *  \return         STATUS
 *
  *****************************************************************************/
STATUS APIAbortCopySmartCard(void);

/******************************************************************************
 *  Function Name : APIGetCaSystemDiag
 *
 ******************************************************************************/
/*!
 * \brief          This function is not used in other files.
 *
 * \param[]        *diag_data
 * \param[]        *card_sw_version
 *
 *  \return        STATUS
 *
 *****************************************************************************/
STATUS APIGetCaSystemDiag (UBYTE *diag_data, USHORT *card_sw_version);
/*! @} */

