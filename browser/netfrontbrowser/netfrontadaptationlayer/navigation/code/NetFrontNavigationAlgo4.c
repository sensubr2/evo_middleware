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
 * \file       NetFrontNavigationAlgo4.c
 * \brief      TBD
 *
 * \copydoc    NavigationAlgo4
 * \addtogroup NavigationAlgo4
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
#include <slim/libplate.h>
#include <slim/private/libplate.h>
#include <slim/libwww.h>
#include <slim/private/basis/base.h>

#include <slim/private/libcore.h>

#include "NetFrontNavigation.h"



void NetFrontNavigationFindRightUp(NetFrontNavigationZone* in_cand, NetFrontNavigationZone* inout_up_right, NetFrontNavigationZone* inout_up_right1);
void NetFrontNavigationFindRightDown(NetFrontNavigationZone* in_cand, NetFrontNavigationZone* inout_down_right, NetFrontNavigationZone* inout_down_right1);
void NetFrontNavigationFindLeftUp(NetFrontNavigationZone* in_cand, NetFrontNavigationZone* inout_up_left, NetFrontNavigationZone* inout_up_left1);
void NetFrontNavigationFindLeftDown(NetFrontNavigationZone* in_cand, NetFrontNavigationZone* inout_down_left, NetFrontNavigationZone* inout_down_left1);
NetFrontNavigationZone* NetFrontNavigationChooseOnLine(NetFrontNavigationZone* in_cur, NetFrontNavigationZone* in_cand1, NetFrontNavigationZone* in_cand2);
void NetFrontNavigationFindUp(NetFrontNavigationZone* in_cur, NetFrontNavigationZone* in_cand);
void NetFrontNavigationFindDown(NetFrontNavigationZone* in_cur, NetFrontNavigationZone* in_cand);
void NetFrontNavigationFindLeftRight(NetFrontNavigationZone* in_cur,
                                     NetFrontNavigationZone* in_cur_cand,
                                     NetFrontNavigationZone* in_cand,
                                     slim_int           in_right1,
                                     slim_int            in_right2);
void NetFrontNavigationFindRight(NetFrontNavigationZone* in_cur, NetFrontNavigationZone* in_cand, slim_double* out_down_right, slim_double* out_up_right);
void NetFrontNavigationFindLeft(NetFrontNavigationZone* in_cur, NetFrontNavigationZone* in_cand, slim_double* out_down_left, slim_double* out_up_left);
void NetFrontNavigationReaffectRight(NetFrontNavigationZone* in_cur, NetFrontNavigationWork* in_work);
void NetFrontNavigationReaffectLeft(NetFrontNavigationZone* in_cur, NetFrontNavigationWork* in_work);
void NetFrontNavigationReaffectUp(NetFrontNavigationZone* in_cur, NetFrontNavigationWork* in_work);
void NetFrontNavigationReaffectDown(NetFrontNavigationZone* in_cur, NetFrontNavigationWork* in_work);
void NetFrontNavigationCheckUp(NetFrontNavigationWork* in_work);
void NetFrontNavigationCheckDown(NetFrontNavigationWork* in_work);
void NetFrontNavigationReaffectKey(NetFrontNavigationZone* in_cur, NetFrontNavigationWork* in_work);


/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigationGetZoneFromTarget()
 */
/*!
 *    Get the coordinates x, y, x1, y1 of a \a NetFrontNavigationZone from a target in NetFront Core list.
 *
 * \brief    Get the coordinates x, y, x1, y1 of a \a NetFrontNavigationZone from a target in NetFront Core list.
 *
 * \param[in]    in_target
 *                    target in NetFront list
 * \param[out]   out_zone
 *                    zone used for navigation algorithme.
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigationGetZoneFromTarget(TPageEventTarget* in_target, NetFrontNavigationZone* out_zone)
{
    if (out_zone == slim_nil || in_target == slim_nil)
    {
        return;
    }

    out_zone->x = in_target->fBoundRect.fX;

    out_zone->y = in_target->fBoundRect.fY;
    out_zone->x1 = in_target->fBoundRect.fX + in_target->fBoundRect.fWidth;
    out_zone->y1 = in_target->fBoundRect.fY + in_target->fBoundRect.fHeight;

}


/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_GetTargetType()
 */
/*!
 *    This function return the type of the zone (the handle 'pix' is used when dealing with NetFront Core function)
 *
 * \brief    Get the type of a target
 *
 * \param[in,out]   self
 *                    Focus Handler instance
 * \param[in]   in_pane
 *                    pane in which is the target
 * \param[in]   in_zone
 *                    Navigation zone
 *
 * \return    the zone type. cf NETFRONT_NAVIGATION_TYPE_***.
 *
 */
/******************************************************************************\
\******************************************************************************/

slim_int NetFrontNavigation_GetTargetType(TFocusHandler *self, TBrowserPane* in_pane, NetFrontNavigationZone* in_zone)
{
    TPageElementInfo  info;
    slim_int          type;

    if (in_zone->pix == slim_pix_nil)
    {
        return NETFRONT_NAVIGATION_TYPE_UNKNOWN;
    }

    TBrowser_PanePageElementInfoByEventTarget(self->fBrowser, in_pane, in_zone->pix, &info);

    switch (TPageElementInfo_Type(&info))
    {

        case SLIM_PAGEELEMINFO_TYPE_IMAGE:
            type = NETFRONT_NAVIGATION_TYPE_IMG;
            break;

        case SLIM_PAGEELEMINFO_TYPE_EMBED:
            type = NETFRONT_NAVIGATION_TYPE_PLUGIN;
            break;

        case SLIM_PAGEELEMINFO_TYPE_IFRAME:
            type = NETFRONT_NAVIGATION_TYPE_IFRAME;
            in_zone->pane = info.u.IFrame.fPane;
            break;

        case SLIM_PAGEELEMINFO_TYPE_ELEMENT:
            type = NETFRONT_NAVIGATION_TYPE_UNKNOWN;
            break;

        case SLIM_PAGEELEMINFO_TYPE_INPUT:
            type = NETFRONT_NAVIGATION_TYPE_UNKNOWN;
            break;

        case SLIM_PAGEELEMINFO_TYPE_TEXT:
            type = NETFRONT_NAVIGATION_TYPE_UNKNOWN;
            break;

        default :
            type = NETFRONT_NAVIGATION_TYPE_UNKNOWN;
            break;
    }

    TPageElementInfo_Tidy(&info);

    return type;
}



/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_IsPaneScrollable()
 */
/*!
 *  This function determines if a pane, representing a frame (related to a FRAMSET element, or an IFRAME), is scrollable. It
 *   reads the attribute SCROLLING of the FRAME tag.
 *
 * \brief    determine if a frame is scrollable or not
 *
 * \param[in] in_pane : pane representing the frame
 *
 * \return    slim_bool
 * \retval slim_true : SCROLLING = yes or auto
 * \retval slim_false : SCROLLING = no
 *
 */
/******************************************************************************\
\******************************************************************************/

slim_bool NetFrontNavigation_IsPaneScrollable(TBrowserPane* in_pane)
{
    TPageLayout *layout;
    slim_bool   scrollable;
#if 0 /* 3.4 Code - Not Supported */
    TPageFrame  *page_frame;
    slim_int    scrolling;
#endif
    scrollable = slim_true;
    layout = &in_pane->fPageLayout;


    if (s_nav->scroll_disable)
    {
        return slim_false;
    }

    /* dimension test */

    if (layout->fDocumentWidth <= layout->fDrawRect.fWidth && layout->fDocumentHeight <= layout->fDrawRect.fHeight)
    {
        scrollable = slim_false;
    }

#if 0 /* 3.4 Code - Not Supported */

    /* attribute test */
    if (in_pane->fPageFramePix != slim_pix_nil)
    {
        page_frame = TPageDepot_LocateItem(&in_pane->fPageDepot, in_pane->fPageFramePix);

        if (page_frame->fScrolling == SLIM_LAYOUT_SCROLLING_NO)
        {
            scrollable = slim_false;
        }

        TPageDepot_UnlocateItem(&in_pane->fPageDepot, in_pane->fPageFramePix);
    }


    switch ((layout->fFlag & SLIM_LAYOUT_SCROLLING_ONCE_MASK))
    {

        case SLIM_LAYOUT_SCROLLING_ONCE_AUTO:
            scrolling = SLIM_LAYOUT_SCROLLING_AUTO;
            break;

        case SLIM_LAYOUT_SCROLLING_ONCE_YES:
            scrolling = SLIM_LAYOUT_SCROLLING_YES;
            break;

        case SLIM_LAYOUT_SCROLLING_ONCE_NO:
            scrolling = SLIM_LAYOUT_SCROLLING_NO;
            break;

        default:
            scrolling = layout->fFlag & SLIM_LAYOUT_SCROLLING_MASK;
            break;
    }

    if (scrolling == SLIM_LAYOUT_SCROLLING_NO)
    {
        scrollable = slim_false;
    }
#endif

    return scrollable;
}



/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_IsIFrameFocusable()
 */
/*!
 *  This function determines if an Iframe itself is focusable. An Iframe is considered focussable if
 it does not contains any focusable element AND it is scrollable. If there the Iframe contains a focusable
 element, it is one of the target inside the Iframe that may be focussed.
 *
 * \brief    determine if a Iframe is focusable or not.
 *
 * \param[in] in_pane : pane representing the frame
 *
 * \return    slim_bool
 * \retval slim_true : focusable
 * \retval slim_false : not focusable
 *
 */
