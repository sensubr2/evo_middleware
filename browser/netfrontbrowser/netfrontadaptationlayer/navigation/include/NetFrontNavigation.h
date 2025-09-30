#ifndef NETFRONT_NAVIGATION_H_
#define NETFRONT_NAVIGATION_H_

/*
  Copyright (c) NDS Limited 2007

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/******************************************************************************\
\******************************************************************************/
/*!
 * \file       MhwNetFrontNavigation.h
 * \brief      TBD
 *
 * \copydoc    Navigation_Main
 * \addtogroup Navigation_Main     Navigation
 * \ingroup    Navigation
 *
 * \brief      TBD
 *
 *
 *    TBD
 *
 * @{
 */
/******************************************************************************\
\******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
//vinod comented missing file#include <MhwEventManager.h>

#ifndef ALTERNATIVE_MEMORY
#define ALTERNATIVE_MEMORY
#endif

#ifndef WEB_ENGINE_NON_BLOCKING_SOCKETS
#define WEB_ENGINE_NON_BLOCKING_SOCKETS
#endif

#include <slim/slim.h>
#include <slim/libwave.h>
#include <slim/wave/wvrsc.h>
#include <slim/libnf.h>

#include <slim/package/libbrow/brwlib.h>

#include <slim/private/libwww.h>
#include <slim/basis/base.h>
#include <eblfocushandler.h>

#include "ezsettings.h"

#define NETFRONT_NAVIGATION_REFUSED_ZONE       0
#define NETFRONT_NAVIGATION_LEFT_AREA          1
#define NETFRONT_NAVIGATION_RIGHT_AREA         2
#define NETFRONT_NAVIGATION_UP_AREA            4
#define NETFRONT_NAVIGATION_DOWN_AREA          8
#define NETFRONT_NAVIGATION_ZONE_ENGLOBANT     16
#define NETFRONT_NAVIGATION_ZONE_ENGLOBEE      32
#define NETFRONT_NAVIGATION_UP_RIGHT_AREA      64
#define NETFRONT_NAVIGATION_UP_LEFT_AREA       128
#define NETFRONT_NAVIGATION_DOWN_RIGHT_AREA    256
#define NETFRONT_NAVIGATION_DOWN_LEFT_AREA     512

/*!
 * \brief TBD
 *
 *    TBD
 */
enum
{
    NETFRONT_NAVIGATION_TYPE_UNKNOWN,
    NETFRONT_NAVIGATION_TYPE_IMG,
    NETFRONT_NAVIGATION_TYPE_PLUGIN,
    NETFRONT_NAVIGATION_TYPE_IFRAME
};

#define INFINITE_LOOP_BREAK                     4096 /* number max of loop */

#define NETFRONT_NAVIGATION_DELTAX              10
#define NETFRONT_NAVIGATION_MARGIN              6


/*!
 * \typedef NetFrontNavigationZone
 *
 *    TBD
 *
 * \brief    TBD
 */

typedef struct netfront_navigation_zone_
{
    slim_int       x;
    slim_int       y;
    slim_int       x1;
    slim_int       y1;
    slim_pix       pix;
    slim_int       type;
    void*          client_data;
    TBrowserPane*  pane;
    slim_bool      target;
    slim_bool      reinit;
}NetFrontNavigationZone;

/*!
 * \typedef NetFrontNavigationWork
 *
 *    TBD
 *
 * \brief    TBD
 */

typedef struct netfront_navigation_work_
{
    NetFrontNavigationZone    up_left;
    NetFrontNavigationZone    up_left1;
    NetFrontNavigationZone    down_left;
    NetFrontNavigationZone    down_left1;
    NetFrontNavigationZone    up_right;
    NetFrontNavigationZone    up_right1;
    NetFrontNavigationZone    down_right;
    NetFrontNavigationZone    down_right1;
}

NetFrontNavigationWork;


/*!
 * \typedef NetFrontNavigationContext
 *
 *    TBD
 *
 * \brief    TBD
 */

typedef struct netfront_navigation_context_
{
    NetFrontNavigationZone  current;
    TPageDepot*             depot;
    NetFrontNavigationZone  candidatL;
    NetFrontNavigationZone  candidatR;
    NetFrontNavigationZone  candidatU;
    NetFrontNavigationZone  candidatD;
    NetFrontNavigationZone  candidatUR;
    NetFrontNavigationZone  candidatUL;
    NetFrontNavigationZone  candidatDL;
    NetFrontNavigationZone  candidatDR;
    NetFrontNavigationZone  outZone;
    slim_pix    excluded_pix;
    slim_int    direction;
    /* for text editor */
    slim_bool   edit_ready;
    slim_bool   first_search;
}

