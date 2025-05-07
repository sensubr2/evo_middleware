/*
 * Copyright Synamedia, All rights reserved
 */

/*
SDLMServiceEnumurations
=======================
This Name-space is introduce for SDLM Service enumerations, all enumerations and respective string values grouping together.
*/

#ifndef SDLMSERVICEENUMURATIONS_H_
#define SDLMSERVICEENUMURATIONS_H_

namespace SDLMServiceEnums
{

#define CVTMSG_PROCESS_SUCCESS "SUCCESS"
#define CVTMSG_PROCESS_FAILED "FAILED"
#define CVTMSG_PROCESS_PROGRESS "PROGRESS"

    typedef enum
    {
        STATE_NONE,                         // SUBSTATE_NONE
        STATE_WAIT_FOR_VSCVT,               // SUBSTATE_NONE
        STATE_FIRMWARE_DOWNLOADING,         // SUBSTATE_NONE
        STATE_APPS_DOWNLOADING,             // SUBSTATE_NONE, SUBSTATE_WAITING_CHECK_APP_VER,
        STATE_HDD_FORMAT_REQUEST,           // SUBSTATE_NONE
        STATE_BOOTSTRAP_INFO,               // SUBSTATE_NONE
        STATE_SDLM_STOPPING                 // SUBSTATE_NONE
        // SUBSTATE_WAITING_APP_DOWNLOAD_COMPLETE, SUBSTATE_WAITING_APP_INSTALL_COMPLETE
    } eSDLM_Service_Superstate;

    typedef enum
    {
        SUBSTATE_NONE,     //IMPORTANT: If re-order these, re-order, also adjust substateString array for prints
        SUBSTATE_WAITING_CHECK_APP_VER,
        SUBSTATE_WAITING_APP_DOWNLOAD_COMPLETE,
        SUBSTATE_WAITING_APP_SIGN_VERIFY_COMPLETE,
        SUBSTATE_WAITING_APP_INSTALL_COMPLETE,
        SUBSTATE_WAITING_APP_GET_INFO,
        SUBSTATE_WAITING_APP_LIST,
        SUBSTATE_WAITING_APP_DESTROY_COMPLETE,
        SUBSTATE_WAITING_APP_UNINSTALL_COMPLETE
    } eSDLM_Service_DownloadSubstates;

    typedef enum
    {
        PACKAGE_STATE_NONE,     /* Initial State */
        PACKAGE_STATE_STARTING, /* when package is requested to start */
        PACKAGE_STATE_STARTED,  /* when ONSTARTED response received */
        PACKAGE_STATE_DESTROYED /* when requested to destroy the package */
    } eSDLM_PackageStates;

    typedef enum
    {
        PACKAGE_DESTROY_MANAGER_NONE,  /* when package need not be destroyed or not yet started */
        PACKAGE_DESTROY_APP_PROXY_MGR, /* when package needs to be destroyed using appproxymanager */
        PACKAGE_DESTROY_SRV_PROXY_MGR, /* when package needs to be destroyed using serviceproxymanager */
    } eSDLM_PackageDestroyManager;

