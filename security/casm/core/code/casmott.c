/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Viasat OTT
*  Task/Module Name    : casmott.c
*  File Name           :
*  Author              : mohnish makhija
*  Originated          : 16/08/2011
*
*  Description         : Srambled suport for Viasat OTT project
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*
******************************************************************************/
/* General includes */

#include <stdio.h>
#include "string.h"

#if defined (ENABLE_IP_ABR_SCRAMBLED) || defined (ENABLE_DEMUX_SHARING)

#include "type.h"
#include "ucos.h"
#include "coredbg.h"

/*api includes*/
#include "apicagen.h"
#include "apicaprv.h"
#include "apixdbg.h"

#include "_n3t008.h"
#include "n3t009.h"
#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
#include "vgc_drm.h"
#include "vg_common.h"
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */

#include "ndstypes.h"
#include "ca_core.h"
#include "casm_ev.h"
#include "casmott.h"


static CA_SESSION f_ca_sessions[MAX_CA_SESSIONS];

#ifdef ENABLE_DEMUX_SHARING
#define CA_OPEN_SESSION_CONFIG_DESCRIPTOR_LENGTH     (15)
#else
#define CA_OPEN_SESSION_CONFIG_DESCRIPTOR_LENGTH     (9)
#endif


static void  BuildCASessionDescriptor (TAG connection, 
                                                                        TAG shared_xconnection, 
                                                                        UBYTE session_type, 
                                                                        NDS_BYTE *Ca_Session_Desc);
static void GetSessionHandleOfSharedConnection (TAG shared_xconnection,  ULONG *session_handle);
static CA_SESSION* ActionFindCASession(TAG connection);


/*******************************************************************************
 *
 *  Function Name : InitializeCASessions
 *  Description   : This function initializes the CA session
 *
 *  Parameters    : none
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
void InitializeCASessions(void)
{
    UBYTE iter = 0;

    for(iter = 0 ; iter < MAX_CA_SESSIONS ; iter++)
    {
        f_ca_sessions[iter].connection = NULL;
        f_ca_sessions[iter].SessionHandle = CASM_INVALID_SESSION_HANDLE;
    }
}

/*******************************************************************************
 *
 *  Function Name : CA_StartSession
 *  Description   : This function posts message to casm create the CA session
 *
 *  Parameters    : TAG connection:- contains xconnection to be mapped to CA session
 *                                   
 *                         [IN] shared_xconnection - xconnection number of which resources are shared
 *                         [IN] session_type    - session type either NDS_SESSION_TYPE_OTT or 
 *                                                                                 NDS_SESSION_TYPE_BROADCAST
 *  Changes       :  None
 *
 *  Returns       : void
 *
 ******************************************************************************/
void CA_StartSession(TAG connection, TAG shared_xconnection, UBYTE session_type)
{
    CA_PL_SESSION_CREATE ca_session_create_pld;
    STATUS post_status = NOT_OK;

    CASM_DBG((CORE_SEVERITY_ENTRY,
                          INS_FILE_LINE,
                          "CA_StartSession()",
                          "Creating CA session for XConnection = %u\n",connection));

    ca_session_create_pld.connection = connection;
    ca_session_create_pld.shared_xconnection = shared_xconnection;
    ca_session_create_pld.session_type = session_type;
    
    post_status = (STATUS)SendCasmEvent(CA_EV_CREATE_CA_SESSION,&ca_session_create_pld,sizeof(CA_PL_SESSION_CREATE));

    if(post_status != OK)
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL,
                          INS_FILE_LINE,
                          "CA_StartSession()",
                          "Error in postng CA_EV_CREATE_CA_SESSION \n"));
    }

}

