/******************************************************************************
 * Copyright (c) Synamedia Limited 2021
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************************
 * Project Name      : xAppHelper Test Framework
 * File Name         : xAppTestFrameworkMain.cpp
 * Author            : Kandasamy M
 * Description       : This File contains functionalities of xapp helper
 *                     Test Framework Main Application
 ******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <iostream>
#include <sstream>
#include <unistd.h>
#include <string>
#include <stdbool.h>
#include <semaphore.h>
#include <errno.h>
#include "xapp_helper.h"

#ifdef ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP
#include "NetflixStubCallback.h"
#endif /* ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP */

#ifdef ENABLE_METRO_PRE_INTEGRATED_OTT_APP
#include "MetroStubCallback.h"
#endif /* ENABLE_METRO_PRE_INTEGRATED_OTT_APP */

#ifdef ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP
#include "YouTubeStubCallback.h"
#endif /* ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP */

#include "xAppTestFrameworkDefs.h"

using std::string;
using std::cin;
using std::cout;
using std::endl;


/*******************************************
 *** Global/Static Variable Declarations ***
 ******************************************/

/* @brief f_xAppinitalized xapp helper Initialized Flag */
int                f_xAppinitalized                     = XAPPTEST_NOT_INITIALIZED;

/* @brief f_app_callbacks Variable holding Callback API's of OTT Applications. */
txApp_callbacks f_app_callbacks[XAPPTEST_MAX_NO_OF_APPS]= {NULL};

/* @brief f_pAppInfo Variable holding OTT Application Information. */
Xapp_info*          f_pAppInfo                          = NULL;

/* @brief g_appState Variable holding OTT Application State. */
uint32_t            g_appState                          = XAPP_STATE_KILLED;

/* @brief g_appStateSem Semaphore to Syncronize OTT Application State. */
sem_t               g_appStateSem;

#ifdef ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP

/* @brief f_location Variable holding Netflix Application Location. */
char  f_location[XAPPTEST_MAX_LOCATION_SIZE]                 = {"/applications/Netflix/bin/netflix/netflix"};

/* @brief f_defaultAppParam Variable holding Default Netflix Application Parameter. */
char  f_defaultAppParam[XAPPTEST_MAX_APP_LAUNCH_PARAM_SIZE]  = \
    {"--ui-query-string=iid=99&additionalDataUrl=http%3A%2F%2Flocalhost%3A56789%2Fapps%2FNetflix%2Fdial_data"};

/* @brief f_defaultAppPayload Variable holding Default Netflix Application Payload. */
char  f_defaultAppPayload[XAPPTEST_MAX_APP_LAUNCH_PARAM_SIZE]= \
    {"--ui-query-string=m=http%3A%2F%2Fapi-global.netflix.com%2Fcatalog%2Ftitles%2Fmovies%2F70204286&iid=99"};

#endif /* ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP */

#ifdef ENABLE_METRO_PRE_INTEGRATED_OTT_APP

/* @brief f_location Variable holding Metro Application Location. */
char  f_location[XAPPTEST_MAX_LOCATION_SIZE]                 = {"/applications/WPEBrowser/Metro"};

/* @brief f_defaultAppParam Variable holding Default Metro Application Parameter. */
char  f_defaultAppParam[XAPPTEST_MAX_APP_LAUNCH_PARAM_SIZE]  = {" "};

/* @brief f_defaultAppPayload Variable holding Default Metro Application Payload. */
char  f_defaultAppPayload[XAPPTEST_MAX_APP_LAUNCH_PARAM_SIZE]= {" "};

#endif /* ENABLE_METRO_PRE_INTEGRATED_OTT_APP */

#ifdef ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP

/* @brief f_location Variable holding YouTube Application Location. */
char  f_location[XAPPTEST_MAX_LOCATION_SIZE]                 = {"/applications/cobalt/cobalt"};

/* @brief f_defaultAppParam Variable holding Default YouTube Application Parameter. */
char  f_defaultAppParam[XAPPTEST_MAX_APP_LAUNCH_PARAM_SIZE]  = \
    {"--url=https://www.youtube.com/tv?launch=menu&additionalDataUrl=http%3A%2F%2Flocalhost%3A56789%2Fapps%2FYouTube%2Fdial_data%23%2F"};

/* @brief f_defaultAppPayload Variable holding Default YouTube Application Payload. */
char  f_defaultAppPayload[XAPPTEST_MAX_APP_LAUNCH_PARAM_SIZE]= \
    {"v=ABC0aBcdEFg&additionalDataUrl=http%3A%2F%2Flocalhost%3A56789%2Fapps%2FYouTube%2Fdial_data%3F"};

#endif /* ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP */


/************************************
 *** Static Function Declarations ***
 ***********************************/

/* @brief xAppStandAloneInit() Initializes xapp helper Standalone Test Framework.
 * @param None.
 * @return XAPPTEST_INITIALIZED on Success & XAPPTEST_NOT_INITIALIZED on failure.
 */
static int xAppStandAloneInit();

/* @brief xAppStandAloneTerm() Terminates xapp helper Standalone Test Framework.
 * @param xAppTermLevel - xapp helper Standalone Test Framework termination level.
 * @return None.
 */
static void xAppStandAloneTerm(int xAppTermLevel);

/* @brief processModifySettingsRequest() Processes Modify Settings Data Request.
 * @param None.
 * @return XAPPTEST_STATUS_FAILED on Success & XAPPTEST_STATUS_SUCCESS on failure.
 */
static int processModifySettingsRequest(const unsigned char *appName);

/**
 * @brief processSendKeyRequest() Processes Send Key Request.
 * @param keyFIFOIntfObj - Key FIFO Interface Object.
 * @return XAPPTEST_STATUS_FAILED on Success & XAPPTEST_STATUS_SUCCESS on failure.
 */
static int processSendKeyRequest(const unsigned char *appName);

/**
 * @brief waitOnAppStateSyncSemaphore() Waits on App State Sync Semaphore for given timeout.
 * @param timeSecs - Timeout in Seconds.
 * @return true on Success & false on failure.
 */
static bool waitOnAppStateSyncSemaphore(int timeSecs);

/**
 * @brief isAppSelfExitRequested() Checks whether App Self Exit is Requested.
 * @param pAppParam - Application Launch Parameter.
 * @return true on Success & false on failure.
 */
