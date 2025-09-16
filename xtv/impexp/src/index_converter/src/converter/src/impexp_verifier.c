/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
 =================================================================================
  \Purpose: Progressive download - ImpExp Interface to the verifier functionality.

 =================================================================================
  VSS file:         $Workfile: impexp_verifier.h $  $Revision: $
  VSS last change:    $Author: dmalki $              $Date: 27/05/07 16:00 $    $Modtime:  $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h> 
#include <string.h> 
#include "xdebug_ng.h"

/* project include files */
#include "impexp_verifier.h"
#include "index_converter_common.h"
#include "xtvser_common.h"
#include "n3t009.h"
#include "vod_api.h"
#ifdef XTVSER_PDL_VGV_SUPPORT
#include "vg_cadrm_types.h"
#include "vg_cadrm_api.h"
#endif

#ifdef XTVSER_FEATURE_VGC_SESSION_SUPPORT
#include "vgc_session.h"
#endif /*XTVSER_FEATURE_VGC_SESSION_SUPPORT*/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, IMPEXP)
XDEBUG_DEFINE_FUNC(Not_Define)

/* Descriptor parts */
#define IMPEXP_DESCRIPTOR_TAG_INDEX      0
#define IMPEXP_DESCRIPTOR_LENGTH_INDEX   1
#define IMPEXP_DESCRIPTOR_PAYLOAD_INDEX  2

#ifdef XTVSER_PDL_VGV_SUPPORT
#define IMPEXP_OPERATION_DESC_LEN           5
#define IMPEXP_MEDIA_CONN_ID_DESC_LEN       4
#define IMPEXP_MEDIA_CONN_ATTR_DESC_LEN     6
#define IMPEXP_SESSION_ID_LEN               4
#define IMPEXP_OECM_FILE_DESC_LEN           18 
#define IMPEXP_DESC_LIST_LENGTH             512
#define IMPEXP_INVALID_CONTEXT_HANDLE       0
#endif


#define SESSION_ID_INVALID               -1
#define MAX_URL_LEN                     100

#define IMPEXP_VER_INVALID      0   /* Illegal impexp_verifier handle value */
#define HTTP_PROTOCOL           1   
#define ADD_DESC_LENGTH         512 
#define PACKET_NO_LEN           8
 
#define RECM_IN_PROGRESS        7 

#define IPTV_FILE_BUFFER_TYPE_POINTER		( 0)
#define IPTV_FILE_BUFFER_TYPE_VALUE		( 1)

#define IMPEXP_MAX_VERF_SESSION INDEX_CONVERTER_MAX_SESSIONS

/* session state */
typedef enum
{
    IMPEXP_VER_UNDEF = 0,
    IMPEXP_VER_START_SESSION,
    IMPEXP_VER_NOTIFY,
    IMPEXP_VER_RELEASE_SESSION

}IMPEXP_VER_STATE;

/* session info */
typedef struct  SESSION_VER_INFO_TAG
{
    IMPEXP_VER_SESSION_ID       session_id;
    XULONG                      context_handle;
#ifdef XTVSER_PDL_VGV_SUPPORT
    XULONG                      clientId;
#endif
    IMPEXP_VER_STATE            last_state;
    void*                       client_info;

}SESSION_VER_INFO;


typedef struct IMPEXP_VER_DATA_TAG
{
    SESSION_VER_INFO         session_ver_info;

    /* Holds all the enteries of the registred functions.*/
    NOTIFY_FUNCTION_ENTRY_0  entry0;
    NOTIFY_FUNCTION_TABLE    notify_func_table;

}IMPEXP_VER_DATA;


static  IMPEXP_VER_DATA      Impexp_ver_data[IMPEXP_MAX_VERF_SESSION];


/*****************************************************************************\
   \Functions prototypes
\*****************************************************************************/

PUBFUNC  void       IMPEXP_VERIFIER_SessionStatusNotify(unsigned long   session_context_handle,
                                                        unsigned int    status,
                                                        void*           client_info);

PUBFUNC  XSTATUS    BuildSessionDataDescriptor (XUCHAR*                 session_data_desc,
                                                SESSION_DATA_CONFIG     session_config,
                                                XCONNECTION             x_connection,
                                                unsigned int*           size_of_desc,
                                                IMPEXP_VER_SESSION_ID   session_id);


PRVFUNC  XSTATUS    ResetSessionData(XUSHORT sessionIndex);
PUBFUNC  XSTATUS    IsValidSession(IMPEXP_VER_SESSION_ID   session_id,XUSHORT sessionIndex);
PRVFUNC  XSTATUS    PrintStartSessionError(XSTATUS  status, IMPEXP_VER_SESSION_ID   session_id);
PRVFUNC  XSTATUS    TranslateXconnection  (XCONNECTION  x_connection, XCONNECTION*  x_conn_new);  
PRVFUNC  XSTATUS    CheckAndUpdateCurrentState(IMPEXP_VER_STATE  current_state,XUSHORT sessionIndex);  
PRVFUNC  XUSHORT 	AllocateSessionIndex();
PRVFUNC  XUSHORT 	SearchForContextHandle(XULONG session_context_handle);
PRVFUNC  XUSHORT 	SearchForSessionHandle(XULONG session_handle);

#ifdef XTVSER_PDL_VGV_SUPPORT
VG_STATUS IMPEXP_VERIFIER_VGSessionStatusNotify (
          VG_ULONG    client_id, 
          VG_ULONG 	  session_handle,                      
          VG_ULONG    notification_type, 
          VG_ULONG 	  desc_list_length,
          VG_UBYTE 	  *desc_list);
#endif

/*****************************************************************************\
   \Functions bodies
\*****************************************************************************/


