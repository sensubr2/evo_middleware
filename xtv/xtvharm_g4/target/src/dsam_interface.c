#include "dsam_interface.h"


OS_EVENT* gLltDsamSemSac;	
OS_EVENT* gLltDsamSemActivation;	


XDEBUG_DEFINE_FILE(__FILE__, LLT);


/******************************************BEGIN of the New APIs defined *************************************************/

XSTATUS LLT_DSAM_Activation(LLT_DSAM_Activation_Object *pLltDsamActivationData) {
	
	XDEBUG_DEFINE_FUNC(LLT_DSAM_Activation);

	if(XSTATUS_OK != LLT_DSAM_Init(pLltDsamActivationData))  {
		XDEBUG_ERROR_0(0u," LLT_DSAM_Activation : LLT_DSAM_Init failed");
		return XSTATUS_ERROR;
	}
	XDEBUG_MILESTONE_0(0u,"LLT_DSAM_Activation : LLT_DSAM_Init passed");
	
	if(XSTATUS_OK != LLT_DSAM_CreateActivation_SetupSAC(pLltDsamActivationData))  {
		XDEBUG_ERROR_0(0u,"LLT_DSAM_Activation : LLT_DSAM_CreateActivation_SetupSAC failed");
		return XSTATUS_ERROR;
	}
	XDEBUG_MILESTONE_0(0u,"LLT_DSAM_Activation : LLT_DSAM_CreateActivation_SetupSAC passed");

	if(XSTATUS_OK != LLT_DSAM_Activation_SAC_Status(pLltDsamActivationData)) {
		XDEBUG_ERROR_0(0u,"LLT_DSAM_Activation :  LLT_DSAM_Activation_SAC_Status failed");
		return XSTATUS_ERROR;;
	}
	XDEBUG_ERROR_0(0u," LLT_DSAM_Activation :  LLT_DSAM_Activation_SAC_Status passed");

	return XSTATUS_OK;
	 
}

XSTATUS LLT_DSAM_Init(LLT_DSAM_Activation_Object *pLltDsamActivationData) {

	XDEBUG_DEFINE_FUNC(LLT_DSAM_Init);
	
#if 0
	ret = VGC_DSAM_Init();
	if(VGC_DSAM_STATUS_OK != ret) {
		XDEBUG_ERROR_0(0u,"VGC_DSAM_Init Failed");
		return XSTATUS_ERROR;
	}
#endif	

	XDEBUG_MILESTONE_0(0u,"Creating the Semaphore for the DSAM SAC Status Notification");	
	pLltDsamActivationData->lltDsamSemSac= OSSemCreate(0);
	if(NULL == pLltDsamActivationData->lltDsamSemSac) {
		XDEBUG_ERROR_0(0u," LLT_DSAM_Init : Creatiion of Semaphore for DSAM SAC Status Notification failed");	
		return XSTATUS_ERROR;
	}
	gLltDsamSemSac =  pLltDsamActivationData->lltDsamSemSac;

	XDEBUG_MILESTONE_0(0u,"Creating the Semaphore for the DSAM Activation Status Notification");	
	pLltDsamActivationData->lltDsamSemActivation= OSSemCreate(0);
	if(NULL == pLltDsamActivationData->lltDsamSemActivation) {
		XDEBUG_ERROR_0(0u," LLT_DSAM_Init : Creatiion of Semaphore for DSAM Activation Status Notification failed");	
		return XSTATUS_ERROR;
	}
	gLltDsamSemActivation =  pLltDsamActivationData->lltDsamSemActivation;
	
	
	pLltDsamActivationData->dsamNotify = &DSAM_Activation_Calback;
	pLltDsamActivationData->sacData.urlType = VGC_DEFAULT_AUTHENTICATION_URL_TYPE;
	
	return XSTATUS_OK;
}

