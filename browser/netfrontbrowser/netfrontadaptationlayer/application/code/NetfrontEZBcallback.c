#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "apievent.h"
#include "apitype.h"
#include "apigui.h"
#include "api_dvci.h"
#include "apiinit.h"
#include "davinciapi.h"

#include "nfengine.h"

#include "netappdef.h"
#include "netfrontkey.h"
#include "netfunctdec.h"
#include "netfrontpanel.h"
#include "netfrontui.h"
#include "netfrontdialog.h"
#include "nfmem.h"
#include "debughelper.h"
#include "nfutil.h"
#ifdef ENABLE_NF_TESTSUITE
#include "nftestsuite.h"
#endif
#include "netfrontdebug.h"

#ifdef NF_DEBUG
    #define NF_DBG(params)  NF_EZBCALLBACK_DBG(params)
#else
    #define NF_DBG(params)
#endif

#ifdef WIN32
#define NF_JS_ALERT_HDR	("NetFront Java Script Alert: ")
static void PrintAlert(const char* in_msg);
#endif

#define IS_ERR_MASK_SET(x) (((x) & NF_ERROR_PAGE_DISPLAY_MASK)?(TRUE):(FALSE))

#define ERROR_PAGE_URL_MAX_LENGTH               (256)


static BOOLEAN f_is_launch_url = FALSE;

/* Temprovary until navigation issues are sorted */
extern void NetFrontNavigation_Reset(void);

static slim_int HandleCmdContentError(TBrowserCommand* in_cmd, TBrowserReply* in_reply);
static void PageLoadingCompleted(void);
static STATUS CloseBrowserWindow(TBrowserCommand *in_cmd, TBrowserReply *in_reply);
#ifdef NF_ERROR_PAGE_URL
static void DisplayErrorPage(TBrowserCommand *in_cmd, TBrowserReply *in_reply);
#endif /* NF_ERROR_PAGE_URL */
static void SetLaunchUrlFlag(BOOLEAN flag);

#ifdef MEMORY_TEST
static void LogMemoryStatus(LONG percentage);
#endif

#ifdef PERFORMANCE_TEST
    ULONG start = 0;
    ULONG end = 0;

    extern void printNetTotal(void);
    extern void printWaveTotal(void);

    static void LogPerformanceStatus(LONG percentage);
    static void PrintfPerformanceStats(void);
#endif

void ezfront_port_initialize(void* pd);
void ezfront_port_finalize(void* pd);


/* EZB call backs */

