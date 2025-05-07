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
*  Task/Module Name    :  CA Generic Interface API's
*  File Name           :  ApiCaNul.c
*  Author              :  Chris Power
*  Originated          :  01/10/2001
*
*  Description         :  Stubbs file for Generic CA Interface API's
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.6  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:09:20  $
*
******************************************************************************/
#include <string.h>
#include <time.h>

#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdiscart.h"
#include "hdifront.h"
#include "apitype.h"
#include "apicagen.h"
#include "apicaprv.h"

#include "apisvm.h"
#include "apisienq.h"
#include "apirtc.h"
#include "apievent.h"

#include "appevent.h"

#define CONTENT_BIT_IS_PPV_FLAG      0x80
/*#define DEBUG_OFFER_ISU_NOT_PPV*/


/* Windows function to read strings from INI files */
#define GetPrivateProfileString  GetPrivateProfileStringA

static ULONG password = 0x08080808;
static BOOLEAN PasswordVerified;

#if API>=40
/* Simulator Functions */
extern XCONNECTION SIM_GetViewingXConnection(void);
#endif


/***************************************************************************/
/********************* SMART CARD SIMULATION *******************************/
/***************************************************************************/

BOOLEAN         g_card_inserted = TRUE;


static GCA_STATUS InitSmartCard(void)
{
    return (GCA_OK);
}


/***************************************************************************/
/********************* END OF SMART CARD SIMULATION ************************/
/***************************************************************************/

/* import function from the GuiSim to call application events without using OSQEasyPost */

/* CORE 3.0 has the possibility of a Jupiter interface and has renamed the
   function SendApplicationEvent() to SendCoreEventToApplication() to prevent
   a clash with the Jupiter verifier. */
extern void SendCoreEventToApplication(ULONG event, void *payload);

/***************************************************************************/
/*=========================================================================*/
/* **********   Application CA Interface stubb functions      ***********  */
/*=========================================================================*/
/***************************************************************************/

GCA_STATUS APICaEventEnquiry(const DVB_EVENT_REF *event_ref)
{
    GCA_STATUS caStatus = GCA_ACTION_FAILED;
    {
        caStatus = GCA_ACTION_FAILED;
    }

    return(caStatus);
}

GCA_STATUS APICaEventGetFirstPurchaseOption(const DVB_EVENT_REF *event_ref,
                                        TAG *option_tag,
                                        UBYTE *type,
                                        UBYTE *status,
                                        CA_DATA *price,
                                        ULONG *problem,
                                        void *extra_info)
{
    GCA_STATUS caStatus = GCA_ACTION_FAILED;

    *problem |= CA_PROBLEM_CREDIT_LIMIT_EXCEEDED_MASK;
    *problem |= CA_PROBLEM_ALL_ACCOUNT_SLOTS_FULL_MASK;
    *problem |= CA_PROBLEM_NO_CSS_CONNECTION_MASK;
    *problem |= CA_PROBLEM_NO_CALL_BACK_ABILITY_MASK;
    *problem |= CA_PROBLEM_NON_IPPV_SUBSCRIBER_MASK;

    {
        caStatus = GCA_ACTION_FAILED;
    }

    return(caStatus);
}

GCA_STATUS APICaEventGetNextPurchaseOption(const DVB_EVENT_REF *event_ref,
                                       TAG *option_tag,
                                       UBYTE *type,
                                       UBYTE *status,
                                       CA_DATA *price,
                                       ULONG *problem,
                                       void *extra_info)
{
    GCA_STATUS caStatus = GCA_ACTION_FAILED;

    *problem |= CA_PROBLEM_CREDIT_LIMIT_EXCEEDED_MASK;
    *problem |= CA_PROBLEM_ALL_ACCOUNT_SLOTS_FULL_MASK;
    *problem |= CA_PROBLEM_NO_CSS_CONNECTION_MASK;
    *problem |= CA_PROBLEM_NO_CALL_BACK_ABILITY_MASK;
    *problem |= CA_PROBLEM_NON_IPPV_SUBSCRIBER_MASK;

    {
        caStatus = GCA_ACTION_FAILED;
    }

    return(caStatus);
}




GCA_STATUS APICaEventPurchase(const DVB_EVENT_REF *event_ref,
										TAG option_tag,
										TAG *account_tag,
										ULONG *problem,
										void *extra_info)
{
    GCA_STATUS      caStatus = GCA_OK;

    *problem = CA_PROBLEM_UNSPECIFIED_MASK;
    caStatus = GCA_ACTION_FAILED;

    return (caStatus);
}


