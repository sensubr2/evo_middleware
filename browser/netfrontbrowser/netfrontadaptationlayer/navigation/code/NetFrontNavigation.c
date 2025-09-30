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
 * \file       NetFrontNavigation.c
 * \brief      TBD
 *
 * \copydoc    Navigation_Main
 * \addtogroup Navigation_Main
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

#include "type.h"

#include "nfengine_intf.h"
#include "nfengine_inc.h"

#include "apitype.h"

#include <slim/libplate.h>
#include <slim/private/libplate.h>
#include <slim/libwww.h>
#include <slim/private/basis/base.h>

#include <slim/private/libcore.h>
#include <slim/private/package/libbrow/brwlibpv.h>

#include "NetFrontNavigation.h"

#include "netappdef.h"


/*!
 * \name Global Variables
 * @{
 */
/*!
*
*           Detailed description
*
* \brief    Global variable
*/
NetFrontNavigationObject* s_nav = NULL;
NetFrontNavigationObject s_nav_object;
/*! @} *//* end of Member Group "Global Variable" */


void NetFrontNavigation_SetZoneFromRect(TRect* in_rect, NetFrontNavigationZone* out_zone);
slim_int NetFrontNavigation_GetYScrollRange(TRect* in_view);
slim_int NetFrontNavigation_GetYMaxScrollRange(TRect* in_view);
slim_int NetFrontNavigation_GetXScrollRange(TRect* in_view);
slim_int NetFrontNavigation_GetXMaxScrollRange(TRect* in_view);
void NetFrontNavigation_ScrollAmont(TRect* in_view,
                                    NetFrontNavigationZone* in_zone,
                                    slim_int in_dir,
                                    slim_int* out_dx,
                                    slim_int* out_dy);
void NetFrontNavigation_ScrollAdjust(TRect* in_view, NetFrontNavigationZone* in_zone, slim_int in_dir, slim_int* out_dx, slim_int* out_dy);
slim_bool NetFrontNavigationIsInView(TRect* in_view, NetFrontNavigationZone* in_zone);
void NetFrontNavigation_SetSearchRect(slim_int in_scroll, TRect* in_rect, slim_int in_dir, TRect* out_rect);
TBrowserPane* NetFrontNavigation_FindNextFrame(TFocusHandler *self, TBrowserWindow *in_window,
        TBrowserPane* in_pane, slim_int in_dir,
        NetFrontNavigationZone* in_zone,
        slim_bool* out_scroll_pane);
void NetFrontNavigation_PaneScrollBy(TFocusHandler *self, TBrowserPane* in_pane, slim_int *in_dx, slim_int *in_dy, TRect* in_out_view);
slim_bool NetFrontNavigation_SearchInPane(TFocusHandler *self,
        TBrowserPane* in_pane,
        TRect* in_search,
        slim_int in_dir,
        slim_bool scroll_flag,
        NetFrontNavigationZone* out_zone);
void NetFrontNavigation_SetFocusOnTarget(TFocusHandler *self, TBrowserWindow *in_window, NetFrontNavigationZone* in_target);
slim_bool NetFrontNavigation_SearchInWindow(TFocusHandler *self,
        TBrowserWindow *in_window,
        slim_int in_dir,
        NetFrontNavigationZone* out_zone);

static slim_bool IsPageScroll(TFocusHandler *self, TBrowserWindow *in_window,
    slim_int in_dir);
static void ScrollPage(TFocusHandler *self, TBrowserWindow *in_window,
    slim_int in_dir, TRect* in_view, TBrowserPane* in_pane);
static void MoveFocus(TFocusHandler *self, TBrowserWindow *in_window,
    slim_int in_dir, TBrowserPane* in_pane);



/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_SetZoneFromRect()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 * \param[in]    in_rect
 *                    TBD
 * \param[out]   out_zone
 *                    TBD
 *
 * \return       Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigation_SetZoneFromRect(TRect* in_rect, NetFrontNavigationZone* out_zone)
{
    out_zone->x  = in_rect->fX;
    out_zone->y  = in_rect->fY;
    out_zone->x1 = in_rect->fX + in_rect->fWidth;
    out_zone->y1 = in_rect->fY + in_rect->fHeight;
}

/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_GetYScrollRange()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 * \param[in]    in_view
 *                    TBD
 *
 * \return       slim_int
 *
 */
/******************************************************************************\
\******************************************************************************/

slim_int NetFrontNavigation_GetYScrollRange(TRect* in_view)
{
    slim_int                   dy = 0;

    if (s_nav->scroll_step == 0)
    {
        /* scroll unit is pixel */
        dy = s_nav->v_scroll_amount;
    }
    else
    {
        dy = in_view->fHeight * s_nav->v_scroll_amount / 100;
    }

    return dy;
}

/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_GetYMaxScrollRange()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 * \param[in]    in_view
 *                    TBD
 *
 * \return       slim_int
 *
 */
/******************************************************************************\
\******************************************************************************/

slim_int NetFrontNavigation_GetYMaxScrollRange(TRect* in_view)
{
    slim_int dy = 0;

    dy = 2 * NetFrontNavigation_GetYScrollRange(in_view);

    return dy;
}

/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_GetXScrollRange()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 * \param[in]    in_view
 *                    TBD
 *
 * \return       slim_int
 *
 */
/******************************************************************************\
\******************************************************************************/

slim_int NetFrontNavigation_GetXScrollRange(TRect* in_view)
{
    slim_int                   dx = 0;

    if (s_nav->scroll_step == 0)
    {
        /* scroll unit is pixel */
        dx = s_nav->h_scroll_amount;
    }
    else
    {
        dx = in_view->fWidth * s_nav->h_scroll_amount / 100;
    }

    return dx;
}

/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_GetXMaxScrollRange()
 */
/*!
 *    TBD
 *
 * \brief    TBD
 *
 * \param[in]    in_view
 *                    TBD
 *
 * \return       slim_int
 *
 */
/******************************************************************************\
\******************************************************************************/

slim_int NetFrontNavigation_GetXMaxScrollRange(TRect* in_view)
{
    slim_int dx = 0;

    dx = 2 * NetFrontNavigation_GetXScrollRange(in_view);

    return dx;
}

/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_ScrollAmont()
 */
