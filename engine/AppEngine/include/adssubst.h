/******************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Ads substitution header                             *
*  File Name           :  adssubst.h                                          *
*  Author              :  Ravi V                                              *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module contains interfaces for Dynamic Ads     *
                          substitution API                                    *
*                                                                             *
*                                                                             *
*******************************************************************************/

#ifndef ADSSUBST_H_INCLUDED
#define ADSSUBST_H_INCLUDED

/* Please note that this is 1:1 mapping of E_DAI_SDK_API_DIAGNOSTICS_TYPE in dai-sdk-api.h,
   in case of any change in dai-sdk enum, this also needs to be updated */
typedef enum _DAI_SDK_DIAGNOSTICS_TYPE
{
    DAI_SDK_DIAGNOSTICS_TYPE_ATTRIBUTE = 0U, /* Retrieve the Latest version of Stored Attributes Information*/
    DAI_SDK_DIAGNOSTICS_TYPE_EXPRESSION,     /* Retrieve the Latest version of Stored Target Profile Expression Information*/
    DAI_SDK_DIAGNOSTICS_TYPE_CAMPAIGN,       /* Retrieve the Latest version of Stored Campaigns Information*/
    DAI_SDK_DIAGNOSTICS_TYPE_TARGET_STATS,   /* Retrieve the history of all target events*/
    DAI_SDK_DIAGNOSTICS_TYPE_ASSET_STATUS,   /* Retrieve the Ad Asset status Information*/
    DAI_SDK_DIAGNOSTICS_TYPE_RULE,           /* Retrieve the Latest version of Stored Rule Payload Information*/
    DAI_SDK_DIAGNOSTICS_TYPE_SPLICE,         /* Retrieve the Latest version of Stored Splice Message Information*/
    DAI_SDK_DIAGNOSTICS_TYPE_SA_SELECTION,   /* Retrieve the Stored SA selection Information*/
    DAI_SDK_DIAGNOSTICS_TYPE_REPORTING,      /* Retrieve the Stored Reporting Information*/
    DAI_SDK_DIAGNOSTICS_TYPE_THREADS,        /* Retrieve the Stored DAI Components Thread Information*/
    DAI_SDK_DIAGNOSTICS_TYPE_MPL_PROFILE,    /* Retrieve the MPL states Information */
    DAI_SDK_DIAGNOSTICS_TYPE_THREADS_STACK_INFO,  /* Retrieve the Thread stack Information */
    DAI_SDK_DIAGNOSTICS_TYPE_MEMPOOL_INFO,        /* Retrieve the Stored DAI Components Memory Pool Information*/
    DAI_SDK_DIAGNOSTICS_TYPE_PROCFS,              /* Retrieve the proc fs Information*/
    DAI_SDK_DIAGNOSTICS_TYPE_THREAD_EVENTS,       /* Retrieve the Thread events Information*/
    DAI_SDK_DIAGNOSTICS_TYPE_SESSION_STATES,      /* Retrieve the session states Information*/
    DAI_SDK_DIAGNOSTICS_TYPE_D1_INFO,             /* Retrieve the Stored D1 descriptors information*/
    DAI_SDK_DIAGNOSTICS_TYPE_D2_INFO,             /* Retrieve the Stored D2 descriptors information*/
    DAI_SDK_DIAGNOSTICS_TYPE_SCD_STATS,           /* Retrieve the SCD stats Information*/
    DAI_SDK_DIAGNOSTICS_TYPE_PARTIAL_ASSET_STATS, /* Retrieve the partial assests stats Information*/
    DAI_SDK_DIAGNOSTICS_TYPE_FAILED_ASSET_STATS,  /* Retrieve the failed assests stats Information*/
    DAI_SDK_DIAGNOSTICS_TYPE_PROCESS_INFO,        /* Retrieve the process Information*/
    DAI_SDK_DIAGNOSTICS_TYPE_CWT_CHANNEL_LIST,    /* Retrieve the CWT channel list Information */
    DAI_SDK_DIAGNOSTICS_TYPE_CWT_WHITE_LIST,      /* Retrieve the CWT white list Information */
    DAI_SDK_DIAGNOSTICS_TYPE_IP_IRIS_STAT,        /* Retrieve and display IRIS Stat Info for IP Mode*/
    DAI_SDK_DIAGNOSTICS_TYPE_IP_DISCOVERY,        /* Retrieve and display discovery Info for IP Mode*/
    DAI_SDK_DIAGNOSTICS_TYPE_IP_CHANNELS,         /* Retrieve and display received channels Info for IP Mode*/
    DAI_SDK_DIAGNOSTICS_TYPE_IP_PREFETCH_LIST,    /* Retrieve and display prefetch list for IP Mode*/
    DAI_SDK_DIAGNOSTICS_TYPE_IP_DECISION,         /* Retrieve and display decision Info for IP Mode*/
    DAI_SDK_DIAGNOSTICS_TYPE_IP_NW_TRANSACTION,   /* Retrieve and display Network transaction for IP Mode*/
    DAI_SDK_DIAGNOSTICS_TYPE_IP_TRACE_INFO,       /* Retrieve and display Trace Info for IP Mode*/
    DAI_SDK_DIAGNOSTICS_TYPE_IP_REPORTING,        /* Retrieve the Stored Reporting Information for IP Mode*/
    DAI_SDK_DIAGNOSTICS_TYPE_IP_ASSET_STATUS,     /* Retrieve the Ad Asset status Information for IP Mode*/
    DAI_SDK_DIAGNOSTICS_TYPE_IP_SPLICE,           /* Retrieve the Latest version of Stored Splice Message Information for IP Mode*/
    DAI_SDK_DIAGNOSTICS_TYPE_IP_SA_SELECTION,     /* Retrieve the Stored SA selection Information for IP Mode*/
    DAI_SDK_DIAGNOSTICS_TYPE_OPMODE,              /* Retrieve the Operating Mode*/
    DAI_SDK_DIAGNOSTICS_TYPE_LAST                 /* Not to be used by client, It's only to validate the user input */
} DAI_SDK_DIAGNOSTICS_TYPE;

