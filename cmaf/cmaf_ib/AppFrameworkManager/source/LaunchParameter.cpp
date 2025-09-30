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

/*
 *=====================
 * LaunchParameter.cpp
 *=====================
 * This Class defines the data that will used while launching the Pre-Integrated
 * OTT Application. This is also responsible for interpreting the given launch
 * data which is in JSON Format into a specific format that is understood by
 * the respective OTT Applications.
 */

#include <QDebug>
#include <QJsonValue>
#include <QUrl>
#include <QMap>
#include "cmaflogger.h"
#include "LaunchParameter.h"
#include "AFMUtils.h"

namespace cmaf_appframeworkmgr
{

/**
 * @brief LaunchParameter, This Class defines the data that will be used while launching the
 * Pre-Integrated OTT Application. This is also responsible for interpreting the given launch data
 * which is in JSON Format into a specific format that is required by respective OTT Application.
 */

LaunchParameter::LaunchParameter()
{
    qTrace() << "Initializing with default Constructor";
    m_appId = AFM_APP_ID_INVALID;
}


LaunchParameter::~LaunchParameter()
{
    qTrace() << "Destructor Triggered";
}


/**
 * @brief createLaunchParameter, Factory Method which returns respective Launch Parameter for the given OTT App.
 * @param appId - Id of the Pre-Integrated OTT Application for which Launch Parameter is required.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
LaunchParameter* LaunchParameter::createLaunchParameter(eAFM_AppId appId)
{
    LaunchParameter* launchParam = NULL; //Return Value of this API

    qTrace() << "appId: " << appId;

    /* Check if given Id is a valid Pre-Integrated OTT App Identifier */
    switch (appId)
    {
#ifdef ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP
        case AFM_APP_ID_NETFLIX:
        {
            qInfo() << "Creating Instance of Netflix Launch Parameter.";
            launchParam = new NetflixLaunchParameter();
        }
        break;
#endif

#ifdef ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP
        case AFM_APP_ID_YOUTUBE:
        {
            qInfo() << "Creating Instance of YouTube Launch Parameter.";
            launchParam = new YouTubeLaunchParameter();
        }
        break;
#endif

#ifdef ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP
        case AFM_APP_ID_PRIMEVIDEO:
        {
            qInfo() << "Creating Instance of Amazon Prime Video Launch Parameter.";
            launchParam = new PrimeVideoLaunchParameter();
        }
        break;
#endif

        default:
        {
            qWarning() << "Invalid OTT App Id:" << appId << ".Failed to Create Instance of Launch Parameter..";
        }
        break;
    }

    return launchParam;
}


