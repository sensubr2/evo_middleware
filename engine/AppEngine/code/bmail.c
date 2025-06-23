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
*  Task/Module Name    :  BMail Module                                        *
*  File Name           :  Bmail.c                                             *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG Utilities                *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.13  $$Author:   barathirajab  $$Date:   Jun 06 2007 14:47:38  $ *
*                                                                             *
******************************************************************************/

#include "type.h"

#ifdef FEATURE_BMAIL
#include "string.h"
#include "device.h"

#include "xtv1_037.h"

#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apigui.h"
#include "apimodem.h"
#include "apiofs.h"
#include "apiprov.h"
#include "appmgr.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apidld.h"
#include "api_ffs.h"
#include "locator.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine */
#include "appbase.h"
#include "states.h"
#include "dvbsim.h"
#include "bmail.h"
#include "transportstream.h"
#include "networksearch.h"
#include "stream.h"
#include "system.h"
#include "remotebook.h"
#include "streamstate.h"
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"
#ifdef FEATURE_PROMO_EX_SUPPORT
#include "promoinfo.h"
#endif
#ifdef FEATURE_AMS
#include "amsdata.h"
#endif

/* For Logger */
#include "applog.h"

/* generalizing the debug macro for this file */
#if (defined _DEBUG  || defined WIN32)
         #define EPGE_DBG(params)  EPGE_BMAIL_DBG(params)
#else
    #define EPGE_DBG(params)

#endif

extern UBYTE determineUnicodePageEx(UBYTE *string);


#define min(a,b)            (((a) < (b)) ? (a) : (b))

#define INVALID_BMAIL_ID            0xffff

/* Promo Bmail takes these extra bytes-> 1(ControlByte) + 2(start_log_ch) + 2(end_log_ch)+ 1(num_spec_ch)*/
#define PROMO_BMAIL_BYTES                   (1+2+2+1)

#define INCL_RANGE                   (0xC0)
#define EXCL_RANGE                   (0x40)

#ifdef FEATURE_AMS
#define POST_AMS_BMAIL_DATA(action_id,bmail_id, is_urgent, dest_1, dest_2) \
        Bmail_PostAMSBmailData(action_id,bmail_id, is_urgent, dest_1, dest_2);
#else
#define POST_AMS_BMAIL_DATA(action_id,bmail_id, is_urgent, dest_1, dest_2)
#endif

/* Internal Structure definition */
typedef struct
{
    USHORT  bmail_id;                 /* TOTAL 11 variables */
    ULONG   total_text_length;
    ULONG   expirationDate;
    ULONG   transmissionDate;
    UBYTE   destination_1;
    UBYTE   destination_2;
    UBYTE   slot;
    BOOLEAN urgent;                     /*5 BOOLEAN*/
    BOOLEAN unread;
    BOOLEAN deleteable;
    BOOLEAN unicode;
    BOOLEAN inuse;
}APPLICATION_BMAIL_RECORD;

typedef struct
{
    APPLICATION_BMAIL_RECORD bmail_record[NUMBER_OF_BMAIL_SLOTS] ;
    USHORT num_urgent_bmails ;
    USHORT num_unread_urgent_bmails ;
    USHORT num_unread_bmails;
    USHORT total_num_bmails;
}BMAIL_LIST;

typedef enum _BMAIL_PENDING_ACTION
{
    PENDING_ACTION_NONE = 0 ,
    PENDING_ACTION_MARK_AS_READ = 1,
    PENDING_ACTION_MAIL_DELETE = 2
}BMAIL_PENDING_ACTION;

typedef struct _BMAIL_ACTION_INFO
{
    USHORT bmail_id;
    BMAIL_PENDING_ACTION op_code;
}BMAIL_ACTION_INFO;

/* Static declaration section */

/*Cache the payload*/
static PL_CA_EMAIL_STATUS f_ca_mail_status = {0, 0};

/* Timer used in processing of bmail data base in case DBLock fails
     on any action like markasread or delete */
static ULONG f_pending_action_timer_id = INVALID_TIMER_ID;
/* Timer used in processing of bmail data base in case DBLock
     fails on any status update from verifier*/
static ULONG f_bmail_timer_id = INVALID_TIMER_ID;

/* This static structure contains information about pending action to be
     peroform on timer expiry, if DB lock fails*/
static BMAIL_ACTION_INFO f_bmail_pending_actions[NUMBER_OF_BMAIL_PENDING_ACTION] ;
/* This is the index over pending action*/
static UBYTE retriver_index = 0 ;
/* generic bmail buffers */
static  UBYTE                       f_bmail_buffer[BMAIL_MAX_MSG_LEN]           ;

/* To cached the ids while creating the B-mail List */
static  USHORT                      cached_bmail_id_list[NUMBER_OF_BMAIL_SLOTS] ;

/* To cached the body and title of the currently processed bmail */
static APPLICATION_BMAIL_MSG_TEXT   cached_bmail_msg_text   = {INVALID_BMAIL_ID ,NULL,NULL,INVALID_BMAIL_CHARATER_SET,INVALID_BMAIL_CHARATER_SET};

/* bmail list database */
static BMAIL_LIST                   f_bmail_list;

#ifdef FEATURE_PROMO_EX_SUPPORT
/*Number of promo Bmails received in the box*/
static USHORT f_num_promolink_bmail = 0;
/*Bmail Ids of promo Bmails received in the box*/
static USHORT f_promolink_bmail_id[NUMBER_OF_BMAIL_SLOTS];
#endif

/* Infrastructure callback function declaration for native layer */
static BmailStatusHandler NotifyBMailStatusHandler;

/* Processes and stores the body and the header part of the B-mail of the given BmailId.*/
static STATUS processBmailText(USHORT BmailID, APPLICATION_BMAIL_MSG_TEXT* msg);

/* stores the body and the header part of the B-mail of the given BmailId.*/
static STATUS GetBmailDataText(USHORT BmailID, UBYTE* msg);


/* B-mail Process (Heart of the BMAIL MODULE)*/
STATUS BmailProcessRecords(PL_CA_EMAIL_STATUS *payload);

/* compare two BMail records and Returns
BMAIL_STATUS_NO_CHANGE  = 0,
BMAIL_STATUS_NEW        = 1,
BMAIL_STATUS_DELETE     = 2,
BMAIL_STATUS_READ       = 3 ,
BMAIL_STATUS_CHANGED    = 4
*/
static UBYTE CompareBMailRecord(BMAIL_STATUS_IMPL *source , PL_CA_EMAIL_STATUS *destination);
static USHORT getPowerOf(USHORT base, USHORT power);

/* Processes and stores the body and the header part of the B-mail of the given BmailId.*/
static STATUS Promobmail_ProcessInclExclRange( UBYTE *pMailText, UBYTE *start_chan_index, UBYTE *control_byte,BOOLEAN *incl_excl_range );

/*B-mails filtered based on destination */
static BOOLEAN DoesBmailMatchSlotMaskCriteria(USHORT slot_mask, APPLICATION_BMAIL_RECORD *bmail_info);
static BOOLEAN DoesBmailMatchFilterMaskCriteria(USHORT filter, APPLICATION_BMAIL_RECORD *bmail_info);
static BOOLEAN DoesBmailMatchDestinationCriteria (UBYTE dest , APPLICATION_BMAIL_RECORD *bmail_info);

static void     HandleFrontPanelBmailLEDStatus  (void);
static BOOLEAN  LightEmailLEDIfNeeded           (void);
static BOOLEAN  MatchRecord                     (APPLICATION_BMAIL_RECORD* record);

static APPLICATION_BMAIL_RECORD*
    getBmailRecordReference(_in_ USHORT bmail_id);

/*Timer and expiry callback functions, incase DB lock fails during markasread or delete operations*/
static void StartBmailActionRetryTimer(void);
static void StopBmailActionRetryTimer(void);
static STATUS ProcessPendingActionOnTimeExpiry(_in_ TAG user_data);
static BOOLEAN IsDuplicateBmailAction(_in_ USHORT BmailID, _in_ BMAIL_PENDING_ACTION action);

/*Timer and expiry callback functions, incase DB lock fails in callbacl context*/
static STATUS ProcessBmailRecordOnTimeExpiry(_in_ TAG user_data);
static void StartBmailStatusUpdateTimer(void);
static void StopBmailStatusUpdateTimer(void);
#ifdef FEATURE_AMS
static void Bmail_PostAMSBmailData(_in_ UBYTE action_id,_in_ USHORT bmail_id,_in_ BOOLEAN is_urgent,_in_ UBYTE dest_1,_in_ UBYTE dest_2);
#endif

#ifdef FEATURE_PROMO_EX_SUPPORT
static BOOLEAN IsPromoLinkBmail(_in_ UBYTE dest_1, _in_ UBYTE dest_2);
#endif
static BOOLEAN IsCharcterSetByte(_in_ USHORT bmai_text_byte);

/*********************External Functions exposed*****************************/

void
    ENGAPIBmailRegisterBmailStatusHandler(_in_ BmailStatusHandler Handler)
    {
        EPGE_ENTRY_DBG(("ENGAPIBmailRegisterBmailStatusHandler"));
    EPGE_DBG(("ENGAPIBmailRegisterBmailStatusHandler: Input: Hanlder Address = 0x%x", Handler));

        NotifyBMailStatusHandler = Handler;

    EPGE_EXIT_DBG(("ENGAPIBmailRegisterBmailStatusHandler"));
    }


UBYTE*
    ENGAPIBmailGetMsg(_in_ USHORT BmailID, _in_ UBYTE tag)
    {
        STATUS                      status      = ERROR ;
        APPLICATION_BMAIL_MSG_TEXT  msg_text    = {0}   ;
        UBYTE*                      msg         = NULL  ;

        EPGE_ENTRY_DBG(("ENGAPIBmailGetMsg"));
        EPGE_DBG(("ENGAPIBmailGetMsg: Input: Bmail id = %d, Tag = %d", BmailID, tag));

        status = processBmailText(BmailID, &msg_text);

        if(status == OK)
        {
            if(tag == HEADER)
            {
                    EPGE_DBG(("ENGAPIBmailGetMsg: TAG = Header"));
                msg = msg_text.bmail_header;
            }
            else if (tag == BODY)
            {
                    EPGE_DBG(("ENGAPIBmailGetMsg: TAG = Body"));
                msg = msg_text.bmail_body;
            }
        }
     else
     {
        EPGE_ERROR_DBG(("ENGAPIBmailGetMsg: ERROR in Getting Message"));
     }
        EPGE_EXIT_DBG(("ENGAPIBmailGetMsg Status = %d",status));
        return msg;
    }

STATUS
    ENGAPIBmailGetRawDataText(_in_ USHORT BmailID, UBYTE* msg)
    {
        STATUS                      status      = ERROR ;


        EPGE_ENTRY_DBG(("ENGAPIBmailGetRawDataText"));
        EPGE_DBG(("ENGAPIBmailGetRawDataText: Input: Bmail ID = %d", BmailID));

        status = GetBmailDataText(BmailID,msg);

        EPGE_EXIT_DBG(("ENGAPIBmailGetRawText Status = %d",status));

        return status;
    }

