/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  NPAPI plugin
*  File Name           :  EvoVideoWindowInstance.cpp
*  Author              :
*
*  Description         :
*
******************************************************************************/
#define WK_DBG_LEVEL 3
extern "C" {
#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_dvci.h"
#include "wkdebug.h"
}
#include "EvoPluginInstance.h"
#include "npfunctions.h"
#include "EvoWkVideo.h"
#include "EvoVideoWindowInstance.h"
#include "EvoVideoWindowScript.h"

#include <QWebView>
#include <QPainter>
#include <QRect>
#include <QEvent>
#include <QPaintEvent>

#define WK_DBG(x) WK_PLUGIN_VIDEO_WINDOW_DBG(x)

static bool f_isVideoWindowUsed = false;

extern NPNetscapeFuncs *g_browser;

// ************EvoVideoWindowInstance Functions**********************

EvoVideoWindowInstance::EvoVideoWindowInstance(NPP npp)
    : m_npp(npp)
    , m_vidWinObj(0)

{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

EvoVideoWindowInstance::~EvoVideoWindowInstance()
{
}

NPError EvoVideoWindowInstance::NPP_New(NPMIMEType pluginType, uint16_t mode,
                int16_t argc, char *argn[], char *argv[], NPSavedData *saved)
{
    NPError ret = NPERR_INVALID_INSTANCE_ERROR;

    WK_ENTRY_DBG();

    WK_DBG(("pluginType[%p] mode[%d] argc[%d] argn[%p] argv[%p] saved[%p]",
        pluginType, mode, argc, argn, argv, saved));

    if (m_npp != NULL) {
        ret = NPERR_NO_ERROR;
        NPN_SetValue(m_npp, NPPVpluginWindowBool, (void*)false);
        NPN_SetValue(m_npp, NPPVpluginTransparentBool, (void*)true);
        f_isVideoWindowUsed = true;
        EvoWkVideo_OpenWindow();
    } else {
        WK_DBG(("instance is NULL"));
        ret = NPERR_INVALID_INSTANCE_ERROR;
    }

    WK_DBG(("ret[%d]", ret));

    WK_EXIT_DBG();

    return ret;
}

NPError EvoVideoWindowInstance::NPP_Destroy(NPSavedData**saved)
{
    NPError ret = NPERR_NO_ERROR;

    WK_ENTRY_DBG();

    WK_DBG(("instance[%p] save[%p]", m_npp, saved));


    if (m_npp != NULL) {
        EvoWkVideo_CloseWindow();
    } else {
        WK_DBG(("instance is NULL"));
        ret = NPERR_INVALID_INSTANCE_ERROR;
    }

    clearAllState();
    if (m_vidWinObj) {
        NPN_ReleaseVideoWindowObject(m_vidWinObj);
        m_vidWinObj = NULL;
    }

    WK_DBG(("ret[%d]", ret));

    WK_EXIT_DBG();

    return ret;
}

NPError EvoVideoWindowInstance::NPP_GetValue(NPPVariable variable, void *value)
{
    NPError ret = NPERR_NO_ERROR;

    WK_ENTRY_DBG();

    WK_DBG(("variable : %d ",variable));

    if (variable == NPPVpluginNameString) {
        *((char **)value) = const_cast<char*>("videoWindow");
    } else if (variable == NPPVpluginDescriptionString) {
        *((char **)value) = const_cast<char*>("it shows the video window");
    } else if (variable == NPPVpluginScriptableNPObject) {
        if (m_vidWinObj == NULL) {
            m_vidWinObj = NPN_CreateVideoWindowObject(m_npp,
                &EvoVideoWindowScript::_npclass);
        }
        m_vidWinObj = NPN_RetainVideoWindowObject(m_vidWinObj);
        *((NPObject **)value) = (NPObject *)m_vidWinObj;
    } else {
        ret = NPERR_GENERIC_ERROR;
    }

    WK_EXIT_DBG();

    return ret;
}


NPError EvoVideoWindowInstance::NPP_SetWindow (NPWindow* window)
{
    NPRect npRectangle ;
    STATUS status = ERROR;
    QRect mapRect, oldRect;

    WK_ENTRY_DBG();

    if (0 != window) {

        WK_DBG(("window [%u %u %u %u]",window->x, window->y, window->width,
            window->height));

        if ((window->ws_info != 0)) {
            WK_DBG(("window->ws_info is NOT NULL"));
            m_painter = static_cast<QPainter *>(window->ws_info);
            m_widget = static_cast<QWidget *>(m_painter->device());
            if (qobject_cast<QWebView*>(m_widget) != 0) {
                WK_DBG(("pointing to QWebView"));
                mapRect = QRect(window->x, window->y, window->width, window->height);
                oldRect = QRect(m_rect.fX, m_rect.fY, m_rect.fWidth, m_rect.fHeight);
                // if cords are same then don't do any operations
                if (mapRect != oldRect) {
                    // Convert Widget cords to Screen cords, because Video cords are
                    // relative to screen
                    QPoint screenCords = m_widget->mapToGlobal(mapRect.topLeft());
                    m_rect.fX = screenCords.x();
                    m_rect.fY= screenCords.y();
                    m_rect.fWidth= mapRect.width();
                    m_rect.fHeight= mapRect.height();
                    // Change the Video window
                    status = EvoWkVideo_SetOutputWindow(&m_rect);
                    if (OK != status) {
                        WK_ERROR_DBG(("EvoWkVideo_SetOutputWindow failed, status[%d]",
                        status));
                    }
                }
            }
            window->ws_info = 0;
        } else {
            WK_DBG(("window->ws_info is NULL"));
            m_rect.fX = window->x;
            m_rect.fY= window->y;
            m_rect.fWidth= window->width;
            m_rect.fHeight= window->height;

            status = EvoWkVideo_SetOutputWindow(&m_rect);

            if (OK != status) {
                WK_ERROR_DBG(("EvoWkVideo_SetOutputWindow failed, status[%d]",
                    status));
            }

            convertTRecttoNPRect(&m_rect, &npRectangle);

            NPN_InvalidateRect(m_npp, &npRectangle);
        }

    } else {
        WK_ERROR_DBG(("window is NULL"));
    }
    WK_EXIT_DBG();

    return NPERR_NO_ERROR;
}

int16_t EvoVideoWindowInstance::NPP_HandleEvent (void* event)
{
    QEvent *pluginEvent = static_cast<QEvent*>(event);

    WK_ENTRY_DBG();

    if (pluginEvent->type() == QEvent::Paint) {
        QPaintEvent *paintEvent = static_cast<QPaintEvent *>(event);
        QRect rect = paintEvent->rect();
        m_painter->setCompositionMode(QPainter::CompositionMode_Clear);
        WK_DBG(("rect : [%d,%d %dx%d]", rect.x(), rect.y(), rect.width(),
                rect.height()));
        m_painter->fillRect(rect, Qt::transparent);
    }

    WK_EXIT_DBG();

    return true;
}

void EvoVideoWindowInstance::clearAllState()
{
    WK_ENTRY_DBG();

    f_isVideoWindowUsed = false;

    WK_EXIT_DBG();
}

void EvoVideoWindowInstance::convertTRecttoNPRect(EvoTRect *tRect, NPRect *npRect)
{
    WK_ENTRY_DBG();
    WK_DBG(("EvoTRect :[%d %d %d %d] ", tRect->fX, tRect->fY, tRect->fWidth,
                                    tRect->fHeight));

    npRect->left = tRect->fX;
    npRect->top = tRect->fY;
    npRect->right = tRect->fX + tRect->fWidth;
    npRect->bottom = tRect->fY + tRect->fHeight;

    WK_DBG(("NPRect :[%d %d %d %d]", npRect->top, npRect->left, npRect->bottom,
                npRect->right));

    WK_EXIT_DBG();
}

NPError EvoVideoWindowInstance::NPP_NewStream(NPMIMEType type, NPStream *stream,
    NPBool seekable, uint16_t *stype)
{
    return NPERR_NO_ERROR;
}

NPError EvoVideoWindowInstance::NPP_DestroyStream(NPStream* stream, NPReason reason)
{
    return NPERR_NO_ERROR;
}

int32_t EvoVideoWindowInstance::NPP_WriteReady(NPStream *stream)
{
    return true;
}

int32_t EvoVideoWindowInstance::NPP_Write(NPStream *stream, int32_t offset,
        int32_t len, void *buffer)
{
    return true;
}

void EvoVideoWindowInstance::NPP_StreamAsFile(NPStream *stream, const char *fname)
{
}

void EvoVideoWindowInstance::NPP_Print(NPPrint *platformPrint)
{
}

void EvoVideoWindowInstance::NPP_URLNotify(const char *url, NPReason reason,
        void *notifyData)
{
}

NPError EvoVideoWindowInstance::NPP_SetValue(NPNVariable variable, void *value)
{
    return NPERR_NO_ERROR;
}

// ******************Helper Functions Declarations************************
//TODO : COUNTER NEED TO BE ADDED TO KEEP COUNT OF NUMBER OF OBJECTS CREATED &
// NUMBER OF OBJECTS RELEASED

NPObject* NPN_CreateVideoWindowObject(NPP npp, NPClass *npClass)
{
    NPObject* npObj = g_browser->createobject(npp, npClass);
    return npObj;
}

NPObject* NPN_RetainVideoWindowObject(NPObject *npObj)
{
    if (npObj) {
        g_browser->retainobject((NPObject *)npObj);
    }
    return npObj;
}

void NPN_ReleaseVideoWindowObject(NPObject *npObj)
{
    if(npObj)
        g_browser->releaseobject(npObj);
}

void NPN_GetVideoWindowStringIdentifiers(const NPUTF8 **names, int32_t nameCount,
                              NPIdentifier *identifiers)
{
    g_browser->getstringidentifiers(names, nameCount, identifiers);
}

NPError NPN_SetValue(NPP instance,NPPVariable variable, void *value)
{
    return g_browser->setvalue(instance,variable,value);
}

void NPN_InvalidateRect(NPP instance, NPRect* invalidRect)
{
    return g_browser->invalidaterect(instance, invalidRect);
}

// TODO : if scrollabel video Window present

/* set the location of video window if it's position is changed by html App */
/*static void GetVideoBounds(NPP instance, IntRect *viewarea_rect)
    IntRect  rect           = {0},
             viewrect       = {0},
             intersect_rect = {0};

*/

/*
bool getDomObjectProperty(NPP instance,NPObject* domObject,NPVariant *domVariant,char* property)
{
    bool ret;
    NPIdentifier id;

    WK_ENTRY_DBG(("getDomObjectProperty "));

    NPN_GetValue(instance, NPNVWindowNPObject, &domObject);

    if (!domObject)
    {
        WK_DBG(("Invalid Window object"));
        return false;
    }

    WK_DBG(("property : %s\n",property));

    NPVariant document;
    id = NPN_GetStringIdentifier("document");
    ret = NPN_GetProperty(instance, domObject, id, &document);

    WK_DBG(("NPN_GetProperty \"document\" ret:[%d] ",ret));

    NPVariant body;
    id = NPN_GetStringIdentifier("body");
    ret = NPN_GetProperty(instance,NPVARIANT_TO_OBJECT(document), id, &body);
    WK_DBG(("NPN_GetProperty \"body\" ret:[%d] ",ret));

    id = NPN_GetStringIdentifier(property);
    ret = NPN_GetProperty(instance, NPVARIANT_TO_OBJECT(body), id, domVariant);
    WK_DBG(("NPN_GetProperty for property ret  :[%d] ",ret));

    if (ret)
    {
        PrintNPVariant(domVariant);
        WK_DBG((" domVariant type : %d ",domVariant->type));
    }
    WK_EXIT_DBG((" getDomObjectProperty "));
    return ret;
}

bool WK_GetWindowRect(TRect *rect,NPP instance,NPObject* domObject,NPVariant *domVariant,char* property)
{
    char str[MAX_STR_LEN];
    NPObject* window = NULL;
    char *ptr;
    NPBool retVal;

    WK_ENTRY_DBG(("WK_GetWindowRect "));

    strcpy(str,property);
    strcat(str,"Height");

    retVal = getDomObjectProperty(instance,window,domVariant,str);
    rect->fHeight = DOUBLE_TO_INT32(NPVARIANT_TO_DOUBLE(*domVariant));

    ptr = strstr(str,"Height");
    strcpy(ptr,"Width");

    retVal = getDomObjectProperty(instance,window,domVariant,str);
    rect->fWidth = DOUBLE_TO_INT32(NPVARIANT_TO_DOUBLE(*domVariant));

    ptr = strstr(str,"Width");
    strcpy(ptr,"Left");

    retVal = getDomObjectProperty(instance,window,domVariant,str);
    NPVARIANT_TO_DOUBLE(*domVariant);
    rect->fX = DOUBLE_TO_INT32(NPVARIANT_TO_DOUBLE(*domVariant));

    ptr = strstr(str,"Left");
    strcpy(ptr,"Top");

    retVal = getDomObjectProperty(instance,window,domVariant,str);
    rect->fY = DOUBLE_TO_INT32(NPVARIANT_TO_DOUBLE(*domVariant));

    WK_DBG(("WK_GetWindowRect Rect [%d %d %d %d] ",rect->fX,rect->fY,rect->fWidth,rect->fHeight));

    WK_EXIT_DBG(("WK_GetWindowRect "));

    return retVal;
}


bool NPRect_IsRectIn (NPRect *r1, NPRect *r2)
{
    bool  result;

    result = FALSE;
    if (r1 != NULL && r2 != NULL && r1->top >= r2->top
                && r1->bottom <= r2->bottom && r1->left >= r2->left
                            && r1->right <= r2->right)
    {
        result = TRUE;
    }
    return result;
}


void TRect_IntersectRect(TRect *rect1,TRect *rect2,TRect *intersectRect)
{
    int32_t temp;

    intersectRect->fX = max(rect1->fX, rect2->fX);
    intersectRect->fY = max(rect1->fY, rect2->fY);

    temp = min((rect1->fX+rect1->fWidth),(rect2->fX + rect2->fWidth));
    temp =  min(rect1->fY+rect1->fHeight,rect2->fY + rect2->fHeight);

}

static void GetVideoBounds(NPP instance, TRect *viewarea_rect)
{
    NPRect  nrect           = {0},
            nviewrect       = {0},
            nintersect_rect = {0};

    TRect   trect           = {0},
            tviewrect       = {0},
            tintersect_rect = {0};

    NPObject* window = NULL;
    NPVariant domVariant;
    NPBool    RetVal;

    WK_ENTRY_DBG(("GetWindowBounds "));
    //Get the main window rectangle
    WK_DBG(("Client "));
    WK_GetWindowRect(&trect,instance,window,&domVariant,"client");
    ConvertTRecttoNPRect(&trect,&nrect);


    //Get the Scroll window rectangle
    WK_DBG(("Scroll  "));
    WK_GetWindowRect(&tviewrect,instance,window,&domVariant,"scroll");
    ConvertTRecttoNPRect(&tviewrect,&nviewrect);


    if ((0 <= trect.fX) && (0 <= trect.fY))
    {
        if (TRUE == NPRect_IsRectIn(&nviewrect, &nrect))
        {
            viewarea_rect->fX      = trect.fX - tviewrect.fX + WK_PANEL_XPOS;
            viewarea_rect->fY      = trect.fY - tviewrect.fY + WK_PANEL_YPOS;
            viewarea_rect->fWidth  = trect.fWidth;
            viewarea_rect->fHeight = trect.fHeight;
        }
        else
        {
            TRect_IntersectRect(&trect, &tviewrect, &tintersect_rect);
            ConvertTRecttoNPRect(&tintersect_rect, &nintersect_rect);

            if (tintersect_rect.fHeight >= trect.fHeight)
            {
                viewarea_rect->fHeight = tintersect_rect.fHeight;
            }
            else
            {
                if ((tintersect_rect.fHeight + WK_PANEL_YPOS) >= trect.fHeight)
                {
                    viewarea_rect->fHeight = trect.fHeight;
                }
                else
                {
                    viewarea_rect->fHeight = tintersect_rect.fHeight;
                }
            }

            if (tintersect_rect.fWidth >= trect.fWidth)
            {
                viewarea_rect->fWidth = tintersect_rect.fWidth;
            }
            else
            {
                if ((tintersect_rect.fWidth + WK_PANEL_XPOS) >= trect.fWidth)
                {
                    viewarea_rect->fWidth = trect.fWidth;
                }
                else
                {
                    viewarea_rect->fWidth = tintersect_rect.fWidth;
                }
            }

            if (trect.fY > tviewrect.fY)
            {
                viewarea_rect->fY = trect.fY - tviewrect.fY + WK_PANEL_YPOS;
            }
            else
            {
                viewarea_rect->fY = WK_PANEL_YPOS;
            }

            if (trect.fX > tviewrect.fX)
            {
                viewarea_rect->fX = trect.fX - tviewrect.fX + WK_PANEL_XPOS;
            }
            else
            {
                viewarea_rect->fX = WK_PANEL_XPOS;
            }
        }
    }
    WK_DBG(("GetVideoBounds : viewarea_rect [%d %d %d %d] ",
            viewarea_rect->fX,viewarea_rect->fY,viewarea_rect->fWidth,viewarea_rect->fHeight));
}

void ConvertTRecttoNPRect(TRect *trect,NPRect *nprect)
{
    WK_ENTRY_DBG(("ConvertTRecttoNPRect"));

    WK_DBG(("ConvertTRecttoNPRect :TRect [%d %d %d %d]",
                            trect->fX,trect->fY,trect->fWidth,trect->fHeight));

    nprect->left = trect->fX;
    nprect->top = trect->fY;
    nprect->right = trect->fX + trect->fWidth;
    nprect->bottom = trect->fY + trect->fHeight;

    WK_DBG(("ConvertTRecttoNPRect :NPRect [%u %u %u %u]",
                        nprect->right,nprect->left,nprect->bottom,nprect->top));

    WK_EXIT_DBG(("ConvertTRecttoNPRect"));
}
*/

