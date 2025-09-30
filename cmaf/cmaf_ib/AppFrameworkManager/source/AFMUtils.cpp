/**
 *  Copyright (c) Synamedia Limited 2020
 *
 *  P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  Synamedia Limited and may not be used except in accordance with the terms
 *  of the licence that you have entered into with Synamedia Limited.
 *  Use of this material without an express license from Synamedia Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 */


/**
 *==============
 * AFMUtils.cpp
 *==============
 * @brief This File contains general utility API's required by Application Framework Manager.
 */

#include <QFileInfo>

#include "AFMUtils.h"
#include "cmaflogger.h"
#include "AFMKeyDefs.h"
#include "AFMDefs.h"
#include "xapp_helper.h"

namespace cmaf_appframeworkmgr
{


/*
 **************************************************************************
 * List of Static Variables
 **************************************************************************
 */

/**
 * @brief gHdiIRKeyList - Contains Full List of HDI IR Remote Keys.
 */
static const tAFM_HDIKeyMap     gHdiIRKeyList[] = AFM_HDI_IR_KEY_MAP;

/**
 * @brief gNumOfHdiIRkeys - Contains Number of HDI IR Remote Keys in the Full Keys List.
 */
static const uint32_t           gNumOfHdiIRkeys = sizeof(gHdiIRKeyList)/sizeof(gHdiIRKeyList[0]);

/**
 * @brief gHdiFPKeyList - Contains Full List of HDI FP Keys.
 */
static const tAFM_HDIKeyMap     gHdiFPKeyList[] = AFM_HDI_FP_KEY_MAP;

/**
 * @brief gNumOfHdiFPkeys - Contains Number of HDI FP Keys in the Full Keys List.
 */
static const uint32_t           gNumOfHdiFPkeys = sizeof(gHdiFPKeyList)/sizeof(gHdiFPKeyList[0]);

/**
 * @brief gCdiKeyList - Contains Full List of CDI Keys.
 */
static const tAFM_CDIKeyMap     gCdiKeyList[] = AFM_CDI_KEY_MAP;

/**
 * @brief gNumOfCDIkeys - Contains Number of CDI Keys in the Full Keys List.
 */
static const uint32_t           gNumOfCDIkeys = sizeof(gCdiKeyList)/sizeof(gCdiKeyList[0]);

/*
 **************************************************************************
 * Global Function Definitions
 **************************************************************************
 */

/**
 * @brief isValidRequestType() Checks if given Request Type is valid.
 * @param requestType - Type of Request sent to Application Framework Manager.
 * @return Returns true on Success & false on failure.
 */
bool isValidRequestType(const eAFM_RequestType requestType)
{
    bool isRequestTypeValid = false;   //Return Status of this API

    qTrace() << "requestType:" << requestType;

    /* Check if Request Type is Valid */
    if ((AFM_REQUEST_TYPE_INTENT == requestType) ||
        (AFM_REQUEST_TYPE_DBUS == requestType) ||
        (AFM_REQUEST_TYPE_HOTKEY == requestType))
    {
        isRequestTypeValid = true;
        qTrace() << "requestType:" << requestType << " is valid";
    }
    else
    {
        qTrace() << "requestType:" << requestType << " is invalid";
    }

    return isRequestTypeValid;
}

/**
 * @brief isValidAppPayloadType() Checks if given App Payload Type is valid.
 * @param payloadType - App Payload Type sent to Application.
 * @return Returns true on Success & false on failure.
 */
bool isValidAppPayloadType(const eAFM_AppPayloadType appPayloadType)
{
    bool isValidAppPayloadType = false;   //Return Status of this API

    qTrace() << "App PayloadType:" << appPayloadType;

    /* Check if App Payload Type is Valid */
    if ((AFM_APP_PAYLOAD_TYPE_INVALID < appPayloadType) &&
        (AFM_APP_PAYLOAD_TYPE_MAX > appPayloadType))
    {
        isValidAppPayloadType = true;
        qTrace() << "App PayloadType:" << appPayloadType << " is valid";
    }
    else
    {
        qTrace() << "App PayloadType:" << appPayloadType << " is invalid";
    }

    return isValidAppPayloadType;
}


/**
 * @brief isValidAppId() Checks if given App Id is valid.
 * @param appId - Id of Application.
 * @return Returns true on Success & false on failure.
 */
bool isValidAppId(const eAFM_AppId appId)
{
    bool isAppIdValid = false;   //Return Status of this API

    qTrace() << "appId:" << appId;

    /* Check if App Id is Valid */
    if ((AFM_APP_ID_INVALID < appId) &&
        (AFM_APP_ID_MAX > appId))
    {
        isAppIdValid = true;
        qTrace() << "appId:" << appId << " is valid";
    }
    else
    {
        qTrace() << "appId:" << appId << " is invalid";
    }

    return isAppIdValid;
}


/**
 * @brief isValidAppId() Checks if given App Id is valid.
 * @param appType - Type of Application.
 * @param appId - Id of Application.
 * @return Returns true on Success & false on failure.
 */
bool isValidAppId(eAFM_AppType appType, const eAFM_AppId appId)
{
    bool isAppIdValid = false; //Return Value of the API

    qTrace() << "appType:" << appType << "appId:" << appId;

    do
    {
        /* Check if App Type is Valid */
        if (AFM_APP_TYPE_PREINT_OTT_APP == appType)
        {
#ifdef ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP
            if(AFM_APP_ID_NETFLIX == appId)
            {
                isAppIdValid = true;
                qTrace() << "appId:" << appId << " is valid App of Type:" << appType;
                break;
            }
#endif
#ifdef ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP
            if(AFM_APP_ID_YOUTUBE == appId)
            {
                isAppIdValid = true;
                qTrace() << "appId:" << appId << " is valid App of Type:" << appType;
                break;
            }
#endif
#ifdef ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP
            if(AFM_APP_ID_PRIMEVIDEO == appId)
            {
                isAppIdValid = true;
                qTrace() << "appId:" << appId << " is valid App of Type:" << appType;
                break;
            }
#endif
#ifdef ENABLE_METRO_PRE_INTEGRATED_OTT_APP
            if(AFM_APP_ID_METRO == appId)
            {
                isAppIdValid = true;
                qTrace() << "appId:" << appId << " is valid App of Type:" << appType;
                break;
            }
#endif
            qTrace() << "appId:" << appId << " is Invalid for Type:" << appType;
        }
        else if (AFM_APP_TYPE_PREINT_SYS_APP == appType)
        {
#ifdef ENABLE_SYSTEMUI_PRE_INTEGRATED_SYS_APP
            if(AFM_APP_ID_SYSTEMUI == appId)
            {
                isAppIdValid = true;
                qTrace() << "appId:" << appId << " is valid App of Type:" << appType;
                break;
            }
#endif
            qTrace() << "appId:" << appId << " is Invalid for Type:" << appType;
        }
        else
        {
            qTrace() << "appType:" << appType << " is Invalid";
        }
    } while(0);

    return isAppIdValid;
}


/**
 * @brief isValidAppId() Checks if given App Type is valid.
 * @param appType - Type of Application.
 * @return Returns true on Success & false on failure.
 */
bool isValidAppType(const eAFM_AppType appType)
{
    bool isAppTypeValid = false;   //Return Status of this API

    qTrace() << "appType:" << appType;

    /* Check if App Type is Valid */
    if ((AFM_APP_TYPE_PREINT_OTT_APP <= appType) &&
        (AFM_APP_TYPE_PREINT_SYS_APP >= appType))
    {
        isAppTypeValid = true;
        qTrace() << "appType:" << appType << " is valid";
    }
    else
    {
        qTrace() << "appType:" << appType << " is invalid";
    }

    return isAppTypeValid;
}


/**
 * @brief isValidAppLocation() Checks if given App Location is valid.
 * @param appLocation - Location of Application.
 * @return Returns true on Success & false on failure.
 */
bool isValidAppLocation(const QString appLocation)
{
    bool isAppLocationValid = false;   //Return Status of this API

    qTrace() << "appLocation:" << appLocation;

    /* Check if app Location is empty */
    if (false == appLocation.isEmpty())
    {
        QFileInfo appFile(appLocation);
        /* Check if file exists and if it is really a file */
        if ((false == appFile.exists()) || (false == appFile.isFile()))
        {
            qWarning() << "Invalid App Location:" << appLocation;
        }
        else
        {
            qTrace() << "appLocation:" << appLocation << " is valid";
            isAppLocationValid = true;
        }
    }
    else
    {
        qWarning() << "App Location is Empty";
    }

    return isAppLocationValid;
}


/**
 * @brief getMatchingAppId - Returns Matching App Id for given App Name.
 * @param appName - Name of the App.
 * @return Returns Matching Application Id on Success &
 *                 AFM_APP_ID_INVALID on failure.
 */
int getMatchingAppId(const QString appName)
{
    int appId = AFM_APP_ID_INVALID; //Id for Apps

    qTrace() << "AppName:" << appName;

    if (true != appName.isEmpty())
    {
        /* Check if each App Name is Valid */
        do
        {
#ifdef ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP
            if(0 == QString::compare(appName, AFM_OTT_APP_NAME_NETFLIX, Qt::CaseSensitive))
            {
                appId = AFM_APP_ID_NETFLIX;
                qDebug() << "Match for App:" << appName << " App Id:" << appId;
                break;
            }
#endif

#ifdef ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP
            if(0 == QString::compare(appName, AFM_OTT_APP_NAME_YOUTUBE, Qt::CaseSensitive))
            {
                appId = AFM_APP_ID_YOUTUBE;
                qDebug() << "Match for App:" << appName << " App Id:" << appId;
                break;
            }
#endif

#ifdef ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP
            if(0 == QString::compare(appName, AFM_OTT_APP_NAME_PRIMEVIDEO, Qt::CaseSensitive))
            {
                appId = AFM_APP_ID_PRIMEVIDEO;
                qDebug() << "Match for App:" << appName << " App Id:" << appId;
                break;
            }
#endif

#ifdef ENABLE_METRO_PRE_INTEGRATED_OTT_APP
            if(0 == QString::compare(appName, AFM_OTT_APP_NAME_METRO, Qt::CaseSensitive))
            {
                appId = AFM_APP_ID_METRO;
                qDebug() << "Match for App:" << appName << " App Id:" << appId;
                break;
            }
#endif

#ifdef ENABLE_SYSTEMUI_PRE_INTEGRATED_SYS_APP
            if(0 == QString::compare(appName, AFM_SYS_APP_NAME_SYSTEMUI, Qt::CaseSensitive))
            {
                appId = AFM_APP_ID_SYSTEMUI;
                qDebug() << "Match for App:" << appName << " App Id:" << appId;
                break;
            }
#endif
        } while(0);
    }
    else
    {
        qDebug() << "Invalid AppName:" << appName;
    }

    return appId;
}


/**
 * @brief getMatchingAppName - Returns Matching App Name for given App Id.
 * @param appId - Id of the App.
 * @return Returns Matching Application Name on Success &
 *                 Null String on failure.
 */
QString getMatchingAppName(const int appId)
{
    QString appName = QString(); // Return App Name

    qTrace() << "AppName:" << appName;

    if (AFM_APP_ID_INVALID != appId)
    {
        /* Check if each App Id is Valid */
        do
        {
#ifdef ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP
            if(AFM_APP_ID_NETFLIX == appId)
            {
                appName = AFM_OTT_APP_NAME_NETFLIX;
                qDebug() << "Match for App:" << appName << " App Id:" << appId;
                break;
            }
#endif

#ifdef ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP
            if(AFM_APP_ID_YOUTUBE == appId)
            {
                appName = AFM_OTT_APP_NAME_YOUTUBE;
                qDebug() << "Match for App:" << appName << " App Id:" << appId;
                break;
            }
#endif

#ifdef ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP
            if(AFM_APP_ID_PRIMEVIDEO == appId)
            {
                appName = AFM_OTT_APP_NAME_PRIMEVIDEO;
                qDebug() << "Match for App:" << appName << " App Id:" << appId;
                break;
            }
#endif

#ifdef ENABLE_METRO_PRE_INTEGRATED_OTT_APP
            if(AFM_APP_ID_METRO == appId)
            {
                appName = AFM_OTT_APP_NAME_METRO;
                qDebug() << "Match for App:" << appName << " App Id:" << appId;
                break;
            }
#endif

#ifdef ENABLE_SYSTEMUI_PRE_INTEGRATED_SYS_APP
            if(AFM_APP_ID_SYSTEMUI == appId)
            {
                appName = AFM_SYS_APP_NAME_SYSTEMUI;
                qDebug() << "Match for App:" << appName << " App Id:" << appId;
                break;
            }
#endif
        }while (0);
    }
    else
    {
        qDebug() << "Invalid App Id:" << appId;
    }

    return appName;
}


/**
 * @brief isValidHDIKeyName - Checks if key Name is valid.
 * @param hdiKeyName - Name of the HDI Key.
 * @return Returns true if Key Name is valid & false otherwise.
 */
bool isValidHDIKeyName(const QString hdiKeyName)
{
    bool isValidHDIKey = false; //Flag Indicates if key Name is valid
    uint32_t keyIdx = 0; // Index for Key List
    qTrace() << "hdi Key Name:" << hdiKeyName;

    /* Check if the Key Name is Valid IR HDI Key Name */
    for (keyIdx = 0; keyIdx < gNumOfHdiIRkeys; keyIdx++)
    {
        if(0 == QString::compare(hdiKeyName, gHdiIRKeyList[keyIdx].m_keyHDIName,
                                 Qt::CaseSensitive))
        {
            qDebug() << "Valid key:" << hdiKeyName;
            isValidHDIKey = true;
            break;
        }
    }

    /* Check if the Key Name is Valid FP HDI Key Name */
    if (false == isValidHDIKey)
    {
        /* Check if Key is Valid */
        for (keyIdx = 0; keyIdx < gNumOfHdiFPkeys; keyIdx++)
        {
            if(0 == QString::compare(hdiKeyName, gHdiFPKeyList[keyIdx].m_keyHDIName,
                                     Qt::CaseSensitive))
            {
                qDebug() << "Valid key:" << hdiKeyName;
                isValidHDIKey = true;
                break;
            }
        }
    }

    return isValidHDIKey;
}


/**
 * @brief isValidHDIKeyId - Checks if key id is valid.
 * @param hdiKeyId - Id of the HDI Key.
 * @return Returns true if Key Id is valid & false otherwise.
 */
bool isValidHDIKeyId(const uint32_t hdiKeyId)
{
    bool isValidHDIKey = false; //Flag Indicates if HDI key Id is valid
    uint32_t keyIdx = 0; // Index for Key List
    qTrace() << "hdi Key Id:" << hex << hdiKeyId;

    /* Check if the Key Id is Valid IR HDI Key Id */
    for (keyIdx = 0; keyIdx < gNumOfHdiIRkeys; keyIdx++)
    {
        if(hdiKeyId == gHdiIRKeyList[keyIdx].m_keyHDIValue)
        {
            qDebug() << "Valid key:" << hex << hdiKeyId;
            isValidHDIKey = true;
            break;
        }
    }

    /* Check if the Key Id is Valid FP HDI Key Id */
    if (false == isValidHDIKey)
    {
        /* Check if Key is Valid */
        for (keyIdx = 0; keyIdx < gNumOfHdiFPkeys; keyIdx++)
        {
            if(hdiKeyId == gHdiFPKeyList[keyIdx].m_keyHDIValue)
            {
                qDebug() << "Valid key:" << hex << hdiKeyId;
                isValidHDIKey = true;
                break;
            }
        }
    }

    return isValidHDIKey;
}


/**
 * @brief getMatchingHDIKeyId - Gets HDI key Id if HDI Key Name is valid.
 * @param hdiKeyName - Name of the HDI Key.
 * @param hdiKeyId - HDI Key Id for the given HDI Key Name.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status getMatchingHDIKeyId(const QString hdiKeyName, uint32_t *hdiKeyId)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return Value of the API
    uint32_t keyIdx = 0; // Index for Key List
    qTrace() << "hdi Key Name:" << hdiKeyName;

    /* Validate Input Parameters */
    if (NULL != hdiKeyId)
    {
        /* Check if Valid HDI IR Key is found */
        for (keyIdx = 0; keyIdx < gNumOfHdiIRkeys; keyIdx++)
        {
            if(0 == QString::compare(hdiKeyName, gHdiIRKeyList[keyIdx].m_keyHDIName,
                                     Qt::CaseSensitive))
            {
                qDebug() << "Valid key:" << hdiKeyName;
                *hdiKeyId = gHdiIRKeyList[keyIdx].m_keyHDIValue;
                retStatus = AFM_STATUS_SUCCESS;
                break;
            }
        }

        /* Check if Valid HDI FP Key is found */
        if (AFM_STATUS_FAILED == retStatus)
        {
            for (keyIdx = 0; keyIdx < gNumOfHdiFPkeys; keyIdx++)
            {
                if(0 == QString::compare(hdiKeyName, gHdiFPKeyList[keyIdx].m_keyHDIName,
                                         Qt::CaseSensitive))
                {
                    qDebug() << "Valid key:" << hdiKeyName;
                    *hdiKeyId = gHdiFPKeyList[keyIdx].m_keyHDIValue;
                    retStatus = AFM_STATUS_SUCCESS;
                    break;
                }
            }
        }

        if (AFM_STATUS_SUCCESS != retStatus)
        {
            qWarning() << hdiKeyName << " is not a Valid HDI Key";
        }
    }
    else
    {
        qWarning() << "Invalid Input Param hdiKeyId";
    }