/*******************************************************************************
 *
 *  Function Name : CA_EndCASession
 *  Description   : This function posts message to casm to destroy the
 *                  CA session
 *
 *  Parameters    : TAG connection:- contains xconnection to be mapped to
 *                                   casm session
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
void CA_EndCASession(TAG connection)
{
    CA_PL_SESSION_DESTROY ca_session_destroy_pld;
    STATUS post_status = NOT_OK;

    CASM_DBG((CORE_SEVERITY_ENTRY,
                      INS_FILE_LINE,
                      "CA_EndCASession()",
                      "Destroying  CA session for XConnection = %u\n",connection));

    ca_session_destroy_pld.connection = connection;

    post_status = (STATUS)SendCasmEvent(CA_EV_CLOSE_CA_SESSION,&ca_session_destroy_pld,sizeof(CA_PL_SESSION_DESTROY));

    if(post_status != OK)
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL,
                              INS_FILE_LINE,
                              "CA_EndCASession()",
                              "Error in postng CA_EV_CLOSE_CA_SESSION \n"));
    }
}

/*******************************************************************************
 *
 *  Function Name : BuildCASessionDescriptor
 *  Description   : This function builds the ca descipor which basically contains
                            xconnection, session_type and shared_session_handle (only in case resource 
                            sharing)
 *
 *  Parameters    :  TAG connection:- contains xconnection to be mapped to
 *                                   CA session
 *                          [IN] shared_xconnection - xconnection number of which resources are shared
 *                          [IN] session_type    - session type either NDS_SESSION_TYPE_OTT or 
 *                                                          NDS_SESSION_TYPE_BROADCAST
 *
 *  Changes       : None
 *
 *  Returns       : void
 *
 ******************************************************************************/
static void  BuildCASessionDescriptor (TAG connection, 
                                                                        TAG shared_xconnection, 
                                                                        UBYTE session_type, 
                                                                        NDS_BYTE *Ca_Session_Desc)
{
    NDS_USHORT indx=0;
    ULONG session_handle = CASM_INVALID_SESSION_HANDLE;

    /*   DATA_SOURCE_008_DESCRIPTOR_TAG fill up */

    Ca_Session_Desc[indx++] = DATA_SOURCE_008_DESCRIPTOR_TAG;
    Ca_Session_Desc[indx++] = 4;
    Ca_Session_Desc[indx++] = (unsigned char) (((unsigned int)connection & 0xFF000000) >> 24);
    Ca_Session_Desc[indx++] = (unsigned char) (((unsigned int)connection & 0x00FF0000) >> 16);
    Ca_Session_Desc[indx++] = (unsigned char) (((unsigned int)connection & 0x0000FF00) >> 8);
    Ca_Session_Desc[indx++] = (unsigned char) ((unsigned int)connection  & 0x000000FF);

    /* Session type descriptor Fill up 

    SESSION_TYPE_DESCRIPTOR  {          
        descriptor_tag  1   unsigned char   
        descriptor_length   1   unsigned char   
        session_type    1   unsigned char    NDS_SESSION_TYPE_OTT /NDS_SESSION_TYPE_BROADCAST .
    }           
    */

    Ca_Session_Desc[indx++]= SESSION_TYPE_DESCRIPTOR_TAG;
    Ca_Session_Desc[indx++]= 1;
    Ca_Session_Desc[indx++]= session_type;

     /* CR 1273069 - IP PVR - Demux Sharing Support-   SHARED_SESSION_DESCRIPTOR_TAG fill up */
#ifdef ENABLE_DEMUX_SHARING
    GetSessionHandleOfSharedConnection (shared_xconnection, &session_handle);

    if (CASM_INVALID_SESSION_HANDLE != session_handle)
    {
        CASM_DBG((CORE_SEVERITY_ENTRY,
                                  INS_FILE_LINE,
                                  "BuildCASessionDescriptor()",
                                  "Shared  CA Session handle is %d for XConnection  = %u  \n",
                                  session_handle, connection));

        Ca_Session_Desc[indx++] = SHARED_SESSION_DESCRIPTOR_TAG;
        Ca_Session_Desc[indx++] = 4;
        Ca_Session_Desc[indx++] = (unsigned char) ((session_handle & 0xFF000000) >> 24);
        Ca_Session_Desc[indx++] = (unsigned char) ((session_handle & 0x00FF0000) >> 16);
        Ca_Session_Desc[indx++] = (unsigned char) ((session_handle & 0x0000FF00) >> 8);
        Ca_Session_Desc[indx++] = (unsigned char) (session_handle  & 0x000000FF);
    }
#endif

}


/*******************************************************************************
 *
 *  Function Name : CreateCASession
 *  Description      : This function creates the CA session
 *
 *  Parameters    :  TAG connection:- contains xconnection to be mapped to
 *                                   CA session
 *                          [IN] shared_xconnection - xconnection number of which resources are shared
 *                          [IN] session_type    - session type either NDS_SESSION_TYPE_OTT or 
 *                                                          NDS_SESSION_TYPE_BROADCAST
 *
 *  Changes       :
 *
 *  Returns        : void
 *
 ******************************************************************************/
  /* CR1273069 -IP PVR - Demux sharing support */