NetFrontNavigationContext;



/*
   CallBack that notifies that no target was found, and no scrolling mouvement were performed in the given direction.
*/
typedef void (*NetFrontNavigationTargetNotFoundProc)(NetFrontNavigationZone*, void*);

/*
   CallBack that notifies that A PLUGIN gained the focus
*/
typedef void (*NetFrontNavigationFocusGained)(NetFrontNavigationZone*, void*);

/*
CallBack that notifies that A PLUGIN lost the focus
*/
typedef void (*NetFrontNavigationFocusLost)(NetFrontNavigationZone*, void*);



/*!
 * \typedef NetFrontNavigationObject
 *
 *    TBD
 *
 * \brief    TBD
 */

typedef struct netfront_navigation_object_
{

    NetFrontNavigationTargetNotFoundProc   pFctTargetNotFound;
    void*                                  pDataTargetNotFound;
    NetFrontNavigationFocusGained          pFctTargetFocusGained;
    void*                                  pDataTargetFocusGained;
    NetFrontNavigationFocusLost            pFctTargetFocusLost;
    void*                                  pDataTargetFocusLost;
    NetFrontNavigationContext              context;
    /* scroll parameters */
    slim_bool   scroll_disable;
    slim_bool   scroll_step;
    slim_int    v_scroll_amount;
    slim_int    h_scroll_amount;
    slim_int    page_scroll_amount;
}

NetFrontNavigationObject;







void
EZBUtil_FocusHandler_Initialize(TFocusHandler *self,
                                TBrowser *in_browser,
                                slim_int in_handler_type);

void
NetFrontNavigation_Reset(void);

void
NetFrontNavigation_Finalize(void);


void
NetFrontNavigationGetZoneFromTarget(TPageEventTarget* in_target, NetFrontNavigationZone* out_zone);

slim_int
NetFrontNavigation_GetTargetType(TFocusHandler *self, TBrowserPane* in_pane, NetFrontNavigationZone* in_zone);

slim_int
NetFrontNavigationGetTypeZone(NetFrontNavigationZone* in_cur, NetFrontNavigationZone* in_cand);



void
NetFrontNavigation_RegisterTargetNotFoundCallBack(NetFrontNavigationTargetNotFoundProc proc, void* in_data);

void
NetFrontNavigation_RegisterTargetFocusGainedCallBack(NetFrontNavigationFocusGained proc, void* in_data);

void
NetFrontNavigation_RegisterTargetFocusLostCallBack(NetFrontNavigationFocusLost proc, void* in_data);


slim_bool
NetFrontNavigation_SetFocus(TFocusHandler *self,
                            TBrowserWindow *in_window, slim_int in_dir, slim_bool in_flag, NetFrontNavigationZone* in_from_target);


slim_pix
NetFrontNavigation_DoMove(TFocusHandler *self,
                          TBrowserWindow *in_window, slim_int in_dir, TBrowserPane **out_pane);

void
NetFrontNavigation_FindNeighbors(TFocusHandler *self, TBrowserPane *in_pane, TRect* in_work, slim_bool scroll_flag);

void
NetFrontNavigationGetFocusBounds(TFocusHandler *self, TBrowserWindow *in_window, TRect* out_rect);

slim_bool
NetFrontNavigation_IsPaneScrollable(TBrowserPane* in_pane);

void
NetFrontNavigation_SetOutZone(slim_int in_x, slim_int in_y, slim_int in_x1, slim_int in_y1, slim_int in_dir);

void
NetFrontNavigation_GetOutZone(NetFrontNavigationZone* out_zone);

void
NetFrontNavigation_RegisterScrollConfig(slim_bool in_scroll_disable, slim_bool in_scroll_step,
                                        slim_int in_v_scroll, slim_int in_h_scroll);

slim_bool
NetFrontNavigation_IsIFrameFocusable(TFocusHandler *self, TBrowserPane* in_pane);

/*void
NetFrontTextEditor_DrawCursor(MhwOpaqueEvent* event);

void
NetFrontTextEditor_SlotChange(MhwOpaqueEvent* event);
*/

extern NetFrontNavigationObject* s_nav;



#endif /*NETFRONT_NAVIGATION_H_*/




/*! @} *//* end of Navigation_Main */