XSTATUS LLT_DSAM_CreateActivation_SetupSAC(LLT_DSAM_Activation_Object * pLltDsamActivationData) {

	VGC_DSAM_STATUS ret;
	unsigned char       os_err;	

	XDEBUG_DEFINE_FUNC(LLT_DSAM_Interface_CreateActivation_SetupSAC);

	XDEBUG_MILESTONE_3(0u, "LLT_DSAM_CreateActivation_SetupSAC : DRM_HOST = %s DRM_PORT = %d DRM_TARGET = %s \n",pLltDsamActivationData->sacData.serverHost,pLltDsamActivationData->sacData.serverPort, pLltDsamActivationData->sacData.serverTarget);

	ret = VGC_DSAM_Activation_CreateObject(& pLltDsamActivationData ->dsamActivationHandle);
	if(VGC_DSAM_STATUS_OK  != ret ) 	{
		LLT_DRM_Validate_Status(DSAM_ERROR_STATUS, ret, "VGC_DSAM_Activation_CreateObject", pLltDsamActivationData ->dsamActivationHandle);		
		return XSTATUS_ERROR;
	}
	XDEBUG_MILESTONE_1(0u,"LLT_DSAM_CreateActivation_SetupSAC : VGC_DSAM_Activation_CreateObject passed. Activation Handle = 0x%x", pLltDsamActivationData ->dsamActivationHandle);
	
	ret = VGC_DSAM_Activation_SetNotify(pLltDsamActivationData ->dsamActivationHandle, pLltDsamActivationData->dsamNotify, pLltDsamActivationData->cookie) ;
	if(VGC_DSAM_STATUS_OK  != ret ) 	{
		LLT_DRM_Validate_Status(DSAM_ERROR_STATUS, ret, "VGC_DSAM_Activation_SetNotify", pLltDsamActivationData->dsamActivationHandle);				
		return XSTATUS_ERROR;		
	}	
	XDEBUG_MILESTONE_0(0u,"LLT_DSAM_CreateActivation_SetupSAC : VGC_DSAM_Activation_SetNotify passed");

	/*Success of below API will trigger DSAM to Open SAC*/
	ret = VGC_DSAM_Activation_SetConnectionProperties(pLltDsamActivationData ->dsamActivationHandle, pLltDsamActivationData->sacData.urlType, pLltDsamActivationData->sacData.serverHost, pLltDsamActivationData->sacData.serverPort,  pLltDsamActivationData->sacData.serverTarget);
	if(VGC_DSAM_STATUS_OK !=ret ) 	{
		LLT_DRM_Validate_Status(DSAM_ERROR_STATUS, ret, "VGC_DSAM_Activation_SetConnectionProperties", pLltDsamActivationData ->dsamActivationHandle);						
		return XSTATUS_ERROR;
	}
	XDEBUG_MILESTONE_0(0u,"LLT_DSAM_CreateActivation_SetupSAC : VGC_DSAM_Activation_SetConnectionProperties passed and will start the SAC");
	

	return XSTATUS_OK;
	
}

