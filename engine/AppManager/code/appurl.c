/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  iTV Application Manager
*  Task/Module Name    :  DVB URL handler
*  File Name           :  appurl.c
*  Author              :  Steve Taylor
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   amits  $$Date:   Jul 10 2007 20:52:54  $
*
******************************************************************************/

#include <string.h> /* for strcmp */
#include <ctype.h> /* for toupper */
#ifdef _DEBUG
#include <stdio.h> /* for sprintf */
#endif

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "device.h"
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "appmgr.h"
#include "api_cmm.h"
#include "applog.h"
#include "appmgr_mutex.h"

#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
#include <stdio.h>
#include "apievent.h"
#include "states.h"

/* Max length of the dvb service triplet eg: dvb://010.023.156.*/
#define DVB_URL_MAX_LENGTH (25)

extern BOOLEAN ENGAPIClientIsITVSameServiceTuningNeeded(void);

#endif
#if (defined _DEBUG  || defined WIN32)
    #define APPMGR_DBG(params)  APPMGR_URL_DBG(params)
#else
    #define APPMGR_DBG(params)
#endif

#define IS_HEX(c)   (isdigit(c) || ((tolower(c)>='a') && (tolower(c)<='f')))

#define HEX_TO_DEC(c)   (isdigit(c) ? (c-'0') : ((tolower(c)-'a')+10))

static USHORT ParseHex(UBYTE **ppURL);

/* dvb://network_id.[ts_id].service_id.component_tag1 */

#define MAX_TAGS 5 /* support maximum of 5 component tags */

