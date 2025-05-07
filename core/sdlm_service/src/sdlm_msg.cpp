#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <syslog.h>
#include <unistd.h>
#include <time.h>
#include "json.h"
#include "sdlm.h"
#include "sdlm_msg.h"

#ifdef IB_TWO_WAY_DOWNLOAD
#include <libxmmcmsg/xmmc_messaging.h>
#include "tinyxml.h"
#endif /* IB_TWO_WAY_DOWNLOAD */

#define safe_strncpy(dest, src, sz) \
	do{ *dest = '\0'; strncat (dest, src, sz-1); } while(0)

// Names spaces for received event
#define NSEVENT  "http://jabber.org/protocol/pubsub#event"
#define NSPUBLISHER  "http://www.cisco.com/publisher"
#define NSVSCVT  "http://protocols.cisco.com/spvtg/conductor/endpoint#imagemanifest"

//_____________________________________________________________________________________________________________ Private globals and defines
#define ENVIRONMENT "Linux"

//_____________________________________________________________________________________________________________ Private prototypes
static sdlm_stat_t _sdlm_msg_parse_cvt (const char *json_buf, const char* xml_buf, vscvt_t *vscvt);
static sdlm_stat_t _get_pkgId_pkgVer(char *, vscvt_t *vscvt);
static time_t _parseXmlTime (const char *t);
#ifdef IB_TWO_WAY_DOWNLOAD
bool _add_chld_text_node (TiXmlElement *parent, const char *ename, const char *txt);
bool _add_chld_text_node_if_condition(TiXmlElement *parent, const char *ename, const char *txt, bool condition);
#endif /* IB_TWO_WAY_DOWNLOAD */

//_____________________________________________________________________________________________________________________ Init/Term
sdlm_stat_t sdlm_msg_init (void)
{
    return SDLM_OK;
}


sdlm_stat_t sdlm_msg_term ()
{
    return SDLM_OK;
}