GCA_STATUS APICaEventCancelPurchase(TAG account_tag)
{
    GCA_STATUS status = GCA_ACTION_FAILED;

    return(status);
}


GCA_STATUS APICaEventReadAccountSlotByTag(UBYTE account_slot_type,
                                      TAG account_tag,
                                      void *account_slot_data,
                                      void *extra_info)
{
    GCA_STATUS status = GCA_ACTION_FAILED;

    return(status);
}


/***********************/
/* CA - User interface */
/***********************/
GCA_STATUS APICaUserGetNumberSupported(UBYTE *number_users)
{
    if (number_users!=NULL)
    {
        *number_users = 1;
    }
    return(GCA_OK);
}

GCA_STATUS APICaUserLogOn(UBYTE user_id,
                      UBYTE *password,
                      UBYTE password_length)
{
    /* Not used for only 1 user */
    return(ERROR);
}

GCA_STATUS APICaUserLogOff(void)
{
    /* Not used for only 1 user */
    return(ERROR);
}

GCA_STATUS APICaUserSetPassword(UBYTE user_id,
                            UBYTE *password,
                            UBYTE password_length)
{
    return (GCA_OK);
}

GCA_STATUS APICaUserVerifyPassword(UBYTE user_id,
                               UBYTE *password,
                               UBYTE password_length)
{
    return GCA_OK;
}

GCA_STATUS APICaUserEnableRestrictions(void)
{
    return(GCA_OK);
}

GCA_STATUS APICaUserDisableRestrictions(void)
{
    GCA_STATUS status = ERROR;

    return(status);
}

GCA_STATUS APICaUserRequestRestrictionsStatus(UBYTE *restriction_status)
{
    return(GCA_OK);
}

GCA_STATUS APICaUserSetParentalRating(UBYTE user_id,
                                  UBYTE param_value)
{
    return(GCA_OK);
}

GCA_STATUS APICaUserGetParentalRating(UBYTE user_id,
                                  UBYTE *param_value)
{
    return(GCA_OK);
}

GCA_STATUS APICaUserGetPriceDisplayFormat(CA_PRICE_DISPLAY *price_display)
{
    return(GCA_OK);
}

GCA_STATUS APICaUserSetCumulativeSpendingLimit(UBYTE user_id,
                                           CA_PRICE *cumulative)
{
    return (GCA_NOT_SUPPORTED);
}

GCA_STATUS APICaUserGetCumulativeSpendingLimit(UBYTE user_id,
                                           CA_DATA *cumulative)
{
    return(GCA_NOT_SUPPORTED);
}



GCA_STATUS APICaMessageGetText(ULONG msg_handle,
                           CA_DATA *msg_data)
{
    return GCA_OK;
}


GCA_STATUS APICaMessageCancel(ULONG msg_handle)
{
    return(GCA_OK);
}

GCA_STATUS APICaCardDataRead(UBYTE card_type,
                         UBYTE data_type,
                         USHORT data_index,
                         UBYTE *buffer,
                         USHORT buffer_size,
                         USHORT timeout)
{
    return(GCA_OK);
}

GCA_STATUS APICaCardDataWrite(UBYTE card_type,
                          UBYTE data_type,
                          USHORT data_index,
                          UBYTE *data_ptr,
                          USHORT data_size)
{
    return(GCA_OK);
}

/* ApiCaPrv.h */
GCA_STATUS APICaRegionGetProperties(UBYTE *num_of_region_blocks,
                                UBYTE *individual_block_lengths)
{
    return(GCA_OK);
}

GCA_STATUS APICaRegionBlockRead(UBYTE region_block,
                            UBYTE *region_data)
{
    return(GCA_OK);
}

static CA_ISO639 ca_language;
GCA_STATUS APICaLanguageSetCurrent(CA_ISO639 *ca_ird_language)
{
    ca_language.lang[0] = ca_ird_language->lang[0];
    ca_language.lang[1] = ca_ird_language->lang[1];
    ca_language.lang[2] = ca_ird_language->lang[2];

    return(GCA_OK);
}

GCA_STATUS APICaLanguageGetCurrent(CA_ISO639 *ca_ird_language)
{
    ca_ird_language->lang[0] = ca_language.lang[0];
    ca_ird_language->lang[1] = ca_language.lang[1];
    ca_ird_language->lang[2] = ca_language.lang[2];

    return(GCA_OK);
}

GCA_STATUS APICaCustomerIdSet(USHORT customer_id)
{
    return(GCA_OK);
}/*TBD*/

GCA_STATUS APICaUserSetIndividualSpendingLimit(UBYTE user_id,
                                           CA_PRICE *individual)
{
    return(GCA_OK);
}