    return retStatus;
}


/**
 * @brief isValidCDIKeyId - Checks if CDI key id is valid.
 * @param cdiKeyId - Id of the CDI Key.
 * @return Returns true if CDI Key Id is valid & false otherwise.
 */
bool isValidCDIKeyId(const uint32_t cdiKeyId)
{
    bool isValidCDIKey = false; //Flag Indicates if CDI key Id is valid
    uint32_t keyIdx = 0; // Index for Key List
    qTrace() << "cdi Key Id:" << hex << cdiKeyId;

    /* Check if Valid CDI Key is found */
    for (keyIdx = 0; keyIdx < gNumOfCDIkeys; keyIdx++)
    {
        if(cdiKeyId == gCdiKeyList[keyIdx].m_keyCDIValue)
        {
            qDebug() << "Valid CDI key Id:" << hex << cdiKeyId;
            isValidCDIKey = true;
            break;
        }
    }

    if (true != isValidCDIKey)
    {
        qWarning() << hex << cdiKeyId << " is not a Valid CDI Key";
    }

    return isValidCDIKey;
}

/**
 * @brief getMatchingCDIKeyId - Gets CDI key Id if CDI Key Name is valid.
 * @param cdiKeyName - Name of the CDI Key.
 * @param cdiKeyId - CDI Key Id for the given CDI Key Name.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status getMatchingCDIKeyId(const QString cdiKeyName, uint32_t *cdiKeyId)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return Value of the API
    uint32_t keyIdx = 0; // Index for Key List
    qTrace() << "Cdi Key Name:" << cdiKeyName;

    /* Validate Input Parameters */
    if (NULL != cdiKeyId)
    {
        /* Check if Valid CDI Key is found */
        for (keyIdx = 0; keyIdx < gNumOfCDIkeys; keyIdx++)
        {
            if(0 == QString::compare(cdiKeyName, gCdiKeyList[keyIdx].m_keyCDIName,
                                     Qt::CaseSensitive))
            {
                qDebug() << "Valid key:" << cdiKeyName;
                *cdiKeyId = gCdiKeyList[keyIdx].m_keyCDIValue;
                retStatus = AFM_STATUS_SUCCESS;
                break;
            }
        }

        if (AFM_STATUS_SUCCESS != retStatus)
        {
            qWarning() << cdiKeyName << " is not a Valid CDI Key";
        }
    }
    else
    {
        qWarning() << "Invalid Input Param cdiKeyId";
    }

    return retStatus;
}


