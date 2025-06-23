/*****************************************************************************
*  Copyright (c) 2003  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Core EPG Engine 
*  Task/Module Name    :  Interface to EPG Engine used by the package
*                         EPGEngine in the microchai Java VM
*  File Name           :  Bmail.h
*  Author              :  
*  Originated          :  26/07/01 15:14:44
*
*  Description         :  BMAIL module
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.6  $$Author:   satisha  $$Date:   Sep 04 2006 15:18:04  $
*
******************************************************************************/
#ifdef FEATURE_BMAIL
#ifndef _BMAIL_H_
#define _BMAIL_H_

/*The Type of bmail filters */
#define NO_FILTER_MASK                          (0)
#define UNREAD_BMAIL_FILTER_MASK                (1)
#define URGENT_BMAIL_FILTER_MASK                (2)
/*#define UNREAD_URGENT_BMAIL_FILTER_MASK       (4)*/
#define READ_BMAIL_FILTER_MASK                  (4)

#define BMAIL_MAX_MSG_LEN                       (2550)
#define BMAIL_MIN_MSG_LEN                       (8)

#define BMAIL_TOOBIG                            (1)
#define BMAIL_NOTFOUND                          (2)

#define BMAIL_SEG_LEN                           (40)        /* Defined in document NDT008 - Verifier/decoder i/f */
#define BMAIL_EOMP                              (0x10)
#define BMAIL_EOH                               (0x11)
#define BMAIL_SPECIAL_DB_PRE                    (0xE1)
#define NUMBER_OF_BMAIL_SLOTS                   (8)
/* local macros */
#define  BMAIL_TYPE_UNICODE_MASK                (0x10)

#define _in_
#define _out_
#define _in_out_

#define HEADER                                  (1)
#define BODY                                    (2)

#define INVALID_BMAIL_CHARATER_SET  (0xff) 

/*
 * This macro represent number of retries
 * [i.e. default retries value to be used to start the Bmail timer,]if bmail data base lock fails.
 * Some time it is possible that APICaEmailLockDB() can fails because
 * of some processing. On such case we should re call APICaEmailLockDB() with some delay with some retries.
 */
#define BMAIL_DB_LOCK_RETRIES                        (7)
#define BMAIL_DB_LOCK_RETRY_TIMER_DELAY   (1200) /*Time in milli seconds*/
/*
 * Number of pending action is caluculated based on 
 * number of bmail slot * number of pending action supported. 
 * For example 8[NUMBER_OF_BMAIL_SLOTS] *2[mark as read,delete]
 */
#define NUMBER_OF_BMAIL_PENDING_ACTION  (16)

typedef enum _BMAIL_STATUS_CHANGE
{
    BMAIL_STATUS_NO_CHANGE        = 0,
    BMAIL_STATUS_NEW              = 1,
    BMAIL_STATUS_DELETE           = 2,
    BMAIL_STATUS_READ             = 3,
    BMAIL_STATUS_CHANGED          = 4
}BMAIL_STATUS_CHANGE;

typedef struct _BMAIL_STATUS_IMPL
{
    USHORT Total_Num_Bmails;
    USHORT Num_Unread_Bmails;
    USHORT Num_Unread_Urgent_Bmails;
}BMAIL_STATUS_IMPL;

typedef struct _BMAIL
{
    USHORT  bmail_id;
    ULONG   transmission_date;
    ULONG   expiration_date;
    USHORT  destination1;
    USHORT  destination2;
    USHORT  is_unicode;
    USHORT  is_read;
    USHORT  is_deleteable;
    USHORT  is_urgent;
}BMAIL;

typedef struct
{
    USHORT bmail_id;
    UBYTE* bmail_header;
    UBYTE* bmail_body;
    UBYTE  bmail_header_character_set;
    UBYTE  bmail_body_character_set;
    /*USHORT bmail_header_len;*/
    /*ULONG  bmail_body_len;*/
}APPLICATION_BMAIL_MSG_TEXT;

