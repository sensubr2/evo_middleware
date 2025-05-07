/*
 * dbusMsgSerialization.cpp
 *
 *  Created on: Jun 20, 2014
 *      Author: gianelc
 */
#include "dbusMessaging.h"
#include <QDebug>
#include "sdlm_if.h"
#include <string.h>
#include <syslog.h>

#define SAFE_FREE(x) do{ if(x){ free((void*)(x)); (x) = NULL; }}while(0)
static int get_percent = 0;

void sdlm_dbus_setPercent(int percent){ get_percent = percent;}

sdlm_stat_t sdlm_dbus_CreateCheckVersionMsg(char **checkVerMsg)
{
    json_object *jobj = NULL, *jpar = NULL;
    const char *packageId, *packageVersion;

    qDebug() << "%Attempting to create app check version Message";

    if (!checkVerMsg ) return SDLM_FAIL;

    if(sdlm_get_packageId(&packageId) != SDLM_OK)
    {
        qCritical() << "Error: can't get packageId";
        return SDLM_FAIL;
    }

    if(sdlm_get_packageVersion(&packageVersion) != SDLM_OK)
    {
        qCritical() << "Error: can't get packageVersion";
        SAFE_FREE(packageId);
        return SDLM_FAIL;
    }

    jobj = json_object_new_object();
    if (!jobj)
    {
        SAFE_FREE(packageId);
        SAFE_FREE(packageVersion);
        return SDLM_FAIL;
    }

    json_object_object_add(jobj,SDLM_MSG_WHAT, json_object_new_string(SDLM_MSG_WHAT_CHECK_VERSION));
    json_object_object_add(jobj,SDLM_MSG_CLIENT_CONTEXT, json_object_new_string(SDLM_MSG_CLIENT_CONTEXT_CTX));

    qDebug() << "Create Params";

    json_object_object_add (jobj, SDLM_MSG_PARAMS, (jpar = json_object_new_object()));
    json_object_object_add (jpar, SDLM_MSG_PACKAGE_ID, json_object_new_string(packageId));
    json_object_object_add (jpar, SDLM_MSG_PACKAGE_VERSION, json_object_new_string(packageVersion));


    qDebug() << "Generate check version msg String";

    *checkVerMsg = strdup(json_object_get_string(jobj));

    json_object_put(jobj);

    SAFE_FREE(packageId);
    SAFE_FREE(packageVersion);

    return SDLM_OK;
}

sdlm_stat_t sdlm_dbus_CreateGetPackageInfoMsg(char **getPkgInfoMsg)
{
    json_object *jobj = NULL, *jpar = NULL;
    const char *packageId = NULL;

    qDebug() << "%Attempting to create get packageId info msg";

    if (!getPkgInfoMsg ) return SDLM_FAIL;

    if(sdlm_get_packageId(&packageId) != SDLM_OK)
    {
        qCritical() << "Error: can't get packageId";
        return SDLM_FAIL;
    }

    jobj = json_object_new_object();
    if (!jobj)
    {
        SAFE_FREE(packageId);
        return SDLM_FAIL;
    }

    json_object_object_add(jobj, SDLM_MSG_WHAT, json_object_new_string(SDLM_MSG_WHAT_GET_PACKAGE_INFO));
    json_object_object_add(jobj, SDLM_MSG_CLIENT_CONTEXT, json_object_new_string(SDLM_MSG_CLIENT_CONTEXT_CTX));

    qDebug() << "Create Params";

    json_object_object_add (jobj, SDLM_MSG_PARAMS, (jpar = json_object_new_object()));
    json_object_object_add (jpar, SDLM_MSG_PACKAGE_ID, json_object_new_string(packageId));

    qDebug() << "Generate getInfo msg String";

    *getPkgInfoMsg = strdup(json_object_get_string(jobj));

    json_object_put(jobj);

    SAFE_FREE(packageId);

    return SDLM_OK;
}

sdlm_stat_t sdlm_dbus_CreateGetPackageListMsg(char **getPkgListMsg)
{
    json_object *jobj = NULL, *jpar = NULL;

    qDebug() << "%Attempting to create list packages msg";

    if (!getPkgListMsg ) return SDLM_FAIL;

    jobj = json_object_new_object();
    if (!jobj) return SDLM_FAIL;

    json_object_object_add(jobj, SDLM_MSG_WHAT, json_object_new_string(SDLM_MSG_WHAT_LIST));
    json_object_object_add(jobj, SDLM_MSG_CLIENT_CONTEXT, json_object_new_string(SDLM_MSG_CLIENT_CONTEXT_CTX));

    *getPkgListMsg = strdup(json_object_get_string(jobj));

    qDebug() << "Generate list msg String";

    json_object_put(jobj);

    return SDLM_OK;
}