/**
* @brief isDeepLinkArgsValid, Validates deep link properties.
* @param deepLink - deep link object containing asset id/url and action to be performed.
* @param launchArgs - contains Formatted Launch Arguments specific to OTT App on Success & Empty String on failure.
* @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
*/
eAFM_Status LaunchParameter::isDeepLinkArgsValid(QJsonObject deepLink, QString launchArgs)
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS; //Return API Status
    do
    {
        /* Check if Deep Link Json Object is Empty */
        if (true == deepLink.isEmpty())
        {
            qWarning() << "Empty Deep Link Json Object";
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        /* Check if Launch Arguments is Empty */
        if (true == launchArgs.isEmpty())
        {
            qWarning() << "Empty Launch Arguments";
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        /* Parse Deep Link Arguments one by one. */
        /* Value Field is Mandatory. Check if Deep Link Value is Available. */
        if ((false == deepLink.contains(AFM_LAUNCH_PARAM_DEEP_LINK_VALUE_JSON_HEADER)) ||
            (false == deepLink[AFM_LAUNCH_PARAM_DEEP_LINK_VALUE_JSON_HEADER].isString()))
        {
            qWarning() << "Deep Link Value is not available";
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        /* Check if the Deep Link Value is Valid  */
        QString value = deepLink[AFM_LAUNCH_PARAM_DEEP_LINK_VALUE_JSON_HEADER].toString();

        if (false == QUrl(value).isValid())
        {
            qWarning() << value << " is not a valid Deep Link URL";
            retStatus = AFM_STATUS_FAILED;
            break;
        }

    } while(0);

    return retStatus;
}


/**
 * @brief isValidLaunchSource, Validates given Launch Source of the OTT App.
 * @param launchSource - Launch Source of the Application to be launched.
 * @return Returns true on Success & false on failure.
 */
bool LaunchParameter::isValidLaunchSource(QString launchSource)
{
    bool validLaunchSource = false;
    QString launchSourceList[] = AFM_LAUNCH_PARAM_LAUNCH_SOURCE_LIST;
    uint32_t numOflaunchSource = sizeof(launchSourceList)/sizeof(launchSourceList[0]);
    uint32_t launchSourceIdx = 0;

    qTrace() << "Launch Source:" << launchSource;

    /* Check if given launch Source is Valid */
    if (false == launchSource.isEmpty())
    {
        for (launchSourceIdx = 0; launchSourceIdx < numOflaunchSource; launchSourceIdx++)
        {
            if (0 == QString::compare(launchSource, launchSourceList[launchSourceIdx], Qt::CaseSensitive))
            {
                validLaunchSource = true;
                qDebug() << "Valid Launch Source:" << launchSource;
                break;
            }
        }
    }

    if (false == validLaunchSource)
    {
        qDebug() << "Invalid Launch Source:" << launchSource;
    }

    return validLaunchSource;
}


/**
 * @brief getDefaultDIALAdditionalDataURL, returns Default Additional DIAL Data URL for the given OTT App.
 * @param appId - Id of the Pre-Integrated OTT Application for which DIAL Additional Data URL is required.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
QString LaunchParameter::getDefaultDIALAdditionalDataURL(eAFM_AppId appId)
{
    QString defaultAddDataURL = QString(); //Variable to hold formed Additional Data URL for DIAL
    QString encodedDefaultAddDataURL = QString(); //Variable to hold encoded Additional Data URL for DIAL
    eAFM_AppType appType = AFM_APP_TYPE_PREINT_OTT_APP; // Variable Holding App Type

    qInfo() << "OTT AppId:" << appId;

    /* Validate Pre-Integrated OTT Application Id */
    bool isAppIdValid = isValidAppId(appType, appId);

    if (false == isAppIdValid)
    {
        qWarning() << "Invalid Ott App Id:" << appId;
    }
    else
    {
        /* Get App Name Corresponding to App Id */
        QString appName = getMatchingAppName(appId);

        if (true == appName.isEmpty())
        {
            qWarning() << "Failed to get App Name for the given OTT App Id:" << appId;
        }
        else
        {
            /* Append URL Base */
            defaultAddDataURL.append(AFM_LAUNCH_PARAM_DIAL_ADDITIONAL_DATA_URL_BASE);
            /* Append Dial Port */
            defaultAddDataURL.append(AFM_DIAL_PORT);
            /* Append URL Delimiter */
            defaultAddDataURL.append(AFM_LAUNCH_PARAM_DIAL_ADDITIONAL_DATA_URL_DELIMITER);
            /* Append Apps Tag */
            defaultAddDataURL.append(AFM_LAUNCH_PARAM_DIAL_ADDITIONAL_DATA_URL_APPS);
            /* Append URL Delimiter */
            defaultAddDataURL.append(AFM_LAUNCH_PARAM_DIAL_ADDITIONAL_DATA_URL_DELIMITER);
            /* Append App Name */
            defaultAddDataURL.append(appName);
            /* Append URL Delimiter */
            defaultAddDataURL.append(AFM_LAUNCH_PARAM_DIAL_ADDITIONAL_DATA_URL_DELIMITER);
            /* Append DIAL DATA Tag */
            defaultAddDataURL.append(AFM_LAUNCH_PARAM_DIAL_ADDITIONAL_DATA_URL_DIAL_DATA);
            qInfo() << "Formed DIAL Additional Data URL for the given OTT App Id:" << appId
                    << " is " << defaultAddDataURL;

            /* Percent Encode the URL as per DIAL Specification Requirement */
            QByteArray encodedURL = QUrl::toPercentEncoding(defaultAddDataURL);

            /* First Append URL Tag */
            encodedDefaultAddDataURL.append(AFM_LAUNCH_PARAM_DIAL_ADDITIONAL_DATA_URL_TAG);
            /* Append Encoded URL */
            encodedDefaultAddDataURL.append(encodedURL);
            qInfo() << "Formatted DIAL Additional Data URL for the given OTT App Id:" << appId
                    << " is " << encodedDefaultAddDataURL;
        }
    }

    return encodedDefaultAddDataURL;
}

/**
 * @brief parseVoiceCommandArgs, Parses Voice Command Arguments.
 * @param voiceCmdArgsJson - Voice Command Arguments that needs to be parsed.
 * @param voiceSystem - Value of Voice System/Assistant parsed.
 * @param voiceAction - Value of Voice Command Action that is parsed.
 * @param actionParam - Value of Voice Action Parameters that is parsed.
 * @param queryParam - Value of Voice Query Parameters that is parsed.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status LaunchParameter::parseVoiceCommandArgs(QJsonObject voiceCmdArgsJson, QString &voiceSystem,
                                                   QString &voiceAction, QString &actionParam, QString &queryParam)

{
    eAFM_Status retStatus = AFM_STATUS_FAILED; // Return Value of this API

    do
    {
        /* Check if the Voice Command Arguments Empty */
        if (true == voiceCmdArgsJson.isEmpty())
        {
            qWarning() << "Empty Voice Command Json Object";
            break;
        }

        /* Check if the Voice Command Arguments contains Voice System/Assistant Info */
        if ((false == voiceCmdArgsJson.contains(AFM_LAUNCH_PARAM_VOICE_SYSTEM_JSON_HEADER)) ||
            (false == voiceCmdArgsJson[AFM_LAUNCH_PARAM_VOICE_SYSTEM_JSON_HEADER].isString()))
        {
            qWarning() << "Voice System/Assistant Value is not available";
            break;
        }

        voiceSystem = voiceCmdArgsJson[AFM_LAUNCH_PARAM_VOICE_SYSTEM_JSON_HEADER].toString();

        /* Validate Voice System/Assistant */
        if (true == voiceSystem.isEmpty())
        {
            qWarning() << "Empty Voice System/Assistant Info";
            break;
        }

        /* Check if the Voice Command Arguments contains Voice Action Info */
        if ((false == voiceCmdArgsJson.contains(AFM_LAUNCH_PARAM_VOICE_ACTION_JSON_HEADER)) ||
            (false == voiceCmdArgsJson[AFM_LAUNCH_PARAM_VOICE_ACTION_JSON_HEADER].isString()))
        {
            qWarning() << "Voice Action Value is not available";
            break;
        }

        voiceAction = voiceCmdArgsJson[AFM_LAUNCH_PARAM_VOICE_ACTION_JSON_HEADER].toString();

        /* Validate Voice Action */
        if (true == voiceAction.isEmpty())
        {
            qWarning() << "Empty Voice Command Action";
            break;
        }
        /* Incase the Voice Action is Search/Play/Query either actionParam or queryParam should be available */
        else if ((0 == QString::compare(voiceAction, AFM_LAUNCH_PARAM_VOICE_ACTION_PLAY_JSON_VALUE, Qt::CaseSensitive)) ||
                 (0 == QString::compare(voiceAction, AFM_LAUNCH_PARAM_VOICE_ACTION_SEARCH_JSON_VALUE, Qt::CaseSensitive)) ||
                 (0 == QString::compare(voiceAction, AFM_LAUNCH_PARAM_VOICE_ACTION_QUERY_JSON_VALUE, Qt::CaseSensitive)))
        {
            bool isVoiceActionArgsAvailable = false;

            /* Check if the Voice Command Arguments contains valid Action Params */
            if ((true == voiceCmdArgsJson.contains(AFM_LAUNCH_PARAM_VOICE_ACTION_PARAM_JSON_HEADER)) &&
                (true == voiceCmdArgsJson[AFM_LAUNCH_PARAM_VOICE_ACTION_PARAM_JSON_HEADER].isString()))
            {
                qInfo() << "Voice Action Params is available";

                /* Parse Voice Action Params */
                actionParam = voiceCmdArgsJson[AFM_LAUNCH_PARAM_VOICE_ACTION_PARAM_JSON_HEADER].toString();
                /* Validate Voice Action Param */
                if (false == actionParam.isEmpty())
                {
                    qInfo() << "Found Voice Action Param:" << actionParam;
                    isVoiceActionArgsAvailable = true;
                }
            }

            /* Check if the Voice Command Arguments contains valid Query Params */
            if ((true == voiceCmdArgsJson.contains(AFM_LAUNCH_PARAM_VOICE_QUERY_PARAM_JSON_HEADER)) &&
                (true == voiceCmdArgsJson[AFM_LAUNCH_PARAM_VOICE_QUERY_PARAM_JSON_HEADER].isString()))
            {
                qInfo() << "Voice Query Params is available";

                /* Parse Voice Query Params */
                queryParam = voiceCmdArgsJson[AFM_LAUNCH_PARAM_VOICE_QUERY_PARAM_JSON_HEADER].toString();
                /* Validate Voice Query Param */
                if (false == queryParam.isEmpty())
                {
                    qInfo() << "Found Voice Query Param:" << queryParam;
                    isVoiceActionArgsAvailable = true;
                }
            }

            /* Check if either valid action or query Param are available */
            if (false == isVoiceActionArgsAvailable)
            {
                qWarning() << "No Valid Voice Action/Query Params available";
                break;
            }

        }
        /* Any Voice Action other than Launch/Search/Play/Query is not supported */
        else if (0 != QString::compare(voiceAction, AFM_LAUNCH_PARAM_VOICE_ACTION_LAUNCH_JSON_VALUE, Qt::CaseSensitive))
        {
            qWarning() << "Invalid Voice Command Action" << voiceAction;
            break;
        }

        retStatus = AFM_STATUS_SUCCESS;
    } while(0);

    return retStatus;
}