/*!<
    \Description: Reset session data.

    \Parameters:

    \Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
PRVFUNC  XSTATUS    ResetSessionData(XUSHORT sessionIndex)
{
    XSTATUS  stat = XSTATUS_OK;

    Impexp_ver_data[sessionIndex].session_ver_info.last_state  = IMPEXP_VER_UNDEF; 
    Impexp_ver_data[sessionIndex].session_ver_info.context_handle = IMPEXP_VER_INVALID;
    Impexp_ver_data[sessionIndex].session_ver_info.session_id     = SESSION_ID_INVALID;
    Impexp_ver_data[sessionIndex].session_ver_info.client_info    = IMPEXP_VER_INVALID;

    return  stat;
}


/*!<
    \Description: Is valid session

    \Parameters:
        session_id -

    \Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
PUBFUNC  XSTATUS    IsValidSession(IMPEXP_VER_SESSION_ID    session_id,XUSHORT sessionIndex)
{

    if(Impexp_ver_data[sessionIndex].session_ver_info.context_handle == IMPEXP_VER_INVALID)
    {
        XDEBUG_ERROR_0(XDEBUG_LABU_MSG_FLAG ,"API IsValidSession failed!!!, context_handle is null");
        return  IMPEXP_VER_INVALID_SESSION_ID;
    }

    if((Impexp_ver_data[sessionIndex].session_ver_info.session_id != session_id) ||
       (Impexp_ver_data[sessionIndex].session_ver_info.session_id == SESSION_ID_INVALID))
    {
        XDEBUG_ERROR_1(XDEBUG_LABU_MSG_FLAG ,"API IsValidSession failed!!!, incompatible session_id, session_id='%d' ", session_id);
        return  IMPEXP_VER_INVALID_SESSION_ID;
    }

    return  XSTATUS_OK;
}


/*!<
    \Description: Convert number to msb string.

    \Parameters:
        pInt [in]       -
        pMsbBuffer[out] -
        length[in]      -

    \Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
PKGFUNC  XSTATUS    ConvertNumToMsbString(const void      *pInt,
                                          XUCHAR          *pMsbBuffer,
                                          unsigned int     length)
{
    XSTATUS     status;
    XLONG       intHigh;
    XULONG      intValue;

    /* First convert the integer to a known fixed length. */
	switch (length)
	{
	    case sizeof(XUCHAR):
		    intValue = (XULONG) *((XUCHAR *) pInt);
		    break;

	    case sizeof(XUSHORT):
		    intValue = (XULONG) *((XUSHORT *) pInt);
		    break;

#ifdef ENABLE_LP64_SUPPORT
            case sizeof(int):
                    intValue = *((int *) pInt);
                    break;

#else
	    case sizeof(XULONG):
		    intValue = *((XULONG *) pInt);
		    break;
#endif

	    case sizeof(XI64):
		    /*
		    For XI64, recursively call this function to convert the most
		    significant part, and then continue below to convert the least
		    significant.
		    */
		    XI64GetLong((XI64 *) pInt, &intHigh, &intValue); 
		    if ((status = ConvertNumToMsbString(&intHigh, pMsbBuffer, sizeof(intHigh))) != XSTATUS_OK)
		    {
			    return(status);
		    }
		    pMsbBuffer	+= sizeof(intHigh);
		    length		-= sizeof(intHigh);
		    break;

	    default:
		    XDEBUG_ERROR_1(XDEBUG_LABU_MSG_FLAG , "ConvertNumToMsbString: invalid integer length %u!", length);
		    return  XSTATUS_ERROR;

	}

	/*
	  Now copy the integer into the string, starting from the *least* signficant
	  byte and from the *end* of the string.
	 */
	pMsbBuffer += length;
	while (length-- > 0)
	{
		*(--pMsbBuffer)	= (XUCHAR) (intValue & 0xFF);
		intValue	= intValue >> 8;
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
PRVFUNC     XSTATUS  TranslateXconnection (XCONNECTION  x_connection, XCONNECTION*  x_conn_new)
{
    if(x_connection == XCONNECTION_INVALID)
    {
        (*x_conn_new) = TEMP_X_CONNECTION;
        return  XSTATUS_OK;
    }
    else
    {
        XDEBUG_ERROR_1(XDEBUG_LABU_MSG_FLAG ,"TranslateXconnection- illegal connection, failed!!! , x_connection='%d' ", x_connection);
        XDEBUG_ASSERT(x_connection == XCONNECTION_INVALID);
        return  IMPEXP_VER_TRANSLATE_XCON;
    }
}


/*!<
    \Description: Build session data descriptor

    \Parameters:
        ssn_data_desc -
        session_config    -
        size_of_desc      -
	session_id	      -

    \Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
 PUBFUNC     XSTATUS  BuildSessionDataDescriptor( XUCHAR*                   ssn_data_desc,
                                                  SESSION_DATA_CONFIG       session_config,
                                                  XCONNECTION               x_connection,
                                                  unsigned int*             size_of_desc,
                                                  IMPEXP_VER_SESSION_ID     session_id)
{

	XULONG url_len;
	XULONG fecm_len;
	XULONG OECM_len;
    XULONG file_addr_len = 4; /*File buffer length (4 Bytes)*/ 
    XULONG file_size_len = 4; /*File buffer pointer (4 Bytes)*/
#ifdef XTVSER_PDL_VGV_SUPPORT
    XUCHAR* session_data_desc = ssn_data_desc;
    XCONNECTION temp_xconn = x_connection;
    IMPEXP_VER_SESSION_ID temp_sess_id = session_id;
    XULONG cookie_ssn_idx = (session_id - 1);
    XULONG context_handle = IMPEXP_INVALID_CONTEXT_HANDLE;
    XULONG media_conn_desc_len = IMPEXP_MEDIA_CONN_ATTR_DESC_LEN;
#endif

	(*size_of_desc) = 0;
#ifdef XTVSER_PDL_VGV_SUPPORT 
/* reset the descriptors */
    memset(session_data_desc,'\0', IMPEXP_DESC_LIST_LENGTH);

    /*Operation Descriptor*/
	session_data_desc[IMPEXP_DESCRIPTOR_TAG_INDEX]             = VG_SESSION_OPERATION_DESC_TAG;
	session_data_desc[IMPEXP_DESCRIPTOR_LENGTH_INDEX]          = IMPEXP_OPERATION_DESC_LEN;
    session_data_desc[IMPEXP_DESCRIPTOR_PAYLOAD_INDEX]         = VG_SESSION_OPERATION_RECORD;
    session_data_desc[IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 1]     = VG_SESSION_CONTENT_SOURCE_PDL;
    session_data_desc[IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 2]     = VG_SESSION_CA_PROTECTION;
    session_data_desc[IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 3]     = VG_SESSION_CONTENT_TARGET_LOCAL_STORAGE;
    session_data_desc[IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 4]     = VG_SESSION_CA_PROTECTION;    
    (*size_of_desc) += (IMPEXP_DESCRIPTOR_PAYLOAD_INDEX+IMPEXP_OPERATION_DESC_LEN);

    /*Media Connection Identifier Descriptor*/
    session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_TAG_INDEX]     = VG_SESSION_MEDIA_CONNECTION_DESC_TAG;
    session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_LENGTH_INDEX]  = IMPEXP_MEDIA_CONN_ID_DESC_LEN;
    ConvertNumToMsbString(
						&temp_xconn, 
						&(session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX]), 
						4 );
    (*size_of_desc) += (IMPEXP_DESCRIPTOR_PAYLOAD_INDEX+IMPEXP_MEDIA_CONN_ID_DESC_LEN);

	if ( session_config.OECMdata.data == NULL )
	{
	    /*Asset Identifier Descriptor - 
			No need to pass this desciptor in case where OECM data is pre-downloaded*/
    session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_TAG_INDEX]     = VG_SESSION_ASSET_DESC_TAG;
    session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_LENGTH_INDEX]  = (XUCHAR)session_config.asset_id.length;;
    /* if asset id size is 0, need to add 4 times 0x00 according to Verifier spec */
	if (session_config.asset_id.length == 0) {
		memset(&(session_data_desc[(*size_of_desc)+IMPEXP_DESCRIPTOR_PAYLOAD_INDEX]), 0, 4);
		(*size_of_desc) += (IMPEXP_DESCRIPTOR_PAYLOAD_INDEX+4);
	}
    else {
        memcpy(&(session_data_desc[(*size_of_desc)+IMPEXP_DESCRIPTOR_PAYLOAD_INDEX]), session_config.asset_id.data, session_config.asset_id.length);  
        (*size_of_desc) += (IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + session_config.asset_id.length);
    }
	}

    /*Media Connection Attributes Descriptor*/
    if(session_config.is_clear){
        media_conn_desc_len = (IMPEXP_MEDIA_CONN_ATTR_DESC_LEN*2) ;
    }
    session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_TAG_INDEX]            = VG_SESSION_MEDIA_CONNECTION_ATTRIBUTES_DESC_TAG;
    session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_LENGTH_INDEX]         = media_conn_desc_len;
    session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX]        = VG_SESSION_MEDIA_CONNECTION_EXTERNAL_SESSION_ID_ATTRIBUTE;
    session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 1]    = IMPEXP_SESSION_ID_LEN;
    ConvertNumToMsbString(
						&temp_sess_id, 
						&(session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 2]), 
						4 );

    if(session_config.is_clear){
        session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 6]    =  	VG_SESSION_MEDIA_CONNECTION_CONTEXT_HANDLE_ATTRIBUTE;
        session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 7]    =  	IMPEXP_SESSION_ID_LEN;
        ConvertNumToMsbString(
						&context_handle, 
						&(session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 8]), 
						4 );
        (*size_of_desc) += (IMPEXP_DESCRIPTOR_PAYLOAD_INDEX+IMPEXP_MEDIA_CONN_ATTR_DESC_LEN+6);
    }
    else{
    (*size_of_desc) += (IMPEXP_DESCRIPTOR_PAYLOAD_INDEX+IMPEXP_MEDIA_CONN_ATTR_DESC_LEN);
    }


    if(!(session_config.is_clear)){
        /*Asset OECM File Descriptor for scrambled content only*/
      	/* If oecm data is not downloaded then we have to send the PAS server URL and port address */
      	if ( session_config.OECMdata.data == NULL  )
      	{
      		/* Create PAS descriptor if the url given is not empty. */
      		url_len = (XUCHAR)strlen((const char*)(session_config.url_and_port));  //the url is null terminated string 
      		if(url_len > MAX_URL_LEN)
      		{
      			XDEBUG_ERROR_1( 0u,"Build session descriptor, invalid url length , failed!!!. session_id='%d'", session_id);
      			return  IMPEXP_VER_BUILD_SESSION_DATA;
      		}
      		else if(url_len >0)
      		{
      		    fecm_len = (XULONG)session_config.purchase_data.length; /* we get here always the max value (300), the verifier will manage to know the real length from the descriptor itself */
      		    OECM_len = url_len + fecm_len+ 10; /*additional ten bytes for oecm_url & fecm_payload attr id and attr size*/
      			session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_TAG_INDEX]     = VG_SESSION_OECM_FILE_DESC_TAG;
                  session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_LENGTH_INDEX]  = 0;   /*extended desc length*/
                  ConvertNumToMsbString( &(OECM_len), &(session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX]), 4);
                  session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 4] = VG_SESSION_OECM_FILE_URL_ATTRIBUTE;	
                  ConvertNumToMsbString( &(url_len), &(session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 5]), 4); /*attr size is 32 bits uimsbf*/
      			memcpy(&(session_data_desc[(*size_of_desc)+ IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 9]), session_config.url_and_port, url_len);
                  
      		}
      
              /* Append fecm payload descriptor. */
      		session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + url_len + 9] = VG_SESSION_OECM_FILE_FECM_ATTRIBUTE;
      		ConvertNumToMsbString(&(fecm_len),&(session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + url_len + 10]), 4);
      		memcpy(&(session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + url_len + 14]), session_config.purchase_data.data, fecm_len);  
              (*size_of_desc) += (IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + url_len + fecm_len + 13);
      
      	}
      	else
      	{
      		session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_TAG_INDEX]     = VG_SESSION_OECM_FILE_DESC_TAG;
      		session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_LENGTH_INDEX]  = IMPEXP_OECM_FILE_DESC_LEN;
              session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX] = VG_SESSION_OECM_FILE_DATA_ATTRIBUTE; /* File buffer is a pointer */ 
            ConvertNumToMsbString( &(file_addr_len), &(session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 1]), 4); /*attr size is 32 bits uimsbf*/
      		ConvertNumToMsbString(
      						&session_config.OECMdata.data, 
      						&(session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 5]), 
      						4 );/*Oecm Data is 4 bytes*/
      
              OECM_len = session_config.OECMdata.length;
            session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 9] = VG_SESSION_OECM_FILE_SIZE_ATTRIBUTE; /* Indicates OECM file size */
            ConvertNumToMsbString( &(file_size_len), &(session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 10]), 4); /*attr size is 32 bits uimsbf*/
      		ConvertNumToMsbString(
      						&OECM_len, 
      						&(session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 14 ]), 
      						4 );
              (*size_of_desc) += (IMPEXP_DESCRIPTOR_PAYLOAD_INDEX+IMPEXP_OECM_FILE_DESC_LEN);
      
      	}
    }

    /*Cookie Descriptor - Pass session index needed to process callback which comes too early*/
    session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_TAG_INDEX]            = VG_SESSION_COOKIE_DESC_TAG;
    session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_LENGTH_INDEX]         = IMPEXP_SESSION_ID_LEN;
    ConvertNumToMsbString(
						&cookie_ssn_idx, 
						&(session_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX]), 
						4 );
    (*size_of_desc) += (IMPEXP_DESCRIPTOR_PAYLOAD_INDEX+IMPEXP_SESSION_ID_LEN);