/*!
 *    This function set the scroll amont for the target to be visible, in the given direction.\n
 *    The scroll amont may be different for the usual range if more scroll
 *    is necessary to make the target visible.
 *
 * \brief    Set the scroll amount in the given direction
 *
 * \param[in]    in_view
 *                    view rectangle (scroll range is got from a percentage of the view rectangle dimension)
 * \param[in]    in_dir
 *                    direction of the key pressed
 * \param[out]   out_dx
 *                    resulting horizontal scroll amont
 * \param[out]   out_dy
 *                    resulting vertical scroll amont
 *
 * \return       Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigation_ScrollAmont(TRect* in_view,
                                    NetFrontNavigationZone* in_zone,
                                    slim_int in_dir,
                                    slim_int* out_dx,
                                    slim_int* out_dy)
{
    slim_int dx = 0;
    slim_int dy = 0;
    slim_int max_dx = 0;
    slim_int max_dy = 0;

    *out_dx = 0;
    *out_dy = 0;

    dx = NetFrontNavigation_GetXScrollRange(in_view);
    dy = NetFrontNavigation_GetYScrollRange(in_view);

    max_dx = NetFrontNavigation_GetXMaxScrollRange(in_view);
    max_dy = NetFrontNavigation_GetYMaxScrollRange(in_view);


    switch (in_dir)
    {

        case SLIM_RIGHT:

            if (in_zone->x1 + NETFRONT_NAVIGATION_MARGIN > in_view->fX + in_view->fWidth)
            {
                *out_dx = dx;

                if (in_zone->x1 + NETFRONT_NAVIGATION_MARGIN > in_view->fX + in_view->fWidth + dx)
                {
                    *out_dx = (in_zone->x1 + NETFRONT_NAVIGATION_MARGIN) - (in_view->fX + in_view->fWidth);

                    if (in_zone->x1 - in_zone->x > in_view->fWidth)
                    {
                        /* target too large for viewport */
                        *out_dx = in_zone->x - (in_view->fX + NETFRONT_NAVIGATION_MARGIN);
                    }
                }

                if (*out_dx > max_dx)
                {
                    *out_dx = max_dx;
                }

            }

            break;

        case SLIM_LEFT:

            if (in_zone->x - NETFRONT_NAVIGATION_MARGIN < in_view->fX)
            {
                *out_dx = -dx;

                if (in_zone->x - NETFRONT_NAVIGATION_MARGIN < in_view->fX - dx)
                {
                    *out_dx = (in_zone->x - NETFRONT_NAVIGATION_MARGIN) - in_view->fX;

                    if (in_zone->x1 - in_zone->x > in_view->fWidth)
                    {
                        /* target too large for viewport */
                        *out_dx = in_zone->x1 - (in_view->fX + in_view->fWidth - NETFRONT_NAVIGATION_MARGIN);
                    }
                }

                if (-(*out_dx) > max_dx)
                {
                    *out_dx = - max_dx;
                }

            }

            break;

        case SLIM_DOWN:

            if (in_zone->y1 + NETFRONT_NAVIGATION_MARGIN > in_view->fY + in_view->fHeight)
            {
                *out_dy = dy;

                if (in_zone->y1 + NETFRONT_NAVIGATION_MARGIN > in_view->fY + in_view->fHeight + dy)
                {
                    *out_dy = (in_zone->y1 + NETFRONT_NAVIGATION_MARGIN) - (in_view->fY + in_view->fHeight);

                    if (in_zone->y1 - in_zone->y > in_view->fHeight)
                    {
                        /* target too large for viewport */
                        *out_dy = in_zone->y - (in_view->fY + NETFRONT_NAVIGATION_MARGIN);
                    }
                }

                if (*out_dy > max_dy)
                {
                    *out_dy = max_dy;
                }
            }

            break;

        case SLIM_UP:

            if (in_zone->y - NETFRONT_NAVIGATION_MARGIN < in_view->fY)
            {
                *out_dy = -dy;

                if (in_zone->y - NETFRONT_NAVIGATION_MARGIN < in_view->fY - dy)
                {
                    *out_dy = (in_zone->y - NETFRONT_NAVIGATION_MARGIN) - in_view->fY;

                    if (in_zone->y1 - in_zone->y > in_view->fHeight)
                    {
                        /* target too large for viewport */
                        *out_dy = in_zone->y1 - (in_view->fY + in_view->fHeight - NETFRONT_NAVIGATION_MARGIN);
                    }
                }

                if (-(*out_dy) > max_dy)
                {
                    *out_dy = - max_dy;
                }

            }

            break;

        default:
            break;

    }
}

/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_ScrollAdjust()
 */
/*!
 *    This function check if the target is entirely visible in the direstion of the scroll
 *    and adjust the scroll in order to do so.\n
 *
 * \brief    Ensure that the target will be entirely visible
 *
 * \param[in]    in_view
 *                    view rectangle (scroll range is got from a percentage of the view rectangle dimension)
 * \param[in]    in_dir
 *                    direction of the key pressed
 * \param[out]   out_dx
 *                    resulting horizontal scroll amont
 * \param[out]   out_dy
 *                    resulting vertical scroll amont
 *
 * \return       Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigation_ScrollAdjust(TRect* in_view, NetFrontNavigationZone* in_zone, slim_int in_dir, slim_int* out_dx, slim_int* out_dy)
{
    TRect    target;

    *out_dx = 0;
    *out_dy = 0;
    TRect_SetXYWH(&target, in_zone->x, in_zone->y, in_zone->x1 - in_zone->x, in_zone->y1 - in_zone->y);


    if (!TRect_IsRectIn(in_view, &target))
    {
        /* target is not included in self : the scroll must be adjust */

        if (in_dir == SLIM_UP || in_dir == SLIM_DOWN)
        {
            /* scroll is already done in vertical direction : adjust in horizontal */
            if ((in_zone->x - NETFRONT_NAVIGATION_MARGIN) < in_view->fX)
            {
                /* left side out of view : adjust left */
                *out_dx = - (in_view->fX - (in_zone->x - NETFRONT_NAVIGATION_MARGIN));
            }
            else if ((in_zone->x1 + NETFRONT_NAVIGATION_MARGIN) >  in_view->fX + in_view->fWidth)
            {
                /* right side out */
                if ((in_zone->x1 - in_zone->x) < in_view->fWidth)
                {
                    /* target width smaller than view width : adjust right */
                    *out_dx = (in_zone->x1 + NETFRONT_NAVIGATION_MARGIN) - (in_view->fX + in_view->fWidth);
                }
                else
                {
                    /* target width larger than view width : adjust left */
                    *out_dx = in_zone->x - NETFRONT_NAVIGATION_MARGIN - in_view->fX;
                }
            }
        }
        else
        {

            if ((in_zone->y - NETFRONT_NAVIGATION_MARGIN) < in_view->fY)
            {
                *out_dy = - (in_view->fY - (in_zone->y - NETFRONT_NAVIGATION_MARGIN));
            }
            else if ((in_zone->y1 + NETFRONT_NAVIGATION_MARGIN) >  in_view->fY + in_view->fHeight)
            {
                if ((in_zone->y1 - in_zone->y) < in_view->fHeight)
                {
                    *out_dy = (in_zone->y1 + NETFRONT_NAVIGATION_MARGIN) - (in_view->fY + in_view->fHeight);
                }
                else
                {
                    *out_dy = in_zone->y - NETFRONT_NAVIGATION_MARGIN - in_view->fY;
                }
            }

        }
    }
}

/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigationIsInView()
 */
/*!
 *    This function tells if a target zone is in view
 *
 * \brief    This function tells if a target zone is in view
 *
 * \param[in]   in_view
 *                    view rectangle
 * \param[in]   in_zone
 *                    target zone
 *
 * \retval   slim_true
 *             if the zone is wholly in the view rectangle
 * \retval   slim_false
 *             otherwise
 *
 */
/******************************************************************************\
\******************************************************************************/

slim_bool NetFrontNavigationIsInView(TRect* in_view, NetFrontNavigationZone* in_zone)
{
    TRect zone, r;

    zone.fX = in_zone->x;
    zone.fY = in_zone->y;
    zone.fWidth = in_zone->x1 - in_zone->x;
    zone.fHeight = in_zone->y1 - in_zone->y;

    TRect_Inset(&zone, NETFRONT_NAVIGATION_MARGIN, NETFRONT_NAVIGATION_MARGIN);

    if (TRect_IntersectRect(in_view, &zone, &r))
    {
        if (TRect_IsEqual(&zone, &r))
        {
            return slim_true;
        }
        else
        {
            return slim_false;
        }
    }
    else
    {
        return slim_false;
    }
}


/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_SetSearchRect()
 */
