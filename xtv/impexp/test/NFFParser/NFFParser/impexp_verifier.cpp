/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
 =================================================================================
  \Purpose: Progressive download - ImpExp Interface to the verifier functionality.

 =================================================================================
  VSS file:           $Workfile: PDL_Verifier.h $    $Revision:  $
  VSS last change:    $Author: dmalki $              $Date: 27/05/07 16:00 $    $Modtime:  $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "stdafx.h"
#include <stdio.h> 
#include <string.h> 

/* project include files */
#include "impexp_verifier.h"
//#include "vod_API.h"
#include "xdebug_api.h"
#include "xtvser_common.h" 
#include "x37_gen.h"


#define IMPEXP_VER_MSG_CLASS    XTVSER_MSG_CLASS /* impexp message class */


#define   MW_MAX_PURCHASE_DATA_SIZE  512
int IMPEXP_SendMessage (XMSG *msg){return 1;}

//add to x37_gen.h
#define XSTATUS_CARD_NOT_VALID      ((XSTATUS)110)   /*!< @brief The function failed because it. */
#define XSTATUS_XTV_SERVER          ((XSTATUS)111)   /*!< @brief The function failed because it */
#define XSTATUS_GET_OECM            ((XSTATUS)112)   /*!< @brief The function failed because it */
#define XSTATUS_OECM_SIGNTURE       ((XSTATUS)113)   /*!< @brief The function failed because it */
#define XSTATUS_INVALID_SIGNTURE    ((XSTATUS)114)
#define XSTATUS_UNKWON_ERROR        ((XSTATUS)115)

#define XSTATUS_NOT_ENOUGH_SPACE    ((XSTATUS)125)
#define XSTATUS_WRONG_INDEX         ((XSTATUS)126)
#define XSTATUS_BAD_PACKET          ((XSTATUS)127)
#define XSTATUS_IN_PROGRESS         ((XSTATUS)128)
#define XSTATUS_VER_NO_CW           ((XSTATUS)129)
#define XSTATUS_UNRECOG_REQ_TYPE    ((XSTATUS)130)
#define XSTATUS_CP_CONVERTED        ((XSTATUS)131)
#define XSTATUS_CP_UNCHANGED        ((XSTATUS)132)
#define XSTATUS_CONVERTED_UNAVAIL   ((XSTATUS)133)

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define _FILE_NAME_		"impexp_verifier.c" 
#define _GROUP_ID_	    XDEBUG_G_VER /*New XDEBUG*/

/* Descriptor parts */
#define IMPEXP_DESCRIPTOR_TAG_INDEX      0
#define IMPEXP_DESCRIPTOR_LENGTH_INDEX	 1
#define IMPEXP_DESCRIPTOR_PAYLOAD_INDEX	 2


/* impexp msg parts */
#define IMPEXP_VER_MSG_SESSION_ID		 info.l[0]
#define IMPEXP_VER_MSG_PAYLOAD			 info.l[1]
#define IMPEXP_VER_MSG_ERR_ID			 info.l[1]

#define SESSION_ID_DESCRIPTOR_SIZE       7
#define SESSION_ID_INVALID               -1
#define MAX_VER_SESSIONS                 1


#define IMPEXP_VER_MODULE (200) //? 2 moudle index_convertor, impexp
#define IMPEXP_VER_ERR_INVALID_SIGNTURE	    X_ERR_CREATE(IMPEXP_VER_MODULE,XSTATUS_INVALID_SIGNTURE,"") 
#define IMPEXP_VER_ERR_CARD_NOT_VALID       X_ERR_CREATE(IMPEXP_VER_MODULE,XSTATUS_CARD_NOT_VALID,"")
#define IMPEXP_VER_ERR_XTV_SERVER           X_ERR_CREATE(IMPEXP_VER_MODULE,XSTATUS_XTV_SERVER,    "")
#define IMPEXP_VER_ERR_PARSE_PROBLEM        X_ERR_CREATE(IMPEXP_VER_MODULE,XSTATUS_INVALID_PARAMS,"")
#define IMPEXP_VER_ERR_OECM_SIGNTURE        X_ERR_CREATE(IMPEXP_VER_MODULE,XSTATUS_OECM_SIGNTURE,"") 
#define IMPEXP_VER_ERR_GET_OECM             X_ERR_CREATE(IMPEXP_VER_MODULE,XSTATUS_FILE_OPEN_FAIL,"") 
#define IMPEXP_VER_ERR_NO_OECM              X_ERR_CREATE(IMPEXP_VER_MODULE,XSTATUS_GET_OECM,"") 
#define IMPEXP_VER_ERR_INVALID_HANDLE       X_ERR_CREATE(IMPEXP_VER_MODULE,XSTATUS_INVALID_HANDLE,"")
#define IMPEXP_VER_ERR_UNKWON_ERROR         X_ERR_CREATE(IMPEXP_VER_MODULE,XSTATUS_UNKWON_ERROR,"")


