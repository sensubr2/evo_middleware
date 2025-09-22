#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "drm_interface.h"
#include "llt_http_connection.h"
#define SGW_PORT_LEN		5
XDEBUG_DEFINE_FILE(__FILE__, LLT);



extern int http_send_completed;
unsigned long status_flags;
unsigned char       os_err;
//char host[] = "10.36.55.33";
//unsigned short port = 33222;
unsigned long body_len;
unsigned char body[MAX_SAC_HEADER];
char SAC_header[MAX_SAC_HEADER];
unsigned char *double_b;
unsigned char *double_h;				

int cb_func( unsigned long obj_handle);
int cb_func_Maint(unsigned long obj_Maint_handle);

/***********************************************************************/
/**Function:cb_func*****************************************************/
/**This is a call back for the session object notification**************/
/***********************************************************************/

int cb_func( unsigned long obj_handle)
{
	
	if(g_lltSession_sac_data.sac_obj_handle == obj_handle)
	{
		OSSemPost(g_lltSession_sac_data.LLT_sac_sem);
	}
	return NDS_DRM_OK;
}


/***********************************************************************/
/**Function:cb_func_Maint***********************************************/
/**This function is a callback notification for the Maintainence *******/
/**Object***************************************************************/
/***********************************************************************/

int cb_func_Maint(unsigned long obj_Maint_handle)
{
    if(g_lltMaintain_sac_data.sac_obj_handle == obj_Maint_handle)
    	OSSemPost(g_lltMaintain_sac_data.LLT_sac_sem);
    return NDS_DRM_OK;
}



/***********************************************************************/
/**Function:DRM_InterfaceInitSac****************************************/
/*This Function initializes the DRM,Create the Maintenance object*******/
/**Set the Notification for the Maintainence object*********************/
/**Run the DRM afte the notication for Maintainence is set**************/
/***********************************************************************/

int DRM_InterfaceInit(void)
{   
    XDEBUG_DEFINE_FUNC(DRM_InterfaceInit);
	int status=NDS_DRM_FAIL;
	

	
	g_lltMaintain_sac_data.sac_obj_handle=0;
	g_lltSession_sac_data.sac_obj_handle=0;
	
	/*DRM initialization is started*/
	//status=NDS_DrmVerInit(drmParam);


	/*Create the Maintainence Object*/
/*	if(NDS_DRM_OK != status)
	{
		LLT_DRM_DEBUG_PRINT("NDS_DrmVerInit:DRM Initialization Not Successful\n");
		return NDS_DRM_FAIL;
	}
*/	
//	LLT_DRM_DEBUG_PRINT("NDS_DrmVerInit:DRM Initialization was Successful\n");
	status = NDS_CreateMaintenanceObject(&g_lltMaintain_sac_data.sac_obj_handle);

	/*Set the notificatin for the Maintainence Object*/
	if(NDS_DRM_OK != status)
	{
		XDEBUG_ERROR_0(0u,"NDS_CreateMaintenanceObject:Creation of Maintainence object not Successfull");
		return NDS_DRM_FAIL;
	}
        XDEBUG_MILESTONE_0(0u,"NDS_CreateMaintenanceObject:Creation of Maintainence object was Successfull");
		status = NDS_SetObjectClientNotify(g_lltMaintain_sac_data.sac_obj_handle, &cb_func_Maint);
 
	if(NDS_DRM_OK != status)
	{
		XDEBUG_ERROR_0(0u,"NDS_SetObjectClientNotify:Notification to the Maintenece object not Successful");
		return NDS_DRM_FAIL;
	}
	XDEBUG_MILESTONE_0(0u,"NDS_SetObjectClientNotify:Notification to the Maintenece object was Successful\n");
	/*Set the Working path Where the DRM data will be stored*/
	// status= NDS_SetWorkingPath(g_lltMaintain_sac_data.sac_obj_handle,".");
	// if(NDS_DRM_OK != status)
	// {
		// XDEBUG_ERROR_0(0u,"NDS_SetWorkingPath: set working path for DRM  not Successful");
		// return NDS_DRM_FAIL;
	// }
	// XDEBUG_MILESTONE_0(0u,"NDS_SetWorkingPath: set working path for DRM  was Successful");
	//NDS_DrmVerRun();

	/*Block for the response on the Maintainence object*/
	XDEBUG_MILESTONE_0(0u,"Blocking for the response on the Maintainence object");
//	OSSemPend(g_lltMaintain_sac_data.LLT_sac_sem,NO_TIME_OUT,&os_err);
	//status=NDS_GetMaintenanceStatus(g_lltMaintain_sac_data.sac_obj_handle,&status_flags,&reserved);
      XDEBUG_MILESTONE_0(0u,"NDS_GetMaintenanceStatus: returned Successfully");
	/*The status flag implementation will taken in the future*/
	return status;
}