#else
	ssn_data_desc[IMPEXP_DESCRIPTOR_TAG_INDEX]    = IPTV_ASSET_ID_TAG;
	ssn_data_desc[IMPEXP_DESCRIPTOR_LENGTH_INDEX] = (XUCHAR)session_config.asset_id.length;
	memcpy(&(ssn_data_desc[IMPEXP_DESCRIPTOR_PAYLOAD_INDEX]), session_config.asset_id.data, session_config.asset_id.length);  
	(*size_of_desc) = IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + session_config.asset_id.length;

	/* if asset id size is 0, need to add 4 times 0x00 according to Verifier spec */
	if (session_config.asset_id.length == 0) {
		memset(&(ssn_data_desc[IMPEXP_DESCRIPTOR_PAYLOAD_INDEX]), 0, 4);
		(*size_of_desc) += 4;
	}

	/* Create clear\scramble descriptor. */
	ssn_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_TAG_INDEX]     = IPTV_CONTENT_ATTRIBUTES_DESCRIPTOR_TAG;
	ssn_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_LENGTH_INDEX]  = 1;
	ssn_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX] = session_config.is_clear;
	(*size_of_desc) += IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 1;

	/* If oecm data is not downloaded then we have to send the PAS server URL and port address */
	if ( session_config.OECMdata.data == NULL  )
	{
		/* Create PAS descriptor if the url given is not empty. */
		url_len = (XUCHAR)strlen((const char*)(session_config.url_and_port));  //the url is null terminated string 
		if(url_len > MAX_URL_LEN)
		{
			XDEBUG_ERROR_1( 0u,"IMPEXP_VERIFIER_StartNewSession- Build session descriptor, invalid url length , failed!!!. session_id='%d'", session_id);
			return  IMPEXP_VER_BUILD_SESSION_DATA;
		}
		else if(url_len >0)
		{
			ssn_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_TAG_INDEX]     = IPTV_SERVER_CONNECTION_DESCRIPTOR_TAG;
			ssn_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_LENGTH_INDEX]  = url_len + 2;
			ConvertNumToMsbString( &url_len, &(ssn_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX]), 2);
			memcpy( &(ssn_data_desc[(*size_of_desc)+ IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 2]), session_config.url_and_port, url_len);
			(*size_of_desc) += IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + url_len + 2;
		}


		/* RajavelS - 05NOV2009 - For Foxtel, we do not pass this descriptor at the moment. Verifier uses the default values.*/