sdlm_stat_t sdlm_dbus_CreateNoUpdateMsg(char **noUpdateMsg)
{
    json_object *jobj = NULL, *jpar = NULL;

    if (!noUpdateMsg ) return SDLM_FAIL;

    jobj = json_object_new_object();
    if (!jobj) return SDLM_FAIL;

    json_object_object_add(jobj, SDLM_MSG_WHAT, json_object_new_string(SDLM_MSG_WHAT_SW_DOWNLOAD_STATUS));
    json_object_object_add(jobj, SDLM_MSG_PARAMS, (jpar = json_object_new_object()));
    json_object_object_add(jpar, SDLM_MSG_STATE, json_object_new_string(SDLM_MSG_NO_SW_DOWNLOAD_REQUESTED));
    json_object_object_add(jobj, SDLM_MSG_CLIENT_CONTEXT, json_object_new_string(SDLM_MSG_CLIENT_CONTEXT_CTX));

    qDebug() << Q_FUNC_INFO << "Generate no update msg String " << "message: SDLM_MSG_SW_DOWNLOAD_COMPLETED_NO_UPDATE";
    *noUpdateMsg = strdup(json_object_get_string(jobj));

    json_object_put(jobj);

    return SDLM_OK;
}

sdlm_stat_t sdlm_dbus_CreateDownloadInProgressMsg(char **downloadInProgressMsg)
{
    json_object *jobj = NULL, *jpar = NULL;

    if (!downloadInProgressMsg ) return SDLM_FAIL;

    jobj = json_object_new_object();
    if (!jobj) return SDLM_FAIL;

    json_object_object_add(jobj, SDLM_MSG_WHAT, json_object_new_string(SDLM_MSG_WHAT_SW_DOWNLOAD_STATUS));
    json_object_object_add(jobj, SDLM_MSG_PARAMS, (jpar = json_object_new_object()));
    json_object_object_add(jpar, SDLM_MSG_STATE, json_object_new_string(SDLM_MSG_SW_DOWNLOAD_IN_PROGRESS));
    json_object_object_add(jobj, SDLM_MSG_CLIENT_CONTEXT, json_object_new_string(SDLM_MSG_CLIENT_CONTEXT_CTX));

    qDebug()<< Q_FUNC_INFO << "message: SDLM_MSG_SW_DOWNLOAD_IN_PROGRESS";
    *downloadInProgressMsg = strdup(json_object_get_string(jobj));

    json_object_put(jobj);

    return SDLM_OK;
}

sdlm_stat_t sdlm_dbus_ActivateLedPatternDownloadInProgressMsg(char **ledDownloadInProgressMsg)
{

    json_object *jobj = NULL;

    if (!ledDownloadInProgressMsg ) return SDLM_FAIL;

    jobj = json_object_new_object();
    if (!jobj) return SDLM_FAIL;

    json_object_object_add(jobj, SDLM_MSG_WHAT, json_object_new_string(SDLM_MSG_WHAT_FIRMWARE_UPDATE_STATUS));
    json_object_object_add(jobj, SDLM_MSG_STATE, json_object_new_string(SDLM_MSG_LED_PATTERN_DOWNLOAD_IN_PROGRESS));
    json_object_object_add(jobj, SDLM_MSG_PERCENT, json_object_new_int(get_percent));
    json_object_object_add(jobj, SDLM_MSG_CLIENT_CONTEXT, json_object_new_string(SDLM_MSG_CLIENT_CONTEXT_CTX));

    qDebug()<< Q_FUNC_INFO << "Generate led pattern download in progress msg String" <<
                "message: SDLM_MSG_LED_PATTERN_DOWNLOAD_IN_PROGRESS";
    *ledDownloadInProgressMsg = strdup(json_object_get_string(jobj));

    json_object_put(jobj);

    return SDLM_OK;
}

sdlm_stat_t sdlm_dbus_CreateInstallBootSequenceMsg(SDLM_Status msgToSend, char **bootSequenceCompleteMsg)
{

    json_object *jobj = NULL, *jpar = NULL;

    if (!bootSequenceCompleteMsg ) return SDLM_FAIL;

    jobj = json_object_new_object();
    if (!jobj) return SDLM_FAIL;

    json_object_object_add(jobj, SDLM_MSG_WHAT, json_object_new_string(SDLM_MSG_WHAT_BOOT_SEQUENCE_STATUS));
    json_object_object_add(jobj, SDLM_MSG_PARAMS, (jpar = json_object_new_object()));
    if(msgToSend == SDLM_BOOTSEQUENCE_INITIAL_STATUS)
    {
        json_object_object_add(jpar, SDLM_MSG_STATE, json_object_new_string(SDLM_MSG_BOOTSEQUENCE_INIT));
        qDebug()<< Q_FUNC_INFO << "Generate boot sequence started msg String" <<
                  "message: SDLM_MSG_BOOTSEQUENCE_INIT";
    }else if(msgToSend == SDLM_BOOTSEQUENCE_STARTED_STATUS)
    {
        json_object_object_add(jpar, SDLM_MSG_STATE, json_object_new_string(SDLM_MSG_BOOTSEQUENCE_STARTED));
        qDebug()<< Q_FUNC_INFO << "Generate boot sequence started msg String" <<
                  "message: SDLM_MSG_BOOTSEQUENCE_STARTED";
    }else if(msgToSend == SDLM_BOOTSEQUENCE_COMPLETED_STATUS)
    {
        json_object_object_add(jpar, SDLM_MSG_STATE, json_object_new_string(SDLM_MSG_BOOTSEQUENCE_COMPLETE));
        qDebug()<< Q_FUNC_INFO << "Generate boot sequence started msg String" <<
                    "message: SDLM_MSG_BOOTSEQUENCE_COMPLETE";
    } else {
        json_object_put(jobj);
        return SDLM_FAIL;
    }

    json_object_object_add(jobj, SDLM_MSG_CLIENT_CONTEXT, json_object_new_string(SDLM_MSG_CLIENT_CONTEXT_CTX));

    *bootSequenceCompleteMsg = strdup(json_object_get_string(jobj));

    json_object_put(jobj);

    return SDLM_OK;
}