/************************************************************************/
/**Function:DRM_CreateSac()**********************************************/
/**This Function will crate the session Object and initate the **********/
/** for creating the SAC*************************************************/
/************************************************************************/

int DRM_CreateSac(char * host,long port,char * target)
{   
    XDEBUG_DEFINE_FUNC(DRM_CreateSac);
	int status=NDS_DRM_FAIL;
	unsigned long status_reserved;
	//char target[5] = "DRMS";
	/*Create the session Object*/
	status = NDS_CreateSessionObject(&g_lltSession_sac_data.sac_obj_handle);

	/*Set the Notification for the session object*/
	if(NDS_DRM_OK != status)
	{
		XDEBUG_ERROR_0(0u,"NDS_CreateSessionObject:Creation of Session was not successfull");
		return NDS_DRM_FAIL;
	}
	XDEBUG_MILESTONE_0(0u,"NDS_CreateSessionObject:Creation of Session was  successfull");					
	status = NDS_SetObjectClientNotify(g_lltSession_sac_data.sac_obj_handle, &cb_func);
	/*Set the connection properties*/
	if(NDS_DRM_OK != status)
	{
		XDEBUG_ERROR_0(0u,"NDS_SetObjectClientNotify:Setting the Notification for the session object was not successfull");
		return NDS_DRM_FAIL;
	}

	XDEBUG_MILESTONE_0(0u,"NDS_SetObjectClientNotify:Setting the Notification for the session object was successfull");
	status = NDS_SetConnectionProperties(g_lltSession_sac_data.sac_obj_handle, DEFAULT_CONNECTION_TYPE, host, (unsigned short)port, target);

	/*Asking the DRM for connecting to the server*/
	/* The connect to server will finally lead to SAC creation*/
	if(NDS_DRM_OK != status)
	{
		XDEBUG_ERROR_0(0u,"NDS_SetConnectionProperties:Setting the connection properties for the session object was not successfull");
		return NDS_DRM_FAIL;
	}
    XDEBUG_MILESTONE_0(0u,"NDS_SetConnectionProperties:Setting the connection properties for the session object was  successfull");
	status = NDS_ConnectToServer(g_lltSession_sac_data.sac_obj_handle);
	
	/*Blocking for the response from the DRM for the SAC creation*/
	if(NDS_DRM_OK != status)
	{
		XDEBUG_ERROR_0(0u,"NDS_ConnectToServer:SAC creation failed");
		return NDS_DRM_FAIL;
	}
   // LLT_DRM_DEBUG_PRINT("NDS_ConnectToServer:SAC creation passed\n");
	
	XDEBUG_MILESTONE_0(0u,"Blocking for the response on the Session object");
	OSSemPend(g_lltSession_sac_data.LLT_sac_sem,NO_TIME_OUT,&os_err);
	XDEBUG_MILESTONE_0(0u,"Unblocking after receiving the response on the Session object");
	status = NDS_GetSessionStatus(g_lltSession_sac_data.sac_obj_handle, &status_flags, &status_reserved);
    XDEBUG_MILESTONE_0(0u,"NDS_GetSessionStatus returned");
	/*Check the DRM Status and Status flags */
	if ((NDS_DRM_OK == status) && (DRMM_SESSION_STATUS_OK == status_flags))
	{
		XDEBUG_MILESTONE_0(0u,"NDS_GetSessionStatus:NDS. LLT - LLT_Sac_Open SUCCESSED");
		return NDS_DRM_OK;
	}
	
	
	XDEBUG_ERROR_0(0u,"NDS_GetSessionStatus:NDS. LLT - LLT_Sac_Open FAILED");
	
	return NDS_DRM_FAIL;
}