#define IMPEXP_VER_INVALID_PARAMS           X_ERR_CREATE(IMPEXP_VER_MODULE,XSTATUS_INVALID_PARAMS,"") 
#define IMPEXP_VER_NOT_ENOUGH_SPACE         X_ERR_CREATE(IMPEXP_VER_MODULE,XSTATUS_NOT_ENOUGH_SPACE,"") 
#define IMPEXP_VER_WRONG_INDEX              X_ERR_CREATE(IMPEXP_VER_MODULE,XSTATUS_WRONG_INDEX,"") 
#define IMPEXP_VER_BAD_PACKET               X_ERR_CREATE(IMPEXP_VER_MODULE,XSTATUS_BAD_PACKET,"") 
#define IMPEXP_VER_IN_PROGRESS              X_ERR_CREATE(IMPEXP_VER_MODULE,XSTATUS_IN_PROGRESS,"") 
#define IMPEXP_VER_NO_CW                    X_ERR_CREATE(IMPEXP_VER_MODULE,XSTATUS_VER_NO_CW ,"") 
#define IMPEXP_VER_UNRECOG_REQ_TYPE         X_ERR_CREATE(IMPEXP_VER_MODULE,XSTATUS_UNRECOG_REQ_TYPE,"") 
#define IMPEXP_VER_CP_CONVERTED             X_ERR_CREATE(IMPEXP_VER_MODULE,XSTATUS_CP_CONVERTED,"") 
#define IMPEXP_VER_CP_UNCHANGED             X_ERR_CREATE(IMPEXP_VER_MODULE,XSTATUS_CP_UNCHANGED,"") 
#define IMPEXP_VER_CONVERTED_UNAVAIL        X_ERR_CREATE(IMPEXP_VER_MODULE,XSTATUS_CONVERTED_UNAVAIL,"") 

#define IMPEXP_VER_INVALID               0 /* Illegal impexp_verifier handle value */

/* session info */
typedef struct  SESSION_VER_INFO_TAG
{
    XULONG          session_id;
    XULONG          context_handle;

    IMPEXP_VERIFIER_Callback_pecm   callback_func;
    void*           client_info;

}SESSION_VER_INFO;


typedef struct IMPEXP_VER_DATA_TAG
{
    SESSION_VER_INFO         session_ver_info;

    /* Holds all the enteries of the registred functions.*/
    NOTIFY_FUNCTION_TABLE    notify_func_table;

}IMPEXP_VER_DATA;

static  IMPEXP_VER_DATA      Impexp_ver_data;


/*****************************************************************************\
   \Functions prototypes
\*****************************************************************************/

PUBFUNC  void       IMPEXP_VERIFIER_SessionStatusNotify(unsigned long   session_context_handle,
                                                        unsigned int    status,
                                                        void*           client_info);

PUBFUNC  XSTATUS	BuildSessionDataDescriptor (XUCHAR*                 session_data_desc,
                                                CONFIG_SESSION_DATA     config_session,
                                                unsigned int*           size_of_desc);

PUBFUNC  XSTATUS    BuildSessionIdDescriptor(XUCHAR*                session_data_desc,
                                             XULONG                 session_id,
                                             unsigned int*	        size_of_desc);

PRVFUNC  XSTATUS    ResetSessionData(void);
PRVFUNC  XSTATUS    GetSessionID(XULONG*   session_id);
PRVFUNC  XSTATUS    IsValidSession(XULONG   session_id);
PRVFUNC  XSTATUS    PrintRECM_2_PECMError (int    status, XULONG   session_id);
PRVFUNC  XSTATUS    PrintStartSessionError(int    status, XULONG   session_id);
PRVFUNC  XSTATUS    TranslateXconnection(XCONNECTION  x_connection, XCONNECTION*  x_conn_new);  