/*!
 *    This function set the rectangle in which the search will be performed.
 *
 * \brief    Set the rectangle in which the search will be performed.
 *
 * \param[in]    in_rect
 *                    view rectangle
 * \param[in]    in_dir
 *                    direction of the key pressed
 * \param[out]   out_rect
 *                    resulting search rectangle
 *
 * \return       Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigation_SetSearchRect(slim_int in_scroll, TRect* in_rect, slim_int in_dir, TRect* out_rect)
{
    TRect_SetRect(out_rect, in_rect);

    if (!in_scroll)
        return;

    switch (in_dir)
    {

        case SLIM_RIGHT:
            out_rect->fWidth += NetFrontNavigation_GetXScrollRange(in_rect);
            break;

        case SLIM_LEFT:
            out_rect->fX -= NetFrontNavigation_GetXScrollRange(in_rect);
            out_rect->fWidth += NetFrontNavigation_GetXScrollRange(in_rect);
            break;

        case SLIM_UP:
            out_rect->fY -= NetFrontNavigation_GetYScrollRange(in_rect);
            out_rect->fHeight += NetFrontNavigation_GetYScrollRange(in_rect);
            break;

        case SLIM_DOWN:
            out_rect->fHeight += NetFrontNavigation_GetYScrollRange(in_rect);
            break;
    }
}

/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_FindNextFrame()
 */
/*!
 *    This function search the next frame (pane), given the current focused pane \a
 *    in_pane. The coord origin is \n
 *    the top left corner of the browser window.
 *
 * \brief    This function search the next frame / pane
 *
 * \param[in]   self
 *                    Focus Handler instance
 * \param[in]   in_window
 *                    Browser window
 * \param[in]   in_pane
 *                    Current focused pane
 * \param[in]   in_dir
 *                    direction of the key pressed
 * \param[in]   in_zone
 *                    current focused target
 * \param[out]  out_scrool_pane
 *                    scrolling state of the found pane.
 *                    TRUE only if found pane is parent pane.
 *
 * \return      pane found. slim_nil if no pane found.
 *
 */
/******************************************************************************\
\******************************************************************************/

TBrowserPane* NetFrontNavigation_FindNextFrame(TFocusHandler *self, TBrowserWindow *in_window, TBrowserPane* in_pane, slim_int in_dir, NetFrontNavigationZone* in_zone, slim_bool* out_scroll_pane)
{
    TBrowserPane*              cand_pane;
    TBrowserPane*              pane;
    TBrowserPane*              start_pane;
    TPageDepot*                depot;
    TAWSPane                   aws_pane;
    slim_pix                   pix;
    slim_int                   nb_pane, nb_pix;
    NetFrontNavigationZone     zone_pane, zone_cand;
    TRect                      rect_pane, rect_cur;
    slim_int                   type;
    NetFrontNavigationContext* context;

    context = &(s_nav->context);

    pane = slim_nil;
    start_pane = slim_nil;
    memset(&zone_cand, 0, sizeof(NetFrontNavigationZone));

    if (in_pane->fPaneFlag & (SLIM_PANE_IFRAMEROOT))
    {
        /* in_pane is an IFrame */

        pane = TBrowser_WindowSearchNextSplitFrame(self->fBrowser, in_window, in_pane);

        if (pane)
        {
            return pane;
        }
        else
        {
            pane = TBrowser_WindowSearchParentFrame(self->fBrowser, in_window, in_pane);
            *out_scroll_pane = NetFrontNavigation_IsPaneScrollable(pane);
            return pane;
        }
    }

    pane = TBrowserWindow_RootPane(in_window);

    if ((in_zone->x1 - in_zone->x == 0) || (in_zone->y1 - in_zone->y == 0))
    {
        cand_pane = in_pane;
    }
    else
    {
        cand_pane = slim_nil;
    }

    for (nb_pane = 1; nb_pane < in_window->fPanes; nb_pane++)
    {
        /*
        pane = TBrowser_WindowSearchNextSplitFrame(self->fBrowser, in_window, pane);
        */

        pane = TBrowser_WindowSearchNextFrame(self->fBrowser, in_window, pane);

        if (pane == slim_nil)
        {
            break;
        }

        if (nb_pane == 1)
        {
            start_pane = pane;
        }
        else
        {
            if (pane == start_pane)
            {
                break;
            }
        }

        if (pane == in_pane)
        {
            continue;
        }

        depot = &(pane->fPageDepot);

        nb_pix = 0;

        /* focus target */
        pix = TPageDepot_FirstChild(depot, depot->fEventTargetList);
        /* TPageDepot_FirstChild is not null in 3.5 ?
                if (pix != slim_nil)
                {
             pix = TPageDepot_NextItem(depot, pix);
                }
        */
        if (pix == slim_pix_nil)
        {
            /* scrolling */
            if (!NetFrontNavigation_IsPaneScrollable(pane))
            {
                continue;
            }
        }

        if (context->current.pix == slim_nil)
        {
            /* target not found yet : first foccussable pane is ok */
            context->current.x = 0;
            context->current.y = 0;
            context->current.x1 = 0;
            context->current.y1 = 0;
            /* flag for not updating coords afterwards */
            context->current.reinit = slim_true;
            return pane;
        }

        aws_pane = TBrowserPane_AWSPane(pane);

        TPWSPane_GetViewRect(aws_pane, &rect_pane);

        if (rect_pane.fWidth == 0 || rect_pane.fHeight == 0)
        {
            continue;
        }

        NetFrontNavigation_SetZoneFromRect(&rect_pane, &zone_pane);

        type = NetFrontNavigationGetTypeZone(in_zone, &zone_pane);

        switch (in_dir)
        {

            case SLIM_RIGHT:

                if (type != NETFRONT_NAVIGATION_RIGHT_AREA)
                {
                    continue;
                }

                rect_cur.fX = rect_pane.fX;

                rect_cur.fY = in_zone->y;
                rect_cur.fWidth = rect_pane.fWidth;
                rect_cur.fHeight = in_zone->y1 - in_zone->y;

                if (TRect_IntersectRect(&rect_pane, &rect_cur, &rect_cur))
                {
                    if (cand_pane == slim_nil)
                    {
                        cand_pane = pane;
                        zone_cand = zone_pane;
                    }
                    else
                    {
                        if (zone_pane.x < zone_cand.x)
                        {
                            cand_pane = pane;
                            zone_cand = zone_pane;
                        }
                    }

                    break;
                }

                else if (in_zone->x == in_zone->x1 && in_zone->y == in_zone->y1)
                {
                    /* fake zone for first search : first pane ok */
                    cand_pane = pane;
                    return cand_pane;
                }

                else
                {
                    continue;
                }


            case SLIM_LEFT:

                if (type != NETFRONT_NAVIGATION_LEFT_AREA)
                {
                    continue;
                }

                rect_cur.fX = rect_pane.fX;

                rect_cur.fY = in_zone->y;
                rect_cur.fWidth = rect_pane.fWidth;
                rect_cur.fHeight = in_zone->y1 - in_zone->y;

                if (TRect_IntersectRect(&rect_pane, &rect_cur, &rect_cur))
                {
                    if (cand_pane == slim_nil)
                    {
                        cand_pane = pane;
                        zone_cand = zone_pane;
                    }
                    else
                    {
                        if (zone_pane.x1 > zone_cand.x1)
                        {
                            cand_pane = pane;
                            zone_cand = zone_pane;
                        }
                    }
                }

                continue;


            case SLIM_UP:

                if (type != NETFRONT_NAVIGATION_UP_AREA)
                {
                    continue;
                }

                rect_cur.fX = in_zone->x;

                rect_cur.fY = rect_pane.fY;
                rect_cur.fWidth = in_zone->x1 - in_zone->x;
                rect_cur.fHeight = rect_pane.fHeight;

                if (TRect_IntersectRect(&rect_pane, &rect_cur, &rect_cur))
                {
                    if (cand_pane == slim_nil)
                    {
                        cand_pane = pane;
                        zone_cand = zone_pane;
                    }
                    else
                    {
                        if (zone_pane.y1 > zone_cand.y1)
                        {
                            cand_pane = pane;
                            zone_cand = zone_pane;
                        }
                    }
                }

                continue;

            case SLIM_DOWN:

                if (type != NETFRONT_NAVIGATION_DOWN_AREA)
                {
                    continue;
                }

                rect_cur.fX = in_zone->x;

                rect_cur.fY = rect_pane.fY;
                rect_cur.fWidth = in_zone->x1 - in_zone->x;
                rect_cur.fHeight = rect_pane.fHeight;

                if (TRect_IntersectRect(&rect_pane, &rect_cur, &rect_cur))
                {
                    if (cand_pane == slim_nil)
                    {
                        cand_pane = pane;
                        zone_cand = zone_pane;
                    }
                    else
                    {
                        if (zone_pane.y < zone_cand.y)
                        {
                            cand_pane = pane;
                            zone_cand = zone_pane;
                        }
                    }

                    break;
                }
                else
                {
                    continue;
                }

            default :

                continue;
        }


    }

    if (cand_pane == slim_nil)
    {
        /* search for parent */
        pane = in_pane;

        while (pane)
        {
            pane = TBrowser_WindowSearchParentFrame(self->fBrowser, in_window, pane);

            if (pane && !(pane->fPaneFlag & (SLIM_PANE_IFRAMEROOT)))
            {
                cand_pane = pane;
                *out_scroll_pane = slim_true;
                break;
            }
        }

    }

    return cand_pane;
}