sdlm_stat_t sdlm_dbus_CreateInstallMsg(char **installMsg)
{

    json_object *jobj = NULL, *jpar = NULL;
    const char  *packageURL;

    qDebug() << "%Attempting to create app install Message";

    if (!installMsg ) return SDLM_FAIL;

    if(sdlm_get_local_packageURL(&packageURL) != SDLM_OK)
    {
        qCritical() << "Error: can't get packageURL";
        return SDLM_FAIL;
    }

    jobj = json_object_new_object();
    if (!jobj)
    {
        SAFE_FREE(packageURL);
        return SDLM_FAIL;
    }

    json_object_object_add(jobj,SDLM_MSG_WHAT, json_object_new_string(SDLM_MSG_WHAT_INSTALL));
    json_object_object_add(jobj,SDLM_MSG_CLIENT_CONTEXT, json_object_new_string(SDLM_MSG_CLIENT_CONTEXT_CTX));

    qDebug() << "Create Params";

    json_object_object_add (jobj, SDLM_MSG_PARAMS, (jpar = json_object_new_object()));
    json_object_object_add (jpar, SDLM_MSG_PACKAGE_URL, json_object_new_string(packageURL));


    qDebug() << "Generate install msg String";

    *installMsg = strdup(json_object_get_string(jobj));

    json_object_put(jobj);

    SAFE_FREE(packageURL);

    return SDLM_OK;
}

sdlm_stat_t sdlm_dbus_CreateUnInstallMsg(char **unInstallMsg)
{

    json_object *jobj = NULL, *jpar = NULL;
    const char  *packageId;

    qDebug() << "%Attempting to create app uninstall Message";

    if (!unInstallMsg ) return SDLM_FAIL;

    if(sdlm_get_packageId(&packageId) != SDLM_OK)
    {
        qCritical() << "Error: can't get packageURL";
        return SDLM_FAIL;
    }

    jobj = json_object_new_object();
    if (!jobj) return SDLM_FAIL;

    json_object_object_add(jobj,SDLM_MSG_WHAT, json_object_new_string(SDLM_MSG_WHAT_UNINSTALL));
    json_object_object_add(jobj,SDLM_MSG_CLIENT_CONTEXT, json_object_new_string(SDLM_MSG_CLIENT_CONTEXT_CTX));

    qDebug() << "Create Params";

    json_object_object_add (jobj, SDLM_MSG_PARAMS, (jpar = json_object_new_object()));
    json_object_object_add (jpar, SDLM_MSG_PACKAGE_ID, json_object_new_string(packageId));


    qDebug() << "Generate uninstall msg String";

    *unInstallMsg = strdup(json_object_get_string(jobj));

    json_object_put(jobj);

    SAFE_FREE(packageId);

    if (*unInstallMsg == NULL) return SDLM_FAIL;

    return SDLM_OK;
}
sdlm_stat_t sdlm_dbus_CreateCriticalPackageInstalledMsg(char **critcalInstallMsg)
{

    json_object *jobj = NULL, *jpar = NULL;
    const char  *packageId;

    qDebug() << "%Attempting to create critical package install Message";

    if (!critcalInstallMsg ) return SDLM_FAIL;

    if(sdlm_get_packageId(&packageId) != SDLM_OK)
    {
        qCritical() << "Error: can't get packageURL";
        return SDLM_FAIL;
    }

    jobj = json_object_new_object();
    if (!jobj)
    {
        SAFE_FREE(packageId);
        return SDLM_FAIL;
    }

    json_object_object_add(jobj,SDLM_MSG_WHAT, json_object_new_string(SDLM_MSG_CRITICAL_PACKAGE_INSTALLED));
    json_object_object_add(jobj,SDLM_MSG_CLIENT_CONTEXT, json_object_new_string(SDLM_MSG_CLIENT_CONTEXT_CTX));

    qDebug() << "Create Params";

    json_object_object_add (jobj, SDLM_MSG_PARAMS, (jpar = json_object_new_object()));
    json_object_object_add (jpar, SDLM_MSG_PACKAGE_ID, json_object_new_string(packageId));


    qDebug() << "Generate critical install msg String";

    *critcalInstallMsg = strdup(json_object_get_string(jobj));

    json_object_put(jobj);

    SAFE_FREE(packageId);

    if (*critcalInstallMsg == NULL) return SDLM_FAIL;

    return SDLM_OK;
}


sdlm_stat_t sdlm_dbus_ActivateLedPatternUpdateCompletedMsg(char **ledUpdateInProgressMsg)
{

    json_object *jobj = NULL;

    if (!ledUpdateInProgressMsg ) return SDLM_FAIL;

    jobj = json_object_new_object();
    if (!jobj) return SDLM_FAIL;

    json_object_object_add(jobj, SDLM_MSG_WHAT, json_object_new_string(SDLM_MSG_WHAT_FIRMWARE_UPDATE_STATUS));
    json_object_object_add(jobj, SDLM_MSG_STATE, json_object_new_string(SDLM_MSG_LED_PATTERN_UPDATE_IN_PROGRESS));
    json_object_object_add(jobj, SDLM_MSG_CLIENT_CONTEXT, json_object_new_string(SDLM_MSG_CLIENT_CONTEXT_CTX));

    qDebug()<< Q_FUNC_INFO << "Generate led pattern installation in progress msg String" <<
                   "message: SDLM_MSG_LED_PATTERN_UPDATE_IN_PROGRESS";

    *ledUpdateInProgressMsg = strdup(json_object_get_string(jobj));

    json_object_put(jobj);

    return SDLM_OK;
}