/*****************************************************************************\
   \Functions bodies
\*****************************************************************************/


/*!<
	\Description: Reset session data.

	\Parameters:

	\Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
PRVFUNC  XSTATUS    ResetSessionData(void)
{
    Impexp_ver_data.session_ver_info.context_handle = IMPEXP_VER_INVALID;
    Impexp_ver_data.session_ver_info.session_id     = SESSION_ID_INVALID;
    Impexp_ver_data.session_ver_info.callback_func  = IMPEXP_VER_INVALID;
    Impexp_ver_data.session_ver_info.client_info    = IMPEXP_VER_INVALID;

    return  XSTATUS_OK;
}

/*!<
	\Description: Get session id

	\Parameters:
        session_id -

	\Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
PRVFUNC  XSTATUS    GetSessionID(XULONG*   session_id)
{
    (*session_id) = TEMP_SESSION_ID;

    return  XSTATUS_OK;
}

/*!<
	\Description: Is valid session

	\Parameters:
        session_id -

	\Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
PRVFUNC  XSTATUS    IsValidSession(XULONG      session_id)
{
    if(Impexp_ver_data.session_ver_info.context_handle == IMPEXP_VER_INVALID)
    {
        XDEBUG_FLD_LOG_0(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"API IsValidSession failed!!!, context_handle is null");
        return  XSTATUS_ERROR;
    }

    if((Impexp_ver_data.session_ver_info.session_id != session_id) ||
       (Impexp_ver_data.session_ver_info.session_id == SESSION_ID_INVALID))
    {
        XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"API IsValidSession failed!!!, incompatible session_id, session_id='%d' ", session_id);
        return  XSTATUS_ERROR;
    }

    return  XSTATUS_OK;
}


/*!<
	\Description: Translate x_connection

	\Parameters:
        x_connection -
        x_conn_new   -

	\Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
PRVFUNC     XSTATUS  TranslateXconnection(XCONNECTION  x_connection, XCONNECTION*  x_conn_new)
{
    if(x_connection == XCONNECTION_INVALID)
    {
        (*x_conn_new) = TEMP_X_CONNECTION;
        return  XSTATUS_OK;
    }
    else
    {
        XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"TranslateXconnection- illegal connection, failed!!! , x_connection='%d' ", x_connection);
        XDEBUG_ASSERT(x_connection == XCONNECTION_INVALID);
        return  XSTATUS_ERROR;
    }
}


/*!<
	\Description: Build session data descriptor

	\Parameters:
        session_data_desc -
		config_session    -
		size_of_desc      -

	\Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
 PUBFUNC     XSTATUS  BuildSessionDataDescriptor( XUCHAR*               session_data_desc,
                                                  CONFIG_SESSION_DATA   config_session,
                                                  unsigned int*         size_of_desc)
{
	int		asset_id_len	  = sizeof(config_session.asset_id);
	XULONG	purchase_data_len = (XULONG)(config_session.purchase_data.length);

	(*size_of_desc) = 0;

	session_data_desc[IMPEXP_DESCRIPTOR_TAG_INDEX]	  = ASSET_ID_DESC_TAG;
	session_data_desc[IMPEXP_DESCRIPTOR_LENGTH_INDEX] = asset_id_len;
	memcpy(&(session_data_desc[IMPEXP_DESCRIPTOR_PAYLOAD_INDEX]), &(config_session.asset_id),  asset_id_len);
	(*size_of_desc) += IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + asset_id_len;

	/* Create session_id descriptor. */
	session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_TAG_INDEX]	= FECM_DESC_TAG;
	session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_LENGTH_INDEX] = 0;
	memcpy(&(session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX]), &(purchase_data_len), 4);
	memcpy(&(session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 4]), config_session.purchase_data.data, config_session.purchase_data.length);  

	(*size_of_desc) += IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + config_session.purchase_data.length + 4;

	XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_LOW_REPORT |   XDEBUG_LABU_MSG_FLAG ,"Build session data descriptor, success. desc_length='%d'", (*size_of_desc));

	return	XSTATUS_OK;
}