/******************************************************************************\
\******************************************************************************/

slim_bool NetFrontNavigation_IsIFrameFocusable(TFocusHandler *self, TBrowserPane* in_pane)
{
    slim_bool              focusable  = slim_true;
    TPageDepot*            depot;
    slim_pix               pix = slim_pix_nil;
    TPageLayout*           layout;
    TPageEventTarget*      evt;
    TRect                  zone_r, view_r, r;

    if (in_pane == slim_nil)
    {
        return slim_false;
    }

    depot = &(in_pane->fPageDepot);
	if (depot->fEventTargetList != slim_pix_nil)
	{
		pix = TPageDepot_FirstChild(depot, depot->fEventTargetList);
	}

    if (pix == slim_pix_nil)
    {
        if (NetFrontNavigation_IsPaneScrollable(in_pane))
        {
            /* this scrollable Iframe is scrollable, therefore focusable */
            focusable = slim_true;
        }
        else
        {
            focusable = slim_false;
        }
    }
    else
    {
        layout = &(in_pane->fPageLayout);
        TBrowserPane_WindowViewRect(in_pane, &view_r);
        TRect_Offset(&view_r, layout->fDisplayLeft, layout->fDisplayTop);

        evt = TPageDepot_LocateItem(depot, pix);
        TRect_SetRect(&zone_r, &(evt->fBoundRect));
        TPageDepot_UnlocateItem(depot, pix);

        if (!TRect_IntersectRect(&view_r, &zone_r, &r) && NetFrontNavigation_IsPaneScrollable(in_pane))
        {
            focusable = slim_true;
        }
        else
        {
            focusable = slim_false;
        }
    }

    return focusable;
}



/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigationFindRightUp()
 */
/*!
 *    Determine the best Right / Up candidate
 *
 * \brief    Determine the best Right / Up candidate
 *
 * \param[in]   in_cand
 *                    candidate zone
 * \param[in,out]   inout_up_right
 *                    current candidate for right / up
 * \param[in,out]   inout_up_right1
 *                    current second best choice for right / up
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigationFindRightUp(NetFrontNavigationZone* in_cand, NetFrontNavigationZone* inout_up_right, NetFrontNavigationZone* inout_up_right1)
{
    /* Le premier candidat HautDroit n'est pas affecte */
    if (inout_up_right->pix == slim_pix_nil)
    {
        *inout_up_right = *in_cand;
    }
    else
    {
        if (in_cand->x < inout_up_right->x && in_cand->y1 >= inout_up_right->y1)
        {
            /* Le candidat est un meilleur candidat HautDroit */
            *inout_up_right = *in_cand;
        }
        else if (in_cand->y >= inout_up_right->y1)
        {
            /* Le candidat est un meilleur candidat Haut/Droit */
            /* Le candidat Haut/Droit est il un meilleur candidat HautDroit1 */
            if (inout_up_right1->pix == slim_pix_nil && in_cand->x > inout_up_right->x1)
            {
                *inout_up_right1 = *inout_up_right;
            }
            else if (inout_up_right1->x > inout_up_right->x1)
            {
                *inout_up_right1 = *inout_up_right;
            }

            *inout_up_right = *in_cand;
        }
        else
        {
            /* Le candidat est un meilleur candidat hautDroit1*/
            if (inout_up_right1->pix == slim_pix_nil)
            {
                if (in_cand->x1 < inout_up_right->x)
                {
                    *inout_up_right1 = *in_cand;
                }
            }
            else if (in_cand->y >= inout_up_right1->y1 && in_cand->x < inout_up_right1->x)
            {
                *inout_up_right1 = *in_cand;
            }
        }

        /*Le candidat HautDroit1 est devenu invalide */
        if (inout_up_right1->pix != slim_pix_nil && inout_up_right->x <= inout_up_right1->x1)
        {
            memset(inout_up_right1, 0, sizeof(NetFrontNavigationZone));
            inout_up_right1->pix = slim_pix_nil;
        }
    }
}






/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigationFindRightDown()
 */
/*!
 *    Determine the best Right / Down candidate
 *
 * \brief    Determine the best Right / Down candidate
 *
 * \param[in]       in_cand
 *                    candidate zone
 * \param[in,out]   inout_down_right
 *                    current candidate for right / down
 * \param[in,out]   inout_down_right1
 *                    current second best choice for right / down
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigationFindRightDown(NetFrontNavigationZone* in_cand, NetFrontNavigationZone* inout_down_right, NetFrontNavigationZone* inout_down_right1)
{

    if (inout_down_right->pix == slim_pix_nil)
    {
        *inout_down_right = *in_cand;
    }
    else
    {
        if (in_cand->x < inout_down_right->x && in_cand->y <= inout_down_right->y)
        {
            *inout_down_right = *in_cand;
        }
        else if (in_cand->y1 <= inout_down_right->y)
        {
            if (inout_down_right1->pix == slim_pix_nil && in_cand->x > inout_down_right->x1)
            {
                *inout_down_right1 = *inout_down_right;
            }
            else if (inout_down_right1->x > inout_down_right->x1)
            {
                *inout_down_right1 = *inout_down_right;
            }

            *inout_down_right = *in_cand;
        }
        else
        {
            if (inout_down_right1->pix == slim_pix_nil)
            {
                if (in_cand->x1 < inout_down_right->x)
                {
                    *inout_down_right1 = *in_cand;
                }
            }
            else if (in_cand->y1 <= inout_down_right1->y &&  in_cand->x < inout_down_right1->x)
            {
                *inout_down_right1 = *in_cand;
            }
        }
    }
}







/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigationFindLeftUp()
 */
/*!
 *    Determine the best Left / Up candidate
 *
 * \brief    Determine the best Left / Up candidate
 *
 * \param[in]       in_cand
 *                    candidate zone
 * \param[in,out]   inout_up_left
 *                    current candidate for left / up
 * \param[in,out]   inout_up_left1
 *                    current second best choice for left / up
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigationFindLeftUp(NetFrontNavigationZone* in_cand, NetFrontNavigationZone* inout_up_left, NetFrontNavigationZone* inout_up_left1)
{

    if (inout_up_left->pix == slim_pix_nil)
    {
        *inout_up_left = *in_cand;
    }
    else
    {
        if (in_cand->x1 > inout_up_left->x1 && in_cand->y1 >= inout_up_left->y1)
        {
            *inout_up_left = *in_cand;

            if (inout_up_left1->pix != slim_pix_nil && inout_up_left->x > inout_up_left1->x1)
            {
                memset(inout_up_left, 0, sizeof(NetFrontNavigationZone));
                inout_up_left1->pix = slim_pix_nil;
            }
        }
        else if (in_cand->y >= inout_up_left->y1)
        {
            if (inout_up_left1->pix == slim_pix_nil)
            {
                if (in_cand->x > inout_up_left->x1)
                {
                    *inout_up_left1 = *inout_up_left;
                }
            }
            else if (inout_up_left1->x1 < inout_up_left->x)
            {
                *inout_up_left1 = *inout_up_left;
            }

            *inout_up_left = *in_cand;
        }
        else
        {
            if (inout_up_left1->pix == slim_pix_nil)
            {
                if (in_cand->x > inout_up_left->x1)
                {
                    *inout_up_left1 = *in_cand;
                }
            }
            else if (in_cand->y >= inout_up_left1->y1 && in_cand->x > inout_up_left1->x1)
            {
                *inout_up_left1 = *in_cand;
            }
        }

    }

}




/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigationFindLeftDown()
 */
/*!
 *    Determine the best Left / Down candidate
 *
 * \brief    Determine the best Left / Down candidate
 *
 * \param[in]       in_cand
 *                    candidate zone
 * \param[in,out]   inout_down_left
 *                    current candidate for left / down
 * \param[in,out]   inout_down_left1
 *                    current second best choice for left / down
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigationFindLeftDown(NetFrontNavigationZone* in_cand, NetFrontNavigationZone* inout_down_left, NetFrontNavigationZone* inout_down_left1)
{

    if (inout_down_left->pix == slim_pix_nil)
    {
        *inout_down_left = *in_cand;
    }
    else
    {
        if (in_cand->x1 > inout_down_left->x1 && in_cand->y <= inout_down_left->y1)
        {
            *inout_down_left = *in_cand;
        }
        else if (in_cand->y1 <= inout_down_left->y)
        {
            if (inout_down_left1->pix == slim_pix_nil)
            {
                if (in_cand->x > inout_down_left->x1)
                {
                    *inout_down_left1 = *inout_down_left;
                }
            }
            else if (inout_down_left1->x1 < inout_down_left->x)
            {
                *inout_down_left1 = *inout_down_left;
            }

            *inout_down_left = *in_cand;
        }
        else
        {
            if (inout_down_left1->pix == slim_pix_nil)
            {
                if (in_cand->x > inout_down_left->x1)
                {
                    *inout_down_left1 = *in_cand;
                }
            }
            else if (in_cand->y1 <= inout_down_left1->y && in_cand->x > inout_down_left1->x1)
            {
                *inout_down_left1 = *in_cand;
            }
        }
    }
}





/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigationChooseOnLine()
 */