/**
 * @brief buildFormattedLaunchArgs, builds Formatted Launch Arguments for the respective OTT Application.
 * @param argumentsJSON - Generic Launch Arguments in JSON Format.
 * @param isDialSupported - Flag indicating whether DIAL Feature is supported.
 * @param launchArgs - builds Formatted Launch Arguments specific to OTT App on Success & Empty String on failure.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status LaunchParameter::buildFormattedLaunchArgs(QJsonObject argumentsJSON,
                                                      bool isDialSupported,
                                                      QMap<QString, QString> launchSrcValMaps,
                                                      QString &launchArgs)
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS; // Return Value of this API
    QString formattedLaunchArgs = QString(); // Formatted Launch Arguments
    QString launchSource = QString(); // Variable holding value of Launch Source
    QString launchSrcMapValue = QString(); // Mapped Value for the given Launch Source
    QString dialURL = QString(); // Variable holding value of DIAL URL
    QString searchQuery = QString(); // Variable holding value of Search Query
    QJsonObject deepLink = QJsonObject(); // Variable holding value of Deep Link
    QJsonObject voiceCmdArgs = QJsonObject(); // Variable holding value of Voice Command Arguments

    qInfo() << "Arguments in JSON:" << argumentsJSON << "& Dial Supported:" << isDialSupported;

    do
    {
        /* Check if Arguments Json Object is Empty */
        if (true == argumentsJSON.isEmpty())
        {
            qWarning() << "Empty Arguments Json Object";
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        /* Parse Launch Arguments one by one. */
        /* Launch Source is Mandatory. Check if Launch Source is Available. */
        if ((false == argumentsJSON.contains(AFM_LAUNCH_PARAM_LAUNCH_SOURCE_JSON_HEADER)) ||
            (false == argumentsJSON[AFM_LAUNCH_PARAM_LAUNCH_SOURCE_JSON_HEADER].isString()))
        {
            qWarning() << "Launch Source is not available";
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        /* Fetch Launch Source from Arguments Json */
        launchSource = argumentsJSON[AFM_LAUNCH_PARAM_LAUNCH_SOURCE_JSON_HEADER].toString();

        /* Check if the given launchSource has Mapped Value, If so get the Mapped Value */
        if ((false == launchSrcValMaps.isEmpty()) &&
            (true == launchSrcValMaps.contains(launchSource)))
        {
            launchSrcMapValue = launchSrcValMaps.value(launchSource);
            qDebug() << "Found Value:" << launchSrcMapValue << " mapped for launchSource:"
                     << launchSource;
        }
        else
        {
            qWarning() << "No Mapping Value found for launchSource:" << launchSource;
        }

        /* Form Launch Source Arguments */
        retStatus = formLaunchSourceArgs(launchSource, launchSrcMapValue, isDialSupported, formattedLaunchArgs);
        if (AFM_STATUS_SUCCESS != retStatus)
        {
            qWarning() << "Couldn't Form Formatted Launch Source Arguments";
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        qInfo() << "Formatted Launch Source Arguments >> " << formattedLaunchArgs;

        /* Check if DIAL URL is Available. */
        if (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_DIAL_JSON_VALUE, Qt::CaseSensitive))
        {
            /* Check if DIAL is Supported */
            if (false == isDialSupported)
            {
                qWarning() << "DIAL is not available";
                retStatus = AFM_STATUS_FAILED;
                break;
            }

            /* Check if DIAL URL is available */
            if ((false == argumentsJSON.contains(AFM_LAUNCH_PARAM_DIAL_URL_JSON_HEADER)) ||
                (false == argumentsJSON[AFM_LAUNCH_PARAM_DIAL_URL_JSON_HEADER].isString()))
            {
                qWarning() << "DIAL URL is not available";
                retStatus = AFM_STATUS_FAILED;
                break;
            }

            /* Fetch DIAL URL from Arguments Json */
            dialURL = argumentsJSON[AFM_LAUNCH_PARAM_DIAL_URL_JSON_HEADER].toString();

            /* Form DIAL URL Arguments */
            retStatus = formDIALUrlArgs(dialURL, formattedLaunchArgs);
            if (AFM_STATUS_SUCCESS != retStatus)
            {
                qWarning() << "Couldn't Form Formatted DIAL URL Arguments";
                retStatus = AFM_STATUS_FAILED;
                break;
            }
        }

        qInfo() << "Formatted Arguments after DIAL URL Parsing >> " << formattedLaunchArgs;

        /* Check if Search Query is Available. */
        if (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_SEARCH_JSON_VALUE, Qt::CaseSensitive))
        {
            /* Check if Search Query is available */
            if ((false == argumentsJSON.contains(AFM_LAUNCH_PARAM_SEARCH_QUERY_JSON_HEADER)) ||
                (false == argumentsJSON[AFM_LAUNCH_PARAM_SEARCH_QUERY_JSON_HEADER].isString()))
            {
                qWarning() << "Search Query is not available";
                retStatus = AFM_STATUS_FAILED;
                break;
            }

            /* Fetch Search Query from Arguments Json */
            searchQuery = argumentsJSON[AFM_LAUNCH_PARAM_SEARCH_QUERY_JSON_HEADER].toString();

            /* Form Search Query Arguments */
            retStatus = formSearchQueryArgs(launchSource, searchQuery, formattedLaunchArgs);
            if (AFM_STATUS_SUCCESS != retStatus)
            {
                qWarning() << "Couldn't Form Formatted Search Query Arguments";
                retStatus = AFM_STATUS_FAILED;
                break;
            }
        }

        qInfo() << "Formatted Arguments after Search Query Parsing >> " << formattedLaunchArgs;

        /* Check if Deep Link is Available. */
        if ((0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_PROMO_JSON_VALUE, Qt::CaseSensitive)) ||
            (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_HUB_SEARCH_RESULTS_JSON_VALUE, Qt::CaseSensitive)) ||
            (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_CONTENT_LAUNCH_JSON_VALUE, Qt::CaseSensitive)))
        {
            /* Check if Deep Link is available, it's an optional field as few Apps may not Deep Link URL */
            /* Example - Default Promo Posters, can launch Home page of the respective Application */
            if (false == argumentsJSON.contains(AFM_LAUNCH_PARAM_DEEP_LINK_JSON_HEADER))
            {
                qWarning() << "Deep Link is not available";
            }
            /* Check if Deep Link is in valid Format */
            else if (false == argumentsJSON[AFM_LAUNCH_PARAM_DEEP_LINK_JSON_HEADER].isObject())
            {
                qWarning() << "Deep Link is not in valid Format";
                retStatus = AFM_STATUS_FAILED;
                break;
            }
            else
            {
                /* Fetch Deep Link from Arguments Json */
                deepLink = argumentsJSON[AFM_LAUNCH_PARAM_DEEP_LINK_JSON_HEADER].toObject();

                /* Form Deep Link Arguments */
                retStatus = formDeepLinkArgs(deepLink, formattedLaunchArgs);
                if (AFM_STATUS_SUCCESS != retStatus)
                {
                    qWarning() << "Couldn't Form Formatted Deep Link Arguments";
                    retStatus = AFM_STATUS_FAILED;
                    break;
                }
            }
        }

        qInfo() << "Formatted Arguments after Deep Link Parsing >> " << formattedLaunchArgs;

        launchArgs = formattedLaunchArgs;

        /* Check if Voice Command Arguments are available */
        if (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_VOICE_COMMAND_JSON_VALUE, Qt::CaseSensitive))
        {
            /* Check if Voice Command Arguments are available, it's an Mandatory field */
            if (false == argumentsJSON.contains(AFM_LAUNCH_PARAM_VOICE_ARGS_JSON_HEADER))
            {
                qWarning() << "Voice Command Arguments are not available";
                retStatus = AFM_STATUS_FAILED;
                break;
            }
            /* Check if Voice Command Argument is in valid Format */
            if (false == argumentsJSON[AFM_LAUNCH_PARAM_VOICE_ARGS_JSON_HEADER].isObject())
            {
                qWarning() << "Voice Command Argument is not in valid Format";
                retStatus = AFM_STATUS_FAILED;
                break;
            }
            /* Fetch Voice Command from Arguments Json */
            voiceCmdArgs = argumentsJSON[AFM_LAUNCH_PARAM_VOICE_ARGS_JSON_HEADER].toObject();

            /* Format Voice Command Arguments */
            retStatus = formVoiceCommandArgs(voiceCmdArgs, formattedLaunchArgs);
            if (AFM_STATUS_SUCCESS != retStatus)
            {
                qWarning() << "Couldn't Form Formatted Voice Command Arguments";
                retStatus = AFM_STATUS_FAILED;
                break;
            }
        }

        qInfo() << "Formatted Arguments after Voice Command Parsing >> " << formattedLaunchArgs;

        launchArgs = formattedLaunchArgs;
    } while (0);

    return retStatus;
}


