/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : Companion Device
*  Task/Module Name  : Scheduled Recording Service(SRS)
*  File Name         : api_srs.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This contains the declaration of the interfaces of UMS_SRS_DM.
*                      This should be included by components interacting with UMS_SRS_DM
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/


/*! \brief Following are the action descriptor tags and the action descriptor formats.
  These descriptors will be formed by UMS_SRS_DM in the specified format and
  will be posted to Engine for performing the relevant actions*/

#define SRS_ACTION_BOOK_BY_SCHED            0x0001

/*! \brief Book by schedule descriptor format*/
/***************************************
Action_id(SRS_ACTION_BOOK_BY_SCHED)	            2 Bytes
Length	                                        2 Bytes
Private_data(To be returned in Action Reply)	4 Bytes
Event_id	                                    2 Bytes
Service_id	                                    2 Bytes
Transport_id	                                2 Bytes
Original_network_id	                            2 Bytes
Booking_type	                                2 bits
Reserved	                                    6 bits
****************************************/

#define SRS_ACTION_BOOK_BY_TIME             0x0002

/*! \brief Book by time descriptor format*/
/***************************************
Action(SRS_ACTION_BOOK_BY_TIME)	                2 Bytes
Length	                                        2 Bytes
Private_data(To be returned in Action Reply)	4 Bytes
Service_id	                                    2 Bytes
Transport_id	                                2 Bytes
Original_network_id	                            2 Bytes
Booking_type	                                2 bits
Reserved	                                    2 bits
Booking Frequency	                            4 bits
Days	                                        1 Byte
Start Date_and_time (POSIX format)	            4 Bytes
Duration (In seconds)	                        4 Bytes
Max num recordings	                            4 Byte
Active period start time (POSIX Format)	        4 Bytes
Active period end time (POSIX Format)	        4 Bytes
Title_length	                                1 Byte
Title	Title_length_bytes                      (max 64 bytes)
***************************************/
/********Days field values in the above descriptor********/
#define DAY_UNDEF   0x00u
#define DAY_MON     0x01u
#define DAY_TUE     0x02u
#define DAY_WED     0x04u
#define DAY_THU     0x08u
#define DAY_FRI     0x10u
#define DAY_SAT     0x20u
#define DAY_SUN     0x40u
/***************************************/

#define SRS_ACTION_BOOK_REVIEW_BUFFER       0x0003

/*! \brief Book by review buffer descriptor format*/
/***************************************
Action (SRS_ACTION_BOOK_REVIEW_BUFFER)	        2 Bytes
Length	                                        2 Bytes
Private_data(To be returned in Action Reply)	4 Bytes
Event_id	                                    2 Bytes
Service_id	                                    2 Bytes
Transport_id	                                2 Bytes
Original_network_id	                            2 Bytes
***************************************/

#define SRS_ACTION_BOOK_PDL_EVENT           0x0004

/*! \brief Book PDL event descriptor format*/
/***************************************
Action(SRS_ACTION_BOOK_PDL_EVENT)	            2 Bytes
Length	                                        2 Bytes
Private_data(To be returned in Action Reply)	4 Bytes
Asset_ID	                                    4 Bytes
Catalogue_ID	                                4 Bytes
***************************************/

#define SRS_ACTION_BOOK_SERIES              0x0005

/*! \brief Book series descriptor format*/
/***************************************
Action(SRS_ACTION_BOOK_SERIES)	                2 Bytes
Length	                                        2 Bytes
Private_data(To be returned in Action Reply)	4 Bytes
Series_id	                                    4 bytes
Booking_id (existing booking_id to be           4 bytes
converted to series)
Max num recordings                              4 bytes
Active period start time(POSIX                  4 bytes
Active period end time(POSIX                    4 bytes
***************************************/

#define SRS_ACTION_REMOVE_BOOKING           0x0006

/*! \brief Remove Booking descriptor format*/
/***************************************
Action (SRS_ACTION_REMOVE_BOOKING)	            2 Bytes
Length	                                        2 Bytes
Private_data(To be returned in Action Reply)	4 Bytes
Booking_id	                                    4 Bytes
***************************************/