UBYTE
    ENGAPIBmailGetCharacterSet(_in_ USHORT BmailID, _in_ UBYTE tag)
    {
        STATUS                      status      = ERROR ;
        APPLICATION_BMAIL_MSG_TEXT  msg_text    = {0}   ;
        UBYTE                      msg_char_set         = INVALID_BMAIL_CHARATER_SET;

        EPGE_ENTRY_DBG(("ENGAPIBmailGetCharacterSet"));
        EPGE_DBG(("ENGAPIBmailGetCharacterSet. Input: Bmail id = %d, Tag = %d", BmailID, tag));

        status = processBmailText(BmailID, &msg_text);

        if(status == OK)
        {
            if(tag == HEADER)
            {
                msg_char_set = msg_text.bmail_header_character_set;
            }
            else if (tag == BODY)
            {
                msg_char_set = msg_text.bmail_body_character_set;
            }
        }
    else
     {
        EPGE_ERROR_DBG(("ENGAPIBmailGetCharacterSet: ERROR in Getting Character Set"));
     }
        EPGE_EXIT_DBG(("ENGAPIBmailGetCharacterSet Status = %d",status));
        return msg_char_set;
    }

/* Get the current B_Mail status */
STATUS
    ENGAPIBmailGetCurrentBmailStatus(_out_ BMAIL_STATUS_IMPL *bmail_status)
    {
        STATUS status = ERROR;

        EPGE_ENTRY_DBG(("ENGAPIBmailGetCurrentBmailStatus"));
        EPGE_DBG(("ENGAPIBmailGetCurrentBmailStatus: OutParam: Bmail Status  Address = 0x%x", bmail_status));

        if(bmail_status != NULL)
        {
            bmail_status->Total_Num_Bmails          = f_bmail_list.total_num_bmails;
            bmail_status->Num_Unread_Bmails         = f_bmail_list.num_unread_bmails;
            bmail_status->Num_Unread_Urgent_Bmails  = f_bmail_list.num_unread_urgent_bmails;

            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("bmail_status is having NULL address"));
     }

        EPGE_EXIT_DBG(("ENGAPIBmailGetCurrentBmailStatus Status = %d",status));

        return status;
    }

/*Delete a particular bmail*/
STATUS ENGAPIBmailDeleteBmail(_in_ USHORT BmailID , _in_ BOOLEAN is_lock_required)
{
    STATUS       status      = ERROR;
    GCA_STATUS   gca_status  = GCA_ACTION_FAILED;
    APPLICATION_BMAIL_RECORD *ref_bmail_info = NULL;

    EPGE_ENTRY_DBG(("ENGAPIBmailDeleteBmail"));
    EPGE_DBG(("ENGAPIBmailDeleteBmail: Input: Bmail ID = %d", BmailID));

    if (is_lock_required)
    {
        gca_status = APICaEmailLockDB();
        EPGE_DBG(("APICaEmailLockDB returned.GCA Status = %d", gca_status));
    }
    else
    {
        /*is_lock_required is FALSE because lock is being performed by caller*/
        gca_status = GCA_OK;
    }

    if (gca_status == GCA_OK)
    {
        /* The bmail_id was found as bmail may exist in any one of the 0 - 7 slots */
        ref_bmail_info = getBmailRecordReference(BmailID);
        if (ref_bmail_info != NULL && ref_bmail_info->inuse == TRUE)
        {
            /* DELETE BMAIL FROM CA ALSO  */
            EPGE_DBG(("Calling APICaEmailDelete with Param: Bmail id = %d", BmailID));
            if (GCA_OK == APICaEmailDelete(BmailID))
            {
                EPGE_DBG(("APICaEmailDelete returned. Status = GCA_OK"));
                status = OK;
                ref_bmail_info->inuse = FALSE;

                EPGE_DBG(("ENGAPIBmailDeleteBmail: Cached Bmail id = %d, Input Bmail id = %d",
                    cached_bmail_msg_text.bmail_id, BmailID));
                if (cached_bmail_msg_text.bmail_id == BmailID)
                {
                    cached_bmail_msg_text.bmail_id     = INVALID_BMAIL_ID;
                    cached_bmail_msg_text.bmail_body   = NULL;
                    cached_bmail_msg_text.bmail_header = NULL;
                    cached_bmail_msg_text.bmail_header_character_set = INVALID_BMAIL_CHARATER_SET;
                    cached_bmail_msg_text.bmail_body_character_set = INVALID_BMAIL_CHARATER_SET;
                }
                POST_AMS_BMAIL_DATA(AMS_ACTION_ID_DELETED, ref_bmail_info->bmail_id, ref_bmail_info->urgent,
                    ref_bmail_info->destination_1, ref_bmail_info->destination_2);
            }
            else
            {
                EPGE_DBG(("NOTICE:APICaEmailDelete Failed"));
            }
        }
        else
        {
            EPGE_DBG(("NOTICE:getBmailRecordReference Failed"));
        }
        if (is_lock_required)
        {
            APICaEmailUnlockDB();
        }
    }
    else
    {
        EPGE_DBG(("NOTICE:APICaEmailLockDB Failed during delete retriver_index = %d",
            retriver_index));
        if (retriver_index < NUMBER_OF_BMAIL_PENDING_ACTION &&
            !IsDuplicateBmailAction(BmailID, PENDING_ACTION_MAIL_DELETE))
        {
            f_bmail_pending_actions[retriver_index].bmail_id = BmailID ;
            f_bmail_pending_actions[retriver_index].op_code = PENDING_ACTION_MAIL_DELETE;
            retriver_index++;
            EPGE_DBG(("StartBmailActionRetryTimer from DELETE"));
            StartBmailActionRetryTimer();
        }
        else
        {
            EPGE_DBG(("NOTICE:APICaEmailLockDB Failed timer not started"
                " BmailID=%d retriver_index = %d", BmailID, retriver_index));
        }
    }

    EPGE_EXIT_DBG(("ENGAPIBmailDeleteBmail Status = %d", status));
    return status;
}

/*Mark the given bmail as read */
STATUS ENGAPIBmailMarkBmailAsRead(_in_ USHORT BmailID, _in_ BOOLEAN is_lock_required)
{
    STATUS                   status          = ERROR;
    GCA_STATUS               gca_status      = GCA_ACTION_FAILED;
    CA_EMAIL_RECORD          bmailInfo       = {0};
    APPLICATION_BMAIL_RECORD *ref_bmail_info = NULL;

    EPGE_ENTRY_DBG(("ENGAPIBmailMarkBmailAsRead"));
    EPGE_DBG(("ENGAPIBmailMarkBmailAsRead: Input: Bmail id = %d", BmailID));

    if (is_lock_required)
    {
        gca_status = APICaEmailLockDB();
        EPGE_DBG(("APICaEmailLockDB returned. gca_status = %d", gca_status));
    }
    else
    {
        gca_status = GCA_OK; /*since lock is being performed by caller*/
    }

    if (gca_status == GCA_OK)
    {
        /* TODO :: update other parameter in the record in f_bmail_list and if
         * requires do it in CA system
         */
        ref_bmail_info = getBmailRecordReference(BmailID);
        if (ref_bmail_info != NULL && ref_bmail_info->inuse == TRUE)
        {
            if ((bmailInfo.parameters & CA_EMAIL_RECORD_READ_MASK) == 0)
            {
                EPGE_DBG(("ENGAPIBmailMarkBmailAsRead: CA_EMAIL_RECORD_READ_MASK is NOT Set"));
                EPGE_DBG(("Calling APICaEmailMarkAsRead with Param: Bmail ID = %d", BmailID));
                gca_status = APICaEmailMarkAsRead(BmailID);

                EPGE_DBG(("APICaEmailMarkAsRead returned. gca_status = %d", gca_status));
                if (gca_status == GCA_OK)
                {
                    status = OK;
                    ref_bmail_info->unread = FALSE;
                    --f_bmail_list.num_unread_bmails;

                    if (ref_bmail_info->urgent == TRUE)
                    {
                        EPGE_DBG(("ENGAPIBmailMarkBmailAsRead: Is Urgent Bmail = TRUE"));
                        --f_bmail_list.num_unread_urgent_bmails;
                    }
                    POST_AMS_BMAIL_DATA(AMS_ACTION_ID_READ, ref_bmail_info->bmail_id, ref_bmail_info->urgent,
                        ref_bmail_info->destination_1, ref_bmail_info->destination_2);
                }
            }
        }
        else
        {
            EPGE_DBG(("NOTICE:getBmailRecordReference Failed"));
        }

        if (is_lock_required)
        {
            APICaEmailUnlockDB();
        }
    }
    else
    {
        EPGE_DBG(("NOTICE:APICaEmailLockDB Failed in markasread retriver_index = %d",
            retriver_index));
        if (retriver_index < NUMBER_OF_BMAIL_PENDING_ACTION &&
            !IsDuplicateBmailAction(BmailID, PENDING_ACTION_MARK_AS_READ))
        {
            f_bmail_pending_actions[retriver_index].bmail_id = BmailID;
            f_bmail_pending_actions[retriver_index].op_code = PENDING_ACTION_MARK_AS_READ;
            retriver_index++;
            EPGE_DBG(("StartBmailActionRetryTimer from mark as a read BmailID=%d", BmailID));
            StartBmailActionRetryTimer();
        }
        else
        {
            EPGE_DBG(("NOTICE:APICaEmailLockDB Failed but timer not started"
                " BmailID = %d retriver_index= %d", BmailID, retriver_index));
        }
    }
    EPGE_EXIT_DBG(("ENGAPIBmailMarkBmailAsRead Status = %d", status));
    return status;
}

/*Get the table of bmail id's which is filtered based on bmail_filter*/
STATUS
    ENGAPIBmailCreateBmailList(_in_ USHORT filter, _in_ USHORT* destArray, _in_ USHORT slotMask, _in_ USHORT destArrayLen, _out_ USHORT *bmail_list_len)
    {
        BOOLEAN     isDestinationMatches                        =   FALSE   ;
        BOOLEAN     isFilterMaskMatches                         =   FALSE   ;
        BOOLEAN     isSlotMaskMatches                           =   FALSE   ;
        STATUS      status                                      =   ERROR   ;
        USHORT      i                                           =   0       ;
        USHORT      j                                           =   0       ;
        USHORT      count                                       =   0       ;

        EPGE_ENTRY_DBG(("ENGAPIBmailCreateBmailList"));
        EPGE_DBG(("ENGAPIBmailCreateBmailList: Input: Filter = %d, Destination Array Length = %d. Destination Array is: ", \
                    filter, destArrayLen));

        for(i=0; i<destArrayLen; i++)
        {
            EPGE_DBG(("Destination[%d] = %d", (i+1), destArray[i]));
        }

        do
        {
            for(i = 0; i < f_bmail_list.total_num_bmails ; i++)
            {
                isSlotMaskMatches = DoesBmailMatchSlotMaskCriteria(
                                        slotMask,
                                        &(f_bmail_list.bmail_record[i])
                                        );

                if( (isSlotMaskMatches) && (count < NUMBER_OF_BMAIL_SLOTS))
                {
                    isFilterMaskMatches = DoesBmailMatchFilterMaskCriteria(
                                        filter,
                                        &(f_bmail_list.bmail_record[i])
                                        );

                if( (isFilterMaskMatches) && (count < NUMBER_OF_BMAIL_SLOTS))
                {
                    if(destArrayLen == 0)
                    {
                        cached_bmail_id_list[count++] = f_bmail_list.bmail_record[i].bmail_id;
                    }
                    else
                    {
                        isDestinationMatches = DoesBmailMatchDestinationCriteria(
                                                       (UBYTE)destArray[j],
                                                       &(f_bmail_list.bmail_record[i])
                                                       );

                        if( isDestinationMatches )
                        {
                            cached_bmail_id_list[count++] = f_bmail_list.bmail_record[i].bmail_id;
                         }
                        }
                    }
                }
            }
        }while(++j < destArrayLen);

        EPGE_DBG(("ENGAPIBmailCreateBmailList: List Length = %d", count));
        if( count > 0 )
        {
            *bmail_list_len = count;
            status = OK;
        }
    else
    {
        EPGE_DBG(("NOTICE: BMail List is Empty"));
    }

    EPGE_DBG(("ENGAPIBmailCreateBmailList Status = %d",status));
    EPGE_EXIT_DBG(("ENGAPIBmailCreateBmailList"));

        return status;
    }

