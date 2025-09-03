/****************************Copyright (c) 2010  : NDS********************
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name      :   DROID
*  Task/Module Name  :   Frontend
*  File Name         :   frontend_TestCase.c
*  Author            :   abhisgu6
*  Originated        :   18/05/2017
*  Description       :   Frontend TestCases
*
**************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <malloc.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apisvm.h"
#include "hditype.h"
#include "hdievent.h"
#include "hdifront.h"
#include "hdisectn.h"

/* Intermodule includes */
#include "coredbg.h"

/* Intramodule includes */
#include "testsuite.h"
#include "suite_frontend.h"
#define shim_memory_alloc(_X_)  shim_memory_alloc_dbg(_X_, __LINE__, __FUNCTION__)
#define shim_memory_free(_X_)   shim_memory_free_dbg(_X_, __LINE__, __FUNCTION__)

/* MACRO DECLARATIONS */
#define PARAMETER_ERROR                5
#define INVALID_POLARISATION         04
#define DEVICE_NO                     0
#define INVALID_FRONTEND             01
#define INVALID_TONE                 02
#define XCONNECTION                 1

extern OS_EVENT            *droid_fe_tune_sem;

MODULATION_PARAMS           modulation_p    = {1850000, 0};
RATE_PARAMS                 rate_p          = {0, 3000000, FEC_1_2};

void FRONT_LockStatus_Callback(DROID_CallbackParams *ptrCallback);
void FRONT_UnlockStatus_Callback(DROID_CallbackParams *ptrCallback);

/******************************************************************************
*
*  Function Name    : FRONT_LockStatus_Callback
*
*  Description      : This is callback function
*
*  Parameters       : [IN] DROID_CallbackParams *ptrCallback.
*
*  Changes          : None.
*
*  Returns          : None.
*
******************************************************************************/
void FRONT_LockStatus_Callback(DROID_CallbackParams *ptrCallback)
{
    ptrCallback->ret_value     =     OK;
    ptrCallback->param        =     (HDI_PL_SAT_FRONT_END_LOCKED_XT*)ptrCallback->param;
    OSSemPost(ptrCallback->droid_sem);
}

/******************************************************************************
*
*  Function Name    : FRONT_UnlockStatus_Callback
*
*  Description      : This is callback function
*
*  Parameters       : [IN] USHORT index.
*
*  Changes          : None.
*
*  Returns          : None.
*
******************************************************************************/
void FRONT_UnlockStatus_Callback(DROID_CallbackParams *ptrCallback)
{
    ptrCallback->ret_value     =     OK;
    ptrCallback->param        =     (HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT*)ptrCallback->param;
    OSSemPost(ptrCallback->droid_sem);
}

