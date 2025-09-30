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
 * \file       NetfrontPeerNet.h
 * \brief      Network module
 *
 * \copydoc    
 * \addtogroup 
 * \ingroup    
 *
 * \brief      Header for Peer Net
 *
 *
 * @{
 */
/******************************************************************************\
\******************************************************************************/


#ifndef _NETFRONT_PEER_NET_H_
#define _NETFRONT_PEER_NET_H_

typedef struct _PL_SOCKET_EVENT
{
	LONG desc;
	LONG flags;
}PL_SOCKET_EVENT;

STATUS NetfrontPeerNet_Handler(ULONG event, void* payload);

#endif