sdlm_stat_t sdlm_dbus_CreateDownloadErrorMsg(char **downloadErrorMsg)
{

    json_object *jobj = NULL, *jpar = NULL;

    if (!downloadErrorMsg ) return SDLM_FAIL;

    jobj = json_object_new_object();
    if (!jobj) return SDLM_FAIL;

    json_object_object_add(jobj, SDLM_MSG_WHAT, json_object_new_string(SDLM_MSG_WHAT_SW_DOWNLOAD_STATUS));
    json_object_object_add(jobj, SDLM_MSG_PARAMS, (jpar = json_object_new_object()));
    json_object_object_add(jpar, SDLM_MSG_STATE, json_object_new_string(SDLM_MSG_SW_DOWNLOAD_FAILED));
    json_object_object_add(jobj, SDLM_MSG_CLIENT_CONTEXT, json_object_new_string(SDLM_MSG_CLIENT_CONTEXT_CTX));

    qDebug()<< Q_FUNC_INFO << "Generate download failed msg String " <<"message: SDLM_MSG_SW_DOWNLOAD_FAILED";
    *downloadErrorMsg = strdup(json_object_get_string(jobj));

    json_object_put(jobj);

    return SDLM_OK;
}

sdlm_stat_t sdlm_dbus_ActivateLedPatternDownloadErrorMsg(char **ledDownloadErrorMsg)
{

    json_object *jobj = NULL;

    if (!ledDownloadErrorMsg ) return SDLM_FAIL;

    jobj = json_object_new_object();
    if (!jobj) return SDLM_FAIL;

    json_object_object_add(jobj, SDLM_MSG_WHAT, json_object_new_string(SDLM_MSG_WHAT_FIRMWARE_UPDATE_STATUS));
    json_object_object_add(jobj, SDLM_MSG_STATE, json_object_new_string(SDLM_MSG_LED_PATTERN_DOWNLOAD_ERROR));
    json_object_object_add(jobj, SDLM_MSG_PERCENT, json_object_new_int(get_percent));
    json_object_object_add(jobj, SDLM_MSG_CLIENT_CONTEXT, json_object_new_string(SDLM_MSG_CLIENT_CONTEXT_CTX));
    qDebug()<< Q_FUNC_INFO << "Generate led download failed msg String " <<"message: SDLM_MSG_LED_PATTERN_DOWNLOAD_ERROR";

    *ledDownloadErrorMsg = strdup(json_object_get_string(jobj));

    json_object_put(jobj);

    return SDLM_OK;
}

sdlm_stat_t sdlm_dbus_CreateInstallCompleteRebootMsg(char **installCompleteMsg)
{

    json_object *jobj = NULL, *jpar = NULL;

    if (!installCompleteMsg ) return SDLM_FAIL;

    jobj = json_object_new_object();
    if (!jobj) return SDLM_FAIL;

    json_object_object_add(jobj, SDLM_MSG_WHAT, json_object_new_string(SDLM_MSG_WHAT_SW_DOWNLOAD_STATUS));
    json_object_object_add(jobj, SDLM_MSG_PARAMS, (jpar = json_object_new_object()));
    json_object_object_add(jpar, SDLM_MSG_STATE, json_object_new_string(SDLM_MSG_SW_DOWNLOAD_COMPLETED_REBOOT_REQUIRED));
    json_object_object_add(jpar, SDLM_MSG_REBOOT_NEEDED, json_object_new_boolean(true));
    json_object_object_add(jobj, SDLM_MSG_CLIENT_CONTEXT, json_object_new_string(SDLM_MSG_CLIENT_CONTEXT_CTX));

    qDebug()<< Q_FUNC_INFO << "download complete/reboot required msg String" <<
                                                "message: SDLM_MSG_SW_DOWNLOAD_COMPLETED_REBOOT_REQUIRED";

    *installCompleteMsg = strdup(json_object_get_string(jobj));

    json_object_put(jobj);

    return SDLM_OK;
}

sdlm_stat_t sdlm_dbus_ActivateLedPatternDownloadCompletedMsg(char **ledInstallCompleteMsg)
{

    json_object *jobj = NULL;

    if (!ledInstallCompleteMsg ) return SDLM_FAIL;

    jobj = json_object_new_object();
    if (!jobj) return SDLM_FAIL;

    json_object_object_add(jobj, SDLM_MSG_WHAT, json_object_new_string(SDLM_MSG_WHAT_FIRMWARE_UPDATE_STATUS));
    json_object_object_add(jobj, SDLM_MSG_STATE, json_object_new_string(SDLM_MSG_LED_DOWNLOAD_COMPLETED));
    json_object_object_add(jobj, SDLM_MSG_CLIENT_CONTEXT, json_object_new_string(SDLM_MSG_CLIENT_CONTEXT_CTX));

    qDebug()<< Q_FUNC_INFO << "download complete msg String" << "message: SDLM_MSG_LED_DOWNLOAD_COMPLETED";
    *ledInstallCompleteMsg = strdup(json_object_get_string(jobj));

    json_object_put(jobj);

    return SDLM_OK;
}