    /*!
     *  @brief  This enumerates the various states of the OTA Updated to swdownload micro-service status
     *          The same enum declared in apisdlm.h, if modify here then it should be reflect
     *          apisdlm.h.
     */
    typedef enum SDLM_API_OTA_UPDATED_STATUS_TAG
    {
        SDLM_API_OTA_UPDATED_STATUS_UNKNOWN = 0,
        SDLM_API_OTA_UPDATED_STATUS_SUCCESS,
                            /*!< 1. OTA Updated successful */
        SDLM_API_OTA_UPDATED_STATUS_PROGRESS,
                            /*!< OTA Update in progress */
        SDLM_API_OTA_UPDATED_STATUS_FAILED,
                            /*!< OTA Updated failed */
        SDLM_API_OTA_UPDATED_STATUS_LASTVALUE  /*!< It's only to validate the user input. */
    } SDLM_API_OTA_UPDATED_STATUS;


#define SDLM_STATE_TABLE \
        STATE(SDLM_SERVICE_STATE_NONE, "State None", "SDLM_SERVICE_STATE_NONE") \
        STATE(SDLM_SERVICE_CHECKVERSION_STARTS, "Package Check Version Starts", "SDLM_SERVICE_CHECKVERSION_STARTS") /*CheckVersion states starts*/\
        STATE(SDLM_SERVICE_CHECKVERSION_SUCCESS, "Package Check Version Success", "SDLM_SERVICE_CHECKVERSION_SUCCESS") \
        STATE(SDLM_SERVICE_CHECKVERSION_PACKAGE_ALREADY_INSTALLED, "Package Already Installed", "SDLM_SERVICE_CHECKVERSION_PACKAGE_ALREADY_INSTALLED") /*CheckVersion states ends*/\
        STATE(SDLM_SERVICE_CHECKVERSION_FAILED, "Package Check Version Failed", "SDLM_SERVICE_CHECKVERSION_FAILED") \
        STATE(SDLM_SERVICE_DOWNLOAD_STARTS, "Package Download Starts", "SDLM_SERVICE_DOWNLOAD_STARTS")  /*Download states starts*/\
        STATE(SDLM_SERVICE_DOWNLOAD_SUCCESS, "Package Download Success", "SDLM_SERVICE_DOWNLOAD_SUCCESS")  \
        STATE(SDLM_SERVICE_DOWNLOAD_IN_PROGRESS, "Package Download Progress", "SDLM_SERVICE_DOWNLOAD_IN_PROGRESS")  \
        STATE(SDLM_SERVICE_DOWNLOAD_TIMEOUT, "Package Download Timed Out", "SDLM_SERVICE_DOWNLOAD_TIMEOUT")  \
        STATE(SDLM_SERVICE_DOWNLOAD_NOT_STARTED, "Package Download Not Started", "SDLM_SERVICE_DOWNLOAD_NOT_STARTED")  \
        STATE(SDLM_SERVICE_DOWNLOAD_STOPPED, "Package Download Stopped", "SDLM_SERVICE_DOWNLOAD_STOPPED")  \
        STATE(SDLM_SERVICE_DOWNLOAD_UNKNOWN, "Package Download Unknown", "SDLM_SERVICE_DOWNLOAD_UNKNOWN")  \
        STATE(SDLM_SERVICE_DOWNLOAD_CONTENT_NOT_FOUND, "Package Content not Found", "SDLM_SERVICE_DOWNLOAD_CONTENT_NOT_FOUND")  \
        STATE(SDLM_SERVICE_DOWNLOAD_CONNECTION_REFUSED, "Connection Refused", "SDLM_SERVICE_DOWNLOAD_CONNECTION_REFUSED")  \
        STATE(SDLM_SERVICE_DOWNLOAD_FAILED, "Package Download Failed", "SDLM_SERVICE_DOWNLOAD_FAILED")  /*Download states ends*/\
        STATE(SDLM_SERVICE_SIGNING_VERIFICATION_UNKNOWN, "Package Signing verification Unknown", "SDLM_SERVICE_SIGNING_VERIFICATION_UNKNOWN")  /*Signing verification states starts*/\
        STATE(SDLM_SERVICE_SIGNING_VERIFICATION_TIMEOUT, "Package Signing verification Timeout", "SDLM_SERVICE_SIGNING_VERIFICATION_TIMEOUT") \
        STATE(SDLM_SERVICE_SIGNING_VERIFICATION_CRX_PARSING_FAILED, "CRX Package parsing failed", "SDLM_SERVICE_SIGNING_VERIFICATION_CRX_PARSING_FAILED") \
        STATE(SDLM_SERVICE_SIGNING_VERIFICATION_SUCCESS, "Package Signing verification success", "SDLM_SERVICE_SIGNING_VERIFICATION_SUCCESS") \
        STATE(SDLM_SERVICE_SIGNING_VERIFICATION_FAILED, "Package Signing verification Failed", "SDLM_SERVICE_SIGNING_VERIFICATION_FAILED")  /*Signing verification states ends*/\
        STATE(SDLM_SERVICE_INSTALL_STARTS, "Package Installation Starts", "SDLM_SERVICE_INSTALL_STARTS")  /*Installation states starts*/\
        STATE(SDLM_SERVICE_INSTALL_SUCCESS, "Package Installation Success", "SDLM_SERVICE_INSTALL_SUCCESS")  \
        STATE(SDLM_SERVICE_INSTALL_FAILED, "Package Installation Failed", "SDLM_SERVICE_INSTALL_FAILED") /*Installation states ends*/\
        STATE(SDLM_SERVICE_UNINSTALL_STARTS, "Package UnInstallation Starts", "SDLM_SERVICE_UNINSTALL_STARTS") /*UnInstallation states starts*/\
        STATE(SDLM_SERVICE_UNINSTALL_SUCCESS, "Package UnInstallation Success", "SDLM_SERVICE_UNINSTALL_SUCCESS") \
        STATE(SDLM_SERVICE_UNINSTALL_FAILED, "Package UnInstallation Failed", "SDLM_SERVICE_UNINSTALL_FAILED") /*UnInstallation states ends*/\
        STATE(SDLM_SERVICE_MAX_VALUE, "State Max Value", "SDLM_SERVICE_MAX_VALUE")

#define STATE(a, b, c) a,
typedef enum SDLM_SERVICE_STATES_TAG {
        SDLM_STATE_TABLE
    } SDLM_SERVICE_STATE;
#undef STATE


