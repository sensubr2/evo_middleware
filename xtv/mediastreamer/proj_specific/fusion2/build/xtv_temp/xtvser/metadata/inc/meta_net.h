/*******************************************************************************
 *
 * meta_net.h -- XTV Services (Metadata) network over NSL include file
 *
 * This file contains definitions for access to network services over NSL
 *
 * Copyright (C) 2005 NDS.  All rights reserved.
 *
 *	last modified by Oren Meiri
 *					 $Date: 15-06-04 16:39 $
 *					 $Revision: 11 $
 *
 ******************************************************************************/


/******************** TYPE DEFINITIONS ****************************************/


/* 
  module IDs for network communication 
*/
typedef enum
{
	META_NET_MODULE_INVALID_ID = 0,
	META_NET_MODULE_VERIFIER_ID,
} META_NET_MODULE_ID;

typedef void (*META_FN_NET_CONNECT_NOTIFY)	(META_CONTEXT			playConHandle,
											 XBOOL					connected);

typedef void (*META_FN_NET_RECEIVE_NOTIFY)	(META_CONTEXT			playConHandle,
											 XUCHAR				   *pData,
											 unsigned int			length);

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaNetInit	(void);

META_STATUS MetaNetRegConnectNotify(META_FN_NET_CONNECT_NOTIFY	fnConnectNotify);

META_STATUS MetaNetRegReceiveNotify(META_NET_MODULE_ID	moduleId,
									META_FN_NET_RECEIVE_NOTIFY fnReceiveNotify);

META_STATUS MetaNetSendData(META_CONTEXT			contextHandle,
							META_NET_MODULE_ID		moduleId,
							void				   *pPayload,
							int						payloadLength);

META_STATUS MetaNetGetContextByAddrAct(char					  *pPeerAddr,
									   char					  *pActivity,
							 		   META_CONTEXT			  *pContext);

META_STATUS MetaNetStat	(META_CONTEXT		contextHandle,
						 int				fullStat);