XSTATUS LLT_DSAM_Activation_SAC_Status(LLT_DSAM_Activation_Object * pLltDsamActivationData) {

	VGC_DSAM_STATUS ret;
	unsigned char       os_err;	
 
	XDEBUG_DEFINE_FUNC(LLT_DSAM_Activation_SAC_Status);

do {	

 			/*Blocking on the semphore for SAC notification*/
	XDEBUG_MILESTONE_0(0u,"LLT_DSAM_Activation_SAC_Status : Blocking for the response on the SAC");
	OSSemPend(pLltDsamActivationData->lltDsamSemSac, NO_TIME_OUT, &os_err);
	XDEBUG_MILESTONE_0(0u,"LLT_DSAM_Activation_SAC_Status : Unblocking after receiving the response on the SAC");
	
	ret = VGC_DSAM_Activation_GetSacStatus(pLltDsamActivationData->dsamActivationHandle, &pLltDsamActivationData->dsamSacStatus,&pLltDsamActivationData->dsamSacError, &pLltDsamActivationData->dsamSacExtendedError);
	if(VGC_DSAM_STATUS_OK != ret ) 	{
		LLT_DRM_Validate_Status(DSAM_ERROR_STATUS, ret, "VGC_DSAM_Activation_GetSacStatus", pLltDsamActivationData->dsamActivationHandle);								
		return XSTATUS_ERROR;
	}
	XDEBUG_MILESTONE_3(0u, "LLT_DSAM_Activation_SAC_Status : VGC_DSAM_Activation_GetSacStatus passed status=0x%x, error=0x%x, extended error=0x%x", pLltDsamActivationData->dsamSacStatus, pLltDsamActivationData->dsamSacError, pLltDsamActivationData->dsamSacExtendedError);

	if(XSTATUS_OK != LLT_DRM_Validate_Status(DSAM_SAC_STATUS, pLltDsamActivationData->dsamSacStatus, "VGC_DSAM_Activation_GetSacStatus", pLltDsamActivationData->dsamActivationHandle)) {
		LLT_DRM_Validate_Status(VGC_DRM_SESSION_STATUS, pLltDsamActivationData->dsamSacError, "VGC_DSAM_Activation_GetSacStatus", pLltDsamActivationData->dsamActivationHandle);
		return XSTATUS_ERROR;
	}

}while(! (pLltDsamActivationData->dsamSacStatus==VGC_DSAM_SAC_STATUS_OK ||pLltDsamActivationData->dsamSacStatus==VGC_DSAM_SAC_STATUS_FAILED));	


		/*Blocking on the semphore for Activation Object notification*/
	XDEBUG_MILESTONE_0(0u,"LLT_DSAM_Activation_SAC_Status : Blocking for the response on the Activation");
	OSSemPend(pLltDsamActivationData->lltDsamSemActivation,NO_TIME_OUT,&os_err);
	XDEBUG_MILESTONE_0(0u,"LLT_DSAM_Activation_SAC_Status : Unblocking after receiving the response on the Activation");

	ret = VGC_DSAM_Activation_GetStatus(pLltDsamActivationData->dsamActivationHandle,&pLltDsamActivationData->activationStatus);
	//ret = VGC_DSAM_Activation_GetStatus(pLltDsamActivationData->dsamActivationHandle,&pLltDsamActivationData->activationStatus, &pLltDsamActivationData->activationDateTime, &pLltDsamActivationData->activationType);
	if(VGC_DSAM_STATUS_OK  !=  ret) 	{
		LLT_DRM_Validate_Status(DSAM_ERROR_STATUS, ret, "VGC_DSAM_Activation_GetStatus", pLltDsamActivationData->dsamActivationHandle);
		return XSTATUS_ERROR;			
	}
	XDEBUG_MILESTONE_2(0u, "LLT_DSAM_Activation_SAC_Status : VGC_DSAM_Activation_GetStatus passed Handle=0x%x, status=0x%x", pLltDsamActivationData->dsamActivationHandle, pLltDsamActivationData->activationStatus);
	//XDEBUG_MILESTONE_4(0u, "LLT_DSAM_Activation_SAC_Status : VGC_DSAM_Activation_GetStatus passed Handle=0x%x, status=0x%x, datetime=0x%x, type=%d", pLltDsamActivationData->dsamActivationHandle, pLltDsamActivationData->activationStatus, pLltDsamActivationData->activationDateTime, pLltDsamActivationData->activationType);
	if(XSTATUS_OK != LLT_DRM_Validate_Status(DSAM_ACTIVATION_STATUS, pLltDsamActivationData->activationStatus, "VGC_DSAM_Activation_GetStatus", pLltDsamActivationData->dsamActivationHandle)) 
		return XSTATUS_ERROR;			
	
	ret = VGC_DSAM_Activation_GetServices(pLltDsamActivationData->dsamActivationHandle, &pLltDsamActivationData->activeServices);
	if(VGC_DSAM_STATUS_OK  !=  ret) 	{
		LLT_DRM_Validate_Status(DSAM_ERROR_STATUS, ret, "VGC_DSAM_Activation_GetServices", pLltDsamActivationData->dsamActivationHandle);		
		return XSTATUS_ERROR;
	}
	LLT_DRM_Validate_Status(DSAM_SERVICES_STATUS, pLltDsamActivationData->activeServices, "VGC_DSAM_Activation_GetServices", pLltDsamActivationData->dsamActivationHandle);

	return XSTATUS_OK;
}