/**Function:DRM_EncryptMessgae******************************************/
/*This Function will initalte the DRM for encrypting the message********/
/***********************************************************************/

int DRM_EncryptMessgae(char * message,char * target_url)
{
	XDEBUG_DEFINE_FUNC(DRM_EncryptMessgae);
	int status=NDS_DRM_FAIL;
	unsigned long url_length;
	//unsigned char target_url[] = 	{"http://10.36.55.33:33222/echo"};
	//strcpy(body,"This message is being sent for Encryption");
	strcpy((char *)body,message);
	url_length=strlen(target_url);
	body_len=strlen((char *)body);

	/*Get the Header length and check for the length of the header */
	/*Call the DRM for protecting the message if the header length is in the range*/
	status = NDS_GetHttpForwardRequestHeaderLen(g_lltSession_sac_data.sac_obj_handle, body_len, url_length, &g_lltSession_sac_data.header_data_length);
	if((status != NDS_DRM_OK)||(g_lltSession_sac_data.header_data_length > LLT_MAX_SAC_HEADER_LENGTH))
	{
		XDEBUG_ERROR_1(0u,"NDS_GetHttpForwardRequestHeaderLen: failed with the Header length =%d",g_lltSession_sac_data.header_data_length);
		return NDS_DRM_FAIL;
	}
	XDEBUG_MILESTONE_1(0u,"NDS_GetHttpForwardRequestHeaderLen: passed with the Header length =%d",g_lltSession_sac_data.header_data_length);
	status = NDS_ProtectHttpForwardRequest(g_lltSession_sac_data.sac_obj_handle, body, body_len, target_url, SAC_header);
	if (status != NDS_DRM_OK)
	{
		XDEBUG_ERROR_0(0u,"NDS_ProtectHttpForwardRequest:Protection of the content was a Failure");
	}
	else {
	XDEBUG_MILESTONE_0(0u,"NDS_ProtectHttpForwardRequest:Protection of the content was succuessfull");
	//LLT_DRM_DEBUG_PRINT("SAC header returned is :%s \n",SAC_header);
	//LLT_DRM_DEBUG_PRINT("Encrypted body returned is :%s \n",body);
	}
	return status;
}