/*!
 *    Determine the best candidate on a line (up or down)
 *
 * \brief    Determine the best candidate on a line (up or down)
 *
 * \param[in]   in_cur
 *                    current focus zone
 * \param[in]   in_cand1
 *                    candidate zone
 * \param[in]   in_cand2
 *                    current candidate zone
 *
 * \return    selected zone
 *
 */
/******************************************************************************\
\******************************************************************************/

NetFrontNavigationZone* NetFrontNavigationChooseOnLine(NetFrontNavigationZone* in_cur, NetFrontNavigationZone* in_cand1, NetFrontNavigationZone* in_cand2)
{
    NetFrontNavigationZone* select_zone;
    slim_byte   type_cur;
    slim_byte   type_cand;

    select_zone = in_cand2;

    /* Determination de la position du candidat par rapport aux positions
       de reference                                                       */

    if (in_cand2->x1 <= in_cur->x)
    {
        type_cand = NETFRONT_NAVIGATION_LEFT_AREA;
    }
    else if (in_cand2->x >= in_cur->x1)
    {
        type_cand = NETFRONT_NAVIGATION_RIGHT_AREA;
    }
    else
    {
        type_cand = NETFRONT_NAVIGATION_ZONE_ENGLOBEE;
    }


    /* Determination de la position de la zone courante par rapport aux */
    /* positions de reference                                            */
    if (in_cand1->x1 <= in_cur->x)
    {
        type_cur = NETFRONT_NAVIGATION_LEFT_AREA;
    }
    else if (in_cand1->x >= in_cur->x1)
    {
        type_cur = NETFRONT_NAVIGATION_RIGHT_AREA;
    }
    else
    {
        type_cur = NETFRONT_NAVIGATION_ZONE_ENGLOBEE;
    }


    /* Determination de la zone retenue */
    if (type_cur == NETFRONT_NAVIGATION_LEFT_AREA)
    {
        if (type_cand == NETFRONT_NAVIGATION_RIGHT_AREA)
        {
            /* La zone courante est a gauche et le candidat est a droite */
            /* la zone courante est retenue                              */
            select_zone = in_cand1;
        }
        else if (type_cand == NETFRONT_NAVIGATION_LEFT_AREA)
        {
            if (in_cand1->x1 > in_cand2->x1)
            {
                /* La zone courante est plus a droite que la zone candidate */
                /* la zone courante est retenue                             */
                select_zone = in_cand1;
            }
        }
    }
    else if (type_cur == NETFRONT_NAVIGATION_RIGHT_AREA)
    {
        if (type_cand == NETFRONT_NAVIGATION_RIGHT_AREA)
        {
            if (in_cand1->x < in_cand2->x)
            {
                /* La zone courante est plus a gauche que la zone candidate */
                /* la zone courante est retenue                             */
                select_zone = in_cand1;
            }
        }
    }
    else
    {
        if (type_cand == NETFRONT_NAVIGATION_LEFT_AREA || type_cand == NETFRONT_NAVIGATION_RIGHT_AREA)
        {
            /* la zone courante est au centre et la zone candidat a l'exterieure */
            /* la zone courante est retenue                                      */
            select_zone = in_cand1;
        }
        else
        {
            /* La zoner courante et candidate sont au centre                 */
            /* la zone la plus proche des positions de reference est retenue */
            slim_short centre_cur  = (in_cand1->x + in_cand1->x1) / 2;
            slim_short centre_cand = (in_cand2->x + in_cand2->x1) / 2;
            slim_short centre_nav  = (in_cur->x + in_cur->x1) / 2;

            if (abs(centre_nav - centre_cur) < abs(centre_nav - centre_cand))
            {
                select_zone = in_cand1;
            }
        }
    }

    /* Retoure la zone retenue (par defaut la zone candidat) */
    return select_zone;
}




/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigationFindUp()
 */
/*!
 *    Determine the best Up candidate
 *
 * \brief    Determine the best Up candidate
 *
 * \param[in]   in_cur
 *                    current focus zone
 * \param[in]   in_cand
 *                    candidate zone for Up
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigationFindUp(NetFrontNavigationZone* in_cur, NetFrontNavigationZone* in_cand)
{
    NetFrontNavigationZone*    select_zone;
    NetFrontNavigationContext* context;

    context = &(s_nav->context);

    if (context->candidatU.pix == slim_pix_nil || in_cand->y >= context->candidatU.y1)
    {
        /* Aucune zone n'est encore retenue ou la zone courante   */
        /* est en dessous de candidatU. La zone courante est retenue */
        context->candidatU = *in_cand;
    }
    else if (in_cand->y1 >= in_cur->y && context->candidatU.y1 >= in_cand->y)
    {
        /* La zone courante et le candidatU intersecte l'elu  */
        /* Application de l'algo de selection sur ligne       */
        select_zone = NetFrontNavigationChooseOnLine(in_cur, in_cand, &(context->candidatU));
        context->candidatU = *select_zone;
    }
    else if (in_cand->y1 == context->candidatU.y1)
    {
        /* La zone courante et le candidatU sont a la meme hauteur */
        /* Application de l'algo de selection sur ligne         */
        select_zone = NetFrontNavigationChooseOnLine(in_cur, in_cand, &(context->candidatU));
        context->candidatU = *select_zone;
    }
    else if (in_cand->y1 > context->candidatU.y1)
    {
        if (in_cand->y <= context->candidatU.y)
        {
            /* La zone courante englobe le candidat Haut    */
            /* Application de l'algo de selection sur ligne */
            select_zone = NetFrontNavigationChooseOnLine(in_cur, in_cand, &(context->candidatU));
            context->candidatU = *select_zone;
        }
        else
        {
            /* La zone courante est plus basse que le candidat haut */
            /* la zone courante est retenue                         */
            context->candidatU = *in_cand;
        }
    }
}






/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigationFindDown()
 */
/*!
 *    Determine the best Down candidate
 *
 * \brief    Determine the best Down candidate
 *
 * \param[in]   in_cur
 *                    current focus zone
 * \param[in]   in_cand
 *                    candidate zone for Down
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigationFindDown(NetFrontNavigationZone* in_cur, NetFrontNavigationZone* in_cand)
{
    NetFrontNavigationZone*    select_zone;
    NetFrontNavigationContext* context;

    context = &(s_nav->context);

    if (context->candidatD.pix == slim_pix_nil || in_cand->y1 <= context->candidatD.y)
    {
        /* Aucune zone n'est encore retenue ou la zone courante        */
        /* est au dessus du candidat bas. La zone courante est retenue */
        context->candidatD = *in_cand;
    }
    else if (in_cand->y <= in_cur->y1 &&  context->candidatD.y <=  in_cur->y1)
    {
        /* La zone courante et le candidat bas intersecte l'elu */
        /* Application de l'algo de selection sur ligne         */
        select_zone = NetFrontNavigationChooseOnLine(in_cur, in_cand, &(context->candidatD));
        context->candidatD = *select_zone;
    }
    else if (in_cand->y == context->candidatD.y)
    {
        /* La zone courante et le candidat bas sont a la meme hauteur */
        /* Application de l'algo de selection sur ligne               */
        select_zone = NetFrontNavigationChooseOnLine(in_cur, in_cand, &(context->candidatD));
        context->candidatD = *select_zone;
    }
    else if (in_cand->y < context->candidatD.y)
    {
        if (in_cand->y1 >= context->candidatD.y1)
        {
            /* La zone courante englobe le candidat bas     */
            /* Application de l'algo de selection sur ligne */
            select_zone = NetFrontNavigationChooseOnLine(in_cur, in_cand, &(context->candidatD));
            context->candidatD = *select_zone;
        }
        else
        {
            /* La zone courante est plus haute que le candidat bas */
            /* la zone courante est retenue                        */
            context->candidatD = *in_cand;
        }
    }
}






/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigationFindLeftRight()
 */