static bool isAppSelfExitRequested(char *pAppParam);

/************************************
 *** Global Function Definitions ***
 ***********************************/

int main()
{
    char    choice                  = ' ';
    int     xAppInitLevel           = XAPPTEST_NOT_INITIALIZED;
    int32_t retStatus               = XAPPTEST_STATUS_FAILED;
    char    appName[XAPP_NAME_SIZE] = {0};
#ifdef ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP
    sprintf(appName, XAPP_NAME_NETFLIX);
#endif/* ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP */

#ifdef ENABLE_METRO_PRE_INTEGRATED_OTT_APP
    sprintf(appName, XAPP_NAME_METRO);
#endif /* ENABLE_METRO_PRE_INTEGRATED_OTT_APP */

#ifdef ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP
    sprintf(appName, XAPP_NAME_YOUTUBE);
#endif /* ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP */

    cout << "Init: " << f_xAppinitalized << endl;

    xAppInitLevel = xAppStandAloneInit();
    if (XAPPTEST_INITIALIZED != xAppInitLevel)
    {
        exit(0);
    }

    f_xAppinitalized = XAPPTEST_INITIALIZED;
    cout << "Init: " << f_xAppinitalized << endl;
    while (true)
    {
#ifdef ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP
        cout << endl;
        cout << "============================================== " << endl;
        cout << "==== XAPPHELPER NETFLIX TEST App Options ===== " << endl;
        cout << "============================================== " << endl;
        cout << "1 - Launch Netflix with Default params         " << endl;
        cout << "2 - Req State Change for Netflix App           " << endl;
        cout << "3 - Send Keys to Netflix App Selected          " << endl;
        cout << "4 - Reset Netflix App                          " << endl;
        cout << "5 - Send update Payload for Netflix App        " << endl;
        cout << "6 - Modify Settings Data Selected              " << endl;
        cout << "7 - Exit Test Framework                        " << endl;
        cout << "============================================== " << endl;
#endif/* ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP */
#ifdef ENABLE_METRO_PRE_INTEGRATED_OTT_APP
        cout << endl;
        cout << "============================================== " << endl;
        cout << "==== XAPPHELPER METRO TEST App Options ======= " << endl;
        cout << "============================================== " << endl;
        cout << "1 - Launch Metro App                           " << endl;
        cout << "2 - Req State Change for Metro App             " << endl;
        cout << "3 - Send Keys to Metro App Selected            " << endl;
        cout << "4 - Reset Metro App                            " << endl;
        cout << "5 - Send update Payload for Metro App          " << endl;
        cout << "6 - Modify Settings Data Selected              " << endl;
        cout << "7 - Exit Test Framework                        " << endl;
        cout << "============================================== " << endl;
#endif/* ENABLE_METRO_PRE_INTEGRATED_OTT_APP */
#ifdef ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP
        cout << endl;
        cout << "============================================== " << endl;
        cout << "==== XAPPHELPER YOUTUBE TEST App Options ===== " << endl;
        cout << "============================================== " << endl;
        cout << "1 - Launch YouTube App                         " << endl;
        cout << "2 - Req State Change for YouTube App           " << endl;
        cout << "3 - Send Keys to YouTube App Selected          " << endl;
        cout << "4 - Reset YouTube App                          " << endl;
        cout << "5 - Send update Payload for YouTube App        " << endl;
        cout << "6 - Modify Settings Data Selected              " << endl;
        cout << "7 - Exit Test Framework                        " << endl;
        cout << "============================================== " << endl;
#endif/* ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP */
        cout << "Enter Your Choice: " << endl;
        cin >> choice;
        switch (choice)
        {
            case '1':
            {
                if (XAPP_STATE_KILLED == g_appState)
                {
                    uint32_t appState       = XAPP_STATE_KILLED;
                    char launchOption       = 0;
                    char launchParams[XAPPTEST_MAX_APP_LAUNCH_PARAM_SIZE] = {0};
                    char location[XAPPTEST_MAX_LOCATION_SIZE]             = {0};
                    bool appSelfExitNeeded = false;
                    string appParam = string();
                    cout << "=======================================" << endl;
                    cout << "1 - Launch Options for "<< appName <<"  " <<endl;
                    cout << "=======================================" << endl;
                    cout << "1 - ACTIVE  State                      " << endl;
                    cout << "2 - SUSPEND State                      " << endl;
                    cout << "=======================================" << endl;
                    cout << "Enter Launch Mode: " << endl;
                    cin >> launchOption;
                    switch (launchOption)
                    {
                        case '1':
                        {
                            cout << "============================= " << endl;
                            cout << appName <<" Launch to ACTIVE" <<  endl;
                            cout << "============================= " << endl;
                            cout << "Enter: App Launch Param: " << endl;
                            appState = XAPP_STATE_ACTIVE;
                        }
                        break;

                        case '2':
                        {
                            cout << "============================= " << endl;
                            cout << appName << " Launch to SUSPEND" << endl;
                            cout << "============================= " << endl;
                            cout << "Enter: App Launch Param: " << endl;
                            appState = XAPP_STATE_SUSPENDED;
                        }
                        break;

                        default:
                        {
                            cout << "INVALID Launch option" << endl;
                        }
                    }

                    if (XAPP_STATE_KILLED != appState)
                    {
                        cin.ignore();
                        std::getline(cin, appParam);
                        cout << "----------------------------- " << endl;

                        if (true != appParam.empty())
                        {
                            int len = appParam.length();
                            memset(launchParams, 0, XAPPTEST_MAX_APP_LAUNCH_PARAM_SIZE);
                            strncpy((char*)launchParams, appParam.c_str(), len);
                            launchParams[len] = '\0';
                            cout << "Launch: launchParams:" << launchParams << endl;
                        }
                        else
                        {
                            strcpy(launchParams, f_defaultAppParam);
                            cout << "App Launch Param is Empty, so filled with Default Launch Param:" << launchParams << endl;
                        }

                        appSelfExitNeeded = isAppSelfExitRequested(launchParams);

                        sprintf(location, f_location);
                        cout << "Launch: location:" << location << endl;
                        cout << "Launch: launchParams:" << launchParams << endl;
                        cout << "Launch: appState:" << appState << endl;
                        retStatus = f_pAppInfo->api.launchApp((const unsigned char*)appName,
                                                                appState,
                                                                (const unsigned char*) location,
                                                                (const unsigned char*) launchParams,
                                                                f_app_callbacks[0].m_notifyCb);
                        if (0 == retStatus)
                        {
                            cout << "Successfully Requested Launch for appName:" << appName << " State:" << appState << endl;
                            if (true == waitOnAppStateSyncSemaphore(XAPPTEST_MAX_APP_STATE_WAIT_TIME))
                            {
                                if (g_appState == appState)
                                {
                                    cout << "Successfully Launched app:" << appName << " to State:" << g_appState << endl;
                                }
                                else
                                {
                                    g_appState = appState;
                                    cout << "Didn't Receive App State Confirmation. Temporarily updating " << appName << " App to State:" << g_appState << endl;
                                }
                            }
                            else
                            {
                                g_appState = appState;
                                cout << "Cannot Wait for App State Sync. Temporarily updating " << appName << " App to State:" << g_appState << endl;
                            }

                            if (true == appSelfExitNeeded)
                            {
                                cout << "Self Exit Requested for " << appName << ". Waiting for Confirmation..." << endl;

                                appState = XAPP_STATE_KILLED;
                                if (true == waitOnAppStateSyncSemaphore(XAPPTEST_MAX_APP_STATE_WAIT_TIME))
                                {
                                    if (g_appState == appState)
                                    {
                                        cout << "Successfully Exited app:" << appName << " due to Self Exit." << endl;
                                    }
                                    else
                                    {
                                        g_appState = appState;
                                        cout << "Didn't Receive Self Exit Confirmation. Temporarily updating " << appName << " App to State:" << g_appState << endl;
                                    }
                                }
                                else
                                {
                                    g_appState = appState;
                                    cout << "Cannot Wait for App Self Exit Sync. Temporarily updating " << appName << " App to State:" << g_appState << endl;
                                }
                            }
                        }
                        else
                        {
                            cout << "Failed to Launch " << appName << " to State:" << appState << endl;
                            g_appState = XAPP_STATE_KILLED;
                        }
                    }
                }
                else
                {
                    cout << appName << " App is already Launched & It's Current State:" << g_appState << endl
                         << "App's Current State can be Changed using Menu Option 2..." << endl;
                }
            }
            break;

            case '2':
            {
                if ((XAPP_STATE_SUSPENDED == g_appState) || (XAPP_STATE_ACTIVE == g_appState))
                {
                    char stateOption        = 0;
                    uint32_t appState       = XAPPTEST_INVALID_VALUE;
                    uint32_t exitReason     = XAPP_REASON_RESERVED;
                    char launchParams[XAPPTEST_MAX_APP_LAUNCH_PARAM_SIZE] = {0};
                    string appParam = string();
                    bool appSelfExitNeeded = false;
                    cout << "=======================================" << endl;
                    cout << "2 - " << appName << " App State Change Options " << endl;
                    cout << "=======================================" << endl;
                    cout << "1 - ACTIVE  State                      " << endl;
                    cout << "2 - SUSPEND State                      " << endl;
                    cout << "3 - KILLED State                       " << endl;
                    cout << "=======================================" << endl;
                    cout << "Enter State Change Option: " << endl;
                    cin >> stateOption;
                    switch (stateOption)
                    {
                        case '1':
                        {
                            cout << "Enter: Launch Param for ACTIVE State: " << endl;
                            cin.ignore();
                            std::getline(cin, appParam);
                            cout << "---------------------------------------" << endl;
                            appState = XAPP_STATE_ACTIVE;
                            if (true != appParam.empty())
                            {
                                int len = appParam.length();
                                memset(launchParams, 0, XAPPTEST_MAX_APP_LAUNCH_PARAM_SIZE);
                                strncpy((char*)launchParams, appParam.c_str(), len);
                                launchParams[len] = '\0';
                                cout << "Launch: launchParams:" << launchParams << endl;
                            }
                            else
                            {
                                strcpy(launchParams, f_defaultAppParam);
                                cout << "App Launch Param is Empty, so filled with Default Launch Param:" << launchParams << endl;
                            }

                            appSelfExitNeeded = isAppSelfExitRequested(launchParams);
                        }
                        break;
                        case '2':
                        {
                            cout << "SUSPEND State Selected" << endl;
                            cout << "---------------------------------------" << endl;
                            appState = XAPP_STATE_SUSPENDED;
                            exitReason = XAPP_REASON_USER_NAVIGATED_OUT;
                        }
                        break;
                        case '3':
                        {
                            cout << "KILLED State Selected" << endl;
                            cout << "---------------------------------------" << endl;
                            appState = XAPP_STATE_KILLED;
                            exitReason = XAPP_REASON_USER_NAVIGATED_OUT;
                        }
                        break;

                        default:
                        {
                            cout << "INVALID State:" << stateOption << endl;
                            appState = XAPPTEST_INVALID_VALUE;
                        }
                    }
                    if (appState != XAPPTEST_INVALID_VALUE)
                    {
                        cout << appName << " Requested AppState:" << appState << " & Current AppState:" << g_appState << endl;
                        if (g_appState != appState)
                        {
                            retStatus = f_pAppInfo->api.requestAppState((const unsigned char*)appName,
                                                                        (const unsigned char*)launchParams,
                                                                        (uint32_t)appState,
                                                                        (uint32_t)exitReason);
                            if (0 == retStatus)
                            {
                                cout << "Successfully Requested " << appName << " App to State:" << appState << endl;
                                if (true == waitOnAppStateSyncSemaphore(XAPPTEST_MAX_APP_STATE_WAIT_TIME))
                                {
                                    if (g_appState == appState)
                                    {
                                        cout << "Successfully Changed " << appName << " App to State:" << g_appState << endl;
                                    }
                                    else
                                    {
                                        g_appState = appState;
                                        cout << "Didn't Receive App State Confirmation. Temporarily updating " << appName << " App to State:" << g_appState << endl;
                                    }
                                }
                                else
                                {
                                    g_appState = appState;
                                    cout << "Cannot Wait for App State Sync. Temporarily updating " << appName << " App to State:" << g_appState << endl;
                                }

                                if (true == appSelfExitNeeded)
                                {
                                    cout << "Self Exit Requested for " << appName << ". Waiting for Confirmation..." << endl;

                                    appState = XAPP_STATE_KILLED;
                                    if (true == waitOnAppStateSyncSemaphore(XAPPTEST_MAX_APP_STATE_WAIT_TIME))
                                    {
                                        if (g_appState == appState)
                                        {
                                            cout << "Successfully Exited app:" << appName << " due to Self Exit." << endl;
                                        }
                                        else
                                        {
                                            g_appState = appState;
                                            cout << "Didn't Receive Self Exit Confirmation. Temporarily updating " << appName << " App to State:" << g_appState << endl;
                                        }
                                    }
                                    else
                                    {
                                        g_appState = appState;
                                        cout << "Cannot Wait for App Self Exit Sync. Temporarily updating " << appName << " App to State:" << g_appState << endl;
                                    }
                                }
                            }
                            else
                            {
                                cout << "Failed to Change State for " << appName << " App to State:" << appState << endl;
                            }
                        }
                        else
                        {
                            cout << appName << " App is already in Same state. Can't process this request for State:" << appState << endl;
                        }
                    }
                }
                else
                {
                    cout << appName << " App is not launched. Launch the App using Menu Option 1, then request for State Change" << endl;
                }
            }
            break;

            case '3':
            {
                bool apiStatus = false;
                cout << "=========================================" << endl;
                cout << "3 - Send Keys to " << appName << endl;
                cout << "=========================================" << endl;
                if (g_appState == XAPP_STATE_ACTIVE)
                {
                    apiStatus = processSendKeyRequest((const unsigned char*)appName);
                    if (0 == apiStatus)
                    {
                        cout << "Successfully Processed Send Keys Request." << endl;
                    }
                    else
                    {
                        cout << "Failed to Process Send Keys Request." << endl;
                    }
                }
                else
                {
                    cout << appName << " App is not in active state" << endl;
                }
            }
            break;

            case '4':
            {
                cout << "====================================== "<< endl;
                cout << "4 - Reset " << appName << endl;
                cout << "======================================"<< endl;
                retStatus = f_pAppInfo->api.resetApp((const unsigned char*)appName,f_app_callbacks[0].m_resetCb);
                if (0 == retStatus)
                {
                    cout << "Successfully Processed App Reset Request." << endl;
                }
                else
                {
                    cout << "Failed to Process App Reset Request." << endl;
                }
            }
            break;

            case '5':
            {
                char payloadOption = 0;
                unsigned char payLoadType[XAPPTEST_MAX_PAYLOAD_TYPE_SIZE] = {0};
                string appPayload = string();
                int len = 0;

                memset(payLoadType, 0, XAPPTEST_MAX_PAYLOAD_TYPE_SIZE);

                cout << "=======================================" << endl;
                cout << "5 - Send Payload Options for " << appName << endl;
                cout << "=======================================" << endl;
                cout << "1 - DIAL Parameter Update              " << endl;
                cout << "2 - Browser App Parameter Update       " << endl;
                cout << "=======================================" << endl;
                cout << "Enter Send Payload option: " << endl;

                cin >> payloadOption;

                switch (payloadOption)
                {
                    case '1':
                    {
                        len = strlen(XAPP_PAYLOAD_TYPE_DIAL_LAUNCH_PARAM_UPDATE);
                        strncpy((char*)payLoadType, XAPP_PAYLOAD_TYPE_DIAL_LAUNCH_PARAM_UPDATE, len);
                        payLoadType[len] = '\0';
                    }
                    break;

                    case '2':
                    {
                        len = strlen(XAPP_PAYLOAD_TYPE_METRO_LAUNCH_PARAM_UPDATE);
                        strncpy((char*)payLoadType, XAPP_PAYLOAD_TYPE_METRO_LAUNCH_PARAM_UPDATE, len);
                        payLoadType[len] = '\0';
                    }
                    break;

                    default:
                    {
                        cout << "INVALID Payload Option:" << payloadOption << endl;
                    }
                    break;
                }

                len = strlen((const char*)payLoadType);

                if (0 != len)
                {
                    cout << "=======================================" << endl;
                    cout << "Send " << payLoadType << " Payload" << endl;
                    cout << "=======================================" << endl;
                    cout << "Enter: App Payload to Update:" << endl;
                    cin.ignore();
                    std::getline(cin, appPayload);
                    cout << "---------------------------------------" << endl;

                    if (true == appPayload.empty())
                    {
                        appPayload = string(f_defaultAppPayload);
                        cout << "Update Payload is Empty, so filled with Default App Payload:" << appPayload << endl;
                    }
                    retStatus = f_pAppInfo->api.sendPayload((const unsigned char *)appName,
                                                            (const unsigned char *)payLoadType,
                                                            (const uint32_t)appPayload.length(),
                                                            (const unsigned char *)appPayload.c_str(),
                                                            f_app_callbacks[0].m_payloadCb);
                    if (0 == retStatus)
                    {
                        cout << "Successfully Sent Payload for " << appName << endl;
                    }
                    else
                    {
                        cout << "Failed to send Payload for " << appName << endl;
                    }
                }
            }
            break;

            case '6':
            {
                bool apiStatus = 0;
                cout << "===================================== " << endl;
                cout << "6 - Modify Settings Data Selected     " << endl;
                cout << "===================================== " << endl;
                apiStatus = processModifySettingsRequest((const unsigned char*)appName);
                if (0 != apiStatus)
                {
                    cout << "Failed to Process Settings Change Data Request." << endl;
                }
                else
                {
                    cout << "Successfully Processed Settings Change Data Request." << endl;
                }
            }
            break;

            case '7':
            {
                uint32_t appState       = XAPP_STATE_KILLED;
                uint32_t exitReason     = XAPP_REASON_USER_NAVIGATED_OUT;
                char launchParams[XAPPTEST_MAX_APP_LAUNCH_PARAM_SIZE] = {0};

                cout << "====================================== "<< endl;
                cout << "7 - Exit Test Framework                "<< endl;
                cout << "====================================== "<< endl;

                if (appState != g_appState)
                {
                    cout << appName << " Current AppState:" << g_appState << ". Sending Request to Kill the App.." << endl;
                    retStatus = f_pAppInfo->api.requestAppState((const unsigned char*)appName,
                                                                (const unsigned char*)launchParams,
                                                                (uint32_t)appState,
                                                                (uint32_t)exitReason);
                    if (0 == retStatus)
                    {
                        cout << "Successfully Requested " << appName << " App to State:" << appState << endl;
                        if (true == waitOnAppStateSyncSemaphore(XAPPTEST_MAX_APP_STATE_WAIT_TIME))
                        {
                            if (g_appState == appState)
                            {
                                cout << "Successfully Changed " << appName << " App to State:" << g_appState << endl;
                            }
                            else
                            {
                                g_appState = appState;
                                cout << "Didn't Receive App State Confirmation. Temporarily updating " << appName << " App to State:" << g_appState << endl;
                            }
                        }
                        else
                        {
                            g_appState = appState;
                            cout << "Cannot Wait for App State Sync. Temporarily updating " << appName << " App to State:" << g_appState << endl;
                        }
                    }
                    else
                    {
                        cout << "Failed to Change State for " << appName << " App to State:" << appState << endl;
                    }
                }

                /* Request for xApp Test Framework Termination */
                xAppStandAloneTerm(XAPPTEST_INITIALIZED);
                exit(0);
            }
            break;

            default:
            {
                printf("\n Enter valid choice\n");
            }
            break;
        }
        fflush(stdin);
        cout << "Wait for Options Menu..." << endl;
        sleep(XAPPTEST_APP_MENU_OPTION_TIMEOUT);
    }
    return 0;
}