//_____________________________________________________________________________________________________________________ process msg
// should get something like this {
//      "ObjectContent": "Package info",
//      "Version": "<Versoin of package>",
//      "Identifier":   "<Id of package>",
//      "FileURI": "<Path of package where to download>..."
//      "PlatformVersion": "<Version of the platform>..."
//      "PackageAction": "<Package to be installed or uninstalled>"
//      "DownloadAction":"<package is critical or non critical>"
//  }
sdlm_stat_t sdlm_msg_parse_json_msg (const char *json_buf, vscvt_t *vscvt)
{
    sdlm_stat_t ret = SDLM_FAIL;

#ifdef IN_TWO_WAY_DOWNLOAD
    //Move until get object type	FILE *f;
    json_object *type, *evt, *parms, *data, *recv_from, *sent_to;

    evt = json_tokener_parse ((const char*) json_buf);
    if (is_error(evt)
        || is_error ((type  = json_object_object_get (evt, "type")))
        || is_error ((recv_from  = json_object_object_get (evt, "from")))
        || is_error ((sent_to  = json_object_object_get (evt, "to")))
        || is_error ((data = json_object_object_get (evt, "data")))
        || json_object_get_type (data) != json_type_string)
    {
        SDLM_ERROR ("Error parsing SDLM json event: %s", json_buf);
    }
    else
    {
        const char *xml = json_object_get_string (data);
        SDLM_DEBUG("Parsed json event.  Got Xml: %s", xml);

        const char *recv_src_str = json_object_get_string (recv_from);
        const char *recv_dst_str = json_object_get_string (sent_to);
        ret = sdlm_msg_parse_xmpp_msg (json_buf, xml, vscvt, recv_src_str, recv_dst_str);
    }
#endif

    json_object *img_type, *evt, *pkg_ver, *pkg_id, *url, *pkgAction, *platformVersion,*pkgDownload;
    json_object *sourceType, *pkgName;

    evt = json_tokener_parse ((const char*) json_buf);
    if ( is_error(evt)
            || is_error ((sourceType  = json_object_object_get (evt, "Source")))
            || is_error ((img_type  = json_object_object_get (evt, "ObjectContent")))
            || is_error ((pkgName  = json_object_object_get (evt, "Name")))
            || is_error ((pkg_ver  = json_object_object_get (evt, "Version")))
            || is_error ((pkg_id  = json_object_object_get (evt, "Identifier")))
            || is_error ((url = json_object_object_get (evt, "FileURI")))
            || is_error ((platformVersion = json_object_object_get (evt, "PlatformVersion")))
            || is_error ((pkgAction = json_object_object_get (evt, "PackageAction")))
            || is_error ((pkgDownload = json_object_object_get (evt, "DownloadAction")))
            || json_object_get_type (url) != json_type_string )
    {
        SDLM_ERROR ("Error parsing SDLM json event: %s", json_buf);
    }
    else
    {
        const char *url_str = json_object_get_string (url);
        SDLM_DEBUG("Parsed json event.  Got Xml: %s", url_str);

        const char *img_type_str = json_object_get_string (img_type);
        const char *source_type_str = json_object_get_string (sourceType);
        const char *pkg_name = json_object_get_string (pkgName);
        const char *pkg_ver_str = json_object_get_string (pkg_ver);
        const char *pkg_id_str = json_object_get_string (pkg_id);
        const char *platform_ver = json_object_get_string (platformVersion);
        const char *pkg_action_str = json_object_get_string (pkgAction);
        const char *pkg_download_str = json_object_get_string (pkgDownload);
        memset( vscvt,0,sizeof( vscvt_t ) );
        vscvt->isPkgUpgrade = false; /* By Default, upgrade is false */

        safe_strncpy ( vscvt->imgType, img_type_str, PAIT_IMG_TYPE_BUFFER-1 );
        safe_strncpy ( vscvt->sourceType, source_type_str, PAIT_SOURCE_TYPE_BUFFER-1 );
        safe_strncpy ( vscvt->pkgName, pkg_name, PAIT_PKG_NAME_BUFFER-1 );
        safe_strncpy ( vscvt->pkgVer, pkg_ver_str, PAIT_PKG_VER_BUFFER-1 );
        safe_strncpy ( vscvt->pkgId, pkg_id_str, PAIT_PKG_ID_BUFFER-1 );
        safe_strncpy ( vscvt->url, url_str, PAIT_URL_BUFFER-1 );
        safe_strncpy ( vscvt->platformVer, platform_ver, PAIT_PLATFORM_VERSION_BUFFER-1 );
        safe_strncpy ( vscvt->pkgAction, pkg_action_str, PAIT_PKG_ACTION_BUFFER-1 );
        safe_strncpy ( vscvt->downloadType, pkg_download_str, PAIT_DOWNLOAD_TYPE_BUFFER-1 );
        ret = SDLM_OK;
    }

    if (!is_error(evt))
        json_object_put (evt);  // Free up json

    return ret;
}


//_____________________________________________________________________________________________________________________ Parse cvt msg
sdlm_stat_t sdlm_msg_parse_xmpp_msg (const char *json_buf, const char* xml_buf, vscvt_t *vscvt, const char* recv_src, const char* recv_dst)
{
    sdlm_stat_t ret = SDLM_FAIL;
#ifdef IB_TWO_WAY_DOWNLOAD
    TiXmlDocument doc;

    memset (vscvt, 0, sizeof (vscvt_t));

    /* Temporary workaround to avoid crash
    char fmt[500];
    sprintf (fmt, "null-terminated: %%d, Read %%d bytes: %%.%ds", (int) 2011);
    SDLM_DEBUG2(fmt, (xml_buf[2011 -1] == '\0'), 2011, xml_buf);
    */

    do
    {
        const TiXmlElement *rootElement = NULL;
        const TiXmlElement *n_evt = NULL;
        const TiXmlElement *n_itms = NULL;
        const TiXmlElement *n_itm = NULL;
        const TiXmlElement *n_ent = NULL;
        const TiXmlNode *cvtNode = NULL;
        const TiXmlText *cvtText = NULL;

        const char *cvt = NULL, *stb_jid, *svr_jid;
        const char *eventNS = NULL;
        const char *entryNS = NULL;

        char * check;

        if (NULL == recv_src)
        {
            SDLM_DEBUG ("Error getting return JID from msg: %s", xml_buf);
            break;
        }
        safe_strncpy (vscvt->stb_jid, recv_dst, strlen(recv_dst)+1);
        safe_strncpy (vscvt->svr_jid, recv_src, strlen(recv_src)+1);

        if (doc.Parse(xml_buf) || !(rootElement = doc.RootElement()))
        {
            SDLM_ERROR ("Error parsing XML string %s.", xml_buf);
            break;
        }

        // Now validate commands
        if (0 != strcmp(rootElement->Value(), "event"))
        {
            SDLM_ERROR ("Unknown command: %s", rootElement->Value());
            break;
        }

        if ((NULL == (eventNS = rootElement->Attribute("xmlns"))) ||
            (0 != strcmp(eventNS, NSEVENT)))
        {
            SDLM_ERROR ("Incorrect name space for event: %s", xml_buf);
            break;
        }

        // Process event
        if ((NULL == (n_itms = rootElement->FirstChildElement("items"))) ||
            (NULL == (n_itm = n_itms->FirstChildElement("item"))) ||
            (NULL == (n_ent = n_itm->FirstChildElement("entry"))) ||
            (NULL == (entryNS = n_ent->Attribute("xmlns"))) ||
            (0 != strcmp(entryNS, NSPUBLISHER)))
        {
            SDLM_ERROR ("Not a valid vscvt: %s", xml_buf);
            break;
        }

        if ((NULL == (cvtNode = n_ent->FirstChild())) ||
            (NULL == (cvtText = cvtNode->ToText())) ||
            (NULL == (cvt = cvtText->Value())))
        {
            SDLM_ERROR ("Error getting inner XML text: %s", xml_buf);
            break;
        }

        SDLM_DEBUG ("Got inner cvt: %s", cvt);
        ret = _sdlm_msg_parse_cvt (json_buf, cvt, vscvt);

    } while (0);
#endif /* IB_TWO_WAY_DOWNLOAD */
    return ret;
}