/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_PaneScrollBy()
 */
/*!
 *    This function realize the scrolling of the pane by in_dx in the horizontal direction and in_dy in the vertical direction.
 *       The rectangle in_view (part of the document viewable on the screen) is updated.
 *
 * \brief    scroll the pane by in_dx and in_dy
 *
 * \param[in] self : Focus Handler instance
 * \param[in] in_pane : Pane to be scrolled
 * \param[in] in_dx : horizontal scroll amount in pixel
 * \param[in] in_dy : vertical scroll amount in pixel
 * \param[in_out] in_out_view : viewport, to be updated after the scroll
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigation_PaneScrollBy(TFocusHandler *self, TBrowserPane* in_pane, slim_int *in_dx, slim_int *in_dy, TRect* in_out_view)
{
    TPageLayout*               layout;
    TBrowserPane*              pane;

    if (s_nav->scroll_disable)
    {
        *in_dx = 0;
        *in_dy = 0;
        return;
    }

    layout = &(in_pane->fPageLayout);

    if (in_out_view->fHeight < layout->fViewPortHeight || in_out_view->fWidth < layout->fViewPortWidth)
    {
        if (((*in_dx < 0) && (in_out_view->fX + in_out_view->fWidth == layout->fViewPortWidth))
                || ((*in_dx > 0) && (in_out_view->fX + layout->fViewPortWidth == layout->fDocumentWidth))
                || ((*in_dy < 0) && (in_out_view->fY + in_out_view->fHeight == layout->fViewPortHeight))
                || ((*in_dy > 0) && (in_out_view->fY + layout->fViewPortHeight == layout->fDocumentHeight)))
        {
            /* cannot scroll any further : search parent*/
            pane = in_pane;

            while (pane)
            {
                pane = TBrowser_WindowSearchParentFrame(self->fBrowser, TBrowserPane_BrowserWindow(pane), pane);

                if (pane && !(pane->fPaneFlag & (SLIM_PANE_IFRAMEROOT)))
                {
                    break;
                }
            }

            if (pane && pane != in_pane)
            {
                TBrowserWindow_SetFocusX(TBrowserPane_BrowserWindow(pane), pane, slim_nil, 0, 0, SLIM_FLAG_NONE);
                TBrowser_PaneScrollBy(self->fBrowser, pane, *in_dx, *in_dy);
            }
            else
            {
                *in_dx = 0;
                *in_dy = 0;
            }

            return;
        }
    }


    if (((*in_dx > 0) && (in_out_view->fX + in_out_view->fWidth >= layout->fDocumentWidth))
            || ((*in_dx < 0) && (in_out_view->fX <= 0))
            || ((*in_dy > 0) && (in_out_view->fY + in_out_view->fHeight >= layout->fDocumentHeight))
            || ((*in_dy < 0) && (in_out_view->fY <= 0)))
    {
        /* no need to scroll */
        *in_dx = 0;
        *in_dy = 0;
        return;
    }

    if (*in_dx != 0 || *in_dy != 0)
    {
        TBrowser_PaneScrollBy(self->fBrowser, in_pane, *in_dx, *in_dy);
        TBrowserPane_WindowViewRect(in_pane, in_out_view);
        TRect_Offset(in_out_view, layout->fDisplayLeft, layout->fDisplayTop);
    }

}

/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_SearchInPane()
 */
/*!
 *    This function search the next focus target in the specified pane. The current focused target is reigstered in the \a context structure
 *
 *
 * \brief    This function search the next focus target in the specified pane
 *
 * \param[in] self : Focus Handler instance
 * \param[in] in_pane : Browser pane in which the search is performed
 * \param[in] in_search : Rectangle (part of the pane) in which the search is performed. equals to \a in_view or \a in_view + scroll margin
 * \param[in] in_view : Rectangle part of the pane that is visible
 * \param[in] in_dir : direction of the key pressed
 * \param[in] scroll_flag : flag that indicates if the pane can be scrolled
 *    \li slim_true : can be scrolled
 *    \li slim_false : cannot be scrolled
 * \param[out] out_zone : target zone result of the search
 *
 * \return slim_bool
 * \retval slim_true : target found and/or scroll performed
 * \retval slim_false : no target found and no scroll performed
 *
 */
/******************************************************************************\
\******************************************************************************/

slim_bool NetFrontNavigation_SearchInPane(TFocusHandler *self,
        TBrowserPane* in_pane,
        TRect* in_search,
        slim_int in_dir,
        slim_bool scroll_flag,
        NetFrontNavigationZone* out_zone)
{

    NetFrontNavigationContext* context;

    context = &(s_nav->context);

    NetFrontNavigation_FindNeighbors(self, in_pane, in_search, scroll_flag);

    switch (in_dir)
    {
        case SLIM_RIGHT:
            memcpy(out_zone, &context->candidatR, sizeof(NetFrontNavigationZone));
            break;

        case SLIM_LEFT:
            memcpy(out_zone, &context->candidatL, sizeof(NetFrontNavigationZone));
            break;

        case SLIM_UP:
            memcpy(out_zone, &context->candidatU, sizeof(NetFrontNavigationZone));
            break;

        case SLIM_DOWN:
            memcpy(out_zone, &context->candidatD, sizeof(NetFrontNavigationZone));
            break;
    }

    if (out_zone->pix != slim_pix_nil)
    {
        return slim_true;
    }
    else
    {
        return slim_false;
    }


}


slim_bool NetFrontNavigation_SearchInWindow(TFocusHandler *self,
        TBrowserWindow *in_window,
        slim_int in_dir,
        NetFrontNavigationZone* out_zone)
{
    TBrowserPane*              pane;
    TPageLayout*               layout;
    TRect                      view_r;

    NetFrontNavigationContext* context;
    context = &(s_nav->context);

    pane = TBrowserWindow_RootPane(in_window);

    if (pane == slim_nil)
    {
        return slim_false;
    }

    layout = &(pane->fPageLayout);
    TBrowserPane_WindowViewRect(pane, &view_r);
    TRect_Offset(&view_r, layout->fDisplayLeft, layout->fDisplayTop);

    NetFrontNavigation_FindNeighbors(self, pane, &view_r, slim_false);

    switch (in_dir)
    {
        case SLIM_RIGHT:
            memcpy(out_zone, &context->candidatR, sizeof(NetFrontNavigationZone));
            break;

        case SLIM_LEFT:
            memcpy(out_zone, &context->candidatL, sizeof(NetFrontNavigationZone));
            break;

        case SLIM_UP:
            memcpy(out_zone, &context->candidatU, sizeof(NetFrontNavigationZone));
            break;

        case SLIM_DOWN:
            memcpy(out_zone, &context->candidatD, sizeof(NetFrontNavigationZone));
            break;
    }

    if (out_zone->pix != slim_pix_nil)
    {
        return slim_true;
    }
    else
    {
        return slim_false;
    }
}







