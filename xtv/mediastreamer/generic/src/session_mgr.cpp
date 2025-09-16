/*****************************************************************************\
Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

    ===========================================================================
    \Implementation details:
    ===========================================================================
    VSS file:    $Workfile: $    $Revision: $
    VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
\Include files
\*****************************************************************************/
/* system include files */

/* project include files */
extern "C"
{
#include "meta_def.h"
#include "ms_xdebug.h"
#include "ms_staticlist.h"
#include "config_mgr.h"

}

#include "memory_mgr.hpp"
#include "session_mgr.hpp"
#include "ms_common.hpp"
#include "session.hpp"

using namespace MSCPP;


/*****************************************************************************\
Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_SESSION_MGR_FILE_ID, "SESSION_MGR");

#ifdef ENABLE_LP64_SUPPORT
#define CAST_SESSION_TO_SESSION_NODE(p_session) \
    ((SESSION_NODE*) (((char*)(p_session)) - (uintptr_t)&(((SESSION_NODE*)0)->session)))
#else
#define CAST_SESSION_TO_SESSION_NODE(p_session) \
    ((SESSION_NODE*) (((char*)(p_session))-sizeof(ms_staticlist_header)))
#endif

/*****************************************************************************\
\Constants
\*****************************************************************************/

ms_staticlist  SESSION_MGR::m_sessionList= {XNULL, 0, 0};
XLONG SESSION_MGR::m_maxSessions;




/*****************************************************************************\
\Functions bodies
\*****************************************************************************/

/*===========================================================================*/
MS_STATUS SESSION_MGR::InitMemory(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SESSION_MGR_InitMemory");
    MS_STATUS    ms_status = MS_STATUS_OK;
    XLONG        maxLocalRecordings;
    XLONG        maxLiveToNetwork;
    XLONG        maxLocalIPTVLive;
    XLONG        maxIPTVRecord;

    XDEBUG_TRACE1_0("in initmemory");

    /* Get MaxLocalRecordings from config file */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxLocalRecordings", &maxLocalRecordings);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("MaxLocalRecordings = %d", maxLocalRecordings);

    /* Get MaxLiveToNetwork from config file */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxLiveToNetwork", &maxLiveToNetwork);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("MaxLiveToNetwork = %d", maxLiveToNetwork);

    /* Get MaxLocalIPTVLive from config file */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxLocalIPTVLive", &maxLocalIPTVLive);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("MaxLocalIPTVLive = %d", maxLocalIPTVLive);

    /* Get MaxIPTVRecord from config file */
    ms_status = CONFIG_MGR_GetValueSignedInt32("MaxIPTVRecord", &maxIPTVRecord);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("MaxIPTVRecord = %d", maxIPTVRecord);

    /* Calculate max number of sessions we need to support */
    m_maxSessions = (unsigned short)(maxLocalRecordings + maxLiveToNetwork + maxLocalIPTVLive + maxIPTVRecord);

    /* declare needed memory for the static list holding the sessions */
    ms_status = MEMORY_MGR::DeclareNeededMemory(SessionsBufferSize(), 1);
    MS_XERR_AB(ms_status == MS_STATUS_OK);
    /* ask session to declare the memory it will need for his objects */
    
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
MS_STATUS SESSION_MGR::Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SESSION_MGR_Init");
    MS_STATUS ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_1("allocating sessions' static list. max sessions %d.", m_maxSessions);

    /* fill the static_list's detail and allocate its memory */
    m_sessionList.bufBegin = MEMORY_MGR::malloc(SessionsBufferSize());
    m_sessionList.elementSize = sizeof(SESSION_NODE);
    m_sessionList.numElements = (unsigned short)m_maxSessions;

    if(m_sessionList.bufBegin == XNULL)
    {
        MS_ASSERT_ZERO("Failed to allocate memory for session manager");
        XERR_RAISE(ms_status, MS_STATUS_NO_MEMORY);
    }
    /* initialize list of sessions */
    ms_staticlist_init(&m_sessionList, SessionsBufferSize());

    
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*===========================================================================*/
MS_STATUS SESSION_MGR::Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SESSION_MGR_Term");
    XDEBUG_TRACE1_0("IN");
    MS_STATUS ms_status = MS_STATUS_OK;

    if(!ms_staticlist_isEmpty(&m_sessionList))
    {
	XDEBUG_ERR1_0("SESSION_MGR_Term called whilst m_sessionList is not empty");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    MEMORY_MGR::free(m_sessionList.bufBegin);

    
XDEBUG_EXIT_POINT:
    return ms_status;
}

/*---------------------------------------------------------------------------*/
XULONG SESSION_MGR::SessionsBufferSize(void)
/*!<
  \Description: returns the size (in bytes) of the buffer which is sotring the
  sessions.
  \Returns: the size (in bytes) of the sessions' buffer (the SIZE not the length)
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SessionsBufferSize");
    XDEBUG_TRACE1_0("IN");

    /* array length is m_maxSessions+1 because of static_list implementation */
    return ((m_maxSessions+1) * sizeof(SESSION_NODE));
}



