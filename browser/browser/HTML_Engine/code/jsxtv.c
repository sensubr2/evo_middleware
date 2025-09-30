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
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Javascript XTV API Interface
*  File Name           :  jsxtv.c
*  Author              :  Peter Gibbs
*
*  Description         :  This module implements the Javascript XTV API interface object
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.4  $$Author:   TAYLORST  $$Date:   Jun 22 2001 15:00:04  $
*
******************************************************************************/


#include "brow_cfg.h"

#ifdef INCLUDE_XTV

#include <time.h>
#include <stdio.h>
#include <string.h>

#include "type.h"
#include "apitype.h"
#include "apievent.h"

#define NDS_APPLICATION

#include "nds-xtv.h"
#include "tdate.h"
#include "x037type.h"
#include "xtv_conv.h"
#include "xtt068.h"
#include "xcatalog.h"
#include "xplay.h"

/*jscript include:*/
#include "jsapi.h"
#include "jsobj.h"

#include "payload.h"
#include "events.h"
#include "jsevent.h"

#include "jsxtv.h"

/* *************************************************************** */
/* *********************   TYPEFDEFS  **************************** */
/* *************************************************************** */
typedef struct {
    XprogramID  progID;
    XconnectionHandle conHandle;
    SEGMENT_HANDLE segHandle;
} XTV_EVENT;

#define MAX_TOTAL_SEGMENTS      64

/* *************************************************************** */
/* ***************   METHODS AND PROPERTIES   ******************** */
/* *************************************************************** */