void DSAM_Activation_Calback(uint32_t handle, uint32_t notify_type,unsigned long client_cookie) {
	XDEBUG_DEFINE_FUNC(ActivationCalback);

	if(VGC_DSAM_ACTIVATION_NOTIFY_TYPE_ACTIVATION & notify_type) {
		XDEBUG_HIGH_REPORT_2(0u,"ActivationCalback : VGC_DSAM_ACTIVATION_NOTIFY_TYPE_ACTIVATION has been sent by DSAM. notify_type=0x%x handle=0x%x", notify_type, handle);
		OSSemPost(gLltDsamSemActivation);		
	}
	
	if(VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SAC & notify_type) {
		XDEBUG_HIGH_REPORT_2(0u,"ActivationCalback : VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SAC has been sent by DSAM. notify_type=0x%x handle=0x%x",notify_type, handle);
		OSSemPost(gLltDsamSemSac);		
	}
	
	if(VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SERVICES & notify_type)  {
		XDEBUG_HIGH_REPORT_2(0u,"ActivationCalback : VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SERVICES has been sent by DSAM. notify_type=0x%x handle=0x%x",notify_type,handle);
	}
	
	return;
}


XSTATUS LLT_DSAM_Deactivation(LLT_DSAM_Activation_Object *pLltDsamActivationData) {

	VGC_DSAM_STATUS ret;
	
	XDEBUG_DEFINE_FUNC(LLT_DSAM_Deactivation);

	ret = VGC_DSAM_Activation_PerformOperation(pLltDsamActivationData->dsamActivationHandle,VGC_DSAM_OPERATION_TYPE_FULL_DEACTIVATE_AND_SUSPEND);
	if(VGC_DSAM_STATUS_OK != ret)  {
		LLT_DRM_Validate_Status(DSAM_ERROR_STATUS, ret, "VGC_DSAM_Activation_PerformOperation", pLltDsamActivationData ->dsamActivationHandle);		
		return XSTATUS_ERROR;
	}
	

	ret = VGC_DSAM_Activation_DestroyObject(pLltDsamActivationData->dsamActivationHandle);
	if(VGC_DSAM_STATUS_OK != ret)  {
		LLT_DRM_Validate_Status(DSAM_ERROR_STATUS, ret, "VGC_DSAM_Activation_DestroyObject", pLltDsamActivationData ->dsamActivationHandle);		
		return XSTATUS_ERROR;
	}
	
	XDEBUG_MILESTONE_0(0u,"LLT_DSAM_Deactivation : VGC_DSAM_Activation_DestroyObject passed");
	return XSTATUS_OK;
	 
}




/******************************************END of the New APIs defined ****************************************************/


/******************************************Below are the Old DSAM API exposed to LLT****************************************************/


/*
	Function:		ActivationCalback
	Description:	This callback is  called by DSAM to notify LLT . Once all the notification received semaphore is released.
	In:				handle: Handle of the activation object
					notify_type: Different notification sent to LLT by DSAM
					client_cookie: 
	return:			
*/

void ActivationCalback(unsigned int handle,unsigned int notify_type,unsigned long client_cookie)
{
	XDEBUG_DEFINE_FUNC(ActivationCalback);

	if(VGC_DSAM_ACTIVATION_NOTIFY_TYPE_ACTIVATION & notify_type)
	{
		XDEBUG_HIGH_REPORT_0(0u,"VGC_DSAM_ACTIVATION_NOTIFY_TYPE_ACTIVATION has been sent by DSAM");
	}
	if(VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SAC & notify_type)
	{
		XDEBUG_HIGH_REPORT_0(0u,"VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SAC has been sent by DSAM");
		XDEBUG_MILESTONE_0(0u,"Unblocking the LLT for the notification on the activtion object");		
		OSSemPost(llt_activation_obj.LLT_activation_sem);		
	}
	if(VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SERVICES & notify_type)
	{
		XDEBUG_HIGH_REPORT_0(0u,"VGC_DSAM_ACTIVATION_NOTIFY_TYPE_SERVICES has been sent by DSAM");
	}

	return;
}

/*
	Function:		VGC_DSAM_Interface_Activationstatus
	Description:	Activation Status of the Activation object
	In:				Activation type
	return:
*/

void VGC_DSAM_Interface_Activationstatus(unsigned int activationstatus)
{
	XDEBUG_DEFINE_FUNC(VGC_DSAM_Interface_Activationstatus);

	if(VGC_DSAM_ACTIVATION_STATUS_ACTIVE == activationstatus)
	{
		XDEBUG_MILESTONE_0(0u,"DSAM supports all the services in the config file");
	}
	if(VGC_DSAM_ACTIVATION_STATUS_NOT_ACTIVE == activationstatus)
	{
		XDEBUG_MILESTONE_0(0u,"DSAM doesn not support all the services in the config file");
	}
	return;
}