#define SRS_ACTION_UNSUBSCRIBE_SERIES       0x0007

/*! \brief Unsubscribe series descriptor format*/
/***************************************
Action (SRS_ACTION_UNSUBSCRIBE_SERIES)	        2 Bytes
Length	                                        2 Bytes
Private_data(To be returned in Action Reply)	4 Bytes
Signup_id	                                    4 Bytes
Keep_recordings	                                1 bit
Reserved	                                    7 bits
***************************************/

#define SRS_ACTION_STOP_AND_SAVE            0x0008

/*! \brief Stop and save descriptor format*/
/***************************************
Action (SRS_ACTION_STOP_AND_SAVE)	            2 Bytes
Length	                                        2 Bytes
Private_data	                                4 Bytes
Booking_id	                                    4 Bytes
***************************************/

#define SRS_ACTION_RESUME_RECORDING         0x0009

/*! \brief Resume Recording descriptor format*/
/***************************************
Action (SRS_ACTION_RESUME_RECORDING)	        2 Bytes
Length	                                        2 Bytes
Private_data(To be returned in Action Reply)	4 Bytes
Booking_id	                                    4 Bytes
***************************************/

#define SRS_ACTION_UNLINK_BOOKING           0x000A

/*! \brief Unlink Booking descriptor format*/
/***************************************
Action (SRS_ACTION_UNLINK_BOOKING)	            2 Bytes
Length	                                        2 Bytes
Private_data(To be returned in Action Reply)	4 Bytes
Booking_id	                                    4 Bytes
***************************************/

#define SRS_ACTION_GET_SIGNUP_IDS           0x000B

/*! \brief Get Signup Ids descriptor format*/
/***************************************
Action (SRS_ACTION_GET_SIGNUP_IDS)	            2 Bytes
Length	                                        2 Bytes
Private_data(To be returned in reply)	        4 Bytes
Sigup_type	                                    1 Byte
***************************************/

#define SRS_ACTION_GET_SIGNUP_DETAILS       0x000C

/*! \brief Get signup details descriptor format*/
/***************************************
Action (SRS_ACTION_GET_SIGNUP_DETAILS)	        2 Bytes
Length	                                        2 Bytes
Private_data(To be returned in reply)	        4 Bytes
Signup_id	                                    4 Bytes
***************************************/

#define SRS_ACTION_GET_BOOKINGS_IN_SIGNUP   0x000D

/*CQ1744146*/
/*! \brief Confirm purchase descriptor format*/
/***************************************
Action (SRS_ACTION_CONFIRM_PDL_PURCHASE         2 Bytes
Length                                          2 Bytes
Private_data(To be returned in reply)           4 Bytes
Booking_id                                      4 Bytes
FECM                                            4 Bytes
***************************************/
#define SRS_ACTION_CONFIRM_PDL_PURCHASE   0x000E

/*! \brief Get Bookings in Signup descriptor format*/
/***************************************
Action (SRS_ACTION_GET_BOOKINGS_IN_SIGNUP)	    2 Bytes
Length	                                        2 Bytes
Private_data(To be returned in reply)	        4 Bytes
Signup_id	                                    4 Bytes
***************************************/

/*! \brief Following are the descriptor tags and the descriptor formats sent from Engine.
  These descriptors will be formed by Engine in the specified format and
  will be posted to UMS_SRS_DM in reply of performing the relevant actions*/