/*!
 *    Determine the best candidate for Right OR Left direction. \n
 *    For the Right direction : compare the left coordinate (x) of the potential candidates.\n
 *    For the Left direction : compare the right coordinate (x1) of the potential candidates.\n
 *
 * \brief    Determine the best candidate for Right OR Left direction.
 *
 * \param[in]   in_cur
 *                    current focus target
 * \param[in]   in_cur_cand
 *                    current candidate
 * \param[in]   in_cand
 *                    candidate zone to be compared
 * \param[in]   in_right1
 *                    coordinate (right or left depend on direction) of the current candidate
 * \param[in]   in_right2
 *                    coordinate (right or left depend on direction) of the candidate zone
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigationFindLeftRight(NetFrontNavigationZone* in_cur,
                                     NetFrontNavigationZone* in_cur_cand,
                                     NetFrontNavigationZone* in_cand,
                                     slim_int           in_right1,
                                     slim_int            in_right2)
{
    if (in_right1 < in_right2)
    {
        /* L'objet courant est plus a gauche */

        if (in_cand->y1 < in_cur->y ||
                in_cand->y > in_cur->y1)
        {
            if (in_cur_cand->x >= in_cand->x1 ||
                    in_cur_cand->x1 <= in_cand->x)
            {
                *in_cur_cand = *in_cand;
            }
        }
        else
        {
            /* Celui-ci est retenue */
            *in_cur_cand = *in_cand;
        }
    }
    else if (in_right1 == in_right2)
    {
        /* La zone courante est situee sur le meme axe */
        if (in_cand->y < in_cur_cand->y &&
                in_cand->y1 > in_cur->y)
        {
            /* la zone courante est au dessus et intersecte */
            /* l'elu. La zone courante est retenue          */
            *in_cur_cand = *in_cand;
        }
        else if (in_cand->y == in_cur_cand->y &&
                 in_cand->y1 < in_cur_cand->y1)
        {
            /* La zone courante est a la meme hauteur mais plus petite */
            /* La zone courante est retenue                           */
            *in_cur_cand = *in_cand;
        }
        else if (in_cand->y >= in_cur->y && in_cand->y1 <= in_cur->y1 &&
                 (in_cur_cand->y < in_cur->y || in_cur_cand->y1 > in_cur->y1))
        {
            /* La zone courante est totalement dans la bande laterale */
            /* et pas la zone retenue                                 */
            *in_cur_cand = *in_cand;
        }
        else if (in_cand->y > in_cur_cand->y &&
                 in_cur_cand->y1 <= in_cur->y)
        {
            /* La zone courante est en dessous, mais la zone actuellement */
            /* retenue n'intersecte pas la bande laterale                 */
            *in_cur_cand = *in_cand;
        }
    }

    /* L'objet courant est plus a droite */
    /* Il n'est retenu que si l'elu n'intersecte pas la zone et que le courant intersecte la zone */
    else
    {
        if (((in_cur_cand->y > in_cur->y1)  || (in_cur_cand->y1 < in_cur->y)) &&
                ((in_cand->y <= in_cur->y1) && (in_cand->y1 >= in_cur->y)))
        {
            if ((in_cand->x < in_cur_cand->x1) && (in_cand->x1 > in_cur_cand->x))
            {
                *in_cur_cand = *in_cand;
            }
        }
    }

}


/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigationFindRight()
 */
/*!
 *    Determine the best Right candidate
 *
 * \brief    Determine the best Right candidate
 *
 * \param[in]    in_cur
 *                    current focus zone
 * \param[in]    in_cand
 *                    candidate zone
 * \param[out]   out_down_right
 *                    down/right coeff (not used anymore)
 * \param[out]   out_up_right
 *                    up/right coeff (not used anymore)
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigationFindRight(NetFrontNavigationZone* in_cur, NetFrontNavigationZone* in_cand, slim_double* out_down_right, slim_double* out_up_right)
{
    slim_double coef;
    static slim_double coefDR;
    static slim_double coefUR;
    NetFrontNavigationContext* context;

    context = &(s_nav->context);

    if (context->candidatR.pix == slim_pix_nil)
    {
        /* Il n'y a  encore aucun candidat a droite */
        /* La zone courante est retenue */
        context->candidatR = *in_cand;
        coefDR = 0.0;
        coefUR = 0.0;

        /* Calcul de la coef Bas/Droite si le bas de la zone courante */
        /* est en dessous de l'elu                                     */

        if (in_cand->y1 > in_cur->y1)
        {
            *out_down_right = (slim_double)(in_cand->y1 - in_cur->y1) / (slim_double)(in_cand->x - in_cur->x1);

            if (in_cand->y <= in_cur->y1)
            {
                coefDR = *out_down_right;
            }
        }

        /* Calcul de la coef Haut/Droite si le haut de la zone courante */
        /* est au dessus de l'elu                                        */
        if (in_cand->y < in_cur->y)
        {
            *out_up_right = (slim_double)(in_cand->y - in_cur->y) / (slim_double)(in_cand->x - in_cur->x1);

            if (in_cand->y1 >= in_cur->y)
            {
                coefUR = *out_up_right;
            }
        }
    }
    else
    {

        NetFrontNavigationFindLeftRight(in_cur, &context->candidatR, in_cand, in_cand->x, context->candidatR.x);

        /* Si un des candidats potentiels a droite modifie la coef haute */
        /* ou basse, celles-ci sont recalculees*/

        /* Calcul de la coef Bas/Droite*/
        coef = (slim_double)(in_cand->y1 - in_cur->y1) / (slim_double)(in_cand->x - in_cur->x1);

        if (in_cand->y > in_cur->y1
                && in_cand->pix == context->candidatR.pix)
        {
            if (coef > *out_down_right)
            {
                *out_down_right = coef;
            }
        }
        else
        {
            if (in_cand->pix == context->candidatR.pix)
            {
                *out_down_right = coefDR;
            }

            if (coef > *out_down_right)
            {
                *out_down_right = coef;
                coefDR = *out_down_right;
            }
        }

        /* Calcul de la coef Haut/Droite */
        coef = (slim_double)(in_cand->y - in_cur->y) / (slim_double)(in_cand->x - in_cur->x1);

        if (in_cand->y1 < in_cur->y
                &&  in_cand->pix == context->candidatR.pix)
        {
            if (coef < *out_up_right)
            {
                *out_up_right = coef;
            }
        }
        else
        {
            if (in_cand->pix == context->candidatR.pix)
            {
                *out_up_right = coefUR;
            }

            if (coef < *out_up_right)
            {
                *out_up_right = coef;
                coefUR = *out_up_right;
            }
        }
    }

}


/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigationFindLeft()
 */
/*!
 *    Determine the best Left candidate
 *
 * \brief    Determine the best Left candidate
 *
 * \param[in]    in_cur
 *                    current focus zone
 * \param[in]    in_cand
 *                    candidate zone
 * \param[out]   out_down_left
 *                    down/left coeff (not used anymore)
 * \param[out]   out_up_left
 *                    up/left coeff (not used anymore)
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigationFindLeft(NetFrontNavigationZone* in_cur, NetFrontNavigationZone* in_cand, slim_double* out_down_left, slim_double* out_up_left)
{
    slim_double                coef;
    static slim_double         coefDL;
    static slim_double         coefUR;
    NetFrontNavigationContext* context;

    context = &(s_nav->context);


    if (context->candidatL.pix == slim_pix_nil)
    {
        /* Il n'y a  encore aucun candidat a gauche */
        /* Le candidat est retenu */
        context->candidatL = *in_cand;
        coefDL = 0.0;
        coefUR = 0.0;

        /* Calcul de la pente basse si le candidat     */
        /* depasse la zone courante vers le bas        */

        if (in_cand->y1 > in_cur->y1)
        {
            *out_down_left = (slim_double)(in_cand->y1 - in_cur->y1) / (slim_double)(in_cand->x1 - in_cur->x);

            if (in_cand->y <= in_cur->y1)
            {
                coefDL = *out_down_left;
            }
        }

        /* Calcul de la pente haute si la zone courante */
        /* depasse l'elu vers le haut                   */
        if (in_cand->y < in_cur->y)
        {
            *out_up_left = (slim_double)(in_cand->y - in_cur->y) / (slim_double)(in_cand->x1 - in_cur->x);

            if (in_cand->y1 >= in_cur->y)
            {
                coefUR = *out_up_left;
            }
        }
    }
    else
    {

        NetFrontNavigationFindLeftRight(in_cur, &context->candidatL, in_cand, context->candidatL.x1, in_cand->x1);

        /* Si un des candidats potentiels a gauche modifie la pente haute */
        /* ou basse, celles-ci sont recalculees                           */
        coef = (slim_double)(in_cand->y1 - in_cur->y1) / (slim_double)(in_cand->x1 - in_cur->x);

        if (in_cand->y > in_cur->y1 &&
                in_cand->pix == context->candidatL.pix)
        {
            if (coef < *out_down_left)
            {
                *out_down_left = coef;
            }
        }
        else
        {
            if (in_cand->pix == context->candidatL.pix)
            {
                *out_down_left = coefDL;
            }

            if (coef < *out_down_left)
            {
                *out_down_left = coef;
                coefDL = *out_down_left;
            }
        }

        coef = (slim_double)(in_cand->y - in_cur->y) / (slim_double)(in_cand->x1 - in_cur->x);

        if (in_cand->y1 < in_cur->y &&
                in_cand->pix == context->candidatL.pix)
        {
            if (coef > *out_up_left)
            {
                *out_up_left = coef;
            }
        }
        else
        {
            if (in_cand->pix == context->candidatL.pix)
            {
                *out_up_left = coefUR;
            }

            if (coef > *out_up_left)
            {
                *out_up_left = coef;
                coefUR = *out_up_left;
            }
        }
    }
}



/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigationGetTypeZone()
 */
/*!
 *    This function determine the type (position type) of zone for the candidate.
 *
 * \brief    get the position of the candidate relative to the current focus zone
 *
 * \param[in]   in_cur
 *                    current focus zone
 * \param[in]   in_cand
 *                    candidate zone
 *
 * \return    type of zone.
 *
 */
/******************************************************************************\
\******************************************************************************/