/* CSCuy03090 - [CR]  Incorrect Dynamic OSD message for Prepaid Recharge Notification
* Added new destination enum for Z location to handle Dynamic OSD BMail required by
* Sky Mexico project to display prepaid recharge  alert extended text to subscribers.
* Also, mentioned Y destination enum definition explicitly as it was used for Prepaid BMail
* for Sky Mexico project.
*/
typedef enum _DESTINATION_ID 
{
    
    EID_NULL =0,
    /*  email items. these get automatic handling in VLISTS. */
    EID_FIRST                   = 'A',
    EID_WHATSNEW_TOP            = 'B',
    EID_WHATSNEW_BOTTOM         = 'C',
    EID_WHATSNEW_NEW_SERVICES   = 'D',
    EID_WHATSNEW_COMING_SOON    = 'E',
    EID_WHATSNEW_MARKETING      = 'F',
    EID_SCHEDULE_TITLE          = 'G',
    EID_ACCOUNT_STATUS          = 'H',
    EID_SPARE_1                 = 'I', /* Not currently used by any N3 client */
    EID_HELP_TELEPHONE_NUMBERS  = 'J',
    EID_HELP_TOP                = 'K',
    EID_HELP_BOTTOM             = 'L',
    EID_URGENT                  = 'M',
    EID_PROGRAMS_TOP            = 'N',
    EID_PROGRAMS_BOTTOM         = 'O',
    EID_CHANNELS_TOP            = 'P',
    EID_CHANNELS_BOTTOM         = 'Q',
    EID_PERSONAL_TOP            = 'R',
    EID_PERSONAL_BOTTOM         = 'S',
    EID_SYSTEMSETUP_TOP         = 'T',
    EID_SYSTEMSETUP_BOTTOM      = 'U',
    EID_SPARE_2                 = 'V', /* Not currently used by any N3 client */
    EID_INTERACTIVE_TOP         = 'W',
    EID_INTERACTIVE_BOTTOM      = 'X',
    EID_PREPAID_BMAIL           = 'Y',
    EID_PREPAID_OSD_BMAIL       = 'Z',
    EID_LAST
    
} DESTINATION_ID;


#define DESTINATION_ID_SIZE  (EID_LAST - EID_FIRST+1)

typedef void(*BmailStatusHandler)(UBYTE bmail_status);

/*********************External Functions exposed*****************************/

/*******************************************************************************
 *
 *  Function Name :ENGAPIBmailRegisterBmailStatusHandler ()
 *  Description   :Registers the handler to fire event to java application
                  :
 *  Parameters    :
    IN            :handler
                  : 
 *  Changes       :
 *  Returns       :OK on successful completion.
                  :ERROR otherwise
 *                :
 ******************************************************************************/

void
    ENGAPIBmailRegisterBmailStatusHandler(_in_ BmailStatusHandler handler);

/*******************************************************************************
 *
 *  Function Name :ENGAPIBmailGetMsg()
 *  Description   :Gives the header & body part of the B-mail with the given BmailId
                  :from the static structure if the BmailID matches otherwise calls 
                  :a function to fill in the static structure with the new contents
                  :
 *  Parameters    :
    IN            :bmail_id
                  :tag

    OUT           :

 *  Changes       :
 *  Returns       :Depending upon the tag, Header or Body will be returned on successful completion.
                  :NULL otherwise
 *                :
 ******************************************************************************/

UBYTE* 
    ENGAPIBmailGetMsg(_in_ USHORT BmailID, _in_ UBYTE tag);

/*******************************************************************************
 *
 *  Function Name :ENGAPIBmailGetCurrentBmailStatus()
 *  Description   :Gives the structural presentation of b-mail status
                  :
 *  Parameters    :
    IN            :

    OUT           :bmail_status   

 *  Changes       :  
 *  Returns       :OK on successful completion.
                  :ERROR otherwise
 *                :
 ******************************************************************************/

STATUS
    ENGAPIBmailGetCurrentBmailStatus(_out_ BMAIL_STATUS_IMPL *bmail_status);

/*******************************************************************************
 *
 *  Function Name :ENGAPIBmailDeleteBmail ()
 *  Description   :Deletes the bmail 
                  :
 *  Parameters    :
    IN            :bmail_id , is_lock_required :-False indicate lock is being performed by caller.
    OUT           :  
 *  Changes       :
 *  Returns       :OK on successful completion.
                  :ERROR otherwise
 *                :
 ******************************************************************************/