#ifndef XTVSER_CONFIG_PROJECT_FOXTEL
		ssn_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_TAG_INDEX]     = IPTV_SERVER_COMMUNICATION_PARAMS_DESCRIPTOR_TAG;
		ssn_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_LENGTH_INDEX]  = 4;
		ssn_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX] = HTTP_PROTOCOL;
		ssn_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX+ 1] = 5;
		ssn_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX+ 2] = 0;
		ssn_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX+ 3] = NDS_IPTV_POST;
		(*size_of_desc) += IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 4;
#endif
		/* Create fecm payload descriptor. */
		fecm_len = (XULONG)session_config.purchase_data.length; /* we get here always the max value (300), the verifier will manage to know the real length from the descriptor itself */
		ssn_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_TAG_INDEX]    = FECM_PAYLOAD_DESCRIPTOR_TAG;
		ssn_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_LENGTH_INDEX] = 0;
		ConvertNumToMsbString(&fecm_len,&(ssn_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX]), 4);
		memcpy(&(ssn_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 4]), session_config.purchase_data.data, fecm_len);  
		(*size_of_desc) += IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + fecm_len + 4;
	}
	else
	{
#ifdef	IPTV_OECM_FILE_DESCRIPTOR_TAG
		OECM_len = session_config.OECMdata.length;
		ssn_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_TAG_INDEX]     = IPTV_OECM_FILE_DESCRIPTOR_TAG;
		ssn_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_LENGTH_INDEX]  = 9; /* File buffer type ( 1) + File buffer length (4) + File buffer pointer ( 4 ) */
		ssn_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX]  = IPTV_FILE_BUFFER_TYPE_POINTER; /* File buffer is a pointer */
		ConvertNumToMsbString(
						&OECM_len, 
						&(ssn_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 1 ]), 
						4 );

		ConvertNumToMsbString(
						&session_config.OECMdata.data, 
						&(ssn_data_desc[(*size_of_desc) + IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 1 + 4]), 
						4 );
		(*size_of_desc) += IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + 9;
#endif	//IPTV_OECM_FILE_DESCRIPTOR_TAG	
	}

#endif
	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG ,"Build session data descriptor, success. desc_length='%d'", (*size_of_desc));

	return    XSTATUS_OK;
}

#ifdef XTVSER_PDL_VGV_SUPPORT
/*===========================================================================*/
PRVFUNC void HandleVGSSCommonNotifcation(XULONG desc_list_length, 
                                        XUCHAR* desc_list, 
                                        INDEX_CONVERTER_MESSAGE*    session_msg,
                                        XULONG sessionIndex)
{
    XULONG size_of_desc = 0;
    XULONG desc_tag = desc_list[size_of_desc];
    XUSHORT index = 0;

    while(size_of_desc < desc_list_length)
    {
        switch(desc_tag)
        {
            case VG_SESSION_CA_OPERATION_STATUS_DESC_TAG:
                size_of_desc += (IMPEXP_DESCRIPTOR_PAYLOAD_INDEX+desc_list[IMPEXP_DESCRIPTOR_LENGTH_INDEX]);
                break;

            /* This is added because COOKIE_DESC_TAG is not handled by IMPEX,when Session Notification Descriptors comes for VG session Open*/
            case VG_SESSION_COOKIE_DESC_TAG:
                 size_of_desc += (IMPEXP_DESCRIPTOR_PAYLOAD_INDEX+desc_list[IMPEXP_DESCRIPTOR_LENGTH_INDEX]);
                 break;

            case VG_SESSION_OECM_FILE_PROCESSING_STATUS_DESC_TAG:
                size_of_desc += (IMPEXP_DESCRIPTOR_PAYLOAD_INDEX+desc_list[IMPEXP_DESCRIPTOR_LENGTH_INDEX]);
                break;
                
            case VG_SESSION_OPERATION_STATUS_DESC_TAG:
               
                if(desc_list[size_of_desc+IMPEXP_DESCRIPTOR_PAYLOAD_INDEX+3] == 0)
                {
                    session_msg->type = E_INDEX_CONVERTER_MESSAGE_TYPE_VERIFIER_INIT_DONE; 
                    session_msg->payload1 = sessionIndex;
                }
                else 
                {                            
                    session_msg->type     = E_INDEX_CONVERTER_MESSAGE_TYPE_VERIFIER_INIT_FAILED; 
                    session_msg->payload1 = sessionIndex;
                    session_msg->payload2 = PrintStartSessionError(VG_SESSION_OPERATION_STATUS_FAILURE, Impexp_ver_data[sessionIndex].session_ver_info.session_id);
                }
                size_of_desc += (IMPEXP_DESCRIPTOR_PAYLOAD_INDEX+desc_list[IMPEXP_DESCRIPTOR_LENGTH_INDEX]);
                IndexConverterSendMessage(session_msg);
                break;
                
            case VG_SESSION_UCCS_DESC_TAG:
                for(index = size_of_desc; index<desc_list_length; index++)
                {
                    if(desc_list[index] == VG_SESSION_UCCS_ATTR_CADRM_EXP)
                    {
                        IndexConverterInform(desc_list[index+2], sessionIndex);                                            
                        XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG ,"IMPEXP_VERIFIER_VGSessionStatusNotify got UCCS info!!!!, session_id='%d'", 
                                        Impexp_ver_data[sessionIndex].session_ver_info.session_id);
                        break;               
                    }
                }
                size_of_desc += (IMPEXP_DESCRIPTOR_PAYLOAD_INDEX+desc_list[IMPEXP_DESCRIPTOR_LENGTH_INDEX]);
                break;
                
            default:
                /*If desc_list_length is faulty we don't want to be stuck in the while loop*/
                size_of_desc = desc_list_length;
                break;                
        }
        
        desc_tag = desc_list[size_of_desc]; /*update tag*/

    }

}
#endif