/*
	Function:		VGC_DSAM_Interface_Checkactiveservices
	Description:	Check for Services provided by DRM 
	In:				service Types
	return:
*/

void VGC_DSAM_Interface_Checkactiveservices(unsigned int activeservices)
{
	XDEBUG_DEFINE_FUNC(VGC_DSAM_Interface_Checkactiveservices);
	if(VGC_DSAM_ACTIVE_SERVICE_NONE & activeservices)
	{
		XDEBUG_MILESTONE_0(0u," VGC_DSAM_ACTIVE_SERVICE_NONE :: No Service Available");
	}
	if(VGC_DSAM_ACTIVE_SERVICE_PVR & activeservices)
	{
		XDEBUG_MILESTONE_0(0u," VGC_DSAM_ACTIVE_SERVICE_PVR :: PVR Service Available");
	}
	if(VGC_DSAM_ACTIVE_SERVICE_GW & activeservices)
	{
		XDEBUG_MILESTONE_0(0u," VGC_DSAM_ACTIVE_SERVICE_GW :: Gateway Service Available");
	}
	if(VGC_DSAM_ACTIVE_SERVICE_OTT & activeservices)
	{
		XDEBUG_MILESTONE_0(0u," VGC_DSAM_ACTIVE_SERVICE_OTT :: OTT Service Available");
	}
	return;
}

/*
	Function:		VGC_DSAM_Interface_Checksacerror
	Description:	Check the type of the error DRM sent for SAC Failure
	In:				SAC Error Type
	return:
*/

void VGC_DSAM_Interface_Checksacerror(unsigned int sacerror)
{
	XDEBUG_DEFINE_FUNC(VGC_DSAM_Interface_Checksacerror);

	if(VGC_DRM_SESSION_STATUS_FLAGS_COM_ERROR & sacerror)
	{
		XDEBUG_ERROR_0(0u," VGC_DRM_SESSION_STATUS_FLAGS_COM_ERROR");
	}
	if(VGC_DRM_SESSION_STATUS_FLAGS_SECURITY_ERROR & sacerror)
	{
		XDEBUG_ERROR_0(0u," VGC_DRM_SESSION_STATUS_FLAGS_SECURITY_ERROR");
	}
	if(VGC_DRM_SESSION_STATUS_FLAGS_TIMEOUT_ERROR & sacerror)
	{
		XDEBUG_ERROR_0(0u," VGC_DRM_SESSION_STATUS_FLAGS_TIMEOUT_ERROR");
	}
	if(VGC_DRM_SESSION_STATUS_SERVER_ERROR & sacerror)
	{
		XDEBUG_ERROR_0(0u," VGC_DRM_SESSION_STATUS_SERVER_ERROR");
	}
	if(VGC_DRM_SESSION_STATUS_SERVER_BUSY & sacerror)
	{
		XDEBUG_ERROR_0(0u," VGC_DRM_SESSION_STATUS_SERVER_BUSY");
	}
	return;
}

/*
	Function::		VGC_DSAM_Interface_Init
	Description: 	This Function initializes the VGC_DSAM_Init and creates the semaphore for activation
	return:			VGC_DSAM_STATUS_FAIL
					 VGC_DSAM_STATUS_OK
*/

int VGC_DSAM_Interface_Init()
{
	unsigned int ret = VGC_DSAM_STATUS_FAIL;

	XDEBUG_DEFINE_FUNC(VGC_DSAM_Interface_Init);

	ret = VGC_DSAM_Init();
	if(VGC_DSAM_STATUS_FAIL == ret)
	{
		XDEBUG_ERROR_0(0u,"VGC_DSAM_Init Failed");
		return VGC_DSAM_STATUS_FAIL;
	}
	XDEBUG_MILESTONE_0(0u,"Creating the Semaphore for the Activation object Notification");
	llt_activation_obj.LLT_activation_sem = OSSemCreate(0);
	return VGC_DSAM_STATUS_OK;
}

/*
	Function:		VGC_DSAM_Interface_CreateActivation_SetupSAC
	Description:	This Function creates Acivation object and triggers DSAM to open SAC with DRM
	return:			VGC_DSAM_STATUS_FAIL
					VGC_DSAM_STATUS_OK
*/