slim_int NetFrontNavigationGetTypeZone(NetFrontNavigationZone* in_cur, NetFrontNavigationZone* in_cand)
{
    slim_int                zone;

    zone = NETFRONT_NAVIGATION_REFUSED_ZONE;


    /* La zone candidate intersecte la zone laterale de la zone courante */

    if (in_cand->y1 >= in_cur->y - NETFRONT_NAVIGATION_DELTAX &&
            in_cand->y <= in_cur->y1 + NETFRONT_NAVIGATION_DELTAX)
    {
        /* La zone candidate est au dessus et en dessous de la zone courante */
        if (in_cand->y <= in_cur->y &&
                in_cand->y1 >= in_cur->y1)
        {
            /* la zone candidate est a gauche*/
            if (in_cand->x1 < in_cur->x1)
            {
                zone = NETFRONT_NAVIGATION_LEFT_AREA;
            }

            /* la zone candidate est a droite */
            else if (in_cand->x > in_cur->x)
            {
                zone = NETFRONT_NAVIGATION_RIGHT_AREA;
            }

            /* La zone candidate englobe la zone courante */
            else
            {
                if (in_cand->y == in_cur->y &&
                        in_cand->y1 == in_cur->y1 &&
                        in_cand->x == in_cur->x &&
                        in_cand->x1 == in_cur->x1)
                {
                    /* La zone courante est superposee a l'elu */
                    /* la zone est refusee                     */
                    zone = NETFRONT_NAVIGATION_REFUSED_ZONE;
                }
                else if (in_cand->x == in_cur->x &&
                         in_cur->x == in_cur->x1 &&
                         in_cur->y == in_cur->y1)
                {
                    /* la zone courante est vide : fake zone pour premiere recherche */
                    zone = NETFRONT_NAVIGATION_RIGHT_AREA;
                }
                else
                {
                    /* La zone candidate englobe totalement la zone courante */
                    zone = NETFRONT_NAVIGATION_ZONE_ENGLOBANT;
                }
            }
        }

        /* la zone candidate est en dessous du haut de la zone courante */
        /* et au dessus du bas de la zone courante                     */
        else if (in_cand->y > in_cur->y &&
                 in_cand->y1 < in_cur->y1)
        {
            /* la zone candidate est situee a gauche */
            if (in_cand->x1 <= in_cur->x1 &&
                    in_cand->x < in_cur->x)
            {
                zone = NETFRONT_NAVIGATION_LEFT_AREA;
            }

            /* la zone candidate est situee a droite */
            else if (in_cand->x >= in_cur->x &&
                     in_cand->x1 > in_cur->x1)
            {
                zone = NETFRONT_NAVIGATION_RIGHT_AREA;
            }

            /* la zone candidate est englobee par la zone courante */
            else
            {
                zone = NETFRONT_NAVIGATION_ZONE_ENGLOBEE;
            }
        }
        else
        {
            /* la zone candidate est situee totalement a droite de la zone courante */
            if (in_cand->x >= in_cur->x1)
            {
                zone = NETFRONT_NAVIGATION_RIGHT_AREA;
            }

            /* la zone candidate est situee totalement a gauche de la zone courante */
            else if (in_cand->x1 <= in_cur->x)
            {
                zone = NETFRONT_NAVIGATION_LEFT_AREA;
            }

            /* La zone candidate est a cheval sur la zone courante */
            else if ((in_cand->y >= in_cur->y &&
                      in_cur->y1 - in_cand->y >= (in_cur->y1 - in_cur->y) / 2) ||
                     (in_cand->y < in_cur->y &&
                      in_cand->y1 - in_cur->y >= (in_cur->y1 - in_cur->y) / 2))
            {
                if (in_cand->x >= in_cur->x)
                {
                    zone = NETFRONT_NAVIGATION_RIGHT_AREA;
                }
                else if (in_cand->x1 <= in_cur->x1)
                {
                    zone = NETFRONT_NAVIGATION_LEFT_AREA;
                }
            }
            else if (in_cand->y < in_cur->y)
            {
                /* la zone est un candidat haut */
                zone = NETFRONT_NAVIGATION_UP_AREA;
            }
            else
            {
                /* la zone est un candidat bas */
                zone = NETFRONT_NAVIGATION_DOWN_AREA;
            }
        }

        if (zone & NETFRONT_NAVIGATION_LEFT_AREA || zone & NETFRONT_NAVIGATION_RIGHT_AREA)
        {
            if (in_cand->y1 < in_cur->y)
            {
                zone |= NETFRONT_NAVIGATION_UP_AREA;
            }
            else if (in_cand->y > in_cur->y1)
            {
                zone |= NETFRONT_NAVIGATION_DOWN_AREA;
            }
        }
    }
    else if (in_cand->y1 < in_cur->y)
    {
        zone = NETFRONT_NAVIGATION_UP_AREA;
    }
    else if (in_cand->y > in_cur->y1)
    {
        zone = NETFRONT_NAVIGATION_DOWN_AREA;
    }

    return zone;
}






/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigationReaffectRight()
 */
/*!
 *    This function is called if no right candidate was affected. Another candidate
 *    will be affected in right candidate if possible.
 *
 * \brief   find a right candidate if there is none.
 *
 * \param[in]   in_cur
 *                    current focus zone
 * \param[in]   in_work
 *                    working context. contains the references for all candidates.
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigationReaffectRight(NetFrontNavigationZone* in_cur, NetFrontNavigationWork* in_work)
{
    NetFrontNavigationContext* context;
    context = &(s_nav->context);

    /* Aucun candidat droit n'a ete affecte */
    /* Essai de reaffecter un objet a droite */

    if (in_work->down_right.pix != slim_pix_nil)
    {
        if (context->candidatD.pix != slim_pix_nil)
        {
            if (in_work->down_right.x > context->candidatD.x &&
                    in_work->down_right.y < context->candidatD.y)
            {
                context->candidatR = in_work->down_right;
            }
        }
        else
        {
            context->candidatR = in_work->down_right;
        }
    }

    if (in_work->up_right.pix != slim_pix_nil)
    {
        if (context->candidatU.pix != slim_pix_nil)
        {
            if (context->candidatR.pix == slim_pix_nil &&
                    in_work->up_right.x > context->candidatU.x1 &&
                    in_work->up_right.y1 >= context->candidatU.y1)
            {
                context->candidatR = in_work->up_right;
            }
            else if (context->candidatR.pix != slim_pix_nil)
            {
                if (context->candidatR.y - in_cur->y1 >
                        in_cur->y - in_work->up_right.y1)
                {
                    context->candidatR = in_work->up_right;
                }
                else if (context->candidatR.y - in_cur->y1 ==
                         in_cur->y - in_work->up_right.y1)
                {
                    if (context->candidatR.x1 < in_work->up_right.x1)
                    {
                        context->candidatR = in_work->up_right;
                    }
                }
            }
        }
        else
        {
            if (context->candidatR.pix == slim_pix_nil)
            {
                context->candidatR = in_work->up_right;
            }
            else
            {
                if (context->candidatR.y - in_cur->y1 >
                        in_cur->y - in_work->up_right.y1)
                {
                    context->candidatR = in_work->up_right;
                }
                else if (context->candidatR.y - in_cur->y1 ==
                         in_cur->y - in_work->up_right.y1)
                {
                    if (context->candidatR.x1 < in_work->up_right.x1)
                    {
                        context->candidatR = in_work->up_right;
                    }
                }
            }
        }
    }
}






/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigationReaffectLeft()
 */
/*!
 *    This function is called if no left candidate was affected. Another candidate
 *    will be affected in left candidate if possible.
 *
 * \brief   find a left candidate if there is none.
 *
 * \param[in]   in_cur
 *                    current focus zone
 * \param[in]   in_work
 *                    working context. contains the references for all candidates.
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigationReaffectLeft(NetFrontNavigationZone* in_cur, NetFrontNavigationWork* in_work)
{
    NetFrontNavigationContext* context;
    context = &(s_nav->context);

    /* Aucun candidat gauche n'a ete affecte */
    /* Essai de reaffecter un objet a gauche */

    if (in_work->down_left.pix != slim_pix_nil)
    {
        if (context->candidatD.pix != slim_pix_nil)
        {
            if (in_work->down_left.x1 < context->candidatD.x &&
                    in_work->down_left.y1 < context->candidatD.y)
            {
                context->candidatL = in_work->down_left;
            }
        }
        else
        {
            context->candidatL = in_work->down_left;
        }
    }

    if (in_work->up_left.pix != slim_pix_nil)
    {
        if (context->candidatU.pix != slim_pix_nil)
        {
            if (context->candidatL.pix == slim_pix_nil &&
                    in_work->up_left.x1 < context->candidatU.x &&
                    in_work->up_left.y1 >= context->candidatU.y1)
            {
                context->candidatL = in_work->up_left;
            }
            else if (context->candidatL.pix != slim_pix_nil)
            {
                if (context->candidatL.y - in_cur->y1 >
                        in_cur->y - in_work->up_left.y1)
                {
                    context->candidatL = in_work->up_left;
                }
                else if (context->candidatL.y - in_cur->y1 ==
                         in_cur->y - in_work->up_left.y1)
                {
                    if (context->candidatL.x1 < in_work->up_left.x1)
                    {
                        context->candidatL = in_work->up_left;
                    }
                }
            }
        }
        else
        {
            if (context->candidatL.pix == slim_pix_nil)
            {
                context->candidatL = in_work->up_left;
            }
            else
            {
                if (context->candidatL.y - in_cur->y1 >
                        in_cur->y - in_work->up_left.y1)
                {
                    context->candidatL = in_work->up_left;
                }
                else if (context->candidatL.y - in_cur->y1 ==
                         in_cur->y - in_work->up_left.y1)
                {
                    if (context->candidatL.x1 < in_work->up_left.x1)
                    {
                        context->candidatL = in_work->up_left;
                    }
                }
            }
        }
    }
}






/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigationReaffectUp()
 */