/************************************
 *** Static Function Definitions ***
 ***********************************/

/* @brief xAppStandAloneInit() Initializes xapp helper Standalone Test Framework.
 * @param None.
 * @return XAPPTEST_INITIALIZED on Success & XAPPTEST_NOT_INITIALIZED on failure.
 */
static int xAppStandAloneInit()
{
    uint8_t             noOfApps                = XAPPTEST_MAX_NO_OF_APPS; //Make Sure it is in sync with nab.cfg
    int                 xAppInitStatus          = XAPPTEST_NOT_INITIALIZED;
    int32_t             retVal                  = -1;
    int32_t             version                 = 0;
    XAppInterfaceV0     appInterfaceV0          = {0, NULL, NULL};
    Xapp_info*          pAppInfo                = NULL;
    do
    {
        retVal = sem_init(&g_appStateSem, 0, 0);
        if (0 != retVal)
        {
            XAPPTEST_LOG_DBG("INIT: Failed to do create Semaphore State Monitoring, Error:(%d:%s).",
                            errno, strerror(errno));
            break;
        }
        xAppInitStatus = xAppInitStatus | XAPPTEST_SEM_INITIALIZED;

        retVal = xapp_initialize(XAPPTEST_PRIORITY_VALUE);
        if (0 != retVal)
        {
            XAPPTEST_LOG_DBG("INIT: Failed to do xapp_initialize, retVal:%d", retVal);
            break;
        }
        xAppInitStatus = xAppInitStatus | XAPPTEST_XAPP_INITIALIZED;

        retVal =  xapp_get_interface_versions((uint32_t *)&version);
        if (0 != retVal)
        {
            XAPPTEST_LOG_DBG("INIT: Failed to get xapp_get_interface_versions, retval:%d", retVal);
            break;
        }

        pAppInfo = (Xapp_info*)calloc(noOfApps,sizeof(Xapp_info));
        if (NULL == pAppInfo)
        {
            XAPPTEST_LOG_DBG("INIT: Failed to allocate memory for AppInfo.");
            break;
        }
        f_pAppInfo = pAppInfo;

        retVal =  xapp_get_interface(version,(void*)&appInterfaceV0);
        if (0 != retVal)
        {
            XAPPTEST_LOG_DBG("INIT: Failed to get xapp_get_interface, retval:%d ", retVal);
            break;
        }

        if ((NULL != appInterfaceV0.getAppInfo) && (NULL != pAppInfo))
        {
            retVal = appInterfaceV0.getAppInfo(pAppInfo, noOfApps);
            if (0 != retVal)
            {
                XAPPTEST_LOG_DBG("INIT: Failed to get noofApps:%d, retval:%d ", noOfApps, retVal);
                break;
            }

            for(int index = 0; index < noOfApps; index++)
            {
#ifdef ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP
                f_app_callbacks[index].m_notifyCb.confirmAppLaunch            = netflixAppLaunchConfirm;
                f_app_callbacks[index].m_notifyCb.confirmAppState             = netflixAppStateConfirm;
                f_app_callbacks[index].m_notifyCb.keyProcessed                = netflixAppKeyProcessConfirm;
                f_app_callbacks[index].m_notifyCb.exitApp                     = netflixAppExitConfirm;
                f_app_callbacks[index].m_notifyCb.settingsChanged             = netflixAppReportSettingsChange;
                f_app_callbacks[index].m_notifyCb.systemRequest               = netflixSystemRequest;
                f_app_callbacks[index].m_payloadCb.payloadHandled             = netflixAppPayloadHandleConfirm;
                f_app_callbacks[index].m_resetCb.confirmAppReset              = netflixAppResetConfirm;
                f_app_callbacks[index].m_settingsCb.settingsChangeProcessed   = netflixAppSettingsUpdateConfirm;
#endif /* ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP */

#ifdef ENABLE_METRO_PRE_INTEGRATED_OTT_APP
                f_app_callbacks[index].m_notifyCb.confirmAppLaunch            = metroAppLaunchConfirm;
                f_app_callbacks[index].m_notifyCb.confirmAppState             = metroAppStateConfirm;
                f_app_callbacks[index].m_notifyCb.keyProcessed                = metroAppKeyProcessConfirm;
                f_app_callbacks[index].m_notifyCb.exitApp                     = metroAppExitConfirm;
                f_app_callbacks[index].m_notifyCb.settingsChanged             = metroAppReportSettingsChange;
                f_app_callbacks[index].m_notifyCb.systemRequest               = metroSystemRequest;
                f_app_callbacks[index].m_payloadCb.payloadHandled             = metroAppPayloadHandleConfirm;
                f_app_callbacks[index].m_resetCb.confirmAppReset              = metroAppResetConfirm;
                f_app_callbacks[index].m_settingsCb.settingsChangeProcessed   = metroAppSettingsUpdateConfirm;
#endif /* ENABLE_METRO_PRE_INTEGRATED_OTT_APP */

#ifdef ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP
                f_app_callbacks[index].m_notifyCb.confirmAppLaunch            = youtubeAppLaunchConfirm;
                f_app_callbacks[index].m_notifyCb.confirmAppState             = youtubeAppStateConfirm;
                f_app_callbacks[index].m_notifyCb.keyProcessed                = youtubeAppKeyProcessConfirm;
                f_app_callbacks[index].m_notifyCb.exitApp                     = youtubeAppExitConfirm;
                f_app_callbacks[index].m_notifyCb.settingsChanged             = youtubeAppReportSettingsChange;
                f_app_callbacks[index].m_notifyCb.systemRequest               = youtubeSystemRequest;
                f_app_callbacks[index].m_payloadCb.payloadHandled             = youtubeAppPayloadHandleConfirm;
                f_app_callbacks[index].m_resetCb.confirmAppReset              = youtubeAppResetConfirm;
                f_app_callbacks[index].m_settingsCb.settingsChangeProcessed   = youtubeAppSettingsUpdateConfirm;
#endif /* ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP */
            }

            xAppInitStatus = xAppInitStatus | XAPPTEST_XAPP_INFO_INITIALIZED;
        }
    } while (false);

    if (XAPPTEST_INITIALIZED != xAppInitStatus)
    {
        xAppStandAloneTerm(xAppInitStatus);
    }

    return xAppInitStatus;
}