void    CreateCASession (TAG connection, TAG shared_xconnection, UBYTE session_type)
{
    NDS_ULONG SessionHandle = CASM_INVALID_SESSION_HANDLE;
    NDS_STATUS nds_status = NOT_OK;
    CA_SESSION* ca_session = NULL;
    NDS_BYTE  Ca_Session_Desc[CA_OPEN_SESSION_CONFIG_DESCRIPTOR_LENGTH +1] = {0};  

   CASM_DBG((CORE_SEVERITY_ENTRY,
                          INS_FILE_LINE,
                          "CreateCASession()",
                          "Creating CA Session for XConnection  = %u  shared_xconnection: %u  session_type : %d \n",
                          connection, shared_xconnection, session_type));

    ca_session = AllocNewCASession(connection);
    
    if(ca_session != NULL)
    {
        if(ca_session->connection == NULL)
        {
            /*new session needs to be opened*/
            ca_session->connection = connection;

            BuildCASessionDescriptor (connection, shared_xconnection, session_type, Ca_Session_Desc);

            nds_status = DX_OpenCaSession(&SessionHandle,Ca_Session_Desc,CA_OPEN_SESSION_CONFIG_DESCRIPTOR_LENGTH);

            if(STATUS_OK == nds_status)
            {
                ca_session->SessionHandle = SessionHandle;
               CASM_DBG((CORE_SEVERITY_ENTRY,
                                      INS_FILE_LINE,
                                      "CreateCASession()",
                                      "Created CA Session for XConnection  = %u  SessionHandle = %d \n",
                                      connection, SessionHandle ));

            }
            else
            {
                ca_session->connection  =  NULL;
                
                CASM_DBG((CORE_SEVERITY_CRITICAL,
                          INS_FILE_LINE,
                          "ActionCreateCASession()",
                          "Error in opening the CA session = %d \n",nds_status));
            }
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_HIGH_REPORT,
                      INS_FILE_LINE,
                      "CreateCASession()",
                      "Already created the CA sssion\n"));
        }
    }

}



/*******************************************************************************
 *
 *  Function Name : ActionCreateCASession
 *  Description   : This function creates the CA session
 *
 *  Parameters   : void *payload :- pointer to structure CA_PL_SESSION_CREATE
 *
 *  Changes       :
 *
 *  Returns        : void
 *
 ******************************************************************************/
void ActionCreateCASession(void *payload)
{
    CA_PL_SESSION_CREATE* pld = (CA_PL_SESSION_CREATE*)payload;   

    if(pld != NULL)
    {
        CreateCASession (pld->connection, pld->shared_xconnection, pld->session_type);
    }       
    return;
}
        
/*******************************************************************************
 *
 *  Function Name : AllocNewCASession
 *  Description   : This function allocates a new session slot if the session
 *                  to xconnection mapping has not already been done before
 *
 *  Parameters    : TAG connection :- xconnection to be mapped
 *
 *  Changes       :
 *
 *  Returns       : CA_SESSION* :- valid pointer to CA_SESSION
 *
 ******************************************************************************/
CA_SESSION* AllocNewCASession(TAG  connection)
{
    NDS_UBYTE iter = 0;
    CA_SESSION* ret_session = NULL;

    for(iter = 0 ; iter < MAX_CA_SESSIONS ; iter++)
    {
        if(f_ca_sessions[iter].connection == connection)
        {
            /*if session has already been created then return the session*/
             ret_session = &f_ca_sessions[iter];
             break;
        }
        else if(f_ca_sessions[iter].connection == NULL)
        {
            ret_session = &f_ca_sessions[iter];
        }
    }

    return ret_session;
}

/*******************************************************************************
 *
 *  Function Name : ActionCloseCASession
 *  Description   : This function closes the CA session
 *
 *  Parameters    : TAG connection :- xconnection whose CA session
 *                          needs to be closed
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
void ActionCloseCASession(void* payload)
{
    CA_PL_SESSION_DESTROY* pld = (CA_PL_SESSION_DESTROY*)payload;

    if(pld != NULL)
    {
        CloseCASession (pld->connection);
    }
}
    
/*******************************************************************************
 *
 *  Function Name : CloseCASession
 *  Description      : This function closes the CA session
 *
 *  Parameters     : TAG connection :- xconnection whose CA session
 *                       needs to be closed
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
  /* CR1273069 -IP PVR - Demux sharing support */