/* Get the B-Mail */
STATUS
    ENGAPIBmailGetBmail(_in_out_ BMAIL *bmail)
    {
        STATUS                          status              =   ERROR;
        APPLICATION_BMAIL_RECORD        *ref_bmail_info     =   NULL;

        EPGE_ENTRY_DBG(("ENGAPIBmailGetBmail"));
        EPGE_DBG(("ENGAPIBmailGetBmail: Input Bmail ID = %d", bmail->bmail_id));

        ref_bmail_info = getBmailRecordReference(bmail->bmail_id);

        if( ref_bmail_info != NULL )
        {
            if( ref_bmail_info->inuse == TRUE )
        {
            bmail->bmail_id             =   ref_bmail_info->bmail_id;
            bmail->expiration_date      =   ref_bmail_info->expirationDate;
            bmail->transmission_date    =   ref_bmail_info->transmissionDate;
            bmail->destination1         =   ref_bmail_info->destination_1;
            bmail->destination2         =   ref_bmail_info->destination_2;
            bmail->is_deleteable        =   ref_bmail_info->deleteable;
            bmail->is_read              =   ref_bmail_info->unread ?  FALSE : TRUE;
            bmail->is_unicode           =   ref_bmail_info->unicode;
            bmail->is_urgent            =   ref_bmail_info->urgent;

            status = OK;
        }
        else
        {
            EPGE_ERROR_DBG(("ref_bmail_info is not inuse"));
        }
        }
        else
        {
            EPGE_ERROR_DBG(("ref_bmail_info is a NULL variable"));
        }

        EPGE_EXIT_DBG(("ENGAPIBmailGetBmail Status = %d",status));

        return status;
    }

/* Get B-Mail ID List */
STATUS
    ENGAPIBmailGetBmailIdList(_out_ USHORT **ids)
    {
        STATUS      status  =   ERROR;

        EPGE_ENTRY_DBG(("ENGAPIBmailGetBmailIdList"));
        EPGE_DBG(("ENGAPIBmailGetBmailIdList: Input ids Address = 0x%x", ids));

        if(ids != NULL)
        {
            *ids = cached_bmail_id_list;
            status = OK;
        }

        EPGE_EXIT_DBG(("ENGAPIBmailGetBmailIdList Status = %d",status));

        return status;
    }

BOOLEAN
    ENGAPIBmailCanBmailBeShownOnChannelNum(_in_ USHORT BmailID ,_in_ USHORT pseudoChannelNum)
    {
        STATUS                    status                                = ERROR             ;
        UBYTE                     *pMailText                            = f_bmail_buffer    ;
        ULONG                     len                                   = 0                 ;
        UBYTE                     i                                     = 0                 ;
        UBYTE                     start_chan_index                      = 0                 ;
        UBYTE                     num_specific_channels               = 0                 ;
        USHORT                    start_log_channel                     = 0                 ;
        USHORT                    end_log_channel                       = 0                 ;
        USHORT                    specific_channel                      = 0                 ;
        BOOLEAN                   bmail_to_be_displayed                 = FALSE             ;
        UBYTE                     cntrl_word                            = 0                 ;
        BOOLEAN                   incl_excl_range                       = FALSE             ;
        APPLICATION_BMAIL_RECORD  *ref_bmail_info                       = NULL              ;

        EPGE_ENTRY_DBG(("ENGAPIBmailCanBmailBeShownOnChannelNum"));

        EPGE_DBG(("ENGAPIBmailCanBmailBeShownOnChannelNum: Input: Bmail id = %d, Pseudo Channel Number = %d", \
                    BmailID, pseudoChannelNum));

        ref_bmail_info = getBmailRecordReference(BmailID);

        if(ref_bmail_info != NULL && ref_bmail_info->inuse == TRUE)
        {
            EPGE_DBG(("ENGAPIBmailCanBmailBeShownOnChannelNum: Bmail Is In Use"));
            if( ref_bmail_info->destination_1 == 'U' && ref_bmail_info->destination_2 == 'U' )
            {
                    EPGE_DBG(("ENGAPIBmailCanBmailBeShownOnChannelNum: IS A Promo Bmail"));
            EPGE_DBG(("Calling APICaEmailLockDB"));
                status = APICaEmailLockDB();
            EPGE_DBG(("APICaEmailLockDB returned. Status = %d", status));
                if(status == OK)
                {
                    /*Get the link to msg_text inorder to extract cntrl_byte info, channel number info, num_specific_channel_number*/
                    len = min(ref_bmail_info->total_text_length, BMAIL_MAX_MSG_LEN);
            EPGE_DBG(("Calling APICaEmailGetText with Params: ID = %d, Offset = 0, Len = %d, Text Address = 0x%x", \
                        ref_bmail_info->bmail_id, len, pMailText));

                    status = APICaEmailGetText(ref_bmail_info->bmail_id, (ULONG)0, len, pMailText);  /* 0 is the offset */

            EPGE_DBG(("APICaEmailGetText  returned. Status = %d", status));

                    if( status == OK )
                    {
                        status = Promobmail_ProcessInclExclRange(pMailText, &start_chan_index, &cntrl_word,&incl_excl_range);

                        if( status == OK )
                        {
                            switch(cntrl_word)
                            {
                                case INCL_RANGE:
                                case EXCL_RANGE:
                                    {
                            EPGE_DBG(("ENGAPIBmailCanBmailBeShownOnChannelNum: Control Word - Case: INCL_RANGE/EXCL_RANGE"));
                                        start_log_channel = (pMailText[start_chan_index] << 8) & 0xFF00;
                                        start_log_channel |= pMailText[start_chan_index + 1];

                                        end_log_channel = (pMailText[start_chan_index + 2] << 8) & 0xFF00;
                                        end_log_channel |= pMailText[start_chan_index + 3];

                            EPGE_DBG(("ENGAPIBmailCanBmailBeShownOnChannelNum: Start Log Channel = %d, End Log Channel = %d, \
                                        incl_excl_range = %d", start_log_channel, end_log_channel, incl_excl_range));

                                        /*inclusive*/
                                        if(incl_excl_range == TRUE)
                                        {
                                            /*Search the given channel number in the range between the start and the end logical channel number*/
                                            if(pseudoChannelNum >= start_log_channel && pseudoChannelNum <= end_log_channel)
                                            {
                                                bmail_to_be_displayed = TRUE;
                                            }
                                            else
                                            {
                                                bmail_to_be_displayed = FALSE;
                                            }
                                        }
                                        else /*if(!incl_excl_range)*/
                                        {
                                            /*check the channel_number in the exclude_range. If found, exclude this channel from displaying the bmail*/
                                            if(pseudoChannelNum >= start_log_channel && pseudoChannelNum <= end_log_channel)
                                            {
                                                bmail_to_be_displayed = FALSE;
                                            }
                                            /*The channel is not in the exclude range, so this channel qualifies for displaying the bmail*/
                                            else
                                            {
                                                bmail_to_be_displayed = TRUE;
                                            }
                                        }
                                    }

                                    /* Check of the num of specific channels is mandatory if channel filtering is on for Include/Exclude range */

                                    /* Move index to extract no of specific channels */
                                    start_chan_index = (start_chan_index + 2  + 2);

                                    num_specific_channels = pMailText[start_chan_index];

                                    /* Move to extract specific channels one by one in loop */
                                    start_chan_index = start_chan_index + 1;

                        EPGE_DBG(("ENGAPIBmailCanBmailBeShownOnChannelNum. Start Channel Index = %d, \
                                    Num specific Channel = %d", start_chan_index, num_specific_channels));

                                    for(i = 0; i < num_specific_channels; i++, start_chan_index += 2)
                                    {
                                        /* Get Specific channel */
                                        specific_channel = (pMailText[start_chan_index] << 8) & 0xFF00;
                                        specific_channel |= pMailText[start_chan_index + 1];

                                        if(pseudoChannelNum == specific_channel)
                                        {
                                            /* If control is Include include the Specific channel */
                                            if (incl_excl_range == TRUE)
                                            {
                                                bmail_to_be_displayed = TRUE;
                                                break;
                                            }
                                            /* If control is Exclude then ignore this Specific channel */
                                            if (incl_excl_range == FALSE)
                                            {
                                                bmail_to_be_displayed = FALSE;
                                                break;
                                            }
                                        }
                                    }
                                    break;

                                    default:
                                    bmail_to_be_displayed = TRUE;
                                    break;
                            }
                        }
                    }
                    else
                    {
                        EPGE_DBG(("NOTICE:APICaEmailGetText Failed"));
                    }
                    APICaEmailUnlockDB();
                }
                else
                {
                    EPGE_DBG(("NOTICE:APICaEmailLockDB Failed"));
                }
            }
            /*If the bmail is not a Promo-bmail (i.e. dest1 and dest2 are not 'U'each), the function still returns true*/
            else
            {
                bmail_to_be_displayed = TRUE;
                EPGE_DBG(("NOTICE:The BMAIL to be displayed is not a Promo-bmail"));
            }
        }

        EPGE_EXIT_DBG(("ENGAPIBmailCanBmailBeShownOnChannelNum bmail_to_be_displayed = %d",bmail_to_be_displayed));

        return bmail_to_be_displayed;
    }


BOOLEAN
    ENGAPIBmailCanBmailBeShownOnService(_in_ USHORT BmailID ,_in_ LOCATOR locator)
    {
        STATUS               status              = OK;
        BOOLEAN              can_bmail_be_shown  = FALSE;
        SERVICE_CHANNEL_NUM  pseudo_ch           = 0;

        EPGE_ENTRY_DBG(("ENGAPIBmailCanBmailBeShownOnService"));
        EPGE_DBG(("ENGAPIBmailCanBmailBeShownOnService: Input: Bmail ID = %d, Locator: Type = %d, \
                    Service id = %d, TS id = %d, NW id = %d", BmailID, locator.loc_type, locator.loc.srv_ref.service_id,
                    locator.loc.srv_ref.transport_stream_id, locator.loc.srv_ref.original_network_id));

        status = DVBSIM_GetPseudoChannelNumber(&locator, &pseudo_ch);
        EPGE_DBG(("DVBSIM_GetPseudoChannelNumber returned. Status = %d, Pseudo Channel = %d", status, pseudo_ch));

        if( status == OK )
        {
            can_bmail_be_shown = ENGAPIBmailCanBmailBeShownOnChannelNum(BmailID, pseudo_ch);
        }

        EPGE_EXIT_DBG(("ENGAPIBmailCanBmailBeShownOnService can_bmail_be_shown = %d",can_bmail_be_shown));

        return can_bmail_be_shown;
    }