/*!<
    \Description: Create session id descriptor.

    \Parameters:
        session_data_desc -
        session_id          -
        size_of_desc      -

    \Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
 PKGFUNC     XSTATUS  BuildSessionIdDescriptor(XUCHAR*                   session_data_desc,
                                              IMPEXP_VER_SESSION_ID     session_id,
                                              unsigned int*             size_of_desc)
{
    XUCHAR  session_id_len = sizeof(session_id);

    /* Create session_id descriptor. */
    /*Same as Media Connection Attributes Descriptor*/
    session_data_desc[IMPEXP_DESCRIPTOR_TAG_INDEX]      = IPTV_SESSION_ID_TAG;
    session_data_desc[IMPEXP_DESCRIPTOR_LENGTH_INDEX] = session_id_len;
    ConvertNumToMsbString(&session_id, &(session_data_desc[IMPEXP_DESCRIPTOR_PAYLOAD_INDEX]) , session_id_len);
    (*size_of_desc) = IMPEXP_DESCRIPTOR_PAYLOAD_INDEX + session_id_len;

    XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG ,"Build session id descriptor success, desc_length='%d'", (*size_of_desc));

    return    XSTATUS_OK;
}


/*!<
    \Description: Print    start session error.

    \Parameters:
        status -
        session_id	-

    \Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
PRVFUNC  XSTATUS    PrintStartSessionError (XSTATUS    status, IMPEXP_VER_SESSION_ID   session_id)
{
    switch(status)
    {
        case  1:    
            XDEBUG_ERROR_1(XDEBUG_LABU_MSG_FLAG ,"IMPEXP_VERIFIER_SessionStatusNotify- Invalid request signture, failed. session_id='%d'", session_id);
                return XSTATUS_IP_ERR_CA_BAD_CARD;

        case  5:
            XDEBUG_ERROR_1(XDEBUG_LABU_MSG_FLAG ,"IMPEXP_VERIFIER_SessionStatusNotify- Internal XTV server error, failed. session_id='%d'", session_id);
                return  XSTATUS_IP_ERR_CA_CONTENT_NOT_FOUND;
        
        case  6:
            XDEBUG_ERROR_1(XDEBUG_LABU_MSG_FLAG ,"IMPEXP_VERIFIER_SessionStatusNotify- Internal verifier parsing problem, failed. session_id='%d'", session_id);
                return  XSTATUS_IP_ERR_CA_CONTENT_ERROR;
        
        case  8:
            XDEBUG_ERROR_1(XDEBUG_LABU_MSG_FLAG ,"IMPEXP_VERIFIER_SessionStatusNotify- Fail to get the OECM file from the server , failed. session_id='%d'", session_id);
               return  XSTATUS_IP_ERR_CONNECTION_ERROR;

        default:
            XDEBUG_ERROR_1(XDEBUG_LABU_MSG_FLAG ,"IMPEXP_VERIFIER_SessionStatusNotify- Unknown error , failed. session_id='%d'", session_id);
                return  IMPEXP_VER_ERR_UNKWON_ERROR;
    }
}

/*!<
    \Description: Check and update the current state

    \Parameters:
        current_state -

    \Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
PRVFUNC  XSTATUS    CheckAndUpdateCurrentState(IMPEXP_VER_STATE  current_state,XUSHORT sessionIndex)
{
    XSTATUS   stat = XSTATUS_OK;

    XDEBUG_LOW_REPORT_3(0u, "CheckAndUpdateCurrentState called, session_id = '%d', last_state='%d', current_state=%d", 
                     Impexp_ver_data[sessionIndex].session_ver_info.session_id , Impexp_ver_data[sessionIndex].session_ver_info.last_state, current_state);

	/* go to release from any state, for clear with no RECMS and abort */
	if (current_state == IMPEXP_VER_RELEASE_SESSION)
	{
		Impexp_ver_data[sessionIndex].session_ver_info.last_state = IMPEXP_VER_RELEASE_SESSION;
		return stat;
	}

    switch(Impexp_ver_data[sessionIndex].session_ver_info.last_state)
    {
        case IMPEXP_VER_UNDEF:
            if(current_state == IMPEXP_VER_START_SESSION)
            {
                Impexp_ver_data[sessionIndex].session_ver_info.last_state = IMPEXP_VER_START_SESSION;
                return stat;
            }
            break;

        case IMPEXP_VER_START_SESSION:
            if(current_state == IMPEXP_VER_NOTIFY)
            {
                Impexp_ver_data[sessionIndex].session_ver_info.last_state = IMPEXP_VER_NOTIFY;
                return stat;
            }
            break;

        case IMPEXP_VER_RELEASE_SESSION:
            if(current_state != IMPEXP_VER_UNDEF)
            {
                return stat;
            }
            break;
        
        default:
            break;
    }

    return IMPEXP_VER_ERR_ILLEGAL_STATE;
}

PRVFUNC XUSHORT SearchForContextHandle(XULONG session_context_handle)
{


	XUSHORT i;

	for (i = 0; i < IMPEXP_MAX_VERF_SESSION; i++)
	{
		if ( Impexp_ver_data[i].session_ver_info.context_handle == session_context_handle)
		{
				return(i);
		}
	}

	XDEBUG_ASSERT_ZERO("Invalid session_context_handle");

	return IMPEXP_MAX_VERF_SESSION;

}
PRVFUNC XUSHORT AllocateSessionIndex()
{
	XUSHORT i=0;
	for(i=0;i<IMPEXP_MAX_VERF_SESSION;i++)
    {
      if(Impexp_ver_data[i].session_ver_info.session_id == SESSION_ID_INVALID)
      {
       return(i);	
      }
	}
	return(IMPEXP_MAX_VERF_SESSION);
}