void CloseCASession (TAG connection)
{
    NDS_STATUS nds_status = NOT_OK;
    CA_SESSION* this_ca_session = NULL;

    if(connection != NULL)
    {
        this_ca_session = ActionFindCASession (connection);

        if(this_ca_session !=NULL)
        {
            CASM_DBG((CORE_SEVERITY_ENTRY,
                                INS_FILE_LINE,
                                "CloseCASession()",
                                "Closing CA Session for Xconnection  = %u  session_handle: %d \n",
                                connection,
                                this_ca_session->SessionHandle));
        
            nds_status = DX_CloseCaSession (this_ca_session->SessionHandle, NULL, 0);

            if(nds_status != STATUS_OK)
            {
                CASM_DBG((CORE_SEVERITY_CRITICAL,
                            INS_FILE_LINE,
                            "CloseCASession()",
                            "Error in closing the CA session status= %d \n",nds_status));
            }

            this_ca_session->connection = NULL;
            this_ca_session->SessionHandle = CASM_INVALID_SESSION_HANDLE;
        }
        else
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL,
                                INS_FILE_LINE,
                                "CloseCASession()",
                                " CA session  doesnt exits for xconnection : %u \n", connection));

        }
    }
}

/*******************************************************************************
 *
 *  Function Name :  ActionFindCASession
 *  Description   :     Find the CA session that maps to the xconnection param
 *
 *  Parameters    :    TAG connection :- xconnection whose CA session
 *                            needs to be found out
 *
 *  Changes       :
 *
 *  Returns       :       CA_SESSION* :- pointer to a valid CA session
 *
 ******************************************************************************/
static CA_SESSION* ActionFindCASession(TAG connection)
{
    NDS_UBYTE iter = 0;
    CA_SESSION* ret_session = NULL;

    if(connection != NULL)
    {
        for(iter = 0 ; iter < MAX_CA_SESSIONS ; iter++)
        {
            if(f_ca_sessions[iter].connection == connection)
            {
                /*if session has already been created then return the session*/
                 ret_session = &f_ca_sessions[iter];
                 break;
            }
        }
    }

    return ret_session;
}

#endif /* ENABLE_IP_ABR_SCRAMBLED | ENABLE_DEMUX_SHARING */


#ifdef ENABLE_DEMUX_SHARING
/*******************************************************************************
 *
 *  Function Name : GetSessionHandle
 *  Description      : This function returns the session handle of the xconnection whose
                  resources are being shared (producer & demux)
 *
 *  Parameters   : [IN] shared_xconnection - xconnection whose resources are shared
 *                        [OUT] session_handle   - session_handle of the xconnection whose
 *                                              resources are shared
 *  Changes       :
 *
 *  Returns        : void
 *
 ******************************************************************************/
 /* CR 1273069 - IP PVR - Demux Sharing Support */
static void GetSessionHandleOfSharedConnection (TAG shared_xconnection,  ULONG *session_handle)
{
    NDS_UBYTE iter = 0;

    if (NULL != shared_xconnection)
    {
        for(iter = 0 ; iter < MAX_CA_SESSIONS ; iter++)
        {
            if((f_ca_sessions[iter].connection == shared_xconnection) &&
                (CASM_INVALID_SESSION_HANDLE  != f_ca_sessions[iter].SessionHandle))
            {
                /*if session has already been created then return the session*/
                 *session_handle = f_ca_sessions[iter].SessionHandle;
                 break;
            }
        }
    }
}
#endif /* ENABLE_DEMUX_SHARING*/


#ifdef ENABLE_IP_ABR_SCRAMBLED
/*******************************************************************************
 *
 *  Function Name : ActionProcessECMData
 *  Description   : Set the ECM data to th verifier. Also pass the descriptors
 *
 *  Parameters    : void* payload :- contains the ecm data and ecm data len
 *
 *  Changes       :
 *
 *  Returns       : void
 *
 ******************************************************************************/