/* Command callbacks */
slim_int NetFrontpre_CommandCallBack(NF_ENGINE_DATA_TYPE_EFront self,
                void* args,
                TBrowserCommand* in_cmd,
                TBrowserReply* in_reply)
{
    STATUS status = ERROR;
    slim_int ret  = NF_ENGINE_DATA_TYPE_FRONT_MSG_DEFAULT;
    TRect cur_r;

    switch (in_cmd->fCommandID)
    {
    case SLIM_BRCOMMAND_QUERY_SETLOCATION:
#ifdef PATCH_IGNORE_KEYS_ON_LOADING
        NetfrontEng_SetPageLoadingStatus(TRUE);
#endif /*PATCH_IGNORE_KEYS_ON_LOADING*/
        NetFrontNavigation_Reset();
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_SETLOCATION"));
        break;
    case SLIM_BRCOMMAND_QUERY_REQUESTINCLUSION:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_REQUESTINCLUSION"));
        break;
    case SLIM_BRCOMMAND_QUERY_HISTORYBACKFORW:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_HISTORYBACKFORW"));
        in_reply->uHistoryBackForw.fDoHistoryBackForw = slim_true;
        break;
    case SLIM_BRCOMMAND_QUERY_COOKIE_DIALOG: // HMA => deciding on cookie acceptation up to a property  ?
        in_reply->uCookieDialog.fAcceptCookie = slim_true;
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_COOKIE_DIALOG"));
        ret = NF_ENGINE_DATA_TYPE_FRONT_MSG_OK;
        break;
    case SLIM_BRCOMMAND_QUERY_CONNECT_DIALOG:
        in_reply->uConnectDialog.fDoConnect = slim_false;
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_CONNECT_DIALOG"));
        break;
    case SLIM_BRCOMMAND_QUERY_REDIRECT_DIALOG:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_REDIRECT_DIALOG"));
        break;
    case SLIM_BRCOMMAND_QUERY_POST_DIALOG:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_POST_DIALOG"));
        break;
    case SLIM_BRCOMMAND_QUERY_AUTH_DIALOG:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_AUTH_DIALOG"));
        in_reply->uAuthDialog.fConfirmed = slim_true;
        in_reply->uAuthDialog.fUserName = (slim_char *)"response";           // hard-coded here but expected to be retrieved from string <url>
        in_reply->uAuthDialog.fPassword = (slim_char *)"machefer";       // hard-coded here but expected to be retrieved from string <url>
        ret = NF_ENGINE_DATA_TYPE_FRONT_MSG_OK;
        break;

    case SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG:
    {
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG"));

        if (SLIM_CERT_FATAL_ERR_MASK &
            in_cmd->u.ServerCertConfirmDialog.fVerifyResult)
        {
            if (SLIM_CERT_E_DECODE &
                in_cmd->u.ServerCertConfirmDialog.fVerifyResult)
            {
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG SLIM_CERT_DECODE - Cannot decode certificate."));
            }
            if (SLIM_CERT_E_VERIFY &
                in_cmd->u.ServerCertConfirmDialog.fVerifyResult)
            {
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG SLIM_CERT_VERIFY - Cannot verify signature."));
            }
            if (SLIM_CERT_E_SIGN_ALGO &
                in_cmd->u.ServerCertConfirmDialog.fVerifyResult)
            {
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG SLIM_CERT_SIGN_ALGO - Unknown signature algorithm."));
            }
            if (SLIM_CERT_E_BAD_CHAIN &
                in_cmd->u.ServerCertConfirmDialog.fVerifyResult)
            {
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG SLIM_CERT_BAD_CHAIN - Invalid certificate chain."));
            }
            if (SLIM_CERT_E_TRUST &
                in_cmd->u.ServerCertConfirmDialog.fVerifyResult)
            {
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG SLIM_CERT_TRUST - Certificate is untrusted."));
            }
        }
        else
        {
            if (SLIM_CERT_E_BASIC_CONSTRAINTS &
                in_cmd->u.ServerCertConfirmDialog.fVerifyResult)
            {
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG SLIM_CERT_BASIC_CONSTRAINTS - Basic constraints violation."));
            }
            if (SLIM_CERT_E_KEY_USAGE &
                in_cmd->u.ServerCertConfirmDialog.fVerifyResult)
            {
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG SLIM_CERT_KEY_USAGE - Incorrect usage of key and extended key."));
            }
            if (SLIM_CERT_E_UNSUPPORTED_EXTENSIONS &
                in_cmd->u.ServerCertConfirmDialog.fVerifyResult)
            {
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG SLIM_CERT_UNSUPPORTED_EXTENSIONS - Unsupported critical extension exists."));
            }
            if (SLIM_CERT_E_NOCRL &
                in_cmd->u.ServerCertConfirmDialog.fVerifyResult)
            {
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG SLIM_CERT_NOCRL - CRL for invalid confirmation not found."));
            }
            if (SLIM_CERT_E_REVOKED &
                in_cmd->u.ServerCertConfirmDialog.fVerifyResult)
            {
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG SLIM_CERT_REVOKED - Certificate has been revoked."));
            }
            if (SLIM_CERT_E_NOISSUER
                & in_cmd->u.ServerCertConfirmDialog.fVerifyResult)
            {
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG SLIM_CERT_NOISSUER - Certificate of issuer is not found."));
            }
            if (SLIM_CERT_E_INVALID_CN
                & in_cmd->u.ServerCertConfirmDialog.fVerifyResult)
            {
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG SLIM_CERT_INVALID_CN - CN of server certificate does not match host name."));
            }
            if (SLIM_CERT_E_EXPIRED
                & in_cmd->u.ServerCertConfirmDialog.fVerifyResult)
            {
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG SLIM_CERT_EXPIRED - Certificate has been expired."));
            }
            if (SLIM_CERT_E_ROOT_EXPIRED
                & in_cmd->u.ServerCertConfirmDialog.fVerifyResult)
            {
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_SERVER_CERT_CONFIRM_DIALOG SLIM_CERT_ROOT_EXPIRED - Root certificate has been expired."));
            }
        }
        in_reply->uServerCertConfirmDialog.fConfirmed = slim_true;
        ret = NF_ENGINE_DATA_TYPE_FRONT_MSG_OK;
        break;
    }

    case SLIM_BRCOMMAND_QUERY_CLIENT_CERT_SELECT_DIALOG:
    {
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_CLIENT_CERT_SELECT_DIALOG"));
        break;
    }

    case SLIM_BRCOMMAND_QUERY_START_SCRIPT:
    {
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_START_SCRIPT"));
        break;
    }
    case SLIM_BRCOMMAND_QUERY_JS_ALERT_DIALOG:
    {
        slim_char* msg = slim_nil;
        if ((in_cmd->u.JSAlertDialog.fMessage != slim_nil) && ((msg = TString_Lock(in_cmd->u.JSAlertDialog.fMessage)) != slim_nil))
        {
#ifdef ENABLE_DIALOG_BOX
            slim_bool replyWait = slim_false;
            replyWait = NetfrontDisplayDialogBox(DIALOG_BOX_ALERT, msg, self, in_cmd, in_reply);
            if (replyWait)
                ret = NF_ENGINE_DATA_TYPE_FRONT_MSG_WAIT;
#endif /* ENABLE_DIALOG_BOX */

#ifdef WIN32
		PrintAlert(msg);
#endif /* WIN32 */
            NF_IEX_DBG(("[IEX]- Alert String = %s", msg));
            NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_JS_ALERT_DIALOG - String = %s", msg));
#ifdef ENABLE_NF_TESTSUITE
            printf("NetFrontpre_CommandCallBack: NF_TESTSUITE_RESULTS: [%s]\n", msg);
            NFTESTSUITE_WriteDataIntoXML(msg);
#endif /*ENABLE_NF_TESTSUITE*/
            TString_Unlock(in_cmd->u.JSAlertDialog.fMessage);
        }
        else
        {
            NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_JS_ALERT_DIALOG - NULL message"));
        }
        break;
    }

#ifdef ENABLE_DIALOG_BOX
    case SLIM_BRCOMMAND_QUERY_JS_CONFIRM_DIALOG:
        {
            slim_bool replyWait = slim_false;
            slim_char *msg = TString_Lock(in_cmd->u.JSConfirmDialog.fMessage) ;
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_JS_CONFIRM_DIALOG"));
            replyWait = NetfrontDisplayDialogBox(DIALOG_BOX_CONFIRM,msg,self,in_cmd,in_reply);
            if(replyWait)
                ret = NF_ENGINE_DATA_TYPE_FRONT_MSG_WAIT;
            TString_Unlock(in_cmd->u.JSConfirmDialog.fMessage) ;
        }
        break;

    case SLIM_BRCOMMAND_QUERY_JS_PROMPT_DIALOG:
        {
            slim_bool replyWait = slim_false;
            slim_char *msg = TString_Lock(in_cmd->u.JSPromptDialog.fMessage) ;
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_JS_PROMPT_DIALOG"));
            replyWait = NetfrontDisplayDialogBox(DIALOG_BOX_PROMPT,msg,self,in_cmd,in_reply);
            if(replyWait)
                ret = NF_ENGINE_DATA_TYPE_FRONT_MSG_WAIT;
            TString_Unlock(in_cmd->u.JSPromptDialog.fMessage) ;
        }
        break;
#endif /*end of ENABLE_DIALOG_BOX*/

    case SLIM_BRCOMMAND_QUERY_JS_HTTP_REQUEST:
    {
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_JS_HTTP_REQUEST"));
        break;
    }
#ifdef SLIM_CONFIG_USE_WMLSCRIPT
    case SLIM_BRCOMMAND_QUERY_WMLS_ALERT_DIALOG:
    {
        break;
    }

    case SLIM_BRCOMMAND_QUERY_WMLS_CONFIRM_DIALOG:
    {
        break;
    }

    case SLIM_BRCOMMAND_QUERY_WMLS_PROMPT_DIALOG:
    {
        break;
    }
#endif /* SLIM_CONFIG_USE_WMLSCRIPT */

    case SLIM_BRCOMMAND_QUERY_OPEN_WINDOW:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_OPEN_WINDOW"));
        break;
    case SLIM_BRCOMMAND_QUERY_CLOSE_WINDOW:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_CLOSE_WINDOW"));
        status = CloseBrowserWindow(in_cmd, in_reply);
        if (OK == status)
        {
            /* Sending the return status as OK to avoid NF engine default's action */
            ret = NF_ENGINE_DATA_TYPE_FRONT_MSG_OK;
        }
        break;
    case SLIM_BRCOMMAND_QUERY_START_PLUGIN:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_START_PLUGIN"));
        break;
    case SLIM_BRCOMMAND_NOTIFY_REQUEST_RENOVATE:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_NOTIFY_REQUEST_RENOVATE"));
        break;
    case SLIM_BRCOMMAND_NOTIFY_HELPER_TYPEAVAIL:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_NOTIFY_HELPER_TYPEAVAIL"));
        break;;
    case SLIM_BRCOMMAND_NOTIFY_HELPER_DONE:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_NOTIFY_HELPER_DONE"));
        break;
    case SLIM_BRCOMMAND_NOTIFY_HELPER_PROGRESSINFO:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_NOTIFY_HELPER_PROGRESSINFO"));
        break;
    case SLIM_BRCOMMAND_NOTIFY_DELETE_WINDOW:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_NOTIFY_DELETE_WINDOW"));
        break;

    case SLIM_BRCOMMAND_NOTIFY_STREAM_STATE:
    {
        switch (in_cmd->u.StreamState.fState)
        {
            case SLIM_BROWSER_STREAMSTATE_NEW:
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BROWSER_STREAMSTATE_NEW"));
                break;
            case SLIM_BROWSER_STREAMSTATE_REQ_SSL_HANDSHAKING:
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BROWSER_STREAMSTATE_REQ_SSL_HANDSHAKING"));
                break;
            case SLIM_BROWSER_STREAMSTATE_REQ_SSL_HANDSHAKED:
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_REQUESTINCLUSION"));
                break;
            case SLIM_BROWSER_STREAMSTATE_DELETE:
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BROWSER_STREAMSTATE_DELETE"));
                break;
            default:
                NF_DBG(("NetFrontpre_CommandCallBack : default"));
                break;
        }
        break;
    }
    case SLIM_BRCOMMAND_NOTIFY_CONTENT_STATE:
    {
        switch (in_cmd->u.ContentState.fState)
        {
            case SLIM_BROWSER_CONTENTSTATE_OPEN: /* Connection started */
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BROWSER_CONTENTSTATE_OPEN"));
                break;
            case SLIM_BROWSER_CONTENTSTATE_CONNECTING: /* Connecting */
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BROWSER_CONTENTSTATE_CONNECTING"));
                break;
            case SLIM_BROWSER_CONTENTSTATE_SSLHANDSHAKING: /* SSL handshaking */
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BROWSER_CONTENTSTATE_SSLHANDSHAKING"));
                break;
            case SLIM_BROWSER_CONTENTSTATE_REQUESTING: /* Sending HTTP request */
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BROWSER_CONTENTSTATE_REQUESTING"));
                break;
            case SLIM_BROWSER_CONTENTSTATE_TRANSFERSTART: /* Transfer started */
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BROWSER_CONTENTSTATE_TRANSFERSTART"));
                break;
            case SLIM_BROWSER_CONTENTSTATE_TRANSFERRING: /* Transferring */
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BROWSER_CONTENTSTATE_TRANSFERRING"));
                break;
            case SLIM_BROWSER_CONTENTSTATE_TRANSFERRED: /* Transfer completed or canceled */
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BROWSER_CONTENTSTATE_TRANSFERRED"));
                break;
            case SLIM_BROWSER_CONTENTSTATE_READINGCACHE: /* Reading cache */
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BROWSER_CONTENTSTATE_READINGCACHE"));
                break;
            case SLIM_BROWSER_CONTENTSTATE_READINGFILE: /* Reading file */
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BROWSER_CONTENTSTATE_READINGFILE"));
                break;
            default:
                NF_DBG(("NetFrontpre_CommandCallBack : default"));
                break;
        }
        break;
    }

    case SLIM_BRCOMMAND_NOTIFY_PANE_STATE:
    {
        switch (in_cmd->u.PaneState.fState)
        {
            case SLIM_BROWSER_PANESTATE_DOCSTART:
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BROWSER_PANESTATE_DOCSTART"));
                TPLPlate_GetContentRect(in_cmd->u.PaneState.fPane->fAWSPane, &cur_r);
                //cleanBuffer(cur_r);
                break;
            case SLIM_BROWSER_PANESTATE_DOCCHANGE:
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BROWSER_PANESTATE_DOCCHANGE"));

                break;
            case SLIM_BROWSER_PANESTATE_DOCDONE:
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BROWSER_PANESTATE_DOCDONE"));
                break;
            default:
                NF_DBG(("NetFrontpre_CommandCallBack : default"));

                break;
        }
        break;
    }

    case SLIM_BRCOMMAND_NOTIFY_WINDOW_STATE:
    {
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_NOTIFY_WINDOW_STATE"));
        switch (in_cmd->u.WindowState.fState)
        {
            case SLIM_BROWSER_WINSTATE_DOCSTART:
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BROWSER_WINSTATE_DOCSTART"));
                break;
            case SLIM_BROWSER_WINSTATE_DOCNETREAD:
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BROWSER_WINSTATE_DOCNETREAD"));
                break;
            case SLIM_BROWSER_WINSTATE_DOCDONE:
                NF_DBG(("NetFrontpre_CommandCallBack :SLIM_BROWSER_WINSTATE_DOCDONE"));
                break;

/* Pre callback is used for showing the icon and Post callback is used for hiding the icon,
inorder to have proper window of loading icon display */
#ifdef STB_PATCHES_WINSTATE_DOCLOAD
            case SLIM_BROWSER_WINSTATE_DOCSTARTLOAD:
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BROWSER_WINSTATE_DOCSTARTLOAD"));
                NETFRONTENG_ShowLoadingIcon(LOADING_ICON_EVENT_DOC_START);
                break;

            case SLIM_BROWSER_WINSTATE_DOCDONELOAD:
                NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BROWSER_WINSTATE_DOCDONELOAD"));
                break;
#endif /* STB_PATCHES_WINSTATE_DOCLOAD */

            default:
                NF_DBG(("NetFrontpre_CommandCallBack : default"));
                break;
        }
        break;
    }

    case SLIM_BRCOMMAND_NOTIFY_FRAMESET_STATE:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_NOTIFY_FRAMESET_STATE"));
        break;

    case SLIM_BRCOMMAND_NOTIFY_WINDOW_PROGRESSINFO:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_NOTIFY_WINDOW_PROGRESSINFO"));
        break;


    case SLIM_BRCOMMAND_NOTIFY_CONTENT_ERROR:
        ret = HandleCmdContentError(in_cmd, in_reply);
        break;

    case SLIM_BRCOMMAND_NOTIFY_XML_SAX_ERROR:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_NOTIFY_XML_SAX_ERROR"));
        break;
    case SLIM_BRCOMMAND_NOTIFY_WML_ERROR:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_NOTIFY_WML_ERROR"));
        break;
    case SLIM_BRCOMMAND_NOTIFY_ERROR:
    {
        switch (in_cmd->u.Error.fErrorCode)
        {
            case SLIM_BROWSER_ERROR_NOMEMORY:
            {
                NF_MEMORY_TEST_DBG(("!!!!!!!!!!!!!!!!!!!!   SLIM_BROWSER_ERROR_NOMEMORY   !!!!!!!!!!!!!!!!!!!!!"));
                NF_ERROR_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_NOTIFY_ERROR SLIM_BROWSER_ERROR_NOMEMORY"));
                break;
            }
#ifdef ENABLE_DEFAULT_BACK_KEY_HANDLING
         case SLIM_BROWSER_ERROR_KEY_NOT_HANDLED:
             NETFRONTEVENTHANDLER_DefaultKeyHandling(in_cmd->u.Error.fErrorParam);
             NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_NOTIFY_ERROR SLIM_BROWSER_ERROR_KEY_NOT_HANDLED"));
             break;
#endif
         case SLIM_BROWSER_ERROR_NOMEMORY_IMAGE:
            NF_MEMORY_TEST_DBG(("!!!!!!!!!!!!!!!!!!!!   SLIM_BROWSER_ERROR_NOMEMORY_IMAGE   !!!!!!!!!!!!!!!!!!!!!"));
            NF_ERROR_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_NOTIFY_ERROR SLIM_BROWSER_ERROR_NOMEMORY_IMAGE"));
            break;
        default:
            NF_ERROR_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_NOTIFY_ERROR: fErrorCode[%d]", in_cmd->u.Error.fErrorCode));
            break;
        }
        break;
    }

    case SLIM_BRCOMMAND_NOTIFY_INPUT_FORMAT_ERROR:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_NOTIFY_INPUT_FORMAT_ERROR")); break;
    case SLIM_BRCOMMAND_QUERY_VIEWERWIN_SETLOCATION:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_VIEWERWIN_SETLOCATION"));
        break;
    case SLIM_BRCOMMAND_QUERY_VIEWERWIN_REQUESTINCLUSION: // inclusion type is set to fSubType
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_VIEWERWIN_REQUESTINCLUSION"));  break;
    case SLIM_BRCOMMAND_QUERY_DETECT_VIRUS:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_QUERY_DETECT_VIRUS")); break;
    case SLIM_BRCOMMAND_NOTIFY_VIRUSCHECKLOG:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_NOTIFY_VIRUSCHECKLOG"));  break;
    case SLIM_BRCOMMAND_NOTIFY_VIRUSCHKERROR:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_NOTIFY_VIRUSCHKERROR"));  break;
    case SLIM_BRCOMMAND_NOTIFY_BROWSING_MODE:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_NOTIFY_BROWSING_MODE"));  break;
    case SLIM_BRCOMMAND_TYPES:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_TYPES"));
        break;
    case SLIM_BRCOMMAND_OEM:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_OEM"));
        break;
    case SLIM_BRCOMMAND_NSPLUGIN:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_NSPLUGIN"));
        break;
    case SLIM_BRCOMMAND_NF:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_NF"));
        break;
    case SLIM_BRCOMMAND_USER:
        NF_DBG(("NetFrontpre_CommandCallBack : SLIM_BRCOMMAND_USER"));
        break;
    default:
        NF_DBG(("NetFrontpre_CommandCallBack : default"));
    break;

    }
    return ret;
}