PRVFUNC XUSHORT SearchForSessionHandle(XULONG session_handle)
{

	XUSHORT i;

	for (i = 0; i < IMPEXP_MAX_VERF_SESSION; i++)
	{
		if(Impexp_ver_data[i].session_ver_info.session_id == session_handle)
		{
			return(i);
		}
			
	}
	return(IMPEXP_MAX_VERF_SESSION);
	
}

/*!<
    \Description: Define the IMPEXP notify function. Not for VGV support

    \Parameters:
 
    \Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
PUBFUNC XSTATUS        IMPEXP_VERIFIER_Init()
{

    XUSHORT i=0;
    for(i=0;i<IMPEXP_MAX_VERF_SESSION;i++)
    {
     ResetSessionData(i);
#ifndef XTVSER_PDL_VGV_SUPPORT
	 Impexp_ver_data[i].notify_func_table.entry[i].type  = NDS_IPTV_SESSION_STATUS;
	 /* create the entry for the notify function*/

		   Impexp_ver_data[i].entry0.func = (void *)IMPEXP_VERIFIER_SessionStatusNotify;	
		   Impexp_ver_data[i].notify_func_table.entry[0].func  =  Impexp_ver_data[i].entry0.func;
		   Impexp_ver_data[i].notify_func_table.num_of_entries = 1;
#else
     Impexp_ver_data[i].session_ver_info.clientId = IMPEXP_VER_INVALID;
#endif
    }
    return XSTATUS_OK;
}

/*!<
    \Description: 1) Allocate a new session.
                     This session_id is used to identify subsequent calls of the same session. 
                  2) Obtain CA-related data from the XTV Server for each new progressive download session.
                  3) The verifier will respond by calling function NDS_IPTV_CaSessionDataNotify.
                     If VGV Support is enabled, then VGV calls IMPEXP_VERIFIER_VGSessionStatusNotify.

    \Parameters:
        \- session_data  - purchase data, aset_id, url.
        \- session_id    - Identifier of a session for subsequent calls. 
        \- x_connection  - connection
        \- client_info   - client info
 ===========================================================================*/
