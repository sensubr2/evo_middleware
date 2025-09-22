#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "new_drm_interface.h"
#include "llt_http_connection.h"
#define SGW_PORT_LEN		5
XDEBUG_DEFINE_FILE(__FILE__, LLT);


int http_send_completed;
uint32_t status_flags;
uint32_t reserved;
unsigned char       os_err;
//char host[] = "10.36.55.33";
//unsigned short port = 33222;
uint32_t body_len;
uint8_t body[MAX_SAC_HEADER];
uint8_t SAC_header[MAX_SAC_HEADER];
uint8_t* body_pointer[1];
uint32_t data_item_len[1];
unsigned char *double_b;
unsigned char *double_h;		
#define NDS_DRM_OK				0
#define NDS_DRM_FAIL			1		

LLT_SAC_Object* gpSacData;


typedef enum {
	HTTP_INNER_STATUS_SUCCESS = 0,			    /* start from 100 to make sure there are no implicit casts of return types. 
													All statuses that count as success go here */
	HTTP_INNER_STATUS_INVALID_PARAMS,			/* all errors independent of actual http performance are invalid params, except missing user credentials.
													They are based on internal wrong usage, such as invalid handle */
	HTTP_INNER_STATUS_MISSING_USER_CRED,		/* This status indicates that we couldn't retrieve the user credentials. Returned currently only by SacPort_GetSac1Params
													in certain projects. This error is independent of actual http performance, it's internal */
	HTTP_INNER_STATUS_PROTOCOL_FAILED,			/* This error means the http couldn't perform the send request, or received nothing in return (no http code).
													For example if the connection cable is unplugged */
	HTTP_INNER_STATUS_SECURITY_ERROR,			/* 401 error, usually means the credentials are wrong */
	HTTP_INNER_STATUS_TARGET_NOT_FOUND,			/* 404 error, means the target url for the back server is wrong */
	HTTP_INNER_STATUS_SERVER_BUSY,				/* 503 from the SGW */
	HTTP_INNER_STATUS_INTERNAL_SERVER_ERROR,	/* 500 which is any unexpected error at the HE */
	HTTP_INNER_STATUS_GENERAL_ERROR				/* Any http return status that is an error an doesn't fit into another error category */
}HTTP_INNER_STATUS_TYPE;



VGC_DRM_STATUS  new_cb_func_Session(VGC_DRM_HANDLE  session_obj_handle);
VGC_DRM_STATUS  new_cb_func_Maint(VGC_DRM_HANDLE  maint_obj_handle);

/******************************************BEGIN of the New APIs *************************************************/

XSTATUS LLT_VGC_DRM_Activation(LLT_SAC_Object * pSacData) {
	
	XDEBUG_DEFINE_FUNC(LLT_DSAM_Activation);

	if(XSTATUS_OK != LLT_VGC_DRM_Init(pSacData))  {
		XDEBUG_ERROR_0(0u," LLT_VGC_DRM_Activation : LLT_VGC_DRM_Init failed");
		return XSTATUS_ERROR;
	}
	XDEBUG_MILESTONE_0(0u,"LLT_VGC_DRM_Activation : LLT_VGC_DRM_Init passed");
	
	if(XSTATUS_OK != LLT_VGC_DRM_CreateSac(pSacData))  {
		XDEBUG_ERROR_0(0u,"LLT_VGC_DRM_Activation : LLT_VGC_DRM_CreateSac failed");
		return XSTATUS_ERROR;
	}
	XDEBUG_MILESTONE_0(0u,"LLT_VGC_DRM_Activation : LLT_DSAM_CreateActivation_SetupSAC passed");

	if(XSTATUS_OK != LLT_VGC_DRM_Check_SacStatus(pSacData)) {
		XDEBUG_ERROR_0(0u,"LLT_VGC_DRM_Activation :  LLT_VGC_DRM_Check_SacStatus failed");
		return XSTATUS_ERROR;;
	}
	XDEBUG_ERROR_0(0u," LLT_VGC_DRM_Activation :  LLT_VGC_DRM_Check_SacStatus passed");

	return XSTATUS_OK;
	 
}