/***********************************************************************/
/**Function:DRM_HttpSendAndReceiveMsg************************************/
/**This Function sends the request to the Headend and waits for the*****/
/**for the response from Headend ***************************************/
/***********************************************************************/
int DRM_HttpSendAndReceiveMsg(char * host,long port,char * message_target )
{ 
    XDEBUG_DEFINE_FUNC(DRM_HttpSendAndReceiveMsg);
	
	http_send_completed=0;
	int send_status=NDS_DRM_FAIL; 	
	
	/*The Implementation of this function is still to be done*/
	int status=NDS_DRM_FAIL;
	//const char *LLT_HEP_Target="echo";
	memset(&g_lltHttp_var,0X00,sizeof(g_lltHttp_var));
	/*Open the HTTP connection*/
	status=LLT_HttpOpenConnection(1,host,(unsigned short)port,(unsigned char *)message_target,&g_lltHttp_var.con_handle);
	if(status!=NDS_DRM_OK)
	{
		XDEBUG_ERROR_0(0u,"HttpOpenConnection:Open connection failed");
		return NDS_DRM_FAIL;
	}

	
	
	strcat((char *)g_lltHttp_var.p_header,SAC_header);
	
	g_lltHttp_var.header_size=strlen((char *)g_lltHttp_var.p_header);
	//LLT_DRM_DEBUG_PRINT("DRM_HttpSendAndReceiveMsg:The total header length to be passed is %d\n",g_lltHttp_var.header_size);
	memcpy((char *)g_lltHttp_var.body,(char *)body,body_len);
	
	//LLT_DRM_DEBUG_PRINT("DRM_HttpSendAndReceiveMsg: The message which is passed is %s\n", g_lltHttp_var.body);
    
	g_lltHttp_var.data_size=body_len;   //strlen((char *)body);
	XDEBUG_MILESTONE_1(0u,"DRM_HttpSendAndReceiveMsg:The length of the body is %d",g_lltHttp_var.data_size);
	/*Send the HTTP request*/
	status=LLT_HttpSendData(g_lltHttp_var.con_handle,g_lltHttp_var.header_size,g_lltHttp_var.p_header,g_lltHttp_var.data_size,g_lltHttp_var.body,HTTP_METHOD_POST);
	if(status!=NDS_DRM_OK)
	{
		XDEBUG_ERROR_0(0u,"HttpSendData:Error in sending/receiving the Data");
		if(!http_send_completed)
		{
           status=LLT_HttpCloseSendRequest(g_lltHttp_var.con_handle);
           status=LLT_HttpCloseConnection(g_lltHttp_var.con_handle);
           return NDS_DRM_FAIL;
		}		
		else
		{
		   XDEBUG_ERROR_0(0u,"HttpSendData FAILED as response's HttpInnerStatus is not HTTP_INNER_STATUS_SUCCESS");
		   XDEBUG_ERROR_0(0u,"Even though we will try to call NDS_RecoverHttpForwardRequest in a few steps from now");
		}
           
	}
    else
	{
	  send_status=NDS_DRM_OK;
	  XDEBUG_MILESTONE_0(0u,"HttpSendData:sending and receiving response was  successfull");
	}
	
    unsigned long con_save=g_lltHttp_var.con_handle;
	memset(&g_lltHttp_var,0X00,sizeof(g_lltHttp_var));	
	g_lltHttp_var.con_handle=con_save;
	/*Receive the HTTP Response*/
	
	double_h=g_lltHttp_var.p_header;
	
	double_b=g_lltHttp_var.body;
	/*Send the HTTP request*/
	
	
      status=LLT_HttpRecvData(g_lltHttp_var.con_handle,&g_lltHttp_var.header_size,&double_h,&g_lltHttp_var.data_size,&double_b);
	 



	if(status!=NDS_DRM_OK)
	{
		XDEBUG_ERROR_0(0u,"HttpRecvData(retrieving reposnse data):Error in retrieving the data");
        status=LLT_HttpCloseSendRequest(g_lltHttp_var.con_handle);
        status=LLT_HttpCloseConnection(g_lltHttp_var.con_handle);
        return NDS_DRM_FAIL;

	}
    XDEBUG_MILESTONE_0(0u,"HttpRecvData(retrieving reposnse data):retrieving the data was successfull");
	XDEBUG_MILESTONE_1(0u,"HttpRecvData: The header length retrieved is %d",g_lltHttp_var.header_size);
		
	/*Copy the Data in the Global varaibles as the close operation will clean up the allocated memory*/
	
	//g_lltHttp_var.p_header[0]='\0';
	//g_lltHttp_var.body[0]='\0';
	memcpy((char *)g_lltHttp_var.p_header,(char *)double_h,g_lltHttp_var.header_size);
	memcpy((char *)g_lltHttp_var.body,(char *)double_b,g_lltHttp_var.data_size);
	
	XDEBUG_HIGH_REPORT_1(0u,"Headers Size:%d", g_lltHttp_var.header_size);
	XDEBUG_HIGH_REPORT_1(0u,"Headers:%s", g_lltHttp_var.p_header);
	XDEBUG_HIGH_REPORT_1(0u,"Data Size:%d", g_lltHttp_var.data_size);
	XDEBUG_HIGH_REPORT_1(0u,"Data:%s", g_lltHttp_var.body);
	print_String_To_Hex(g_lltHttp_var.body,g_lltHttp_var.data_size);
	
	
    if (send_status==NDS_DRM_FAIL)
	{
	  XDEBUG_ERROR_0(0u,"Calling DRM_DecryptMessage which will call NDS_RecoverHttpForwardRequest");
	  DRM_DecryptMessage();
    }
	/*Close the Send and Request Operation*/

          status=LLT_HttpCloseSendRequest(g_lltHttp_var.con_handle);
		if(status!=NDS_DRM_OK)
		{
	        XDEBUG_ERROR_0(0u,"HttpCloseSendRequest:Error in closing send  request");
			status=LLT_HttpCloseConnection(g_lltHttp_var.con_handle);
            return NDS_DRM_FAIL;
		}
		XDEBUG_MILESTONE_0(0u,"HttpCloseSendRequest:closing send  request was successfull");
	status=LLT_HttpCloseConnection(g_lltHttp_var.con_handle);
       if(status!=NDS_DRM_OK)
	   {
            XDEBUG_ERROR_0(0u,"HttpCloseConnection:Error in Closing the Http connection");
	     	return NDS_DRM_FAIL;
          }
       XDEBUG_MILESTONE_0(0u,"HttpCloseConnection: Closing the Http connection was successfull");
	  return send_status;
	  
}