STATUS
    ENGAPIBmailGetBmailData(USHORT idx, BMAIL *bmail, APPLICATION_BMAIL_MSG_TEXT *bmail_info)
{
    STATUS               status              = ERROR;
    APPLICATION_BMAIL_MSG_TEXT msg_text = {0}   ;
    if(f_bmail_list.bmail_record[idx].inuse == TRUE)
    {
        status = processBmailText(f_bmail_list.bmail_record[idx].bmail_id, &msg_text);
        if(status == OK)
        {
            bmail->bmail_id = f_bmail_list.bmail_record[idx].bmail_id;
            bmail->destination1 = f_bmail_list.bmail_record[idx].destination_1;
            bmail->destination2 = f_bmail_list.bmail_record[idx].destination_2;
            bmail->is_read = f_bmail_list.bmail_record[idx].unread ?  FALSE : TRUE;
            bmail->is_deleteable = f_bmail_list.bmail_record[idx].deleteable;
            bmail->is_unicode = f_bmail_list.bmail_record[idx].unicode;
            bmail->is_urgent = f_bmail_list.bmail_record[idx].urgent;
            bmail_info->bmail_header = msg_text.bmail_header;
            bmail_info->bmail_body = msg_text.bmail_body;
        }
    }
    return status;
}


/****************Functions Internal To AppEngine ******************************/

/* Function to initialize unitialized global variables */
void BMAIL_InitGlobals(void)
{
    USHORT ret_index;

    EPGE_ENTRY_DBG((" BMAIL_InitGlobals "));
    memset(f_bmail_buffer, 0, BMAIL_MAX_MSG_LEN * sizeof(UBYTE));
    memset(cached_bmail_id_list, 0, NUMBER_OF_BMAIL_SLOTS * sizeof(USHORT));

    for (ret_index = 0; ret_index < NUMBER_OF_BMAIL_PENDING_ACTION; ret_index++)
    {
        f_bmail_pending_actions[ret_index].bmail_id = INVALID_BMAIL_ID;
        f_bmail_pending_actions[ret_index].op_code = PENDING_ACTION_NONE;
    }
    EPGE_EXIT_DBG((" BMAIL_InitGlobals "));
}

/*Initialises  the EPG B-mail record database in EPG Engine */
STATUS BMAIL_Init(void)
{
    PL_CA_EMAIL_STATUS  payload     = {0};
    STATUS              status      = ERROR;

    EPGE_ENTRY_DBG((" BMAIL_Init"));
    EPGE_DBG(("Calling APICaEmailLockDB"));
    status = APICaEmailLockDB();
    EPGE_DBG(("APICaEmailLockDB returned status = %d", status));
    if (status == OK)
    {
        EPGE_DBG(("Calling APICaEmailGetNumMsgs"));
        status = APICaEmailGetNumMsgs(&(payload.num_unread_email), &(payload.total_num_email));
        EPGE_DBG(("APICaEmailGetNumMsgs returned. Status = %d, Output: Num Unread Email = %d, Total Num Email = %d", \
        status, payload.num_unread_email, payload.total_num_email));

        if (status == OK)
        {
            status = BmailProcessRecords(&payload);
        }
        APICaEmailUnlockDB();
    }
#ifdef FEATURE_PROMO_EX_SUPPORT
    if (f_num_promolink_bmail > 0)
    {
        PROMOINFO_StorePromoInfo();

        /*Incase we received a Promolink Bmail
        1. before EPG registers a listener or
        2. When interactive App is up,
        we can reset the number here as they are already handled.
        */
        f_num_promolink_bmail = 0;
    }
#endif
    EPGE_EXIT_DBG((" BMAIL_Init "));
    return status;
}

/* Handler for B-mail events */
STATUS BMAIL_Handler(_in_ ULONG event, _in_ void* payload)
{
    STATUS status           = ERROR;
    GCA_STATUS   gca_status = GCA_ACTION_FAILED;
    UBYTE bmail_status      = 0;
    BMAIL_STATUS_IMPL  bmail_record     = {0};
    PL_CA_EMAIL_STATUS *pl = (PL_CA_EMAIL_STATUS *)payload;

    EPGE_ENTRY_DBG((" BMAIL_Handler"));
    EPGE_DBG(("BMAIL_Handler: Input: Event = 0x%x, Payload Address = 0x%x",
        event, pl));
    ENGAPIBmailGetCurrentBmailStatus(&bmail_record);
    switch(event)
    {
    case EV_CA_EMAIL_NEW_EMAIL:
        /*status = AddNewBmailToRecord((PL_CA_EMAIL_NEW_EMAIL *)payload);
        if(NotifyBMailStatusHandler != NULL)
        {
        NotifyBMailStatusHandler();
        }*/
        EPGE_DBG(("BMAIL_Handler: Event: Case = EV_CA_EMAIL_NEW_EMAIL"));
        status = OK;
        break;

    case APPMGR_CB_UPDATE_BMAIL_STATUS:
    case EV_CA_EMAIL_CHANGE_IN_STATUS:
        {
            EPGE_DBG(("BMAIL_Handler: Event: Case = APPMGR_CB_UPDATE_BMAIL_STATUS or "
                "EV_CA_EMAIL_CHANGE_IN_STATUS"));
            EPGE_DBG(("Calling APICaEmailLockDB"));
            /*This data is being cached and used on timer expiry incase
             * DBlock is failed in this context
             */
            f_ca_mail_status.num_unread_email = pl->num_unread_email;
            f_ca_mail_status.total_num_email = pl->total_num_email;

            EPGE_DBG(("payload.total_num_email  = %d payload.num_unread_email =%d ",
                f_ca_mail_status.total_num_email, f_ca_mail_status.num_unread_email));

            gca_status = APICaEmailLockDB();
            EPGE_DBG(("APICaEmailLockDB returned. gca_status = %d", gca_status));

            if (gca_status == GCA_OK)
            {
                status = BmailProcessRecords(pl);
                EPGE_DBG(("BmailProcessRecords returned. status = %d", status));
                APICaEmailUnlockDB();
#ifdef FEATURE_PROMO_EX_SUPPORT
                if (f_num_promolink_bmail > 0)
                {
                    PROMOINFO_StorePromoInfo();
                }
#endif
            }
            else
            {
                /*CADB lock fails start a timer and read again on timer expiry*/
                EPGE_DBG(("BMAIL_Handler APICaEmailLockDB Fails! , start the timer"));
                StartBmailStatusUpdateTimer();
            }
            if (NotifyBMailStatusHandler != NULL)
            {
                bmail_status = CompareBMailRecord(&bmail_record, pl);
                EPGE_DBG(("Calling NotifyBMailStatusHandler with Bmail Status = %d",
                    bmail_status));
                NotifyBMailStatusHandler(bmail_status);
            }
#ifdef FEATURE_PROMO_EX_SUPPORT
            else if (f_num_promolink_bmail > 0)
            {
                /*Incase we received a Promolink Bmail
                1. before EPG registers a listener or
                2. When interactive App is up,
                we can reset the number here as they are already handled.
                */
                f_num_promolink_bmail = 0;
            }
#endif
        }
        break;

    default:
        EPGE_ERROR_DBG(("Unknown BMAIL_Handler event = %ld", event));
        break;
    }

    EPGE_EXIT_DBG((" BMAIL_Handler "));
    return status;
}

STATUS BMAIL_HandlePassiveStandby(_in_ OPERATING_MODES mode)
{
    STATUS status = OK;

    if (SHUTDOWN_MODE == mode)
    {
        BMAIL_InitGlobals();
    }
    else if (STANDBY_MODE == mode)
    {
        BMAIL_Init();
    }
    
    return status;
}
/****************************Static Functions *********************************/

/*******************************************************************************
* NOTE:At many places ,the words 'header' and 'title' are used
* interchangeably. They are one and the same thing.
********************************************************************************/
static APPLICATION_BMAIL_RECORD*
    getBmailRecordReference(_in_ USHORT bmail_id)
    {
        APPLICATION_BMAIL_RECORD        *ref_bmail_info                     =   NULL;
        UBYTE                           slot_index                          =   0;

        EPGE_DBG(("getBmailRecordReference: Input: Bmail ID = %d", bmail_id));

        for (slot_index = 0; slot_index < NUMBER_OF_BMAIL_SLOTS ; slot_index++)
        {
            if((f_bmail_list.bmail_record[slot_index].inuse == TRUE) &&
               (f_bmail_list.bmail_record[slot_index].bmail_id == bmail_id))
            {
                ref_bmail_info = &(f_bmail_list.bmail_record[slot_index]);
                break;
            }
        }

        if(ref_bmail_info == NULL)
        {
            for (slot_index = 0; slot_index < NUMBER_OF_BMAIL_SLOTS ; slot_index++)
            {
                if(f_bmail_list.bmail_record[slot_index].inuse == FALSE)
                {
                    ref_bmail_info = &(f_bmail_list.bmail_record[slot_index]);
                    break;
                }
            }
        }
        EPGE_DBG(("getBmailRecordReference: Returning Bmail Record: Bmail ID = %d, Total Text Len = %ld, \
                    Expiration Date = %ld, Transmission Date = %ld, Destination 1 = %d, Destination 2 = %d", \
                    ref_bmail_info->bmail_id, ref_bmail_info->total_text_length, ref_bmail_info->expirationDate, \
                    ref_bmail_info->transmissionDate, ref_bmail_info->destination_1, ref_bmail_info->destination_2));

        EPGE_DBG(("getBmailRecordReference: Returning Bmail Record: Is Urgent = %d, Is Unread = %d, Is Deleteable = %d, \
                    Is Unicode = %d, Is inuse = %d", ref_bmail_info->urgent, \
                    ref_bmail_info->unread, ref_bmail_info->deleteable, ref_bmail_info->unicode, ref_bmail_info->inuse));

        return ref_bmail_info;
    }