XSTATUS LLT_VGC_DRM_Init(LLT_SAC_Object * pSacData) {
	
	XDEBUG_DEFINE_FUNC(LLT_VGC_DRM_Init);
	
	pSacData->lltSacSem=OSSemCreate(0);
	if(NULL == pSacData->lltSacSem) {
		XDEBUG_ERROR_0(0u," LLT_VGC_DRM_Init : Creatiion of Semaphore for the SAC Notification failed");	
		return XSTATUS_ERROR;
	}
	pSacData->sacNotify = &LLT_VGC_DRM_Session_Callback;
	pSacData->urlType = VGC_DEFAULT_AUTHENTICATION_URL_TYPE;
	gpSacData = pSacData;		

	return XSTATUS_OK;
}
  
XSTATUS LLT_VGC_DRM_CreateSac(LLT_SAC_Object * pSacData) {

	VGC_DRM_STATUS status;

	XDEBUG_DEFINE_FUNC(LLT_VGC_DRM_CreateSac);
	
	status = VGC_DRM_Session_CreateObject (&pSacData->sacHandle);
	 if(VGC_DRM_STATUS_OK != status)  {
		LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_Session_CreateObject", pSacData->sacHandle);
		return XSTATUS_ERROR;
	}
	XDEBUG_MILESTONE_1(0u,"LLT_VGC_DRM_CreateSac : VGC_DRM_Session_CreateObject passed. Handle=%d", pSacData->sacHandle);
	
	status = VGC_DRM_SetObjectClientNotify (pSacData->sacHandle, pSacData->sacNotify);
	if(VGC_DRM_STATUS_OK != status) 	{
		LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_SetObjectClientNotify", pSacData->sacHandle);		
		return XSTATUS_ERROR;
	}
	XDEBUG_MILESTONE_0(0u,"LLT_VGC_DRM_CreateSac : VGC_DRM_SetObjectClientNotify  passed");
	
	status = VGC_DRM_Session_SetConnectionProperties (pSacData->sacHandle, pSacData->urlType, (uint8_t *)pSacData->serverHost, pSacData->serverPort, (uint8_t *)pSacData->serverTarget);
	if(VGC_DRM_STATUS_OK != status) 	{
		LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_Session_SetConnectionProperties", pSacData->sacHandle);				
		return XSTATUS_ERROR; 
	}
   	XDEBUG_MILESTONE_0(0u,"LLT_VGC_DRM_CreateSac : VGC_DRM_Session_SetConnectionProperties passed");

	status = VGC_DRM_Session_ConnectToServer (pSacData->sacHandle);
	if(VGC_DRM_STATUS_OK != status) 	{
		LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_Session_ConnectToServer", pSacData->sacHandle);						
		return XSTATUS_ERROR;
	}
		
	return XSTATUS_OK;
}

XSTATUS LLT_VGC_DRM_Check_SacStatus(LLT_SAC_Object * pSacData) {

	VGC_DRM_STATUS status;
	unsigned char       os_err;	
 
	XDEBUG_DEFINE_FUNC(LLT_VGC_DRM_Check_SacStatus);

	XDEBUG_MILESTONE_0(0u,"Blocking for the response on the Session object");
	OSSemPend(pSacData->lltSacSem,  NO_TIME_OUT,  &os_err);
	XDEBUG_MILESTONE_0(0u,"Unblocking after receiving the response on the Session object");
	
	status = VGC_DRM_Session_GetStatus (pSacData->sacHandle, &pSacData->sacStatus, &pSacData->reserved);
	if(VGC_DRM_STATUS_OK != status) 	{
		LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_Session_GetStatus", pSacData->sacHandle);						
		return XSTATUS_ERROR;
	}

	if(XSTATUS_OK != LLT_DRM_Validate_Status(VGC_DRM_SESSION_STATUS, pSacData->sacStatus , "VGC_DRM_Session_GetStatus", pSacData->sacHandle)) 
		return XSTATUS_ERROR;

	return XSTATUS_OK;
}