/**
 * @brief getIndexOfNumberKey - Returns Index of the Number Key.
 * @param hdiKeyId - HDI Key Id.
 * @param indexOfNumKey - Output Parameter containing index of Number Key.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status getIndexOfNumberKey(const uint32_t hdiKeyId, int &indexOfNumKey)
{
    eAFM_Status retstatus = AFM_STATUS_SUCCESS; //Return Status of the API

    /* Check if hdiKeyId is a valid Number Key Id. */
    switch (hdiKeyId)
    {
        case HDI_EV_IR_KEY_ZERO:
        case HDI_EV_FP_KEY_ZERO:
        {
            indexOfNumKey = AFM_KEY_NUMBER_ZERO;
        }
        break;
        case HDI_EV_IR_KEY_ONE:
        case HDI_EV_FP_KEY_ONE:
        {
            indexOfNumKey = AFM_KEY_NUMBER_ONE;
        }
        break;
        case HDI_EV_IR_KEY_TWO:
        case HDI_EV_FP_KEY_TWO:
        {
            indexOfNumKey = AFM_KEY_NUMBER_TWO;
        }
        break;
        case HDI_EV_IR_KEY_THREE:
        case HDI_EV_FP_KEY_THREE:
        {
            indexOfNumKey = AFM_KEY_NUMBER_THREE;
        }
        break;
        case HDI_EV_IR_KEY_FOUR:
        case HDI_EV_FP_KEY_FOUR:
        {
            indexOfNumKey = AFM_KEY_NUMBER_FOUR;
        }
        break;
        case HDI_EV_IR_KEY_FIVE:
        case HDI_EV_FP_KEY_FIVE:
        {
            indexOfNumKey = AFM_KEY_NUMBER_FIVE;
        }
        break;
        case HDI_EV_IR_KEY_SIX:
        case HDI_EV_FP_KEY_SIX:
        {
            indexOfNumKey = AFM_KEY_NUMBER_SIX;
        }
        break;
        case HDI_EV_IR_KEY_SEVEN:
        case HDI_EV_FP_KEY_SEVEN:
        {
            indexOfNumKey = AFM_KEY_NUMBER_SEVEN;
        }
        break;
        case HDI_EV_IR_KEY_EIGHT:
        case HDI_EV_FP_KEY_EIGHT:
        {
            indexOfNumKey = AFM_KEY_NUMBER_EIGHT;
        }
        break;
        case HDI_EV_IR_KEY_NINE:
        case HDI_EV_FP_KEY_NINE:
        {
            indexOfNumKey = AFM_KEY_NUMBER_NINE;
        }
        break;
        default:
        {
            qWarning() << "hdiKeyId:" << hdiKeyId << " is invalid";
            retstatus = AFM_STATUS_FAILED;
        }
        break;
    }

    if (AFM_STATUS_SUCCESS == retstatus)
    {
        qInfo() << "hdiKeyId:" << hdiKeyId << " is valid."
                << "It's Index is "<< indexOfNumKey;
    }

    return retstatus;
}