#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
STATUS APPMGRHandleDVBURL(UBYTE *szURL, BOOLEAN track_last_tuned_service, MOUNT_CAROUSEL_TYPE mount_carousel_type)
{
    STATUS  returnStatus = APPMGR_ERROR_UNKNOWN;
    USHORT  network_id=0;
    USHORT  ts_id=0;
    USHORT  service_id=0;
    USHORT  component_tags[MAX_TAGS];
    int     num_tags=0; /* number of component tags seen */
    UBYTE   *pURL = szURL;
    TAG     tempConn;
    BOOLEAN isSameService = FALSE;

    int i;

    APPMGR_ENTRY_DBG(("APPMGRHandleDVBURL"));

    APPMGR_DBG(("APPMGRHandleDVBURL -> URL = 0x%x", szURL));

    pURL += 4; /* Should be pointing to // */
    if ((*pURL == '/') && (*(pURL+1) == '/'))
    {
        pURL += 2; /* Should be pointing to network_id */
        network_id = ParseHex(&pURL);

        if (*pURL == '.')
        {
            pURL++; /* Should be pointing to ts_id or . */
            ts_id = ParseHex(&pURL);

            if (*pURL == '.')
            {
                pURL++; /* Should be pointing to service_id */
                service_id = ParseHex(&pURL);

                if (*pURL == '.')
                {
                    pURL++; /* Should be pointing to component_tags[0] */

                    /* Check if this is really a component tag, not just a trailing full stop */
                    if (*pURL != '\0')
                    {
                        ++num_tags;

                        component_tags[0]=ParseHex(&pURL);
                        while(num_tags < MAX_TAGS && *pURL == '&' && *++pURL != '\0')
                        {
                            /* Should already be pointing to component_tags[next_tag] */
                            component_tags[num_tags++]=ParseHex(&pURL);
                        }
                        /* else if (*pURL == '.') */
                        /* ==> pointing to event constraint which isn't supported */
                    }
                }
            }
        }
    }

#ifdef _DEBUG
    {
        /* APPMGROutputDebug "helpfully" adds a trailing \n if I decide to
           omit it, so build up the string manually */
        static char debug[128+32*MAX_TAGS]; /* Plenty of margin for error in the magic numbers 128 and 32 */

        sprintf(debug,"APPMGRHandleDVBURL - n_id=0x%x, ts_id=0x%x, serv_id=0x%x",
                            network_id, ts_id, service_id);
        for(i=0;i<num_tags;++i){
            sprintf(debug+strlen(debug),", comp_id%d=0x%x",
                    i+1, /* print with 1-based numbering for backwards compatibility */
                    component_tags[i]);
        }

        APPMGR_DBG(("0x%x",debug));
    }
#endif

    /* TODO : for XTV(API4) this needs re-writing afor component selection after
       service selection is successful */
    APPMGR_DBG(("APPMGRHandleDVBURL -> Call APPMGRGetCurrentXConnection"));

    APPMGRGetCurrentXConnection (&tempConn);
    /* NB: Define a slightly non-standard case where n_id and s_id == 0 means "the current service" */

    if (((network_id!=0) && (service_id!=0))
        || num_tags!=0)
    {
        SERVICE_REF current_serv_ref;
        SERVICE_STATUS service_status;
        SERVICE_REF new_serv_ref;

        returnStatus = APPMGR_ERROR_NONE; /* We're interested in parsing, not the tune status so flag as successful */

        if (APPMGRServiceCurrentServiceStatus(&current_serv_ref, &service_status, tempConn)==OK)
        {
            APPMGR_DBG(("APPMGRHandleDVBURL -> APPMGRServiceCurrentServiceStatus OK"));

            if (ts_id==0)
            {
                /* ts_id is optional in the dvb: URL */
                ts_id = current_serv_ref.transport_stream_id;
            }
            if ((network_id==0) && (service_id==0))
            {
                /* 0..0 means current service (as defined by me, not DVB) */
                network_id = current_serv_ref.original_network_id;
                service_id = current_serv_ref.service_id;
            }

            isSameService = (network_id == current_serv_ref.original_network_id)
                && (ts_id == current_serv_ref.transport_stream_id)
                && (service_id == current_serv_ref.service_id);

            /* If the requested service is the current service and a component is required,
               then just change the component */
            if(isSameService && (num_tags != 0))
            {

                VIDEO_STOP_MODES mode;

                APPMGR_DBG(("APPMGRHandleDVBURL -> New service is same as the current service!!!"));

                /* For smoother component selection set freeze frame rather than black */
                APPMGRServiceGetCurrentFreezeFrameMode(&mode, tempConn);
                APPMGRServiceSetCurrentFreezeFrameMode(FZ_FRAME, tempConn);

                for(i=0;i<num_tags;++i){
#ifdef _DEBUG
                    STATUS  status;
                    status = APPMGRServiceSelectComponent(&current_serv_ref, (UBYTE)component_tags[i], tempConn); /* select the AV component */
                    APPMGR_DBG(("APPMGRHandleDVBURL -> APPMGRServiceSelectComponent(0x%x)=%d",component_tags[i], status));
#else
                    APPMGRServiceSelectComponent(&current_serv_ref, (UBYTE)component_tags[i], tempConn); /* select the AV component */
#endif
                }
                APPMGRServiceSetCurrentFreezeFrameMode(mode, tempConn);
            }
            else
            {
                new_serv_ref.original_network_id = network_id;
                new_serv_ref.transport_stream_id = ts_id;
                new_serv_ref.service_id = service_id;

                APPMGR_DBG(("APPMGRHandleDVBURL -> current_serv_ref = {0x%x, 0x%x, 0x%x}",
                    current_serv_ref.original_network_id, current_serv_ref.transport_stream_id, current_serv_ref.service_id));
                APPMGR_DBG(("APPMGRHandleDVBURL -> new_serv_ref = {0x%x, 0x%x, 0x%x}",
                    new_serv_ref.original_network_id, new_serv_ref.transport_stream_id, new_serv_ref.service_id));

                /* We now have a new service reference which may or may not be the same as the current one */
                /* (but reselecting it won't hurt and may reset the current non-standard video/audio components) */
                /* Also, we may have two new video/audio component selectors (or indeed data/teletext etc. - we don't know!) */

                APPMGR_DBG(("APPMGRHandleDVBURL -> Disable audio and video components"));
                if (num_tags!=0)
                {
 #ifndef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
                    APPMGRServiceEnableComponent(CT_VIDEO, FALSE, tempConn); /* disable video */
                    APPMGRServiceEnableComponent(CT_AUDIO, FALSE, tempConn); /* disable audio */
#endif /*FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION*/
                }

                APPMGR_DBG(("APPMGRHandleDVBURL -> Calling APPMGRServiceSelectService"));

                if (num_tags != 0)
                {
#if defined (FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION) && ! defined (WIN32)
                    	APPMGRServiceSelectService(&new_serv_ref, tempConn, track_last_tuned_service, FALSE);
#else
                	APPMGRServiceSelectService(&new_serv_ref, tempConn);
#endif
                }
                else
                {
#if defined (FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION) && ! defined (WIN32)
                    	APPMGRServiceSelectService(&new_serv_ref, tempConn, track_last_tuned_service, TRUE);
#else
			APPMGRServiceSelectService(&new_serv_ref, tempConn);
#endif
                }

                APPMGR_DBG(("APPMGRHandleDVBURL -> Calling APPMGRGetCurrentXConnection"));

                APPMGRGetCurrentXConnection(&tempConn);/*CQ# 284639*/

                for(i=0;i<num_tags;++i){
                    APPMGRServiceSelectComponent(&new_serv_ref, (UBYTE)component_tags[i], tempConn); /* select the AV component */
                    APPMGR_DBG(("APPMGRHandleDVBURL -> APPMGRServiceSelectComponent(0x%x)=%d",component_tags[i]));
                }

                APPMGR_DBG(("APPMGRHandleDVBURL -> Enable audio and video components"));

                if (num_tags!=0)
                {
#ifndef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
                    APPMGRServiceEnableComponent(CT_VIDEO, TRUE, tempConn); /* enable video */
                    APPMGRServiceEnableComponent(CT_AUDIO, TRUE, tempConn); /* enable audio */
#endif /*FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION*/
                }
				/* same service request without component tags is duplicate tuning */
                else if(isSameService)
                {
                    APPMGR_DBG(("APPMGRHandleDVBURL -> Duplicate tuning"));
                    returnStatus = APPMGR_STATUS_DUPLICATE_TUNING;
                }
            }
        }
        else
        {
            new_serv_ref.original_network_id = network_id;
            new_serv_ref.transport_stream_id = ts_id;
            new_serv_ref.service_id = service_id;

            APPMGR_DBG(("APPMGRHandleDVBURL - current_serv_ref = {0x%x, 0x%x, 0x%x}",
                current_serv_ref.original_network_id, current_serv_ref.transport_stream_id, current_serv_ref.service_id));
            APPMGR_DBG(("APPMGRHandleDVBURL - new_serv_ref = {0x%x, 0x%x, 0x%x}",
                new_serv_ref.original_network_id, new_serv_ref.transport_stream_id, new_serv_ref.service_id));

            /* We now have a new service reference which may or may not be the same as the current one */
            /* (but reselecting it won't hurt and may reset the current non-standard video/audio components) */
            /* Also, we may have two new video/audio component selectors (or indeed data/teletext etc. - we don't know!) */

            APPMGR_DBG(("APPMGRHandleDVBURL -> Disable audio and video components"));

            if (num_tags!=0)
            {
#ifndef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
                APPMGRServiceEnableComponent(CT_VIDEO, FALSE, tempConn); /* disable video */
                APPMGRServiceEnableComponent(CT_AUDIO, FALSE, tempConn); /* disable audio */
#endif /*FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION*/
            }

            APPMGR_DBG(("APPMGRHandleDVBURL -> Calling APPMGRServiceSelectService"));

            if (num_tags!=0)
            {
#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
               APPMGRServiceSelectService(&new_serv_ref, tempConn, track_last_tuned_service, FALSE);
#else
            	APPMGRServiceSelectService(&new_serv_ref, tempConn);
#endif

            }
            else
            {
#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
               APPMGRServiceSelectService(&new_serv_ref, tempConn, track_last_tuned_service, TRUE);
#else
		APPMGRServiceSelectService(&new_serv_ref, tempConn);	
#endif
            }

            APPMGR_DBG(("APPMGRHandleDVBURL -> Calling APPMGRGetCurrentXConnection"));

            APPMGRGetCurrentXConnection(&tempConn);/*CQ# 284639*/

            for(i=0;i<num_tags;++i){
                APPMGRServiceSelectComponent(&new_serv_ref, (UBYTE)component_tags[i], tempConn); /* select the AV component */
                APPMGR_DBG(("APPMGRHandleDVBURL -> APPMGRServiceSelectComponent(0x%x)=%d",component_tags[i]));
            }

            APPMGR_DBG(("APPMGRHandleDVBURL -> Enable audio and video components"));

            if (num_tags!=0)
            {
 #ifndef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
                APPMGRServiceEnableComponent(CT_VIDEO, TRUE, tempConn); /* enable video */
                APPMGRServiceEnableComponent(CT_AUDIO, TRUE, tempConn); /* enable audio */
#endif /*FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION*/
            }
        }
    }

    if (mount_carousel_type != MOUNT_CAROUSEL_TYPE_NONE)
    {
        APPMGRMountDataCarousel(component_tags, num_tags, mount_carousel_type);
    }
    
    APPMGR_EXIT_DBG(("APPMGRHandleDVBURL"));

    return (returnStatus);
}