/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_SetFocusOnTarget()
 */
/*!
 *    This function set the focus on the target \a in_target. It updates the context current target.
 *
 * \brief    Single line abstract about the function
 *
 * \param[in] self : Focus Handler instance
 * \param[in] in_window : Browser window
 * \param[in] in_target : Target to be focused
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigation_SetFocusOnTarget(TFocusHandler *self, TBrowserWindow *in_window, NetFrontNavigationZone* in_target)
{
    NetFrontNavigationContext* context;

    /* avoiding compilation warning */
    self = self;

    context = &(s_nav->context);

    memcpy(&context->current, in_target, sizeof(NetFrontNavigationZone));

    if (in_window != slim_nil && in_target->pane != slim_nil)
    {
        /* text editor */
        context->edit_ready = slim_true;

        TBrowserWindow_SetFocusX(in_window, in_target->pane, in_target->pix, 0, 0, SLIM_FLAG_NONE);
    }
}

static void ScrollPage(TFocusHandler *self, TBrowserWindow *in_window, slim_int in_dir, TRect* in_view, TBrowserPane* in_pane)
{
    slim_int dx = 0, dy = 0;
    slim_bool viewable = slim_false;
    TPageDepot *depot;
    TPageFocusTarget *focus_target;
    TRect tr = {0};
    TRect out_r = {0};
    slim_pix new_foucs = slim_nil;
    TPageLayout* layout;

    if (s_nav->scroll_step == 0)
    {
        /* scroll unit is pixel */
        dy = s_nav->page_scroll_amount;
    }
    else
    {
        if (in_dir == SLIM_DOWN)
        {
            dy = in_view->fHeight * s_nav->page_scroll_amount / 100;
        }
        else
        {
            dy = - (in_view->fHeight * s_nav->page_scroll_amount / 100);
        }
    }

    /* Scroll the page by 80% based on the direction */
    NetFrontNavigation_PaneScrollBy(self, in_pane, &dx, &dy, in_view);

    /* If the currently focussed item is not viewable after scrolling, change
       focus to the first target in the page at location (50, 50) in the new
       page view (after scroll) */
    depot = TBrowserPane_PageDepot(in_pane);
    focus_target = TPageDepot_LocateItem(depot, in_pane->fFocusedEventTarget);
    viewable = TPageDepot_IsFocusTargetViewable(depot, in_pane->fFocusedEventTarget, focus_target, 50, 50, &tr);
    TPageDepot_UnlocateItem(depot, in_pane->fFocusedEventTarget);
    if (viewable == slim_false)
    {
        /* Current focus element is not viewable
           Set focus on new Target on the current view rect */
        layout = &(in_pane->fPageLayout);
        TBrowserPane_WindowViewRect(in_pane, &tr);
        TRect_Offset(&tr, layout->fDisplayLeft, layout->fDisplayTop);
        tr.fX += 50;
        tr.fY += 50;
        new_foucs = TPageDepot_FindNeighborEventTargetX(depot, slim_nil, SLIM_EVT_NEXT,
            0, 0, &tr, &viewable, &out_r);
        TBrowserWindow_SetFocusX(in_window, in_pane, new_foucs, 0, 0, SLIM_FLAG_NONE);
    }
}

static slim_bool IsPageScroll(TFocusHandler *self, TBrowserWindow *in_window, slim_int in_dir)
{
    slim_bool is_scroll_by_page = slim_false;
    slim_int cur_scroll_value = 0;
    slim_int max_page_scroll_value = 0;
    TBrowserLibWindow *libwindow = slim_nil;
    TBrowserLib* browser_lib = slim_nil;

    if ((in_dir == SLIM_DOWN) || (in_dir == SLIM_UP))
    {
        switch (self->fBasicScrollUnit[SLIM_NF_BRFOCUS_COORDINATE_Y])
        {
            case SLIM_NF_BRFOCUS_SCROLL_UNIT_PIXEL:
                cur_scroll_value = self->fBasicScrollAmount[SLIM_NF_BRFOCUS_COORDINATE_Y];
                break;
            default:
                break;
        }

        if (cur_scroll_value > 0)
        {
            browser_lib = NF_ENGINE_API_Front_getBrowserLib(nfc.engine_instance.appEzFront);
            libwindow = TBrowserLib_FindLibWindow(browser_lib, in_window);
            max_page_scroll_value = TBrowserLibWindow_PropertyMovePageHScroll(libwindow);

            /* NetFront does not send the key to the navigation module. Based
               on the scroll values set for page scrolling, descision has to be
               taken whether it is a page navigation or link navigation */
            if (cur_scroll_value == max_page_scroll_value)
            {
                /* Scrolling has been issued for page scrollin via page up or
                   page down keys */
                is_scroll_by_page = slim_true;
            }
        }
    }
    return is_scroll_by_page;
}


static void MoveFocus(TFocusHandler *self, TBrowserWindow *in_window, slim_int in_dir, TBrowserPane* in_pane)
{
    slim_pix target;
    slim_int dir = SLIM_EVT_PREV;
    TFocusMoveInfo info;
    TFocusMoveInfo outinfo;
    slim_pix prev = slim_pix_nil;
    TBrowserLib* browser_lib = slim_nil;

    if (in_dir == SLIM_DOWN)
    {
        dir = SLIM_EVT_NEXT;
    }
    else if (in_dir == SLIM_UP)
    {
        dir = SLIM_EVT_PREV;
    }

    browser_lib = NF_ENGINE_API_Front_getBrowserLib(nfc.engine_instance.appEzFront);
    TBrowser_FocusMoveInfo(TBrowserLib_Browser(browser_lib), in_pane->fBrowserWindow, &info, 0, 0);

    target = TFocusMoveInfo_FocusTarget(&info,dir);
    while (target != slim_pix_nil){
        prev = target;
        TBrowser_FocusMoveInfoByTarget(TBrowserLib_Browser(browser_lib), in_pane->fBrowserWindow, &outinfo, target, 0, 0);
        target = TFocusMoveInfo_FocusTarget(&outinfo,dir);
    }

    if (prev){
        TBrowser_SetFocus(TBrowserLib_Browser(browser_lib), in_pane->fBrowserWindow, in_pane, prev, 0, 0);
    }
}

/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_DoMove()
 */
/*!
 *    This function is called by NetFront Core whenever a focus movement occurs.
 *    It computes the next focus target and gives the focus to it if necessary.
 *
 * \brief    This function is called whenever a focus movement occurs
 *
 * \param[in]  self : Focus Handler instance
 * \param[in]  in_window : Browser window
 * \param[in]  in_dir : direction of the key pressed
 * \param[out] out_pane : not used - for compatibility
 *
 * \return slim_pix : slim_pix of the next focused target. may be null (slim_pix_nil)
 *
 */
/******************************************************************************\
\******************************************************************************/