#ifdef ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP
/**
 * @brief NetflixLaunchParameter, This Class defines the data that will be used while launching the
 * Pre-Integrated OTT Application. This is also responsible for interpreting the given launch data
 * which is in JSON Format into a specific format that is required by Netflix OTT Application.
 *
 * Examples:-
 *  (1) --ui-query-string=iid=0ca22f18 <=> launching from a dedicated on-screen Netflix icon
 *  (2) --ui-query-string=iid=00d1668b <=> launching from a a branded remote control button
 *  (3) --ui-query-string=iid=004d1b42&search=Eddie%20Murphy
 *                                     <=> launches Netflix from device search result page for search "Eddie Murphy".
 *  (4) --.ui-query-string=http%3A%2F%2Fapi-global.netflix.com%2Fcatalog%2Ftitles%2Fmovies%2F70204286&iid=ab123456
 *                                     <=> launches from Specific Movie from a Banner Advertisement
 */

NetflixLaunchParameter::NetflixLaunchParameter()
{
    qTrace() << "Initializing with default Constructor";
    m_appId = AFM_APP_ID_NETFLIX;
}


NetflixLaunchParameter::~NetflixLaunchParameter()
{
    qTrace() << "Destructor Triggered";
}


/**
 * @brief formLaunchSourceArgs, returns Formatted Launch Source Arguments for the Netflix OTT Application.
 * @param launchSource - Source of Launch.
 * @param launchSrcMapValue - Mapping Value of given Launch Source for Netflix Application.
 * @param isDialSupported - Flag indicating whether DIAL Feature is supported.
 * @param launchArgs - Returns Formatted Launch Source Arguments specific to Netflix App on Success & Empty String on failure.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 * @TODO To be tested after Feature Support is available.
 */
eAFM_Status NetflixLaunchParameter::formLaunchSourceArgs(QString launchSource, QString launchSrcMapValue,
                                                         bool isDialSupported, QString &launchArgs)
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS; //Return Status of API
    QString formattedLaunchSrcArgs = QString(); //Formatted Launch Source Arguments

    do
    {
        if (false == isValidLaunchSource(launchSource))
        {
            qWarning() << "Invalid Launch Source:" << launchSource;
            retStatus = AFM_STATUS_FAILED;
            break;
        }
        else if (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_DIAL_JSON_VALUE, Qt::CaseSensitive))
        {
            /* For DIAL Launch, Launch Source Arguments are not needed, so no need to add explicitly */
            /* Just Returning Success */
            qInfo() << launchSource << " Launch Source. Ignoring...";
            break;
        }
        else if (true == launchSrcMapValue.isEmpty())
        {
            qWarning() << launchSrcMapValue << " Invalid Launch Source-Value Mapping.";
            retStatus = AFM_STATUS_FAILED;
            break;
        }
        else
        {
            qInfo() << "Value Mapped for Launch Source:" << launchSource << " is " << launchSrcMapValue;
        }


        /* Form Launch Source Argument, if Mapper is Found */
        formattedLaunchSrcArgs.append(AFM_LAUNCH_PARAM_NETFLIX_LAUNCH_IID_TAG);

        /* Now Append Launch Source Mapped Value */
        formattedLaunchSrcArgs.append(launchSrcMapValue);

        qInfo() << "Formatted Launch Source Arguments >> " << formattedLaunchSrcArgs;

        /* Form additional Data URL, if needed */
        if (true == isDialSupported)
        {
            retStatus = formDIALAdditionalDataURL(formattedLaunchSrcArgs);
            if (AFM_STATUS_SUCCESS != retStatus)
            {
                qWarning() << "Failed to Form AdditionalDataURL:" << retStatus;
                retStatus = AFM_STATUS_FAILED;
                break;
            }

            qInfo() << "Formatted DIAL Additional Data Arguments >> " << formattedLaunchSrcArgs;
        }

        /* First Append Base URL for Netflix */
        launchArgs.append(AFM_LAUNCH_PARAM_NETFLIX_URL_BASE);
        /* Now Append Formatted Launch Source Arguments */
        launchArgs.append(formattedLaunchSrcArgs);
    } while(0);

    return retStatus;
}


/**
 * @brief formDIALUrlArgs, returns Formatted DIAL URL Arguments for Netflix OTT Application.
 * @param dialUrl - DIAL URL data.
 * @param launchArgs - Returns Formatted DIAL URL Arguments specific to Netflix App on Success & Empty String on failure.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 * @TODO To be tested after Feature Support is available.
 */
eAFM_Status NetflixLaunchParameter::formDIALUrlArgs(QString dialUrl, QString &launchArgs)
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS; //Return API Status

    /* Check if DIAL URL is Empty */
    if (true == dialUrl.isEmpty())
    {
        qWarning() << "DIAL URL is Empty";
        retStatus = AFM_STATUS_FAILED;
    }
    else
    {
        /* Currently DIAL URL is already in required format, so return as it is */
        launchArgs.append(dialUrl);
    }

    return retStatus;
}


/**
 * @brief formSearchQueryArgs, returns Formatted Search Query Arguments for Netflix OTT Application.
 * @param launchSource - Source of Launch.
 * @param searchQuery - Search Query data.
 * @param launchArgs - Returns Formatted Search Query Arguments specific to Netflix App on Success & Empty String on failure.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 * @TODO To be tested after Feature Support is available.
 */
eAFM_Status NetflixLaunchParameter::formSearchQueryArgs(QString launchSource, QString searchQuery, QString &launchArgs)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return API Status

    qInfo() << "Launch Source:" << launchSource << " & Search Query:" << searchQuery;

    do
    {
        /* Check if Search Query is Empty */
        if (true == searchQuery.isEmpty())
        {
            qWarning() << "Error Search Query is Empty.";
            break;
        }

        /* First Append De-limiter for Search Query */
        launchArgs.append(AFM_LAUNCH_PARAM_NETFLIX_URL_DELIMITER);
        /* Append TAG for Search Query */
        launchArgs.append(AFM_LAUNCH_PARAM_NETFLIX_SEARCH_QUERY_TAG);
        /* Percent Encode the URL as per Netflix Specification Requirement */
        QByteArray encodedURL = QUrl::toPercentEncoding(searchQuery);
        /* Append Search Query Data */
        launchArgs.append(encodedURL);

        retStatus = AFM_STATUS_SUCCESS;
    } while(0);

    return retStatus;
}


/**
 * @brief formDeepLinkArgs, returns Formatted Deep Link Arguments for Netflix OTT Application.
 * @param deepLink - Deep Link data.
 * @param launchArgs - Returns Formatted Deep Link Arguments specific to Netflix App on Success & Empty String on failure.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status NetflixLaunchParameter::formDeepLinkArgs(QJsonObject deepLink, QString &launchArgs)
{
    /* Format for Deep Link is "deepLink":{ "value" : "", "action" : "" } */
    /* where "value" field contains URL & action can be one of the values ("info", "play") } */
    /* Ex:- "value":"https://api-global.netflix.com/catalog/titles/movies/123456/", "action":"info" */
    /* Formatted Value --ui-query-string=m=https://api-global.netflix.com/catalog/titles/movies/123456/&iid=xxxxxxxx */

    eAFM_Status retStatus = isDeepLinkArgsValid(deepLink, launchArgs);

    if(retStatus == AFM_STATUS_SUCCESS)
    {
        QString deepLinkArg = QString(); //Deep Link Formatted Argument
        QString value = deepLink[AFM_LAUNCH_PARAM_DEEP_LINK_VALUE_JSON_HEADER].toString();
        /* Append Deep Link Tag */
        deepLinkArg.append(AFM_LAUNCH_PARAM_NETFLIX_DEEP_LINK_TAG);

        /* Percent Encode the URL as per Netflix Deep Link Specification Requirement */
        QByteArray encodedURLValue = QUrl::toPercentEncoding(value);

        /* Append URL Encoded Deep Link Value */
        deepLinkArg.append(encodedURLValue);

        /* Append URL Delimiter */
        deepLinkArg.append(AFM_LAUNCH_PARAM_NETFLIX_URL_DELIMITER);

        /* Deep Link Arguments has to be inserted after Netflix Base Tag */
        int baseIndex = launchArgs.indexOf(AFM_LAUNCH_PARAM_NETFLIX_URL_BASE);
        int deepLinkPos = baseIndex + QString(AFM_LAUNCH_PARAM_NETFLIX_URL_BASE).length();
        launchArgs.insert(deepLinkPos, deepLinkArg);
    }

    return retStatus;
}