/*! \brief This will be passed in reply of the following actions
    SRS_ACTION_BOOK_BY_SCHED
    SRS_ACTION_BOOK_BY_TIME
    SRS_ACTION_BOOK_REVIEW_BUFFER
    SRS_ACTION_BOOK_PDL_EVENT
    SRS_ACTION_BOOK_SERIES
    SRS_ACTION_REMOVE_BOOKING
    SRS_ACTION_UNSUBSCRIBE_SERIES
    SRS_ACTION_STOP_AND_SAVE
    SRS_ACTION_RESUME_RECORDING
    SRS_ACTION_UNLINK_BOOKING

These will be put as 'Requested_action' in the below descriptor
based on the reply for that specific action
******************************************************/
#define SRS_ACTION_REPLY                    0x0001
/*********Action Reply descriptor***********
Action (SRS_ACTION_REPLY)	                    2 Bytes
Length	                                        2 Bytes
Private_data(copied from action descriptor)	    4 Bytes
Requested_action	                            2 Bytes
Status (or) error_code	                        1 Byte
If(status == OK) Booking_id or signup_id	    4 Bytes
*************************************/

#define SRS_ACTION_REPLY_SIGNUPS            0x0002
/******Reply signup list descriptor************
Action (SRS_ACTION_REPLY_SIGNUPS)	            2 Bytes
Length	                                        2 Bytes
Private_data(from SRS_ACTION_GET_SIGNUP_IDS)	4 Bytes
Status or Error Code	                        1 Byte
Num_Signup_ids	                                2 Bytes
For(i=0;i<num_signup_ids;i++)
{
    Signup_id	                                4 Bytes
}
**********************************************/

#define SRS_ACTION_REPLY_SIGNUP_DETAILS     0x0003
/******Reply signup info descriptor************
Action (SRS_ACTION_REPLY_SIGNUP_DETAILS)	    2 Bytes
Length	                                        2 Bytes
Private_data(From SRS_ACTION_GET_SIGNUP_DETAILS)4 Bytes
Status or Error Code	                        1 Byte
Signup_id	                                    4 Bytes
Signup_type                                     1 Byte
if(signup_type == Series)
{
     Series_id                                  4 Bytes
     Reserved                                   8 Bytes
}
else if(signup_type == Push)
{
     Push_id                                    4 Bytes
     Reserved                                   8 Bytes
}
else if(signup_type == Time based recording)
{
     Original_network_id                        2 Bytes
     Transport_stream_id                        2 Bytes
     Service_id                                 2 Bytes
     Reserved                                   8 Bytes
}

Signup frequency	                            1 Byte
Max num recordings                              4 Bytes
Active period start time (POSIX Format)         4 Bytes
Active period end time (POSIX Format)           4 Bytes
Signup_state                                    1 Byte
Abnormal_bookings_exist                         1 Byte
Num_bookings                                    4 Bytes
Title_length	                                2 Bytes
Title	                                        Title_length bytes
**********************************************/

#define SRS_ACTION_REPLY_BOOKINGS_IN_SIGNUP 0x0004
/******Reply bookings in signup descriptor************
Action (SRS_ACTION_REPLY_BOOKINGS_IN_SIGNUP)	    2 Bytes
Length	                                            2 Bytes
Private_data(From SRS_ACTION_GET_BOOKINGS_IN_SIGNUP)4 Bytes
Status or Error Code	                            1 Byte
Signup_id	                                        4 Bytes
Num_bookings	                                    4 Bytes
For(i=0; i<Num_bookings; i++)
{
    Booking_id	                                    4 Bytes
}
******************************************************/