VGC_DRM_STATUS  LLT_VGC_DRM_Session_Callback(VGC_DRM_HANDLE  sessionObjHandle) {
	
    if(gpSacData->sacHandle== sessionObjHandle)
    	  OSSemPost(gpSacData->lltSacSem);

    return VGC_DRM_STATUS_OK ;
	
}

XSTATUS LLT_VGC_DRM_Deactivation(LLT_SAC_Object * pSacData) {

	VGC_DRM_STATUS status;
	
	XDEBUG_DEFINE_FUNC(LLT_VGC_DRM_Deactivation);	

	status = VGC_DRM_Session_DestroyObject (pSacData->sacHandle);
	 if(VGC_DRM_STATUS_OK != status)  {
		LLT_DRM_Validate_Status(VGC_DRM_ERROR_STATUS, status, "VGC_DRM_Session_DestroyObject", pSacData->sacHandle);
		return XSTATUS_ERROR;
	}
	XDEBUG_MILESTONE_1(0u,"LLT_VGC_DRM_Deactivation : VGC_DRM_Session_DestroyObject passed. Handle=%d", pSacData->sacHandle);
	
	return XSTATUS_OK;
}	


/******************************************END of the New APIs *************************************************/

/***********************************************************************/
/**Function:cb_func*****************************************************/
/**This is a call back for the session object notification**************/
/***********************************************************************/

VGC_DRM_STATUS  new_cb_func_Session(VGC_DRM_HANDLE  session_obj_handle)
{
    if(new_lltSession_data.obj_handle == session_obj_handle)
    	OSSemPost(new_lltSession_data.LLT_sac_sem);
    return VGC_DRM_STATUS_OK ;
}

/***********************************************************************/
/**Function:cb_func_Maint***********************************************/
/**This function is a callback notification for the Maintainence *******/
/**Object***************************************************************/
/***********************************************************************/

VGC_DRM_STATUS  new_cb_func_Maint(VGC_DRM_HANDLE  maint_obj_handle)
{
    if(new_lltMaintain_data.obj_handle == maint_obj_handle)
    	OSSemPost(new_lltMaintain_data.LLT_sac_sem);
    return VGC_DRM_STATUS_OK ;
}



/***********************************************************************/
/**Function:DRM_InterfaceInitSac****************************************/
/*This Function initializes the DRM,Create the Maintenance object*******/
/**Set the Notification for the Maintainence object*********************/
/**Run the DRM afte the notication for Maintainence is set**************/
/***********************************************************************/