sdlm_stat_t sdlm_dbus_CreateInstallCompleteNoRebootMsg(char **installCompleteMsg)
{

    json_object *jobj = NULL, *jpar = NULL;

    if (!installCompleteMsg ) return SDLM_FAIL;

    jobj = json_object_new_object();
    if (!jobj) return SDLM_FAIL;

    json_object_object_add(jobj, SDLM_MSG_WHAT, json_object_new_string(SDLM_MSG_WHAT_SW_DOWNLOAD_STATUS));
    json_object_object_add(jobj, SDLM_MSG_PARAMS, (jpar = json_object_new_object()));
    json_object_object_add(jpar, SDLM_MSG_STATE, json_object_new_string(SDLM_MSG_SW_DOWNLOAD_COMPLETED_REBOOT_REQUIRED));
    json_object_object_add(jpar, SDLM_MSG_REBOOT_NEEDED, json_object_new_boolean(false));
    json_object_object_add(jobj, SDLM_MSG_CLIENT_CONTEXT, json_object_new_string(SDLM_MSG_CLIENT_CONTEXT_CTX));

    qDebug()<< Q_FUNC_INFO << "Generate download complete/no reboot required msg String"
                    << "message: SDLM_MSG_SW_DOWNLOAD_COMPLETED_REBOOT_REQUIRED";

    *installCompleteMsg = strdup(json_object_get_string(jobj));

    json_object_put(jobj);


    return SDLM_OK;
}

void build_dbus_LedPatterns_SendMessage(SDLM_Status msgToSend, char **msg, size_t *msglen)
{
    if(msgToSend == SDLM_DOWNLOAD_IN_PROGRESS_STATUS)
    {
        sdlm_dbus_ActivateLedPatternDownloadInProgressMsg(msg);
        *msglen = strlen(*msg);
    }
    else if(msgToSend == SDLM_DOWNLOAD_FAILED_STATUS)
    {
        sdlm_dbus_ActivateLedPatternDownloadErrorMsg(msg);
        *msglen = strlen(*msg);
    }
    else if((msgToSend == SDLM_DOWNLOAD_COMPLETED_REBOOT_REQUIRED_STATUS)
        || (msgToSend == SDLM_DOWNLOAD_COMPLETED_NO_REBOOT_REQUIRED_STATUS))
    {
        sdlm_dbus_ActivateLedPatternDownloadCompletedMsg(msg);
        *msglen = strlen(*msg);
    }
    else if(msgToSend == SDLM_INSTALL_IN_PROGRESS_STATUS)
    {
        sdlm_dbus_ActivateLedPatternUpdateCompletedMsg(msg);
        *msglen = strlen(*msg);
    }
}

void build_dbus_SendMessage(SDLM_Status msgToSend, char **msg, size_t *msglen)
{
    if(msgToSend == SDLM_CHECK_APP_VERSION_STATUS)
    {
        sdlm_dbus_CreateCheckVersionMsg(msg);
        *msglen = strlen(*msg);
    }else if(msgToSend == SDLM_DOWNLOAD_NO_UPDATE_STATUS)
    {
        sdlm_dbus_CreateNoUpdateMsg(msg);
        *msglen = strlen(*msg);
    }else if(msgToSend == SDLM_DOWNLOAD_IN_PROGRESS_STATUS)
    {
        sdlm_dbus_CreateDownloadInProgressMsg(msg);
        *msglen = strlen(*msg);
    }else if(msgToSend == SDLM_INSTALL_APP_STATUS)
    {
        sdlm_dbus_CreateInstallMsg(msg);
        *msglen = strlen(*msg);
    }else if(msgToSend == SDLM_UNINSTALL_APP_STATUS)
    {
        sdlm_dbus_CreateUnInstallMsg(msg);
        *msglen = strlen(*msg);
    }else if(msgToSend == SDLM_DOWNLOAD_FAILED_STATUS)
    {
        sdlm_dbus_CreateDownloadErrorMsg(msg);
        *msglen = strlen(*msg);
    }else if(msgToSend == SDLM_DOWNLOAD_COMPLETED_REBOOT_REQUIRED_STATUS)
    {
        sdlm_dbus_CreateInstallCompleteRebootMsg(msg);
        *msglen = strlen(*msg);
    }else if(msgToSend == SDLM_DOWNLOAD_COMPLETED_NO_REBOOT_REQUIRED_STATUS)
    {
        sdlm_dbus_CreateInstallCompleteNoRebootMsg(msg);
        *msglen = strlen(*msg);
    }else if(msgToSend == SDLM_BOOTSEQUENCE_INITIAL_STATUS || msgToSend == SDLM_BOOTSEQUENCE_STARTED_STATUS || msgToSend == SDLM_BOOTSEQUENCE_COMPLETED_STATUS)
    {
        sdlm_dbus_CreateInstallBootSequenceMsg(msgToSend,msg);
        *msglen = strlen(*msg);
    }
    else if(msgToSend == SDLM_CRITICAL_PACKAGE_INSTALLED_STATUS)
    {
        sdlm_dbus_CreateCriticalPackageInstalledMsg(msg);
        *msglen = strlen(*msg);
    }
    else if(msgToSend == SDLM_GET_PACKAGE_INFO_STATUS)
    {
        sdlm_dbus_CreateGetPackageInfoMsg(msg);
        *msglen = strlen(*msg);
    }
    else if(msgToSend == SDLM_GET_PACKAGE_LIST_STATUS)
    {
        sdlm_dbus_CreateGetPackageListMsg(msg);
        *msglen = strlen(*msg);
    }
}