static STATUS
    Promobmail_ProcessInclExclRange( UBYTE *pMailText, UBYTE *start_chan_index,UBYTE *cntrl_byte ,BOOLEAN *incl_excl_range )
    {
        STATUS status              = ERROR;
        UBYTE *msg                 = pMailText;
        UBYTE bmail_index                = 0;
        BOOLEAN channel_filtering  = FALSE;

        EPGE_DBG(("Promobmail_ProcessInclExclRange: Input pMailText Address = 0x%x", pMailText));

        /*case may occur where no EOH exists and only NULL exists.find it out, break and return error*/
           /*
           while(msg[index] != '\0' && msg[index] != BMAIL_EOH)
            {
               index++;
            }
          */
            /*This condition has been added temporarily bcoz of Packet simulator problem. The above condition check has to
              be implemented*/
            while(/*index < BMAIL_MAX_MSG_LEN &&*/ msg[bmail_index] != BMAIL_EOH)
            {
               bmail_index++;
            }
            /*Continue processing if this is BMAIL_EOH index else For end_of_string index, the function returns error */
           if(msg[bmail_index] == BMAIL_EOH)
           {
                /* This index is the Control byte i.e.index + 1 = immediately after the BMAIL_EOH*/
                bmail_index++;



                *cntrl_byte = msg[bmail_index];

                channel_filtering =  (*cntrl_byte & 0x40) ? TRUE : FALSE;
                *start_chan_index  = bmail_index + 1;

                if(channel_filtering == TRUE)   /* bit_6 = 1 implies channel filtering is required,so field 8 and 9 will have meaning */
                {
                    EPGE_DBG(("Promobmail_ProcessInclExclRange: Channel Filtering  = TRUE."));
                    *incl_excl_range   = (*cntrl_byte  & 0x80) ? TRUE : FALSE;

                }
                else
                {

            EPGE_DBG(("Promobmail_ProcessInclExclRange: Channel Filtering  = FALSE"));

                /* channel filtering is not required. Fields 8 and 9 will have no meaning and
                   start_log_channel and end_log_channel should be set to zero. */

                    *incl_excl_range                                 = FALSE;           /*Assuming no filtering <=> exclusive range*/
            /* ULive00602799 - Box crash on Receiving Promo Bmail */
                pMailText[*start_chan_index]        = 0;
                pMailText[*start_chan_index + 1]    = 0;
                pMailText[*start_chan_index + 2]    = 0;    /*end_chan_index = *start_chan_index + 2*/
                pMailText[*start_chan_index + 3]    = 0;
                }

            EPGE_DBG(("Promobmail_ProcessInclExclRange: Output: Start Index = %d, Control Byte = %d, Incl Excl Range = %d", \
                        *start_chan_index, *cntrl_byte, *incl_excl_range));
                status = OK;
           }
        else
        {
            EPGE_DBG(("Promobmail_ProcessInclExclRange: Warning: EOH Not Found!!!"));
        }
        EPGE_DBG(("Promobmail_ProcessInclExclRange: return status = %d", status));
         return status;
    }

static STATUS GetBmailDataText(USHORT BmailID, UBYTE* msg)
{
    STATUS status                                       = ERROR;
    ULONG                       total_text_length       = 0;
    ULONG                       len                     = 0;
    APPLICATION_BMAIL_RECORD    *ref_bmail_info         = NULL;
        EPGE_DBG(("GetBmailDataText: Input: Bmail ID = %d", BmailID));
        EPGE_DBG(("CAlling APICaEmailLockDB"));
        status = APICaEmailLockDB();
        EPGE_DBG(("APICaEmailLockDB returned. Status = %d", status));

        if(status == OK)
        {
            ref_bmail_info = getBmailRecordReference(BmailID);
            if(ref_bmail_info != NULL && ref_bmail_info->inuse == TRUE)
            {
                 /* clear the buffer */
                 total_text_length   = ref_bmail_info->total_text_length;
                /* NB: You must pass <= actual bmail text length otherwise it returns an error */
                len = min(total_text_length, BMAIL_MAX_MSG_LEN);
            EPGE_DBG(("Calling APICaEmailGetText with Param: Bmail id = %d, Offset = 0, Len = %d, text Address 0x%x", \
                        BmailID, len, msg));

                status = APICaEmailGetText(BmailID, (ULONG)0, len, msg);
            EPGE_DBG(("APICaEmailGetText returned. Status = %d", status));
            }
        else
        {
            EPGE_DBG(("GetBmailDataText: Warning: Record Not found"));
        }
        }
        APICaEmailUnlockDB();
        EPGE_DBG(("GetBmailDataText: return status = %d", status));
    return status;
}


static STATUS
    processBmailText(_in_ USHORT BmailID, _out_ APPLICATION_BMAIL_MSG_TEXT* msg)
    {
        STATUS                            status                              = ERROR                   ;
        static  UBYTE                     cached_bmail_msg_buffer[BMAIL_MAX_MSG_LEN + 1]                ;
        UBYTE                             *pMailText                          = cached_bmail_msg_buffer ;
        ULONG                             total_text_length                   = 0                       ;
        APPLICATION_BMAIL_RECORD          *ref_bmail_info                     = NULL                    ;
        ULONG                             len                                 = 0                       ;
        USHORT                            i                                   = 0                       ;
        USHORT                            offset                              = 0                       ;

        EPGE_DBG(("processBmailText: Input: Bmail ID = %d", BmailID));

        if(cached_bmail_msg_text.bmail_id == BmailID)
        {
            EPGE_DBG(("processBmailText: Input Bmail ID and Cached Bmail ID are same. Setting Output  from Cache"));

            msg->bmail_header   =   cached_bmail_msg_text.bmail_header;
            msg->bmail_body     =   cached_bmail_msg_text.bmail_body;
            msg->bmail_body_character_set = cached_bmail_msg_text.bmail_body_character_set;
            msg->bmail_header_character_set = cached_bmail_msg_text.bmail_header_character_set;
            status = OK;
        }
        else
        {
            EPGE_DBG(("Calling APICaEmailLockDB"));
            status = APICaEmailLockDB();
            EPGE_DBG(("APICaEmailLockDB returned. Status = %d", status));

            if(status == OK)
            {
                memset(cached_bmail_msg_buffer, 0, (BMAIL_MAX_MSG_LEN + 1));
                ref_bmail_info = getBmailRecordReference(BmailID);

                if(ref_bmail_info != NULL && ref_bmail_info->inuse == TRUE)
                {
                    /* clear the buffer */

                    total_text_length   = ref_bmail_info->total_text_length;
                    /* NB: You must pass <= actual bmail text length otherwise it returns an error */
                    len = min(total_text_length, BMAIL_MAX_MSG_LEN);
                    EPGE_DBG(("Calling APICaEmailGetText with Params: Bmail id = %d, Offset = 0, Length = %d, Text Address = 0x%x",
                        BmailID, len, pMailText));
                    status = APICaEmailGetText(BmailID, (ULONG)0, len, pMailText);
                    EPGE_DBG(("APICaEmailGetText returned. Status = %d"));

                    if(status == OK)
                    {
                        USHORT  bytes_to_skip;

                        if(ref_bmail_info->urgent)
                        {
                            EPGE_DBG(("processBmailText: Is Urgent Bmail. Skip bytes = 3"));
                            /* if urgent - Skip 3 bytes (2 destination bytes + 1 urgent byte ) */
                            bytes_to_skip = 3;
                        }
                        else
                        {
                            EPGE_DBG(("processBmailText: Is NOT an Urgent Bmail. Skip bytes = 2"));
                            /* if not urgent - Skip 2 byte (2 destination bytes) */
                            bytes_to_skip = 2;
                        }

                        if (ref_bmail_info->unicode == TRUE)     /*If it is a Unicode mail*/
                        {
                            EPGE_DBG(("processBmailText: Is Unicode Bmail"));
                            /* Specifying end of the body */
                            if(len < BMAIL_MAX_MSG_LEN-2)
                            {
                                pMailText[len]     ='\0';
                                pMailText[len+1]   ='\0';
                            }
                            /************************************************************************
                              NOTE: We assume the following in case of unicode bmail:
                              a. The first 2/3 bytes are used only for destination IDs & for urgent byte
                              b. There is no DVB prefix present in the bmail text. Unicode property itself
                                 is used to determine the prefix (UNICODE).
                             ***********************************************************************/

                            /* header starts after skipping the first few bytes */
                            msg->bmail_header = &pMailText[bytes_to_skip];

                            /* check for the presence of character set byte in the header*/
                            if ((IsCharcterSetByte(pMailText[bytes_to_skip])) == TRUE)
                            {
                                /* skip the character set byte in order to find the end of BMAIL header */
                                bytes_to_skip = bytes_to_skip+1;
                            }

                            /* find the EOH char to locate start of the body */
                            for (i=bytes_to_skip; (i+1) < len; i+=2)
                            {
                                if ((pMailText[i] == BMAIL_SPECIAL_DB_PRE) && (pMailText[i+1] == BMAIL_EOH))
                                {
                                    /* replace EOH with '\0' to indicate end of string & hence end of header */
                                    pMailText[i]     ='\0';
                                    pMailText[i+1]   ='\0';

                                    /* now we can determine all other information */
                                    /*msg->bmail_header_len = (i+2) - bytes_to_skip;*/ /* this is the number of bytes for header */

                                    /*Check if PromoBmail, and accordingly fill in the body length,as header does not change*/
                                    if(ref_bmail_info->destination_1 == 'U' && ref_bmail_info->destination_2 == 'U')
                                    {
                                      /*****************************************************************************
                                        Here the body starts after i+1(end_of_header) :
                                        1(CB) + 2(start_log_ch) + 2(end_log_ch)+ 1(num_spec_ch)
                                        + (2*value_of_byte_at_num_spec_ch)[Multiplying by 2 bytes as each channel number takes 2 bytes]
                                        where :
                                        num_spec_ch_index = comes after end_log_chanel
                                        Since here the bmail is of unicode type, we multiply by 2
                                      ******************************************************************************/
                                        msg->bmail_body = &pMailText[i+1+(PROMO_BMAIL_BYTES+2*pMailText[i+1+PROMO_BMAIL_BYTES])+1]; /* body starts from the next unicode char */
                                        /*msg->bmail_body_len = (len - (bytes_to_skip + (ULONG)msg->bmail_header_len +PROMO_BMAIL_BYTES+(ULONG)2*pMailText[i+2+PROMO_BMAIL_BYTES]));*/
                                        /* indexing to the start of BMAIL body */
                                        bytes_to_skip = i+1+(PROMO_BMAIL_BYTES+2*pMailText[i+1+PROMO_BMAIL_BYTES])+1;
                                    }
                                    else
                                    {
                                        msg->bmail_body = &pMailText[i+2]; /* body starts from the next unicode char */
                                        /* indexing to the start of BMAIL body */
                                        bytes_to_skip = i+2;
                                        /*msg->bmail_body_len = (len - (bytes_to_skip + (ULONG)msg->bmail_header_len));*/
                                    }

                                    break;
                                }
                            }
                            /*If the index == len i.e. no EOH was found, the msg_body does not contain anything*/
                            if(i == len)
                            {
                                msg->bmail_body = NULL;
                                /*msg->bmail_header_len = (i+2) - bytes_to_skip;*/
                                /*msg->bmail_body_len = 0;*/
                            }
                            else
                            {
                                 /* check for the presence of character set byte in the body*/
                                if ((IsCharcterSetByte(pMailText[bytes_to_skip])) == TRUE)
                                {
                                    /* skip the character set byte to find the end of BMAIL body */
                                    bytes_to_skip = bytes_to_skip+1;
                                }

                                /* check for the end of BMAIL body */
                                for( i = bytes_to_skip; (i+1) < len; i+=2)
                                {
                                    if((pMailText[i] == BMAIL_SPECIAL_DB_PRE) && (pMailText[i+1] == BMAIL_EOMP))
                                    {
                                        pMailText[i] ='\0';
                                        pMailText[i+1] ='\0';
					    break;
                                    }
                                }
                            }
                        }
                        else                                                /*If it is a ANSI type mail*/
                        {
                            EPGE_DBG(("processBmailText: Is NOT an Unicode Bmail"));
                            /* Specifying end of the body */
                            if(len < BMAIL_MAX_MSG_LEN-1)
                            {
                                pMailText[len]     ='\0';
                            }
                            /* header starts after skipping the first few bytes */
                            msg->bmail_header = &pMailText[bytes_to_skip];

                            /* find the EOH char to locate start of the body */
                            for (i=bytes_to_skip; i < len; i++)
                            {
                                if (pMailText[i] == BMAIL_EOH)
                                {
                                    /* replace EOH with '\0' to indicate end of string & hence end of header */
                                    pMailText[i] ='\0';

                                    /* now we can determine all other information */
                                    /*msg->bmail_header_len = (i+1) - bytes_to_skip;*/ /* header_len also includes the null char */

                                    /*Check if PromoBmail, and accordingly fill in the body length,as header does not change*/
                                    if(ref_bmail_info->destination_1 == 'U' && ref_bmail_info->destination_2 == 'U')
                                    {
                                        /*****************************************************************************
                                        Here the body starts after i(end_of_header) :
                                        Multiplying by 2 bytes as each channel number takes 2 bytes
                                        1(CB) + 2(start_log_ch) + 2(end_log_ch)+ 1(num_spec_ch) + (2*value_of_byte_at_num_spec_ch)
                                        where :
                                        num_spec_ch_index = comes after end_log_chanel
                                      ******************************************************************************/
                                        offset = i+PROMO_BMAIL_BYTES;
                                        /*Length check added to eliminate Klocwork Warning*/                                 
                                        if((offset) < BMAIL_MAX_MSG_LEN-1)
                                        {
                                            bytes_to_skip = i+(PROMO_BMAIL_BYTES+2*pMailText[offset])+1;
                                            if(bytes_to_skip < BMAIL_MAX_MSG_LEN-1)
                                            {
                                                msg->bmail_body = &pMailText[bytes_to_skip]; /* body starts from the next unicode char */
                                                /*msg->bmail_body_len = (len - (bytes_to_skip + (ULONG)msg->bmail_header_len +(PROMO_BMAIL_BYTES+(ULONG)2*pMailText[i+PROMO_BMAIL_BYTES])));*/
                                                /* indexing to the start of BMAIL body */
                                            }
                                        }
                                    }
                                    else
                                    {
                                        msg->bmail_body = &pMailText[i+1]; /* body start from the next char */
                                        /*msg->bmail_body_len = len - (bytes_to_skip + (ULONG)msg->bmail_header_len);*/
                                        /* indexing to the start of BMAIL body */
					    bytes_to_skip = i+1;
                                    }
                                    break;
                                }
                            }
                            /*If the index == len i.e. no EOH was found, the msg_body does not contain anything*/
                            if(i == len)
                            {
                                msg->bmail_body = NULL;
                                /*msg->bmail_header_len = (i+1) - bytes_to_skip;*/
                                /*msg->bmail_body_len = 0;*/
                            }
                           else
                            {
                                /* check for the end of BMAIL body */
                                for( i = bytes_to_skip; i < len; i++)
                                {
                                    if(pMailText[i] == BMAIL_EOMP)
                                    {
                                        pMailText[i] = '\0';
					     break;
                                    }
                                }
                            }
                        }

                        cached_bmail_msg_text.bmail_id = BmailID;
                        cached_bmail_msg_text.bmail_body = msg->bmail_body;
                        cached_bmail_msg_text.bmail_header = msg->bmail_header;
                        if(msg->bmail_header !=NULL)
                        {
                            msg->bmail_header_character_set = cached_bmail_msg_text.bmail_header_character_set = determineUnicodePageEx((msg->bmail_header));
                        }
                        else
                        {
                            msg->bmail_header_character_set = cached_bmail_msg_text.bmail_header_character_set = INVALID_BMAIL_CHARATER_SET;
                        }

                        if(msg->bmail_body !=NULL)
                        {
                            msg->bmail_body_character_set = cached_bmail_msg_text.bmail_body_character_set = determineUnicodePageEx((msg->bmail_body));
                        }
                        else
                        {
                            msg->bmail_body_character_set = cached_bmail_msg_text.bmail_body_character_set = INVALID_BMAIL_CHARATER_SET;
                        }

                    }
                }
                APICaEmailUnlockDB();
            }
        }

        EPGE_DBG(("processBmailText: Output: Bmail Header Char Set = %d, Bmail Body Char Set = %d", \
                    cached_bmail_msg_text.bmail_header_character_set, cached_bmail_msg_text.bmail_body_character_set));
        EPGE_DBG(("processBmailText: Output: Skip Printing Bmail Header and Body because of large size"));
        EPGE_DBG(("processBmailText: Return Status = %d", status));

        return status;
    }