/**
 * @brief formVoiceCommandArgs, returns Formatted Voice Command Arguments for the Netflix OTT Application.
 * @param voiceCmdArgs - Voice Command Arguments.
 * @param launchArgs - Returns Formatted Voice Command Arguments specific to Netflix App if Supported & Empty String if not required.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status NetflixLaunchParameter::formVoiceCommandArgs(QJsonObject voiceCmdArgs, QString &launchArgs)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return API Status
    QString voiceSystem = QString();
    QString voiceAction = QString();
    QString actionParam = QString();
    QString queryParam = QString();

    qInfo() << "Voice Command Arguments:" << voiceCmdArgs;

    /* Parse Voice Command Arguments */
    retStatus = parseVoiceCommandArgs(voiceCmdArgs, voiceSystem, voiceAction, actionParam, queryParam);
    if (AFM_STATUS_SUCCESS != retStatus)
    {
        qWarning() << "Invalid Voice Command Argument Format:" << voiceCmdArgs;
    }
    else
    {
        /* For App Launch Request, no need to form Formatted Voice Command Arguments */
        if (0 == QString::compare(voiceAction, AFM_LAUNCH_PARAM_VOICE_ACTION_LAUNCH_JSON_VALUE, Qt::CaseSensitive))
        {
            qTrace() << "Skipping Formatting Voice Command Arguments for Launch Command!!!";
        }
        /* Play & Query Voice Command is not suppported in Netflix */
        else if ((0 == QString::compare(voiceAction, AFM_LAUNCH_PARAM_VOICE_ACTION_PLAY_JSON_VALUE, Qt::CaseSensitive)) ||
                 (0 == QString::compare(voiceAction, AFM_LAUNCH_PARAM_VOICE_ACTION_QUERY_JSON_VALUE, Qt::CaseSensitive)))
        {
            qWarning() << voiceAction << " Voice Command is not supported";
        }
        /* Search Voice Command & Text Search are handled in same way in Netflix */
        else
        {
            QString searchQuery = QString();
            /* Pass Action Param if Available */
            if (false == actionParam.isEmpty())
            {
                searchQuery = actionParam;
                qInfo() << "Valid Voice Action Params:" << actionParam;
            }
            /* Otherwise Pass Query Param */
            else
            {
                searchQuery = queryParam;
                qInfo() << "Valid Voice Query Params:" << queryParam;
            }
            retStatus = formSearchQueryArgs(AFM_LAUNCH_PARAM_LAUNCH_SOURCE_VOICE_COMMAND_JSON_VALUE, searchQuery, launchArgs);
        }
    }
    return retStatus;
}


/**
 * @brief formDIALAdditionalDataURL, returns Formatted Additional DIAL Data URL for Netflix OTT App.
 * @param launchArgs - Returns Formatted Deep Link Arguments specific to Netflix App if Supported & Empty String if not required.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 * @TODO To be tested after Feature Support is available.
 */
eAFM_Status NetflixLaunchParameter::formDIALAdditionalDataURL(QString &launchArgs)
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS; //Return API Status
    QString dialAdditionalDataURL = QString();  //Additional DIAL Data URL

    dialAdditionalDataURL = getDefaultDIALAdditionalDataURL(m_appId);
    if (true == dialAdditionalDataURL.isEmpty())
    {
        qWarning() << "Failed to get AdditionalDataURL:" << dialAdditionalDataURL;
        retStatus = AFM_STATUS_FAILED;
    }
    else
    {
        /* Append the Prefix for De-Limiter*/
        launchArgs.append(AFM_LAUNCH_PARAM_NETFLIX_URL_DELIMITER);
        /* Append the Additional DIAL Data URL */
        launchArgs.append(dialAdditionalDataURL);
    }

    return retStatus;
}
#endif /* ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP */


#ifdef ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP
/**
 * @brief YouTubeLaunchParameter, This Class defines the data that will be used while launching the
 * Pre-Integrated OTT Application. This is also responsible for interpreting the given launch data
 * which is in JSON Format into a specific format that is required by YouTube OTT Application.
 *
 * Examples:-
 *  (1) https://www.youtube.com/tv?launch=remote - YouTube is launched by the user via a YouTube remote button
 *  (2) https://www.youtube.com/tv?launch=voice&vs=1 - YouTube is immediately launched by the user via saying
 *                                                     voice command similar to "Open YouTube"
 *  (3) https://www.youtube.com/tv?launch=search&q=yoga%20videos
 *                                              - YouTube is immediately launched by the user selecting
 *                                                “Search on YouTube” or similar buttons on device search result
 *  (4) https://www.youtube.com/tv?launch=voice&vq=yoga%20videos&va=search&vs=1
 *                                              - YouTube is immediately launched by the user via saying
 *                                                voice command similar to “Search for yoga videos on YouTube”
 *  (5) https://www.youtube.com/tv?launch=voice&vq=yoga%20videos&va=search&vs=2
 *                                              - YouTube is immediately launched by the user via saying
 *                                                voice command similar to “Search for yoga videos on YouTube”
 *  (6) https://www.youtube.com/tv?launch=voice&vq=yoga%20videos&va=play&vs=1
 *                                              - YouTube is immediately launched by the user via saying
 *                                                 voice command similar to “Play yoga videos on YouTube”
 *  (7) https://www.youtube.com/tv?launch=voice&vq=show%20me%20yoga%20videos%20on%20YouTube&vs=2
 *                                              - YouTube is immediately launched by the user by saying
 *                                                voice command similar to “Show me yoga videos on YouTube”
 */

YouTubeLaunchParameter::YouTubeLaunchParameter()
{
    qTrace() << "Initializing with default Constructor";
    m_appId = AFM_APP_ID_YOUTUBE;
}


YouTubeLaunchParameter::~YouTubeLaunchParameter()
{
    qTrace() << "Destructor Triggered";
}