slim_int NetFrontpost_CommandCallBack(NF_ENGINE_DATA_TYPE_EFront self,
                 void* args,
                 TBrowserCommand* in_cmd,
                 TBrowserReply* in_reply)
{
    slim_int ret = NF_ENGINE_DATA_TYPE_FRONT_MSG_DEFAULT;

    switch (in_cmd->fCommandID)
    {
      case SLIM_BRCOMMAND_NOTIFY_PANE_STATE:
         switch (in_cmd->u.PaneState.fState)
         {
            case SLIM_BROWSER_PANESTATE_DOCDONE:
                NF_DBG(("NetFrontpost_CommandCallBack : SLIM_BROWSER_PANESTATE_DOCDONE"));
                break;
            case SLIM_BROWSER_PANESTATE_DOCSTART:
                NF_DBG(("NetFrontpost_CommandCallBack : SLIM_BROWSER_PANESTATE_DOCSTART"));
                break;
            default:
                NF_DBG(("NetFrontpost_CommandCallBack default"));
                break;
         }
         break;

      case SLIM_BRCOMMAND_NOTIFY_WINDOW_STATE:
         switch (in_cmd->u.WindowState.fState)
         {
             case SLIM_BROWSER_WINSTATE_DOCDONE:
                NF_DBG(("NetFrontpost_CommandCallBack :FINISH LOADING DOC"));
                PageLoadingCompleted();
                break;

/* Pre callback is used for showing the icon and Post callback is used for hiding the icon,
inorder to have proper window of loading icon display */
#ifdef STB_PATCHES_WINSTATE_DOCLOAD
             case SLIM_BROWSER_WINSTATE_DOCSTARTLOAD:
                NF_DBG(("NetFrontpost_CommandCallBack : SLIM_BROWSER_WINSTATE_DOCSTARTLOAD"));
                break;

            case SLIM_BROWSER_WINSTATE_DOCDONELOAD:
                NF_DBG(("NetFrontpost_CommandCallBack : SLIM_BROWSER_WINSTATE_DOCDONELOAD"));
                NETFRONTENG_HideLoadingIcon(LOADING_ICON_EVENT_DOC_END);

#if defined(SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG) && defined(SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES)
                NFDEBUG_MemoryStatistics();
#endif /* SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG && SLIM_CONFIG_MEMORY_CONSUMPTION_DEBUG_TYPES */
                break;
#endif /* STB_PATCHES_WINSTATE_DOCLOAD */

             default:
                break;
         }
         break;
    }

  return ret;
}