STATUS
    BmailProcessRecords(_in_ PL_CA_EMAIL_STATUS *payload)
    {
        STATUS                      status                              = ERROR ;
        UBYTE                       message                             = 0;    /*message index*/
        UBYTE                       *pMailText                          = f_bmail_buffer;
        ULONG                       MaxMailTextLen                      = BMAIL_MAX_MSG_LEN;
        BOOLEAN                     is_urgent                           = FALSE;
        ULONG                       len                                 = 0;
        CA_EMAIL_RECORD             bmailInfo                           = { 0 };
        APPLICATION_BMAIL_RECORD    *addBmailInfo                       = NULL;
        UBYTE                       destinationFirst;
        UBYTE                       destinationSecond;

        EPGE_DBG(("BmailProcessRecords: Input: Payload - Address = 0x%x", payload));
        if(payload != NULL)
        {
            EPGE_DBG(("BmailProcessRecords: Input: Payload - Num Unread = %d, Total Num = %d",
                    payload->num_unread_email, payload->total_num_email));

            for(message = 0; message< NUMBER_OF_BMAIL_SLOTS ; message++)
            {
                f_bmail_list.bmail_record[message].inuse = FALSE;
            }

            f_bmail_list.total_num_bmails  = payload->total_num_email;
            f_bmail_list.num_unread_bmails = payload->num_unread_email;
            f_bmail_list.num_urgent_bmails = 0;
            f_bmail_list.num_unread_urgent_bmails = 0;

            cached_bmail_msg_text.bmail_id     = INVALID_BMAIL_ID ;
            cached_bmail_msg_text.bmail_body   = NULL;
            cached_bmail_msg_text.bmail_header = NULL;
            cached_bmail_msg_text.bmail_body_character_set= INVALID_BMAIL_CHARATER_SET;
            cached_bmail_msg_text.bmail_header_character_set = INVALID_BMAIL_CHARATER_SET;

            for (message = 0; message <f_bmail_list.total_num_bmails ; message++)
            {
                addBmailInfo = NULL;
                memset(pMailText, 0, BMAIL_MAX_MSG_LEN * sizeof(UBYTE));
                status = APICaEmailGetProperties(message, &bmailInfo);/*bmailInfo gets filled up inside */
                if (status == OK)
                {
                    len = min(bmailInfo.total_text_length, MaxMailTextLen);
                    status = APICaEmailGetText(bmailInfo.email_id, (ULONG)0, len, pMailText);  /* 0 is the offset */
                    if (status==OK)
                    {
                        destinationFirst  = *pMailText;
                        destinationSecond = *(pMailText+1);

#ifdef FEATURE_PROMO_EX_SUPPORT
                        if (IsPromoLinkBmail(destinationFirst, destinationSecond))
                        {
                            PROMOINFO_ProcessPromoBmail(pMailText);
                            /*Update the number of promo bmails that we received
                            and their ids here. After iterating all Bmails, we
                            shall delete the promo Bmails at end.
                            */
                            f_promolink_bmail_id[f_num_promolink_bmail] = bmailInfo.email_id;
                            f_num_promolink_bmail++;
                        }
                        else
#endif /*FEATURE_PROMO_EX_SUPPORT*/
                        {
                            if (CLIENT_GetBmailRawDataEnabled() == FALSE)
                            {
                                if (*(pMailText+2) == '!' )
                                {
                                    is_urgent = TRUE;
                                    f_bmail_list.num_urgent_bmails++;
                                }
                                else
                                {
                                    is_urgent = FALSE;
                                }
                            }

                            /*store the b-mails on the basis of slot_numbers instead of bmail id's*/
                            addBmailInfo = &(f_bmail_list.bmail_record[message]);

                            /*update all fields of the record */
                            addBmailInfo->inuse = TRUE;
                            addBmailInfo->urgent            = is_urgent;
                            addBmailInfo->destination_1     = destinationFirst;
                            addBmailInfo->destination_2     = destinationSecond;

                            if (bmailInfo.parameters & CA_EMAIL_RECORD_READ_MASK)
                            {
                                addBmailInfo->unread  = FALSE;
                            }
                            else
                            {
                                addBmailInfo->unread  = TRUE;
                            }

                            if (bmailInfo.parameters & CA_EMAIL_RECORD_UNDELETABLE_MASK)
                            {
                                addBmailInfo->deleteable  = FALSE;
                            }
                            else
                            {
                                addBmailInfo->deleteable  = TRUE;
                            }


                            if (bmailInfo.parameters & CA_EMAIL_RECORD_UNICODE_MASK)
                            {
                                addBmailInfo->unicode  = TRUE;
                            }
                            else
                            {
                                addBmailInfo->unicode  = FALSE;
                            }

                            addBmailInfo->bmail_id          = bmailInfo.email_id;
                            addBmailInfo->total_text_length = bmailInfo.total_text_length;
                            addBmailInfo->expirationDate    = bmailInfo.deletion_date;
                            addBmailInfo->transmissionDate  = bmailInfo.transmission_date ;
                            addBmailInfo->slot              = (ULONG)(bmailInfo.parameters & 0x00000700)>>8;

                            if (addBmailInfo->unread == TRUE) /*To ensure processed BMAIL is new and unread*/
                            {
                                POST_AMS_BMAIL_DATA(AMS_ACTION_ID_RECEIVED, addBmailInfo->bmail_id, addBmailInfo->urgent,
                                    addBmailInfo->destination_1, addBmailInfo->destination_2);
                            }

                            if (CLIENT_GetBmailRawDataEnabled() == FALSE)
                            {
                                if((addBmailInfo->urgent)&&(addBmailInfo->unread))
                                {
                                    f_bmail_list.num_unread_urgent_bmails++;
                                }
                            }
                        }
                    }
                }
            }
#ifdef FEATURE_PROMO_EX_SUPPORT
            if (f_num_promolink_bmail > 0)
            {
                USHORT id_index = 0;
                GCA_STATUS gca_status = GCA_ACTION_FAILED;
                /*Delete the Promo Bmails here and update the total number of
                Bmails accordingly.
                */
                while (id_index < f_num_promolink_bmail)
                {
                    gca_status = APICaEmailDelete(f_promolink_bmail_id[id_index]);
                    EPGE_DBG(("BmailProcessRecords: Deleting promolink Bmail status[0x%x]", gca_status));
                    f_promolink_bmail_id[id_index++] = 0;
                }

                f_bmail_list.total_num_bmails -= f_num_promolink_bmail;
                f_bmail_list.num_unread_bmails -= f_num_promolink_bmail;
            }
#endif

        }
        else
        {
            EPGE_ERROR_DBG(("BmailProcessRecords: Payload is NULL"));
        }

        HandleFrontPanelBmailLEDStatus();

        EPGE_DBG(("BmailProcessRecords: Return status = OK"));
        return OK;
    }