/* @brief xAppStandAloneTerm() Terminates xapp helper Standalone Test Framework.
 * @param xAppTermLevel - xapp helper Standalone Test Framework termination level.
 * @return None.
 */
static void xAppStandAloneTerm(int xAppTermLevel)
{
    int32_t retStatus = 0;

    if (xAppTermLevel & XAPPTEST_XAPP_INITIALIZED)
    {
        retStatus = xapp_terminate();
        if (0 != retStatus)
        {
            XAPPTEST_LOG_ERR("TERM: Failed to do xapp_terminate, retStatus:%d", retStatus);
        }
        else
        {
            XAPPTEST_LOG_DBG("TERM: xapp_terminate success.");
        }
    }

    if (xAppTermLevel & XAPPTEST_XAPP_INFO_INITIALIZED)
    {
        for (int index = 0; index < XAPPTEST_MAX_NO_OF_APPS; index++)
        {
            f_app_callbacks[index].m_notifyCb.confirmAppLaunch            = NULL;
            f_app_callbacks[index].m_notifyCb.confirmAppState             = NULL;
            f_app_callbacks[index].m_notifyCb.keyProcessed                = NULL;
            f_app_callbacks[index].m_notifyCb.exitApp                     = NULL;
            f_app_callbacks[index].m_notifyCb.settingsChanged             = NULL;
            f_app_callbacks[index].m_notifyCb.systemRequest               = NULL;
            f_app_callbacks[index].m_payloadCb.payloadHandled             = NULL;
            f_app_callbacks[index].m_resetCb.confirmAppReset              = NULL;
            f_app_callbacks[index].m_settingsCb.settingsChangeProcessed   = NULL;

            XAPPTEST_LOG_DBG("TERM: Callbacks De-Registered for App index:%d", index);
        }

    }

    if (NULL != f_pAppInfo)
    {
        free(f_pAppInfo);
        f_pAppInfo = NULL;
    }

    if (xAppTermLevel & XAPPTEST_SEM_INITIALIZED)
    {
        retStatus = sem_destroy(&g_appStateSem);
        if (0 != retStatus)
        {
            XAPPTEST_LOG_DBG("TERM: Failed to Destroy State Monitoring Semaphore, Error:(%d:%s).",
                            errno, strerror(errno));
        }
        else
        {
            XAPPTEST_LOG_ERR("TERM: Successfully Destroyed State Monitoring Semaphore.");
        }
    }

    f_xAppinitalized = XAPPTEST_NOT_INITIALIZED;
    return;
}