/*! \brief Error/Status codes possible in the above descriptor */
#define SRS_STATUS_OK                           (0)   /*Action successful*/
#define SRS_ERR_CODE_BOOKING_FAILED	            (1)   /*Booking failed because of an unknown error*/
#define SRS_ERR_CODE_INVALID_REQUEST	        (2)   /*Invalid input data for booking*/
#define SRS_ERR_CODE_CONFLICT_EXISTS	        (3)   /*Booking conflicts with an existing booking*/
#define SRS_ERR_CODE_NO_DISK_CONNECTED	        (4)   /*No Hard Disk connected (DVR Lite)*/
#define SRS_ERR_CODE_DISK_FULL	                (5)   /*Hard Disk full*/
#define SRS_ERR_CODE_DISK_ERROR	                (6)   /*Hard Disk Error*/
#define SRS_ERR_CODE_MAX_BOOKINGS_REACHED       (7)   /*Maximum number of booking reached*/
#define SRS_ERR_CODE_MAX_SIGNUPS_REACHED	    (8)   /*Maximum number of signups reached*/
#define SRS_ERR_CODE_NO_SUCH_BOOKING	        (9)   /*Booking ID given in action request invalid*/
#define SRS_ERR_CODE_NO_SUCH_RECORDING	        (10)  /*Signup ID given in action request invalid*/
#define SRS_ERR_CODE_NO_SIGNUPS                 (11)  /*No Signups found*/
#define SRS_ERR_CODE_NO_SUCH_SIGNUP             (12)  /*Signup Id queried doesn't exist*/
#define SRS_ERR_CODE_NO_BOOKINGS_IN_SIGNUP      (13)  /*Signup ID specified doen't contain any bookings*/
#define SRS_ERR_CODE_ACTION_FAILED              (14)  /*If there is an error occurred in engine during processing the requested action */
#define SRS_ERR_CODE_FECM_VALIDATION_ERROR      (15)  /*FECM validation error when confirming a PDL purchase*/
#define SRS_ERR_CODE_CA_ERROR                   (16)  /*CA error*/
#define SRS_ERR_CODE_PURCHASE_IN_PROGRESS       (17)  /* Purchase is in progress*/
#define SRS_ERR_CODE_FTA_SCAN_IN_PROGRESS       (18)  /* FTA scan in progress*/
#define SRS_ERR_CODE_SESSION_EXPIRED            (19)  /* Purchase timeout after a minute of temp booking creation*/
#define SRS_ERR_CODE_PURCHASE_REQUIRED          (20)  /* Booking failed as purchase required */
#define SRS_ERR_CODE_TEMP_BOOKING_FOR_PURCHASE  (21)  /* Temporary booking of a PDL asset made*/
#define SRS_ERR_CODE_CARD_NOT_INSERTED          (22)  /* Card not inserted*/
#define SRS_ERR_CODE_INVALID_SUBSCRIPTION       (23)  /* invalid subscription*/
#define SRS_ERR_CODE_NETWORK_ERROR              (24)  /* Network error*/
#define SRS_ERR_CODE_DOWNLOAD_FAILED            (25)  /* Download failed*/
#define SRS_ERR_CODE_PURCHASE_FAILED            (26) /* purchase failed */
#define SRS_ERR_CODE_INVALID_LOCATOR            (27) /* invalid locator*/
#define SRS_ERR_CODE_NO_PDL_SUBSCRIPTION        (28) /* No PDL subscription*/
#define SRS_ERR_CODE_INVALID_INPUT_VALUE        (29) /* Value of input param incorrect*/
#define SRS_ERR_CODE_ITEM_CURRENTLY_PLAYING     (30) /* Item is currently being played and so cannot be deleted.*/
#define SRS_ERR_CODE_PURCHASE_FAILED_INSUFFICIENT_CREDIT   (31) /* Purchase failed due to insufficient credit in the card*/
#define SRS_ERR_CODE_PURCHASE_FAILED_CARD_ERROR (32) /* Purchase failed due to card error*/
#define SRS_ERR_CODE_CANNOT_PROCESS_OFFER_CARD_ERROR (33)  /* Cannot process offer of a PDL asset due to card error */
#define SRS_ERR_CODE_PURCHASE_FAILED_PPV_SLOTS_FULL (34) /* Purchase failed  as slots on card are full*/
#define SRS_ERR_CODE_ACTIVE_RECORD_TASK         (35) /* Active record task*/

#define SRS_NOTIFY_SIGNUPS_ADDED		0x0001
/*******Notify Signup Added Descriptor***************
Tag(SRS_NOTIFY_SIGNUPS_ADDED)	        2 Bytes
Length	                                2 Bytes
num_signups	                            2 Bytes
For (i=0; i< num_signups; i++)
{
    Signup_ID	                        4 Bytes
    Signup_type                         1 Byte
}
*****************************************************/

