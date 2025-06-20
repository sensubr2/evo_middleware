/*
 * =====================================================================================
 *
 *       Filename:  unit_test_stubs.c
 *
 *    Description:  Initialization of engine module for test
 *
 *        Version:  1.0
 *        Created:  08/07/2013 02:13:25 PM
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  YOUR NAME (),
 *   Organization:
 *
 * =====================================================================================
 */
#include <string.h>

 #include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"
#include "n3t309.h"


/* Middleware specific includes */
#include "apitype.h"
#include "apievent.h"
#include "apigui.h"
#include "apicagen.h"
#include "apiplay.h"
#include "apicaprv.h"
#include "apiinit.h"
#include "apirtc.h"
#include "apiscrmn.h"
#include "apisvm.h"
#include "apigfx.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apiofs.h"

#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "locator.h"

#include "appevent.h"

/* Client.c */
/* This configuration is required for executing Overlay NetFront Application test case in CI */
#define CLIENT_SD_DEFAULT_OVERLAY_PROPERTIES            {1234, 1465, FALSE, FALSE, {10, 10, 450, 600}}
#ifdef CLIENT_SUBTITLE_FONT
#undef CLIENT_SUBTITLE_FONT
#endif                          /*CLIENT_SUBTITLE_FONT */

#ifdef CLIENT_SUBTITLE_FONT_LIST
#undef CLIENT_SUBTITLE_FONT_LIST
#endif                          /*CLIENT_SUBTITLE_FONT_LIST */

/* appstate.c*/
const FAT filesys[] = {0};

/* cmc_util.c */
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_english   = SYSTEMLANG_TO_NUMBER('e', 'n', 'g');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_hebrew        = SYSTEMLANG_TO_NUMBER('h', 'e', 'b');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_korean        = SYSTEMLANG_TO_NUMBER('k', 'o', 'r');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_portuguese    = SYSTEMLANG_TO_NUMBER('p', 'o', 'r');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_russian       = SYSTEMLANG_TO_NUMBER('r', 'u', 's');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_spanish       = SYSTEMLANG_TO_NUMBER('s', 'p', 'a');
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_none          = SYSTEMLANG_NONE;
const SYSTEMLANG_ISO639 SYSTEMLANG_ISO639_any           = SYSTEMLANG_ANY;

CORE_FONT lte50543_corefont = {0};
CORE_FONT STARF24_corefont = {0};

static ULONG app_event = 0;
static void *app_payload = NULL;

/* appstate.c*/
STATUS APPMGR_SendCoreEventToApplication(_in_ ULONG event, _in_ void *payload)
{
        printf("\nCalling stub APPMGR_SendCoreEventToApplication\n");
        return OK;
}

USHORT CLIENT_GetDefaultVODAssetEncodingType(void)
{
    return 0;
}

STATUS APIStrLen(const UBYTE * string,USHORT *length)
{
    *length = strlen(string);
    return OK;
}

STATUS APISendSelfEvent (ULONG event, void *payload, int payload_length)
{
    STATUS status = ERROR;

    printf (" event [0x%X](AP_EV_XCONFLICT_MASK & event) [0x%X] AP_EV_XCONFLICT_NOTIFY[0x%X]\n",
        event, (AP_EV_XCONFLICT_MASK & event), AP_EV_XCONFLICT_NOTIFY);

    app_event = event;
    if (NULL != app_payload)
    {
        APIFree(app_payload);
    }

    app_payload = APIMalloc(payload_length);

    if (NULL != app_payload)
    {
        memcpy(app_payload, payload, payload_length);
    }

    if ((AP_EV_XCONFLICT_MASK & event) == AP_EV_XCONFLICT_NOTIFY)
    {
        printf ("APISendSelfEvent is done for AP_EV_XCONFLICT_NOTIFY\n");
        //APPRCM_EventHandler(event, payload);
        status = OK;
    }

    return OK;
}

STATUS TiggerSelfEvent(void)
{
    STATUS status = ERROR;

    if ((0 != app_event) && (NULL != app_payload))
    {
        if ((AP_EV_XCONFLICT_MASK & app_event) == AP_EV_XCONFLICT_NOTIFY)
        {
            printf ("TiggerSelfEvent [event %X]triggers\n", app_event);
            status = APPRCM_EventHandler(app_event, app_payload);
            APIFree(app_payload);
            app_payload = NULL;
            printf ("TiggerSelfEvent reurns with %d\n", status);
        }
    }

    return status;
}

STATUS LPS_API_UTIL_GetLocatorFromCU(UBYTE * content_identifier, LOCATOR * loc)
{
    return OK;
}

STATUS LPS_API_UTIL_GetContentIdentifierFromLocator(LOCATOR* loc, UBYTE* content_identifier)
{
return OK;
}