/* @brief processModifySettingsRequest() Processes Modify Settings Data Request.
 * @param None.
 * @return XAPPTEST_STATUS_FAILED on Success & XAPPTEST_STATUS_SUCCESS on failure.
 */
static int processModifySettingsRequest(const unsigned char *appName)
{
    int32_t retStatus = XAPPTEST_STATUS_FAILED;
    bool isValidSetting = false;
    char settingChoice = ' ';
    string settingTag = string();
    string settingValue = string();

    cout << "Select the Setting to be Updated." << endl;
    cout << "1 - Language" << endl;
    cout << "2 - Network Type" << endl;
    cout << "3 - Display Resolution" << endl;
    cout << "4 - HDMI Audio Preference" << endl;
    cout << "5 - SPDIF Audio Preference" << endl;
    cout << "6 - HDMI Audio Delay" << endl;
    cout << "7 - SPDIF Audio Delay" << endl;
    cout << "=====================================" << endl;
    cout << "Enter Your Choice:";
    cin >> settingChoice;

    switch (settingChoice)
    {
        case '1':
        {
            cout << "-------------------------------------" << endl;
            cout << "Enter Language Code Value from below." << endl;
            cout << "eng - English" << endl;
            cout << "tam - Tamil" << endl;
            cout << "zho - Chinese" << endl;
            cout << "may - Malay" << endl;
            cout << "=====================================" << endl;
            cout << "Enter Required Language Code:";
            cin >> settingValue;
            if ((0 == settingValue.compare("eng")) ||
                (0 == settingValue.compare("tam")) ||
                (0 == settingValue.compare("zho")) ||
                (0 == settingValue.compare("may")))
            {
                isValidSetting = true;
                settingTag = XAPP_SETTINGS_NAME_LANGUAGECODE;
            }
            else
            {
                cout << "Error: Invalid Language Code:" << settingValue << endl;
            }
        }
        break;

        case '2':
        {
            cout << "-------------------------------------" << endl;
            cout << "Enter Network Type Value from below." << endl;
            cout << "0 - Ethernet" << endl;
            cout << "1 - WiFi" << endl;
            cout << "=====================================" << endl;
            cout << "Enter Required Network Type:";
            cin >> settingValue;
            if ((0 == settingValue.compare(XAPP_NETWORK_TYPE_VALUE_ETHERNET)) ||
                (0 == settingValue.compare(XAPP_NETWORK_TYPE_VALUE_WIFI)))
            {
                isValidSetting = true;
                settingTag = XAPP_SETTINGS_NAME_NETWORKTYPE;
            }
            else
            {
                cout << "Error: Invalid Network Type:" << settingValue << endl;
            }
        }
        break;

        case '3':
        {
            cout << "-------------------------------------" << endl;
            cout << "Enter Display Resolution from below." << endl;
            cout << "1 -  640 x 480p" << endl;
            cout << "2 -  720 x 480i" << endl;
            cout << "3 -  720 x 480p" << endl;
            cout << "4 -  720 x 576i" << endl;
            cout << "5 -  720 x 576p" << endl;
            cout << "6 - 1280 x 720p" << endl;
            cout << "7 - 1920 x 1080i" << endl;
            cout << "8 - 1920 x 1080p" << endl;
            cout << "9 - 3840 x 2160p" << endl;
            cout << "254 - Auto" << endl;
            cout << "=====================================" << endl;
            cout << "Enter Required Display Resolution:";
            cin >> settingValue;
            if ((0 == settingValue.compare(XAPP_DISPLAYRESOLUTION_TYPE_640x480P)) ||
                (0 == settingValue.compare(XAPP_DISPLAYRESOLUTION_TYPE_720x480I)) ||
                (0 == settingValue.compare(XAPP_DISPLAYRESOLUTION_TYPE_720x480P)) ||
                (0 == settingValue.compare(XAPP_DISPLAYRESOLUTION_TYPE_720x576I)) ||
                (0 == settingValue.compare(XAPP_DISPLAYRESOLUTION_TYPE_720x576P)) ||
                (0 == settingValue.compare(XAPP_DISPLAYRESOLUTION_TYPE_1280x720P)) ||
                (0 == settingValue.compare(XAPP_DISPLAYRESOLUTION_TYPE_1920x1080I)) ||
                (0 == settingValue.compare(XAPP_DISPLAYRESOLUTION_TYPE_1920x1080P)) ||
                (0 == settingValue.compare(XAPP_DISPLAYRESOLUTION_TYPE_3840x2160P)) ||
                (0 == settingValue.compare(XAPP_DISPLAYRESOLUTION_TYPE_AUTO)))
            {
                isValidSetting = true;
                settingTag = XAPP_SETTINGS_NAME_DISPLAYRESOLUTION;
            }
            else
            {
                cout << "Error: Invalid Display Resolution:" << settingValue << endl;
            }
        }
        break;

        case '4':
        {
            cout << "-------------------------------------" << endl;
            cout << "Enter HDMI Audio Pref from below." << endl;
            cout << "0 - PCM" << endl;
            cout << "1 - DD" << endl;
            cout << "2 - DD+" << endl;
            cout << "3 - Auto" << endl;
            cout << "=====================================" << endl;
            cout << "Enter Required HDMI Audio Preference:";
            cin >> settingValue;
            if ((0 == settingValue.compare(XAPP_HDMIAUDIOPREF_TYPE_VALUE_PCM)) ||
                (0 == settingValue.compare(XAPP_HDMIAUDIOPREF_TYPE_VALUE_DOLBY)) ||
                (0 == settingValue.compare(XAPP_HDMIAUDIOPREF_TYPE_VALUE_DOLBYPLUS)) ||
                (0 == settingValue.compare(XAPP_HDMIAUDIOPREF_TYPE_VALUE_AUTO)))
            {
                isValidSetting = true;
                settingTag = XAPP_SETTINGS_NAME_HDMIAUDIOPREF;
            }
            else
            {
                cout << "Error: Invalid HDMI Audio Preference:" << settingValue << endl;
            }
        }
        break;

        case '5':
        {
            cout << "-------------------------------------" << endl;
            cout << "Enter SPDIF Audio Pref from below." << endl;
            cout << "0 - PCM" << endl;
            cout << "1 - DD" << endl;
            cout << "=====================================" << endl;
            cout << "Enter Required SPDIF Audio Preference:";
            cin >> settingValue;
            if ((0 == settingValue.compare(XAPP_SPDIFPREF_TYPE_VALUE_PCM)) ||
                (0 == settingValue.compare(XAPP_SPDIFPREF_TYPE_VALUE_DOLBY)))
            {
                isValidSetting = true;
                settingTag = XAPP_SETTINGS_NAME_SPDIFPREF;
            }
            else
            {
                cout << "Error: Invalid SPDIF Audio Preference:" << settingValue << endl;
            }
        }
        break;

        case '6':
        case '7':
        {
            uint32_t maxAudioDelay = 0; //Maximum Supported Audio Delay
            uint32_t minAudioDelay = 0; //Minimum Supported Audio Delay
            uint32_t audioDelay = 0; //Audio Delay to be Validated
            std::stringstream audioDelayStream;

            cout << "-------------------------------------" << endl;
            cout << "Enter Audio Delay in the range[0-200]:";
            cin >> settingValue;

            /* Get Maximum Audio Delay Value */
            audioDelayStream << XAPP_AUDIODELAY_TYPE_VALUE_MAX;
            audioDelayStream >> maxAudioDelay;

            /* Get Minimum Audio Delay Value */
            audioDelayStream << XAPP_AUDIODELAY_TYPE_VALUE_MIN;
            audioDelayStream >> minAudioDelay;

            /* Convert Audio Delay Value to Unsigned Integer */
            audioDelayStream << settingValue;
            audioDelayStream >> audioDelay;

            /* Check if the Audio Delay is in Valid Range */
            if ((audioDelay >= minAudioDelay) && (audioDelay <= maxAudioDelay))
            {
                isValidSetting = true;
                if (settingChoice == '6')
                {
                    settingTag = XAPP_SETTINGS_NAME_HDMI_DELAY;
                }
                else
                {
                    settingTag = XAPP_SETTINGS_NAME_SPDIF_DELAY;
                }
            }
            else
            {
                cout << "Error: Invalid Audio Delay:" << settingValue << endl;
            }
        }
        break;

        default:
        {
            cout << "Error: Invalid Setting Selected:" << settingChoice << endl;
            isValidSetting = false;
        }
        break;
    }

    /* If Valid Setting is Selected, then Update the Settings */
    if (true == isValidSetting)
    {
        char    settingName[XAPPTEST_MAX_SETTING_NAME_SIZE];
        char    settingVal[XAPPTEST_MAX_SETTING_VALUE_SIZE];
        int     strlen;
        memset(settingName, 0, XAPPTEST_MAX_SETTING_NAME_SIZE);
        strlen = settingTag.length();
        strncpy((char*)settingName, settingTag.c_str(), strlen);
        settingName[strlen] = '\0';

        memset(settingVal, 0, XAPPTEST_MAX_SETTING_VALUE_SIZE);
        strlen = settingValue.length();
        strncpy((char*)settingVal, settingValue.c_str(), strlen);
        settingValue[strlen] = '\0';
        cout << "Notify Settings Change Data - Setting Name:" << settingName << " & Value:" << settingVal << endl;
        retStatus = f_pAppInfo->api.settingsChanged (appName,
                                                     (const unsigned char*)settingName,
                                                     (const unsigned char*)settingVal,
                                                     f_app_callbacks[0].m_settingsCb);
    }

    return retStatus;
}