#elif DIRECTV

STATUS APPMGRHandleDVBURL(UBYTE *szURL)
{
    /* Not supported for DirecTV, but used by com/nds/core/ServiceSelection
       in vmengine.  So, for now, just return an error. */
    return APPMGR_ERROR_UNKNOWN;
}

static UBYTE *readitem(const UBYTE **src, UBYTE **dest, UBYTE end)
{
    /* read next item from *src, placing in *dest and returning pointer to
       start of destination string.  *dest is assumed to point to a large-
       enough buffer to hold the parameter.  This will never need to be
       longer than the source string -- but note that if the end of src is
       reached, a \0 will be added to dest, yet src won't be advanced over
       it.  So if this happens more than once, dest may need to be bigger.

       Any "%xx" escapes encountered are expanded, and any '+' is converted
       to ' '.  (See RFC2396 for further details.)  If the '%' is followed by
       something other than 2 hex digits, it'll be treated as a literal '%'
       character (more properly written as "%25").

       *src and *dest get advanced accordingly; stop scanning at end of
       string, or at the given end marker character (which *src is advanced
       over before returning).
     */
    UBYTE *const ret = *dest;

    APPMGR_ENTRY_DBG(("readitem"));

    for(;;)
    {
        if(!**src)
        {                       /* nothing left in src string */
            break;
        }
        else if(**src == end)
        {                       /* end marker */
            ++*src;
            break;
        }
        else if(**src == '%' && IS_HEX((*src)[1]) && IS_HEX((*src)[2]))
        {                       /* %xx */
            *(*dest)++ = HEX_TO_DEC((*src)[1]) * 16 + HEX_TO_DEC((*src)[2]);
            *src += 3;
        }
        else if(**src == '+')
        {                       /* convert '+' to ' ' */
            *(*dest)++ = ' ';
            ++*src;
        }
        else
        {                       /* other */
            *(*dest)++ = *(*src)++;
        }
    }
    *(*dest)++ = '\0';          /* NULL-terminate the dest string */

    APPMGR_EXIT_DBG(("readitem"));

    return ret;
}