slim_pix NetFrontNavigation_DoMove(TFocusHandler *self, TBrowserWindow *in_window, slim_int in_dir, TBrowserPane **out_pane)
{
    TBrowserPane*              pane;
    TBrowserPane*              next_pane;
    NetFrontNavigationZone     next_zone, p_zone, cur_zone;
    TPageDepot                 *depot, *next_depot;
    TPageEventTarget*          evt;
    NetFrontNavigationContext* context;
    TPageLayout*               layout;
    TPageLayout*               next_layout;
    TRect                      view_r, next_view_r, work_r;
    TRect                      p_rect;
    TAWSPane                   aws_pane;
    slim_bool                  scroll_pane,  found;
    slim_int                   dx, dy;
    TRect                      rect_zone, rect_current, r;

    /* avoiding compilation warning */
    out_pane = out_pane;

    context = &(s_nav->context);
    found = slim_false;
    scroll_pane = slim_true;
    dx = dy = 0;

    pane = TBrowserWindow_FocusedPane(in_window);

    if (pane == slim_nil || !TBrowserPane_IsStarted(pane))
    {
        /* page not ready yet */
        return slim_pix_nil;
    }


    aws_pane = TBrowserPane_AWSPane(pane);
    TPWSPane_GetViewRect(aws_pane, &p_rect);

    NetFrontNavigation_SetZoneFromRect(&p_rect, &p_zone);

    depot = &(pane->fPageDepot);

    layout = &(pane->fPageLayout);
    TBrowserPane_WindowViewRect(pane, &view_r);
    TRect_Offset(&view_r, layout->fDisplayLeft, layout->fDisplayTop);

    /* scrollable pane ? */
    scroll_pane = NetFrontNavigation_IsPaneScrollable(pane);

    NetFrontNavigation_SetSearchRect(scroll_pane, &view_r, in_dir, &work_r);

    if (pane->fFocusedEventTarget != slim_pix_nil)
    {
        evt = TPageDepot_LocateItem(depot, pane->fFocusedEventTarget);
        NetFrontNavigationGetZoneFromTarget(evt, &cur_zone);
        TRect_SetRect(&rect_current, &(evt->fBoundRect));

        if (NetFrontNavigationIsInView(&view_r, &cur_zone))
        {
            context->current.pix = pane->fFocusedEventTarget;
            NetFrontNavigationGetZoneFromTarget(evt, &(context->current));
            context->current.pane = pane;
            context->current.type = NetFrontNavigation_GetTargetType(self, pane, &context->current);
        }

        TPageDepot_UnlocateItem(depot, pane->fFocusedEventTarget);
    }

    if (IsPageScroll(self, in_window, in_dir))
    {
        if(slim_pix_nil != pane->fFocusedEventTarget)
        {
        	if (scroll_pane)
	        {
	            /* Move page up or down by 80% (configurable) */
	            ScrollPage(self, in_window, in_dir, &view_r, pane);
	        }
	        else
	        {
	            /* Scrolling is not allowed - Move focus to the HOME or END */
	            MoveFocus(self, in_window, in_dir, pane);
	        }
        }
		next_zone.pix = slim_nil;
    }
    else
    {
        found = NetFrontNavigation_SearchInPane(self, pane, &work_r, in_dir, scroll_pane, &next_zone);
        if (!found)
        {
            /* no target found */
            if (scroll_pane && !context->first_search)
            {
                if (in_dir == SLIM_RIGHT && (view_r.fX + view_r.fWidth) < layout->fDocumentWidth)
                {
                    /* can scroll to the right */
                    dx = NetFrontNavigation_GetXScrollRange(&view_r);
                }
                else if (in_dir == SLIM_LEFT && layout->fDisplayLeft > 0)
                {
                    /* can scroll to the left */
                    dx = - NetFrontNavigation_GetXScrollRange(&view_r);
                }
                else if (in_dir == SLIM_UP && layout->fDisplayTop > 0)
                {
                    dy = - NetFrontNavigation_GetYScrollRange(&view_r);
                }
                else if (in_dir == SLIM_DOWN && (view_r.fY + view_r.fHeight) < layout->fDocumentHeight)
                {
                    dy = NetFrontNavigation_GetYScrollRange(&view_r);
                }
            }

            if (dx != 0 || dy != 0)
            {
                NetFrontNavigation_PaneScrollBy(self, pane, &dx, &dy, &view_r);
            }
            else
            {
                /* search in other panes */

                /* update current target origin coords */
                next_pane = TBrowserWindow_RootPane(in_window);
                next_layout = &(next_pane->fPageLayout);

                context->current.x  = context->current.x  + p_rect.fX - (layout->fDisplayLeft - next_layout->fDisplayLeft);
                context->current.y  = context->current.y  + p_rect.fY - (layout->fDisplayTop  - next_layout->fDisplayTop);
                context->current.x1 = context->current.x1 + p_rect.fX - (layout->fDisplayLeft - next_layout->fDisplayLeft);
                context->current.y1 = context->current.y1 + p_rect.fY - (layout->fDisplayTop  - next_layout->fDisplayTop);

                found = NetFrontNavigation_SearchInWindow(self, in_window, in_dir, &next_zone);
                if (!found)
                {
                    next_pane = NetFrontNavigation_FindNextFrame(self, in_window, pane, in_dir, &context->current, &scroll_pane);
                    if (next_pane)
                    {
                        TBrowserWindow_SetFocusX(in_window, next_pane, slim_nil, 0, 0, SLIM_FLAG_NONE);
                        if (context->first_search)
                        {
                            context->first_search = slim_false;
                        }
                        /* warning : may cause side effects */
                        return slim_nil;
                    }
                }

            }

        }

        if (found)
        {
            /* target found */
            next_pane = next_zone.pane;
            next_layout = &(next_pane->fPageLayout);
            TBrowserPane_WindowViewRect(next_pane, &next_view_r);
            TRect_Offset(&next_view_r, next_layout->fDisplayLeft, next_layout->fDisplayTop);
            next_depot = &(next_pane->fPageDepot);

            evt = TPageDepot_LocateItem(next_depot, next_zone.pix);
            NetFrontNavigationGetZoneFromTarget(evt, &next_zone);
            TRect_SetRect(&rect_zone, &(evt->fBoundRect));
            TPageDepot_UnlocateItem(next_depot, next_zone.pix);

            if (!NetFrontNavigationIsInView(&next_view_r, &next_zone))
            {
                if (NetFrontNavigation_IsPaneScrollable(next_pane))
                {
                    NetFrontNavigation_ScrollAmont(&next_view_r, &next_zone, in_dir, &dx, &dy);
                    NetFrontNavigation_PaneScrollBy(self, next_pane, &dx, &dy, &next_view_r);
                    if ((dx != 0 || dy != 0) && (pane == next_pane))
                    {
                        /* current target may be not visible anymore due to scroll */
                        if (TRect_IntersectRect(&next_view_r, &rect_current, &r))
                        {
                            /* current target is still visible, no need to move focus */
                            found = slim_false;
                        }
                    }
                }
                else
                {
                    if (!TRect_IntersectRect(&next_view_r, &rect_zone, &r))
                    {
                        /* next target is totally out of view : cannot give focus */
                        found = slim_false;
                    }
                }
            }


        }
        else
        {
            if (s_nav->pFctTargetNotFound != slim_nil && s_nav->pDataTargetNotFound != slim_nil)
            {
                s_nav->pFctTargetNotFound(&(context->current), s_nav->pDataTargetNotFound);
            }
        }

        if (context->first_search)
        {
            context->first_search = slim_false;
        }

        if (found)
        {
            NetFrontNavigation_SetFocusOnTarget(self, in_window, &next_zone);
        }
    }

    return next_zone.pix;
}

/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_SetFocus()
 */
/*!
 *
 * \brief    Give or remove the focus to the browser. Must be called for each new displayed page,
 *          preferably after the complete loading of the page
 *
 * \param[in] self : Focus Handler instance
 * \param[in] in_window : Browser window
 * \param[in] in_dir : direction in which the focus come
 * \param[in] in_flag : TRUE - set focus, FALSE - remove focus
 * \param[in] in_from_target : zone from wich the focus might come
 *
 * \return     slim_bool
 * \retval     TRUE : a target took the focus
 * \retval     FALSE : no target took the focus
 *
 */