/* Constructor / Finalizer */
static JSBool XTVEvent(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static void XTVEventFinalizer(JSContext *cx, JSObject *obj);

/* Get property */

/* Method prototypes */
static JSBool JSXTVGetEventTitle(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSXTVGetVideoModeString(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSXTVGetCurrentTimeOffsetString(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSXTVSetRelativeSpeed(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSXTVGetSegmentTitle(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSXTVGetSegmentDescription(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSXTVMoveSegment(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSXTVSelectSegment(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSXTVSegmentLinkURL(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSXTVActiveLinkURL(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSXTVLinkDescription(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSXTVJumpNextPrevSegment(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSXTVGetActiveSegmentTitle(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

/* Properties */
/* numSegments - the number of segmets in an event */

/* Methods */
static JSFunctionSpec jsXTVEventStaticMethods[] = {
    {"GetEventTitle",               JSXTVGetEventTitle,             0, 0, 0},
    {"GetVideoModeString",          JSXTVGetVideoModeString,        0, 0, 0},
    {"GetCurrentTimeOffsetString",  JSXTVGetCurrentTimeOffsetString,0, 0, 0},
    {"SetRelativeSpeed",            JSXTVSetRelativeSpeed,          1, 0, 0},
    {"GetSegmentTitle",             JSXTVGetSegmentTitle,           0, 0, 0},
    {"GetSegmentDescription",       JSXTVGetSegmentDescription,     0, 0, 0},
    {"MoveSegment",                 JSXTVMoveSegment,               1, 0, 0},
    {"SelectSegment",               JSXTVSelectSegment,             1, 0, 0},
    {"GetSegmentLinkURL",           JSXTVSegmentLinkURL,            0, 0, 0},
    {"GetActiveLinkURL",            JSXTVActiveLinkURL,             0, 0, 0},
    {"GetLinkDescription",          JSXTVLinkDescription,           0, 0, 0},
    {"JumpNextPrevSegment",         JSXTVJumpNextPrevSegment,       1, 0, 0},
    {"GetActiveSegmentTitle",       JSXTVGetActiveSegmentTitle,     0, 0, 0},
    {0}
};


static JSObject *xtvEvent_proto = NULL;


/* Class */
static JSClass jsXTVEventClass = {
    "XTVEvent",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,        JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,         XTVEventFinalizer,
	NULL, NULL, NULL, NULL, NULL, NULL, {0}
};

/* ********************************************************************************** */
/* *******************************  GLOBAL TO FILE  ********************************* */
/* ********************************************************************************** */
static BOOLEAN	MetaDataReady = FALSE;
static BOOLEAN  ActiveHandleValid = FALSE;
static USHORT   NumSegments = 0;
static SEGMENT_HANDLE ActiveHandle = 0;
static SEGMENT_HANDLE TitleSegHandle = 0;
static SEGMENT_HANDLE AllSegments[MAX_TOTAL_SEGMENTS];

/* ********************************************************************************** */
/* *******************************  LOCAL FUNCTIONS  ******************************** */
/* ********************************************************************************** */
static JSBool xtv_getNumSegments(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static STATUS InitSegments(JSContext *cx, XconnectionHandle conHandle, SEGMENT_HANDLE TitleHandle);
static STATUS AddSubSegments(JSContext *cx, XconnectionHandle conHandle, SEGMENT_HANDLE parentHandle);
static void CalculateActiveHandle(JSContext *cx, JSObject *obj);

/*****************************************************************************
*
* Function Name :   InitialiseJS_XTV
* Description   :   Initialise the JS XTV classes/objects
*
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
JSObject *InitialiseJS_XTV(JSContext *cx, JSObject *obj)
{
    xtvEvent_proto = JS_InitClass(   cx,
                                    obj,
                                    NULL,
                                    &jsXTVEventClass,
                                    XTVEvent,
                                    0,
                                    NULL,
                                    jsXTVEventStaticMethods,
                                    NULL,
                                    NULL );

    return xtvEvent_proto;
}

/*****************************************************************************
*
* Function Name :   XTVEvent
* Description   :   Constructor for a Javascript XTVEvent object
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE if OK or JS_FALSE on error
*
*****************************************************************************/
static JSBool XTVEvent(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{

    XTV_EVENT *eventObj;
    JSBool jsbRetVal = FALSE;

    /* Check that constructor follows "new" */
    if(JS_InstanceOf( cx, obj, &jsXTVEventClass, argv ) )
    {
        /* Add in the private data */
        eventObj = JS_malloc(cx, sizeof *eventObj);
        if (eventObj )
        {
            memset(eventObj, 0, sizeof *eventObj);

            /* Get the current programID and connectionHandle */
            XgetCurrentConnectionHandle(&(eventObj->conHandle));
            XgetCurrentProgramID(&(eventObj->progID));

            if (App_ServGetTitleHandle(eventObj->conHandle, &TitleSegHandle) != OK)
            {
                TitleSegHandle = 0;
            }

            if (ActiveHandle != 0)
            {
                eventObj->segHandle = ActiveHandle;
            } else {
                eventObj->segHandle = TitleSegHandle;
                ActiveHandle = TitleSegHandle;
            }

            if ( JS_SetPrivate(cx, obj, eventObj))
            {
	            jsbRetVal = JS_TRUE; /* Everything completed OK */
            }
            else
            {
                JS_free(cx, eventObj);
	            eventObj = NULL;
            }

            JS_DefineProperty( cx, obj, "numSegments", JSVAL_VOID, xtv_getNumSegments, NULL, JSPROP_PERMANENT);
            JS_DefineProperty( cx, obj, "ActiveSegment", INT_TO_JSVAL(ActiveHandle), NULL, NULL, JSPROP_PERMANENT);

			if (InitSegments(cx, eventObj->conHandle, TitleSegHandle) == OK)
			{
	            MetaDataReady = TRUE;
            }
        }
    }
    return jsbRetVal;
}

/*****************************************************************************
*
* Function Name :   XTVEventFinalizer
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static void XTVEventFinalizer(JSContext *cx, JSObject *obj)
{
    XTV_EVENT *eventObj;

    eventObj = JS_GetPrivate(cx, obj);
    if (eventObj)
    {
	    JS_free(cx, eventObj);
    }

    TitleSegHandle = 0;
    NumSegments = 0;
    ActiveHandle = 0;
	MetaDataReady = FALSE;
    ActiveHandleValid = FALSE;
}



/*****************************************************************************
*
* Function Name :   JSXTVGetEventTitle
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSXTVGetEventTitle(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    XTV_EVENT *eventObj;
    NHANDLE index=0xFFFF;
    XeventInfo info;
    JSString *evTitle;

    *rval = JSVAL_NULL; /* Return a NULL string if any error */

    eventObj = JS_GetPrivate(cx, obj);

    if (eventObj)
    {
        XcatalogHandle cat;

        if (CatalogOpen(&cat) == OK)
        {
            if (CatalogFind(cat, eventObj->progID, &index) == OK)
            {
                CatalogGetItem(cat, index, (XeventInfo*)&info);
                evTitle = JS_NewStringCopyZ(cx, (char *)info.event_name);
                *rval = STRING_TO_JSVAL(evTitle);
            }
            CatalogClose(cat);
        }
    }

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   JSXTVGetVideoModeString
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSXTVGetVideoModeString(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    XTV_EVENT *eventObj;
    LONG speed=0;
    JSString *strSpeed;

    *rval = JSVAL_NULL; /* Return a NULL string if any error */

    eventObj = JS_GetPrivate(cx, obj);

    if (eventObj)
    {
        if (XgetSpeed(eventObj->conHandle, &speed) == OK)
        {
            if(speed == 0)
            {
                strSpeed = JS_NewStringCopyZ(cx, (char *)"Pause");
            } else if (speed < 0) {
                strSpeed = JS_NewStringCopyZ(cx, (char *)"Rewind");
            } else if (speed == 1000) {
                strSpeed = JS_NewStringCopyZ(cx, (char *)"Play");
            } else if (speed > 1000) {
                strSpeed = JS_NewStringCopyZ(cx, (char *)"Fast Fwd");
            }

            *rval = STRING_TO_JSVAL(strSpeed);
        }
    }

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   JSXTVGetCurrentTimeOffsetString
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSXTVGetCurrentTimeOffsetString(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    XTV_EVENT *eventObj;
    LONG time;
    char offsetBuf[9] = {0};
    JSString *strTime;

    *rval = JSVAL_NULL; /* Return a NULL string if any error */

    eventObj = JS_GetPrivate(cx, obj);

    if (eventObj)
    {
        if (XgetPosition(eventObj->conHandle, &time) == OK)
        {
            USHORT hours;
            USHORT mins;
            USHORT secs;

            time /= 3;      /* Roughly convert packet number to milliseconds */
            time /= 1000;    /* convert from milliseconds to seconds */
            secs =(USHORT)( time % 60);
            time /= 60; /*  clear out seconds */
	        mins =(USHORT)( time % 60);
            time /= 60; /*  clear out minutes */
	        hours = (USHORT)time;

            sprintf(offsetBuf, "%02u:%02u:%02u",
                            hours,
                            mins,
                            secs);
            strTime = JS_NewStringCopyZ(cx, (char *)offsetBuf);

            *rval = STRING_TO_JSVAL(strTime);
        }
    }

    return JS_TRUE;
}


/*****************************************************************************
*
* Function Name :   JSXTVSetRelativeSpeed
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSXTVSetRelativeSpeed(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    XTV_EVENT *eventObj;
    long speed;
    SHORT newSpeed;

    *rval = JSVAL_NULL; /* Return a NULL string if any error */

    eventObj = JS_GetPrivate(cx, obj);

    if (eventObj && (argc == 1) && (JSVAL_IS_INT(argv[0])) )
    {
        newSpeed = (SHORT)JSVAL_TO_INT(argv[0]);

        if (XgetSpeed(eventObj->conHandle, &speed) == OK)
        {
            switch(newSpeed)
            {
            case(-1):   /* Rew */
                if(speed > 0)
                {
                    speed -= 1000;
                }
                break;
            default:
            case(0):    /* play */
                speed = 1000;
                break;
            case(1):    /* FF */
                if (speed < 2500)
                {
                    speed += 1000;
                }
                break;
            }

            XsetSpeed(eventObj->conHandle, &speed);
        }
    }

    return JS_TRUE;
}


/*****************************************************************************
*
* Function Name :   JSXTVGetSegmentTitle
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSXTVGetSegmentTitle(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    XTV_EVENT *eventObj;
    SEGMENT_INFO SegInfo;
    JSString *evTitle;

    *rval = JSVAL_NULL; /* Return a NULL string if any error */

    eventObj = JS_GetPrivate(cx, obj);
    memset(&SegInfo, 0, sizeof(SegInfo));

    if (eventObj)
    {
        App_ServGetSegmentInfo(eventObj->conHandle, eventObj->segHandle, &SegInfo);

        evTitle = JS_NewStringCopyZ(cx, (char *)SegInfo.short_description);
        *rval = STRING_TO_JSVAL(evTitle);
    }

    return JS_TRUE;
}


/*****************************************************************************
*
* Function Name :   JSXTVGetSegmentDescription
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSXTVGetSegmentDescription(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    XTV_EVENT *eventObj;
    SEGMENT_INFO SegInfo;
    JSString *evTitle;

    *rval = JSVAL_NULL; /* Return a NULL string if any error */

    eventObj = JS_GetPrivate(cx, obj);
    memset(&SegInfo, 0, sizeof(SegInfo));

    if (eventObj)
    {
        App_ServGetSegmentInfo(eventObj->conHandle, eventObj->segHandle, &SegInfo);

        evTitle = JS_NewStringCopyZ(cx, (char *)SegInfo.long_description);
        *rval = STRING_TO_JSVAL(evTitle);
    }

    return JS_TRUE;
}


/*****************************************************************************
*
* Function Name :   JSXTVMoveSegment
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSXTVMoveSegment(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    XTV_EVENT *eventObj;
    SEGMENT_HANDLE NewHandle;
    SHORT direction;
    USHORT i=0;
    STATUS status = OK;

    *rval = INT_TO_JSVAL(0);

    eventObj = JS_GetPrivate(cx, obj);
    if (eventObj && (argc == 1) && (JSVAL_IS_INT(argv[0])) )
    {
        direction = (USHORT)JSVAL_TO_INT(argv[0]);

        for (i=0; i<=NumSegments; ++i)
        {
            if (AllSegments[i] == eventObj->segHandle)
            {
                break;
            }
        }

        switch(direction)
        {
        default:
        case(0):
            if (ActiveHandleValid == FALSE)
            {
                /* Try to work out where we are based on current video
                ** position and start position of the segments!!
                */
                CalculateActiveHandle(cx, obj);
                NewHandle = ActiveHandle;
                if (ActiveHandle != 0)
                {
                    ActiveHandleValid = TRUE;
                }
            } else {
                NewHandle = ActiveHandle;
            }
            break;
        case(-1):
            if (i>0)
            {
                NewHandle = AllSegments[i-1];
            } else {
                NewHandle = AllSegments[i];
            }
            break;
        case(1):
            if (i < (NumSegments-1)) /* NumSegments is 1 based, i is 0 based */
            {
                NewHandle = AllSegments[i+1];
            } else {
                NewHandle = AllSegments[i];
            }
            break;
        }

        eventObj->segHandle = NewHandle;
        JS_SetPrivate(cx, obj, eventObj);
        /*
        ** Find out which segment number this is so that the browser knows which direction
        ** arrows to show.
        */
        for (i=0; i<=NumSegments; ++i)
        {
            if (AllSegments[i] == NewHandle)
            {
                break;
            }
        }
        *rval = INT_TO_JSVAL(i+1);

    }

    return JS_TRUE;
}


/*****************************************************************************
*
* Function Name :   JSXTVSelectSegment
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSXTVSelectSegment(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    XTV_EVENT *eventObj;
    SEGMENT_INFO SegInfo;
    USHORT SegNumber;
    USHORT NumberOfSegments=0;
    USHORT i=0;

    *rval = JSVAL_NULL; /* Return a NULL string if any error */

    eventObj = JS_GetPrivate(cx, obj);

    if (eventObj && (argc == 1) && (JSVAL_IS_INT(argv[0])) )
    {
        SegNumber = (SHORT)JSVAL_TO_INT(argv[0]);

        if (SegNumber != 0)
        {
            eventObj->segHandle = AllSegments[SegNumber-1];
        }


        App_ServGetSegmentInfo(eventObj->conHandle, eventObj->segHandle, &SegInfo);
        XsetPosition(eventObj->conHandle, (Xduration *)&SegInfo.start_time);
        ActiveHandle = eventObj->segHandle;
        ActiveHandleValid = TRUE;

        JS_SetPrivate(cx, obj, eventObj);

        /*
        ** Find out which segment number this is so that the browser knows which direction
        ** arrows to show.
        */
        for (i=0; i<=NumSegments; ++i)
        {
            if (AllSegments[i] == ActiveHandle)
            {
                break;
            }
        }
        *rval = INT_TO_JSVAL(i+1);
    }

    return JS_TRUE;
}


/*****************************************************************************
*
* Function Name :   JSXTVSegmentLinkURL
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSXTVSegmentLinkURL(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    XTV_EVENT *eventObj;
    SEGMENT_INFO SegInfo;
    JSString *evTitle;

    *rval = JSVAL_NULL; /* Return a NULL string if any error */

    eventObj = JS_GetPrivate(cx, obj);
    memset(&SegInfo, 0x00, sizeof(SegInfo));

    if (eventObj)
    {
        App_ServGetSegmentInfo(eventObj->conHandle, eventObj->segHandle, &SegInfo);

        evTitle = JS_NewStringCopyZ(cx, (char *)SegInfo.link_upi[0].link);
        *rval = STRING_TO_JSVAL(evTitle);
    }

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   JSXTVActiveLinkURL
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSXTVActiveLinkURL(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    XTV_EVENT *eventObj;
    SEGMENT_INFO SegInfo;
    JSString *evTitle;

    *rval = JSVAL_NULL; /* Return a NULL string if any error */

    eventObj = JS_GetPrivate(cx, obj);
    memset(&SegInfo, 0x00, sizeof(SegInfo));

    if (eventObj)
    {
        App_ServGetSegmentInfo(eventObj->conHandle, ActiveHandle, &SegInfo);

        evTitle = JS_NewStringCopyZ(cx, (char *)SegInfo.link_upi[0].link);
        *rval = STRING_TO_JSVAL(evTitle);
    }

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   JSXTVLinkDescription
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSXTVLinkDescription(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    XTV_EVENT *eventObj;
    SEGMENT_INFO SegInfo;
    JSString *evTitle;

    *rval = JSVAL_NULL; /* Return a NULL string if any error */

    eventObj = JS_GetPrivate(cx, obj);
    memset(&SegInfo, 0x00, sizeof(SegInfo));

    if (eventObj)
    {
        App_ServGetSegmentInfo(eventObj->conHandle, eventObj->segHandle, &SegInfo);

        evTitle = JS_NewStringCopyZ(cx, (char *)SegInfo.link_upi[0].link_description);
        *rval = STRING_TO_JSVAL(evTitle);
    }

    return JS_TRUE;
}


/*****************************************************************************
*
* Function Name :   JSXTVJumpNextPrevSegment
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSXTVJumpNextPrevSegment(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    XTV_EVENT *eventObj;
    SEGMENT_HANDLE NewHandle=0;
    SHORT direction;
    USHORT i=0;
    SEGMENT_INFO SegInfo;
    STATUS status = OK;
    Xtime JumpTo = {0,0};

    *rval = INT_TO_JSVAL(0);

    eventObj = JS_GetPrivate(cx, obj);
    if (eventObj && (argc == 1) && (JSVAL_IS_INT(argv[0])) )
    {
        direction = (USHORT)JSVAL_TO_INT(argv[0]);

        for (i=0; i<=NumSegments; ++i)
        {
            if (AllSegments[i] == ActiveHandle)
            {
                break;
            }
        }

        switch(direction)
        {
        case(-1):
            /* Jump to start of currnet segment */
            if (i > 0)
            {
                NewHandle = AllSegments[i-1];
            } else {
                NewHandle = AllSegments[i];
            }
            break;
        default:
        case(1):
            /* Jump to next segment */
            App_ServGetSegmentInfo(eventObj->conHandle, ActiveHandle, &SegInfo);
            if (SegInfo.segment_type != SHORT_AD)
            {
                if (i < (NumSegments-1))
                {
                    NewHandle = AllSegments[i+1];
                } else {
                    NewHandle = AllSegments[i];
                }
            }
            break;
        }

        ActiveHandle = NewHandle;
        eventObj->segHandle = NewHandle;
        App_ServGetSegmentInfo(eventObj->conHandle, NewHandle, &SegInfo);
        XsetPosition(eventObj->conHandle, (Xduration *)&SegInfo.start_time);
        ActiveHandleValid = TRUE;

        JS_SetPrivate(cx, obj, eventObj);
        /*
        ** Find out which segment number this is so that the browser knows which direction
        ** arrows to show.
        */
        for (i=0; i<=NumSegments; ++i)
        {
            if (AllSegments[i] == NewHandle)
            {
                break;
            }
        }
        *rval = INT_TO_JSVAL(i+1);
    }

    return JS_TRUE;
}



/*****************************************************************************
*
* Function Name :   xtv_getNumSegments
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool xtv_getNumSegments(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    /* NumSegments is 0 offset */
   *vp = INT_TO_JSVAL(NumSegments);

    return JS_TRUE;
}


/*****************************************************************************
*
* Function Name :   InitSegments
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static STATUS InitSegments(JSContext *cx, XconnectionHandle conHandle, SEGMENT_HANDLE TitleHandle)
{
    NumSegments = 1;
    /* Call the recursive function to complete a depth-first-search */
    AllSegments[0] = TitleHandle;

    if (AddSubSegments(cx, conHandle, TitleHandle) == OK)
    {
        if (NumSegments != 1)
        {
            return OK;
        }
    }

    /* In case of no segments found, reset NumSegments and return ERROR */
    NumSegments = 0;
    return ERROR;
}


/*****************************************************************************
*
* Function Name :   AddSubSegments
* Description   :   Recursive function to calculate the total number of segments.
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static STATUS AddSubSegments(JSContext *cx, XconnectionHandle conHandle, SEGMENT_HANDLE parentHandle)
{
    USHORT NumSubSegments=0;
    STATUS status;
    USHORT i=0;

    status = App_ServGetNumOfSubSegments(conHandle, parentHandle, &NumSubSegments);
    if (NumSubSegments != 0 && status == OK)
    {
        /* Get the sub segment information */
        SHORT_SEGMENT_INFO *shortSegInfo = (SHORT_SEGMENT_INFO*)JS_malloc(cx, (NumSubSegments * sizeof(SHORT_SEGMENT_INFO)));
        if (shortSegInfo != NULL)
        {
            status = App_ServGetSubSegmentsInfo(conHandle, parentHandle, shortSegInfo);

            if (status == OK)
            {
                /* For each subsegment, store the handle and then traverse down that segment */
                for (i=0; i<NumSubSegments; ++i)
                {
                    if (shortSegInfo[i].segment_type != SHORT_AD)
                    {
                        AllSegments[NumSegments++] = shortSegInfo[i].segment_handle;
                        AddSubSegments(cx, conHandle, shortSegInfo[i].segment_handle);
                    }
                }
            }
            JS_free(cx, shortSegInfo);
        }
    }

    return status;
}




/*****************************************************************************
*
* Function Name :   JSXTVGetActiveSegmentTitle
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSXTVGetActiveSegmentTitle(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    XTV_EVENT *eventObj;
    SEGMENT_INFO SegInfo;
    JSString *evTitle;

    *rval = JSVAL_NULL; /* Return a NULL string if any error */

    eventObj = JS_GetPrivate(cx, obj);
    memset(&SegInfo, 0, sizeof(SegInfo));

    if (eventObj)
    {
        App_ServGetSegmentInfo(eventObj->conHandle, ActiveHandle, &SegInfo);

        evTitle = JS_NewStringCopyZ(cx, (char *)SegInfo.short_description);
        *rval = STRING_TO_JSVAL(evTitle);
    }

    return JS_TRUE;
}



/*****************************************************************************
*
* Function Name :   CalculateActiveHandle
* Description   :
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static void CalculateActiveHandle(JSContext *cx, JSObject *obj)
{
    Xduration CurrentTime;

    XTV_EVENT *eventObj;
    SEGMENT_INFO SegInfo;
    USHORT i=0;

    eventObj = JS_GetPrivate(cx, obj);
    memset(&SegInfo, 0, sizeof(SegInfo));

    if (eventObj)
    {
        XgetPosition(eventObj->conHandle, &CurrentTime);
        for (i=0; i<NumSegments; ++i)
        {
            App_ServGetSegmentInfo(eventObj->conHandle, AllSegments[i], &SegInfo);

            /* NOTE:  When time is implemented correctly, this will need to change!! */
            if (SegInfo.start_time > (SEGMENT_TIME)CurrentTime)
            {
                ActiveHandle = AllSegments[i-1];
                ActiveHandleValid = TRUE;
                break;
            }
        }
    }
}