/* Panel call back */
void NetFrontPanelEventHandler(NF_ENGINE_DATA_TYPE_EFront app, void* arg, NF_ENGINE_DATA_TYPE_SEUIEvent* event)
{
    char                    title[NETFRONT_MAX_STR_LEN];
    char                    url[NETFRONT_MAX_STR_LEN];
    slim_int                ln;

    memset(title,0,sizeof(title));
    memset(url,0,sizeof(url));
    ln = NETFRONT_MAX_STR_LEN;

    switch(event->fID)
    {
        case NF_ENGINE_DATA_TYPE_UI_PANEL_NEW :
            break;

        case NF_ENGINE_DATA_TYPE_UI_PANEL_TITLE_URL :
        {

            if (event->fPanel == NetfrontPanel_GetContentPanel())
            {
               #ifdef ENABLE_STATUS_BAR
                    StatusBarSetURL();
               #endif /*ENABLE_STATUS_BAR*/
            }
            break;
        }

        case NF_ENGINE_DATA_TYPE_UI_PANEL_ACTIVATE :
            break;

        case NF_ENGINE_DATA_TYPE_UI_PANEL_DELETE :
            break;

        case NF_ENGINE_DATA_TYPE_UI_PANEL_PERCENTAGE :
        {
            if (event->fPanel == NetfrontPanel_GetContentPanel())
                {

                    #ifdef PERFORMANCE_TEST
                        LogPerformanceStatus(event->u.fPercentage);
                    #endif
                    #ifdef ENABLE_STATUS_BAR
                        StatusBarSetPercentage(event->u.fPercentage);
                    #endif /*ENABLE_STATUS_BAR*/
#ifdef ENABLE_CONTEXTUAL_ZOOM
                    PanelZoomLoadSetPercentage(event->u.fPercentage);
#endif /*end of ENABLE_CONTEXTUAL_ZOOM*/
                }
            break;
        }

        case NF_ENGINE_DATA_TYPE_UI_PANEL_BUTTONS :
        {
            NetfrontPanel_SetMenuButtonState(event->fPanel, event->u.fButtons);
            break;
        }
    }
}