VGC_DRM_STATUS New_DRM_InterfaceInit(void)
{
	XDEBUG_DEFINE_FUNC(New_DRM_InterfaceInit);
	VGC_DRM_STATUS status=VGC_DRM_STATUS_OK;

	new_lltMaintain_data.obj_handle=0;
    new_lltSession_data.obj_handle=0;
	//unsigned long reserved;
	/*DRM initialization is started*/
	// status=NDS_DrmVerInit();

    // if(NDS_DRM_OK != status)
	// {
		// LLT_DRM_DEBUG_PRINT("NDS_DrmVerInit:DRM Initialization Not Successful\n");
		// return NDS_DRM_FAIL; 
	// }
	
	// status=NDS_DrmVerRun (void);
	
	// if(NDS_DRM_OK != status)
	// {
		// LLT_DRM_DEBUG_PRINT("NDS_DrmVerRun:DRM Run Not Successful\n");
		// return NDS_DRM_FAIL; 
	// }
	status=VGC_DRM_Init(); 
	if(VGC_DRM_STATUS_OK!= status)
	{
		XDEBUG_ERROR_0(0u,"VGC_DRM_Init: Not Successfull");
		return VGC_DRM_STATUS_FAIL; 
	}
	
	
	/*Create the Maintainence Object*/
//	LLT_DRM_DEBUG_PRINT("NDS_DrmVerInit:DRM Initialization was Successful\n");
	status = VGC_DRM_Maintenance_CreateObject (&new_lltMaintain_data.obj_handle);

	/*Set the notificatin for the Maintainence Object*/
	if(VGC_DRM_STATUS_OK != status)
	{
		XDEBUG_ERROR_0(0u,"VGC_DRM_Maintenance_CreateObject:Creation of Maintenance object not Successfull");
		return VGC_DRM_STATUS_FAIL;
	}
        XDEBUG_MILESTONE_0(0u,"VGC_DRM_Maintenance_CreateObject:Creation of Maintenance object was Successfull");
		status = VGC_DRM_SetObjectClientNotify (new_lltMaintain_data.obj_handle, &new_cb_func_Maint);
 
	if(VGC_DRM_STATUS_OK != status)
	{
		XDEBUG_ERROR_0(0u,"VGC_DRM_SetObjectClientNotify for Maintenance object was not Successful");
		return VGC_DRM_STATUS_FAIL;
	}
	XDEBUG_MILESTONE_0(0u,"VGC_DRM_SetObjectClientNotify for Maintenance object was Successful");
	 status=VGC_DRM_Maintenance_GetStatus( new_lltMaintain_data.obj_handle,&status_flags,&reserved);
     
	 if(VGC_DRM_STATUS_OK != status)
	{
		XDEBUG_ERROR_0(0u,"VGC_DRM_Maintenance_GetStatus was not Successful");
		return VGC_DRM_STATUS_FAIL;
	}
	XDEBUG_MILESTONE_2(0u,"VGC_DRM_Maintenance_GetStatus returned  status_flags : %d ,reserved :%d",status_flags,reserved);
	/*Block for the response on the Maintainence object*/
	//LLT_DRM_DEBUG_PRINT("Blocking for the response on the Maintainence object\n");
//	OSSemPend(g_lltMaintain_sac_data.LLT_sac_sem,NO_TIME_OUT,&os_err);
	//status=NDS_GetMaintenanceStatus(g_lltMaintain_sac_data.sac_obj_handle,&status_flags,&reserved);
     // LLT_DRM_DEBUG_PRINT("NDS_GetMaintenanceStatus: returned Successfully\n");
	/*The status flag implementation will taken in the future*/
	return VGC_DRM_STATUS_OK;
}

/************************************************************************/
/**Function:DRM_CreateSac()**********************************************/
/**This Function will crate the session Object and initate the **********/
/** for creating the SAC*************************************************/
/************************************************************************/