/**
 * @brief formLaunchSourceArgs, returns Formatted Launch Source Arguments for YouTube OTT Application.
 * @param launchSource - Source of Launch.
 * @param launchSrcMapValue - Mapping Value of given Launch Source for YouTube Application.
 * @param isDialSupported - Flag indicating whether DIAL Feature is supported.
 * @param launchArgs - Returns Formatted Launch Source Arguments specific to YouTube App on Success & Empty String on failure.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status YouTubeLaunchParameter::formLaunchSourceArgs(QString launchSource, QString launchSrcMapValue,
                                                         bool isDialSupported, QString &launchArgs)
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS; //Return Status of API
    QString formattedLaunchSrcArgs = QString(); //Formatted Launch Source Arguments

    do
    {
        /* Validate LaunchSource & it's Mapping value */
        if ((0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_MENU_JSON_VALUE, Qt::CaseSensitive)) ||
            (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_HUB_HOME_JSON_VALUE, Qt::CaseSensitive)) ||
            (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_HUB_APPS_JSON_VALUE, Qt::CaseSensitive)) ||
            (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_REMOTE_JSON_VALUE, Qt::CaseSensitive)) ||
            (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_REMOTE_HOTKEY_JSON_VALUE, Qt::CaseSensitive)) ||
            (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_SUSPEND_ON_BOOTUP_JSON_VALUE, Qt::CaseSensitive)) ||
            (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_GUIDE_JSON_VALUE, Qt::CaseSensitive)) ||
            (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_PROMO_JSON_VALUE, Qt::CaseSensitive)) ||
            (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_SEARCH_JSON_VALUE, Qt::CaseSensitive)) ||
            (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_VOICE_COMMAND_JSON_VALUE, Qt::CaseSensitive)))
        {
            if (true == launchSrcMapValue.isEmpty())
            {
                qWarning() << "Empty Mapping Value for Launch Source:" << launchSource;
                retStatus = AFM_STATUS_FAILED;
                break;
            }
        }
        else if (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_DIAL_JSON_VALUE, Qt::CaseSensitive))
        {
            /* For DIAL Launch, Launch Source Arguments are not needed, so no need to add explicitly */
            /* Just Returning Success */
            qInfo() << launchSource << " Launch Source. Ignoring...";
            break;
        }
        else
        {
            qWarning() << "Invalid Launch Source:" << launchSource;
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        qInfo() << "Value Mapped for Launch Source:" << launchSource << " is " << launchSrcMapValue;

        /* Form Launch Source Argument, if Mapper is Found */
        formattedLaunchSrcArgs.append(AFM_LAUNCH_PARAM_YOUTUBE_LAUNCH_SOURCE_TAG);

        /* Now Append Launch Source Mapped Value */
        formattedLaunchSrcArgs.append(launchSrcMapValue);
        qInfo() << "Formatted Launch Source Arguments >> " << formattedLaunchSrcArgs;

        /* Form additional Data URL, if needed */
        if (true == isDialSupported)
        {
            retStatus = formDIALAdditionalDataURL(formattedLaunchSrcArgs);
            if (AFM_STATUS_SUCCESS != retStatus)
            {
                qWarning() << "Failed to Form AdditionalDataURL:" << retStatus;
                retStatus = AFM_STATUS_FAILED;
                break;
            }

            qInfo() << "Formatted DIAL Additional Data Arguments >> " << formattedLaunchSrcArgs;
        }

        /* First Append Base URL for YouTube */
        launchArgs.append(AFM_LAUNCH_PARAM_YOUTUBE_URL_BASE);
        /* Now Append Formatted Launch Source Arguments */
        launchArgs.append(formattedLaunchSrcArgs);

        /* For Boot on Suspend Launch, Add Preload Parameter as well */
        if (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_SUSPEND_ON_BOOTUP_JSON_VALUE,
                                  Qt::CaseSensitive))
        {
            launchArgs.append(AFM_LAUNCH_PARAM_YOUTUBE_PRELOAD_TAG);
        }
    } while(0);

    return retStatus;
}


/**
 * @brief formDIALUrlArgs, returns Formatted DIAL URL Arguments for YouTube OTT Application.
 * @param dialUrl - DIAL URL data.
 * @param launchArgs - Returns Formatted DIAL URL Arguments specific to YouTube App on Success & Empty String on failure.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status YouTubeLaunchParameter::formDIALUrlArgs(QString dialUrl, QString &launchArgs)
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS; //Return API Status

    /* Check if DIAL URL is Empty */
    if (true == dialUrl.isEmpty())
    {
        qWarning() << "DIAL URL is Empty";
        retStatus = AFM_STATUS_FAILED;
    }
    else
    {
        /* Currently DIAL URL is already in required format, so return as it is */
        launchArgs.append(dialUrl);
    }

    return retStatus;
}


/**
 * @brief formSearchQueryArgs, returns Formatted Search Query Arguments for YouTube OTT Application.
 * @param launchSource - Source of Launch.
 * @param searchQuery - Search Query data.
 * @param launchArgs - Returns Formatted Search Query Arguments specific to YouTube App on Success & Empty String on failure.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 * @TODO To be tested after Voice Search Feature Support is available.
 */
eAFM_Status YouTubeLaunchParameter::formSearchQueryArgs(QString launchSource, QString searchQuery, QString &launchArgs)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return API Status
    Q_UNUSED(launchSource);

    do
    {
        /* Check if Search Query is Empty */
        if (true == searchQuery.isEmpty())
        {
            qWarning() << "Error!!! Search Query is Empty.";
            break;
        }

        /* Percent Encode the Search Query as per YouTube Specification Requirement */
        QByteArray encodedSearchQuery = QUrl::toPercentEncoding(searchQuery);
        qInfo() << "Encoded Search Query is " << encodedSearchQuery;

        /* First Append De-limiter for Search Query */
        launchArgs.append(AFM_LAUNCH_PARAM_YOUTUBE_URL_DELIMITER);
        /* Append TAG for Search Query */
        launchArgs.append(AFM_LAUNCH_PARAM_YOUTUBE_SEARCH_QUERY_TAG);
        /* Append Search Query Data */
        launchArgs.append(encodedSearchQuery);

        retStatus = AFM_STATUS_SUCCESS;
    } while(0);

    return retStatus;
}


/**
 * @brief formDeepLinkArgs, returns Formatted Search Query Arguments for YouTube OTT Application.
 * @param deepLink - Deep Link data.
 * @param launchArgs - Returns Formatted Deep Link Arguments specific to YouTube App on Success & Empty String on failure.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status YouTubeLaunchParameter::formDeepLinkArgs(QJsonObject deepLink, QString &launchArgs)
{
    /* Format for Deep Link is "deepLink":{ "value" : "", "action" : "" } */
    /* where "value" field contains absolute url & action can be one of the values ("info", "play") } */
    /* Ex:- "value":"https://www.youtube.com/tv?v=EEqq0_Etuos", "action":"play" */
    /* Formatted Value --url=https://www.youtube.com/tv?v=EEqq0_Etuos */

    eAFM_Status retStatus = isDeepLinkArgsValid(deepLink, launchArgs);

    if(retStatus == AFM_STATUS_SUCCESS)
    {
        QString value = deepLink[AFM_LAUNCH_PARAM_DEEP_LINK_VALUE_JSON_HEADER].toString();
        /* Resetting launchArgs to replace base url with deeplink url */
        launchArgs = AFM_LAUNCH_PARAM_YOUTUBE_URL_TAG;
        /* Append deep link value, absolute url*/
        launchArgs.append(value);
    }

    return retStatus;
}

/**
 * @brief formVoiceCommandArgs, returns Formatted Voice Command Arguments for the YouTube OTT Application.
 * @param voiceCmdArgs - Voice Command Arguments.
 * @param launchArgs - Returns Formatted Voice Command Arguments specific to YouTube App if Supported & Empty String if not required.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status YouTubeLaunchParameter::formVoiceCommandArgs(QJsonObject voiceCmdArgs, QString &launchArgs)
{
    eAFM_Status retStatus = AFM_STATUS_FAILED; //Return API Status
    QString voiceSystem = QString();
    QString voiceAction = QString();
    QString actionParam = QString();
    QString queryParam = QString();
    QString voiceSystemMapValue = QString();
    QMap<QString, QString> youtubeVoiceSystemMap = QMap<QString, QString> (AFM_LAUNCH_PARAM_YOUTUBE_VOICE_SYSTEM_VALUE_MAP);

    qInfo() << "Voice Command Arguments:" << voiceCmdArgs;

    /* Parse Voice Command Arguments */
    retStatus = parseVoiceCommandArgs(voiceCmdArgs, voiceSystem, voiceAction, actionParam, queryParam);
    if (AFM_STATUS_SUCCESS != retStatus)
    {
        qWarning() << "Invalid Voice Command Argument Format:" << voiceCmdArgs;
    }
    else
    {
        /* Check if YouTube Voice System Mapping Value is available for the given Voice System */
        if (true == youtubeVoiceSystemMap.contains(voiceSystem))
        {
            voiceSystemMapValue = youtubeVoiceSystemMap[voiceSystem];
            qInfo() << "Found YouTube Specific Voice System Mapping Value:" << voiceSystemMapValue
                    << " for " << voiceSystem;
        }
        else
        {
            voiceSystemMapValue = AFM_LAUNCH_PARAM_YOUTUBE_DEFAULT_VOICE_SYSTEM_VALUE;
            qInfo() << "No YouTube Specific Mapping Found for Voice System:" << voiceSystem
                    << ".Setting to Default Value:" << voiceSystemMapValue;
        }

        /* First Append De-limiter for Voice System */
        launchArgs.append(AFM_LAUNCH_PARAM_YOUTUBE_URL_DELIMITER);
        /* Append TAG for Voice System */
        launchArgs.append(AFM_LAUNCH_PARAM_YOUTUBE_VOICE_SYSTEM_TAG);
        /* Append Voice System Map Value */
        launchArgs.append(voiceSystemMapValue);

        /* For App Launch Request, only Voice System Data and Launch Source are needed */
        /* Since they are already appended it can be skipped. */
        if (0 == QString::compare(voiceAction, AFM_LAUNCH_PARAM_VOICE_ACTION_LAUNCH_JSON_VALUE, Qt::CaseSensitive))
        {
            qTrace() << "Skipping Formatting Voice Command Arguments for Launch Command!!!";
            retStatus = AFM_STATUS_SUCCESS;
        }
        /* Format Search, Query and Play Voice Query Commands for YouTube */
        else
        {
            retStatus = formVoiceQueryParam(voiceAction, actionParam, queryParam, launchArgs);
        }
    }
    return retStatus;
}