void NetFrontSchemaEventHandler(NF_ENGINE_DATA_TYPE_EFront app, void* arg, slim_char* in_url)
{
    NF_DBG(("NetFrontSchemaEventHandler: %s", in_url));
}



/******************************************************************************\

\******************************************************************************/

void ezfront_port_initialize(void* pd)
{
}

void ezfront_port_finalize(void* pd)
{
}

static slim_int HandleCmdContentError(TBrowserCommand* in_cmd, TBrowserReply* in_reply)
{
    slim_int ret_status = NF_ENGINE_DATA_TYPE_FRONT_MSG_DEFAULT;
    BOOLEAN is_error_display_req = FALSE;

    switch (in_cmd->u.ContentError.fErrorCode)
    {
        /* HTTP, Authorization Related error codes */
        case SLIM_HTTP_E_DNS_INVAL:
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_DNS);
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_DNS_INVAL"));
            break;
        case SLIM_HTTP_E_DNS_NOSERVER:
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_DNS);
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_DNS_NOSERVER"));
            break;
        case SLIM_HTTP_E_DNS_TIMEDOUT:
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_DNS);
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_DNS_TIMEDOUT"));
            break;
        case SLIM_HTTP_E_DNS_NOTFOUND:
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_DNS);
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_DNS_NOTFOUND"));
            break;
        case SLIM_HTTP_E_TCP_OPEN:
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_TCP);
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_TCP_OPEN"));
            break;
        case SLIM_HTTP_E_TCP_CONNECT:
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_TCP);
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_TCP_CONNECT"));
            break;
        case SLIM_HTTP_E_TCP_READ:
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_TCP);
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_TCP_READ"));
            break;
        case SLIM_HTTP_E_TCP_WRITE:
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_TCP);
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_TCP_WRITE"));
            break;
        case SLIM_HTTP_E_SSL_CONNECT:
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_SSL);
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_SSL_CONNECT"));
            break;
        case SLIM_HTTP_E_SSL_HANDSHAKE:
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_SSL);
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_SSL_HANDSHAKE"));
            break;
        case SLIM_HTTP_E_SSL_READ:
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_SSL);
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_SSL_READ"));
            break;
        case SLIM_HTTP_E_SSL_WRITE:
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_SSL);
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_SSL_WRITE"));
            break;
        case SLIM_HTTP_E_REQTIMEDOUT:
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_TIMEOUT);
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_REQTIMEDOUT"));
            break;
        case SLIM_HTTP_E_RSPTIMEDOUT:
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_TIMEOUT);
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_RSPTIMEDOUT"));
            break;
        case SLIM_HTTP_E_CACHE_NONE:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_CACHE_NONE"));
            break;
        case SLIM_HTTP_E_CACHE_EXPIRE:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_CACHE_EXPIRE"));
            break;
        case SLIM_HTTP_E_AUTH_UNKNOWN:
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_AUTH);
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_AUTH_UNKNOWN"));
            break;
        case SLIM_HTTP_E_AUTH_NOHEADER:
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_AUTH);
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_AUTH_NOHEADER"));
            break;
        case SLIM_HTTP_E_AUTH_FORMAT:
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_AUTH);
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_AUTH_FORMAT"));
            break;
        case SLIM_HTTP_E_REDIRECT_FORMAT:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_REDIRECT_FORMAT"));
            break;
        case SLIM_HTTP_E_REDIRECT_CANCELED:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_REDIRECT_CANCELED"));
            break;
        case SLIM_HTTP_E_REQ_HEADER_SIZEOVER:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_REQ_HEADER_SIZEOVER"));
            break;
        case SLIM_HTTP_E_REQ_BODY_SIZEOVER:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_REQ_BODY_SIZEOVER"));
            break;
        case SLIM_HTTP_E_RSP_HEADER_SIZEOVER:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_RSP_HEADER_SIZEOVER"));
            break;
        case SLIM_HTTP_E_REQ_TOOMANYCONTINUE:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_REQ_TOOMANYCONTINUE"));
            break;
        case SLIM_HTTP_E_TLS_INTOLERANT:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_TLS_INTOLERANT"));
            break;
        case SLIM_HTTP_E_CONTENT_ENCODING:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_CONTENT_ENCODING"));
            break;

        /* File Related */
        case SLIM_FILEP_E_OPEN:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_FILEP_E_OPEN"));
