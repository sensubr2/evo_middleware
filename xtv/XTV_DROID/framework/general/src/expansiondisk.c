#include "expansiondisk.h"

#include "scripts_expansiondisk.h"










static XBOOL xinitenablemodecalled=XFALSE;//static means private to this file
static XBOOL pvrinitialised=XFALSE;
static XINIT_USER_HANDLE  f_command_user_handle1;
static XDEVMAN_USER_HANDLE DevManClient=XDEVMAN_ILLEGAL_HANDLE;
static XBOOL pvrenabled=0;

XCONMGR_MESSAGE StoredMessage;
XCONMGR_EXTRAINFO ExtraInfo;
XINIT_COMMAND_FUNCS		command_function							= {0};
unsigned int DeviceManClient;
XINIT_PVR_STATUS pvrstatus;
XCHAR *ehdddriveLetters[10]={"B:","C:","D:","E:","F:","G:","H:","I:","J:","K:","L:"};

extern XDEVMAN_LOGICAL_DEVICE_HANDLE ehdd_devhandle=1;
extern XDEVMAN_LOGICAL_DEVICE_HANDLE ihdd_devhandle=0;

extern XCHAR ehdddriveLetter_bind[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]="B:";
extern XCHAR ihdddriveLetter_bind[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]="A:";

	


XSTATUS remove_ehdd_device();

static XSTATUS
    XTVTodDroidEngineCommandEnteringModeClBk(_in_ XINIT_MODE_BITMASK mode,_in_ XULONG  user_data);
static XSTATUS
    XTVToDroidEnginePVRStatusNotificationClBk(_in_ XINIT_PVR_STATUS pvr_status, _in_ XULONG payload, _in_ XULONG user_data);

static XSTATUS
    XTVToDroidEngineStateNotificationClBk(_in_ XINIT_STATE new_state,  _in_ XULONG user_data);







static XSTATUS
    XTVTodDroidEngineCommandEnteringModeClBk(_in_ XINIT_MODE_BITMASK mode,_in_ XULONG  user_data)

{

	
	XSTATUS status;

	printf("\ndroid received call back mode=%d\n",mode);
/*	
	if(mode == XINIT_MODE_FULL_PVR)
		{
	status=XTVAPPINIT_ConfirmEnteringState(XINIT_MODE_FULL_PVR);
	printf("\ndroid:called entermode function status=%d\n",status);
		}
		
	*/	


return X_OK;

}


static XSTATUS
    XTVToDroidEnginePVRStatusNotificationClBk(_in_ XINIT_PVR_STATUS pvr_status, _in_ XULONG payload, _in_ XULONG user_data)
{

	
	printf("\ndroid received call back for XINT_PVR_STATUS=%d\n",pvr_status);
	switch(pvr_status)
		{
		case E_XINIT_PVR_STATUS_NONE:
			pvrstatus=E_XINIT_PVR_STATUS_NONE;
			break;

		case E_XINIT_PVR_STATUS_ACTIVE:
			pvrstatus=E_XINIT_PVR_STATUS_ACTIVE;
			break;
		
		case E_XINIT_PVR_STATUS_NON_PVR_DISK:
			pvrstatus=E_XINIT_PVR_STATUS_NON_PVR_DISK;
			break;

		case E_XINIT_PVR_STATUS_INITIALIZATION_FAILED:
			pvrstatus=E_XINIT_PVR_STATUS_INITIALIZATION_FAILED;
			break;
			
		case E_XINIT_PVR_STATUS_ORDERLY_TERMINATED:
			pvrstatus=E_XINIT_PVR_STATUS_ORDERLY_TERMINATED;
			break;

		case E_XINIT_PVR_STATUS_DISORDERLY_TERMINATED:
			pvrstatus=E_XINIT_PVR_STATUS_DISORDERLY_TERMINATED;
			break;

		case E_XINIT_PVR_STATUS_REMOVE_DEVICE_PASSED:
			pvrstatus=E_XINIT_PVR_STATUS_REMOVE_DEVICE_PASSED;
			break;

		case E_XINIT_PVR_STATUS_REMOVE_DEVICE_FAILED:
			pvrstatus=E_XINIT_PVR_STATUS_REMOVE_DEVICE_FAILED;
			break;

		case E_XINIT_PVR_STATUS_DISABLED:
			pvrstatus=E_XINIT_PVR_STATUS_DISABLED;
			break;

		default:
			pvrstatus=pvr_status;
			break;
		}
	return X_OK;
	
	}