static UBYTE
    CompareBMailRecord(BMAIL_STATUS_IMPL *source , PL_CA_EMAIL_STATUS *destination)
    {
        UBYTE retval = BMAIL_STATUS_NO_CHANGE;

        EPGE_DBG(("CompareBMailRecord: Source: Total Bmails = %d, Unread Bmails = %d", \
                    source->Total_Num_Bmails, source->Num_Unread_Bmails));

        EPGE_DBG(("CompareBMailRecord: Destination: Total Bmails = %d, Unread Bmails = %d", \
                    destination->total_num_email, destination->num_unread_email));

        if(source->Total_Num_Bmails < destination->total_num_email)
        {
            EPGE_DBG(("CompareBMailRecord: BMAIL_STATUS_NEW"));
            retval = BMAIL_STATUS_NEW;
        }
        else if(source->Total_Num_Bmails > destination->total_num_email)
        {
            EPGE_DBG(("CompareBMailRecord: BMAIL_STATUS_DELETE"));
            retval = BMAIL_STATUS_DELETE;
        }
        else if(source->Num_Unread_Bmails > destination->num_unread_email)
        {
            EPGE_DBG(("CompareBMailRecord: BMAIL_STATUS_READ"));
            retval = BMAIL_STATUS_READ;
        }
        else
        {
            EPGE_DBG(("CompareBMailRecord: BMAIL_STATUS_CHANGED"));
            retval = BMAIL_STATUS_CHANGED;
        }

#ifdef FEATURE_PROMO_EX_SUPPORT
    /*workaround to suppress Promolink bmail notification:
    * while notifying EPG check if this notification is because of Promolink
    * Bmail update, If so avoid notifying.
    */
    if (f_num_promolink_bmail > 0)
    {
        if ((destination->total_num_email - source->Total_Num_Bmails) == f_num_promolink_bmail)
        {
            retval = BMAIL_STATUS_NO_CHANGE;
            EPGE_DBG(("======================================================="));
            EPGE_DBG(("We processed a promolink Bmail in EPGE, so no need to \n"
                "notify this change to appl.sending BMAIL_STATUS_NO_CHANGE"));
            EPGE_DBG(("======================================================"));
        }
        f_num_promolink_bmail = 0;
    }
#endif

    EPGE_DBG(("CompareBMailRecord: return Value = %d", retval));
    return retval;
}

static USHORT 
    getPowerOf(USHORT base, USHORT power)
    {
        USHORT i; 
        USHORT number = 1;
        for (i = 0; i < power; ++i) 
        {
            number *= base;
        }
        return(number);
    }

static BOOLEAN
    DoesBmailMatchDestinationCriteria (_in_ UBYTE dest , _in_ APPLICATION_BMAIL_RECORD *bmail_info)
    {
        BOOLEAN retVal  =   FALSE;
        EPGE_DBG(("DoesBmailMatchDestinationCriteria: Input: Destination = %d, Bmail Record d1 = %d, d2 = %d", \
                    dest, bmail_info->destination_1, bmail_info->destination_2));

        if((dest >= EID_FIRST) && (dest <= EID_LAST))
        {
            retVal = (BOOLEAN)((bmail_info->destination_1 == dest || bmail_info->destination_2 == dest  ));
        }
        EPGE_DBG(("DoesBmailMatchDestinationCriteria: Return Value: Is Matched = %d", retVal));
        return retVal;
    }

static BOOLEAN
    DoesBmailMatchFilterMaskCriteria(_in_ USHORT filter, _in_ APPLICATION_BMAIL_RECORD *bmail_info)
    {
        BOOLEAN         match            =   FALSE;
        USHORT          bmail_index            =   0;
        EPGE_DBG(("DoesBmailMatchFilterMaskCriteria: Input: Filter = %d, Bmail Info: In use = %d, Unread = %d, \
                    Urgent = %d", filter, bmail_info->inuse , bmail_info->unread, bmail_info->urgent));

        if(bmail_info->inuse == TRUE)
        {
            if( ( filter | NO_FILTER_MASK ) == 0)
            {
                EPGE_DBG(("DoesBmailMatchFilterMaskCriteria: Filter - NO_FILTER_MASK, setting match = TRUE"));
                match = TRUE;
            }
            else
            {
                for(bmail_index = 1; bmail_index <= 4; bmail_index *= 2)
                {
                    switch(filter & bmail_index)
                    {
                    case UNREAD_BMAIL_FILTER_MASK:
                        if(bmail_info->unread == TRUE)
                        {
                            EPGE_DBG(("DoesBmailMatchFilterMaskCriteria. Is Unread, setting match = TRUE"));
                            match = TRUE;
                        }
                        break;
                    case URGENT_BMAIL_FILTER_MASK:
                        if(bmail_info->urgent == TRUE)
                        {
                            EPGE_DBG(("DoesBmailMatchFilterMaskCriteria. Is Urgent, setting match = TRUE"));
                            match = TRUE;
                        }
                        break;
                    case READ_BMAIL_FILTER_MASK:
                        if(bmail_info->unread  != TRUE)
                        {
                            EPGE_DBG(("DoesBmailMatchFilterMaskCriteria. Is Read, setting match = TRUE"));
                            match = TRUE;
                        }
                        break;
                    }

                    if(match)
                    {
                        break;
                    }
                }
            }
        }

    EPGE_DBG(("DoesBmailMatchFilterMaskCriteria: Return value: match = %d", match));
        return match;
    }

static BOOLEAN
    DoesBmailMatchSlotMaskCriteria(_in_ USHORT slot_mask, _in_ APPLICATION_BMAIL_RECORD *bmail_info)
    {
        BOOLEAN         match            =   FALSE;
        EPGE_DBG(("DoesBmailMatchSlotMaskCriteria: Input: Slot = %d", bmail_info->slot));

        if( slot_mask & getPowerOf(2, bmail_info->slot))
        {
            EPGE_DBG(("DoesBmailMatchSlotMaskCriteria: Slot, setting match = TRUE"));
            match = TRUE;
        }

    EPGE_DBG(("DoesBmailMatchSlotMaskCriteria: Return value: match = %d", match));
    return match;
    }

static
    void HandleFrontPanelBmailLEDStatus()
    {
        APPLICATION_TYPE type = ENGAPIStatesGetApplicationType();

        /* Check if handling of LED is required */
        if (CLIENT_IsLEDControlInInteractiveRequired() == TRUE)
        {
            EPGE_DBG(("HandleFrontPanelBmailLEDStatus: CLIENT_IsLEDControlInInteractiveRequired()  returned TRUE"));
            /* Handle the LED only if the current active application is interactive application
               and there is no listener registered for it */
            EPGE_DBG(("HandleFrontPanelBmailLEDStatus: App Bmail Status Handler Address = 0x%x, App Type = %d",
                        NotifyBMailStatusHandler, type));

            if ((NotifyBMailStatusHandler == NULL) && (type == A_ITV))
            {
                EPGE_DBG(("HandleFrontPanelBmailLEDStatus: Is ITV or App listenener is not register. So, Handle LED."));
                LightEmailLEDIfNeeded();
            }
            else
            {
                EPGE_DBG(("HandleFrontPanelBmailLEDStatus: Need NOT Handle LED, as Application will take care of it"));
            }
        }
        else
        {
            EPGE_DBG(("HandleFrontPanelBmailLEDStatus: CLIENT_IsLEDControlInInteractiveRequired()  returned FALSE. \
                        Need NOT Handle LED"));
        }
    }

static BOOLEAN LightEmailLEDIfNeeded(void)
{
    UBYTE                       record_index    = 0;
    BOOLEAN                     result          = FALSE;
    APPLICATION_BMAIL_RECORD    record          = {0};
    STATUS                      status          = ERROR;
	BOOLEAN low_balance_bmail_read_status           = TRUE;

    for  (record_index = 0 ; (record_index < NUMBER_OF_BMAIL_SLOTS) & (result != TRUE) ; record_index++)
    {
        record = f_bmail_list.bmail_record[record_index];
        if (record.inuse  == TRUE)
        {
            result = MatchRecord(&record);
        }
    }

	if (OK == ENGAPIVideoguardGetLowBalanceBmailReadStatus(&low_balance_bmail_read_status))
	{
	    result = result | (!low_balance_bmail_read_status);
    }

    if(result == TRUE)
    {
        EPGE_DBG(("LightEmailLEDIfNeeded. Result = TRUE. Calling APISetFrontPanelIndicator(INDICATOR_MAIL, TRUE)" ));
        status = APISetFrontPanelIndicator(INDICATOR_MAIL, TRUE);
        EPGE_DBG(("APISetFrontPanelIndicator returned. Status = %d", status));
    }
    else
    {
        EPGE_DBG(("LightEmailLEDIfNeeded. Result = FALSE. Calling APISetFrontPanelIndicator(INDICATOR_MAIL, FALSE)" ));
        status = APISetFrontPanelIndicator(INDICATOR_MAIL, FALSE);
        EPGE_DBG(("APISetFrontPanelIndicator returned. Status = %d", status));
    }

    EPGE_DBG(("LightEmailLEDIfNeeded. Return Value = %d", result ));
    return(result);
}

BOOLEAN
    MatchRecord(APPLICATION_BMAIL_RECORD* record)
    {
        LONG*   destination_list    = NULL;
        BOOLEAN matched             = TRUE;
        BOOLEAN urgent_only         = FALSE;
        USHORT  size                = 0;
        USHORT  bmail_index             = 0;

        EPGE_DBG(("MatchRecord: Input: Record - Destination 1 = %d, Destination 2 = %d, Unread = %d, Urgent = %d",\
                    record->destination_1, record->destination_2, record->unread, record->urgent));

        CLIENT_GetBmailLEDExcludeDestinationList(&destination_list, &size);
        EPGE_DBG(("CLIENT_GetBmailLEDExcludeDestinationList returned. Size = %d", size));

        urgent_only = (BOOLEAN)CLIENT_LightBmailLEDForUrgentMailsOnly();
        EPGE_DBG(("CLIENT_LightBmailLEDForUrgentMailsOnly returned = %d", urgent_only));


        if ((size > 0) && (destination_list != NULL))
        {
            for (bmail_index = 0; bmail_index < size; bmail_index++)
            {
                if ((record->destination_1 == destination_list[bmail_index])    &&
                    (record->destination_2 == destination_list[bmail_index]))
                {
                    matched = FALSE;
                    break;
                }
            }
        }

        if (matched == TRUE)
        {
            if (record->unread == TRUE)
            {
                if ((urgent_only == TRUE) && (record->urgent != TRUE))
                {
                    matched = FALSE;
                }
            }
            else
            {
                matched = FALSE;
            }
        }

        EPGE_DBG(("MatchRecord: return value: matched = %d", matched));
        return matched;
    }

/*
 * As there was DBLock fail during EV_CA_EMAIL_CHANGE_IN_STATUS and
 * we have started the timer. Below function is callback
 * procedure for timer expiry
 */