/* NF won't post 'SLIM_BROWSER_WINSTATE_DOCDONELOAD' event, if file open gets failed */
#ifdef STB_PATCHES_WINSTATE_DOCLOAD
            NETFRONTENG_HideLoadingIcon(LOADING_ICON_EVENT_DOC_END);
#endif /* STB_PATCHES_WINSTATE_DOCLOAD */
            break;
        case SLIM_FILEP_E_READ:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_FILEP_E_READ"));
            break;

        /* Conent Error Codes */
        case SLIM_CONTENT_E_SIZEOVER:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_CONTENT_E_SIZEOVER"));
            break;

#if defined(NF_VERSION_MAJOR_FOUR) && defined(STB_PATCHES_SOP_BLACK_LIST)
        case SLIM_CONTENT_E_NO_CONTENT:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_CONTENT_E_NO_CONTENT"));
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_ALL);
            break;
        case SLIM_CONTENT_E_NO_CONTENT_INCLUSION:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_CONTENT_E_NO_CONTENT_INCLUSION"));
#ifdef STB_PATCHES_DISABLE_HISTORY_BLACK_LIST
            if (TRUE == NF_ENABLE_ERROR_PAGE_ON_DISALLOWD_ASSET)
            {
                EBL_UpdateHistoryBlacklistMask(nfc.engine_instance.appEzFront);
                is_error_display_req = TRUE;
            }
#endif /* STB_PATCHES_DISABLE_HISTORY_BLACK_LIST */
            break;
#endif /* NF_VERSION_MAJOR_FOUR && STB_PATCHES_SOP_BLACK_LIST */

        case SLIM_CONTENT_E_TOOMANYREDIRECT:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_CONTENT_E_TOOMANYREDIRECT"));
            break;
        case SLIM_CONTENT_E_TOOMANYAUTH:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_CONTENT_E_TOOMANYAUTH"));
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_AUTH);
            break;
        case SLIM_CONTENT_E_BADMIMETYPE:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_CONTENT_E_BADMIMETYPE"));
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_BADMIME);
            break;

        /* Dvb(DSMCC) related Error codes */