/*!
 *    This function is called if no up candidate was affected. Another candidate
 *    will be affected in up candidate if possible.
 *
 * \brief   find a up candidate if there is none.
 *
 * \param[in]   in_cur
 *                    current focus zone
 * \param[in]   in_work
 *                    working context. contains the references for all candidates.
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigationReaffectUp(NetFrontNavigationZone* in_cur, NetFrontNavigationWork* in_work)
{
    NetFrontNavigationContext* context;
    context = &(s_nav->context);

    if (context->candidatL.pix == in_work->up_left.pix)
    {
        context->candidatU = in_work->up_left1;
    }
    else
    {
        context->candidatU = in_work->up_left;
    }

    if (in_work->up_right.pix == context->candidatR.pix)
    {
        if (in_work->up_right1.pix != slim_pix_nil)
        {
            in_work->up_right = in_work->up_right1;
        }
    }

    if (context->candidatU.pix == slim_pix_nil)
    {
        context->candidatU = in_work->up_right;
    }
    else if (in_work->up_right.pix != slim_pix_nil)
    {
        if (in_work->up_right.y1 > context->candidatU.y1)
        {
            context->candidatU = in_work->up_right;
        }
    }

    if (context->candidatU.pix == slim_pix_nil)
    {
        if (context->candidatR.pix == slim_pix_nil)
        {
            if (context->candidatL.pix != slim_pix_nil &&
                    context->candidatL.y1 <= in_cur->y)
            {
                context->candidatU = context->candidatL;
            }
        }
        else
        {
            if (context->candidatL.pix == slim_pix_nil)
            {
                if (context->candidatR.y1 <= in_cur->y)
                {
                    context->candidatU = context->candidatR;
                }
            }
            else if (context->candidatR.y1 <= in_cur->y)
            {
                if (context->candidatL.y1 < context->candidatR.y1)
                {
                    context->candidatU = context->candidatR;
                }
                else if (context->candidatL.y1 <= in_cur->y)
                {
                    context->candidatU = context->candidatL;
                }
            }
            else if (context->candidatL.y1 <= in_cur->y)
            {
                context->candidatU = context->candidatL;
            }
        }
    }
}







/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigationReaffectDown()
 */
/*!
 *    This function is called if no down candidate was affected. Another candidate
 *    will be affected in down candidate if possible.
 *
 * \brief   find a down candidate if there is none.
 *
 * \param[in]   in_cur
 *                    current focus zone
 * \param[in]   in_work
 *                    working context. contains the references for all candidates.
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigationReaffectDown(NetFrontNavigationZone* in_cur, NetFrontNavigationWork* in_work)
{
    NetFrontNavigationContext* context;
    context = &(s_nav->context);

    /* Si le premier candidat secondaire est deja utilise par */
    /* le candidat gauche, on utilise le deuxieme candidat    */
    /* secondaire gauche                                      */

    if (context->candidatL.pix == in_work->down_left.pix)
    {
        context->candidatD = in_work->down_left1;
    }
    else
    {
        context->candidatD = in_work->down_left;
    }

    /* idem ci dessus pour la droite */
    if (in_work->down_right.pix == context->candidatR.pix)
    {
        in_work->down_right = in_work->down_right1;
    }

    if (context->candidatD.pix == slim_pix_nil)
    {
        /* pas de candidat gauche, on prend le candidat secondaire droit */
        context->candidatD = in_work->down_right;
    }
    else if (in_work->down_right.pix != slim_pix_nil)
    {
        /* on prend le candidat secondaire le plus haut */
        if (in_work->down_right.y < context->candidatD.y)
        {
            context->candidatD = in_work->down_right;
        }
    }

    if (context->candidatD.pix == slim_pix_nil)
    {
        /* Pas de candidat secondaire on regarde avec les candidats gauche */
        /* et droit                                                        */
        if (context->candidatR.pix == slim_pix_nil)
        {
            /* Pas de candidat droit, on regarde le candidat gauche */
            if (context->candidatL.pix != slim_pix_nil &&
                    context->candidatL.y > in_cur->y1)
            {
                context->candidatD = context->candidatL;
            }
        }
        else
        {
            if (context->candidatL.pix == slim_pix_nil)
            {
                /* pas de candidat gauche, on regarde le candidat droit */
                if (context->candidatR.y > in_cur->y1)
                {
                    context->candidatD = context->candidatR;
                }
            }

            /* Reaffectation avec le meilleur des candidats gauche ou droit */
            else if (context->candidatR.y > in_cur->y1)
            {
                if (context->candidatL.y > context->candidatR.y)
                {
                    context->candidatD = context->candidatR;
                }
                else if (context->candidatL.y >= in_cur->y1)
                {
                    context->candidatD = context->candidatL;
                }
            }
            else if (context->candidatL.y > in_cur->y1)
            {
                context->candidatD = context->candidatL;
            }
        }
    }
}

/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigationCheckUp()
 */
/*!
 *    Check the validity of the Up candidate. The Up candidate may be changed.
 *
 * \brief    Check the validity of the Up candidate.
 *
 * \param[in]   in_work
 *                    working context. contains the references for all candidates.
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigationCheckUp(NetFrontNavigationWork* in_work)
{
    NetFrontNavigationContext* context;
    slim_pix mem_cand_up;

    context = &(s_nav->context);
    mem_cand_up = context->candidatU.pix;

    /* Controle du candidat haut par rapport au candidat gauche */

    if (in_work->up_left.pix != slim_pix_nil)
    {
        /* Le candidat gauche n'est pas le resultat d'une reaffectation */
        if (in_work->up_left.pix != context->candidatL.pix)
        {
            /* Si le candidat HautGauche est en dessous du candidat haut et non */
            /* accessible par le candidat gauche ou accessible par le candidat  */
            /* haut alors le candidat HautGauche est elu candidat Haut          */
            if (in_work->up_left.y > context->candidatU.y1 + NETFRONT_NAVIGATION_DELTAX &&
                    (in_work->up_left.x > context->candidatL.x1 ||
                     (in_work->up_left.x1 > context->candidatU.x &&
                      in_work->up_left.x < context->candidatU.x1)))
            {
                context->candidatU = in_work->up_left;
            }

            /* Idem ci-dessus pour le candidat HautGauche1 */
            else if (in_work->up_left1.pix != slim_pix_nil &&
                     in_work->up_left1.y > context->candidatU.y1 + NETFRONT_NAVIGATION_DELTAX &&
                     in_work->up_left1.x >= context->candidatL.x1)
            {
                context->candidatU = in_work->up_left1;
            }
        }
        else if (in_work->up_left1.pix != slim_pix_nil &&
                 in_work->up_left1.y > context->candidatU.y1 + NETFRONT_NAVIGATION_DELTAX &&
                 in_work->up_left1.x >= context->candidatL.x1)
        {
            context->candidatU = in_work->up_left1;
        }
    }

    /* Controle du candidat haut par rapport au candidat Droit */
    if (in_work->up_right.pix != slim_pix_nil)
    {
        /* Le candidat droit n'est pas le resultat d'une reaffectation */
        if (in_work->up_right.pix != context->candidatR.pix)
        {
            if (mem_cand_up == context->candidatU.pix)
            {
                /* Si le candidat HautDroit est en dessous ducandidat haut et non */
                /* accessible par le le candidat Droit, alors le candidat HautDroit*/
                /* est elu candidat Haut                                           */
                if (in_work->up_right.y > context->candidatU.y1 + NETFRONT_NAVIGATION_DELTAX &&
                        (in_work->up_right.x1 <= context->candidatR.x ||
                         (in_work->up_right.x1 > context->candidatU.x && in_work->up_right.x < context->candidatU.x1)))
                {
                    context->candidatU = in_work->up_right;
                }

                /* Idem ci-dessus pour le candidat HautDroit1 */
                else if (in_work->up_right1.pix != slim_pix_nil &&
                         in_work->up_right1.y > context->candidatU.y1 + NETFRONT_NAVIGATION_DELTAX &&
                         in_work->up_right1.x1 <= context->candidatR.x)
                {
                    context->candidatU = in_work->up_right1;
                }
            }
            else
            {
                if (in_work->up_right.y1 > context->candidatU.y1)
                {
                    context->candidatU = in_work->up_right;
                }
            }
        }
        else if (in_work->up_right1.pix != slim_pix_nil &&
                 in_work->up_right1.y > context->candidatU.y1 &&
                 in_work->up_right1.x1 <= context->candidatR.x)
        {
            context->candidatU = in_work->up_right1;
        }
    }
}









/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigationCheckDown()
 */