/**
 * @brief isValidKeyState () Checks if given key state is a valid Pre-Integrated OTT key State.
 * @param keyState - value of key State.
 * @return Returns true on Success & false on failure.
 */
bool isValidKeyState(const eAFM_KeyState keyState)
{
    bool isKeyStateValid = false;   //Return Status of this API

    qTrace() << "key State:" << keyState;

    /* Check if keyState is a valid */
    if ((AFM_KEY_UP == keyState) || (AFM_KEY_DOWN == keyState) ||
        (AFM_KEY_REPEAT == keyState))
    {
        isKeyStateValid = true;
        qTrace() << "keyState:" << keyState << " is valid";
    }
    else
    {
        qWarning() << "keyState:" << keyState << " is invalid";
    }

    return isKeyStateValid;
}


/**
 * @brief isValidAppState() Checks if given state is a valid Application State.
 * @param appState - Application State to be validated for the Application.
 * @@return true on Success & false on failure.
 */
bool isValidAppState(eAFM_AppState appState)
{
    bool retStatus = false;   //Return Status of this API

    qTrace() << "appState:" << appState;

    /* Check if app State is Valid */
    if ((AFM_APP_STATE_NOT_RUNNING <= appState) &&
        (AFM_APP_STATE_KILL_IN_PROGRESS >= appState))
    {
        retStatus = true;
    }
    else
    {
        qDebug() << "Invalid App State";
    }

    return retStatus;
}