/********************************************************************************
NOTE:When an attempt to delete a bmail is made, both the API's 
     APICaEmailLockDB() and  APICaEmailUnlockDB() are  not called. If any problem
     arises on the box because of this , these API's may be given a try.
**********************************************************************************/

STATUS ENGAPIBmailDeleteBmail(_in_ USHORT BmailID, _in_ BOOLEAN is_lock_required);


/*******************************************************************************
 *
 *  Function Name :ENGAPIBmailMarkBmailAsRead 
                  :
 *  Parameters    :
    IN            :bmail_id,is_lock_required :-False indicate lock is being performed by caller.
                  : 
 *  Changes       :
 *  Returns       :OK on successful completion.
                  :ERROR otherwise
 *                :
 ******************************************************************************/
/*********************************************************************************
NOTE:When an attempt to mark a bmail as read is made, both the API's 
     APICaEmailLockDB() and  APICaEmailUnlockDB() are  not called. If any problem
     arises on the box because of this, these API's may be given a try.
**********************************************************************************/

STATUS ENGAPIBmailMarkBmailAsRead(_in_ USHORT BmailID, _in_ BOOLEAN is_lock_required);

/*******************************************************************************
 *
 *  Function Name :ENGAPIBmailCreateBmailList()
 *  Description   :Creates the B-Mail List and gives the bmail list length
                  :
 *  Parameters    :
    IN            :filter
                  :destArray
                  :destArrayLen

    OUT           :bmailIdListLen   

 *  Changes       :  
 *  Returns       :OK on successful completion.
                  :ERROR otherwise
 *                :
 ******************************************************************************/

STATUS
    ENGAPIBmailCreateBmailList(_in_ USHORT filter, _in_ USHORT *destArray, _in_ USHORT slotMask, 
                               _in_ USHORT destArrayLen, _out_ USHORT *bmailIdListLen);


/*******************************************************************************
 *
 *  Function Name :ENGAPIBmailGetBmail()
 *  Description   :Gives the B-Mail object as a structure
                  :
 *  Parameters    :
    IN            :

    OUT           :bmail   

 *  Changes       :  
 *  Returns       :OK on successful completion.
                  :ERROR otherwise
 *                :
 ******************************************************************************/

STATUS
    ENGAPIBmailGetBmail(_in_out_ BMAIL *bmail);

/*******************************************************************************
 *
 *  Function Name :ENGAPIBmailGetBmailIdList()
 *  Description   :Creates and gives the list of b-mail ids
                  :
 *  Parameters    :
    IN            :

    OUT           :ids   

 *  Changes       :  
 *  Returns       :OK on successful completion.
                  :ERROR otherwise
 *                :
 ******************************************************************************/

STATUS
    ENGAPIBmailGetBmailIdList(_out_ USHORT **ids);


/*******************************************************************************
 *
 *  Function Name :ENGAPIBmailCanBmailBeShownOnChannelNum ()
 *  Description   :This function checks if the given Bmail can be shown on the 
 *                :given pseudoChannelNum.This function is specifically written 
 *                :for Promo-bmails.If the bmail is not a Promo-bmail 
 *                :this function returns true 
 *  Parameters    :
 *   IN           :bmail_id
 *                :USHORT pseudoChannelNum
 *   OUT          :   
 *  
 *  Returns       :TRUE if the bmail, which may be a promo_bmail can be shown on the
 *                :given channel number
 *                :FALSE otherwise
 *                :
 ******************************************************************************/

BOOLEAN
    ENGAPIBmailCanBmailBeShownOnChannelNum(_in_ USHORT BmailID ,_in_ USHORT pseudoChannelNum);

/*******************************************************************************
 *
 *  Function Name : ENGAPIBmailCanBmailBeShownOnService
 *  Description   : This function checks if the given Bmail can be shown on the 
 *                : given service locator.This function is specifically written 
 *                : for Promo-bmails.If the bmail is not a Promo-bmail 
 *                : this function returns true
 *                  
 *
 *  Arguments     : IN  : BmailID
                          locator
                  : OUT : 
 *  Modifies      : None
 *  Returns       : TRUE if successful, FALSE otherwise.
 *    
 ******************************************************************************/