int VGC_DSAM_Interface_CreateActivation_SetupSAC(unsigned char* DRM_HOST,unsigned int SERVER_PORT,unsigned char* DRM_TARGET)
{
	int ret = VGC_DSAM_STATUS_FAIL;
	unsigned char       os_err;	
	XDEBUG_DEFINE_FUNC(VGC_DSAM_Interface_CreateActivation_SetupSAC);

	/*Create the Activation Object*/

	printf(" Debugging the parametere being sent\n");
	printf("DRM_HOST = %s DRM_PORT = %d DRM_TARGET = %s \n",DRM_HOST,SERVER_PORT,DRM_TARGET);

	ret = VGC_DSAM_Activation_CreateObject(&llt_activation_obj.llt_activation_handle);
	if(VGC_DSAM_STATUS_FAIL ==  ret)
	{
		XDEBUG_ERROR_0(0u,"VGC_DSAM_Activation_CreateObject Failed");
		return VGC_DSAM_STATUS_FAIL;
	}

	XDEBUG_MILESTONE_0(0u,"Activation object creation Success");

	/*Attach callback for DSAM*/
	llt_activation_obj.llt_activation_notify.activation_callback = &ActivationCalback;
	
	ret = VGC_DSAM_Activation_SetNotify(llt_activation_obj.llt_activation_handle,llt_activation_obj.llt_activation_notify.activation_callback,llt_activation_obj.llt_activation_notify.cookie);
	if(VGC_DSAM_STATUS_FAIL == ret)
	{
		XDEBUG_ERROR_0(0u,"VGC_DSAM_Activation_SetNotify Failed");
		return VGC_DSAM_STATUS_FAIL;		
	}
	
	XDEBUG_MILESTONE_0(0u,"Activation object notification success");
	
	/*Populate the structure of the llt-activation object with the target attributes */
	llt_activation_obj.llt_activation_target_attr.url_type = VGC_DEFAULT_AUTHENTICATION_URL_TYPE;
	strcpy(llt_activation_obj.llt_activation_target_attr.server_host,DRM_HOST);
	llt_activation_obj.llt_activation_target_attr.server_port = SERVER_PORT;
	strcpy(llt_activation_obj.llt_activation_target_attr.server_target,DRM_TARGET);
	
	printf("Parameters being passed to DRM for SAC is HOST=%s Port=%d and target = %s\n",llt_activation_obj.llt_activation_target_attr.server_host,llt_activation_obj.llt_activation_target_attr.server_port,llt_activation_obj.llt_activation_target_attr.server_target);	

	/*Success of this API will trigger DSAM to Open SAC*/

	ret = VGC_DSAM_Activation_SetConnectionProperties(llt_activation_obj.llt_activation_handle, llt_activation_obj.llt_activation_target_attr.url_type,llt_activation_obj.llt_activation_target_attr.server_host,llt_activation_obj.llt_activation_target_attr.server_port,llt_activation_obj.llt_activation_target_attr.server_target);

	if(VGC_DSAM_STATUS_FAIL == ret)
	{
		XDEBUG_ERROR_0(0u,"VGC_DSAM_Activation_SetNotify Failed");
		return VGC_DSAM_STATUS_FAIL;
	}

	XDEBUG_MILESTONE_0(0u,"VGC_DSAM_SetServerURLAttributes Success and will start the SAC");

	/*Blocking on the semphore for notification*/
	XDEBUG_MILESTONE_0(0u,"Blocking for the response on the Activation object");
	OSSemPend(llt_activation_obj.LLT_activation_sem,NO_TIME_OUT,&os_err);
	XDEBUG_MILESTONE_0(0u,"Unblocking after receiving the response on the Activation object");

	return VGC_DSAM_STATUS_OK;
	
}

/*
	Function:		VGC_DSAM_Interface_Activation_SAC_Status
	Description:	This Function retrieves Activation and SAC status.
	return:			VGC_DSAM_STATUS_FAIL
					VGC_DSAM_STATUS_OK
*/

