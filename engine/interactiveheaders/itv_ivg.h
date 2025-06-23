/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     :  iTv Engine
*  Task/Module Name :  interactive Video Guard API Header
*  File Name        :  itv_ivg.h
*  Author           :  Amit Sharma
*  Originated       :  17th July 2007
*  Description      :  This file contains Macro definations for APIs to support
*                      different parameter based iVg verifiere versions for iTVEngine Components.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   amits  $$Date:   Jul 17 2007 20:18:52  $
*
******************************************************************************/

#ifndef __API_IVG_H__
#define __API_IVG_H__

/* Default support for > = iVG Phase 5*/

/************************************************************************************************************************/
/* iVG related APIs */

#ifdef IVG_LEGACY

    #define IVG_QUERYCACONDITION(app_id_desc,ca_data,ca_data_id,request_handle,auxiliary_data) \
            ( iVG_QueryCaCondition(ca_data,ca_data_id,NULL,NULL,request_handle,auxiliary_data) )

    /* To query the application profile in the STB.. */
    #define IVG_GETUSERPROFILE(app_id_desc, application_permission,property_id, property_value_length, property_value)   \
            ( iVG_GetUserProfile( application_permission, property_id, property_value_length, property_value) )

    #define IVG_GETUSERPROFILEURI(app_id_desc, application_permission, uri, property_value_length, property_value ) \
            ( iVG_GetUserProfileURI( app_id_desc, application_permission, uri, property_value_length, property_value ) )

#else /* IVG_LEGACY */

    #define IVG_QUERYCACONDITION(app_id_desc,ca_data,ca_data_id,request_handle,auxiliary_data)      \
            ( iVG_QueryCACondition(app_id_desc,ca_data,ca_data_id,request_handle,auxiliary_data) )

    /* To query the application profile in the STB.. */
    #define IVG_GETUSERPROFILE(app_id_desc, application_permission,property_id, property_value_length, property_value)  \
            ( iVG_GetUserProfile(app_id_desc, application_permission, property_id, property_value_length, property_value) )

    #define IVG_GETUSERPROFILEURI(app_id_desc, application_permission, uri, property_value_length, property_value ) \
            ( iVG_GetUserProfileURI( app_id_desc, application_permission, uri, property_value_length, property_value ) )

#endif /* IVG_LEGACY*/

/********************************************************************************/
/*                                 Bmail API                                                                   */
/********************************************************************************/

#ifdef IVG_LEGACY

    #define IVG_BMAIL_GETNUMEMAILMSG(app_id_desc, application_permission, num_unread_email, total_num_of_email, email_status_handle)   \
            ( iVG_Bmail_GetNumEmailMsg( application_permission, num_unread_email, total_num_of_email, email_status_handle) )

    #define IVG_BMAIL_GETMAILPROPERTIES(app_id_desc, application_permission, email_status_handle, message_index, email_record_size, email_record )   \
            ( iVG_Bmail_GetEmailProperties ( application_permission, email_status_handle, message_index, email_record_size, email_record)  )

    #define IVG_BMAIL_GETEMAILTEXT(app_id_desc, application_permission, email_status_handle, email_id, text_offset, text_length, email_text )   \
            ( iVG_Bmail_GetEmailText( application_permission, email_status_handle, email_id, text_offset, text_length, email_text ) )

    #define IVG_BMAIL_DELETEEMAIL( app_id_desc, application_permission, email_id)  \
            ( iVG_Bmail_DeleteEmail( application_permission, email_id ) )

    #define IVG_BMAIL_MARKEMAILASREAD(app_id_desc, application_permission, email_id)  \
            ( iVG_Bmail_MarkEmailAsRead(application_permission, email_id) )


#else /* IVG_LEGACY */

    #define IVG_BMAIL_GETNUMEMAILMSG(app_id_desc, application_permission, num_unread_email, total_num_of_email, email_status_handle)   \
            ( iVG_Bmail_GetNumEmailMsg(app_id_desc, application_permission, num_unread_email, total_num_of_email, email_status_handle) )

    #define IVG_BMAIL_GETMAILPROPERTIES(app_id_desc, application_permission, email_status_handle, message_index, email_record_size, email_record )  \
            ( iVG_Bmail_GetEmailProperties (app_id_desc, application_permission, email_status_handle, message_index, email_record_size, email_record)  )

    #define IVG_BMAIL_GETEMAILTEXT(app_id_desc, application_permission, email_status_handle, email_id, text_offset, text_length, email_text )   \
            ( iVG_Bmail_GetEmailText( app_id_desc, application_permission, email_status_handle, email_id, text_offset, text_length, email_text ) )

    #define IVG_BMAIL_DELETEEMAIL( app_id_desc, application_permission, email_id)  \
            ( iVG_Bmail_DeleteEmail( app_id_desc, application_permission, email_id ) )

    #define IVG_BMAIL_MARKEMAILASREAD(app_id_desc, application_permission, email_id)  \
            ( iVG_Bmail_MarkEmailAsRead(app_id_desc, application_permission, email_id) )

#endif /* IVG_LEGACY*/


/************************************************************************************************************************/

/*  Store and forward related APIs */

#ifdef IVG_LEGACY

    #define SSFAPI_OPEN( app_id_desc, file_name, mode, media_type, file_handle)  \
            (SsfApi_Open(file_name, mode, media_type, file_handle))

    #define SSFAPI_DELETE(app_id_desc, name, media_type, certificate)   \
            (SsfApi_Delete( name, media_type, certificate))

    #define SSFAPI_GETFORWARDSTATUS(app_id_desc,name,media_type,certificate,status)  \
            ( SsfApi_GetForwardStatus(name,media_type,certificate,status) )

    #define SSFAPI_REQUEST_IMMEDIATE_FORWARD(app_id_desc,name,media_type,certi,rand_depthficate)  \
            ( SsfApi_RequestImmediateForward(name,media_type,certi,rand_depthficate) )

#else /* IVG_LEGACY */

    #define SSFAPI_OPEN( app_id_desc, file_name, mode, media_type, file_handle)  \
            (SsfApi_Open( app_id_desc, file_name, mode, media_type, file_handle))

    #define SSFAPI_DELETE( app_id_desc, name, media_type, certificate)  \
            (SsfApi_Delete(app_id_desc, name, media_type, certificate))

    #define SSFAPI_GETFORWARDSTATUS(app_id_desc,name,media_type,certificate,status)  \
            ( SsfApi_GetForwardStatus(app_id_desc,name,media_type,certificate,status) )

    #define SSFAPI_REQUEST_IMMEDIATE_FORWARD(app_id_desc,name,media_type,certi,rand_depthficate)  \
            ( SsfApi_RequestImmediateForward(app_id_desc,name,media_type,certi,rand_depthficate) )

#endif /* IVG_LEGACY */

#if defined(DEBUG) || defined(_DEBUG) || defined(WIN32)

#ifdef FEATURE_IVG
extern char *APIConvertiVGErrorCodeToString(int code);
extern char *APIConvertSSFAPIErrorCodeToString(int code);
extern char *APIConvertiVGPropertyToString(int code);
#endif /* FEATURE_IVG */

#endif /*#if defined(DEBUG) || defined(_DEBUG)  || defined(WIN32)*/


#endif  /* __API_IVG_H__ */