    inline const char *convertStateToString(SDLM_SERVICE_STATE sdlmState)
    {
#define STATE(a, b, c) b,
        const char *stateStringValue[] = {
                SDLM_STATE_TABLE
        };
#undef STATE
        return stateStringValue[sdlmState];
    }
    inline const char *convertStateToStatusString(SDLM_SERVICE_STATE sdlmState)
    {
#define STATE(a, b, c) c,
        const char *stateStringValue[] = {
                SDLM_STATE_TABLE
        };
#undef STATE
        return stateStringValue[sdlmState];
    }


#define SDLM_CVTMSG_ACTIONTYPE_TABLE \
        CVTMSG_ACTION(CVTMSG_ACTION_NONE, "ACTION_NONE") \
        CVTMSG_ACTION(CVTMSG_ACTION_INSTALL, "INSTALL") \
        CVTMSG_ACTION(CVTMSG_ACTION_UNINSTALL, "UNINSTALL") \
        CVTMSG_ACTION(CVTMSG_ACTION_UPGRADE, "UPGRADE") \
        CVTMSG_ACTION(CVTMSG_ACTION_INVALID, "INVALID")

#define CVTMSG_ACTION(a, b) a,
typedef enum cvtMsgActionTypes {
            SDLM_CVTMSG_ACTIONTYPE_TABLE
    } CVTMSG_ACTION_TYPE;
#undef CVTMSG_ACTION

inline const char *convertCVTMSGActionToString(CVTMSG_ACTION_TYPE actionType)
    {
#define CVTMSG_ACTION(a, b) b,
        const char *actionString[] = {
                SDLM_CVTMSG_ACTIONTYPE_TABLE
        };
#undef CVTMSG_ACTION
        return actionString[actionType];
    }

    inline QString convertSDLMStateToStatusString(SDLM_SERVICE_STATE state)
    {
        QString status = "";
        switch (state) {
            case SDLM_SERVICE_INSTALL_SUCCESS:
            case SDLM_SERVICE_UNINSTALL_SUCCESS:
            case SDLM_SERVICE_CHECKVERSION_PACKAGE_ALREADY_INSTALLED:
                status = CVTMSG_PROCESS_SUCCESS;
                break;
            case SDLM_SERVICE_INSTALL_FAILED:
            case SDLM_SERVICE_UNINSTALL_FAILED:
            case SDLM_SERVICE_CHECKVERSION_FAILED:
            case SDLM_SERVICE_DOWNLOAD_TIMEOUT:
            case SDLM_SERVICE_DOWNLOAD_FAILED:
            case SDLM_SERVICE_DOWNLOAD_NOT_STARTED:
            case SDLM_SERVICE_DOWNLOAD_STOPPED:
            case SDLM_SERVICE_DOWNLOAD_UNKNOWN:
            case SDLM_SERVICE_DOWNLOAD_CONTENT_NOT_FOUND:
            case SDLM_SERVICE_DOWNLOAD_CONNECTION_REFUSED:
            case SDLM_SERVICE_SIGNING_VERIFICATION_UNKNOWN:
            case SDLM_SERVICE_SIGNING_VERIFICATION_TIMEOUT:
            case SDLM_SERVICE_SIGNING_VERIFICATION_FAILED:
            case SDLM_SERVICE_SIGNING_VERIFICATION_CRX_PARSING_FAILED:
                status = CVTMSG_PROCESS_FAILED;
                break;
            case SDLM_SERVICE_CHECKVERSION_STARTS:
            case SDLM_SERVICE_DOWNLOAD_STARTS:
            case SDLM_SERVICE_DOWNLOAD_IN_PROGRESS:
            case SDLM_SERVICE_SIGNING_VERIFICATION_SUCCESS:
            case SDLM_SERVICE_INSTALL_STARTS:
            case SDLM_SERVICE_UNINSTALL_STARTS:
                status = CVTMSG_PROCESS_PROGRESS;
                break;
            default:
                break;
        }
        return status;
    }

}

typedef enum sdlm_sac_status
{
    SDLM_VGDRM_SAC_STATUS_UNKNOWN,
    SDLM_VGDRM_SAC_STATUS_OK,                                /*STB is registered successfully with Head-end*/
    SDLM_VGDRM_SAC_STATUS_FAILURE                             /*SAC failure*/
}SDLM_VGDRM_SAC_STATUS;


/*! \brief Parameters for deployment modes*/
typedef enum sdlm_stb_deployment_mode
{
    SDLM_STB_DEPLOYMENT_MODE_DTH,
    SDLM_STB_DEPLOYMENT_MODE_IPMDU,
    SDLM_STB_DEPLOYMENT_MODE_UNICAST,
    SDLM_STB_DEPLOYMENT_MODE_INVALID = 0xff
} SDLM_STB_DEPLOYMENT_MODE;

/*! \brief Parameters for APP installation status*/
typedef enum sdlm_app_installation_status
{
    SDLM_APP_INSTALLATION_STATUS_UNKNOWN,
    SDLM_APP_INSTALLATION_STATUS_OK,
    SDLM_APP_INSTALLATION_STATUS_FAILURE
} SDLM_APP_INSTALLATION_STATUS;

Q_DECLARE_METATYPE(SDLMServiceEnums::SDLM_API_OTA_UPDATED_STATUS);
#ifdef EXPORT_ENUMS
Q_DECLARE_METATYPE(SDLMServiceEnums::SDLM_SERVICE_STATE);
#endif /*EXPORT_ENUMS*/

#endif /* SDLMSERVICEENUMURATIONS_H_ */