/***********************************************************************/
/**Function:DRM_DecryptMessage******************************************/
/* This Function decrypts the response received from the Headend********/
/***********************************************************************/

int DRM_DecryptMessage(void)
{
	XDEBUG_DEFINE_FUNC(DRM_DecryptMessage);
	int status=NDS_DRM_FAIL;
	
	XDEBUG_HIGH_REPORT_1(0u,"Headers Size:%d", g_lltHttp_var.header_size);
	XDEBUG_HIGH_REPORT_1(0u,"Headers:%s", g_lltHttp_var.p_header);
	XDEBUG_HIGH_REPORT_1(0u,"Data Size:%d", g_lltHttp_var.data_size);
	XDEBUG_HIGH_REPORT_1(0u,"Data:%s", g_lltHttp_var.body);
	print_String_To_Hex(g_lltHttp_var.body,g_lltHttp_var.data_size);
	
	status = NDS_RecoverHttpForwardRequest(g_lltSession_sac_data.sac_obj_handle, g_lltHttp_var.body, &g_lltHttp_var.data_size, (char *)g_lltHttp_var.p_header,0);
	
	if(status != NDS_DRM_OK)
	{
		XDEBUG_ERROR_0(0u,"NDS_RecoverHttpForwardRequest:Recovery of the Protected content was not successfull");
		return NDS_DRM_FAIL;
	}
	XDEBUG_MILESTONE_1(0u,"NDS_RecoverHttpForwardRequest:Recovery of the Protected content was  successfull! decrypted body is: %s",g_lltHttp_var.body);
	return status;
}

void DRM_DestroyObjects(void)
{
 XDEBUG_DEFINE_FUNC(DRM_DestroyObjects);
 int status=NDS_DRM_FAIL;
 if (g_lltMaintain_sac_data.sac_obj_handle!=0)
 {
	status=NDS_DestroyMaintenanceObject ( g_lltMaintain_sac_data.sac_obj_handle );
	if(status != NDS_DRM_OK)

		XDEBUG_ERROR_1(0u,"NDS_DestroyMaintenanceObject for handle %d  was not successfull",g_lltMaintain_sac_data.sac_obj_handle);
	else 
		XDEBUG_MILESTONE_1(0u,"NDS_DestroyMaintenanceObject for handle %d  was successfull",g_lltMaintain_sac_data.sac_obj_handle);		
		
	g_lltMaintain_sac_data.sac_obj_handle=0;	
 }
  
  if (g_lltSession_sac_data.sac_obj_handle!=0)
 {
	status=NDS_DestroySessionObject ( g_lltSession_sac_data.sac_obj_handle );
	if(status != NDS_DRM_OK)

		XDEBUG_ERROR_1(0u,"NDS_DestroySessionObject for handle %d  was not successfull",g_lltSession_sac_data.sac_obj_handle);
	else 
       XDEBUG_MILESTONE_1(0u,"NDS_DestroySessionObject for handle %d  was successfull",g_lltSession_sac_data.sac_obj_handle);		
    
	g_lltSession_sac_data.sac_obj_handle=0;
  }	
 

}
