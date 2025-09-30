/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : DP event and its payload information
*  File Name           : dp_event.h
*  Author              : Anoop Samar Kumar
*  Originated          :
*
*  Description         : DP events and its payload information
*
******************************************************************************/

#ifndef _DP_EVENT_H_
#define _DP_EVENT_H_

/*!
 *\brief  DP Events Base Value
 */
#define DP_SEARCH_EVENT_BASE			(0xA0000000U)

/*!
 *  \brief  Event for search
 */
#define DP_EVENT_SEARCH_START			(DP_SEARCH_EVENT_BASE + 0x00000001U)

#define DP_EVENT_SEARCH_STOP			(DP_SEARCH_EVENT_BASE + 0x00000002U)

#define DP_EVENT_SEARCH_RETRIEVE		(DP_SEARCH_EVENT_BASE + 0x00000003U)

#define DP_EVENT_SEARCH_DISPOSE			(DP_SEARCH_EVENT_BASE + 0x00000004U)

#define DP_EVENT_MULTI_SEARCH_START		(DP_SEARCH_EVENT_BASE + 0x00000005U)

#define DP_EVENT_MULTI_SEARCH_STOP		(DP_SEARCH_EVENT_BASE + 0x00000006U)

#define DP_EVENT_MULTI_SEARCH_DISPOSE	(DP_SEARCH_EVENT_BASE + 0x00000007U)

#define DP_EVENT_VOD_DB_UPDATE          (DP_SEARCH_EVENT_BASE + 0x00000008U)

#define DP_EVENT_RCMD_DB_UPDATE          (DP_SEARCH_EVENT_BASE + 0x00000009U)

/*!
 *  \brief  Event for MDM
 */
#define DP_EVENT_MDM_BASE       (DP_SEARCH_EVENT_BASE + 0x00000100U)

#define DP_EVENT_MDM_START      (DP_EVENT_MDM_BASE + 0x00000001U)

#define DP_EVENT_MDM_DESTROY    (DP_EVENT_MDM_BASE + 0x00000002U)

#endif /* _PPM_EVENT_H_ */