GCA_STATUS APICaUserGetIndividualSpendingLimit(UBYTE user_id,
                                           CA_DATA *individual)
{
    return(GCA_OK);
}

GCA_STATUS APICaDiagnosticGetData(UBYTE *diag_data,
                              USHORT *card_sw_version)
{
    /* Fill the diag_data with random numbers */
    int i;
    static BOOLEAN data_set = FALSE;
    /* There are 289 bytes to store CA diagnostics. I got this number from
       Ikonic+ diagnostic screen. */
    static UBYTE data[289];

    if (data_set==FALSE)
    {
        srand( (unsigned)time( NULL ) );
        for (i=0; i < 288; i++)
        {
            while (TRUE)
            {
                data[i] = (UBYTE)rand() % ((UBYTE)'F'+1);
                if (((data[i] >= '0') && (data[i] <= '9')) || ((data[i] >= 'A') && (data[i] <= 'F')))
                {
                    break;
                }
            }
        }
        data_set = TRUE;
    }
    *card_sw_version = 5;
    memcpy (diag_data, data, 289);

    return(GCA_OK);
}


/*************************************************************
**************************************************************
****************     B-MAIL     *****************************
**************************************************************
*************************************************************/
#define MAX_MESSAGES    (20)
#define MAX_MESSLEN     (2550)
#define EMAIL_SEG_LEN   (40)

typedef struct _message
{
	USHORT type;
	USHORT id;
	time_t  expiration;
    UBYTE   compressionType;
    UBYTE   languageCode;
	UBYTE   text[MAX_MESSLEN];
    USHORT  text_len;
	long    offset;             /* location in file where message starts*/
    BOOLEAN read;
} MESSAGE;

typedef struct _email
{
    BOOLEAN unicode;
	USHORT  num_messages;
	MESSAGE msg[MAX_MESSAGES];
} SIM_EMAIL;

#define HEXCHAR2BIN(ch) ( (isdigit(ch)) ? (ch-'0') : (toupper(ch)-'A'+10) )

static SIM_EMAIL Em1, Em2;
BOOLEAN BmailLocked = FALSE;

extern UBYTE numUnreadMails;
extern UBYTE totalNumMails;





GCA_STATUS APICaEmailLockDB(void)
{
    GCA_STATUS status = GCA_ACTION_FAILED;

    if (BmailLocked==FALSE)
    {
        BmailLocked = TRUE;
        status = GCA_OK;
    }

    return (status);
}

GCA_STATUS APICaEmailUnlockDB(void)
{
    GCA_STATUS status = GCA_ACTION_FAILED;

    if (BmailLocked==TRUE)
    {
        BmailLocked = FALSE;
        status = GCA_OK;
    }

    return (status);
}

GCA_STATUS APICaEmailGetNumMsgs(UBYTE *num_unread_email,
                            UBYTE *total_num_email)
{
    GCA_STATUS status = ERROR;
    UBYTE i;
    UBYTE total = 0;
    UBYTE unread = 0;

    if (!BmailLocked)
    {
        status = GCA_ACTION_FAILED;
    }
    else
    {
        *num_unread_email=0;
        *total_num_email=0;

        status = GCA_OK;
    }

    return (status);
}

GCA_STATUS APICaEmailGetProperties(UBYTE message_index,
                               CA_EMAIL_RECORD *email_record)
{
    GCA_STATUS status = ERROR;

    return(status);
}

GCA_STATUS APICaEmailGetText(USHORT email_id,
                         ULONG text_offset,
                         ULONG text_length,
                         UBYTE *email_text)
{
    GCA_STATUS status = ERROR;

    return(status);
}

GCA_STATUS APICaEmailDelete(USHORT email_id)
{
    GCA_STATUS status = ERROR;

    return(status);
}

GCA_STATUS APICaEmailMarkAsRead(USHORT email_id)
{
    GCA_STATUS status = ERROR;

    return(status);
}

GCA_STATUS APICaGetPriceString(ULONG token_price, CA_DATA *price_string)
{
    GCA_STATUS status = ERROR;

    return (status);
}


/*************************************************************
**************************************************************
****************     End of B-MAIL     ***********************
**************************************************************
*************************************************************/



GCA_STATUS APICaChainCard(void)
{
    GCA_STATUS status;

    status = GCA_WRONG_CARD_NEED_OLD;

    return status;
}




void InitCaSimulation(void)
{
}

GCA_STATUS APIGetUserCardIDParameter(UBYTE *param_value)
{
	return (GCA_OK);
}


int iVG_GetCapabilities(int dummy)
{
	return OK;
}