sdlm_stat_t sdlm_dbus_messaging_init(const char *dbus_msg, json_object **jobj)
{
    enum json_type type;
    json_object *jo = NULL;
    qDebug() << "Attempting to initialize json object from string\n";

    if (!dbus_msg || !jobj) return SDLM_FAIL;

    jo = json_tokener_parse(dbus_msg);

    if (jo)
    {
        type = json_object_get_type(jo);
        //-- If the string is not in the form of a JSON object, then we need to throw it on the floor
        if (type != json_type_object)
        {
            qCritical() << "String received is not of json_type_object (type: %d) aborting\n";
            return SDLM_FAIL;
        }
        //--We have a JSON object to work with, we can now return it
        *jobj = jo;
        return SDLM_OK;
    }
    else
    {
        qCritical() << "dbus message parsed returned NULL\n";
        return SDLM_FAIL;
    }
}

sdlm_stat_t sdlm_dbus_messaging_what(json_object * jobj, SDLM_Receive_Messages_t *msgWhat)
{
    qDebug() << "Attempting to detect DBus-JSON message \"type\" from JSON Object\n";
    if (jobj && msgWhat)
    {
        json_object *object = json_object_object_get(jobj,"what");
        if (object)
        {
            if (json_object_get_type(object) == json_type_string)
            {
                const char *w = json_object_get_string(object);

                QString what = w;
                qDebug() << "\"what\" found: message is a " << what;
                if (strcmp(w,SDLM_MSG_WHAT_CHECK_VERSION) == 0) *msgWhat = SDLM_CHECK_VER_RESPONSE;
                else if (strcmp(w,SDLM_MSG_WHAT_INSTALLED_RESPONSE) == 0) *msgWhat = SDLM_INSTALL_RESPONSE;
                else if (strcmp(w,SDLM_MSG_WHAT_UNINSTALL) == 0) *msgWhat = SDLM_UNINSTALL_RESPONSE;
                else if (strcmp(w,SDLM_MSG_WHAT_GET_PACKAGE_INFO) == 0) *msgWhat = SDLM_GET_PACKAGE_INFO_RESPONSE;
                else if (strcmp(w,SDLM_MSG_WHAT_LIST) == 0) *msgWhat = SDLM_LIST_RESPONSE;
                else *msgWhat = SDLM_UNKOWN_MSG_RESPONSE;

                return SDLM_OK;
            }
            else
            {
                qCritical() << "\"what\" found, but unexpected format. Expected a string, but got a %s\n" << json_object_get_string(object);
                return SDLM_FAIL;
            }
        }
        else
        {
            qDebug() << "\"what\" was not found in json object\n";
            return SDLM_FAIL;
        }
    }
    else
    {
        qCritical() << "A parameter provided is NULL\n";
        return SDLM_FAIL;
    }
}

/*
SAMPLE checkVersion Response
============================
{
    "clientContext": "com.cisco.vss.SDLM_Service",
    "payload": {
        "packageId": "BlinkLauncher",
        "result": "true"
    },
    "status": "success",
    "what": "checkVersion"
}

SAMPLE uninstall Response
=========================
{
    "clientContext": "com.cisco.vss.SDLM_Service",
    "payload": {
        "message": "Package uninstalled successfully",
        "packageId": "google"
    },
    "status": "success",
    "what": "uninstall"
}

*/