#define SRS_NOTIFY_SIGNUPS_REMOVED	    0x0002
/*******Notify Signup Removed Descriptor*************
Tag(SRS_NOTIFY_SIGNUPS_REMOVED)	        2 Bytes
Length	                                2 Bytes
num_signups	                            2 Bytes
For (i=0; i< num_signups; i++)
{
    Signup_id	                        4 Bytes
}
*****************************************************/

#define SRS_NOTIFY_SIGNUPS_MODIFIED	0x0003
/*******Notify Signup Modified Descriptor***********
Tag(SRS_NOTIFY_SIGNUPS_MODIFIED)	    2 Bytes
Length	                                2 Bytes
Num_signups 	                        2 Bytes
For (i=0; i< num_signups; i++)
    Signup_ID	                        4 Bytes
****************************************************/


/*! \brief This is used in unsubscribe series descriptor to indicate
  whether to keep/delete the recordings made for the series*/
typedef enum _RECORDING_RETAIN_TYPE_
{
    KEEP_RECORDING,
    REMOVE_RECORDING
}RECORDING_RETAIN_TYPE;

/*! \brief This is used to specify the type of booking.
  Used for book by schedule and time*/
typedef enum _BOOKING_TYPE_
{
    BOOK_FOR_REMINDER,
    BOOK_FOR_RECORD
}BOOKING_TYPE;


/*! \brief This is used to specify the booking frequency
  Used for book by schedule and time*/
typedef enum _BOOKING_FREQUENCY_
{
    BOOKING_FREQ_INVALID,
    BOOKING_FREQ_ONCE,
    BOOKING_FREQ_DAILY,
    BOOKING_FREQ_WEEKLY,
    BOOKING_FREQ_ANNUALLY,
    BOOKING_FREQ_MON_FRI,
    BOOKING_FREQ_SAT_SUN,
    BOOKING_FREQ_SUN_THU
}BOOKING_FREQUENCY;


/*! \brief sign up states(schedule states)*/
typedef enum _SIGNUP_STATE
{
    SIGNUP_ACTIVE,
    SIGNUP_COMPLETED,
    SIGNUP_ERROR
}SIGNUP_STATE;

/*! \brief This is used to specify the type of series
  while fetching the signup ids of a particular type of series*/
typedef enum _SIGNUP_TYPE_
{
    SIGNUP_TYPE_ALL,
    SIGNUP_TYPE_SERIES,
    SIGNUP_TYPE_TBR,
    SIGNUP_TYPE_PUSH
}SIGNUP_TYPE;

/*! \brief This is the payload structure used to pass desc detals to Engine*/
typedef struct pl_srs_action_request
{
	UBYTE *desc_buffer;
}PL_UMS_SRS_ACTION_REQUEST;


/*! \brief API declarations to be called by Engine*/
/***********************************************************************************
 *  Function Name : APIUmsSrsSendActionReply
 *  Description   : This should be invoked whenever an action is processed by Engine
 *                  to notify the results of the action to UMS_SRS_DM.
 *  Parameters    : [in] desc => This contains the descriptor containing the result
 *  Changes       :
 *  Returns       : OK => Results successfully handled
 *                  NOT_OK => Failed to handle the result(Desc in wrong format)
 *                  ILLEGAL_PARAMETER => Parameter passed is invalid (Desc passed is NULL)
 ***********************************************************************************/
STATUS APIUmsSrsSendActionReply(UBYTE* desc);

/*************************************************************************************
 *  Function Name : APIUmsSrsNotify
 *  Description   : This should be invoked whenever there is a modification in the
 *                  signups. Modification includes Adding/Removing/Modifying a signup
 *  Parameters    : [in] desc => This contains the descriptor containing the modifed
 *                  signup details
 *  Changes       :
 *  Returns       : OK => Results successfully handled
 *                  NOT_OK => Failed to handle the result
 *                  ILLEGAL_PARAMETER => Parameter passed is invalid
 *************************************************************************************/
STATUS APIUmsSrsNotify(UBYTE *desc);