/*!<
	\Description: Create session id descriptor.

	\Parameters:
		session_data_desc -
		session_id		  -
		size_of_desc      -

	\Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
 PUBFUNC    XSTATUS  BuildSessionIdDescriptor(	XUCHAR*			session_data_desc,
									            XULONG			session_id,
									            unsigned int*	size_of_desc)
{
	int  session_id_len = sizeof(session_id);

	/* Create session_id descriptor. */
	session_data_desc[IMPEXP_DESCRIPTOR_TAG_INDEX]	  = SESSION_ID_DESC_TAG;
	session_data_desc[IMPEXP_DESCRIPTOR_LENGTH_INDEX] = session_id_len;
	memcpy(&(session_data_desc[IMPEXP_DESCRIPTOR_PAYLOAD_INDEX]), &session_id, session_id_len);
	(*size_of_desc) = IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + session_id_len;

	XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_LOW_REPORT |   XDEBUG_LABU_MSG_FLAG ,"Build session id descriptor success, desc_length='%d'", (*size_of_desc));

	return	XSTATUS_OK;
}


/*!<
	\Description: Print	start session error.

	\Parameters:
		status -

	\Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
PRVFUNC  XSTATUS    PrintStartSessionError (int    status, XULONG   session_id)
{
	switch(status)
	{
		case  1:    
			XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"IMPEXP_VERIFIER_SessionStatusNotify- Invalid request signture, failed. session_id='%d'", session_id);
                return IMPEXP_VER_ERR_INVALID_SIGNTURE;
  
		case  2:
			XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"IMPEXP_VERIFIER_SessionStatusNotify- Card purchase not validated, failed. session_id='%d'", session_id);
                return  IMPEXP_VER_ERR_CARD_NOT_VALID;

		case  5:
			XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"IMPEXP_VERIFIER_SessionStatusNotify- Internal XTV server error, failed. session_id='%d'", session_id);
                return  IMPEXP_VER_ERR_XTV_SERVER;
		
		case  6:
			XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"IMPEXP_VERIFIER_SessionStatusNotify- Internal verifier parsing problem, failed. session_id='%d'", session_id);
                return  IMPEXP_VER_ERR_PARSE_PROBLEM;
		
		case  7:
			XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"IMPEXP_VERIFIER_SessionStatusNotify- OECM incorrect signture, failed. session_id='%d'", session_id);
                return  IMPEXP_VER_ERR_OECM_SIGNTURE;
		
		case  8:
			XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"IMPEXP_VERIFIER_SessionStatusNotify- Fail to get the OECM file from the server , failed. session_id='%d'", session_id);
               return  IMPEXP_VER_ERR_GET_OECM;

		case  9:
			XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"IMPEXP_VERIFIER_SessionStatusNotify- No OECMs found for the content_id provided , failed. session_id='%d'", session_id);
                return  IMPEXP_VER_ERR_NO_OECM;

		default:
			XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"IMPEXP_VERIFIER_SessionStatusNotify- Unkoun error , failed. session_id='%d'", session_id);
                return  IMPEXP_VER_ERR_UNKWON_ERROR;
	}
}



/*!<
	\Description: Print	start session error.

	\Parameters:
		status -

	\Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
PRVFUNC  XSTATUS    PrintRECM_2_PECMError (int    status, XULONG   session_id)
{
	switch(status)
	{
		case  1:    
			XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"PrintRECM_2_PECMError- invalid parameters, failed. session_id='%d'", session_id);
                return IMPEXP_VER_INVALID_PARAMS;
  
		case  2:
			XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"PrintRECM_2_PECMError- not enough space, failed. session_id='%d'", session_id);
                return  IMPEXP_VER_NOT_ENOUGH_SPACE;

		case  3:
			XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"PrintRECM_2_PECMError- wrong index, failed. session_id='%d'", session_id);
                return  IMPEXP_VER_WRONG_INDEX;
		
		case  4:
			XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"PrintRECM_2_PECMError- bad packet, failed. session_id='%d'", session_id);
                return  IMPEXP_VER_BAD_PACKET;
		
		case  5:
			XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"PrintRECM_2_PECMError- already in progress, failed. session_id='%d'", session_id);
                return  IMPEXP_VER_IN_PROGRESS;
		
		case  6:
			XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"PrintRECM_2_PECMError- no cw , failed. session_id='%d'", session_id);
               return  IMPEXP_VER_NO_CW;

		case  7:
			XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"PrintRECM_2_PECMError- unrecognize request type , failed. session_id='%d'", session_id);
                return  IMPEXP_VER_UNRECOG_REQ_TYPE;

		case  8:
			XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"PrintRECM_2_PECMError- cp converted, failed. session_id='%d'", session_id);
                return  IMPEXP_VER_CP_CONVERTED;

		case  9:
			XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"PrintRECM_2_PECMError- cp unchanged , failed. session_id='%d'", session_id);
                return  IMPEXP_VER_CP_UNCHANGED;

		case  10:
			XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"PrintRECM_2_PECMError- converted unavailable , failed. session_id='%d'", session_id);
                return  IMPEXP_VER_CONVERTED_UNAVAIL;

		default:
			XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"PrintRECM_2_PECMError- Unknown error , failed. session_id='%d'", session_id);
                return  IMPEXP_VER_ERR_UNKWON_ERROR;
	}
}



/*!<
	\Description: Define the IMPEXP notify function.

	\Parameters:
 
	\Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
PUBFUNC XSTATUS		IMPEXP_VERIFIER_Init()
{
    NOTIFY_FUNCTION_ENTRY_0  entry0;

    ResetSessionData();

    /* create the entry for the notify function*/
    entry0.func = &IMPEXP_VERIFIER_SessionStatusNotify;

    Impexp_ver_data.notify_func_table.entry[0].type  = NDS_IPTV_SESSION_STATUS;
    Impexp_ver_data.notify_func_table.entry[0].func  = &(entry0.func);
    Impexp_ver_data.notify_func_table.num_of_entries = 1;

    return XSTATUS_OK;
}