static sdlm_stat_t _get_pkgId_pkgVer(char * sw_ver, vscvt_t *vscvt)
{
    char *strtoken;

    char *op_str = strdup(sw_ver);

    strtoken = strtok(op_str,",");
    sscanf(strtoken, "pkgId=%s", vscvt->pkgId);

    strtoken = strtok(NULL,",");
    sscanf(strtoken, "pkgVersion=%s", vscvt->pkgVer);


    SDLM_DEBUG ("pkgId: %s pkgVer: %s", vscvt->pkgId, vscvt->pkgVer);

    free(op_str);

    return SDLM_OK;	
}

//_____________________________________________________________________________________________________________________ Parse cvt xml
sdlm_stat_t _sdlm_msg_parse_cvt (const char *json_buf, const char* xml_buf, vscvt_t *vscvt)
{
    sdlm_stat_t ret = SDLM_FAIL;
#ifdef IB_TWO_WAY_DOWNLOAD
    FILE *f;
    TiXmlDocument doc;

    /*
     * Expected XML document:
     *  <?xml version="1.0" encoding="utf-8" ?>
     *  <vsCVT xmlns="http://protocols.cisco.com/spvtg/conductor/endpoint#imagemanifest" ID="98dd0b08-36b3-4078-8023-eb36715e9b65-BBBB2_1448369248033">
     *      <Sets(deviceType="notUsed")>
     *          <Packages(CreationDate="notUsed")>
     *               <Component ImageType="rdkImage" SoftwareVersion="987654321abcdef">
     *                   <Location>http://localhost:48119/images_server/images/00002.orimg</Location>
     *               </Component>
     *          </Packages>
     *      </Sets>
     *      <BankerTarget>"MAIN"</BankerTarget>
     *      <RebootNeeded>"true"</RebootNeeded>
     *  </vsCVT>
     */

    do
    {
        const TiXmlElement *n_sets = NULL;
        const TiXmlElement *n_pkgs = NULL;
        const TiXmlElement *rootElement = NULL;
        const TiXmlElement *n_comp = NULL;

        const TiXmlElement *n_loc = NULL;
        const TiXmlNode *locNode = NULL;
        const TiXmlText *locText = NULL;

        const TiXmlElement *n_banker = NULL;
        const TiXmlNode *bankerNode = NULL;
        const TiXmlText *bankerText = NULL;

        const TiXmlElement *n_reboot = NULL;
        const TiXmlNode *rebootNode = NULL;
        const TiXmlText *rebootText = NULL;

        const char *fcid;
        const char *imgtype, *url;
        const char *ver;
        const char *bankerTarget;
        const char *strRebootNeeded;
        bool rebootNeeded;
        const char *vscvtNS = NULL;

        if (doc.Parse(xml_buf) ||
            !(rootElement = doc.RootElement()) ||
            (0 != strcmp(rootElement->Value(), "vsCVT")))
        {
            SDLM_ERROR("vscvt not found: %s", xml_buf);
            break;
        }

        if ((NULL == (vscvtNS = rootElement->Attribute("xmlns"))) ||
            (0 != strcmp(vscvtNS, NSVSCVT)))
        {
            SDLM_ERROR("Incorrect name space for vsCVT (expected %s, received %s): %s", NSVSCVT, vscvtNS, xml_buf);
            break;
        }

        if (NULL == (fcid = rootElement->Attribute("ID")))
        {
            SDLM_ERROR("Error getting fcid: %s", xml_buf);
            break;
        }
        safe_strncpy(vscvt->fcid, fcid, sizeof(vscvt->fcid));

        n_sets = rootElement->FirstChildElement("Sets");

        if (NULL == n_sets)
        {
            SDLM_NOTICE("No Sets tag in vsCVT: %s", xml_buf);
            break;
        }

        //Only support one package section for now
        if ((NULL == (n_pkgs = n_sets->FirstChildElement("Packages"))) || (NULL == (n_comp = n_pkgs->FirstChildElement("Component"))) || (NULL == (n_loc = n_comp->FirstChildElement("Location"))))
        {
            SDLM_ERROR("Error parsing down nodes. pkgs: %p, com: %p, loc: %p, xml: %s", n_pkgs, n_comp, n_loc, xml_buf);
            break;
        }


        if ((NULL == (imgtype = n_comp->Attribute("ObjectContent"))) ||  // check ImageType == "bin"
                (NULL == (ver = n_comp->Attribute("SoftwareVersion"))))  // Get software version (AKA image hash)
        {
            SDLM_ERROR("Error getting imgtype or version. imgtype: %p, ver: %p",
                    imgtype, ver);
            break;
        }

        if ((NULL == (locNode = n_loc->FirstChild())) ||
                (NULL == (locText = locNode->ToText())) ||
                (NULL == (url = locText->Value())))  // Get url text string
        {
            SDLM_ERROR("Error getting url. url: %p, buff: %s",
                    url, xml_buf);
            break;
        }

        safe_strncpy(vscvt->url, url, sizeof(vscvt->url));

        // The BankerTarget element tells us which banker to commit to
        n_banker = rootElement->FirstChildElement("BankerTarget");
        bankerTarget = "MAIN";

        if (NULL == n_banker)
        {
            SDLM_NOTICE("No BankerTarget tag in vsCVT: %s", xml_buf);
        }
        else if ((NULL == (bankerNode = n_banker->FirstChild())) ||
                (NULL == (bankerText = bankerNode->ToText())) ||
                (NULL == (bankerTarget = bankerText->Value())))
        {
            bankerTarget = "MAIN";
            SDLM_WARN("Error getting banker target. default banker target: %p, buff: %s",
                    bankerTarget, xml_buf);
        }

        // The RebootNeeded element tells us if we need a reboot (this generally depends on the banker target)
        n_reboot = rootElement->FirstChildElement("RebootNeeded");
        strRebootNeeded = "true";

        if (NULL == n_reboot)
        {
            SDLM_NOTICE("No RebootNeeded tag in vsCVT: %s", xml_buf);
        }
        else if ((NULL == (rebootNode = n_reboot->FirstChild())) ||
                (NULL == (rebootText = rebootNode->ToText())) ||
                (NULL == (strRebootNeeded = rebootText->Value())))
        {
            strRebootNeeded = "true";
            SDLM_WARN("Error getting reboot needed. default reboot needed: %p, buff: %s",
                    strRebootNeeded, xml_buf);
        }

        safe_strncpy(vscvt->imgtype, imgtype, sizeof(vscvt->imgtype));
        safe_strncpy(vscvt->ver, ver, sizeof(vscvt->ver));
        safe_strncpy(vscvt->bankerTarget, bankerTarget, sizeof(vscvt->bankerTarget));
        vscvt->rebootNeeded = true;
        if (!strcasecmp(strRebootNeeded, "false")) {
            vscvt->rebootNeeded = false;
        }

        if (0 == strcmp(imgtype, SDLM_FIRMWARE_DOWNLOAD))
        {
            // write to file only if we need to reboot
            if (vscvt->rebootNeeded) {
                int sz = strlen(json_buf);
                if ((NULL == (f = fopen(VSCVT_SAVE_PATH, "w"))) || (1 != fwrite(json_buf, sz, 1, f)))
                {
                    SDLM_ERROR("Error writing vsvct to %s. sz: %d", VSCVT_SAVE_PATH, sz);
                }
                if (f) fclose(f);
            }
        }
        else if (0 == strcmp(imgtype, SDLM_APP_DOWNLOAD))
        {
            _get_pkgId_pkgVer(vscvt->ver, vscvt);
        }
        else
        {
            SDLM_ERROR("Error: expected %s or %s image type.  Got: %s", SDLM_FIRMWARE_DOWNLOAD, SDLM_APP_DOWNLOAD, imgtype);
            break;
        }


        SDLM_DEBUG("Got ID: %s, url: %s\n, ver: %s",
            vscvt->fcid, vscvt->url, vscvt->ver);
        ret = SDLM_OK;

    } while (0);
#endif /* IB_TWO_WAY_DOWNLOAD */
    return ret;
}