sdlm_stat_t sdlm_dbus_messaging_process_receive_msg(json_object * jobj, SDLM_DbusReceiveMsg *recMsg)
{
    if (!jobj || !recMsg) return SDLM_FAIL;

    json_object *whatobject = json_object_object_get(jobj,SDLM_MSG_WHAT);
    if (whatobject && json_object_get_type(whatobject) == json_type_string)
    {
        recMsg->whatAction = json_object_get_string(whatobject);
    }
    else
    {
        qCritical() << "\"what\" missing or not of expected type, aborting\n";
        return SDLM_FAIL;
    }

    json_object *statusobject = json_object_object_get(jobj,SDLM_MSG_STATUS);
    if (statusobject && json_object_get_type(statusobject) == json_type_string)
    {
        recMsg->status = json_object_get_string(statusobject);
    }
    else
    {
        qCritical() << "\"status\" missing or not of expected type, aborting\n";
        return SDLM_FAIL;
    }

    recMsg->clientContext = NULL;

    if(!strcmp(recMsg->status, SDLM_MSG_STATUS_SUCCESS))
    {
        json_object *payloadobject = json_object_object_get(jobj,SDLM_MSG_PAYLOAD);
        if(is_error(payloadobject))
        {
            qCritical() << "\"payload\" missing or not of expected type, aborting\n";
            return SDLM_FAIL;
        }
        else
        {
            json_object *pkgIdobject = json_object_object_get (payloadobject, SDLM_MSG_PACKAGE_ID);

            if (pkgIdobject && json_object_get_type(pkgIdobject) == json_type_string)
            {
                recMsg->package_id = json_object_get_string(pkgIdobject);
            }
            else
            {
                qDebug() << "\"package_id\" missing or not of expected type, aborting\n";
                return SDLM_FAIL;
            }

            if(!strcmp(recMsg->whatAction, SDLM_MSG_WHAT_CHECK_VERSION))
            {
                json_object *resultobject = json_object_object_get (payloadobject, SDLM_MSG_RESULT);
                if (resultobject && json_object_get_type(resultobject) == json_type_string)
                {
                    recMsg->result = json_object_get_string(resultobject);
                }
                else
                {
                    qCritical() << "\"result\" missing or not of expected type, aborting\n";
                    return SDLM_FAIL;
                }

                recMsg->url = NULL;
            }
            else if(!strcmp(recMsg->whatAction, SDLM_MSG_WHAT_UNINSTALL))
            {
                /* there is no result field in uninstall response */
                recMsg->result = NULL;
                recMsg->url = NULL;
            }
            else if(!strcmp(recMsg->whatAction, SDLM_MSG_WHAT_INSTALLED_RESPONSE))
            {
                json_object *urlobject = json_object_object_get (payloadobject, SDLM_MSG_PACKAGE_URL);
                if (urlobject && json_object_get_type(urlobject) == json_type_string)
                {
                    recMsg->url = json_object_get_string(urlobject);
                }
                else
                {
                    qCritical() << "\"url\" missing or not of expected type, aborting\n";
                    return SDLM_FAIL;
                }

                recMsg->result = NULL;
            }
            else
            {
                qDebug() << "\"what\" is invalid, aborting\n";
                return SDLM_FAIL;
            }
        }
    }
    else if(!strcmp(recMsg->status, SDLM_MSG_STATUS_FAILURE))
    {
        json_object *errorobject = json_object_object_get(jobj, SDLM_MSG_ERROR);
        if(is_error(errorobject))
        {
            qCritical() << "\"errorobject\" missing or not of expected type, aborting\n";
            return SDLM_FAIL;
        }
        else
        {
            recMsg->result = NULL;
            recMsg->error_code = NULL;

            json_object *pkgIdobject = json_object_object_get (errorobject, SDLM_MSG_PACKAGE_ID);

            if (pkgIdobject && json_object_get_type(pkgIdobject) == json_type_string)
            {
                recMsg->package_id = json_object_get_string(pkgIdobject);
            }
            else
            {
                qCritical() << "\"package_id\" missing or not of expected type, aborting\n";
                return SDLM_FAIL;
            }

            json_object *messageobject = json_object_object_get (errorobject, SDLM_MSG_ERROR_MSG);

            if (messageobject && json_object_get_type(messageobject) == json_type_string)
            {
                recMsg->message = json_object_get_string(messageobject);
            }
            else
            {
                qCritical() << "\"message\" missing or not of expected type, aborting\n";
                return SDLM_FAIL;
            }
        }
    }
    else
    {
        qDebug() << "\"status\" is invalid value\n";
    }

    return SDLM_OK;
}

/*
SAMPLE getInfo Response
=======================
{
    "applicationType": "EXTERNAL ",
    "clientContext": "com.cisco.vss.SDLM_Service ",
    "packageIcon": "",
    "packageId": "google ",
    "packageName": "google ",
    "packageVersion": "1.0 ",
    "payload": {
        "dataSourceList": [],
        "serviceList": [],
        "uiList": [{
            "icon": "",
            "id": "google ",
            "intents": [],
            "status": "NOT_EXISTING "
        }]
    },
    "status": "success ",
    "storage-mode": "hdd ",
    "what ": "getInfo "
}
*/