/* Asd substitution running status notification callback*/
typedef void (*NotifyAdsSubstStatusCallBack)(_in_ DAI_ADS_SUBST_STATUS subst_status);


/******************************************************************************
Function    :   ENGAPIRegisterAdsSubstStatusHandler

Description :   Gets the function pointer to be registered as Ads substitution status event.

Parameters  :   IN   NotifyAdsSubstStatusCallBack subst_status
                     : callback function for Ads substitution status event.
Returns     :
                Nothing
******************************************************************************/
void ENGAPIRegisterAdsSubstStatusHandler(
    _in_ NotifyAdsSubstStatusCallBack substStatusHandler);

/******************************************************************************
Function    :   ENGAPIIsAdsSubstitutionRunning

Description :   Returns substitution is running status.

Parameters  :   Nothing
Returns     :
                TRUE if ad substitution is running FALSE otherwise
******************************************************************************/
BOOLEAN ENGAPIIsAdsSubstitutionRunning(void);

/******************************************************************************
Function    :   ADSUBST_EventHandler

Description :   Gets the dynamic Ad substitution status from middleware 

Parameters  :   event and payload

Returns     :
                STATUS
******************************************************************************/
STATUS ADSUBST_EventHandler(_in_ ULONG event, _in_ void *payload);

/******************************************************************************
Function    :   ADSUBST_GetDiagnosticsInfo

Description :   Gets the Diagnostics info related to ads substitution

Parameters  :   diag_info_type - Type of diagnostic info required
                buffer_len - Size of buffer provided for getting the diagnostic data
                diag_buffer - Buffer pointer to store the Diagnostics data

Returns     :   OK - If Successful
                NOT_OK - in case of any errors

******************************************************************************/
STATUS ADSUBST_GetDiagnosticsInfo(_in_ DAI_SDK_DIAGNOSTICS_TYPE diag_info_type,
                                  _in_ USHORT buffer_len,
                                  _out_ UBYTE *diag_buffer);


#endif    /* ADSSUBST_H_INCLUDED */