//_____________________________________________________________________________________________________________________ Helpers
time_t _parseXmlTime (const char *t)
{
    const char *p = NULL;
    struct tm s = {0};
    if ((NULL == t) || (NULL == (p = strptime (t, "%Y-%m-%dT%H:%M:%S", &s))) || (p - t != 19))
    {
        SDLM_ERROR ("Error parsing time string: %s", t);
        return 0;
    }
    return timegm (&s);
}
#ifdef IB_TWO_WAY_DOWNLOAD
bool _add_chld_node (TiXmlElement *parent, TiXmlElement **child, const char *ename)
{
    return ((*child = new TiXmlElement(ename)) && parent->LinkEndChild(*child));
}

bool _add_chld_text_node_if_condition(TiXmlElement *parent, const char *ename, const char *txt, bool condition)
{
    if (condition) {
        return _add_chld_text_node(parent, ename, txt);
    }
    else {
        return true;
    }
}

bool _add_chld_text_node (TiXmlElement *parent, const char *ename, const char *txt)
{

    TiXmlElement *childElement = NULL;
    TiXmlText *textElement = NULL;
    return ((childElement = new TiXmlElement(ename)) &&
            (parent->LinkEndChild(childElement)) &&
            (textElement = new TiXmlText(txt)) &&
            (childElement->LinkEndChild(textElement)));
}
#endif /* IB_TWO_WAY_DOWNLOAD */