/*!<
	\Description: Start new session.

	\Parameters:
        config_session -
        session_id     -
        x_connection   -
        callback_func  -
        client_info    -

	\Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
PUBFUNC	XSTATUS		IMPEXP_VERIFIER_StartNewSession(CONFIG_SESSION_DATA     config_session,
													XULONG*			        session_id,
													XCONNECTION		        x_connection,
                                                    IMPEXP_VERIFIER_Callback_pecm      callback_func,
                                                    void*                   client_info)
{
	XSTATUS		    stat;
	XUCHAR		    session_id_desc[SESSION_ID_DESCRIPTOR_SIZE]; 
	XUCHAR          session_data_desc[MW_MAX_PURCHASE_DATA_SIZE + 10];
	unsigned int    size_of_desc = 0;
    XCONNECTION     x_conn_new;

	/* reset the descriptors */
	memset(session_data_desc,'\0', MW_MAX_PURCHASE_DATA_SIZE + 10);
	memset(session_id_desc,  '\0', SESSION_ID_DESCRIPTOR_SIZE);

    stat = TranslateXconnection(x_connection, &x_conn_new);
    if(stat != XSTATUS_OK)
    {
        return XSTATUS_ERROR;
    }

    if(callback_func == IMPEXP_VER_INVALID)
    {
		XDEBUG_FLD_LOG_0(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"API IMPEXP_VERIFIER_RECM_2_PECM failed!!!, callback_func is null");
        return  XSTATUS_ERROR;
    }

	/* Create a new context for the session. */
	stat = NDS_IPTV_OpenSessionContext(&Impexp_ver_data.session_ver_info.context_handle);
	if((stat != XSTATUS_OK) || 
       (Impexp_ver_data.session_ver_info.context_handle == IMPEXP_VER_INVALID))
	{
		XDEBUG_FLD_LOG_2(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"API NDS_IPTV_OpenSessionContext failed!!!, context_handle = '%d', status='%d'", Impexp_ver_data.session_ver_info.context_handle, stat);
		return	stat;
	}

	/* Set the context parameters */
	stat = NDS_IPTV_SetContextParams(Impexp_ver_data.session_ver_info.context_handle,
									 NDS_IPTV_PDL,
									 &Impexp_ver_data.notify_func_table);

	if(stat != XSTATUS_OK )
	{
		XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"API NDS_IPTV_SetContextParams failed!!!, status='%d'", stat);
		return	stat;
	}

	/* Build the descriptors */
    GetSessionID(&Impexp_ver_data.session_ver_info.session_id);
    (*session_id) = Impexp_ver_data.session_ver_info.session_id;
	stat = BuildSessionIdDescriptor  (session_id_desc,    (*session_id), &size_of_desc);
	stat = BuildSessionDataDescriptor(session_data_desc, config_session, &size_of_desc);

	/* The Verifier will start to process the session and when the process finishes the Verifier
	   will call the callback function that is registered in the session context */
	stat = NDS_IPTV_StartSession(IMPEXP_VER_INVALID,				 
								 x_conn_new,          
								 Impexp_ver_data.session_ver_info.context_handle,
								 session_id_desc,
								 session_data_desc,
								 size_of_desc,			
								 client_info);		 

	if(stat != XSTATUS_OK )
	{
        ResetSessionData();
		XDEBUG_FLD_LOG_2(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"API NDS_IPTV_StartSession failed!!!, session_id = '%d', status='%d'", (*session_id), stat);
        return	stat;
	}

    Impexp_ver_data.session_ver_info.callback_func  = callback_func;
    Impexp_ver_data.session_ver_info.client_info    = client_info;

    return	stat;
}