/******************************************************************************\
\******************************************************************************/

slim_bool NetFrontNavigation_SetFocus(TFocusHandler *self,
                                      TBrowserWindow *in_window,
                                      slim_int in_dir,
                                      slim_bool in_flag,
                                      NetFrontNavigationZone* in_from_target)
{
    TBrowserPane*              pane;
    NetFrontNavigationContext* context;
    TPageLayout*               layout;
    TPageEventTarget*          evt;
    slim_pix                   pix;
    slim_bool                  found;
    TRect                      view_r;
    slim_int                   dx, dy;

    context = &(s_nav->context);
    found = slim_false;

    pane = TBrowserWindow_FocusedPane(in_window);

    if (pane == slim_nil || !TBrowserPane_IsStarted(pane))
    {
        /* page not ready yet */
        return slim_false;
    }

    layout = &pane->fPageLayout;
    context->first_search = slim_true;

    if (in_flag == slim_true)
    {
        /* set focus */
        if (pane->fFocusedEventTarget != slim_pix_nil)
        {
            if (in_from_target != slim_nil)
            {
                /* the out_target have the priority */
                memset(&context->current, 0, sizeof(NetFrontNavigationZone));
                context->current.pix = TPageDepot_FirstChild(&(pane->fPageDepot), pane->fPageDepot.fEventTargetList);

                context->current.x = in_from_target->x;
                context->current.x1 = in_from_target->x1;
                context->current.y = in_from_target->y;
                context->current.y1 = in_from_target->y1;

                context->current.target = slim_true;

                pane->fFocusedEventTarget = slim_nil;

                context->first_search = slim_true;
                pix = NetFrontNavigation_DoMove(self, in_window, in_dir, slim_nil);

                if (pix != slim_pix_nil)
                {
                    found = slim_true;
                }
            }
            else
            {
                /* text editor */
                context->edit_ready = slim_true;

                evt = TPageDepot_LocateItem(&(pane->fPageDepot), pane->fFocusedEventTarget);
                NetFrontNavigationGetZoneFromTarget(evt, &context->current);
                context->current.pix = pane->fFocusedEventTarget;
                TPageDepot_UnlocateItem(&(pane->fPageDepot), pane->fFocusedEventTarget);

                if (NetFrontNavigation_GetTargetType(self, pane, &context->current) == NETFRONT_NAVIGATION_TYPE_IFRAME)
                {
                    pix = NetFrontNavigation_DoMove(self, in_window, in_dir, slim_nil);

                    if (pix != slim_pix_nil)
                    {
                        found = slim_true;
                    }
                }
                else if (NetFrontNavigation_GetTargetType(self, pane, &context->current) == NETFRONT_NAVIGATION_TYPE_PLUGIN)
                {
                    if (s_nav->pFctTargetFocusGained != slim_nil && s_nav->pDataTargetFocusGained != slim_nil)
                    {
                        s_nav->pFctTargetFocusGained(&context->current, s_nav->pDataTargetFocusGained);
                    }
                }
                else
                {
                    TBrowserWindow_SetFocusX(in_window, pane, pane->fFocusedEventTarget, 0, 0, SLIM_FLAG_NONE);
                    context->current.pane = pane;
                    context->current.target = slim_true;
                    found = slim_true;
                }
            }
        }
        else
        {
            /* search a target */
            if (in_from_target == slim_nil)
            {
                /* focus don't come from an outside target */
                if (pane->fLastFocusedEventTarget != slim_pix_nil)
                {
                    /* text editor */
                    context->edit_ready = slim_true;

                    evt = TPageDepot_LocateItem(&(pane->fPageDepot), pane->fLastFocusedEventTarget);
                    NetFrontNavigationGetZoneFromTarget(evt, &context->current);
                    context->current.pix = pane->fLastFocusedEventTarget;
                    TPageDepot_UnlocateItem(&(pane->fPageDepot), pane->fLastFocusedEventTarget);

                    /* there was a focused target before : the focus is given back to it */
                    TBrowserWindow_SetFocusX(in_window, pane, pane->fLastFocusedEventTarget, 0, 0, SLIM_FLAG_NONE);

                    if (NetFrontNavigation_GetTargetType(self, pane, &context->current) == NETFRONT_NAVIGATION_TYPE_IFRAME)
                    {
                        /* set focus inside iframe */

                        TBrowserPane_WindowViewRect(pane, &view_r);
                        TRect_Offset(&view_r, pane->fPageLayout.fDisplayLeft, pane->fPageLayout.fDisplayTop);

                        NetFrontNavigation_ScrollAmont(&view_r, &context->current, in_dir, &dx, &dy);
                        NetFrontNavigation_PaneScrollBy(self, pane, &dx, &dy, &view_r);

                        TBrowserWindow_SetFocusX(in_window, context->current.pane, slim_nil, 0, 0, SLIM_FLAG_NONE);
                        memset(&context->current, 0, sizeof(NetFrontNavigationZone));

                        pix = NetFrontNavigation_DoMove(self, in_window, in_dir, slim_nil);

                        if (pix != slim_pix_nil)
                        {
                            found = slim_true;
                        }
                    }
                    else if (NetFrontNavigation_GetTargetType(self, pane, &context->current) == NETFRONT_NAVIGATION_TYPE_PLUGIN)
                    {
                        if (s_nav->pFctTargetFocusGained != slim_nil && s_nav->pDataTargetFocusGained != slim_nil)
                        {
                            s_nav->pFctTargetFocusGained(&context->current, s_nav->pDataTargetFocusGained);
                        }
                    }
                    else
                    {
                        context->current.pane = pane;
                        context->current.target = slim_true;
                        found = slim_true;
                    }

                }
                else
                {
                    /* first search of a target */
                    /* update context */
                    memset(&context->current, 0, sizeof(NetFrontNavigationZone));

                    pix = NetFrontNavigation_DoMove(self, in_window, in_dir, slim_nil);

                    if (pix != slim_pix_nil)
                    {
                        found = slim_true;
                    }
                }
            }
            else
            {
                memset(&context->current, 0, sizeof(NetFrontNavigationZone));
                context->current.pix = TPageDepot_FirstChild(&(pane->fPageDepot), pane->fPageDepot.fEventTargetList);
                context->current.x = in_from_target->x + layout->fDisplayLeft;
                context->current.x1 = in_from_target->x1 + layout->fDisplayLeft;
                context->current.y = in_from_target->y + layout->fDisplayTop;
                context->current.y1 = in_from_target->y1 + layout->fDisplayTop;
                context->current.target = slim_true;

                pix = NetFrontNavigation_DoMove(self, in_window, in_dir, slim_nil);

                if (pix != slim_pix_nil)
                {
                    found = slim_true;
                }
            }
        }

    }
    else
    {
        /* text editor */
        context->edit_ready = slim_false;

        /* lose focus */
        TBrowserWindow_SetFocusX(in_window, pane, slim_pix_nil, 0, 0, SLIM_FLAG_NONE);
        memset(&context->current, 0, sizeof(NetFrontNavigationZone));
    }

    return found;
}

/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigationGetFocusBounds()
 */