PUBFUNC    XSTATUS     IMPEXP_VERIFIER_StartNewSession( SESSION_DATA_CONFIG         session_config,
                                                        IMPEXP_VER_SESSION_ID*      session_id,
                                                        XCONNECTION                 x_connection,
                                                        void*                       client_info)
{
    XSTATUS         stat;
	/*Below variables are changed to static for a quick fix to avoid stack corruption, as these var's are
	 *passed to verifier, which works on this data async. Ideally verifier should copy the data to its
	 *local param and process it. static will be removed once the verifier fix is available. Refer 
     *CQ2356863 for details 
	 */	
#ifndef XTVSER_PDL_VGV_SUPPORT
    static XUCHAR          session_id_desc[SESSION_ID_DESCRIPTOR_SIZE]; 
    static XUCHAR          session_data_desc[MW_MAX_PURCHASE_DATA_SIZE + ADD_DESC_LENGTH];
#else
    static XUCHAR          session_data_desc[IMPEXP_DESC_LIST_LENGTH];
    VG_STATUS       vgStatus;
#endif
    unsigned int    size_of_desc = 0;
    XCONNECTION     x_conn_new;
	XUSHORT         session_index = 0xffff;

#ifndef XTVSER_PDL_VGV_SUPPORT
    /* reset the descriptors */
    memset(session_data_desc,'\0', MW_MAX_PURCHASE_DATA_SIZE + ADD_DESC_LENGTH);
    memset(session_id_desc,  '\0', SESSION_ID_DESCRIPTOR_SIZE);
#else
	memset(session_data_desc,'\0', IMPEXP_DESC_LIST_LENGTH);
#endif

    stat = TranslateXconnection(x_connection, &x_conn_new);
    if(stat != XSTATUS_OK)
    {
        return stat;
    }

	session_index=AllocateSessionIndex();
	if(session_index>= IMPEXP_MAX_VERF_SESSION)
	{
	 XDEBUG_ERROR_0(XDEBUG_LABU_MSG_FLAG,"No Verifier Session Free !!!!!");
	 return(XSTATUS_NOT_AVAILABLE);
	}

		Impexp_ver_data[session_index].session_ver_info.session_id = session_index+1;
        (*session_id) = Impexp_ver_data[session_index].session_ver_info.session_id;
#ifndef XTVSER_PDL_VGV_SUPPORT
        stat = CheckAndUpdateCurrentState(IMPEXP_VER_START_SESSION,session_index);
        if(stat != XSTATUS_OK)
        {
            XDEBUG_LOW_REPORT_2(0u, "API IMPEXP_VERIFIER_StartNewSession failed!! illegal sequene call, session_id = '%d', last_state='%d",
                                                         Impexp_ver_data[session_index].session_ver_info.session_id , Impexp_ver_data[session_index].session_ver_info.last_state);
            return stat;
        }

    /* Create a new context for the session. */
    stat = NDS_IPTV_OpenSessionContext(&Impexp_ver_data[session_index].session_ver_info.context_handle);
    if((stat != XSTATUS_OK) || 
       (Impexp_ver_data[session_index].session_ver_info.context_handle == IMPEXP_VER_INVALID))
    {
        XDEBUG_ERROR_2(XDEBUG_LABU_MSG_FLAG ,"API NDS_IPTV_OpenSessionContext failed!!!, context_handle = '%d', status='%d'", Impexp_ver_data[session_index].session_ver_info.context_handle, stat);
        return    stat;
    }

    /* Set the context parameters */
    stat = NDS_IPTV_SetContextParams(Impexp_ver_data[session_index].session_ver_info.context_handle,
                                     (unsigned int)session_config.oecm_type,
                                     &Impexp_ver_data[session_index].notify_func_table);

    if(stat != XSTATUS_OK)
    {
        XDEBUG_ERROR_1(XDEBUG_LABU_MSG_FLAG ,"API NDS_IPTV_SetContextParams failed!!!, status='%d'", stat);
        return  stat;
    }

    /* Build the session id descriptor */
    stat = BuildSessionIdDescriptor  (session_id_desc,    (*session_id), &size_of_desc);

    /* Build the session data descriptor */
    stat = BuildSessionDataDescriptor(session_data_desc, session_config, x_conn_new, &size_of_desc, (*session_id));
    if(stat != XSTATUS_OK )
    {
        return  stat;
    }

    /* The Verifier will start to process the session and when the process finishes the Verifier
        will call the callback function that is registered in the session context */
    stat = NDS_IPTV_StartSession(IMPEXP_VER_INVALID,
                                 x_conn_new,          
                                 Impexp_ver_data[session_index].session_ver_info.context_handle,
                                 session_id_desc,
                                 session_data_desc,
                                 size_of_desc,
                                 client_info);

    if(stat != XSTATUS_OK )
    {
        ResetSessionData(session_index);
        XDEBUG_ERROR_2( 0u,"API NDS_IPTV_StartSession failed!!!, session_id = '%d', status='%d'", (*session_id), stat);
        return	IMPEXP_VER_START_SESSION_FAILED;
    }

    Impexp_ver_data[session_index].session_ver_info.client_info   = client_info;
#else

    /* Build the session data descriptor */
    stat = BuildSessionDataDescriptor(session_data_desc, session_config, x_conn_new, &size_of_desc, (*session_id));
    if(stat != XSTATUS_OK )
    {
        return  stat;
    }

#ifdef XTVSER_FEATURE_VGC_SESSION_SUPPORT
    /* Register with VGC_Session */
    if(Impexp_ver_data[session_index].session_ver_info.clientId == IMPEXP_VER_INVALID){
       vgStatus = VGC_SESSION_RegisterClient (IMPEXP_VERIFIER_VGSessionStatusNotify, &Impexp_ver_data[session_index].session_ver_info.clientId);
       if(VGC_SESSION_STATUS_OK != vgStatus)
       {
           return XSTATUS_ERROR;
       }
    }

    /* Open new VG_Session */
    vgStatus = VGC_SESSION_Open(Impexp_ver_data[session_index].session_ver_info.clientId,
                          size_of_desc,
                          session_data_desc,
                          &Impexp_ver_data[session_index].session_ver_info.context_handle);
#else
    /* Register with VG_Session */
    if(Impexp_ver_data[session_index].session_ver_info.clientId == IMPEXP_VER_INVALID){
       vgStatus = VG_SESSION_RegisterClient (IMPEXP_VERIFIER_VGSessionStatusNotify, &Impexp_ver_data[session_index].session_ver_info.clientId);
       if(VG_STATUS_OK != vgStatus)
       {
           return XSTATUS_ERROR;
       }
    }

    /* Open new VG_Session */
    vgStatus = VG_SESSION_Open(Impexp_ver_data[session_index].session_ver_info.clientId,
                          size_of_desc,
                          session_data_desc,
                          &Impexp_ver_data[session_index].session_ver_info.context_handle);
#endif/*XTVSER_FEATURE_VGC_SESSION_SUPPORT*/
    if((stat != XSTATUS_OK) || 
       (Impexp_ver_data[session_index].session_ver_info.context_handle == IMPEXP_VER_INVALID))
    {
        ResetSessionData(session_index);
        XDEBUG_ERROR_2(XDEBUG_LABU_MSG_FLAG ,"API VG_Session_Open failed!!!, context_handle = '%d', status='%d'", Impexp_ver_data[session_index].session_ver_info.context_handle, stat);
        return	IMPEXP_VER_START_SESSION_FAILED;
    }
#endif
    XDEBUG_LOW_REPORT_2(0u, "API IMPEXP_VERIFIER_StartNewSession success, session_id = '%d', status='%d'", (*session_id), stat);

    return    stat;
}
/*===========================================================================*/
/*!<
    \Description: Deallocate a session or Close the VG Session. All resources associated with this session will be freed. 

    \Parameters:
         \- session_id - Session identifier for subsequent calls.

    \Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
PUBFUNC XSTATUS IMPEXP_VERIFIER_ReleaseSession(IMPEXP_VER_SESSION_ID   session_id)
{
    XSTATUS     stat = XSTATUS_OK;
	XUSHORT		sessionIndex=IMPEXP_VER_INVALID;
#ifdef XTVSER_PDL_VGV_SUPPORT
    VG_STATUS   vgStatus;
#endif


	sessionIndex=SearchForSessionHandle(session_id);
	if(sessionIndex ==IMPEXP_MAX_VERF_SESSION )
    {
     XDEBUG_LOW_REPORT_0(0u, "API IMPEXP_VERIFIER_ReleaseSession failed!! sessionIndex ==IMPEXP_MAX_VERF_SESSION");
     return(IMPEXP_VER_INVALID_SESSION_ID);
	}
	
    stat = IsValidSession(session_id,sessionIndex);
    if(stat != XSTATUS_OK)
    {
        return stat;
    }
#ifndef XTVSER_PDL_VGV_SUPPORT
    stat = CheckAndUpdateCurrentState(IMPEXP_VER_RELEASE_SESSION,sessionIndex);
    if(stat != XSTATUS_OK)
    {
        XDEBUG_LOW_REPORT_2(0u, "API IMPEXP_VERIFIER_ReleaseSession failed!! illegal sequene call, session_id = '%d', last_state='%d'",
        Impexp_ver_data[sessionIndex].session_ver_info.session_id , Impexp_ver_data[sessionIndex].session_ver_info.last_state);
        return stat;
    }

    stat = NDS_IPTV_StopSession(Impexp_ver_data[sessionIndex].session_ver_info.context_handle);
    
	if(stat == XSTATUS_OK)
    {
        stat = NDS_IPTV_CloseSessionContext(Impexp_ver_data[sessionIndex].session_ver_info.context_handle);
    }
    
	if(stat == XSTATUS_OK) 
	{
		stat = ResetSessionData(sessionIndex);
	}
	
	if(stat == XSTATUS_OK)
    {
        XDEBUG_LOW_REPORT_1(0u, "API IMPEXP_VERIFIER_ReleaseSession success. session_id='%d ", session_id);
    }
    else
    {
        XDEBUG_ERROR_1( 0u,"API IMPEXP_VERIFIER_ReleaseSession failed!!!. session_id='%d ", session_id);
		return IMPEXP_VER_RELEASE_SESSION;
    }
#else
#ifdef XTVSER_FEATURE_VGC_SESSION_SUPPORT
    vgStatus = VGC_SESSION_Close(Impexp_ver_data[sessionIndex].session_ver_info.context_handle);

	if(vgStatus == VGC_SESSION_STATUS_OK)
    {
		stat = ResetSessionData(sessionIndex);
		/*This will reset context handle that we got in VG session open
            VGV however sends notification for that context handle after VG session close in invoked
            TODO: Where to reset session data?*/
	}

	if((vgStatus == VGC_SESSION_STATUS_OK)&&(stat == XSTATUS_OK))
    {
        XDEBUG_LOW_REPORT_1(0u, "API VGC_Session_Close success. session_id='%d ", session_id);
    }
    else
    {
        XDEBUG_ERROR_1( 0u,"API VGC_Session_Close failed!!!. session_id='%d ", session_id);
		return IMPEXP_VER_RELEASE_SESSION;
    }