/**
 * @brief processSendKeyRequest() Processes Send Key Request.
 * @param keyFIFOIntfObj - Key FIFO Interface Object.
 * @return XAPPTEST_STATUS_FAILED on Success & XAPPTEST_STATUS_SUCCESS on failure.
 */
static int processSendKeyRequest(const unsigned char *appName)
{
    int32_t retStatus = XAPPTEST_STATUS_FAILED;
    bool isValidKey = true;
    char keyChoice = ' ';
    char stateChoice = ' ';
    uint32_t keyId = 0;
    uint8_t keyState = -1;
    cout << "Select the Key to be passed." << endl;
    cout << "1 - Right" << endl;
    cout << "2 - Left" << endl;
    cout << "3 - Up" << endl;
    cout << "4 - Down" << endl;
    cout << "5 - Play" << endl;
    cout << "6 - Pause" << endl;
    cout << "7 - Stop" << endl;
    cout << "8 - Select" << endl;
    cout << "9 - Back" << endl;
    cout << "0 - Exit" << endl;
    cout << "=====================================" << endl;
    cout << "Enter Your Choice:";
    cin >> keyChoice;

    switch (keyChoice)
    {
        case '1':
        {
            keyId = USER_INPUT_KEY_RIGHT;
        }
        break;

        case '2':
        {
            keyId = USER_INPUT_KEY_LEFT;
        }
        break;

        case '3':
        {
            keyId = USER_INPUT_KEY_UP;
        }
        break;

        case '4':
        {
            keyId = USER_INPUT_KEY_DOWN;
        }
        break;

        case '5':
        {
            keyId = USER_INPUT_KEY_PLAY;
        }
        break;

        case '6':
        {
            keyId = USER_INPUT_KEY_PAUSE;
        }
        break;

        case '7':
        {
            keyId = USER_INPUT_KEY_STOP;
        }
        break;

        case '8':
        {
            keyId = USER_INPUT_KEY_SELECT;
        }
        break;

        case '9':
        {
            keyId = USER_INPUT_KEY_BACK;
        }
        break;

        case '0':
        {
            keyId = USER_INPUT_KEY_CANCEL;
        }
        break;

        default:
        {
            cout << "Error: Invalid Key Selected:" << keyChoice << endl;
            isValidKey = false;
        }
        break;
    }

    /* If Valid Key is Selected, then Send the Key */
    if (true == isValidKey)
    {
        cout << "-------------------------------------" << endl;
        cout << "Select the Key State to be passed." << endl;
        cout << "1 - Up State" << endl;
        cout << "2 - Down State" << endl;
        cout << "=====================================" << endl;
        cout << "Enter Your Choice:";
        cin >> stateChoice;

        switch (stateChoice)
        {
            case '1':
            {
                keyState = XAPP_KEY_STATE_UP;
            }
            break;

            case '2':
            {
                keyState = XAPP_KEY_STATE_DOWN;
            }
            break;

            default:
            {
                cout << "Error: Invalid Key State Selected:" << stateChoice << endl;
                isValidKey = false;
            }
            break;
        }

        if (true == isValidKey)
        {
            retStatus = f_pAppInfo->api.keyEvent(appName, keyId, keyState);
        }
    }
    return retStatus;
}