static XSTATUS
    XTVToDroidEngineStateNotificationClBk(_in_ XINIT_STATE new_state,  _in_ XULONG user_data)
{

	XSTATUS status;

	printf("\ndroid received call back for XINT_STATE=%d\n",new_state);
	
	if(new_state== E_XINIT_STATE_PVR_MODE )
		{
	
	
	 pvrenabled=1;


	}
	
	return X_OK;


}



#ifdef XTVSER_FEATURE_HDD_EXTENDER



static void CONMGR_FillExtraInfo(XCONMGR_EXTRAINFO* pExtraInfo, 
								  XCONMGR_EXTRAINFO** ppStoredInfo)
{
	switch(pExtraInfo->type)
	{
	case XCONMGR_EXINFO_USB_DEV:
		ExtraInfo.info.usb_dev.vendorId = pExtraInfo->info.usb_dev.vendorId;
		ExtraInfo.info.usb_dev.productId = pExtraInfo->info.usb_dev.productId;
		strncpy(ExtraInfo.info.usb_dev.productName, pExtraInfo->info.usb_dev.productName, XDEV_MAX_PRODUCT_NAME_LENGTH);
		strncpy(ExtraInfo.info.usb_dev.manufacturer, pExtraInfo->info.usb_dev.manufacturer, XDEV_MAX_MANUFACTURER_LENGTH);
		strncpy(ExtraInfo.info.usb_dev.serialNumber, pExtraInfo->info.usb_dev.serialNumber, XDEV_MAX_SERIAL_NUMBER_LENGTH);
		*ppStoredInfo = &ExtraInfo;
		break;
	default:
		break;
	}
}


static  void CONMGR_FillMessage(XCONMGR_MESSAGE *msg)
	{

strcpy(StoredMessage.sysfs_dev, msg->sysfs_dev);
	strcpy(StoredMessage.device_name, msg->device_name);
	//strcpy(StoredMessage.usb_port, msg->usb_port);
	//StoredMessage.dev_desc = msg->dev_desc;
	StoredMessage.event = msg->event;
	StoredMessage.sect_size = msg->sect_size;
	StoredMessage.num_sect_hi = msg->num_sect_hi;
	StoredMessage.num_sect_lo = msg->num_sect_lo;
	StoredMessage.extra_len = msg->extra_len;
	if(msg->extra_len > 0)
	{
		CONMGR_FillExtraInfo(msg->extra_info, &(StoredMessage.extra_info));
	}
	else
	{
		StoredMessage.extra_info = 0;
	}

	

	X48_CONMGR_NotifyEvent(&StoredMessage);
}







XSTATUS Fill_device_details(XCONMGR_MESSAGE *dev_details,XCONMGR_EVENT action)
{
	XCONMGR_MESSAGE message;
	static XCONMGR_EXTRAINFO info;
	XDEVMAN_PHYSICAL_DEVICE hPDevice;

	XDEVMAN_PHYSICAL_DEVICE_UNION pPDeviceInfo;
	message.event = action;
	strcpy(message.sysfs_dev,"1");
	strcpy(message.device_name, "/dev/sdb");
	//strcpy(message.usb_port, "0-0.0.1");
    //message.dev_desc = 0x13;
	message.sect_size = Droid_pPDeviceInfo.massStorage.nSectorSize;
	message.num_sect_hi = Droid_pPDeviceInfo.massStorage.nSectorsNumberHi;
    message.num_sect_lo = Droid_pPDeviceInfo.massStorage.nSectorsNumberLo;
    message.extra_len = sizeof(XCONMGR_EXTRAINFO);
	info.type=XCONMGR_EXINFO_USB_DEV;
	info.info.usb_dev.vendorId = pDeviceInfoEx.extraInfo.info.usbInfo.nVendorId;
	info.info.usb_dev.productId = pDeviceInfoEx.extraInfo.info.usbInfo.nProductId;
	strcpy(info.info.usb_dev.productName,pDeviceInfoEx.extraInfo.info.usbInfo.pProductName);
	strcpy(info.info.usb_dev.manufacturer,pDeviceInfoEx.extraInfo.info.usbInfo.pManufacturer);
    strcpy(info.info.usb_dev.serialNumber, pDeviceInfoEx.extraInfo.info.usbInfo.pSerialNumber);
    message.extra_info = &info;

	CONMGR_FillMessage(&message);


	
	return XSTATUS_OK;


}

XSTATUS Device_ADD_Remove(XCONMGR_EVENT action)
{
	XSTATUS status ;
	XCONMGR_MESSAGE my_device1;
	XCONMGR_EXTRAINFO ext_info1;
	
	switch(action)
		{
	case XCONMGR_DEV_ADD:
		Fill_device_details(&my_device1,XCONMGR_DEV_ADD);
		break;
	case XCONMGR_DEV_REMOVE:
		Fill_device_details(&my_device1,XCONMGR_DEV_REMOVE);
		break;
		}

 	return X_OK;
}