STATUS APPMGRHandleEIDURL(const UBYTE *szURL)
{
    /*

       Need to handle the following (defined in document "dtvmdb23"):

       eid:apg/ao?o=object_id                                      advertisement object
       eid:apg/cso?a=index1                                        category system search
       eid:apg/cso?a=index1&b=index2
       eid:apg/cso?a=index1&b=index2&c=index3
       eid:apg/cso?a=index1&b=index2&c=index3&d=index4
       eid:apg/co?o=object_id                                      channel object
       eid:apg/ho?o=object_id                                      http object
       eid:apg/nso?a=number&b=index&c=data                         name system search
       eid:apg/po?o=object_id                                      program object
       eid:apg/po?o=object_id&a=time&b=chan1&c=chan2&d=chan3&...
       eid:apg/webtv                                               webtv
       eid:mhp/ait?i=ait_id                                        application information table
       eid:mhp/ait?i=ait_id&c=presentation_control
       eid:mhp/ait?i=ait_id&c=presentation_control&u=url
       eid:mhp/app?i=app_id&u=url                                  application
       eid:mhp/app?i=app_id&u=url&v=version

       Correct behaviour is to ignore extra unrecognised parameters; and to treat
       unknown types as inaccessible.

       I'm assuming the parameters are allowed in any order, rather than just in
       order they're documented.

       As all recognised parameters have a single-letter name, parsing them into
       a char*[26] should be sufficient.  Unfortunately, the passed URL mustn't
       be altered in-place, so it needs to be copied.

       Note that some parameters are defined to require a numeric value.  This
       code doesn't check that.  Once we do something more than just printing
       debug output, it may be necessary to add such restrictions.

     */

#ifdef _DEBUG        /*no real handler yet, so just print */
    static char debug[512];
#endif

    STATUS ret = APPMGR_ERROR_UNKNOWN;
    int i;
    UBYTE *form = NULL;         /* "apg" or "mhp" */
    UBYTE *type = NULL;         /* "ao", "cso", "ait", etc. */
    UBYTE *parameter[26];       /* a=, b=, c=, ..., z= parameters; NULL if not provided */

    /* We need to allocate 1 byte more space than in the source string for the
       case where there's no / in the string.  In that case, form will end up
       with a copy of the entire source string, yet type still needs somewhere
       to put its own \0.  This requires space for two \0 characters, as well
       as the rest of the string contents. */
    UBYTE *url = (UBYTE *) APIMalloc(2 + strlen((const char*)szURL));        /* buffer for parsed url */
    const UBYTE *src = szURL;   /* parse from here... */
    UBYTE *dest = url;          /* ... to here */

    APPMGR_ENTRY_DBG(("APPMGRHandleEIDURL"));

    if(url == NULL)
    {

        APPMGR_ERROR_DBG(("Failed to allocate memory for EID URL"));

        /* return APPMGR_ERROR_UNKNOWN; */
        /* We are just going to return, but you'll need to find the end of the
           following else clause to make sure nobody's added extra code after
           it, as the coding standards don't allow me to return directly from
           here. :-( */
    }
    else
    {
        BOOLEAN giveUp = FALSE; /* set if we're giving up */
        /* Now split up the URL as follows (perl5 pseudocode):

           $url=~s!^eid: #skip leading eid:
           ([^/]*)/?     #anything up to next / (or end of string)
           ([^\?]*)\??   #anything up to next ? (or end of string)
           !!x;
           ($form,$type)=($1,$2);
           @parameter=grep {/^[a-z]=/} split /&/,$url;

           except that the parameters are constrained to have only a single
           item for each letter, and %xx sequences are expanded
         */

        src += 4;                   /* skip over "eid:" at start */

        form = readitem(&src, &dest, '/');
        type = readitem(&src, &dest, '?');
        for(i = 0; i < sizeof(parameter)/sizeof(*parameter); ++i)
        {
            parameter[i] = NULL;
        }

        while(*src != '\0')
        {
            UBYTE *param = readitem(&src, &dest, '&');
            if((*param >= 'a') && (*param <= 'z') && (param[1] == '='))
            {
                /* Note that this is not quite the correct thing to do.  To be
                   completely correct, only an unencoded = should be accepted.
                   As the escapes have already been expanded, though, we can't
                   tell how the = was specified, and so this will wrongly e.g.
                   treat "a%3Dfoo" as "a=foo".  Given we only expect to see
                   single-letter parameter names, this case is very unlikely to
                   occur in the real world in a form that causes problems.

                   Not sure if this is supposed to be case-sensitive.  Only
                   documented in lower-case, with nothing to tell me to accept
                   upper-case too, so I assume it is.  (Similarly for form and
                   type.)
                 */
                if(parameter[*param - 'a'])
                {
                    APPMGR_DBG(("Duplicate parameter: %c=%s and %s", *param, parameter[*param - 'a'], param));
                    giveUp = TRUE; /* so we can APIFree(url) and return immediately */
                    break;
                }
                parameter[*param - 'a'] = param + 2;
            }
        }

        /* At this point, form, type, and parameter[] should all have been parsed
           into asciiz strings.  This will fail in the silly case of URLS that
           contain embedded \0 characters (or %00 sequences).  Probably not too
           much of a problem in practice. */

        if(!giveUp) /* If we've given up, then we can APIFree(url) and return straight away */
        {

            if(!strcmp((const char*)form, "apg"))
            {
                if(!strcmp((const char*)type, "ao"))
                {                       /* eid:apg/ao    advertisement object */
                    UBYTE *obj_id = parameter['o' - 'a'];
                    if(obj_id)
                    {
                        /* no real handler yet, so just print */
                        APPMGR_DBG(("eid:apg/ao?o=%s", obj_id);
                        ret = APPMGR_ERROR_NONE;
                    }
                }
                else if(!strcmp((const char*)type, "cso"))
                {                       /* eid:apg/cso   category system object search */
                    /* Document suggests only up to 4 indices are allowed, but doesn't
                       explicitly state it.  Also implies that parameters have to be
                       in order starting from a=.  May one day need to e.g. accept b=
                       without a=, or accept more than 4.  For now, though, just
                       accept the cases that are known to be valid. */
                    int n = 0;          /* number of indices present */
                    for(i = 0; i < 4; ++i)
                    {
                        if(parameter[i])
                        {
                            ++n;        /* index */
                        }
                        else
                        {
                            break;
                        }
                    }
                    if(n >= 1)
                    {
#ifdef _DEBUG        /*no real handler yet, so just print */
                        char *ptr;
                        sprintf(debug, "eid:apg/cso?"));
                        ptr = debug + strlen(debug);
                        for(i = 0; i < n; ++i)
                        {
                            if(i)
                            {
                                *ptr++ = '&';
                            }
                            sprintf(ptr, "%c=%s", 'a' + i, parameter[i]);
                            ptr += strlen(ptr);
                        }
                        APPMGR_DBG(("0x%x", debug));
#endif
                        ret = APPMGR_ERROR_NONE;
                    }
                }
                else if(!strcmp((const char*)type, "co"))
                {                       /* eid:apg/co    channel object */
                    UBYTE *obj_id = parameter['o' - 'a'];
                    if(obj_id)
                    {
                        /* no real handler yet, so just print */
                        APPMGR_DBG(("eid:apg/co?o=%s", obj_id));
                        ret = APPMGR_ERROR_NONE;
                    }
                }
                else if(!strcmp((const char*)type, "ho"))
                {                       /* eid:apg/ho    http object */
                    UBYTE *obj_id = parameter['o' - 'a'];
                    if(obj_id)
                    {
                        /* no real handler yet, so just print */
                        APPMGR_DBG((1, "eid:apg/ho?o=%s", obj_id));
                        ret = APPMGR_ERROR_NONE;
                    }
                }
                else if(!strcmp((const char*)type, "nso"))
                {                       /* eid:apg/nso   name system object search */
                    UBYTE *number = parameter['a' - 'a'];
                    UBYTE *index = parameter['b' - 'a'];
                    UBYTE *data = parameter['c' - 'a'];
                    if(number && index && data)
                    {
                        /* no real handler yet, so just print */
                        APPMGR_DBG(("eid:apg/nso?a=%s&b=%s&c=%s", number,
                                          index, data));
                        ret = APPMGR_ERROR_NONE;
                    }
                }
                else if(!strcmp((const char*)type, "po"))
                {                       /* eid:apg/po    program object search */
                    UBYTE *obj_id = parameter['o' - 'a'];
                    UBYTE *time = parameter['a' - 'a']; /* optional */
                    /* any other parameter[], is a channel to search; default is to
                       search all channels. */
                    if(obj_id != NULL)
                    {
                        if(time != NULL)
                        {
#ifdef _DEBUG        /*no real handler yet, so just print */
                            char *ptr;
                            sprintf(debug, "eid:apg/po?o=%s&a=%s", obj_id, time);
                            ptr = debug + strlen(debug);
                            for(i = ('b' - 'a'); i < sizeof(parameter)/sizeof(*parameter); ++i)
                            {
                                if(i == ('o' - 'a'))
                                {
                                    continue;
                                }
                                if(parameter[i])
                                {
                                    sprintf(ptr, "&%c=%s", 'a' + i, parameter[i]);
                                    ptr += strlen(ptr);
                                }
                            }
                            APPMGR_DBG(("0x%x", debug));
#endif
                        }
                        else
                        {
                            /* no real handler yet, so just print */
                            APPMGR_DBG(("eid:apg/po?o=%s", obj_id));
                        }
                        ret = APPMGR_ERROR_NONE;
                    }
                }
                else if(!strcmp((const char*)type, "webtv"))
                {                       /* eid:apg/webtv */
                    /* no parameters */
                    /* no real handler yet, so just print */
                    APPMGR_DBG(("eid:apg/webtv"));
                    ret = APPMGR_ERROR_NONE;
                }
            }
            else if(!strcmp((const char*)form, "mhp"))
            {
                if(!strcmp((const char*)type, "ait"))
                {                       /* eid:mhp/ait   application information table */
                    UBYTE *ait_id = parameter['i' - 'a'];
#ifdef _DEBUG        /*no real handler yet, so just print */
                    UBYTE *pr_ctl = parameter['c' - 'a'];       /* optional presentation control */
                    UBYTE *url    = parameter['u' - 'a'];       /* optional url (location of ait) */
#endif
                    if(ait_id != NULL)
                    {
#ifdef _DEBUG        /*no real handler yet, so just print */
                        sprintf(debug, "eid:mhp/ait?i=%s", ait_id);
                        if(pr_ctl != NULL)
                        {
                            sprintf(debug + strlen(debug), "&c=%s", pr_ctl);
                            if(url != NULL)
                            {
                                sprintf(debug + strlen(debug), "&u=%s", url);
                            }
                        }
                        APPMGR_DBG(("%s", debug));
#endif
                        ret = APPMGR_ERROR_NONE;
                    }
                }
                else if(!strcmp((const char*)type, "app"))
                {                       /* eid:mhp/app   application */
                    UBYTE *app_id = parameter['i' - 'a'];
                    UBYTE *url    = parameter['u' - 'a']; /* url (location of app) */
#ifdef _DEBUG        /*no real handler yet, so just print */
                    UBYTE *vers   = parameter['v' - 'a']; /* optional version */
#endif
                    if((app_id != NULL) && (url != NULL))
                    {
#ifdef _DEBUG           /* no real handler yet, so just print */
                        sprintf(debug, "eid:mhp/app?i=%s&u=%s", app_id, url);
                        if(vers != NULL)
                        {
                            sprintf(debug + strlen(debug), "&v=%s", vers);
                        }
                        APPMGR_DBG(("0x%x", debug));
#endif
                        ret = APPMGR_ERROR_NONE;
                    }
                }
            }

            if(ret != APPMGR_ERROR_NONE)
            {
                APPMGR_ERROR_DBG(("Unrecognised url: 0x%x", szURL));
            }
        }
        APIFree(url);
    }
    /* Be careful: don't add code here, as the start of the above if()
       statement is relying on being able to return straight away when
       memory allocation fails. */

    APPMGR_EXIT_DBG(("APPMGRHandleEIDURL"));

    return ret;
}