/*******************************************************************************
*
*  Function Name   : Frontend_TestCase_1
*
*  Description     : With all frontend types and with invalid polarisation
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives Frontend test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Frontend_TestCase_1(ULONG testcase_id)
{
    STATUS              status           = NOT_OK;
    RF_FRONT_ENDS       front_end;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Frontend_TestCase_1",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /*passing all frontend types*/
    for(front_end = SATELLITE; front_end <= TERRESTRIAL; front_end++)
    {
        /* pass invalid polarisation */
        status = HDISetLnbPolarisationXt(front_end, DEVICE_NO, INVALID_POLARISATION);

        if(status == PARAMETER_ERROR)
        {
            /* PASS case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_1",
                             "HDISetLnbPolarisationXt - PARAMETER_ERROR, DEVICE_NO=[%u], front_end=[%u], polarisation=[%u], status=[%u]\n",
                             DEVICE_NO, front_end, INVALID_POLARISATION, status));
            status = OK;
        }
        else
        {
            /* FAIL case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_1",
                             "HDISetLnbPolarisationXt , DEVICE_NO=[%u], front_end=[%u], polarisation=[%u], status=[%u]\n",
                             DEVICE_NO, front_end, INVALID_POLARISATION, status));
        }
    }

    return(status);
}



/*******************************************************************************
*
*  Function Name   : Frontend_TestCase_2
*
*  Description     : With invalid frontend type and with all polarisation type
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives Frontend test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Frontend_TestCase_2(ULONG testcase_id)
{
    STATUS              status                                       = NOT_OK;
    POLARISATION        signal_polarisation;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Frontend_TestCase_2",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /*passing all polarisation*/
    for(signal_polarisation = 0; signal_polarisation < INVALID_POLARISATION; signal_polarisation++)
    {
        /* pass invalid frontend */
        status = HDISetLnbPolarisationXt(INVALID_FRONTEND, DEVICE_NO, signal_polarisation);

        if(status == PARAMETER_ERROR)
        {
            /* PASS case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_2",
                             "HDISetLnbPolarisationXt - PARAMETER_ERROR, DEVICE_NO=[%u], front_end=[%u], polarisation=[%u], status=[%u]\n",
                             DEVICE_NO, INVALID_FRONTEND, signal_polarisation, status));
            status = OK;
        }
        else
        {
            /* FAIL case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_2",
                             "HDISetLnbPolarisationXt , DEVICE_NO=[%u], front_end=[%u], polarisation=[%u], status=[%u]\n",
                             DEVICE_NO, INVALID_FRONTEND, signal_polarisation, status));
        }
    }

    return(status);
}



/*******************************************************************************
*
*  Function Name   : Frontend_TestCase_3
*
*  Description     : With valid (SAT) frontend type and with all polarisation type
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives Frontend test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Frontend_TestCase_3(ULONG testcase_id)
{
    STATUS              status                  = NOT_OK;
    POLARISATION         signal_polarisation;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Frontend_TestCase_3",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /*passing all polarisation*/
    for(signal_polarisation = 0; signal_polarisation <= HORIZONTAL; signal_polarisation++)
    {
        /* pass satellite frontend */
        status = HDISetLnbPolarisationXt(SATELLITE, DEVICE_NO, signal_polarisation);

        if(status == OK)
        {
            /* PASS case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_3",
                             "HDISetLnbPolarisationXt - PARAMETER_ERROR, DEVICE_NO=[%u], front_end=[%u], polarisation=[%u], status=[%u]\n",
                             DEVICE_NO, SATELLITE, signal_polarisation, status));
        }
        else
        {
            /* FAIL case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_3",
                             "HDISetLnbPolarisationXt , DEVICE_NO=[%u], front_end=[%u], polarisation=[%u], status=[%u]\n",
                             DEVICE_NO, SATELLITE, signal_polarisation, status));
        }
    }

    return(status);
}


/*******************************************************************************
*
*  Function Name   : Frontend_TestCase_4
*
*  Description     : With all frontend types and with invalid tone
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives Frontend test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Frontend_TestCase_4(ULONG testcase_id)
{
    STATUS              status        = NOT_OK;
    RF_FRONT_ENDS       front_end;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Frontend_TestCase_4",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /*passing all frontend types*/
    for(front_end = SATELLITE; front_end <= MEMORY; front_end++)
    {
        /* pass invalid tone */
        status = HDIActivateLnb22KHzToneXt(front_end, DEVICE_NO, INVALID_TONE);

        if(status == PARAMETER_ERROR)
        {
            /* PASS case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_4",
                             "HDIActivateLnb22KHzToneXt - PARAMETER_ERROR, DEVICE_NO=[%u], front_end=[%u], tone=[%u], status=[%u]\n",
                             DEVICE_NO, front_end, INVALID_TONE, status));
            status = OK;
        }
        else
        {
            /* FAIL case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_4",
                             "HDIActivateLnb22KHzToneXt , DEVICE_NO=[%u], front_end=[%u], tone=[%u], status=[%u]\n",
                             DEVICE_NO, front_end, INVALID_TONE, status));
        }
    }

    return(status);
}


/*******************************************************************************
*
*  Function Name   : Frontend_TestCase_5
*
*  Description     : With invalid frontend type and with all tone types
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives Frontend test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Frontend_TestCase_5(ULONG testcase_id)
{
    STATUS         status     = NOT_OK;
    BOOLEAN     state;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Frontend_TestCase_5",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /*passing all tone types*/
    for(state = 0; state < INVALID_TONE; state++)
    {
        /* pass invalid frontend */
        status = HDIActivateLnb22KHzToneXt(INVALID_FRONTEND, DEVICE_NO, state);

        if(status == PARAMETER_ERROR)
        {
            /* PASS case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_5",
                             "HDIActivateLnb22KHzToneXt - PARAMETER_ERROR, DEVICE_NO=[%u], front_end=[%u], tone=[%u], status=[%u]\n",
                             DEVICE_NO, INVALID_FRONTEND, state, status));
            status = OK;
        }
        else
        {
            /* FAIL case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_5",
                             "HDIActivateLnb22KHzToneXt , DEVICE_NO=[%u], front_end=[%u], tone=[%u], status=[%u]\n",
                             DEVICE_NO, INVALID_FRONTEND, state, status));
        }
    }

    return(status);
}


/*******************************************************************************
*
*  Function Name   : Frontend_TestCase_6
*
*  Description     : With valid (SAT) frontend type and with all tone types
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives Frontend test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Frontend_TestCase_6(ULONG testcase_id)
{
    STATUS         status    = NOT_OK;
    BOOLEAN     state;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Frontend_TestCase_6",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    /*passing all tone types*/
    for(state = 0; state < INVALID_TONE; state++)
    {
        /* pass satellite frontend */
        status = HDIActivateLnb22KHzToneXt(SATELLITE, DEVICE_NO, state);

        if(status == OK)
        {
            /* PASS case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_6",
                             "HDIActivateLnb22KHzToneXt , DEVICE_NO=[%u], front_end=[%u], tone=[%u], status=[%u]\n",
                             DEVICE_NO, SATELLITE, state, status));
        }
        else
        {
            /* FAIL case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_6",
                             "HDIActivateLnb22KHzToneXt , DEVICE_NO=[%u], front_end=[%u], tone=[%u], status=[%u]\n",
                             DEVICE_NO, SATELLITE, state, status));
        }
    }

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Frontend_TestCase_7
*
*  Description     : With all modulation params and with invalid rate params
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives Frontend test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Frontend_TestCase_7(ULONG testcase_id)
{
    STATUS         status     = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Frontend_TestCase_7",
                     "Entry, testcase_id:[%u]\n", testcase_id));

    status = HDIActivateRfFrontEndXt(7, SATELLITE, 0);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_7", "status=[%u]", status));

    /*passing all MODULATION_PARAMS and invalid RATE_PARAMS */
    status = HDIRequestSatLockXt(DEVICE_NO, &modulation_p, NULL);

    if(status == PARAMETER_ERROR)
    {
        /* PASS case */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_7",
                         "HDIRequestSatLockXt - PARAMETER_ERROR, DEVICE_NO=[%u], frequency=[%u], modulation=[%u], status=[%u]\n",
                         DEVICE_NO, modulation_p.frequency, modulation_p.modulation, status));
        status = OK;
    }
    else
    {
        /* FAIL case */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_7",
                         "HDIRequestSatLockXt , DEVICE_NO=[%u], frequency=[%u], modulation=[%u], status=[%u]\n",
                         DEVICE_NO, modulation_p.frequency, modulation_p.modulation, status));
    }

    HDIDeactivateRfFrontEndXt(7, SATELLITE, 0);
    //DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_7", "status=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Frontend_TestCase_8
*
*  Description     : With invalid modulation params and with valid rate params
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives Frontend test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Frontend_TestCase_8(ULONG testcase_id)
{
    STATUS        status              = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Frontend_TestCase_8",
    "Entry, testcase_id:[%u]\n", testcase_id));

    status = HDIActivateRfFrontEndXt(8, SATELLITE, 0);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_8", "status=[%u]", status));

    /* passing invalid MODULATION_PARAMS and valid RATE_PARAMS */
    status = HDIRequestSatLockXt(DEVICE_NO, NULL, &rate_p);

    if(status == PARAMETER_ERROR)
    {
        /* PASS case */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_8",
        "HDIRequestSatLockXt - PARAMETER_ERROR, DEVICE_NO=[%u], symbol_rate=[%u], code_rate=[%u], status=[%u]\n",
        DEVICE_NO, rate_p.symbol_rate, rate_p.code_rate, status));
        status = OK;
    }
    else
    {
        /* FAIL case */
        DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_8",
        "HDIRequestSatLockXt - PARAMETER_ERROR, DEVICE_NO=[%u], symbol_rate=[%u], code_rate=[%u], status=[%u]\n",
        DEVICE_NO, rate_p.symbol_rate, rate_p.code_rate, status));
    }

    HDIDeactivateRfFrontEndXt(8, SATELLITE, 0);
    //DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_8", "status=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Frontend_TestCase_9
*
*  Description     : With valid modulation params and with valid rate params
*                    [PRE CONDITION] : NONE
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives Frontend test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Frontend_TestCase_9(ULONG testcase_id)
{
    STATUS                                status                 = NOT_OK;
    UBYTE                                 err;
    DROID_CallbackHandle                lockcallback;
    DROID_CallbackHandle                unlockcallback;
    HDI_PL_SAT_FRONT_END_LOCKED_XT         lockpayload;
    HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT     unlockpayload;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Frontend_TestCase_9",
    "Entry, testcase_id:[%u]\n", testcase_id));

    lockcallback     = Droid_Register_Function(HDI_EV_SAT_FRONT_END_LOCKED_XT, FRONT_LockStatus_Callback);
    unlockcallback     = Droid_Register_Function(HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT, FRONT_UnlockStatus_Callback);

    lockcallback->param     = shim_memory_alloc(sizeof(HDI_PL_SAT_FRONT_END_LOCKED_XT));
    unlockcallback->param     = shim_memory_alloc(sizeof(HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT));

    lockcallback->droid_sem        = droid_fe_tune_sem;
    unlockcallback->droid_sem    = droid_fe_tune_sem;

    status = HDIActivateRfFrontEndXt(9, SATELLITE, 0);
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_9", "status=[%u]", status));

    /* passing valid MODULATION_PARAMS and valid RATE_PARAMS */
    status = HDIRequestSatLockXt(DEVICE_NO, &modulation_p, &rate_p);

    OSSemPend(droid_fe_tune_sem, 0, &err);

    if(lockcallback->ret_value == OK)
    {
        memcpy(&lockpayload, lockcallback->param, sizeof(HDI_PL_SAT_FRONT_END_LOCKED_XT));

        if(status == OK)
        {
            /* PASS case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_9",
            "HDIRequestSatLockXt , DEVICE_NO=[%u], frequency=[%u], modulation=[%u], symbol_rate=[%u], code_rate=[%u], status=[%u]\n",
            DEVICE_NO, modulation_p.frequency, modulation_p.modulation, rate_p.symbol_rate, rate_p.code_rate, status));
        }
        else
        {
            /* FAIL case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_9",
            "HDIRequestSatLockXt , DEVICE_NO=[%u], frequency=[%u], modulation=[%u], symbol_rate=[%u], code_rate=[%u], status=[%u]\n",
            DEVICE_NO, modulation_p.frequency, modulation_p.modulation, rate_p.symbol_rate, rate_p.code_rate, status));
        }
    }
    else
    {
        memcpy(&unlockpayload, unlockcallback->param, sizeof(HDI_PL_SAT_FRONT_END_NOT_LOCKED_XT));
    }

    shim_memory_free(lockcallback->param);
    shim_memory_free(unlockcallback->param);

    status = Droid_Unregister_Function(HDI_EV_SAT_FRONT_END_LOCKED_XT, FRONT_LockStatus_Callback);
    status = Droid_Unregister_Function(HDI_EV_SAT_FRONT_END_NOT_LOCKED_XT, FRONT_UnlockStatus_Callback);

    HDIDeactivateRfFrontEndXt(9, SATELLITE, 0);
    //DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_9", "status=[%u]", status));

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Frontend_TestCase_10
*
*  Description     : With all LNB type
*                    [PRE CONDITION] : Polarisation - VERTICAL; Tone - OFF
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives Frontend test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Frontend_TestCase_10(ULONG testcase_id)
{
    STATUS      status                 = NOT_OK;
    ULONG       selected_lnb;
    BOOLEAN     activate22KHztone      = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Frontend_TestCase_10",
    "Entry, testcase_id:[%u]\n", testcase_id));

    /*passing all LNB types*/
    for(selected_lnb = 0; selected_lnb < SELECT_LNB_NONE; selected_lnb++)
    {
        /* pass vertical polarisation and tone off */
        status = SendDiseqcCommand(DEVICE_NO, selected_lnb, activate22KHztone,VERTICAL);

        if(status == OK)
        {
            /* PASS case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_10",
            "SendDiseqcCommand - OK, DEVICE_NO=[%u], selected_lnb=[%u], activate22KHztone=[%u], polarisation=[%u], status=[%u]\n",
            DEVICE_NO, selected_lnb, activate22KHztone, VERTICAL, status));
        }
        else
        {
            /* FAIL case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_10",
            "SendDiseqcCommand , DEVICE_NO=[%u], selected_lnb=[%u], activate22KHztone=[%u], polarisation=[%u], status=[%u]\n",
            DEVICE_NO, selected_lnb, activate22KHztone, VERTICAL, status));
        }
    }

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Frontend_TestCase_11
*
*  Description     : With all LNB type
*                    [PRE CONDITION] : Polarisation - HORIZONTAL; Tone - OFF
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives Frontend test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Frontend_TestCase_11(ULONG testcase_id)
{
    STATUS      status                = NOT_OK;
    ULONG       selected_lnb;
    BOOLEAN     activate22KHztone     = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Frontend_TestCase_11",
    "Entry, testcase_id:[%u]\n", testcase_id));

    /*passing all LNB types*/
    for(selected_lnb = 0; selected_lnb < SELECT_LNB_NONE; selected_lnb++)
    {
        /* pass horizontal polarisation and tone off */
        status = SendDiseqcCommand(DEVICE_NO, selected_lnb, activate22KHztone,HORIZONTAL);

        if(status == OK)
        {
            /* PASS case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_11",
            "SendDiseqcCommand - OK, DEVICE_NO=[%u], selected_lnb=[%u], activate22KHztone=[%u], polarisation=[%u], status=[%u]\n",
            DEVICE_NO, selected_lnb, activate22KHztone, HORIZONTAL, status));
        }
        else
        {
            /* FAIL case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_11",
            "SendDiseqcCommand , DEVICE_NO=[%u], selected_lnb=[%u], activate22KHztone=[%u], polarisation=[%u], status=[%u]\n",
            DEVICE_NO, selected_lnb, activate22KHztone, HORIZONTAL, status));
        }
    }

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Frontend_TestCase_12
*
*  Description     : With all LNB type
*                    [PRE CONDITION] : Polarisation - VERTICAL; Tone - ON
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives Frontend test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Frontend_TestCase_12(ULONG testcase_id)
{
    STATUS      status                    = NOT_OK;
    ULONG       selected_lnb;
    BOOLEAN     activate22KHztone         = 1;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Frontend_TestCase_12",
    "Entry, testcase_id:[%u]\n", testcase_id));

    /*passing all LNB types*/
    for(selected_lnb = 0; selected_lnb < SELECT_LNB_NONE; selected_lnb++)
    {
        /* pass vertical polarisation and tone on */
        status = SendDiseqcCommand(DEVICE_NO, selected_lnb, activate22KHztone,VERTICAL);

        if(status == OK)
        {
            /* PASS case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_12",
            "SendDiseqcCommand - OK, DEVICE_NO=[%u], selected_lnb=[%u], activate22KHztone=[%u], polarisation=[%u], status=[%u]\n",
            DEVICE_NO, selected_lnb, activate22KHztone, VERTICAL, status));
        }
        else
        {
            /* FAIL case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_12",
            "SendDiseqcCommand , DEVICE_NO=[%u], selected_lnb=[%u], activate22KHztone=[%u], polarisation=[%u], status=[%u]\n",
            DEVICE_NO, selected_lnb, activate22KHztone, VERTICAL, status));
        }
    }

    return(status);
}

/*******************************************************************************
*
*  Function Name   : Frontend_TestCase_13
*
*  Description     : With all LNB type
*                    [PRE CONDITION] : Polarisation - HORIZONTAL; Tone - ON
*                    [POST CONDITION]: NONE
*
*  Parameters      : [IN] ULONG testcase_id, gives Frontend test case id.
*
*  Changes         : None.
*
*  Returns         : STATUS - OK / NOT_OK.
*
******************************************************************************/
STATUS Frontend_TestCase_13(ULONG testcase_id)
{
    STATUS      status                    = NOT_OK;
    ULONG       selected_lnb;
    BOOLEAN     activate22KHztone         = 1;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "Frontend_TestCase_13",
    "Entry, testcase_id:[%u]\n", testcase_id));

    /*passing all LNB types*/
    for(selected_lnb = 0; selected_lnb < SELECT_LNB_NONE; selected_lnb++)
    {
        /* pass horizontal polarisation and tone on */
        status = SendDiseqcCommand(DEVICE_NO, selected_lnb, activate22KHztone,HORIZONTAL);

        if(status == OK)
        {
            /* PASS case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_13",
            "SendDiseqcCommand - OK, DEVICE_NO=[%u], selected_lnb=[%u], activate22KHztone=[%u], polarisation=[%u], status=[%u]\n",
            DEVICE_NO, selected_lnb, activate22KHztone, HORIZONTAL, status));
        }
        else
        {
            /* FAIL case */
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "Frontend_TestCase_13",
            "SendDiseqcCommand , DEVICE_NO=[%u], selected_lnb=[%u], activate22KHztone=[%u], polarisation=[%u], status=[%u]\n",
            DEVICE_NO, selected_lnb, activate22KHztone, HORIZONTAL, status));
        }
    }

    return(status);
}