/**
 * @brief waitOnAppStateSyncSemaphore() Waits on App State Sync Semaphore for given timeout.
 * @param timeSecs - Timeout in Seconds.
 * @return true on Success & false on failure.
 */
static bool waitOnAppStateSyncSemaphore(int timeSecs)
{
    bool retStatus = false;
    struct timespec absoluteTime = {0,0};
    int apiStatus = 0;

    apiStatus = clock_gettime(CLOCK_REALTIME, &absoluteTime);
    if (0 != apiStatus)
    {
        XAPPTEST_LOG_DBG("Failed to get Absolute Time, Error:(%d:%s).",
                        errno, strerror(errno));
    }
    else
    {
        absoluteTime.tv_sec += timeSecs;

        apiStatus = sem_timedwait(&g_appStateSem, &absoluteTime);
        if (0 != apiStatus)
        {
            XAPPTEST_LOG_DBG("Failed to wait on Semaphore for Time:%d, Error:(%d:%s).",
                            timeSecs, errno, strerror(errno));
        }
        else
        {
            retStatus = true;
        }
    }

    return retStatus;
}


/**
 * @brief isAppSelfExitRequested() Checks whether App Self Exit is Requested.
 * @param pAppParam - Application Launch Parameter.
 * @return true on Success & false on failure.
 */
static bool isAppSelfExitRequested(char *pAppParam)
{
    bool appSelfExitNeeded = false;

    if (NULL != pAppParam)
    {
        /* Check if there is any Exit Request */
        if (NULL != strcasestr(pAppParam, XAPPTEST_EXIT_REQUEST_TAG))
        {
            appSelfExitNeeded = true;
        }
        else
        {
            /* Check if there is any Crash Request */
            if (NULL != strcasestr(pAppParam, XAPPTEST_CRASH_REQUEST_TAG))
            {
                appSelfExitNeeded = true;
            }
        }
    }

    return appSelfExitNeeded;
}

/* xAppTestFrameworkMain.cpp */