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
 * \file       NetFrontPeerFake.c
 * \brief      TBD
 *
 * \copydoc    PeerFake
 * \addtogroup PeerFake
 * \ingroup    Peer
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
#include <slim/basis/peer.h>
#include "NetFrontP.h"

slim_opaque
waveCreateCursorShapePeer(TScreenContext in_screen,
                          void* in_bitmap,
                          void* in_mask,
                          slim_int in_width, slim_int in_height,
                          slim_int in_hotspot_x, slim_int in_hotspot_y) {
   NETFRONT_TRACE_ENTER("waveCreateCursorShapePeer", NETFRONT_TRACE_HIGH, (NULL));
   NETFRONT_NYI;
   NETFRONT_TRACE_EXIT("waveCreateCursorShapePeer", NETFRONT_TRACE_HIGH, (NULL));
    return 0;
}

void
waveDisposeCursorShapePeer(TScreenContext in_screen,
                           slim_opaque in_cursor) {
   NETFRONT_TRACE_ENTER("waveDisposeCursorShapePeer", NETFRONT_TRACE_HIGH, (NULL));
   NETFRONT_NYI;
   NETFRONT_TRACE_EXIT("waveDisposeCursorShapePeer", NETFRONT_TRACE_HIGH, (NULL));
}

void
waveSetCursorShapePeer(TScreenContext in_screen,
                       slim_opaque in_cursor) {
   NETFRONT_TRACE_ENTER("waveSetCursorShapePeer", NETFRONT_TRACE_HIGH, (NULL));
   NETFRONT_NYI;
   NETFRONT_TRACE_EXIT("waveSetCursorShapePeer", NETFRONT_TRACE_HIGH, (NULL));
}

void
waveShowCursorPeer(TScreenContext in_screen,
                   slim_bool in_show) {
   NETFRONT_TRACE_ENTER("waveShowCursorPeer", NETFRONT_TRACE_HIGH, (NULL));
   NETFRONT_NYI;
   NETFRONT_TRACE_EXIT("waveShowCursorPeer", NETFRONT_TRACE_HIGH, (NULL));
}

void
waveSetCursorPosPeer(TScreenContext in_screen,
                     slim_int in_x, slim_int in_y) {
   NETFRONT_TRACE_ENTER("waveSetCursorPosPeer", NETFRONT_TRACE_HIGH, (NULL));
   NETFRONT_NYI;
   NETFRONT_TRACE_EXIT("waveSetCursorPosPeer", NETFRONT_TRACE_HIGH, (NULL));
}

slim_int
waveGetModifiersPeer(TScreenContext in_screen) {
   NETFRONT_TRACE_ENTER("waveGetModifiersPeer", NETFRONT_TRACE_HIGH, (NULL));
   NETFRONT_NYI;
   NETFRONT_TRACE_EXIT("waveGetModifiersPeer", NETFRONT_TRACE_HIGH, (NULL));
    return 0;
}

void
waveGetMousePosPeer(TScreenContext in_screen,
                    slim_int *out_x,
                    slim_int *out_y) {
   NETFRONT_TRACE_ENTER("waveGetMousePosPeer", NETFRONT_TRACE_HIGH, (NULL));
   NETFRONT_NYI;
   NETFRONT_TRACE_EXIT("waveGetMousePosPeer", NETFRONT_TRACE_HIGH, (NULL));
}

#ifdef SLIM_CONFIG_USE_SMIL
/******************************************************************************\
\******************************************************************************/
/*
 *  slimSuspendTickCountPeer()
 */
/*!
 *    This function suspends Tick. \ref slimGetTickCountPeer() will return equal values afterwards.
 *
 * \brief    Suspends Tick
 *
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void
slimSuspendTickCountPeer(void) {
   NETFRONT_TRACE_ENTER("slimSuspendTickCountPeer", NETFRONT_TRACE_HIGH, (NULL));
   NETFRONT_NYI;
   NETFRONT_TRACE_EXIT("slimSuspendTickCountPeer", NETFRONT_TRACE_HIGH, (NULL));
}


/******************************************************************************\
\******************************************************************************/
/*
 *  slimResumeTickCountPeer()
 */
/*!
 *    This function resumes Tick. It will resume from Tick at the time \ref slimSuspendTickCountPeer() was called.
 *
 * \brief    Resumes Tick
 *
 *
 * \return    Nothing
 *
 */
/******************************************************************************\
\******************************************************************************/
void
slimResumeTickCountPeer(void) {
   NETFRONT_TRACE_ENTER("slimResumeTickCountPeer", NETFRONT_TRACE_HIGH, (NULL));
   NETFRONT_NYI;
   NETFRONT_TRACE_EXIT("slimResumeTickCountPeer", NETFRONT_TRACE_HIGH, (NULL));
}

#endif /*#SLIM_CONFIG_USE_SMIL*/

slim_bool
waveEventInitializePeer(void) {
   NETFRONT_TRACE_ENTER("waveEventInitializePeer", NETFRONT_TRACE_HIGH, (NULL));
   NETFRONT_NYI;
   NETFRONT_TRACE_EXIT("waveEventInitializePeer", NETFRONT_TRACE_HIGH, (NULL));
    return slim_true;
}

void
waveEventFinalizePeer(void) {
}

slim_int
waveGetNextEventPeer(TEvent *out_event, slim_int in_sleep_msec) {
   NETFRONT_TRACE_ENTER("waveGetNextEventPeer", NETFRONT_TRACE_HIGH, (NULL));
   NETFRONT_NYI;
   NETFRONT_TRACE_EXIT("waveGetNextEventPeer", NETFRONT_TRACE_HIGH, (NULL));
    return SLIM_EVENT_NIL;
}




void
waveRefreshScreenPeer(TScreenContext in_context) {
    /* this function is called when mouse is supported */

   NETFRONT_TRACE_ENTER("waveRefreshScreenPeer", NETFRONT_TRACE_HIGH, (NULL));
   NETFRONT_NYI;
   NETFRONT_TRACE_EXIT("waveRefreshScreenPeer", NETFRONT_TRACE_HIGH, (NULL));
}


/*! @} *//* end of PeerFake */