#endif
char* TypeToStrXdevmanState(XDEVMAN_DISK_ACTIVATION_STATE state )
	
{

switch(state){

	case XDEVMAN_DISK_ACTIVATION_STATE_UNDEF:
	return "XDEVMAN_DISK_ACTIVATION_STATE_UNDEF"; 
	break;
				
	case XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED:
	return "XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED";
	break;			
								
	case XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED:
	return "XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED"; 
	break;	
	
	case XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT:
	return "XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT" ;				
	break;
								
	case XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED:
	return "XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED";
	break;				

	case XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE:
	return "XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE";
	break;
				
	default:
	return "UNKNOWN XDEVMAN STATE";
	break;

}


}






void Droid_XDevman_Callback	(_in_	XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
									 _in_	XDEVMAN_STATE_TYPE eStateType,
									 _in_	XUSHORT oldState,
									 _in_	XUSHORT newState,
									 _in_	XULONG nData)

{

	static int driveletterno=0;
	printf ("Droid_XDevman_Callback handle=%d  eStateType=%d newsttate=%d\n",hDevice,eStateType,newState);

	switch (eStateType) 
		{
		case XDEVMAN_STATE_TYPE_ACTIVATION:
				DroidNotify_Xdevman_Callback(hDevice,newState);
				printf("Droid_XDevman_Callback===== %s\n",TypeToStrXdevmanState(newState ));
			switch (newState) 
			{

				
				case XDEVMAN_DISK_ACTIVATION_STATE_UNDEF:
				if(ihdd_devhandle != hDevice)
					{
					driveletterno++;
					sprintf((char*)ehdddriveLetter_bind,"%c:",driveletterno+'B');
				//	printf("ehdddriveLetter_bind =%s\n",ehdddriveLetter_bind);
				//	sprintf((char*)ehdddriveLetter_bind,"%c", ' ');
					printf("ehdddriveLetter_bind =%s\n",ehdddriveLetter_bind);
					if(ehdd_devhandle == hDevice)
						ehdd_devhandle = -1;//This is no  ehdd connected

					}
				break;
				
												
				case XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED:

			
				if(ihdd_devhandle != hDevice)
					{
					printf("Previously Active ehdd handle is = %d\n",ehdd_devhandle);
					if(ehdd_devhandle != hDevice){
						ehdd_devhandle = hDevice;//This is the new handle of the active ehdd
						printf("Active ehdd handle is = %d\n",ehdd_devhandle);
					
					}

					}
				break;	


			
								
				default:
				break;
			}
			break;
		default:
			break;
	}
	printf("ehdd_devhandle=%d\n",ehdd_devhandle);
				


}