STATUS APPMGRHandleTVURL(const UBYTE *szURL)
{
    APPMGR_ENTRY_DBG(("APPMGRHandleTVURL"));
    /* Called for "tv:foo" URLs with non-empty "foo".  (See RFC2838.) */
    APPMGR_DBG(("URL = 0x%x", szURL);
    APPMGR_EXIT_DBG(("APPMGRHandleTVURL"));
    return APPMGR_ERROR_NONE;
}

#else

STATUS APPMGRHandleDVBURL(UBYTE *szURL)
{
    STATUS  returnStatus = APPMGR_ERROR_UNKNOWN;
    USHORT  network_id=0;
    USHORT  ts_id=0;
    USHORT  service_id=0;
    USHORT  component_tags[MAX_TAGS];
    int     num_tags=0; /* number of component tags seen */
    UBYTE   *pURL = szURL;
    TAG     tempConn;
    BOOLEAN isSameService = FALSE;

    int i;
#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
    UBYTE dvb_url[DVB_URL_MAX_LENGTH] = {0};
#endif

    LOCK_APPMGR_MUTEX;
    APPMGR_ENTRY_DBG(("APPMGRHandleDVBURL"));

    APPMGR_DBG(("APPMGRHandleDVBURL -> URL = 0x%x", szURL));

    pURL += 4; /* Should be pointing to // */
    if ((*pURL == '/') && (*(pURL+1) == '/'))
    {
        pURL += 2; /* Should be pointing to network_id */
        network_id = ParseHex(&pURL);

        if (*pURL == '.')
        {
            pURL++; /* Should be pointing to ts_id or . */
            ts_id = ParseHex(&pURL);

            if (*pURL == '.')
            {
                pURL++; /* Should be pointing to service_id */
                service_id = ParseHex(&pURL);

                if (*pURL == '.')
                {
                    pURL++; /* Should be pointing to component_tags[0] */

                    /* Check if this is really a component tag, not just a trailing full stop */
                    if (*pURL != '\0')
                    {
                        ++num_tags;

                        component_tags[0]=ParseHex(&pURL);
                        while(num_tags < MAX_TAGS && *pURL == '&' && *++pURL != '\0')
                        {
                            /* Should already be pointing to component_tags[next_tag] */
                            component_tags[num_tags++]=ParseHex(&pURL);
                        }
                        /* else if (*pURL == '.') */
                        /* ==> pointing to event constraint which isn't supported */
                    }
                }
            }
        }
    }

#ifdef _DEBUG
    {
        /* APPMGROutputDebug "helpfully" adds a trailing \n if I decide to
           omit it, so build up the string manually */
        static char debug[128+32*MAX_TAGS]; /* Plenty of margin for error in the magic numbers 128 and 32 */

        sprintf(debug,"APPMGRHandleDVBURL - n_id=0x%x, ts_id=0x%x, serv_id=0x%x",
                            network_id, ts_id, service_id);
        for(i=0;i<num_tags;++i){
            sprintf(debug+strlen(debug),", comp_id%d=0x%x",
                    i+1, /* print with 1-based numbering for backwards compatibility */
                    component_tags[i]);
        }

        APPMGR_DBG(("0x%x",debug));
    }
#endif

    /* TODO : for XTV(API4) this needs re-writing afor component selection after
       service selection is successful */
    APPMGR_DBG(("APPMGRHandleDVBURL -> Call APPMGRGetCurrentXConnection"));

    APPMGRGetCurrentXConnection (&tempConn);
    /* NB: Define a slightly non-standard case where n_id and s_id == 0 means "the current service" */

    if (((network_id!=0) && (service_id!=0))
        || num_tags!=0)
    {
        SERVICE_REF current_serv_ref;
        SERVICE_STATUS service_status;
        SERVICE_REF new_serv_ref;

        returnStatus = APPMGR_ERROR_NONE; /* We're interested in parsing, not the tune status so flag as successful */

        if (APPMGRServiceCurrentServiceStatus(&current_serv_ref, &service_status, tempConn)==OK)
        {
            APPMGR_DBG(("APPMGRHandleDVBURL -> APPMGRServiceCurrentServiceStatus OK"));

            if (ts_id==0)
            {
                /* ts_id is optional in the dvb: URL */
                ts_id = current_serv_ref.transport_stream_id;
            }
            if ((network_id==0) && (service_id==0))
            {
                /* 0..0 means current service (as defined by me, not DVB) */
                network_id = current_serv_ref.original_network_id;
                service_id = current_serv_ref.service_id;
            }

            isSameService = (network_id == current_serv_ref.original_network_id)
                && (ts_id == current_serv_ref.transport_stream_id)
                && (service_id == current_serv_ref.service_id);

#if ((defined FEATURE_CMAF_2_0) && (defined FEATURE_JVM_FOR_CMAF))
            if ( !isSameService )
            {
                snprintf((char *)dvb_url,sizeof(dvb_url),"dvb://%x.%x.%x",network_id,ts_id,service_id);
                APPMGR_DBG(("Updating iTV App Tune URL[%s]",dvb_url));
                /* update new dvb url into the cmaf jvm intent response */
                ENGAPIUpdateItvAppTuneUrl(dvb_url);
            }
            else if( ENGAPIClientIsITVSameServiceTuningNeeded() == FALSE )
            {
                /*some of the apps while exiting on back key press, does a tune and then exits.*/
                ENGAPIAppStateNotifySignalToCmaf(ITV_EXIT_REASON_KEY_PRESS);
                UNLOCK_APPMGR_MUTEX;
                return (returnStatus);
            }
#endif /* FEATURE_CMAF_2_0  FEATURE_JVM_FOR_CMAF */
            /* If the requested service is the current service and a component is required,
               then just change the component */
            if(isSameService && (num_tags != 0))
            {

                VIDEO_STOP_MODES mode;

                APPMGR_DBG(("APPMGRHandleDVBURL -> New service is same as the current service!!!"));

                /* For smoother component selection set freeze frame rather than black */
                APPMGRServiceGetCurrentFreezeFrameMode(&mode, tempConn);
                APPMGRServiceSetCurrentFreezeFrameMode(FZ_FRAME, tempConn);

                for(i=0;i<num_tags;++i){
#ifdef _DEBUG
                    STATUS  status;
                    status = APPMGRServiceSelectComponent(&current_serv_ref, (UBYTE)component_tags[i], tempConn); /* select the AV component */
                    APPMGR_DBG(("APPMGRHandleDVBURL -> APPMGRServiceSelectComponent(0x%x)=%d",component_tags[i], status));
#else
                    APPMGRServiceSelectComponent(&current_serv_ref, (UBYTE)component_tags[i], tempConn); /* select the AV component */
#endif
                }
                APPMGRServiceSetCurrentFreezeFrameMode(mode, tempConn);
            }
            else
            {
                new_serv_ref.original_network_id = network_id;
                new_serv_ref.transport_stream_id = ts_id;
                new_serv_ref.service_id = service_id;

                APPMGR_DBG(("APPMGRHandleDVBURL -> current_serv_ref = {0x%x, 0x%x, 0x%x}",
                    current_serv_ref.original_network_id, current_serv_ref.transport_stream_id, current_serv_ref.service_id));
                APPMGR_DBG(("APPMGRHandleDVBURL -> new_serv_ref = {0x%x, 0x%x, 0x%x}",
                    new_serv_ref.original_network_id, new_serv_ref.transport_stream_id, new_serv_ref.service_id));

                /* We now have a new service reference which may or may not be the same as the current one */
                /* (but reselecting it won't hurt and may reset the current non-standard video/audio components) */
                /* Also, we may have two new video/audio component selectors (or indeed data/teletext etc. - we don't know!) */

                APPMGR_DBG(("APPMGRHandleDVBURL -> Disable audio and video components"));
                if (num_tags!=0)
                {
                    APPMGRServiceEnableComponent(CT_VIDEO, FALSE, tempConn); /* disable video */
                    APPMGRServiceEnableComponent(CT_AUDIO, FALSE, tempConn); /* disable audio */
                }

                APPMGR_DBG(("APPMGRHandleDVBURL -> Calling APPMGRServiceSelectService"));

                APPMGRServiceSelectService(&new_serv_ref, tempConn);

                APPMGR_DBG(("APPMGRHandleDVBURL -> Calling APPMGRGetCurrentXConnection"));

                APPMGRGetCurrentXConnection(&tempConn);/*CQ# 284639*/

                for(i=0;i<num_tags;++i){
                    APPMGRServiceSelectComponent(&new_serv_ref, (UBYTE)component_tags[i], tempConn); /* select the AV component */
                    APPMGR_DBG(("APPMGRHandleDVBURL -> APPMGRServiceSelectComponent(0x%x)=%d",component_tags[i]));
                }

                APPMGR_DBG(("APPMGRHandleDVBURL -> Enable audio and video components"));

                if (num_tags!=0)
                {
                    APPMGRServiceEnableComponent(CT_VIDEO, TRUE, tempConn); /* enable video */
                    APPMGRServiceEnableComponent(CT_AUDIO, TRUE, tempConn); /* enable audio */
                }
				/* same service request without component tags is duplicate tuning */
                else if(isSameService)
                {
                    APPMGR_DBG(("APPMGRHandleDVBURL -> Duplicate tuning"));
                    returnStatus = APPMGR_STATUS_DUPLICATE_TUNING;
                }
            }
        }
        else
        {
            new_serv_ref.original_network_id = network_id;
            new_serv_ref.transport_stream_id = ts_id;
            new_serv_ref.service_id = service_id;

            APPMGR_DBG(("APPMGRHandleDVBURL - current_serv_ref = {0x%x, 0x%x, 0x%x}",
                current_serv_ref.original_network_id, current_serv_ref.transport_stream_id, current_serv_ref.service_id));
            APPMGR_DBG(("APPMGRHandleDVBURL - new_serv_ref = {0x%x, 0x%x, 0x%x}",
                new_serv_ref.original_network_id, new_serv_ref.transport_stream_id, new_serv_ref.service_id));

            /* We now have a new service reference which may or may not be the same as the current one */
            /* (but reselecting it won't hurt and may reset the current non-standard video/audio components) */
            /* Also, we may have two new video/audio component selectors (or indeed data/teletext etc. - we don't know!) */

            APPMGR_DBG(("APPMGRHandleDVBURL -> Disable audio and video components"));

            if (num_tags!=0)
            {
                APPMGRServiceEnableComponent(CT_VIDEO, FALSE, tempConn); /* disable video */
                APPMGRServiceEnableComponent(CT_AUDIO, FALSE, tempConn); /* disable audio */
            }

            APPMGR_DBG(("APPMGRHandleDVBURL -> Calling APPMGRServiceSelectService"));

            APPMGRServiceSelectService(&new_serv_ref, tempConn);

            APPMGR_DBG(("APPMGRHandleDVBURL -> Calling APPMGRGetCurrentXConnection"));

            APPMGRGetCurrentXConnection(&tempConn);/*CQ# 284639*/

            for(i=0;i<num_tags;++i){
                APPMGRServiceSelectComponent(&new_serv_ref, (UBYTE)component_tags[i], tempConn); /* select the AV component */
                APPMGR_DBG(("APPMGRHandleDVBURL -> APPMGRServiceSelectComponent(0x%x)=%d",component_tags[i]));
            }

            APPMGR_DBG(("APPMGRHandleDVBURL -> Enable audio and video components"));

            if (num_tags!=0)
            {
                APPMGRServiceEnableComponent(CT_VIDEO, TRUE, tempConn); /* enable video */
                APPMGRServiceEnableComponent(CT_AUDIO, TRUE, tempConn); /* enable audio */
            }
        }
    }

    APPMGR_EXIT_DBG(("APPMGRHandleDVBURL"));

    UNLOCK_APPMGR_MUTEX;
    return (returnStatus);
}

#endif /*FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION-DIRECTV*/

static USHORT ParseHex(UBYTE **ppURL)
{
    USHORT ret=0;
    UBYTE numbytes=0;

    APPMGR_ENTRY_DBG(("ParseHex"));

    while (IS_HEX(**ppURL) && (numbytes<4))
    {
        ret*=16;
        ret+=(USHORT)HEX_TO_DEC(**ppURL);
        (*ppURL)++;
        numbytes++;
    }

    APPMGR_EXIT_DBG(("ParseHex"));

    return(ret);
}