/**
 * @brief formVoiceQueryParam, returns Formatted Voice Query Params for the YouTube OTT Application.
 * @param voiceAction - Voice Action.
 * @param actionParam - Voice Action Parameters, if available.
 * @param queryParam - Voice Query Parameters, if available.
 * @param launchArgs - Returns Formatted Voice Command Arguments specific to YouTube App if Supported & Empty String if not required.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status YouTubeLaunchParameter::formVoiceQueryParam(QString voiceAction, QString actionParam,
                                                                QString queryParam, QString &launchArgs)
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS; //Return API Status
    QByteArray encodedParams = QByteArray();

    /****************************************************************************************************/
    /* NOTE - These changes are specific to YouTube 2022 Spec. From 2023 onwards the format is changed. */
    /*        So Use YOUTUBE_OTT_APP_VER_2022 to differentiate between older 2022 version and latest.   */
    /****************************************************************************************************/

    do
    {
        /* For Query Voice Command, Query Params are mandatory */
        if (0 == QString::compare(voiceAction, AFM_LAUNCH_PARAM_VOICE_ACTION_QUERY_JSON_VALUE, Qt::CaseSensitive))
        {
            /* Check if Query Param is available */
            if (true == queryParam.isEmpty())
            {
                qWarning() << "Empty Voice Query Param";
                retStatus = AFM_STATUS_FAILED;
                break;
            }

            /* Percent Encode the Voice Query as per YouTube Specification Requirement */
            encodedParams = QUrl::toPercentEncoding(queryParam);
            qInfo() << "Encoded Voice Query Param is " << encodedParams;
        }
        else
        {
            /* Check if Action Param is Available */
            if (true == actionParam.isEmpty())
            {
                qWarning() << "Empty Voice Action Params";
                retStatus = AFM_STATUS_FAILED;
                break;
            }

            /* Voice Action needs to sent only for Play/Search Action */
            /* First Append De-limiter for Voice Action Play/Search */
            launchArgs.append(AFM_LAUNCH_PARAM_YOUTUBE_URL_DELIMITER);
            /* Append TAG for Voice Action */
            launchArgs.append(AFM_LAUNCH_PARAM_YOUTUBE_VOICE_ACTION_TAG);
            /* Append TAG for Voice Action Value */
            launchArgs.append(voiceAction);
            /* Percent Encode the Search/Play Query as per YouTube Specification Requirement */
            encodedParams = QUrl::toPercentEncoding(actionParam);
            qInfo() << "Encoded Voice Action Param is " << encodedParams;
        }

        /* First Append De-limiter for Voice Query */
        launchArgs.append(AFM_LAUNCH_PARAM_YOUTUBE_URL_DELIMITER);
        /* Append TAG for Voice Query */
        launchArgs.append(AFM_LAUNCH_PARAM_YOUTUBE_VOICE_QUERY_TAG);
        /* Append Encoded Voice Query Params */
        launchArgs.append(encodedParams);
    }while (0);

    return retStatus;
}


/**
 * @brief formDIALAdditionalDataURL, returns Formatted Additional DIAL Data URL for YouTube OTT App.
 * @param launchArgs - Returns Formatted Deep Link Arguments specific to YouTube App if Supported & Empty String if not required.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status YouTubeLaunchParameter::formDIALAdditionalDataURL(QString &launchArgs)
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS; //Return API Status
    QString dialAdditionalDataURL = QString();  //Additional DIAL Data URL

    dialAdditionalDataURL = getDefaultDIALAdditionalDataURL(m_appId);
    if (true == dialAdditionalDataURL.isEmpty())
    {
        qWarning() << "Failed to get AdditionalDataURL:" << dialAdditionalDataURL;
        retStatus = AFM_STATUS_FAILED;
    }
    else
    {
        /* Append the Prefix for De-Limiter*/
        launchArgs.append(AFM_LAUNCH_PARAM_YOUTUBE_URL_DELIMITER);
        /* Append the Additional DIAL Data URL */
        launchArgs.append(dialAdditionalDataURL);
    }

    return retStatus;
}
#endif /* ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP */


#ifdef ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP
/**
 * @brief PrimeVideoLaunchParameter, This Class defines the data that will be used while launching the
 * Pre-Integrated OTT Application. This is also responsible for interpreting the given launch data
 * which is in JSON Format into a specific format that is required by Amazon Prime Video OTT Application.
 *
 * Examples:-
 *  (1) --launch-reason=launcher - The application was started from a launcher; for example, the icon in the system user interface.
 *  (2) --launch-reason=remote  - The application was started by a special key on a device remote.
 *  (3) --deepLinkParameter=watch?gti=$ASIN - To play video content directly after Amazon launched
 *  (4) --deepLinkParameter=detail?gti=$ASIN - To show content detail page directly after Amazon launched
 */

PrimeVideoLaunchParameter::PrimeVideoLaunchParameter()
{
    qTrace() << "Initializing with default Constructor";
    m_appId = AFM_APP_ID_PRIMEVIDEO;
}


PrimeVideoLaunchParameter::~PrimeVideoLaunchParameter()
{
    qTrace() << "Destructor Triggered";
}


/**
 * @brief formLaunchSourceArgs, returns Formatted Launch Source Arguments for Amazon Prime OTT Application.
 * @param launchSource - Source of Launch.
 * @param launchSrcMapValue - Mapping Value of given Launch Source for Amazon Prime Application.
 * @param isDialSupported - Flag indicating whether DIAL Feature is supported.
 * @param launchArgs - Returns Formatted Launch Source Arguments specific to Amazon Prime App on Success & Empty String on failure.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 * @TODO To be tested after Feature Support is available.
 */