VGC_DRM_STATUS New_DRM_CreateSac(char * host,long port,char * target)
{
	XDEBUG_DEFINE_FUNC(New_DRM_CreateSac);
	VGC_DRM_STATUS status=VGC_DRM_STATUS_OK;
	
	//char target[5] = "DRMS";
	/*Create the session Object*/
	status = VGC_DRM_Session_CreateObject (&new_lltSession_data.obj_handle);
    
	 if(VGC_DRM_STATUS_OK != status)
	{
		XDEBUG_ERROR_0(0u,"VGC_DRM_Session_CreateObject was not Successfull");
		return VGC_DRM_STATUS_FAIL;
	}
	XDEBUG_MILESTONE_0(0u,"VGC_DRM_Session_CreateObject was Successfull");
	status = VGC_DRM_SetObjectClientNotify (new_lltSession_data.obj_handle, &new_cb_func_Session);
 
	if(VGC_DRM_STATUS_OK != status)
	{
		XDEBUG_ERROR_0(0u,"VGC_DRM_SetObjectClientNotify for session object was not Successfull");
		return VGC_DRM_STATUS_FAIL;
	}
	 XDEBUG_MILESTONE_0(0u,"VGC_DRM_SetObjectClientNotify for session object was  Successfull");
	/*Set the Notification for the session object*/
	
	status = VGC_DRM_Session_SetConnectionProperties (new_lltSession_data.obj_handle, VGC_DEFAULT_AUTHENTICATION_URL_TYPE, (uint8_t *)host, (uint16_t  )port, (uint8_t *)target);

	/*Asking the DRM for connecting to the server*/
	/* The connect to server will finally lead to SAC creation*/
	if(VGC_DRM_STATUS_OK != status)
	{
		XDEBUG_ERROR_0(0u,"VGC_DRM_Session_SetConnectionProperties:Setting the connection properties for the session object was not successfull");
		return VGC_DRM_STATUS_FAIL;
	}
    XDEBUG_MILESTONE_0(0u,"VGC_DRM_Session_SetConnectionProperties:Setting the connection properties for the session object was  successfull");
	status = VGC_DRM_Session_ConnectToServer (new_lltSession_data.obj_handle);
	
	/*Blocking for the response from the DRM for the SAC creation*/
	if(VGC_DRM_STATUS_OK != status)
	{
		XDEBUG_ERROR_0(0u,"VGC_DRM_Session_ConnectToServer: failed");
		return VGC_DRM_STATUS_FAIL;
	}
   // LLT_DRM_DEBUG_PRINT("NDS_ConnectToServer:SAC creation passed\n");
	
	XDEBUG_MILESTONE_0(0u,"Blocking for the response on the Session object");
	OSSemPend(new_lltSession_data.LLT_sac_sem,NO_TIME_OUT,&os_err);
	XDEBUG_MILESTONE_0(0u,"Unblocking after receiving the response on the Session object");
	status = VGC_DRM_Session_GetStatus (new_lltSession_data.obj_handle, &status_flags, &reserved);
    XDEBUG_MILESTONE_0(0u,"VGC_DRM_Session_GetStatus returned");
	/*Check the DRM Status and Status flags */
	if ((VGC_DRM_STATUS_OK == status) && (VGC_DRM_SESSION_STATUS_FLAGS_OK == status_flags))
	{
		XDEBUG_MILESTONE_0(0u,"VGC_DRM_Session_GetStatus returned OK status_flags -VGC_DRM_Session_ConnectToServer Was Successfull");
		return VGC_DRM_STATUS_OK;
	}
	
	
	XDEBUG_ERROR_0(0u,"VGC_DRM_Session_GetStatus Failed or returned status_flags were not OK. VGC_DRM_Session_ConnectToServer FAILED");
	
	return VGC_DRM_STATUS_FAIL;
}


/**Function:DRM_EncryptMessgae******************************************/
/*This Function will initalte the DRM for encrypting the message********/
/***********************************************************************/