//_____________________________________________________________________________________________________________________ Update DMM
sdlm_stat_t sdlm_msg_snd_dl_stat (vscvt_t *vscvt, bool begin, int sdlmStatus, char* errorText, msg_callbacks_t *notifyMsg_cb)
{
    sdlm_stat_t ret = SDLM_FAIL;
#ifdef IB_TWO_WAY_DOWNLOAD
    TiXmlDocument doc;

    char           nows[80];
    time_t         nowt;
    struct tm      nowtm;
    const char     *xml  = NULL;
    const char     *json = NULL;
    size_t         xml_sz;
    static time_t  id_no = time (NULL);
    char           id[40];
    bool           cond = errorText ? true : false;
    char           strStatus[32];
    json_object *jobj = NULL, *jpar;

    if(!vscvt) {
        vscvt = get_newcvt_store_ptr();
    }

    bool           jidExist = vscvt->stb_jid ? true : false;
    bool           fcidExist = vscvt->fcid ? true : false;
    bool           verExist = vscvt->ver ? true : false;

    do
    {
        nowt = time (NULL);
        gmtime_r (&nowt, &nowtm);
        strftime (nows, sizeof (nows), "%Y-%m-%dT%H:%M:%S.000Z", &nowtm);
        snprintf (id, sizeof(id), "sdlm.%010d", (int) id_no++);
        snprintf(strStatus, sizeof(strStatus), "%d", sdlmStatus);

#define NSP          "http://jabber.org/protocol/pubsub"
#define NSE          "http://protocols.cisco.com/spvtg/conductor/endpointManager"
#define START_CMD    "EndpointAppDownloadStartNotification"
#define STOP_CMD     "EndpointAppDownloadStopNotification"
#define START_NODE   "DownloadApplicationStart"
#define STOP_NODE    "DownloadApplicationFinish"

        SDLM_INFO("debug Generating xml for DMM, status: %s, errorText: %s, cond: %d", strStatus, errorText, cond);
         // xmpp header ends after (!jw_dom_set_attribute (item, "{}id", id, NULL)) ||
        TiXmlElement * rootElement = NULL;
        TiXmlElement * publishElement = NULL;
        TiXmlElement * itemElement = NULL;
        TiXmlElement * dmmAppDLElement = NULL;
        TiXmlElement * itemDownloadedElement = NULL;
        if (!(rootElement = new TiXmlElement("pubsub")) ||
            !doc.LinkEndChild(rootElement) ||
            !_add_chld_node (rootElement, &publishElement, "publish") ||
            !_add_chld_node (publishElement, &itemElement, "item") ||
            !_add_chld_node (itemElement, &dmmAppDLElement, (begin ? START_CMD : STOP_CMD )) ||
            !_add_chld_text_node (dmmAppDLElement, "Status", strStatus) ||
            !_add_chld_text_node_if_condition (dmmAppDLElement, "SdlmErrorText", errorText, cond) ||
            !_add_chld_text_node (dmmAppDLElement, "Cmd", (begin ? START_CMD : STOP_CMD)) ||
            !_add_chld_text_node (dmmAppDLElement, "VersionID", "1") ||
            !_add_chld_text_node_if_condition(dmmAppDLElement, "JID", vscvt->stb_jid, jidExist) ||
            !_add_chld_text_node (dmmAppDLElement, (begin ? "AppStartUTC" : "AppStopUTC"), nows) ||
            !_add_chld_text_node_if_condition(dmmAppDLElement, "fcid", vscvt->fcid, fcidExist) ||
            !_add_chld_node (dmmAppDLElement, &itemDownloadedElement, "ItemDownloaded") ||
            !_add_chld_text_node (itemDownloadedElement, "ID", "1") ||  // todo awaiting clarification from Richard
            !_add_chld_text_node_if_condition(itemDownloadedElement, "InstalledItemCurrentVersion", vscvt->ver, verExist))
         {
             SDLM_ERROR("Error creating dl xml");
             break;
         }

         // Set Attributes and name spaces
         rootElement->SetAttribute("xmlns", NSP);
         publishElement->SetAttribute("node", (begin ? START_NODE : STOP_NODE));
         itemElement->SetAttribute("id", id);
         dmmAppDLElement->SetAttribute("xmlns", NSE);

         TiXmlPrinter printer;
         doc.Accept( &printer );
         xml = printer.CStr();
         xml_sz = printer.Size();

         SDLM_DEBUG ("Generated start %d bytes app dl msg: %s", (int) xml_sz, xml);

         // make json like this {
         //     "type": "Send",
         //     "to": "JID of entity to sent to"
         //     "send_certified" true/false
         //      "exchange_type" : <"get" | "set" | "result" | "error" >
         //     "data": "XML string"
         // }
         char *p_json_bytes = NULL;

         xmmc_dbus_messaging_send(&p_json_bytes, vscvt->svr_jid, true, "set", xml);

         int json_sz = strlen (p_json_bytes) +1;

         SDLM_DEBUG ("Generated start %d bytes of json: %s", json_sz, json);

         if (p_json_bytes)
         {
             (*(notifyMsg_cb->txMsg_cb))(p_json_bytes, json_sz, notifyMsg_cb->pTxMsgData);
             free(p_json_bytes);
         }
         ret = SDLM_OK;
    } while (0);

    if (jobj) json_object_put (jobj);
#endif /* IB_TWO_WAY_DOWNLOAD */
    return ret;
}



