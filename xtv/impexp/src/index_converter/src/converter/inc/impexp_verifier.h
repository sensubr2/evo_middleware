/*****************************************************************************\
 Copyright (C) 2007  : NDS Ltd.

 P R O P R I E T A R Y        C O N F I D E N T I A L

 The copyright of this document is vested in NDS Ltd. without whose prior
 written permission its contents must not be published,adapted
 or reproduced in any form or disclosed or issued to any third party.

 ===========================================================================
 \Purpose: Progressive download as it refer to the verifier functionality.


 ===========================================================================
	VSS file:           $Workfile: PDL_Verifier.h $    $Revision:  $
	VSS last change:    $Author: dmalki $              $Date: 27/05/07 16:00 $    $Modtime:  $

\*****************************************************************************/

#ifndef _IMPEXP_VERIFIER_H_
#define _IMPEXP_VERIFIER_H_


/*****************************************************************************\
	\Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xtvtypes.h"
#include "ndstypes.h"
#include "xi64api.h"

/*****************************************************************************\
    \Definitions
\*****************************************************************************/

/* Session data */
typedef struct SESSION_DATA_CONFIG_TAG
{
    XDATA       purchase_data;       /* purchase data */
    XDATA       asset_id;            /* asset id */
    XBOOL       is_clear;           /* clear -1 / scramble-0 */
    XCHAR*      url_and_port;        /* url and port no, e.g. -> 192.198.5.5:5555 */
    XCDATA  	OECMdata;		/* OECM data downloaded by MSP */
    XULONG 	oecm_type; 		/*type used to pass it as a parameter to verifier*/	

} SESSION_DATA_CONFIG;



/* session identifier. */
typedef   XLONG  IMPEXP_VER_SESSION_ID;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



/* ===========================================================================*/
PUBFUNC XSTATUS		IMPEXP_VERIFIER_Init(void);
/*!<
	\Description: Init the IMPEXP interface verifier. Set the IMPEXP notify function.

	\Parameters:

	\Returns: XSTATUS_OK or XSTATUS_ERROR
  ===========================================================================*/




/*===========================================================================*/
PUBFUNC XSTATUS		IMPEXP_VERIFIER_StartNewSession(SESSION_DATA_CONFIG         session_config,
													IMPEXP_VER_SESSION_ID*	    session_id,
													XCONNECTION 			    x_connection,
                                                    void*                       client_info);
/*!<
	\Description: 1) Allocate a new session.
				     This session_id is used to identify subsequent calls of the same session. 
				  2) Obtain CA-related data from the XTV Server for each new progressive download session.
				  3) The verifier will respond by calling function NDS_IPTV_CaSessionDataNotify.

	\Parameters:
		\- session_data  - purchase data, aset_id, url.
		\- session_id    - Identifier of a session for subsequent calls. 
        \- x_connection  - connection
        \- callback_func - A response to returning the PECM.
        \- client_info   - client info

	\Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/



/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_VERIFIER_ReleaseSession(IMPEXP_VER_SESSION_ID   session_id);
/*!<
	\Description: Deallocate a session. all resources associated with this session will be freed. 

	\Parameters:

	\Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/

#define SESSION_ID_DESCRIPTOR_SIZE       7

PKGFUNC  XSTATUS    ConvertNumToMsbString (const void  *pInt, XUCHAR  *pMsbBuffer, unsigned int  length);
PKGFUNC  XSTATUS    BuildSessionIdDescriptor(XUCHAR*                session_data_desc,
                                             IMPEXP_VER_SESSION_ID  session_id,
                                             unsigned int*          size_of_desc);


#endif  /*_IMPEXP_VERIFIER_H_*/
  