/*!
 *    Check the validity of the Down candidate. The Down candidate may be changed.
 *
 * \brief    Check the validity of the Down candidate.
 *
 * \param[in]   in_work
 *                    working context. contains the references for all candidates.
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigationCheckDown(NetFrontNavigationWork* in_work)
{
    NetFrontNavigationContext* context;
    slim_pix mem_cand_down;

    context = &(s_nav->context);
    mem_cand_down = context->candidatD.pix;

    /* Controle du candidat bas par rapport au candidat gauche */

    if (in_work->down_left.pix != slim_pix_nil)
    {
        /* Si le candidat Bas/Gauche est au dessus du candidat bas et non   */
        /* accessible par le candidat gauche ou accessible par le candidat, */
        /* bas alors le candidat bas/gauche est elu candidat bas            */
        if (in_work->down_left.pix != context->candidatL.pix)
        {
            if (in_work->down_left.y1 < context->candidatD.y - NETFRONT_NAVIGATION_DELTAX &&
                    (in_work->down_left.x >= context->candidatL.x1 ||
                     (in_work->down_left.x1 > context->candidatD.x &&
                      in_work->down_left.x < context->candidatD.x1)))
            {
                context->candidatD = in_work->down_left;
            }

            /* Idem ci-dessu pour le candidat HautGauche1 */
            else if (in_work->down_left1.pix != slim_pix_nil &&
                     in_work->down_left1.y1 < context->candidatD.y - NETFRONT_NAVIGATION_DELTAX &&
                     in_work->down_left1.x >= context->candidatL.x1)
            {
                context->candidatD = in_work->down_left1;
            }
        }
        else if (in_work->down_left1.pix != slim_pix_nil &&
                 in_work->down_left1.y1 < context->candidatD.y - NETFRONT_NAVIGATION_DELTAX &&
                 in_work->down_left1.x >= context->candidatL.x1)
        {
            context->candidatD = in_work->down_left1;
        }
    }

    /* Controle du candidat bas par rapport au candidat droit */
    if (in_work->down_right.pix != slim_pix_nil)
    {
        if (in_work->down_right.pix != context->candidatR.pix)
        {
            if (mem_cand_down == context->candidatD.pix)
            {
                if (in_work->down_right.y1 < context->candidatD.y - NETFRONT_NAVIGATION_DELTAX &&
                        (in_work->down_right.x1 <= context->candidatR.x ||
                         (in_work->down_right.x1 > context->candidatD.x &&
                          in_work->down_right.x < context->candidatD.x1)))
                {
                    context->candidatD = in_work->down_right;
                }
                else if (in_work->down_right1.pix != slim_pix_nil &&
                         in_work->down_right1.y1 < context->candidatD.y - NETFRONT_NAVIGATION_DELTAX &&
                         in_work->down_right1.x1 <= context->candidatR.x)
                {
                    context->candidatD = in_work->down_right1;
                }
            }
            else
            {
                if (in_work->down_right.y < context->candidatD.y)
                {
                    context->candidatD = in_work->down_right;
                }
            }
        }
        else if (in_work->down_right1.pix != slim_pix_nil &&
                 in_work->down_right1.y1 < context->candidatD.y &&
                 in_work->down_right1.x1 <= context->candidatR.x)
        {
            context->candidatD = in_work->down_right1;
        }
    }

}





/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigationReaffectKey()
 */
/*!
 *    This function is called after the computations of the navigation algorithme. It checks the coherence
 *    of the found candidates. Some reaffectations can be made.
 *
 * \brief    Check the coherence of the algorithme computations.
 *
 * \param[in]   in_cur
 *                    current focus zone
 * \param[in]   in_work
 *                    working context. contains the references for all candidates.
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigationReaffectKey(NetFrontNavigationZone* in_cur, NetFrontNavigationWork* in_work)
{
    NetFrontNavigationContext* context;

    context = &(s_nav->context);

    /* Il n'existe aucun candidat a gauche apres la premiere passe de */
    /* l'algorithme. Tentative de trouver un candidat a gauche        */

    if (context->candidatL.pix == slim_pix_nil)
    {
        NetFrontNavigationReaffectLeft(in_cur, in_work);
    }

    /* Il n'existe aucun candidat a droite apres la premiere passe de */
    /* l'algorithme. Tentative de trouver un candidat a droite        */
    if (context->candidatR.pix == slim_pix_nil)
    {
        NetFrontNavigationReaffectRight(in_cur, in_work);
    }

    if (context->candidatD.pix == slim_pix_nil)
    {
        /* Il n'existe aucun candidat bas apres la premiere passe */
        /* de l'algorithme. Tentative de trouver un candidat bas  */
        NetFrontNavigationReaffectDown(in_cur, in_work);

    }
    else
    {
        /* Controle du candidat bas (celui-ci ne peut se trouver au */
        /* dessus d'un candidat gauche ou droit etc.....            */
        NetFrontNavigationCheckDown(in_work);
    }

    if (context->candidatU.pix == slim_pix_nil)
    {
        /* Il n'existe aucun candidat haut apres la premiere passe */
        /* de l'algorithme. Tentative de trouver un candidat haut  */
        NetFrontNavigationReaffectUp(in_cur, in_work);
    }
    else
    {
        /* Controle du candidat haut (celui-ci ne peut se trouver au */
        /* dessous d'un candidat gauche ou droit etc.....            */
        NetFrontNavigationCheckUp(in_work);
    }



}



/******************************************************************************\
\******************************************************************************/
/*
 *  NetFrontNavigation_FindNeighbors()
 */