static STATUS ProcessBmailRecordOnTimeExpiry(_in_ TAG user_data)
{
    STATUS status                   = ERROR;
    GCA_STATUS gca_status           = GCA_ACTION_FAILED;
    BMAIL_STATUS_IMPL bmail_record  = {0};
    UBYTE bmail_status              = 0;
    USHORT retries                  = BMAIL_DB_LOCK_RETRIES;

    EPGE_DBG(("ProcessBmailRecordOnTimeExpiry as Last DBLock failed retries = %d",
        retries));
    gca_status = APICaEmailLockDB();
    EPGE_DBG(("APICaEmailLockDB returned. gca_status = %d", gca_status));

    if (gca_status == GCA_OK)
    {
        ENGAPIBmailGetCurrentBmailStatus(&bmail_record);
        status = BmailProcessRecords(&f_ca_mail_status);
        APICaEmailUnlockDB();
#ifdef FEATURE_PROMO_EX_SUPPORT
        if (f_num_promolink_bmail > 0)
        {
            PROMOINFO_StorePromoInfo();
        }
#endif
        bmail_status = CompareBMailRecord(&bmail_record, &f_ca_mail_status);
        retries = BMAIL_DB_LOCK_RETRIES;

        if (NotifyBMailStatusHandler != NULL)
        {
            EPGE_DBG((" ProcessBmailRecordOnTimeExpiry Calling NotifyBMailStatusHandler"
                " with Bmail Status = %d", bmail_status));
            NotifyBMailStatusHandler(bmail_status);
        }
        else
        {
            EPGE_DBG((" NotifyBMailStatusHandler is NULL !!"));
#ifdef FEATURE_PROMO_EX_SUPPORT
            if (f_num_promolink_bmail > 0)
            {
                /*Incase we received a Promolink Bmail
                1. before EPG registers a listener or
                2. When interactive App is up,
                we can reset the number here as they are already handled.
                */
                f_num_promolink_bmail = 0;
            }
#endif

        }

    }
    else
    {
        EPGE_DBG(("APICaEmailLockDB fails !! retries to restart the time is = %d",
            retries));
        if (--retries > 0)
        {
            EPGE_DBG(("APICaEmailLockDB fails start time again retries = %d", retries));
            StartBmailStatusUpdateTimer();
        }
        else
        {
            EPGE_DBG(("APICaEmailLockDB Fails and RETRIES are OVER retries = %d", retries));
            retries = BMAIL_DB_LOCK_RETRIES;
        }
    }
    return status;
}

/* Start Timer for waiting for DB lock to sucess.
 * This timer is being used if DB lock fails incase of
 * callback context from verifier
 */
static void StartBmailStatusUpdateTimer(void)
{
    ULONG delay = BMAIL_DB_LOCK_RETRY_TIMER_DELAY;

    EPGE_DBG(("StartBmailStatusUpdateTimer()"));
    if (delay)
    {
        StopBmailStatusUpdateTimer();
        TIMERUTIL_StartTimer(&f_bmail_timer_id, delay, ProcessBmailRecordOnTimeExpiry,NULL);
    }
    EPGE_DBG(("StartBmailStatusUpdateTimer(): f_bmail_timer_id [%u] wait_time = %d",
        f_bmail_timer_id, delay));
}

/* Stop waiting Timer.This timer was being used
 * if DB lock fails incase of callback context from verifier
 */
static void StopBmailStatusUpdateTimer(void)
{
    EPGE_DBG(("StopBmailStatusUpdateTimer(): f_bmail_timer_id [%u]", f_bmail_timer_id));
    if (f_bmail_timer_id != INVALID_TIMER_ID)
    {
        TIMERUTIL_StopTimer(f_bmail_timer_id);
        f_bmail_timer_id = INVALID_TIMER_ID;
    }
    EPGE_DBG(("StopBmailStatusUpdateTimer(): f_bmail_timer_id = %d", f_bmail_timer_id));
}

static STATUS ProcessPendingActionOnTimeExpiry(_in_ TAG user_data)
{
    STATUS  status          = ERROR;
    GCA_STATUS gca_status   = GCA_ACTION_FAILED;
    USHORT  total_item      = retriver_index ;
    USHORT  temp_index      = 0;
    USHORT retries          = BMAIL_DB_LOCK_RETRIES;

    EPGE_DBG(("ProcessPendingActionOnTimeExpiry as retries = %d", retries));
    gca_status = APICaEmailLockDB();
    EPGE_DBG(("APICaEmailLockDB returned. gca_status = %d total_item = %d",
        gca_status, total_item));

    if (gca_status == GCA_OK)
    {
        while (temp_index < total_item)
        {
            EPGE_DBG((" total_item=%d f_bmail_pending_actions[%d].op_code = %d ",
                total_item, temp_index, f_bmail_pending_actions[temp_index].op_code));
            if (f_bmail_pending_actions[temp_index].op_code == PENDING_ACTION_MARK_AS_READ &&
                f_bmail_pending_actions[temp_index].bmail_id != INVALID_BMAIL_ID)
            {
                status = ENGAPIBmailMarkBmailAsRead(f_bmail_pending_actions[temp_index].bmail_id, FALSE);
                EPGE_DBG(("ENGAPIBmailMarkBmailAsRead status = %d f_bmail_pending_actions[%d].op_code = %d",
                    status, temp_index , f_bmail_pending_actions[temp_index].op_code));

                if (status == OK)
                {
                    f_bmail_pending_actions[temp_index].bmail_id = INVALID_BMAIL_ID;
                    f_bmail_pending_actions[temp_index].op_code = PENDING_ACTION_NONE;
                    retriver_index--;
                }
                else
                {
                    EPGE_ERROR_DBG(("ENGAPIBmailMarkBmailAsRead fails during Timer expiry"));
                }
                EPGE_DBG(("BmailMarkBmailAsReadOnRetriver status = %d f_bmail_pending_actions[%d].op_code = %d",
                    status, temp_index, f_bmail_pending_actions[temp_index].op_code));
            }
            else if (f_bmail_pending_actions[temp_index].op_code == PENDING_ACTION_MAIL_DELETE &&
                f_bmail_pending_actions[temp_index].bmail_id != INVALID_BMAIL_ID)
            {
                status = ENGAPIBmailDeleteBmail(f_bmail_pending_actions[temp_index].bmail_id, FALSE);

                EPGE_DBG(("ENGAPIBmailDeleteBmail status = %d f_bmail_pending_actions[%d].op_code = %d",
                    status, temp_index, f_bmail_pending_actions[temp_index].op_code));

                if (status == OK)
                {
                    f_bmail_pending_actions[temp_index].bmail_id = INVALID_BMAIL_ID;
                    f_bmail_pending_actions[temp_index].op_code = PENDING_ACTION_NONE;
                    retriver_index--;
                }
                else
                {
                    EPGE_ERROR_DBG(("ENGAPIBmailDeleteBmail fails during Timer expiry"));
                }
            }
            else
            {
                EPGE_DBG(("ProcessPendingActionOnTimeExpiry Op code mismatch "
                    "f_bmail_pending_actions[%d].op_code = %d", temp_index,
                    f_bmail_pending_actions[temp_index].op_code));
            }
            temp_index++;
        }
        retries = BMAIL_DB_LOCK_RETRIES;
        APICaEmailUnlockDB();
    }
    else
    {
        EPGE_DBG(("APICaEmailLockDB fails !! restart the timer on retries  = %d",retries));
        if (--retries > 0)
        {
            EPGE_DBG(("APICaEmailLockDB fails start timer again on retries = %d",retries));
            StartBmailActionRetryTimer();
        }
        else
        {
            EPGE_DBG(("APICaEmailLockDB Fails and RETRIES are OVER retries = %d",retries));
            retries = BMAIL_DB_LOCK_RETRIES;
        }
    }
    return status;
}

/* Start Timer for waiting for DB lock to sucess.This timer was being used if DB
 *lock fails incase of markAsread or Delete call
 */
static void StartBmailActionRetryTimer(void)
{
    ULONG delay = BMAIL_DB_LOCK_RETRY_TIMER_DELAY;

    EPGE_DBG(("StartBmailActionRetryTimer()"));
    if (delay)
    {
        StopBmailActionRetryTimer();
        TIMERUTIL_StartTimer(&f_pending_action_timer_id, delay, ProcessPendingActionOnTimeExpiry,NULL);
    }
    EPGE_DBG(("StartBmailActionRetryTimer(): f_pending_action_timer_id [%u] wait_time = %d",
        f_pending_action_timer_id, delay));
}

/* Stop waiting Timer.This timer was being used if
 * DB lock fails incase of markAsread or Delete call
 */
static void StopBmailActionRetryTimer(void)
{
    EPGE_DBG(("StopBmailActionRetryTimer(): f_pending_action_timer_id [%u]", f_pending_action_timer_id));
    if (f_pending_action_timer_id != INVALID_TIMER_ID)
    {
        TIMERUTIL_StopTimer(f_pending_action_timer_id);
        f_pending_action_timer_id = INVALID_TIMER_ID;
    }
    EPGE_DBG(("StopBmailActionRetryTimer(): f_pending_action_timer_id = %d", f_pending_action_timer_id));
}

/* While mark as a read or delete if DB lock fails we
 * are adding these action in a global buffer
 * and starting a timer.This function will ensure for duplication
 */
static BOOLEAN IsDuplicateBmailAction(_in_ USHORT BmailID, _in_ BMAIL_PENDING_ACTION action)
{
    USHORT ret_index;
    BOOLEAN is_duplicate = FALSE;

    for (ret_index = 0; ret_index < retriver_index; ret_index++)
    {
        if (f_bmail_pending_actions[ret_index].bmail_id == BmailID &&
            f_bmail_pending_actions[ret_index].op_code == action)
        {
            is_duplicate = TRUE;
            break;
        }
    }
    return is_duplicate;
}

#ifdef FEATURE_PROMO_EX_SUPPORT
static BOOLEAN IsPromoLinkBmail(_in_ UBYTE dest_1, _in_ UBYTE dest_2)
{
    BOOLEAN is_promo = FALSE;

    if (dest_1 == 'V' && dest_2 == 'V')
    {
        is_promo = TRUE;
    }
    EPGE_DBG(("IsPromoLinkBmail: is_promo[%d]", is_promo));
    return is_promo;
}
#endif

static BOOLEAN IsCharcterSetByte(_in_ USHORT bmai_text_byte)
{
    BOOLEAN is_character_set = FALSE;

    /* if the byte is a value between the range 0x01 to 0x1F then the character set byte is present.
    Refferring to the DOCUMENT ETSI EN 300 468-Appendix A */
    if (bmai_text_byte >= 0x01 && bmai_text_byte <= 0x1F)
    {
        is_character_set = TRUE;
    }
    return is_character_set;
}

#ifdef FEATURE_AMS
void Bmail_PostAMSBmailData(_in_ UBYTE action_id,_in_ USHORT bmail_id,_in_ BOOLEAN is_urgent,_in_ UBYTE dest_1,_in_ UBYTE dest_2)
{
    UBYTE bmail_type = 0;
    STATUS  ams_status = ERROR;
    AMS_DATA_BUCKET data = {{0}};

    data.ams_log_info.data_type = AMS_DATA_TYPE_BMAIL;
    data.ams_log_info.action_id = action_id;

    bmail_type = (is_urgent == TRUE? 2: 1);

    data.data_set.bmail_data.bmail_id = bmail_id;
    data.data_set.bmail_data.bmail_type = bmail_type;
    data.data_set.bmail_data.destination_1 = dest_1;
    data.data_set.bmail_data.destination_2 = dest_2;

    ams_status = AMSDATA_MakePayloadAndLog(&data);
    EPGE_DBG(("Bmail_PostAMSBmailData: AMS log status[%d]",ams_status));
}
#endif

#endif /* FEATURE_BMAIL */