int VGC_DSAM_Interface_Activation_SAC_Status()
{
	int ret = VGC_DSAM_STATUS_FAIL;

	XDEBUG_DEFINE_FUNC(VGC_DSAM_Interface_Activation_SAC_Status);

	/*Get the Activation Status of the Object*/

	ret = VGC_DSAM_Activation_GetStatus(llt_activation_obj.llt_activation_handle,&llt_activation_obj.llt_activation_status.status);
	//ret = VGC_DSAM_Activation_GetStatus(llt_activation_obj.llt_activation_handle,&llt_activation_obj.llt_activation_status.status,&llt_activation_obj.llt_activation_status.datetime,llt_activation_obj.llt_activation_status.type);
	if(VGC_DSAM_STATUS_FAIL == ret)
	{
		XDEBUG_ERROR_0(0u,"VGC_DSAM_Activation_GetStatus Failed");
		return VGC_DSAM_STATUS_FAIL;			
	}
	/*Check for Activation Status*/
	VGC_DSAM_Interface_Activationstatus(llt_activation_obj.llt_activation_status.status);
	
	ret = VGC_DSAM_Activation_GetServices(llt_activation_obj.llt_activation_handle,&llt_activation_obj.llt_activation_services.active_services);
	if(VGC_DSAM_STATUS_FAIL == ret)
	{
		XDEBUG_ERROR_0(0u,"VGC_DSAM_Activation_GetServices Failed");
		VGC_DSAM_Interface_Checkactiveservices(llt_activation_obj.llt_activation_services.active_services);
		return VGC_DSAM_STATUS_FAIL;
	}

	/*Check the SAC status*/
	ret = VGC_DSAM_Activation_GetSacStatus(llt_activation_obj.llt_activation_handle,&llt_activation_obj.llt_activation_Sac_status.status,&llt_activation_obj.llt_activation_Sac_status.error,&llt_activation_obj.llt_activation_Sac_status.extended_error);
	if(VGC_DSAM_STATUS_FAIL == ret)
	{
		XDEBUG_ERROR_0(0u,"VGC_DSAM_Activation_GetSacStatus Failed");
		VGC_DSAM_Interface_Checksacerror(llt_activation_obj.llt_activation_Sac_status.error);
		return VGC_DSAM_STATUS_FAIL;
	}

	return VGC_DSAM_STATUS_OK;
}
/*
	Function:		VGC_DSAM_Interface_Geterrorcodes
	Description:	Check the Error codes of the Activation Object
	return:			VGC_DSAM_STATUS_FAIL
					VGC_DSAM_STATUS_OK	
*/
int VGC_DSAM_Interface_Geterrorcodes()
{
	XDEBUG_DEFINE_FUNC(VGC_DSAM_Interface_Geterrorcodes);	
	/************* Not Implemented yet ****************************/
	#if 0
	int ret = VGC_DSAM_STATUS_FAIL;
	/*Get error codes for actvation */
	ret = VGC_DSAM_Activation_GetError(llt_activation_obj.llt_activation_handle,&llt_activation_obj.llt_activation_errorcode.error_code)
	if(VGC_DSAM_STATUS_FAIL == ret)
	{
		XDEBUG_ERROR_0(0u,"VGC_DSAM_Activation_GetError Failed");
	}
	VGC_DSAM_Interface_Checkerrorcodes(llt_activation_obj.llt_activation_errorcode.error_code);
	#endif
	return VGC_DSAM_STATUS_OK;
}

/*
	Function:		VGC_DSAM_Interface_Term
	Description:	Destroys the Acivation Object and terminates the DSAM.
	return:			VGC_DSAM_STATUS_FAIL
					VGC_DSAM_STATUS_OK
*/

int VGC_DSAM_Interface_Term()
{
	int ret = VGC_DSAM_STATUS_FAIL;
	
	XDEBUG_DEFINE_FUNC(VGC_DSAM_Interface_Term);

	/*Destroy the Activation Object*/
	ret = VGC_DSAM_Activation_DestroyObject(llt_activation_obj.llt_activation_handle);
	if(VGC_DSAM_STATUS_FAIL == ret)
	{
		XDEBUG_ERROR_0(0u,"VGC_DSAM_Activation_DestroyObject Failed");
		return VGC_DSAM_STATUS_FAIL;
	}
	ret = VGC_DSAM_Term();
	
	return VGC_DSAM_STATUS_OK;
}