/****************
*****************  Event Handler (usually in payload.c)
*****************  =============
****************/
/*****************************************************************************
*
* Function Name :   Create_XTVSegmentEventObj
* Description   :   Create a JS Event object for the EV_XTV_SEGMENT_START/EV_XTV_SEGMENT_END event
*
* Parameters    :
* Changes       :
* Returns       :   JS Event object
*
*****************************************************************************/
JSObject *Create_XTVSegmentEventObj(JSContext *cx, JSObject *obj, ULONG event, BROWSER_EVENT_HANDLER *handler, void *payload)
{
	JSObject *jsEventObj = CreateEventObject(cx, obj, event, handler);
    XTV_EVENT *eventObj;
    jsval value;
    static BOOLEAN SpecialAdMode = FALSE;
    static LONG oldSpeed;
    USHORT NumSubSegments, i;

    eventObj = JS_GetPrivate(cx, obj);

    if (eventObj)
    {
        if (MetaDataReady != TRUE)
        {
            MetaDataReady = TRUE;
            InitSegments(cx, eventObj->conHandle, TitleSegHandle);
        }

        ActiveHandle = ((APP_PL_XTV_SEGMENT *)payload)->segment_handle;
        ActiveHandleValid = TRUE;

        if (event == EV_XTV_SEGMENT_START)
        {
            /* if we are in FF mode and entering an advert, jump to the short ad and play it. */
            SEGMENT_INFO SegInfo;

            App_ServGetSegmentInfo(eventObj->conHandle, ActiveHandle, &SegInfo);

            if (SegInfo.segment_type == AD)
            {
                XgetSpeed(eventObj->conHandle, &oldSpeed);
                if (oldSpeed > 1000)
                {
                    STATUS status;
                    LONG PlaySpeed = 1000;

                    XsetSpeed(eventObj->conHandle, &PlaySpeed);
                    SpecialAdMode = TRUE;

                    status = App_ServGetNumOfSubSegments(eventObj->conHandle, ActiveHandle, &NumSubSegments);
                    if (NumSubSegments != 0 && status == OK)
                    {
                        /* Get the sub segment information */
                        SHORT_SEGMENT_INFO *shortSegInfo = (SHORT_SEGMENT_INFO*)JS_malloc(cx, (NumSubSegments * sizeof(SHORT_SEGMENT_INFO)));
                        if (shortSegInfo != NULL)
                        {
                            status = App_ServGetSubSegmentsInfo(eventObj->conHandle, ActiveHandle, shortSegInfo);

                            if (status == OK)
                            {
                                /* For each subsegment, store the handle and then traverse down that segment */
                                for (i=0; i<NumSubSegments; ++i)
                                {
                                    if (shortSegInfo[i].segment_type == SHORT_AD)
                                    {
                                        /* Go to start of Short Ad */
                                        App_ServGetSegmentInfo(eventObj->conHandle, shortSegInfo[i].segment_handle, &SegInfo);
                                        XsetPosition(eventObj->conHandle, (Xduration *)&(SegInfo.start_time));
                                    }
                                }
                            }
                            JS_free(cx, shortSegInfo);
                        }
                    }

                }

            } /* Advert */

        } /* Segment_Start */
        else if (event == EV_XTV_SEGMENT_END && SpecialAdMode==TRUE)
        {
            SpecialAdMode = FALSE;
            XsetSpeed(eventObj->conHandle, &oldSpeed);
        }

        value = INT_TO_JSVAL(ActiveHandle);
        JS_SetProperty(cx, obj, "ActiveSegment", &value);
    }

    return jsEventObj;
}



#elif defined STBS

#include <string.h>

#else

#include <string.h>

#endif /* INCLUDE_XTV */