BOOLEAN
    ENGAPIBmailCanBmailBeShownOnService(_in_ USHORT BmailID ,_in_ LOCATOR locator);

/*******************************************************************************
 *
 *  Function Name : ENGAPIBmailGetRawDataText
 *  Description   :Gives the text as a raw data of the B-mail with the given BmailId
                  :from the static structure if the BmailID matches otherwise calls 
                  :a function to fill in the static structure with the new contents
 *                  
 *  Arguments     : IN  : BmailID
                          UBYTE* msg
                  : OUT : 
 *  Modifies      : None
 *  Returns       : Byte array
 *    
 ******************************************************************************/

STATUS
    ENGAPIBmailGetRawDataText(_in_ USHORT BmailID, _out_ UBYTE* msg);

/****************Functions Internal To AppEngine ******************************/

/****************************************************************************************/
/* Function: BMAIL_InitGlobals																*/
/*																						*/
/* Description: Function To Initialize Unitialized global variables 									*/
/*			   																			*/
/* Returns: 																				*/
/*																						*/
/*Parameters: 																			*/
/*			 																			*/
/*****************************************************************************************/
void BMAIL_InitGlobals(void);

/*******************************************************************************
 *
 *  Function Name :BMAIL_Init ()
 *  Description   :Initialises  the EPG B-mail record database in EPG Engine
                  :
 *  Parameters    :
    IN            :
                  : 
 *  Changes       :
 *  Returns       :OK on successful completion.
                  :ERROR otherwise
 *                :
 ******************************************************************************/

STATUS
    BMAIL_Init(void);

/*******************************************************************************
 *
 *  Function Name :BMAIL_Handler ()
 *  Description   :Handler for B-mail events
                  :
 *  Parameters    :
    IN            :ULONG event, void* payload
    OUT           : 

 *  Changes       : 
 *  Returns       :OK on successful completion.
                  :ERROR otherwise
 *                :
 ******************************************************************************/

STATUS
    BMAIL_Handler(_in_ ULONG event, _in_ void* payload);

/**************************************************************************/
/* Function: BMAIL_HandlePassiveStandby                                   */
/*                                                                        */
/* Description: Function to reset and re-initialize the BMAIL module      */
/*              data on entering to and resuming from passive standby     */
/*              suspend mode.                                             */
/*                                                                        */
/* Returns: returns OK if success, else ERROR on failure                  */
/*                      :                                                 */
/* Parameters:  _in_ OPERATING_MODES stb operating mode                   */
/**************************************************************************/
STATUS BMAIL_HandlePassiveStandby(_in_ OPERATING_MODES mode);

/*******************************************************************************
 *
 *  Function Name :ENGAPIBmailGetCharacterSet 
 *  Description   : gives the Bmail Character set type on the basis of tag value.Tag value can be Header or body.
                  :
 *  Parameters    :
    IN            : BMAIL_ID and TAG.	
    OUT           : UBYTE 

 *  Changes       : 
 *  Returns       :Character Set  on successful completion.
                  :otherwise INVALID_BMAIL_CHARATER_SET
 *                :
 ******************************************************************************/

UBYTE 
	ENGAPIBmailGetCharacterSet(_in_ USHORT BmailID, _in_ UBYTE tag);

/*******************************************************************************
 *
 *  Function Name :ENGAPIBmailGetBmailData
 *  Description   : gives the all Bmail data.
                  :
 *  Parameters    :
    IN            : idx.
    OUT           : BMAIL
    OUT           : APPLICATION_BMAIL_MSG_TEXT

 *  Changes       :
 *  Returns       :Bmail data  on successful completion.
                  :otherwise INVALID_BMAIL_CHARATER_SET
 *                :
 ******************************************************************************/

STATUS
    ENGAPIBmailGetBmailData(USHORT idx, BMAIL *bmail, APPLICATION_BMAIL_MSG_TEXT *bmail_info);


#endif /*_BMAIL_H_*/
#endif /* FEATURE_BMAIL */