//________________________________________________________________________________________________________ Notify EPG about reboot
sdlm_stat_t sdlm_msg_snd_rbt_notf (msg_callbacks_t *notifyMsg_cb)
{
    sdlm_stat_t ret = SDLM_FAIL;
    json_object *jobj = NULL, *jpar = NULL;

    do
    {
        // make json like this {
        //		"function": "sendEvent",
        //		"parameters": {
        //			"code": "SOFTWARE_UPGRADE_COMPLETED",
        //			"contentType":  "application/json",
        //			"detail": {}
        //			}
        //		}
        //	}
        jobj = json_object_new_object();
        json_object_object_add (jobj, "function", json_object_new_string("sendEvent"));
        json_object_object_add (jobj, "parameters", (jpar = json_object_new_object()));
        json_object_object_add (jpar, "code", json_object_new_string("SOFTWARE_UPGRADE_COMPLETED"));
        json_object_object_add (jpar, "contentType", json_object_new_string("application/json"));
        json_object_object_add (jpar, "detail", json_object_new_object());
        const char *json = json_object_to_json_string (jobj);
        int json_sz = strlen (json) +1;

        SDLM_DEBUG ("Generated start %d bytes of json: %s", json_sz, json);

        char *p_json_bytes = strdup (json);
        if (p_json_bytes)
        {
            (*(notifyMsg_cb->txMsg_cb))(p_json_bytes, json_sz, notifyMsg_cb->pTxMsgData);
            free(p_json_bytes);
        }

    } while (0);

    if (jobj) json_object_put (jobj);

    return ret;
}