/*!
 *
 * \brief    get the bounds of the focus target
 *
 * \param[in] self : Focus Handler instance
 * \param[in] in_window : Browser window
 * \param[out] out_rect : bounds of the focus target
 *
 * \return     Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigationGetFocusBounds(TFocusHandler *self, TBrowserWindow *in_window, TRect* out_rect)
{
    TBrowserPane*              pane;
    TAWSPane                   aws_pane;
    TPageDepot*                depot;
    TPageEventTarget*          evt;
    TRect                      p_rect;
    TPageLayout*               layout;

    memset(out_rect, 0, sizeof(TRect));
    pane = TBrowserWindow_FocusedPane(in_window);

    /* avoiding compilation warning */
    self = self;

    if (pane == slim_nil || !TBrowserPane_IsStarted(pane))
    {
        /* page not ready yet */
        return;
    }

    aws_pane = TBrowserPane_AWSPane(pane);

    TPWSPane_GetViewRect(aws_pane, &p_rect);

    depot = &(pane->fPageDepot);
    layout = &pane->fPageLayout;

    TRect_SetRect(out_rect, &p_rect);

    if (pane->fFocusedEventTarget != slim_pix_nil)
    {
        evt = TPageDepot_LocateItem(depot, pane->fFocusedEventTarget);

        if (evt->fBoundRect.fX == 0 && evt->fBoundRect.fY == 0 && evt->fBoundRect.fWidth == 0 && evt->fBoundRect.fHeight == 0)
        {
            return;
        }
        else
        {
            TRect_SetRect(out_rect, &(evt->fBoundRect));
            out_rect->fX += p_rect.fX - layout->fDisplayLeft;
            out_rect->fY += p_rect.fY - layout->fDisplayTop;
        }

        TPageDepot_UnlocateItem(depot, pane->fFocusedEventTarget);
    }
}

/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_SetOutZone()
 */
/*!
 *
 * \brief    Register a zone outside of HTML contents. used in focus transmission.
 *             coords are relative to the pane containing the target.
 *
 * \param[in] in_x : x coord of up left corner
 * \param[in] in_y : y coord of up left corner
 * \param[in] in_x1 : x coord of down right corner
 * \param[in] in_y1 : y coord of down right corner
 * \param[in] in_dir : key direction
 *
 * \return     Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigation_SetOutZone(slim_int in_x, slim_int in_y, slim_int in_x1, slim_int in_y1, slim_int in_dir)
{
    NetFrontNavigationContext* context;

    context = &(s_nav->context);

    context->outZone.x = in_x;
    context->outZone.x1 = in_x1;
    context->outZone.y = in_y;
    context->outZone.y1 = in_y1;
    context->outZone.type = in_dir;
}

/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_GetOutZone()
 */
/*!
 *
 * \brief    Get the coords of a target outside the HTML content. used in focus transmission.
 *             coords are relative to the pane containing the target.
 *
 * \param[out] NetFrontNavigationZone : out zone (coords + dir = out_zone.type)
 *
 * \return     Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigation_GetOutZone(NetFrontNavigationZone* out_zone)
{
    NetFrontNavigationContext* context;

    context = &(s_nav->context);

    if (out_zone != slim_nil)
    {
        out_zone->x = context->outZone.x;
        out_zone->y = context->outZone.y;
        out_zone->x1 = context->outZone.x1;
        out_zone->y1 = context->outZone.y1;
        out_zone->type = context->outZone.type;
    }
}

/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_RegisterTargetFocusGainedCallBack()
 */
/*!
 *
 * \brief    Register a call back function called when a plugin gains focus.
 *
 * \param[in] proc : function to be registered
 * \param[in] in_data : client data passed in argument to \a proc
 *
 * \return     Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigation_RegisterTargetFocusGainedCallBack(NetFrontNavigationFocusGained in_proc, void* in_data)
{
    s_nav->pFctTargetFocusGained = in_proc;
    s_nav->pDataTargetFocusGained = in_data;
}

/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_RegisterTargetFocusLostCallBack()
 */
/*!
 *    NetFrontNavigation_RegisterTargetFocusLostCallBack
 *
 * \brief    Register a call back function called when a plugin looses focus.
 *
 * \param[in] proc : function to be registered
 * \param[in] in_data : client data passed in argument to \a proc
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigation_RegisterTargetFocusLostCallBack(NetFrontNavigationFocusLost in_proc, void* in_data)
{
    s_nav->pFctTargetFocusLost = in_proc;
    s_nav->pDataTargetFocusLost = in_data;
}

/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_RegisterTargetNotFoundCallBack()
 */
/*!
 *    Register a call back function called when the focus might be removed from the browser.
 *
 *
 * \param[in] proc : function to be registered
 * \param[in] in_data : client data passed in argument to \a proc
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigation_RegisterTargetNotFoundCallBack(NetFrontNavigationTargetNotFoundProc in_proc, void* in_data)
{
    s_nav->pFctTargetNotFound = in_proc;
    s_nav->pDataTargetNotFound = in_data;
}

/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_RegisterScrollConfig()
 */
/*!
 *    Register the scroll parameters
 *
 *
 * \param[in] in_scroll_disable : wether scrolling is disabled or not (true : disabled)
 * \param[in] in_scroll_step : unit of the scroll amount (0 : pixel, 1 : pourcent)
 * \param[in] in_v_scroll : vertical scroll amount
 * \param[in] in_h_scroll : horizontal_scroll_amount
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigation_RegisterScrollConfig(slim_bool in_scroll_disable, slim_bool in_scroll_step,
        slim_int in_v_scroll, slim_int in_h_scroll)
{
    s_nav->scroll_disable  = in_scroll_disable;
    s_nav->scroll_step      = in_scroll_step;
    s_nav->v_scroll_amount  = in_v_scroll;
    s_nav->h_scroll_amount  = in_h_scroll;
}

/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_Finalize()
 */
/*!
 *
 * \brief    This function must be called to free the navigation context resources.
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigation_Finalize(void)
{
#ifndef ENABLE_EBL_NAVIGATION
    if (NULL != s_nav)
    {
        memset(s_nav, 0, sizeof(NetFrontNavigationObject)),
        s_nav = NULL;
    }
#endif /* ENABLE_EBL_NAVIGATION */
}

/******************************************************************************\
\******************************************************************************/
/*
 *  EZBUtil_FocusHandler_Initialize()
 */
/*!
 *
 * \brief    This function is called by NetFront's core. It should not be called otherwise.
 *
 * \param[in]   self
 *                    Focus Handler instance
 * \param[in]   in_browser
 *                    TBD
 * \param[in]   in_handler_type
 *                    TBD
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void EBLUtil_FocusHandler_Initialize(TFocusHandler *self,
                                     TBrowser *in_browser,
                                     slim_int in_handler_type)
{
    TFocusHandler_Initialize(self, in_browser);

    TFocusHandler_SetHandlerType(self, in_handler_type);

#ifdef ENABLE_EBL_NAVIGATION

    /* Register Netfront Engines' default navigation mechanism */
    self->fCustomFocusHandlerProc = EBLUtil_FocusHandler_HandleSearch;  
    
#else

    self->fCustomFocusHandlerProc = NetFrontNavigation_DoMove;

    if (s_nav == NULL)
    {
        s_nav = &s_nav_object;
        memset(s_nav, 0, sizeof(NetFrontNavigationObject));
    }

    /* init scrolling parameters : scrolling 25 %*/
    s_nav->scroll_disable  = 0;
    s_nav->scroll_step      = 1;
    s_nav->v_scroll_amount  = 25;
    s_nav->h_scroll_amount  = 25;
    s_nav->page_scroll_amount = 80;
    
#endif /* ENABLE_EBL_NAVIGATION */
}

/*! @} *//* end of Navigation_Main */


void
NetFrontNavigation_Reset(void)
{
#ifndef ENABLE_EBL_NAVIGATION
    if (NULL != s_nav)
    {
        memset(s_nav, 0, sizeof(NetFrontNavigationObject));

        /* init scrolling parameters : scrolling 25 %*/
        s_nav->scroll_disable  = 0;

        s_nav->scroll_step      = 1;

        s_nav->v_scroll_amount  = 25;

        s_nav->h_scroll_amount  = 25;

        s_nav->page_scroll_amount = 80;
    }
#endif /* ENABLE_EBL_NAVIGATION */
}