/*!<
	\Description: The Verifier calls this function in response to NDS_IPTV_StartSession call.
 				  This function informs the caller about PDL session status. In case of failure, an error is reported.

	\Parameters:
    session_context_handle - verifier context handle.
    status                 - return status.
    client_info            - client info.

	\Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
void		IMPEXP_VERIFIER_SessionStatusNotify(unsigned long	session_context_handle,
										        unsigned int	status,
										        void*			client_info)
{
    XMSG    msg;

    msg.XCLASS = IMPEXP_VER_MSG_CLASS;
    msg.IMPEXP_VER_MSG_SESSION_ID = Impexp_ver_data.session_ver_info.session_id;

    if(Impexp_ver_data.session_ver_info.context_handle != session_context_handle)
    {
        msg.XTYPE = E_IMPEXP_VER_MSG_INIT_FAILED; 
        msg.IMPEXP_VER_MSG_ERR_ID = IMPEXP_VER_ERR_INVALID_HANDLE;
        
        IMPEXP_SendMessage(&msg);
        XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_LOW_REPORT |   XDEBUG_LABU_MSG_FLAG ,"IMPEXP_VERIFIER_SessionStatusNotify failed!!!, session_id='%d'",  Impexp_ver_data.session_ver_info.session_id);
        return;
    }

    if(status == XSTATUS_OK)
    {
        msg.XTYPE  = E_IMPEXP_VER_MSG_INIT_SUCCESS; 
        msg.IMPEXP_VER_MSG_ERR_ID = 0;

        XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_LOW_REPORT |   XDEBUG_LABU_MSG_FLAG ,"IMPEXP_VERIFIER_SessionStatusNotify success, session_id='%d'",  Impexp_ver_data.session_ver_info.session_id);
    }
    else
    {
        msg.XTYPE = E_IMPEXP_VER_MSG_INIT_FAILED; 
        msg.IMPEXP_VER_MSG_ERR_ID = PrintStartSessionError(status, Impexp_ver_data.session_ver_info.session_id);

        XDEBUG_FLD_LOG_1(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"IMPEXP_VERIFIER_SessionStatusNotify failed!!!!, session_id='%d'", Impexp_ver_data.session_ver_info.session_id);
    }

    IMPEXP_SendMessage(&msg);
}



/*!<
    \Description: Get data from the verifier this data will be stored in the MDI files for playback time. 

    \Parameters:
        \- session_id   - Identifier of a session for subsequent calls.
        \- x_connection - x_connection 
        \- data         - data control pointer { XUCHAR data[CONTROL_PACKET_MAX] }
        \- dataLength   - data  length { CONTROL_PACKET_MAX- 1024 }

    \Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
PUBFUNC XSTATUS  IMPEXP_VERIFIER_RecordGetFixedData(XULONG          session_id,
                                                    XCONNECTION     x_connection,
													XUCHAR*		    data,
													int*		    data_length)
{
	XSTATUS         stat = XSTATUS_OK;
    XCONNECTION     x_conn_new;

    stat = IsValidSession(session_id); // ??? clear content
    if(stat != XSTATUS_OK)
    {
        return XSTATUS_ERROR;
    }

    stat = TranslateXconnection(x_connection, &x_conn_new);
    if(stat != XSTATUS_OK)
    {
        return XSTATUS_ERROR;
    }

	stat = METACA_RecordGetFixedData ( x_conn_new,
                                       IMPEXP_VER_INVALID,
									   data,
									   data_length);

	return  stat;
}


/*===========================================================================*/
/*!<
	\Description: Convert a single RECM payload to PECM payload using the OECM file.
				  The Verifier will be responded by calling the function CAMETA_ExtendedControlFunction.

	\Parameters:
		\- session_id - Identifier of a session for subsequent calls.
		\- recm_data  - recm data.

	\Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
PUBFUNC XSTATUS  IMPEXP_VERIFIER_RECM_2_PECM(XULONG                             session_id,
                                             const IMPEXP_VERIFIER_XECM_DATA*	recm_data)
{
	XSTATUS					stat = XSTATUS_OK;
	CAMETA_REQUEST_PARAMS	cameta_req_data;
	XUCHAR					session_id_desc[SESSION_ID_DESCRIPTOR_SIZE]; 
	unsigned int			size_of_desc;

    if(IsValidSession(session_id) != XSTATUS_OK)
    {
        return  XSTATUS_ERROR;
    }

    if(recm_data == IMPEXP_VER_INVALID)
    {
        XDEBUG_FLD_LOG_0(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"API IMPEXP_VERIFIER_RECM_2_PECM failed!!!, recm_data is null");
        return  XSTATUS_ERROR;
    }

    cameta_req_data.request_id      = recm_data->request_id; 
    cameta_req_data.ecm_pid			= recm_data->ecm_pid; 
    cameta_req_data.ecm_polarity	= recm_data->ecm_polarity;
    cameta_req_data.control_packet_length = recm_data->control_packet_length;
    cameta_req_data.control_packet	= (NDS_BYTE*)recm_data->control_packet;
    cameta_req_data.tag_length		= recm_data->packet_length;
    cameta_req_data.tag				= (NDS_BYTE*)recm_data->packet_no;
    cameta_req_data.index_info      = 0;
    cameta_req_data.index_info_length = 0;

    memset(session_id_desc, '\0', SESSION_ID_DESCRIPTOR_SIZE);
    stat = BuildSessionIdDescriptor(session_id_desc, session_id, &size_of_desc);

    stat  = METACA_ExtendedControlFunction ( Impexp_ver_data.session_ver_info.context_handle,   
                                             METACA_CONVERT_CP,
                                             &cameta_req_data,
                                             session_id_desc,
                                             size_of_desc); 

	if(stat != XSTATUS_OK)
	{
        return  PrintRECM_2_PECMError(stat, session_id);
	}

    XDEBUG_FLD_LOG_2(XDEBUG_LEVEL_LOW_REPORT |   XDEBUG_LABU_MSG_FLAG ,"API IMPEXP_VERIFIER_RECM_2_PECM - Sending pecm request success, session_id='%d' request_id='%d'",  cameta_req_data.request_id, session_id);

    return  stat;
}



/*!<
    \Description: Asynchronous callback function, verifier notify PECM_x payload is ready.

    \Parameters:
        \- context_handle		  - x_connection's verifier context handle.
        \- request_type			  - CAMETA_RET_CONVERTED_CP
        \- request_params		  - request params.
        \- additional_descriptors - session_id descriptor.
        \- additional_descriptors_length - session_id descriptor length.

    \Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
int             CAMETA_ExtendedControlFunction( unsigned long		context_handle, 
                                                unsigned long		request_type,
                                                const CAMETA_REQUEST_PARAMS*	request_params, 
                                                unsigned char*		additional_descriptors,
                                                unsigned long       additional_descriptors_length)
{
    XULONG                      session_id = SESSION_ID_INVALID; 
    IMPEXP_VERIFIER_XECM_DATA   pecm_data;

    /* Get the session_id */
    if(additional_descriptors == IMPEXP_VER_INVALID)
    {
        XDEBUG_FLD_LOG_3(XDEBUG_LEVEL_ERROR | XDEBUG_LABU_MSG_FLAG ,
                         "CAMETA_ExtendedControlFunction - session_ failed!!!!, session_id='%d', request_id='%d', stat='%d'" ,
                         request_params->request_id, session_id, request_params->request_status);
        
        Impexp_ver_data.session_ver_info.callback_func(SESSION_ID_INVALID, 
                                                       &pecm_data, 
                                                       Impexp_ver_data.session_ver_info.client_info, 
                                                       XSTATUS_ERROR);

        return  XSTATUS_ERROR;
    }

    if(additional_descriptors[IMPEXP_DESCRIPTOR_TAG_INDEX] == SESSION_ID_DESC_TAG)
    {
        memcpy(&session_id, &additional_descriptors[IMPEXP_DESCRIPTOR_PAYLOAD_INDEX], additional_descriptors[IMPEXP_DESCRIPTOR_LENGTH_INDEX]);
    }

    if((request_params->request_status == XSTATUS_OK) && 
       (IsValidSession(session_id) == XSTATUS_OK))
    {
        pecm_data.request_id		= request_params->request_id;
        pecm_data.ecm_pid			= request_params->ecm_pid; 
        pecm_data.ecm_polarity		= request_params->ecm_polarity;
        pecm_data.control_packet_length = request_params->control_packet_length;
        pecm_data.control_packet	= (XCHAR*)request_params->control_packet;
        pecm_data.packet_length		= request_params->tag_length;
        pecm_data.packet_no			= (XCHAR*)request_params->tag;
        pecm_data.request_status    = request_params->request_status;

        Impexp_ver_data.session_ver_info.callback_func( session_id,
                                                        &pecm_data,
                                                        Impexp_ver_data.session_ver_info.client_info, 
                                                        XSTATUS_OK);

        XDEBUG_FLD_LOG_2(XDEBUG_LEVEL_LOW_REPORT |   XDEBUG_LABU_MSG_FLAG ,"CAMETA_ExtendedControlFunction - PECM is ready, session_id='%d' request_id='%d'" ,request_params->request_id, session_id);
        
        return  XSTATUS_OK;
    }
    else
    {
        Impexp_ver_data.session_ver_info.callback_func(session_id, 
                                                       &pecm_data, 
                                                       Impexp_ver_data.session_ver_info.client_info, 
                                                       request_params->request_status);

        XDEBUG_FLD_LOG_3(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"CAMETA_ExtendedControlFunction - PECM failed!!!!, session_id='%d', request_id='%d', stat='%d'" ,request_params->request_id, session_id, request_params->request_status);
        
        return  XSTATUS_ERROR;
    }
}