/**
 * @brief isValidAppExitReason () Checks if given exit reason is a valid App Exit Reason.
 * @param appExitReason - value of App Exit Reason.
 * @return Returns true on Success & false on failure.
 */
bool isValidAppExitReason(const eAFM_ExitReason appExitReason)
{
    bool isExitReasonValid = false;   //Return Status of this API

    qTrace() << "appExitReason: " << appExitReason;

    /* Check if exit Reason is a valid App Exit Reason */
    if ((AFM_APP_EXIT_REASON_RESERVED <= appExitReason) &&
        (AFM_APP_EXIT_REASON_MAX > appExitReason))
    {
        isExitReasonValid = true;
        qTrace() << "AppExitReason:" << appExitReason << " is valid";
    }
    else
    {
        qWarning() << "AppExitReason:" << appExitReason << " is invalid";
    }

    return isExitReasonValid;
}

/**
 * @brief getIntentActionOfApp - Gets Intent Action for the given App ID.
 * @param appId - ID of OTT App.
 * @return Returns Intent Action on Success & empty Qstring on failure.
 */
QString getIntentActionOfApp(eAFM_AppId appId)
{
    QString intentAction = QString("");
    switch(appId)
    {
#ifdef ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP
        case AFM_APP_ID_NETFLIX:
                intentAction = QString(INTENT_ACTION_LAUNCH_NETFLIX);
            break;
#endif
#ifdef ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP
        case AFM_APP_ID_YOUTUBE:
                intentAction = QString(INTENT_ACTION_LAUNCH_YOUTUBE);
            break;
#endif
#ifdef ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP
        case AFM_APP_ID_PRIMEVIDEO:
                intentAction = QString(INTENT_ACTION_LAUNCH_PRIMEVIDEO);
            break;
#endif
#ifdef ENABLE_METRO_PRE_INTEGRATED_OTT_APP
        case AFM_APP_ID_METRO :
                intentAction = QString(INTENT_ACTION_LAUNCH_WPEBROWSER);
            break;
#endif
        default: intentAction.clear();
        break;
    }
    qWarning() << "appId : " << appId << "intentAction : " << intentAction;

    return intentAction;
}

}