void testinitehdd()
{

XSTATUS status;
	XINIT_STATE pState;
    XULONG					user_data									= 0;
	XCLIENT_ID pClient_id;
	int msgGroup;
	int j=0;
	if(!xinitenablemodecalled )
		{

		CrtSemaphorwaitnotsem ( );
		CrtSemaphorwaitdevclbacksem ( );
		CrtSemaphorreceivednotsem ( );
		CrtSemaphorreceiveddevclbacksem ( );

		 
		status = XDEVICEMAN_RegisterClient (CLIENT_NAME,pClient_id,E_DEVICEMAN_DEVICE_ALL,&DeviceManClient);  
		status = XDEVMAN_AddDevicesNativeUser ((XCHAR *)CLIENT_NAME, E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,Droid_XDevman_Callback, 0, &DevManClient);

		printf("DRoid :XDEVMAN_AddDevicesNativeUser status =%d \n",status );
		command_function.entering_mode_func = XTVTodDroidEngineCommandEnteringModeClBk;
        command_function.stop_device_activity_func= NULL;
		

		status = XINIT_RegisterCommandFuncs((XCHAR *)CLIENT_NAME, command_function, user_data,&f_command_user_handle1) ;
		printf("DRoid :XINIT_RegisterCommandFuncs status =%d \n",status );

		status = XINIT_RegisterPvrStatusNotifyFunc((XINIT_PVR_STATUS_NOTIFY_FUNC)XTVToDroidEnginePVRStatusNotificationClBk, user_data ) ;
		printf("Droid :XINIT_RegisterPvrStatusNotifyFunc status =%d \n",status );

		status = XINIT_RegisterStateNotifyFunc((XINIT_STATE_NOTIFY_FUNC) XTVToDroidEngineStateNotificationClBk, user_data );
		printf("Droid :XINIT_RegisterStateNotifyFunc status =%d \n",status );

		status=XINIT_EnableMode(XINIT_MODE_FULL_PVR,XTRUE);
		printf("Droid :XINIT_EnableMode status =%d \n",status );
			
		if (status == X_OK)
		xinitenablemodecalled=XTRUE;
			
		XINIT_ClientEnteredMode(f_command_user_handle1,XINIT_MODE_FULL_PVR, 0);
		printf("Droid :XINIT_ClientEnterredMode status =%d \n",status );
	
		}
		printf("pvr enabled is =%d \n",pvrenabled );

		if(pvrinitialised == 0){
		
	
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*60);
		
//		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()*60);
		//DroidWait(6000);

		printf("pvr enabled is =%d \n",pvrenabled );

		XINIT_GetState(&pState);
		printf("xinit state is =%d\n",pState);
	
		if (pState ==E_XINIT_STATE_PVR_MODE)
	   {
		//status = XCLIENT_Add(CLIENT_NAME,&pClient_id);
	    //status = XCLIENT_SetPropNumber(pClient_id, E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS, msgGroup);  
		//status = XCLIENT_Open (pClient_id, E_XCLIENT_NOTIFY_TYPE_FUNCTION, TestAppNotifFunc ) ;  
		XAPP_OpenClientAndCatalog ( CATALOG_NAME,CATALOG_NAME) ;
		pvrinitialised=1;
		status = XDEVICEMAN_SetClientPowerNeed (DeviceManClient,
											   E_DEVICEMAN_DEVICE_ALL,
											   XTRUE);
	   }

		

		}
}


#ifdef XTVSER_FEATURE_HDD_EXTENDER