/*===========================================================================*/
/*!<
    \Description: Deallocate a session. All resources associated with this session will be freed. 

    \Parameters:
         \- session_id - Session identifier for subsequent calls.

    \Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
PUBFUNC XSTATUS IMPEXP_VERIFIER_ReleaseSession(XULONG   session_id)
{
	XSTATUS     stat = XSTATUS_OK;

    if(IsValidSession(session_id) != XSTATUS_OK)
    {
        return XSTATUS_ERROR;
    }

    stat = NDS_IPTV_StopSession(Impexp_ver_data.session_ver_info.context_handle);
    if(stat == XSTATUS_OK)
    {
        stat = NDS_IPTV_CloseSessionContext(Impexp_ver_data.session_ver_info.context_handle);
    }

    ResetSessionData();

    if(stat == XSTATUS_OK)
    {
        XDEBUG_FLD_LOG_0(XDEBUG_LEVEL_LOW_REPORT |   XDEBUG_LABU_MSG_FLAG ,"API IMPEXP_VERIFIER_ReleaseSession success.");
    }
    else
    {
        XDEBUG_FLD_LOG_0(XDEBUG_LEVEL_ERROR |   XDEBUG_LABU_MSG_FLAG ,"API IMPEXP_VERIFIER_ReleaseSession failed.");
    }

    return  XSTATUS_OK;
}




/*	compatible msb , lsb 
    ERROR handling 
    standard varibale static,global caps lock , local little
    PrintStartSessionError(int status) /// Number not unique
    fecm 4 bytes
    clear

METACA_RecordGetFixedData ==> Handle_context

    Yehuda- open issues.
    2) Add new xdebug enum : E_XDEBUG_IMPEXP_VERIFIER_FILE_ID  2
    3) Call Init
    3) Update the document - By David.

    PUBFUNC  XSTATUS	BuildSessionDataDescriptor -- > PRVFUNC
*/