VGC_DRM_STATUS New_DRM_EncryptMessgae(char * message,char * target_url)
{
	XDEBUG_DEFINE_FUNC(New_DRM_EncryptMessgae);
	VGC_DRM_STATUS status=VGC_DRM_STATUS_OK;
	uint32_t url_length;
	uint32_t number_of_messages=1; 
	 
	//unsigned char target_url[] = 	{"http://10.36.55.33:33222/echo"};
	//strcpy(body,"This message is being sent for Encryption");
	strcpy((char *)body,message);
	url_length=strlen(target_url);
	body_len=strlen((char *)body);
	body_pointer[0]=body;
     data_item_len[0]=(uint32_t)body_len;
	/*Get the Header length and check for the length of the header */
	/*Call the DRM for protecting the message if the header length is in the range*/
	status = VGC_DRM_Session_GetHttpForwardRequestHeaderLen(new_lltSession_data.obj_handle,body_len, url_length, &new_lltSession_data.header_data_length);
	if((status != VGC_DRM_STATUS_OK)||(new_lltSession_data.header_data_length > LLT_MAX_SAC_HEADER_LENGTH))
	{
		XDEBUG_ERROR_1(0u,"VGC_DRM_Session_GetHttpForwardRequestHeaderLen: failed with the Header length =%d",new_lltSession_data.header_data_length);
		return VGC_DRM_STATUS_FAIL;
	}
	XDEBUG_MILESTONE_1(0u,"VGC_DRM_Session_GetHttpForwardRequestHeaderLen: passed with the Header length =%d",new_lltSession_data.header_data_length);
	status = VGC_DRM_Session_ProtectHttpForwardRequest(new_lltSession_data.obj_handle,number_of_messages, body_pointer, data_item_len, (uint8_t* )target_url, SAC_header);
	if (status != VGC_DRM_STATUS_OK)
	{
		XDEBUG_ERROR_0(0u,"VGC_DRM_Session_ProtectHttpForwardRequest:Protection of the content was a Failure");
	}
	else {
	XDEBUG_MILESTONE_0(0u,"VGC_DRM_Session_ProtectHttpForwardRequest:Protection of the content was succuessfull");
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
VGC_DRM_STATUS New_DRM_HttpSendAndReceiveMsg(char * host,long port,char * message_target )
{ 
    XDEBUG_DEFINE_FUNC(New_DRM_HttpSendAndReceiveMsg);
	http_send_completed=0;
	int send_status=VGC_DRM_STATUS_FAIL;
	/*The Implementation of this function is still to be done*/
	int status=NDS_DRM_FAIL;
	//const char *LLT_HEP_Target="echo";
	memset(&new_lltHttp_var,0X00,sizeof(new_lltHttp_var));
	/*Open the HTTP connection*/
	status=LLT_HttpOpenConnection(1,host,(unsigned short)port,(unsigned char*)message_target,&new_lltHttp_var.con_handle);
	if(status!=NDS_DRM_OK)
	{
		XDEBUG_ERROR_0(0u,"HttpOpenConnection:Open connection failed");
		return VGC_DRM_STATUS_FAIL;
	}

	
	
	strcat((char *)new_lltHttp_var.p_header,(char *)SAC_header);
	
	new_lltHttp_var.header_size=strlen((char *)new_lltHttp_var.p_header);
	//LLT_DRM_DEBUG_PRINT("DRM_HttpSendAndReceiveMsg:The total header length to be passed is %d\n",new_lltHttp_var.header_size);
	memcpy((char *)new_lltHttp_var.body,(char *)body,body_len);
	
	//LLT_DRM_DEBUG_PRINT("DRM_HttpSendAndReceiveMsg: The message which is passed is %s\n", new_lltHttp_var.body);
    
	new_lltHttp_var.data_size=body_len;//strlen((char *)body);
	XDEBUG_MILESTONE_1(0u,"DRM_HttpSendAndReceiveMsg:The length of the body is %d",new_lltHttp_var.data_size);
	/*Send the HTTP request*/
	status=LLT_HttpSendData(new_lltHttp_var.con_handle,new_lltHttp_var.header_size,new_lltHttp_var.p_header,new_lltHttp_var.data_size,new_lltHttp_var.body,HTTP_METHOD_POST);
	if(status!=NDS_DRM_OK)
	{
		XDEBUG_ERROR_0(0u,"HttpSendData:Error in sending/receiving the Data");
		if(!http_send_completed)
		{
           status=LLT_HttpCloseSendRequest(new_lltHttp_var.con_handle);
           status=LLT_HttpCloseConnection(new_lltHttp_var.con_handle);
           return VGC_DRM_STATUS_FAIL;
		}
		else
		{
		   XDEBUG_ERROR_0(0u,"HttpSendData FAILED as response's HttpInnerStatus is not HTTP_INNER_STATUS_SUCCESS");
		   XDEBUG_ERROR_0(0u,"Even though we will try to call VGC_DRM_Session_RecoverHttpForwardRequest in a few steps from now");
		
		}
           
	}
	else
	{
	  send_status=VGC_DRM_STATUS_OK;
	  XDEBUG_MILESTONE_0(0u,"HttpSendData:sending and receiving response was  successfull");
	}
	
     unsigned long save_con=new_lltHttp_var.con_handle;
	 memset(&new_lltHttp_var,0X00,sizeof(new_lltHttp_var));     
	 new_lltHttp_var.con_handle=save_con;
	 
	/*Receive the HTTP Response*/
	
	double_h=new_lltHttp_var.p_header;
	
	double_b=new_lltHttp_var.body;
	/*Send the HTTP request*/
	
	
      status=LLT_HttpRecvData(new_lltHttp_var.con_handle,&new_lltHttp_var.header_size,&double_h,&new_lltHttp_var.data_size,&double_b);
	 



	if(status!=NDS_DRM_OK)
	{
		XDEBUG_ERROR_0(0u,"HttpRecvData(retrieving reposnse data):Error in retrieving the data");
		
                status=LLT_HttpCloseSendRequest(new_lltHttp_var.con_handle);
                status=LLT_HttpCloseConnection(new_lltHttp_var.con_handle);
                return VGC_DRM_STATUS_FAIL;

	}
    XDEBUG_MILESTONE_0(0u,"HttpRecvData(retrieving reposnse data):retrieving the data was successfull");
	XDEBUG_MILESTONE_1(0u,"HttpRecvData: The header length retrieved is %d",new_lltHttp_var.header_size);
		
	/*Copy the Data in the Global varaibles as the close operation will clean up the allocated memory*/
	//new_lltHttp_var.p_header[0]='\0';
	//new_lltHttp_var.body[0]='\0';
	memcpy((char *)new_lltHttp_var.p_header,(char *)double_h,new_lltHttp_var.header_size);
	memcpy((char *)new_lltHttp_var.body,(char *)double_b,new_lltHttp_var.data_size);
	
	XDEBUG_HIGH_REPORT_1(0u,"Headers Size:%d", new_lltHttp_var.header_size);
	XDEBUG_HIGH_REPORT_1(0u,"Headers:%s", new_lltHttp_var.p_header);
	XDEBUG_HIGH_REPORT_1(0u,"Data Size:%d", new_lltHttp_var.data_size);
	XDEBUG_HIGH_REPORT_1(0u,"Data:%s", new_lltHttp_var.body);
	print_String_To_Hex(new_lltHttp_var.body,new_lltHttp_var.data_size);
	
	
    if (send_status==VGC_DRM_STATUS_FAIL)
	{
	  XDEBUG_ERROR_0(0u,"Calling New_DRM_DecryptMessage which will call VGC_DRM_Session_RecoverHttpForwardRequest");
	  New_DRM_DecryptMessage();
    }
	      /*Close the Send and Request Operation*/
          status=LLT_HttpCloseSendRequest(new_lltHttp_var.con_handle);
		if(status!=NDS_DRM_OK)
		{
	        XDEBUG_ERROR_0(0u,"HttpCloseSendRequest:Error in closing send  request");
			status=LLT_HttpCloseConnection(new_lltHttp_var.con_handle);
            return VGC_DRM_STATUS_FAIL;
		}
		XDEBUG_MILESTONE_0(0u,"HttpCloseSendRequest:closing send  request was successfull");
	status=LLT_HttpCloseConnection(new_lltHttp_var.con_handle);
       if(status!=NDS_DRM_OK)
	   {
            XDEBUG_ERROR_0(0u,"HttpCloseConnection:Error in Closing the Http connection");
	     	return VGC_DRM_STATUS_FAIL;
          }
       XDEBUG_MILESTONE_0(0u,"HttpCloseConnection: Closing the Http connection was successfull");
	  return send_status;
	  
}


/***********************************************************************/
/**Function:DRM_DecryptMessage******************************************/
/* This Function decrypts the response received from the Headend********/
/***********************************************************************/

VGC_DRM_STATUS New_DRM_DecryptMessage(void)
{
	XDEBUG_DEFINE_FUNC(New_DRM_DecryptMessage);
	
	VGC_DRM_STATUS status=VGC_DRM_STATUS_FAIL; 
	
	XDEBUG_HIGH_REPORT_1(0u,"Headers Size:%d", new_lltHttp_var.header_size);
	XDEBUG_HIGH_REPORT_1(0u,"Headers:%s", new_lltHttp_var.p_header);
	XDEBUG_HIGH_REPORT_1(0u,"Data Size:%d", new_lltHttp_var.data_size);
	XDEBUG_HIGH_REPORT_1(0u,"Data:%s", new_lltHttp_var.body);
	print_String_To_Hex(new_lltHttp_var.body,new_lltHttp_var.data_size);
	
	body_pointer[0]=(uint8_t*)&new_lltHttp_var.body;
	data_item_len[0]=(uint32_t)new_lltHttp_var.data_size;
	status = VGC_DRM_Session_RecoverHttpForwardRequest(new_lltSession_data.obj_handle,1,body_pointer,data_item_len, (uint8_t* )new_lltHttp_var.p_header,0);
	
	if(status != VGC_DRM_STATUS_OK)
	{
		XDEBUG_ERROR_0(0u,"VGC_DRM_Session_RecoverHttpForwardRequest:Recovery of the Protected content was not successfull");
		return VGC_DRM_STATUS_FAIL;
	}
	XDEBUG_MILESTONE_1(0u,"VGC_DRM_Session_RecoverHttpForwardRequest:Recovery of the Protected content was  successfull! decrypted body is: %s ",new_lltHttp_var.body);
	return status;
}

void NEW_DRM_DestroyObjects(void)
{
 XDEBUG_DEFINE_FUNC(NEW_DRM_DestroyObjects);
 
 VGC_DRM_STATUS status=VGC_DRM_STATUS_FAIL;
 if (new_lltMaintain_data.obj_handle!=0)
 {
	status=VGC_DRM_Maintenance_DestroyObject ( new_lltMaintain_data.obj_handle );
	if(status != VGC_DRM_STATUS_OK)

		XDEBUG_ERROR_1(0u,"VGC_DRM_Maintenance_DestroyObject for handle %d  was not successfull",new_lltMaintain_data.obj_handle);
	else 
		XDEBUG_MILESTONE_1(0u,"VGC_DRM_Maintenance_DestroyObject for handle %d  was successfull",new_lltMaintain_data.obj_handle);		
		
	new_lltMaintain_data.obj_handle=0;	
 }
  
  if (new_lltSession_data.obj_handle!=0)
 {
	status=VGC_DRM_Session_DestroyObject( new_lltSession_data.obj_handle );
	if(status != VGC_DRM_STATUS_OK)

		XDEBUG_ERROR_1(0u,"VGC_DRM_Session_DestroyObject for handle %d  was not successfull",new_lltSession_data.obj_handle);
	else 
       XDEBUG_MILESTONE_1(0u,"VGC_DRM_Session_DestroyObject for handle %d  was successfull",new_lltSession_data.obj_handle);		
    
	new_lltSession_data.obj_handle=0;
  }	
 

}

VGC_DRM_STATUS NEW_DRM_Deactivation(void)
{
  XDEBUG_DEFINE_FUNC(NEW_DRM_Deactivation);
  
  VGC_DRM_STATUS status=VGC_DRM_STATUS_FAIL;
  uint32_t res;
  status=VGC_DRM_Maintenance_RequestOperation(VGC_DRM_INVALID_OBJECT_HANDLE, VGC_DRM_MAINTENANCE_OPERATION_FULL_DEACTIVATION, &res);
  if(status != VGC_DRM_STATUS_OK)

		XDEBUG_ERROR_0(0u,"VGC_DRM_Maintenance_RequestOperation-FULL_DEACTIVATION  was not successfull");
  else 
       XDEBUG_MILESTONE_0(0u,"VGC_DRM_Maintenance_RequestOperation-FULL_DEACTIVATION  was successfull");	
  
  return  status;
    
}

VGC_DRM_STATUS NEW_DRM_Terminate(void)
{
  XDEBUG_DEFINE_FUNC(NEW_DRM_Terminate);
  
  VGC_DRM_STATUS status=VGC_DRM_STATUS_FAIL;
  
  status=VGC_DRM_Term();
  if(status != VGC_DRM_STATUS_OK)

		XDEBUG_ERROR_0(0u,"VGC_DRM_Term  was not successfull");
  else 
       XDEBUG_MILESTONE_0(0u,"VGC_DRM_Term  was successfull");	
  
  return  status;
    
}