//_________________________________________________________________________________Notify SDLM_Service of general internal event
sdlm_stat_t sdlm_msg_snd_internal_event_notf(msg_callbacks_t *notifyMsg_cb, const char *event_type)
{
    sdlm_stat_t ret = SDLM_FAIL;

    json_object *jobj = NULL, *jpar = NULL;

    do
    {
        // make json like this {
        //		"function": "internalEvent",
        //		"parameters": {
        //			"event": "CPE_UNABLE_TO_DOWNLOAD_FILE_EVENT",   (<--- for example)
        //			"contentType":  "application/json",
        //			}
        //	}
        jobj = json_object_new_object();
        json_object_object_add (jobj, FUNCTION, json_object_new_string(FUNCTION_TYPE_INTERNAL_EVENT));
        json_object_object_add (jobj, PARAMETERS, (jpar = json_object_new_object()));
        json_object_object_add (jpar, EVENT, json_object_new_string(event_type));
        json_object_object_add (jpar, "contentType", json_object_new_string("application/json"));

        const char *json = json_object_to_json_string (jobj);
        int json_sz = strlen (json) +1;

        SDLM_DEBUG ("Generated start %d bytes of json: %s", json_sz, json);

        char *p_json_bytes = strdup (json);
        if (p_json_bytes)
        {
            (*(notifyMsg_cb->rxIntMsg_cb))(p_json_bytes, json_sz, notifyMsg_cb->pRxMsgData);
            free(p_json_bytes);
        }

    } while (0);

    if (jobj) json_object_put (jobj);

    return ret;
}

sdlm_stat_t sdlm_msg_snd_internal_event_notf_with_value(msg_callbacks_t *notifyMsg_cb, const char *event_type, char * value)
{
    sdlm_stat_t ret = SDLM_FAIL;
    json_object *jobj = NULL, *jpar = NULL;

    do
    {
        // make json like this {
        //		"function": "internalEvent",
        //		"parameters": {
        //			"event": "CPE_DOWNLOAD_PERCENT",   (<--- for example)
        //			"value": "75",   (<--- for example)
        //			"contentType":  "application/json",
        //			}
        //	}
        jobj = json_object_new_object();
        if (NULL == jobj)
        {
            SDLM_DEBUG ("Error: Unable to create json object");
            break;
        }
        json_object_object_add (jobj, FUNCTION, json_object_new_string(FUNCTION_TYPE_INTERNAL_EVENT));
        json_object_object_add (jobj, PARAMETERS, (jpar = json_object_new_object()));
        json_object_object_add (jpar, EVENT, json_object_new_string(event_type));
        json_object_object_add (jpar, VALUE, json_object_new_string(value));
        json_object_object_add (jpar, "contentType", json_object_new_string("application/json"));

        const char *json = json_object_to_json_string (jobj);
        if (NULL == json)
        {
            SDLM_DEBUG ("Error: Unable to create json string");
            break;
        }
        int json_sz = strlen (json) +1;

        SDLM_DEBUG ("Generated start %d bytes of json: %s", json_sz, json);

        char *p_json_bytes = strdup (json);
        if (p_json_bytes)
        {
            (*(notifyMsg_cb->rxIntMsg_cb))(p_json_bytes, json_sz, notifyMsg_cb->pRxMsgData);
            free(p_json_bytes);
        }
    } while (0);

    if (jobj) json_object_put (jobj);

    return ret;
}