XSTATUS TestSuite_ExpansionDisk(unsigned long testcase_id)
{
	
	XSTATUS status;
	XINIT_STATE pState;
    XULONG					user_data									= 0;
	XCLIENT_ID pClient_id;
	int msgGroup;
	int j=0;

		Initialise_Script();
	switch(testcase_id)
		{
	
			case  ExpansionDisk_TestCase_1:
			status=ExpansionDisk_1(testcase_id);
			break;

			case  ExpansionDisk_TestCase_2:
			status=ExpansionDisk_2(testcase_id);
			break;

			
			case  ExpansionDisk_TestCase_3:
			status=ExpansionDisk_3(testcase_id);
			break;

			case  ExpansionDisk_TestCase_4:
			status=ExpansionDisk_4(testcase_id);
			break;

			case  ExpansionDisk_TestCase_5:
			status=ExpansionDisk_5(testcase_id);
			break;

			case  ExpansionDisk_TestCase_6:
			status=ExpansionDisk_6(testcase_id);
			break;

			case  ExpansionDisk_TestCase_7:
			status=ExpansionDisk_7(testcase_id);
			break;

			case  ExpansionDisk_TestCase_8:
			status=ExpansionDisk_8(testcase_id);
			break;

			case  ExpansionDisk_TestCase_9:
			status=ExpansionDisk_9(testcase_id);
			break;

			case  ExpansionDisk_TestCase_10:
			status=ExpansionDisk_10(testcase_id);
			break;

			case  ExpansionDisk_TestCase_11:
			status=ExpansionDisk_11(testcase_id);
			break;

			case  ExpansionDisk_TestCase_12:
			status=ExpansionDisk_12(testcase_id);
			break;

			
			case  ExpansionDisk_TestCase_13:
			status=ExpansionDisk_13(testcase_id);
			break;

			case  ExpansionDisk_TestCase_14:
			status=ExpansionDisk_14(testcase_id);
			break;

			case  ExpansionDisk_TestCase_15:
			status=ExpansionDisk_15(testcase_id);
			break;

			case  ExpansionDisk_TestCase_16:
			status=ExpansionDisk_16(testcase_id);
			break;

			case  ExpansionDisk_TestCase_17:
			status=ExpansionDisk_17(testcase_id);
			break;

			case  ExpansionDisk_TestCase_18:
			status=ExpansionDisk_18(testcase_id);
			break;

			case  ExpansionDisk_TestCase_19:
			status=ExpansionDisk_19(testcase_id);
			break;

			case  ExpansionDisk_TestCase_20:
			status=ExpansionDisk_20(testcase_id);
			break;

			case  ExpansionDisk_TestCase_21:
			status=ExpansionDisk_21(testcase_id);
			break;

			case  ExpansionDisk_TestCase_22:
			status=ExpansionDisk_22(testcase_id);
			break;

			
			case  ExpansionDisk_TestCase_23:
			status=ExpansionDisk_23(testcase_id);
			break;

			case  ExpansionDisk_TestCase_24:
			status=ExpansionDisk_24(testcase_id);
			break;

			case  ExpansionDisk_TestCase_25:
			status=ExpansionDisk_25(testcase_id);
			break;

			case  ExpansionDisk_TestCase_26:
			status=ExpansionDisk_26(testcase_id);
			break;

			case  ExpansionDisk_TestCase_27:
			status=ExpansionDisk_27(testcase_id);
			break;

			case  ExpansionDisk_TestCase_28:
			status=ExpansionDisk_28(testcase_id);
			break;

			case  ExpansionDisk_TestCase_29:
			status=ExpansionDisk_29(testcase_id);
			break;

			case  ExpansionDisk_TestCase_30:
			status=ExpansionDisk_20(testcase_id);
			break;

			case  ExpansionDisk_TestCase_31:
			status=ExpansionDisk_31(testcase_id);
			break;

			case  ExpansionDisk_TestCase_32:
			status=ExpansionDisk_32(testcase_id);
			break;

			
			case  ExpansionDisk_TestCase_33:
			status=ExpansionDisk_33(testcase_id);
			break;

			case  ExpansionDisk_TestCase_34:
			status=ExpansionDisk_34(testcase_id);
			break;

			case  ExpansionDisk_TestCase_35:
			status=ExpansionDisk_35(testcase_id);
			break;

			case  ExpansionDisk_TestCase_36:
			status=ExpansionDisk_36(testcase_id);
			break;

			case  ExpansionDisk_TestCase_37:
			status=ExpansionDisk_37(testcase_id);
			break;

			case  ExpansionDisk_TestCase_38:
			status=ExpansionDisk_38(testcase_id);
			break;

			case  ExpansionDisk_TestCase_39:
			status=ExpansionDisk_39(testcase_id);
			break;

			case  ExpansionDisk_TestCase_40:
			status=ExpansionDisk_40(testcase_id);
			break;

			case  ExpansionDisk_TestCase_41:
			status=ExpansionDisk_41(testcase_id);
			break;

			case  ExpansionDisk_TestCase_42:
			status=ExpansionDisk_42(testcase_id);
			break;

			
			case  ExpansionDisk_TestCase_43:
			status=ExpansionDisk_43(testcase_id);
			break;

			
			case  ExpansionDisk_TestCase_44:
			status=ExpansionDisk_44(testcase_id);
			break;

		
			case  ExpansionDisk_TestCase_45:
			status=ExpansionDisk_45(testcase_id);
			break;

			
			case  ExpansionDisk_TestCase_46:
			status=ExpansionDisk_46(testcase_id);
			break;

			case  ExpansionDisk_TestCase_47:
			status=ExpansionDisk_47(testcase_id);
			break;

			case  ExpansionDisk_TestCase_48:
			status=ExpansionDisk_48(testcase_id);
			break;

			
			case  ExpansionDisk_TestCase_49:
			status=ExpansionDisk_49(testcase_id);
			break;

			
			case  ExpansionDisk_TestCase_50:
			status=ExpansionDisk_50(testcase_id);
			break;
	}
	
		return status;

}

XSTATUS remove_ehdd_device()
{
  //NEW
	
	XSTATUS stat=X_ERROR;
	XDEVMAN_LOGICAL_DEVICE_HANDLE phLDevices[XDEVMAN_MAX_SUPPORTED_LOGICAL_DEVICES];
	XDEVMAN_PHYSICAL_DEVICE_HANDLE phPDevices;
	XUSHORT  pReturnedDevicesNum;
	XDEVMAN_LOGICAL_DEVICE_INFO pDeviceInfo;
	XUSHORT  pReturnedDevicesNum_phy, ldCounter;
	stat= XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION, phLDevices,&pReturnedDevicesNum);
	printf("\nXDEVMAN_GetConnectedDevices stat=%d\n",stat);
	for ( ldCounter=0;ldCounter<pReturnedDevicesNum;++ldCounter )
	{
		stat=XDEVMAN_GetDeviceInfo( phLDevices[ldCounter],&pDeviceInfo);	
		printf("\n XDEVMAN_GetDeviceInfo stat=%d\n",stat);
		if(pDeviceInfo.nCapabilitiesFlags==XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE)
		{
			break;
		}
	}	
 	stat=XINIT_RemoveDevice(phLDevices[ldCounter]);
	printf("\nXINIT_RemoveDevice stat=%d\n",stat);
	return stat;
}


#endif