#if defined(SLIM_CONFIG_USE_HBBTV) && defined(NF_VERSION_MAJOR_FOUR)
        case SLIM_DVB_E_OPEN:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_DVB_E_OPEN"));
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_DVB);
            break;

        case SLIM_DVB_E_READ:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_DVB_E_READ"));
            is_error_display_req = IS_ERR_MASK_SET(NF_ERROR_TYPE_MASK_DVB);
            break;
#endif /* SLIM_CONFIG_USE_HBBTV && NF_VERSION_MAJOR_FOUR */

        /* General Error Codes */
        case SLIM_E_GENERIC:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_E_GENERIC"));
            break;
        case SLIM_E_WOULDBLOCK:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_E_WOULDBLOCK"));
            break;
        case SLIM_E_IOSLEEP:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_E_IOSLEEP"));
            break;
        case SLIM_E_TIMEDOUT:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_E_TIMEDOUT"));
            break;
        case SLIM_E_NOTFOUND:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_E_NOTFOUND"));
            break;
        case SLIM_E_NOMEM:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_E_NOMEM"));
            break;
        case SLIM_E_STRPIPE:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_E_STRPIPE"));
            break;
        case SLIM_E_INVAL:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_E_INVAL"));
            break;
        case SLIM_E_EOF:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_E_EOF"));
            break;
        case SLIM_E_NOTSUPPORTED:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_E_NOTSUPPORTED"));
            break;
        case SLIM_E_FOUND:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_E_FOUND"));
            break;
        case SLIM_E_EXCEPTION:
            NF_ERROR_DBG(("HandleCmdContentError: SLIM_E_EXCEPTION"));
            break;

#ifdef SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS
        case SLIM_HTTP_E_CONTENT_EXCEPTION:
        {
            slim_char   *str_err    = NULL;

            NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_CONTENT_EXCEPTION"));

            if (slim_nil != in_cmd->u.ContentError.fMessage)
            {
                str_err = TString_Lock(in_cmd->u.ContentError.fMessage);

                NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_CONTENT_EXCEPTION - %s", str_err));

#ifdef WIN32
                PrintAlert(str_err);
#endif /* WIN32 */

                TString_Unlock((in_cmd->u.ContentError.fMessage));
            }
            else
            {
                NF_ERROR_DBG(("HandleCmdContentError: SLIM_HTTP_E_CONTENT_EXCEPTION - fMessage is NULL"));
            }

            break;
        }
#endif /* SLIM_CONFIG_CONTENT_ERROR_EXCEPTIONS */

        default:
            NF_ERROR_DBG(("HandleCmdContentError: default"));
            break;
    }

#ifdef NF_ERROR_PAGE_URL
    if (is_error_display_req == TRUE)
    {
        NF_DBG(("HandleCmdContentError: Calling DisplayErrorPage"));
        DisplayErrorPage(in_cmd, in_reply);
    }
#endif

    return ret_status;
}

void NetFront_PeerFocusHandlerSetFocus(void)
{

    TBrowserLib*            browserLib;
    TFocusHandler*          focusHandler;
    TBrowserWindow*         browserWindow;
    TBrowser*               ezFrontEngine;

    browserLib    = NF_ENGINE_API_Front_getBrowserLib(nfc.engine_instance.appEzFront);
    focusHandler  = (TFocusHandler *)browserLib->fFocusHandler;
    browserWindow = NF_ENGINE_API_Panel_getBrowserWindow(f_hezpanel);
    ezFrontEngine = NF_ENGINE_API_Front_getBrowser(nfc.engine_instance.appEzFront);

    TBrowser_WindowSetAutoSetFocus(ezFrontEngine, browserWindow, slim_true);

}

static void PageLoadingCompleted(void)
{
    NF_DUMP_HISTORY(("DOCUMENT DONE"));
    if (NFUTIL_IsErrorPageDisplayed() == FALSE)
    {
        NFUTIL_HistoryRemoveErrorPageEntry();
    }

#ifdef ENABLE_CONTEXTUAL_ZOOM
    PanelZoomSetShowIcon(TRUE);
    ContextualZoomScrollPane();
#endif /*end of ENABLE_CONTEXTUAL_ZOOM*/
#ifdef MEMORY_TEST
    NFMEM_Stats(TRUE);
#endif /* MEMORY_TEST */
#ifdef PATCH_IGNORE_KEYS_ON_LOADING
    NetfrontEng_SetPageLoadingStatus(FALSE);
#endif /*PATCH_IGNORE_KEYS_ON_LOADING*/
#ifdef ENABLE_NF_TESTSUITE
    NFTESTSUITE_WriteByteDataInFile();
#endif /*ENABLE_NF_TESTSUITE*/
}


static STATUS CloseBrowserWindow(TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
    STATUS status                      = ERROR;
    NF_ENGINE_DATA_TYPE_EPanel e_panel = NULL;
    TBrowserWindow *current_window     = NULL;

    in_reply->uCloseWindow.fClose = slim_false;
    e_panel = NetfrontPanel_GetContentPanel();
    if (NULL != e_panel)
    {
        /* Get current window */
        current_window = EBLPanel_getBrowserWindow(e_panel);
        if (NULL != current_window)
        {
            /* Check if current window is same as that of requested window */
            if ((current_window == in_cmd->u.CloseWindow.fWindow) &&
                (in_cmd->u.CloseWindow.fBy == SLIM_BRWCMD_CLOSE_WINDOW_BY_SCRIPT))
            {
                APISetMarkerEvent(MARKER_NETFRONT_TERMINATE_APPLICATION);
                NF_DBG(("CloseBrowserWindow: Marker event set to terminate netfront browser"));
                in_reply->uCloseWindow.fClose = slim_true;
                status = OK;
            }
            else
            {
                NF_DBG(("CloseBrowserWindow: Requested window and current window mismatch"));
            }
        }
        else
        {
            NF_DBG(("CloseBrowserWindow: EBLPanel_getBrowserWindow returned NULL"));
        }
    }
    else
    {
        NF_DBG(("CloseBrowserWindow: NetfrontPanel_GetContentPane returned NULL"));
    }
    return status;
}