/*!
 *    This function performes the algorithme computations. The list of potential targets are gotten from NetFront Core.
 *    Theses targets are changed into 'zones' to be fed to the algorithme functions.
 *
 * \brief    Performes the algorithme computations
 *
 * \param[in,out]   self
 *                    description for this param
 * \param[in]   in_pane
 *                    description for this param
 * \param[in]   in_work
 *                    description for this param
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/

void NetFrontNavigation_FindNeighbors(TFocusHandler *self, TBrowserPane *in_pane, TRect* in_work, slim_bool scroll_flag)
{
    TPageDepot*                depot;
    slim_pix                   pix;
    TPageEventTarget*          evt;
    NetFrontNavigationWork     tmp_work;
    NetFrontNavigationContext* context;
    TRect                      tmp;
    slim_int                   zone;
    NetFrontNavigationZone     cur_zone, cand_zone;
    slim_double                coefDownRight  = 0.0;
    slim_double                coefDownLeft   = 0.0;
    slim_double                coefUpRight    = 0.0;
    slim_double                coefUpLeft     = 0.0;
    slim_double                x, y;

    TBrowserPaneTraverse   trav;
    slim_int               dir;
    TBrowserPane           *tpane;
    TPageDepot*            tdepot;
    TRect                  twork;
    slim_int               offset_x, offset_y;
    TAWSPane               aws_pane;
    TRect                  p_rect, tp_rect;

    context = &(s_nav->context);

    context->candidatL.pix = slim_pix_nil;
    context->candidatR.pix = slim_pix_nil;
    context->candidatD.pix = slim_pix_nil;
    context->candidatU.pix = slim_pix_nil;

    tmp_work.up_right.pix    = slim_pix_nil;
    tmp_work.up_right1.pix   = slim_pix_nil;
    tmp_work.up_left.pix     = slim_pix_nil;
    tmp_work.up_left1.pix    = slim_pix_nil;
    tmp_work.down_right.pix  = slim_pix_nil;
    tmp_work.down_right1.pix = slim_pix_nil;
    tmp_work.down_left.pix   = slim_pix_nil;
    tmp_work.down_left1.pix  = slim_pix_nil;

    memset(&cand_zone, 0, sizeof(NetFrontNavigationZone));

    /* TO CHECK : context->depot */
    depot = &(in_pane->fPageDepot);
    context->depot = depot;

    aws_pane = TBrowserPane_AWSPane(in_pane);
    TPWSPane_GetViewRect(aws_pane, &p_rect);

    cur_zone = context->current;
    TRect_SetXYWH(&tmp, 0, 0, 0, 0);

    dir = SLIM_DOWN;
    tpane = in_pane;
    TRect_SetRect(&twork, in_work);
    offset_x = 0;
    offset_y = 0;
    pix = slim_pix_nil;

    /* find right and left */
    TBrowserPaneTraverse_Initialize(&trav, in_pane, SLIM_DOWN);
    while (!TBrowserPaneTraverse_Visited(&trav, in_pane, SLIM_UP))
    {
        if (dir == SLIM_DOWN)
        {
            if (TPageDepot_CheckFlag(&tpane->fPageDepot, SLIM_DEPOT_STARTED))
            {
                tdepot = &(tpane->fPageDepot);

                if (tpane != in_pane)
                {
                    /* work zone is only viewable zone in sub-panes */
                    TBrowserPane_WindowViewRect(tpane, &twork);

                    aws_pane = TBrowserPane_AWSPane(tpane);
                    TPWSPane_GetViewRect(aws_pane, &tp_rect);
                    offset_x = tp_rect.fX - p_rect.fX;
                    offset_y = tp_rect.fY - p_rect.fY;
                }

                if (tdepot != slim_nil && tdepot->fEventTargetList != slim_nil)
                {
                    pix = TPageDepot_FirstChild(tdepot, tdepot->fEventTargetList);
                }

                while (pix)
                {
                    cand_zone.pix = pix;
                    evt = TPageDepot_LocateItem(tdepot, pix);

                    if (pix == context->current.pix
                            || (evt->fBoundRect.fX == 0 && evt->fBoundRect.fY == 0 && evt->fBoundRect.fWidth == 0 && evt->fBoundRect.fHeight == 0)
                            || !TRect_IntersectRect(&twork, &evt->fBoundRect, &tmp)
                            || (evt->fEventTargetFlag & SLIM_EVT_MASK_TABBABLE) != SLIM_PAGEEVENT_TARGET_TABSTOP
                            || !TPageDepot_IsFocusTargetVisible(tdepot, (TPageFocusTarget *)evt)
                       )
                    {
                        TPageDepot_UnlocateItem(tdepot, pix);
                        pix = TPageDepot_NextItem(tdepot, pix);
                        continue;
                    }

                    if (evt->fBoundRect.fY > twork.fY + twork.fHeight)
                    {
                        /* the candidate zone is under the work zone       */
                        /* we suppose that there is no more candidate zone */
                        TPageDepot_UnlocateItem(depot, pix);
                        break;
                    }

                    /* Iframe case */
                    if (NetFrontNavigation_GetTargetType(self, tpane, &cand_zone) == NETFRONT_NAVIGATION_TYPE_IFRAME)
                    {
                        if (!NetFrontNavigation_IsIFrameFocusable(self, cand_zone.pane))
                        {
                            TPageDepot_UnlocateItem(tdepot, pix);
                            pix = TPageDepot_NextItem(tdepot, pix);
                            continue;
                        }

                    }

                    NetFrontNavigationGetZoneFromTarget(evt, &cand_zone);
                    cand_zone.x  += offset_x;
                    cand_zone.x1 += offset_x;
                    cand_zone.y  += offset_y;
                    cand_zone.y1 += offset_y;
                    cand_zone.pane = tpane;

                    zone = NetFrontNavigationGetTypeZone(&cur_zone, &cand_zone);
                    if (zone & NETFRONT_NAVIGATION_LEFT_AREA)
                    {
                        NetFrontNavigationFindLeft(&cur_zone, &cand_zone, &coefDownLeft, &coefUpLeft);
                    }
                    else if (zone & NETFRONT_NAVIGATION_RIGHT_AREA)
                    {
                        NetFrontNavigationFindRight(&cur_zone, &cand_zone, &coefDownRight, &coefUpRight);
                    }

                    TPageDepot_UnlocateItem(tdepot, pix);
                    pix = TPageDepot_NextItem(tdepot, pix);

                }

            }
        }
        TBrowserPaneTraverse_Next(&trav, &tpane, &dir);
    }


    /* find up and down */
    dir = SLIM_DOWN;
    tpane = in_pane;
    TRect_SetRect(&twork, in_work);
    offset_x = 0;
    offset_y = 0;
    pix = slim_pix_nil;

    /* find right and left */
    TBrowserPaneTraverse_Initialize(&trav, in_pane, SLIM_DOWN);
    while (!TBrowserPaneTraverse_Visited(&trav, in_pane, SLIM_UP))
    {
        if (dir == SLIM_DOWN)
        {
            if (TPageDepot_CheckFlag(&tpane->fPageDepot, SLIM_DEPOT_STARTED))
            {
                tdepot = &(tpane->fPageDepot);

                if (tpane != in_pane)
                {
                    /* work zone is only viewable zone in sub-panes */
                    TBrowserPane_WindowViewRect(tpane, &twork);

                    aws_pane = TBrowserPane_AWSPane(tpane);
                    TPWSPane_GetViewRect(aws_pane, &tp_rect);
                    offset_x = tp_rect.fX - p_rect.fX;
                    offset_y = tp_rect.fY - p_rect.fY;
                }

                if (tdepot != slim_nil && tdepot->fEventTargetList != slim_nil)
                {
                    pix = TPageDepot_FirstChild(tdepot, tdepot->fEventTargetList);
                }

                while (pix)
                {
                    cand_zone.pix = pix;
                    evt = TPageDepot_LocateItem(tdepot, pix);

                    if (pix == context->current.pix
                            || (evt->fBoundRect.fX == 0 && evt->fBoundRect.fY == 0 && evt->fBoundRect.fWidth == 0 && evt->fBoundRect.fHeight == 0)
                            || !TRect_IntersectRect(&twork, &evt->fBoundRect, &tmp)
                            || (evt->fEventTargetFlag & SLIM_EVT_MASK_TABBABLE) != SLIM_PAGEEVENT_TARGET_TABSTOP
                            || !TPageDepot_IsFocusTargetVisible(tdepot, (TPageFocusTarget *)evt)
                       )
                    {
                        TPageDepot_UnlocateItem(tdepot, pix);
                        pix = TPageDepot_NextItem(tdepot, pix);
                        continue;
                    }

                    if (evt->fBoundRect.fY > twork.fY + twork.fHeight)
                    {
                        /* the candidate zone is under the work zone       */
                        /* we suppose that there is no more candidate zone */
                        TPageDepot_UnlocateItem(depot, pix);
                        break;
                    }

                    /* Iframe case */
                    if (NetFrontNavigation_GetTargetType(self, tpane, &cand_zone) == NETFRONT_NAVIGATION_TYPE_IFRAME)
                    {
                        if (!NetFrontNavigation_IsIFrameFocusable(self, cand_zone.pane))
                        {
                            TPageDepot_UnlocateItem(tdepot, pix);
                            pix = TPageDepot_NextItem(tdepot, pix);
                            continue;
                        }

                    }

                    NetFrontNavigationGetZoneFromTarget(evt, &cand_zone);
                    cand_zone.x  += offset_x;
                    cand_zone.x1 += offset_x;
                    cand_zone.y  += offset_y;
                    cand_zone.y1 += offset_y;
                    cand_zone.pane = tpane;

                    zone = NetFrontNavigationGetTypeZone(&cur_zone, &cand_zone);

                    if (zone == NETFRONT_NAVIGATION_UP_AREA)
                    {
                        /* cand zone is over the chosen zone */
                        if (cand_zone.x1 < cur_zone.x)
                        {
                            /* up/left zone */
                            if (context->candidatL.pix == slim_pix_nil || coefUpLeft == 0.0)
                            {
                                NetFrontNavigationFindLeftUp(&cand_zone, &(tmp_work.up_left), &(tmp_work.up_left1));
                            }
                            else if (coefUpLeft > 0.0)
                            {
                                x = cand_zone.x - cur_zone.x;
                                y = cand_zone.y1 - cur_zone.y;

                                if (y / x > coefUpLeft)
                                {
                                    NetFrontNavigationFindLeftUp(&cand_zone, &(tmp_work.up_left), &(tmp_work.up_left1));
                                }
                            }
                            else
                            {
                                NetFrontNavigationFindLeftUp(&cand_zone, &(tmp_work.up_left), &(tmp_work.up_left1));
                            }
                        }
                        else if (cand_zone.x > cur_zone.x1)
                        {
                            /* up/right zone */
                            if (context->candidatR.pix == slim_pix_nil || coefUpRight == 0.0)
                            {
                                NetFrontNavigationFindRightUp(&cand_zone, &(tmp_work.up_right), &(tmp_work.up_right1));
                            }
                            else if (coefUpRight < 0.0)
                            {
                                x = cand_zone.x1 - cur_zone.x1;
                                y = cand_zone.y1 - cur_zone.y;

                                if (y / x < coefUpRight)
                                {
                                    NetFrontNavigationFindRightUp(&cand_zone, &(tmp_work.up_right), &(tmp_work.up_right1));
                                }
                            }
                            else
                            {
                                NetFrontNavigationFindRightUp(&cand_zone, &(tmp_work.up_right), &(tmp_work.up_right1));
                            }

                        }
                        else
                        {
                            NetFrontNavigationFindUp(&cur_zone, &cand_zone);
                        }
                    }
                    else if (zone == NETFRONT_NAVIGATION_DOWN_AREA)
                    {
                        /* cand zone under the chosen zone */
                        if (cand_zone.x1 < cur_zone.x)
                        {
                            /* down/left zone */
                            if (context->candidatL.pix == slim_pix_nil || coefDownLeft == 0.0)
                            {
                                NetFrontNavigationFindLeftDown(&cand_zone, &(tmp_work.down_left), &(tmp_work.down_left1));
                            }
                            else if (coefDownLeft < 0.0)
                            {
                                x = cand_zone.x - cur_zone.x;
                                y = cand_zone.y - cur_zone.y1;

                                if (y / x < coefDownLeft)
                                {
                                    NetFrontNavigationFindLeftDown(&cand_zone, &(tmp_work.down_left), &(tmp_work.down_left1));
                                }
                            }
                            else
                            {
                                NetFrontNavigationFindLeftDown(&cand_zone, &(tmp_work.down_left), &(tmp_work.down_left1));
                            }
                        }
                        else if (cand_zone.x > cur_zone.x1)
                        {
                            /* down/right zone */
                            if (context->candidatR.pix == slim_pix_nil || coefDownRight == 0.0)
                            {
                                NetFrontNavigationFindRightDown(&cand_zone, &(tmp_work.down_right), &(tmp_work.down_right1));
                            }
                            else if (coefDownRight > 0.0)
                            {
                                x = cand_zone.x1 - cur_zone.x1;
                                y = cand_zone.y - cur_zone.y1;

                                if (y / x > coefDownRight)
                                {
                                    NetFrontNavigationFindRightDown(&cand_zone, &(tmp_work.down_right), &(tmp_work.down_right1));
                                }

                            }
                            else
                            {
                                NetFrontNavigationFindRightDown(&cand_zone, &(tmp_work.down_right), &(tmp_work.down_right1));
                            }
                        }
                        else
                        {
                            NetFrontNavigationFindDown(&cur_zone, &cand_zone);
                        }
                    }

                    TPageDepot_UnlocateItem(tdepot, pix);
                    pix = TPageDepot_NextItem(tdepot, pix);

                }

            }
        }
        TBrowserPaneTraverse_Next(&trav, &tpane, &dir);
    }


    /* re-affect if necessary */
    NetFrontNavigationReaffectKey(&cur_zone, &tmp_work);


}



/*! @} *//* end of NavigationAlgo4 */