/*===========================================================================*/
MS_STATUS SESSION_MGR::NewSession(_in_ const char *input_device_name, SESSION_PROPERTY_TYPE type, _out_ SESSION **pp_session)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SESSION_MGR_NewSession");
    XDEBUG_TRACE1_0("IN");
    MS_STATUS  ms_status = MS_STATUS_OK;
    SESSION_NODE *p_node;

    p_node = (SESSION_NODE*)ms_staticlist_addFirst(&m_sessionList, XNULL);

    if (p_node == XNULL)  /* couldn't allocate another session */
    {
        XDEBUG_ERR1_0("Can't create new session\n");
        XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    XDEBUG_TRACE1_1("calling session constructor with input_device name = %s",input_device_name);
    new(&p_node->session) SESSION(input_device_name, type); // calls constructor without allocating memory for object
    
    *pp_session = &p_node->session;
    
XDEBUG_EXIT_POINT:
    XDEBUG_TRACE1_1("OUT *pp_session = 0x%x\n", (XULONG)*pp_session);
    return ms_status;
}


/*===========================================================================*/
MS_STATUS SESSION_MGR::DeleteSession(_in_ SESSION  *p_session)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SESSION_MGR_DeleteSession");
    MS_STATUS  ms_status = MS_STATUS_OK;

    XDEBUG_TRACE1_1("_in_ p_session\n", p_session);
    
    p_session->~SESSION(); // calls destructor without freeing object's memory
    
    ms_staticlist_remove(&m_sessionList, (void*)CAST_SESSION_TO_SESSION_NODE(p_session));

    return ms_status;
}

/*===========================================================================*/
SESSION* SESSION_MGR::GetSessionByXcon(_in_ XCONNECTION  xcon)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SESSION_MGR_GetSessionByXcon");
    XDEBUG_TRACE1_1("looking for session that holds xcon = %d", xcon);
    SESSION_NODE *p_node;
    p_node = (SESSION_NODE*)ms_staticlist_find(&m_sessionList, &xcon, CompareXcon);
    if (p_node != NULL)
    {
	return &p_node->session;
    }
    return NULL;
}


/*===========================================================================*/



SESSION* SESSION_MGR::GetSessionByProperty(_in_ SESSION_PROPERTY *p_session_property)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SESSION_MGR_GetSessionByXcon");
#ifdef MS_ENABLE_SESSION
    XDEBUG_TRACE1_1("looking for session that holds input_device name = %s",p_session_property->u.input_device_name);
    SESSION_NODE *p_node;
    p_node = (SESSION_NODE*)ms_staticlist_find(&m_sessionList, p_session_property, CompareProperty);
    if (p_node != NULL)
    {
	return &p_node->session;
    }
#endif
    return NULL;
}


/*********************  Private Functions    *********************************/

/*---------------------------------------------------------------------------*/
unsigned char SESSION_MGR::CompareProperty(_in_ const void *p_void_session_property,
					   _in_  const void *p_void_session_node)

/*!<
  \Description: Checks if given session is of given cm_connection
  \Parameters:
  \- p_void_session_property : Pointer to cm_connection
  \- p_void_session_node : Pointer to session
  \Returns: 1 if the given cmcon and the session's cmcon are identical,
  0 otherwise.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CompareProperty");
    XDEBUG_TRACE1_0("IN");
    const SESSION_PROPERTY  	*p_session_property = (const SESSION_PROPERTY*)p_void_session_property;
    SESSION          *p_session = &((SESSION_NODE*)p_void_session_node)->session;
    
    return (p_session->HasEqualProperty(p_session_property));
}



/*---------------------------------------------------------------------------*/
unsigned char SESSION_MGR::CompareXcon(_in_ const void *p_void_xcon,
				    _in_   const void *p_void_session_node)
/*!<
  \Description: Checks if given session is of given xcon
  \Parameters:
  \- p_void_xcon : Pointer to xconnection
  \- p_void_session_node : Pointer to session
  \Returns: 1 if the given xcon and the session's xcon are identical,
  0 otherwise.
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("CompareXcon");
    XDEBUG_TRACE1_0("IN");
    const XCONNECTION  	*p_xcon = (const XCONNECTION*)p_void_xcon;
    SESSION          *p_session = &((SESSION_NODE*)p_void_session_node)->session;

    return (p_session->HasXcon(*p_xcon));
}