eAFM_Status PrimeVideoLaunchParameter::formLaunchSourceArgs(QString launchSource, QString launchSrcMapValue,
                                                            bool isDialSupported, QString &launchArgs)
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS; //Return Status of API
    QString launchSrcMapper = QString(); //Mapped Value for given Launch Source
    QString formattedLaunchSrcArgs = QString(); //Formatted Launch Source Arguments
    bool dialAdditionalDataURLFlag = true; //Flag of DIAL Additional Data URL

    do
    {
        /* Validate LaunchSource & it's Mapping value */
        if ((0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_MENU_JSON_VALUE, Qt::CaseSensitive)) ||
            (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_HUB_HOME_JSON_VALUE, Qt::CaseSensitive)) ||
            (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_HUB_APPS_JSON_VALUE, Qt::CaseSensitive)) ||
            (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_REMOTE_JSON_VALUE, Qt::CaseSensitive)) ||
            (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_REMOTE_HOTKEY_JSON_VALUE, Qt::CaseSensitive))
            || (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_PROMO_JSON_VALUE, Qt::CaseSensitive)))
        {
            if (true == launchSrcMapValue.isEmpty())
            {
                qWarning() << "Empty Mapping Value for Launch Source:" << launchSource;
                retStatus = AFM_STATUS_FAILED;
                break;
            }
        }
        else if (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_DIAL_JSON_VALUE, Qt::CaseSensitive))
        {
            /* For DIAL Launch, Launch Source Arguments are not needed, so no need to add explicitly */
            /* Just Returning Success */
            qInfo() << launchSource << " Launch Source. Ignoring...";
            break;
        }
        else if ((0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_SEARCH_JSON_VALUE, Qt::CaseSensitive)) ||
                 (0 == QString::compare(launchSource, AFM_LAUNCH_PARAM_LAUNCH_SOURCE_VOICE_SEARCH_JSON_VALUE, Qt::CaseSensitive)))
        {
            qInfo() << launchSource << " Launch Source doesn't have Mapper for Launch Source. Ignoring...";
            break;
        }
        else
        {
            qWarning() << "Invalid Launch Source:" << launchSource;
            retStatus = AFM_STATUS_FAILED;
            break;
        }

        /* Form Launch Source Argument, if Mapper is Found */
        formattedLaunchSrcArgs.append(AFM_LAUNCH_PARAM_PRIMEVIDEO_LAUNCH_SOURCE_TAG);

        /* Now Append Launch Source Mapped Value */
        formattedLaunchSrcArgs.append(launchSrcMapValue);

        qInfo() << "Formatted Launch Source Arguments >> " << formattedLaunchSrcArgs;

        /* Form additional Data URL, if needed */
        if ((true == dialAdditionalDataURLFlag) && (true == isDialSupported))
        {
            retStatus = formDIALAdditionalDataURL(formattedLaunchSrcArgs);
            if (AFM_STATUS_SUCCESS != retStatus)
            {
                qWarning() << "Failed to Form AdditionalDataURL:" << retStatus;
                retStatus = AFM_STATUS_FAILED;
                break;
            }

            qInfo() << "Formatted DIAL Additional Data Arguments >> " << formattedLaunchSrcArgs;
        }

        launchArgs.append(formattedLaunchSrcArgs);
    } while(0);

    return retStatus;
}

/**
 * @brief formDIALUrlArgs, returns Formatted DIAL URL Arguments for Amazon Prime OTT Application.
 * @param dialUrl - DIAL URL data.
 * @param launchArgs - Returns Formatted DIAL URL Arguments specific to Amazon Prime App on Success & Empty String on failure.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 * @TODO To be tested after Feature Support is available.
 */
eAFM_Status PrimeVideoLaunchParameter::formDIALUrlArgs(QString dialUrl, QString &launchArgs)
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS; //Return API Status

    /* Check if DIAL URL is Empty */
    if (true == dialUrl.isEmpty())
    {
        qWarning() << "DIAL URL is Empty";
        retStatus = AFM_STATUS_FAILED;
    }
    else
    {
        /* Currently DIAL URL is already in required format, so return as it is */
        launchArgs.append(dialUrl);
    }

    return retStatus;
}


/**
 * @brief formSearchQueryArgs, returns Formatted Search Query Arguments for Amazon Prime OTT Application.
 * @param launchSource - Source of Launch.
 * @param searchQuery - Search Query data.
 * @param launchArgs - Returns Formatted Search Query Arguments specific to Amazon Prime App on Success & Empty String on failure.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status PrimeVideoLaunchParameter::formSearchQueryArgs(QString launchSource, QString searchQuery, QString &launchArgs)
{
    /* Format for Search Query is not known for Amazon Prime */
    /* TODO: Implementation for Search Query for Amazon Prime */
    Q_UNUSED(launchSource);
    Q_UNUSED(searchQuery);
    Q_UNUSED(launchArgs);
    return AFM_STATUS_SUCCESS;
}


/**
 * @brief formDeepLinkArgs, returns Formatted Search Query Arguments for Amazon Prime OTT Application.
 * @param deepLink - Deep Link data.
 * @param launchArgs - Returns Formatted Deep Link Arguments specific to Amazon Prime App on Success & Empty String on failure.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 */
eAFM_Status PrimeVideoLaunchParameter::formDeepLinkArgs(QJsonObject deepLink, QString &launchArgs)
{
    /* Format for Deep Link is "deepLink":{ "value" : "", "action" : "" } */
    /* where "value" field contains asset identifier & action can be one of the values ("info", "play") } */
    /* Ex:- "value":"watch?gti=amzn1.dv.gti.f6b96626-71a4-8bdb-4b45-3c72896be5a5", "action":"play" */
    /* Formatted Value --deepLinkParameter=watch?gti=amzn1.dv.gti.f6b96626-71a4-8bdb-4b45-3c72896be5a5 */

    eAFM_Status retStatus = isDeepLinkArgsValid(deepLink, launchArgs);

    if(retStatus == AFM_STATUS_SUCCESS)
    {
        QString value = deepLink[AFM_LAUNCH_PARAM_DEEP_LINK_VALUE_JSON_HEADER].toString();
        /* We need to pass only deepLinkParameter, so removing all launch parameters */
        launchArgs = AFM_LAUNCH_PARAM_PRIMEVIDEO_DEEP_LINK_TAG;
        /* Append deep link value, gti - global title identifier */
        launchArgs.append(value);
    }

    return retStatus;
}


/**
 * @brief formVoiceCommandArgs, returns Formatted Voice Command Arguments for the Amazon Prime OTT Application.
 * @param voiceCmdArgs - Voice Command Arguments.
 * @param launchArgs - Returns Formatted Voice Command Arguments specific to Amazon Prime App if Supported & Empty String if not required.
 * @return AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on Failure.
 */
eAFM_Status PrimeVideoLaunchParameter::formVoiceCommandArgs(QJsonObject voiceCmdArgs, QString &launchArgs)
{
    /* Format for Voice Command/Search/Query is not known for Amazon Prime */
    /* TODO: Implementation for Voice Command/Search/Query for Amazon Prime */
    Q_UNUSED(voiceCmdArgs);
    Q_UNUSED(launchArgs);
    return AFM_STATUS_SUCCESS;
}


/**
 * @brief formDIALAdditionalDataURL, returns Formatted Additional DIAL Data URL for Amazon Prime OTT App.
 * @param launchArgs - Returns Formatted Deep Link Arguments specific to Amazon Prime App if Supported & Empty String if not required.
 * @return Returns AFM_STATUS_SUCCESS on Success & AFM_STATUS_FAILED on failure.
 * @TODO To be tested after Feature Support is available.
 */
eAFM_Status PrimeVideoLaunchParameter::formDIALAdditionalDataURL(QString &launchArgs)
{
    eAFM_Status retStatus = AFM_STATUS_SUCCESS; //Return API Status
    QString dialAdditionalDataURL = QString();  //Additional DIAL Data URL

    dialAdditionalDataURL = getDefaultDIALAdditionalDataURL(m_appId);
    if (true == dialAdditionalDataURL.isEmpty())
    {
        qWarning() << "Failed to get AdditionalDataURL:" << dialAdditionalDataURL;
        retStatus = AFM_STATUS_FAILED;
    }
    else
    {
        /* Append the Prefix for De-Limiter*/
        launchArgs.append(AFM_LAUNCH_PARAM_PRIMEVIDEO_URL_DELIMITER);
        /* Append the Additional DIAL Data URL */
        launchArgs.append(dialAdditionalDataURL);
    }

    return retStatus;
}
#endif /* ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP */


} /* LaunchParameter */
