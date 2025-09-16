/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Session manager manages the pool of sessions, i.e. it is in charge of
   allocating de-allocating and finding Sessions.


  ===========================================================================
  VSS file:    $Workfile: srcpull.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $

\*****************************************************************************/

#ifndef SESSION_MGR_HPP
#define SESSION_MGR_HPP



/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */


/* project include files */
#include "session.hpp"
#include "ms_types.h"
#include "ms_port.h" /* for NDS_MAX_DEV_LENGTH */


#ifdef __cplusplus
namespace MSCPP
{

/* node in the static list that contains an session */
typedef struct _SESSION_NODE
{
    ms_staticlist_header    header;      /* used for ms_staticlist */
    SESSION                 session;
} SESSION_NODE;


/* session_mgr object */
class SESSION_MGR 
{
public:
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
static MS_STATUS InitMemory(void);
/*!<
  \Description: Declares memory needed for the session manager
  \Parameters:
  \-  :
  \Returns: MS_STATUS_OK or else otherwise
  \*===========================================================================*/

/*===========================================================================*/
static MS_STATUS Init(void);
/*!<
  \Description: Initializes the session manager
  \Parameters:
  \-  :
  \Returns: MS_STATUS_OK
  \*===========================================================================*/

/*===========================================================================*/
static MS_STATUS NewSession(_in_ const char *input_device_name, SESSION_PROPERTY_TYPE type, _out_ SESSION **pp_session);
/*!<
  \Description: Allocates a new session.
  \Parameters:
  \- pp_session : Will point to the newly created session.
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
static MS_STATUS DeleteSession(_in_ SESSION	*p_session);
/*!<
  \Description: Delete the given session and free resources.
  \Parameters:
  \- session_id : Pointer to the session to be deleted
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
  \*===========================================================================*/

/*===========================================================================*/
static SESSION *GetSessionByXcon(_in_ XCONNECTION	xcon);
/*!<
  \Description: Finds an Session by comparing session xconnections.
  \Parameters:
  \- xcon : The xconnection to compare by.
  \Returns: pointer to the Session if such exists, XNULL otherwise
  \*===========================================================================*/

static SESSION *GetSessionByProperty(_in_ SESSION_PROPERTY *p_session_property);

/*===========================================================================*/
static MS_STATUS Term(void);
/*!<
  \Description: Terminates the session manager
  \Returns: MS_STATUS_OK, MS_STATUS_ERROR
\*===========================================================================*/

private:

/*****************************************************************************\
\Variables
\*****************************************************************************/

/* static list of sessions */
    static ms_staticlist m_sessionList;

/* maximum number of sessions allowed in all the media streamer (in total) */
    static XLONG m_maxSessions;

/*****************************************************************************\
\Functions prototypes
\*****************************************************************************/
    static XULONG SessionsBufferSize(void);
    
    
    static unsigned char CompareXcon(_in_ const void *p_void_xcon,
				 _in_  const void *p_void_session);
    
    static unsigned char CompareProperty(_in_ const void *p_void_session_property,
					 _in_  const void *p_void_session_node);


}; /* session_mgr */

}; /* name space */
#endif /* cpp */
#endif /* SESSIO_MGR_HPP */