#else
    vgStatus = VG_SESSION_Close(Impexp_ver_data[sessionIndex].session_ver_info.context_handle);

	if(vgStatus == VG_STATUS_OK)
    {
		stat = ResetSessionData(sessionIndex);
		/*This will reset context handle that we got in VG session open
            VGV however sends notification for that context handle after VG session close in invoked
            TODO: Where to reset session data?*/
	}

	if((vgStatus == VG_STATUS_OK)&&(stat == XSTATUS_OK))
    {
        XDEBUG_LOW_REPORT_1(0u, "API VG_Session_Close success. session_id='%d ", session_id);
    }
    else
    {
        XDEBUG_ERROR_1( 0u,"API VG_Session_Close failed!!!. session_id='%d ", session_id);
		return IMPEXP_VER_RELEASE_SESSION;
    }
#endif /*XTVSER_FEATURE_VGC_SESSION_SUPPORT*/
#endif
    return  stat;
}

/*===========================================================================*/
#ifdef XTVSER_PDL_VGV_SUPPORT
/*!<
    \Description: VG CADRM calls this function in response to VG_Session_Open call.
                  This function informs the caller about OECM file processing status and change in UCCS info. 
                  In case of failure, an error is reported.

    \Parameters:
    client_id - ID of the client associated with the session
    session_handle - Handle of the session the response is sent to
    notification_type - Type of the response. 
    desc_list_length - Length in bytes of the following descriptor list containing response specific information. 
    desc_list - Descriptor list containing response specific information. 
 ===========================================================================*/

VG_STATUS IMPEXP_VERIFIER_VGSessionStatusNotify (
          VG_ULONG    client_id, 
          VG_ULONG 	  session_handle,                      
          VG_ULONG    notification_type, 
          VG_ULONG 	  desc_list_length,
          VG_UBYTE 	  *desc_list)
{

    INDEX_CONVERTER_MESSAGE    session_msg;
 	XUSHORT sessionIndex = IMPEXP_VER_INVALID;
    int i = 0;

    //X_NDS_OS_Time_Delay(50);
    /*CQ 2210442: Since VGV sends notification even before VG_SESSION_Open retruns,
        get the session index from the cookie desc which was passed to VGV while opening session*/
    for(i = 0; i<desc_list_length; i++)
    {
        if(desc_list[i] == VG_SESSION_COOKIE_DESC_TAG){
            sessionIndex = desc_list[i+5]; 
            break;
        }
    }
 
    /*Process callback only if valid for ImpExp*/
    if(client_id == Impexp_ver_data[sessionIndex].session_ver_info.clientId)
    {
    	if(sessionIndex == IMPEXP_MAX_VERF_SESSION)
    	{
    		session_msg.type     = E_INDEX_CONVERTER_MESSAGE_TYPE_VERIFIER_INIT_FAILED; 
            session_msg.payload1 = sessionIndex;
            session_msg.payload2 = IMPEXP_VER_ERR_INVALID_HANDLE;
    	
    	}
    	else
    	{
        	switch(notification_type)
            {
                case VG_SESSION_NOTIFICATION_COMMON:
                    HandleVGSSCommonNotifcation(desc_list_length, desc_list, &session_msg, sessionIndex);
                    break;

                case VG_SESSION_NOTIFICATION_CLOSE_ACK:
                    /*currently doing nothing*/
                    break;
                default:
                    break;
            }

        }
    }    
	return VG_STATUS_OK;
}
#endif

/*!<
    \Description: The Verifier calls this function in response to NDS_IPTV_StartSession call.
                   This function informs the caller about PDL session status. In case of failure, an error is reported.

    \Parameters:
    session_context_handle - verifier context handle.
    status                 - return status.
    client_info            - client info.

    \Returns: XSTATUS_OK or XSTATUS_ERROR
 ===========================================================================*/
#ifndef XTVSER_PDL_VGV_SUPPORT
void        IMPEXP_VERIFIER_SessionStatusNotify(unsigned long   session_context_handle,
                                                unsigned int    status,
                                                void*           client_info)
{
    XSTATUS     stat;
    INDEX_CONVERTER_MESSAGE    session_msg;
 	XUSHORT sessionIndex = 0;

	sessionIndex=SearchForContextHandle(session_context_handle);
	if(sessionIndex == IMPEXP_MAX_VERF_SESSION)
	{
		session_msg.type     = E_INDEX_CONVERTER_MESSAGE_TYPE_VERIFIER_INIT_FAILED; 
        session_msg.payload1 = *((INDEX_CONVERTER_SESSION_HANDLE *)client_info);
        session_msg.payload2 = IMPEXP_VER_ERR_INVALID_HANDLE;
        
        XDEBUG_ERROR_1( 0u,"IMPEXP_VERIFIER_SessionStatusNotify invalid context Handle from Verifier!!! ssession_context_handle='%d'",session_context_handle);
	
	}
	else
	{
	    stat = CheckAndUpdateCurrentState(IMPEXP_VER_NOTIFY,sessionIndex);
	    if(stat != XSTATUS_OK)
	    {
	      XDEBUG_LOW_REPORT_2(0u, "API IMPEXP_VERIFIER_SessionStatusNotify failed!! illegal sequene call, session_id = '%d', last_state='%d",
	                                            Impexp_ver_data[sessionIndex].session_ver_info.session_id , Impexp_ver_data[sessionIndex].session_ver_info.last_state);
	    }
	   
	    if(status == XSTATUS_OK)
	    {
	        session_msg.type = E_INDEX_CONVERTER_MESSAGE_TYPE_VERIFIER_INIT_DONE; 
	        session_msg.payload1 = *((INDEX_CONVERTER_SESSION_HANDLE *)client_info);
	        session_msg.payload2 = 0;

	        XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG ,"IMPEXP_VERIFIER_SessionStatusNotify success, session_id='%d'",  Impexp_ver_data[sessionIndex].session_ver_info.session_id);
	    }
	    else
	    {
	        session_msg.type     = E_INDEX_CONVERTER_MESSAGE_TYPE_VERIFIER_INIT_FAILED; 
			session_msg.payload1 = *((INDEX_CONVERTER_SESSION_HANDLE *)client_info);
	        session_msg.payload2 = PrintStartSessionError(status, Impexp_ver_data[sessionIndex].session_ver_info.session_id);

	        XDEBUG_ERROR_1(XDEBUG_LABU_MSG_FLAG ,"IMPEXP_VERIFIER_SessionStatusNotify failed!!!!, session_id='%d'", Impexp_ver_data[sessionIndex].session_ver_info.session_id);
	    }
	}

    IndexConverterSendMessage(&session_msg);
}
#endif
/*
    Unique_session_id
    ERROR handling 
    Odd- 0 / Even- 1  ??
    STATUS_NO_FREE_CONTEXT
    Http_Protocol
    index_info

    Add new xdebug enum : E_XDEBUG_IMPEXP_VERIFIER_FILE_ID  2
    Update the document - By David.
    const   PUBFUNC  XSTATUS    BuildSessionDataDescriptor -- > PRVFUNC
*/