void ActionProcessECMData(void* payload)
{
    CA_SESSION* ca_session = NULL;
    NDS_STATUS set_ctrl_data_status = NOT_OK;
    UBYTE additional_desc[MAX_SIZE_OF_ECM_DATA_ADDITIONAL_DESC] = {0}; /*40*/
    ULONG additional_desc_len = 0;
    ULONG indx = 0;
    CA_PL_ECM_DATA* ecm_payload_data = (CA_PL_ECM_DATA*)payload;
    TAG xconnection = ecm_payload_data->xconnection;
    NDS_UBYTE* ecm_data = ecm_payload_data->ecm_data;
    NDS_ULONG ecm_data_len = ecm_payload_data->ecm_data_len;

    ca_session = ActionFindCASession(xconnection);

    if(ca_session != NULL)
    {
        /*Control data type descriptor*/
        additional_desc[indx++] = CONTROL_DATA_TYPE_DESCRIPTOR_TAG; /*descriptor tag*/
        additional_desc[indx++] = 1 ; /*descriptor length*/
        additional_desc[indx++] = CONTROL_DATA_TYPE_ECM; /*control data type*/

        /*control data format desciptor*/
        additional_desc[indx++] = CONTROL_DATA_FORMAT_DESCRIPTOR_TAG; /*descriptor tag*/
        additional_desc[indx++] = 1 ; /*descriptor length*/
        additional_desc[indx++] = CONTROL_DATA_FORMAT_DVB_TS; /*control data format*/

        additional_desc[indx++] = PROCESSING_CONTROL_FLAG_DESCRIPTOR_TAG;
        additional_desc[indx++] = 1 ;

        if(ecm_payload_data->request_control_word_status)
        {
              additional_desc[indx++] = 1;
        }
        else
        {
            additional_desc[indx++] = 0;
        }
        
        additional_desc_len = indx;
        
        set_ctrl_data_status = DX_SetControlData(ca_session->SessionHandle,
                                                 ecm_data,
                                                 ecm_data_len,
                                                 (UBYTE*)additional_desc,
                                                 additional_desc_len);

        if(set_ctrl_data_status != STATUS_OK)
        {
            CASM_DBG((CORE_SEVERITY_CRITICAL,
                      INS_FILE_LINE,
                      "ActionProcessECMData()",
                      "Error in setting control data. status= %d \n",set_ctrl_data_status));
        }
    }
    else
    {
        CASM_DBG((CORE_SEVERITY_CRITICAL,
                              INS_FILE_LINE,
                              "ActionProcessECMData()",
                              "Error Not able to find CA session for xconn = %d \n",xconnection));

        
    }

    /*mark the ECM buffer as unused*/
    if(ecm_payload_data->ecm_data_free_cb != NULL)
    {
        ecm_payload_data->ecm_data_free_cb(ecm_payload_data->ecm_buffer_mask);
    }
    
}
/*******************************************************************************
*
*  Function Name :  CA_HandlePrivateECMData
*  Description   :  Handler function for when ecm is acquired
*
*  Parameters    :  [IN] DBM_PL_PRV_SECTION_DATA* ecm_data :- ecm section
*				[IN]TAG xconnection :- xconnection handle
*				[IN]ecm_data_len :- ECM data length
*				[IN]ecm_data_tag :-  memory tag for ecm data allocated in core
*				[IN]ecm_data_free_cb :- callback to free ecm data
*
*  Changes       :  None
*  Returns       :  STATUS :- OK on success and NOT_OK on error
*
******************************************************************************/
USHORT CA_HandlePrivateECMData(TAG xconnection , UBYTE* ecm_data ,
                               ULONG ecm_data_len,UBYTE ecm_buffer_mask,
                               ECM_DATA_FREE_CB ecm_data_free_cb,
                               BOOLEAN request_control_word_status)
{
    STATUS ret_status = NOT_OK;
    CA_PL_ECM_DATA ecm_payload;

    ecm_payload.xconnection = xconnection;
    ecm_payload.ecm_data_len = ecm_data_len;
	ecm_payload.ecm_data = ecm_data;
    ecm_payload.request_control_word_status = request_control_word_status;
	ecm_payload.ecm_data_free_cb = ecm_data_free_cb;
	ecm_payload.ecm_buffer_mask = ecm_buffer_mask;

	if( OK != SendCasmEvent(CA_EV_HANDLE_PRIVATE_ECM_DATA,&ecm_payload,sizeof(CA_PL_ECM_DATA)))
	{
		CASM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
				  "CA_HandlePrivateECMData",
				  "Error in posting CA_EV_HANDLE_PRIVATE_ECM_DATA to CASM task"));			
	}
	else
	{
		ret_status = OK;
	}

    return ret_status;
}

#endif /*ENABLE_IP_ABR_SCRAMBLED*/