#ifdef NF_ERROR_PAGE_URL
static void DisplayErrorPage(TBrowserCommand *in_cmd, TBrowserReply *in_reply)
{
    UBYTE     *error_page_url = NULL;
    slim_char *str_url        = NULL,
              *url            = slim_nil;
    ISO639    iso639_language = {NF_ERROR_PAGE_DEFAULT_LANGUAGE};
    slim_int  len             = 0,
              url_len         = 0;
    STATUS    status          = ERROR;
    slim_char *launch_url     = (slim_char *)NETFRONT_LAUNCHING_PATH;

    EBLPanel_getURL(NetfrontPanel_GetContentPanel(), slim_nil, &url_len);
    if(url_len > 0)
    {
        url = NetfrontMemory_Malloc(url_len + 1);
        if(url != NULL)
        {
            memset(url, 0, (url_len + 1));
            EBLPanel_getURL(NetfrontPanel_GetContentPanel(), url, &url_len);
            if (strstr((const char *)url, (const char *)launch_url) != NULL)
            {
                SetLaunchUrlFlag(TRUE);
            }
            else
            {
                SetLaunchUrlFlag(FALSE);
                NF_DBG(("DisplayErrorPage:NETFRONT_LAUNCHING_PATH is not present in current URL"));
            }
            NetfrontMemory_Free(url);
            url = NULL;
        }
    }

    if (in_cmd->u.ContentError.fURL != NULL)
    {
        str_url = TURLString_Lock(in_cmd->u.ContentError.fURL);
        if (str_url != NULL)
        {
            len = slim_strlen(str_url);
        }
        else
        {
            NF_DBG(("DisplayErrorPage: str_url is NULL"));
        }
    }
    else
    {
        NF_DBG(("DisplayErrorPage: in_cmd->u.ContentError.fURL is NULL"));
    }

    error_page_url = NetfrontMemory_Malloc(ERROR_PAGE_URL_MAX_LENGTH + len);
    if (error_page_url != NULL)
    {
        status =  APPMGRGetISO639Language(&iso639_language);
        if (status != OK)
        {
            NF_DBG(("DisplayErrorPage: APPMGRGetISO639Language failed"));
        }

        sprintf((char *)error_page_url, "%s?errorCode=%d&lang=%c%c%c&errorURL=%s", NF_ERROR_PAGE_URL,
            in_cmd->u.ContentError.fErrorCode, iso639_language.lang[0],
            iso639_language.lang[1], iso639_language.lang[2], str_url);

        NF_DBG(("DisplayErrorPage: Launching Error page - URL [%s] ", error_page_url));

        NF_ENGINE_API_Panel_setLocation(NetfrontPanel_GetContentPanel(), error_page_url);
        NetfrontMemory_Free(error_page_url);
    }
    else
    {
        NF_DBG(("DisplayErrorPage: NetfrontMemory_Malloc failed"));
    }

    if (in_cmd->u.ContentError.fURL != NULL)
    {
        TURLString_Unlock(in_cmd->u.ContentError.fURL);
    }
}
#endif /* NF_ERROR_PAGE_URL */


void EBLPorting_initialize(void* pd)
{

}
void EBLPorting_finalize(void* pd)
{


}

BOOLEAN NETFRONTEZBCALLBACK_GetLaunchUrlFlag(void)
{
    return(f_is_launch_url);
}

static void SetLaunchUrlFlag(BOOLEAN flag)
{
    f_is_launch_url = flag;
}

#ifdef MEMORY_TEST
static void LogMemoryStatus(LONG percentage)
{
    if(percentage == 100)
    {
        NetfrontMemory_Stats(TRUE);
    }
}
#endif /* MEMORY_TEST */


#ifdef PERFORMANCE_TEST
static void LogPerformanceStatus(LONG percentage)
{
    if(percentage == 0)
    {
        if(start == 0)
        {
            APIGetOSTime(&start);
            NF_PRF_DBG(("Start Time is %ld \n", start));
        }
    }

    if(percentage == 100)
    {
        APIGetOSTime(&end);
        NF_PRF_DBG(("End Time is %ld. Time taken = %d ticks\n", end, (end-start)));
        PrintfPerformanceStats();
        start = 0;
        end = 0;

    }
}

static void PrintfPerformanceStats(void)
{
    if(start > 0)
    {
        NF_PRF_DBG(("\n ======= STATISTICS =============== "));
        printNetTotal();
        printWaveTotal();
        NF_PRF_DBG(("======= END =============== \n"));
    }
}

#endif

#ifdef WIN32
static void PrintAlert(const char* in_msg)
{
	char* print_msg = NULL;
	/* Total length = Header Length + Alert msg + '\0' */
	print_msg = (char*)NetfrontMemory_Malloc(strlen(NF_JS_ALERT_HDR) + strlen(in_msg) + 1);
	if(print_msg != NULL)
	{
		strcpy(print_msg, NF_JS_ALERT_HDR);
		strcat(print_msg, in_msg);
		PrintErrorLine(print_msg);
		NetfrontMemory_Free(print_msg);
	}
	else
	{
		PrintErrorLine("NetfrontMemory_Malloc returned NULL");
	}
}
#endif