sdlm_stat_t sdlm_dbus_messaging_process_getinfo_msg(json_object * jobj, SDLM_DbusReceiveMsg *recMsg)
{
    if (!jobj || !recMsg) return SDLM_FAIL;

    json_object *whatobject = json_object_object_get(jobj,SDLM_MSG_WHAT);
    if (whatobject && json_object_get_type(whatobject) == json_type_string)
    {
        recMsg->whatAction = json_object_get_string(whatobject);
    }
    else
    {
        qCritical() << "\"what\" missing or not of expected type, aborting\n";
        return SDLM_FAIL;
    }

    if (strcmp(recMsg->whatAction, SDLM_MSG_WHAT_GET_PACKAGE_INFO))
    {
        qCritical() << "Not a getInfo message, skip processing\n";
        return SDLM_FAIL;
    }

    json_object *statusobject = json_object_object_get(jobj,SDLM_MSG_STATUS);
    if (statusobject && json_object_get_type(statusobject) == json_type_string)
    {
        recMsg->status = json_object_get_string(statusobject);
    }
    else
    {
        qCritical() << "\"status\" missing or not of expected type, aborting\n";
        return SDLM_FAIL;
    }

    recMsg->clientContext = NULL;

    if(!strcmp(recMsg->status, SDLM_MSG_STATUS_SUCCESS))
    {
        json_object *pkgIdobject = json_object_object_get (jobj, SDLM_MSG_PACKAGE_ID);

        if (pkgIdobject && json_object_get_type(pkgIdobject) == json_type_string)
        {
            recMsg->package_id = json_object_get_string(pkgIdobject);
        }
        else
        {
            qDebug() << "\"package_id\" missing or not of expected type, aborting\n";
            return SDLM_FAIL;
        }

        if(!strcmp(recMsg->whatAction, SDLM_MSG_WHAT_GET_PACKAGE_INFO))
        {
            json_object *storage_object = json_object_object_get (jobj, SDLM_MSG_PACKAGE_STORAGE_MODE);
            if (storage_object && json_object_get_type(storage_object) == json_type_string)
            {
                recMsg->storage_mode = json_object_get_string(storage_object);
            }
            else
            {
                qCritical() << "\"storageMode\" missing or not of expected type, aborting\n";
                return SDLM_FAIL;
            }

            json_object *package_version_obj = json_object_object_get (jobj, SDLM_MSG_PACKAGE_VERSION);
            if (package_version_obj && json_object_get_type(package_version_obj) == json_type_string)
            {
                recMsg->package_version = json_object_get_string(package_version_obj);
            }
            else
            {
                qCritical() << "\"packageVersion\" missing or not of expected type, aborting\n";
                return SDLM_FAIL;
            }

            recMsg->result = NULL;
        }
        else
        {
            qDebug() << "\"what\" is invalid, aborting\n";
            return SDLM_FAIL;
        }
    }
    else if(!strcmp(recMsg->status, SDLM_MSG_STATUS_FAILURE))
    {
        json_object *errorobject = json_object_object_get(jobj, SDLM_MSG_ERROR);
        if(is_error(errorobject))
        {
            qCritical() << "\"errorobject\" missing or not of expected type, aborting\n";
            return SDLM_FAIL;
        }
        else
        {
            recMsg->result = NULL;
            recMsg->error_code = NULL;

            json_object *pkgIdobject = json_object_object_get (errorobject, SDLM_MSG_PACKAGE_ID);

            if (pkgIdobject && json_object_get_type(pkgIdobject) == json_type_string)
            {
                recMsg->package_id = json_object_get_string(pkgIdobject);
            }
            else
            {
                qCritical() << "\"package_id\" missing or not of expected type, aborting\n";
                return SDLM_FAIL;
            }

            json_object *messageobject = json_object_object_get (errorobject, SDLM_MSG_ERROR_MSG);

            if (messageobject && json_object_get_type(messageobject) == json_type_string)
            {
                recMsg->message = json_object_get_string(messageobject);
            }
            else
            {
                qCritical() << "\"message\" missing or not of expected type, aborting\n";
                return SDLM_FAIL;
            }
        }
    }
    else
    {
        qDebug() << "\"status\" is invalid value\n";
    }

    return SDLM_OK;
}


bool dbusMqueueSerialize(const QString& senderName, const QString& string1, const QString& string2, const char **queSerial, ssize_t *quelen )
{
    QByteArray senderBA = senderName.toLocal8Bit();
    QByteArray s1BA = string1.toLocal8Bit();
    QByteArray s2BA = string2.toLocal8Bit();
    const char * sender = senderBA.constData();
    const char * s1 = s1BA.constData();
    const char * s2 = s2BA.constData();
    json_object * jobj = json_object_new_object();

    if (!jobj)
    {
        qDebug() << "SDLM_Service::dbusMqueueSerialize, Could not create json object";
        return false;
    }

    json_object_object_add(jobj,MQ_SENDER, json_object_new_string(sender));
    json_object_object_add(jobj,MQ_STRING1, json_object_new_string(s1));
    json_object_object_add(jobj,MQ_STRING2, json_object_new_string(s2));

    *queSerial = strdup(json_object_get_string(jobj));
    *quelen = strlen(*queSerial);

    json_object_put(jobj);

    return true;
}

// To eventually make a lib. Taken from XMPP Service.
bool dbusMqueueUnSerialize(const char *serializedMQue, DbusMqueue_t *pmque)
{
    //--REFACTOR ME

    if (!serializedMQue)
    {
        qCritical() << "SDLM_Service::dbusMqueueUnSerialize, serialized string is NULL";
        return false;
    }

    json_object *jobj = json_tokener_parse(serializedMQue);

    if (!jobj)
    {
        qCritical() << "SDLM_Service::dbusMqueueUnSerialize, could not parse serialized string";
        return false;
    }

    json_object *senderObj = json_object_object_get(jobj,MQ_SENDER);
    if (senderObj && json_object_get_type(senderObj) == json_type_string)
    {
        pmque->sender = json_object_get_string(senderObj);
    }
    else
    {
        qCritical() << "SDLM_Service::dbusMqueueUnSerialize, could not locate " << MQ_SENDER << " field in json object";
        return false;
    }

    json_object *str1Obj = json_object_object_get(jobj,MQ_STRING1);
    if (str1Obj && json_object_get_type(str1Obj) == json_type_string)
    {
        pmque->string1 = json_object_get_string(str1Obj);
    }
    else
    {
        qCritical() << "SDLM_Service::dbusMqueueUnSerialize, could not locate " << MQ_STRING1 << " field in json object";
        return false;
    }

    json_object *str2Obj = json_object_object_get(jobj,MQ_STRING2);
    if (str2Obj && json_object_get_type(str2Obj) == json_type_string)
    {
        pmque->string2 = json_object_get_string(str2Obj);
    }
    else
    {
        qCritical() << "SDLM_Service::dbusMqueueUnSerialize, could not locate " << MQ_STRING2 << " field in json object";
        return false;
    }

    return true;
}
