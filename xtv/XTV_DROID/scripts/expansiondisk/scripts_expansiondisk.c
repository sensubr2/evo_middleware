#include "scripts_expansiondisk.h"
#include "expansiondisk.h"
#include "xapp.h"
#include "xinfo.h"
#include "ctlg.h"


XNOTIFY_PAYLOAD		notify_payload ;
//int prog_index;  	//index for program handles of recordings and reminders (progs_handles)
//int rb_index; 	//index for program handles of RB events (rb_handles)
//XAPP_PROG_SET progs_handles; 

#ifdef XTVSER_FEATURE_HDD_EXTENDER

XSTATUS validate_ihdd_ehdd();

XSTATUS validate_ihdd_ehdd()
{
    XSTATUS status=X_ERROR;
	XSTATUS stat;
	XDEVMAN_LOGICAL_DEVICE pLDevice;
	XUSHORT ihdd_pState=0, ehdd_pState=0;
	XCONMGR_EVENT action=XCONMGR_DEV_ADD;
	XDEVMAN_PROCESS_FORMAT_DATA  pData;

	pLDevice.hLDevice=ihdd_devhandle;
    stat=XDEVMAN_EXPANSION_DISK_GetState(&pLDevice,&ihdd_pState);
	printf("XDEVMAN_EXPANSION_DISK_GetState pState=%d stat =%d\n",ihdd_pState,stat);	
	DroidWait(50);
	if(stat==X_OK)
		{
          pLDevice.hLDevice=ehdd_devhandle;
		  stat=XDEVMAN_EXPANSION_DISK_GetState( &pLDevice,&ehdd_pState);
		  printf("XDEVMAN_EXPANSION_DISK_GetState for EHDD pState=%d stat =%d\n",ehdd_pState,stat);

		  if((ihdd_pState==XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE) && (ehdd_pState==XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE))
		  	{

			  printf("\n EHDD Device is ready\n");
		  	  return X_OK;
		  	}
		  else if((ihdd_pState==XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE) && (ehdd_pState==XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT))
		  	{
			   XDEVMAN_LOGICAL_DEVICE_INFO DeviceInfo;
		  	   printf("\n formating EHDD\n");
		  	   pData.ePartitionType=E_XPARTITION_TYPE_STREAM_AND_DATA;
			   pData.bForbidUpdateModificationTime=XFALSE;
			   pData.bRebootRequired=XFALSE;
			   pData.nCapabilitiesFlags=XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE;
		  	  stat= XDEVMAN_EXPANSION_DISK_Format(&pLDevice,&pData);
			  do 
			  {
				  stat = XDEVMAN_GetDeviceInfo(pLDevice.hLDevice,&DeviceInfo);
				  printf("\nXDEVMAN_EXPANSION_DISK_Format stat=%d\n",stat);
				  DroidWait(20);
				  if ( DeviceInfo.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE )
				  {
				  	break;
				  }
			  }	  
			  while( XTRUE );
			  
	      stat=XINIT_EnableMode (XINIT_MODE_eHDD,XTRUE) ;
	      printf("return status of enablemode\n");			  
			  return stat;
		  	}
		   else if((ihdd_pState==XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE) && (ehdd_pState==XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED))
		   	{
		   	  printf("\n ehdd disconnected\n");
			  return X_ERROR;
		   	}
		   else if((ihdd_pState==XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE) && (ehdd_pState==XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED))
		   	{

			  printf("\n ehdd connected\n");			  
			  return X_OK;
		   	}
		  else
		  	{
		  	  printf("\n HDD error \n");
			  return X_ERROR;
		  	}
		}
	
}



/******************************************************************************/

/*
	ExpansionDisk_TestCase_one:Test chceks A: is bind to drive letter  NDSHDD_000
	Pre condition:Internal hdd and external hdd are working.
	Expected result	:	ihdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE
						ehdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED (FSM: waiting)
	
*/
/******************************************************************************/

XSTATUS ExpansionDisk_1(unsigned long testcase_id)

{
	

	XSTATUS test_status=X_ERROR;
	XTVFSSTATUS stat;
	XCHAR driveLetter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]="A:";
	XCHAR diskLabel[XTV_DISK_LABEL_LENGTH];

		
	stat=XTVFS_GetPartitionLabel(	driveLetter,diskLabel);

	if(stat == XTVFS_SUCCEED)
		{
	
	if(!strncmp((char*)diskLabel,(char *)XDEVMAN_INTERNAL_DISK_LABEL,XTV_DISK_LABEL_LENGTH))

		{
		 test_status=X_OK;
		}

		}		
	printf("ExpansionDisk_TestCase_one  disklabel=%s status=%d stat =%d\n", diskLabel,test_status,stat);	
	return test_status;
}



/******************************************************************************/

/*
	ExpansionDisk_TestCase_two:Test chceks B: is bind to drive letter  NDSHDD_001
	Pre condition:Internal hdd and external hdd are working.
	Expected result	:	ihdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE
						ehdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED (FSM: waiting)
	
*/
/******************************************************************************/


XSTATUS ExpansionDisk_2(unsigned long testcase_id)

{

	XSTATUS test_status=X_ERROR;
	XTVFSSTATUS stat;
	XCHAR diskLabel[XTV_DISK_LABEL_LENGTH];
	XDEVMAN_LOGICAL_DEVICE pLDevice;
	XUSHORT pState=0;

		
	stat=XTVFS_GetPartitionLabel(ehdddriveLetter_bind,diskLabel);

	if(stat == XTVFS_SUCCEED)
		{
	
	if(!strncmp((char*)diskLabel,(char *)XDEVMAN_EXTERNAL_DISK_LABEL,XTV_DISK_LABEL_LENGTH))

		{
		 test_status=X_OK;
		}

		}	
	

	
	printf("ExpansionDisk_two  disklabel=%s status=%d stat =%d\n", diskLabel,test_status,stat);	
	return test_status;
}



/******************************************************************************/

/*
	ExpansionDisk_three:Test chceks if ihdd is activate and ehdd is in waiting state 
	Pre condition:Internal hdd and external hdd are working
	Expected result	:	ihdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE
						ehdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED (FSM: waiting)
	
*/
/******************************************************************************/



XSTATUS ExpansionDisk_3(unsigned long testcase_id)
{
	XSTATUS status=X_ERROR;
	XSTATUS stat;
	XDEVMAN_LOGICAL_DEVICE pLDevice;
	XUSHORT ihdd_pState=0, ehdd_pState=0;

	//internal hdd
	pLDevice.hLDevice=ihdd_devhandle;
		
	stat=XDEVMAN_EXPANSION_DISK_GetState(&pLDevice,&ihdd_pState);
	printf("XDEVMAN_EXPANSION_DISK_GetState pState=%d\n",ihdd_pState);	

	if(stat ==X_OK){
	//external hdd
	pLDevice.hLDevice=ehdd_devhandle;;
	
	
	stat=XDEVMAN_EXPANSION_DISK_GetState(&pLDevice,&ehdd_pState);
	printf("XDEVMAN_EXPANSION_DISK_GetState pState=%d\n",ehdd_pState);
		}

	if(stat ==X_OK){
	if(ihdd_pState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE & ehdd_pState == XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED)
		stat=X_OK;
	else
		stat=X_ERROR;
		}
	
	if(stat == XSTATUS_OK)
		status =XSTATUS_OK;
	else
		status =X_ERROR;

		
	printf("ExpansionDisk_three Status=%d ihdd_state =%d ehdd_state=%d\n",status, ihdd_pState,ehdd_pState);
	
	return status;

}

/******************************************************************************/

/*
	ExpansionDisk_four:Coldplugin  test:Test chceks FOREIGN_FORMAT notification is sent for new hdd
	Pre condition:Internal hdd and external hdd are working
	Expected result	:	ihdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE
						ehdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT (FSM: waiting)
	
*/
/******************************************************************************/

XSTATUS ExpansionDisk_4(unsigned long testcase_id)
{
	XSTATUS status=X_ERROR;
	XSTATUS stat;
	XDEVMAN_LOGICAL_DEVICE pLDevice;
	XUSHORT ihdd_pState=0, ehdd_pState=0;
	
	 Initialise_Script();

	//internal hdd
	pLDevice.hLDevice=ihdd_devhandle;
			
	stat=XDEVMAN_EXPANSION_DISK_GetState(&pLDevice,&ihdd_pState);
	printf("XDEVMAN_EXPANSION_DISK_GetState pState=%d\n",ihdd_pState);	
	
	if(stat ==X_OK){
	//external hdd
	pLDevice.hLDevice=ehdd_devhandle;;
		
		
	stat=XDEVMAN_EXPANSION_DISK_GetState(&pLDevice,&ehdd_pState);
	printf("XDEVMAN_EXPANSION_DISK_GetState pState=%d\n",ehdd_pState);
		}
	
	if(stat ==X_OK)
		{
	if(ihdd_pState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE & ehdd_pState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT)
	stat=X_OK;
	else
	stat=X_ERROR;
		}
		
	
	if(stat == XSTATUS_OK)
			status =XSTATUS_OK;
	else
			status =X_ERROR;

			
	printf("ExpansionDisk_four Status=%d ihdd_state =%d ehdd_state=%d\n",status, ihdd_pState,ehdd_pState);
		
	return status;


}

/******************************************************************************/

/*
	ExpansionDisk_four:Coldplugin  test:Test chceks FOREIGN_FORMAT notification is sent for new hdd ,Don’t format  and disconnect the ehdd
	Pre condition:Internal hdd and external hdd are working
	Expected result	:	ihdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE
						ehdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED (FSM: waiting)
	
*/
/******************************************************************************/

XSTATUS ExpansionDisk_5(unsigned long testcase_id)
{


	XSTATUS status=X_ERROR;
	XSTATUS stat;
	XDEVMAN_LOGICAL_DEVICE pLDevice;
	XUSHORT ihdd_pState=0, ehdd_pState=-1;
	XCONMGR_EVENT action=XCONMGR_DEV_REMOVE;
	int timeout=10000;
	int timedepth=2;
	 Initialise_Script();

	//internal hdd
	pLDevice.hLDevice=ihdd_devhandle;
			
	stat=XDEVMAN_EXPANSION_DISK_GetState(&pLDevice,&ihdd_pState);
	printf("XDEVMAN_EXPANSION_DISK_GetState pState=%d stat =%d\n",ihdd_pState,stat);	
	
	if(stat ==X_OK){
	//external hdd
	pLDevice.hLDevice=ehdd_devhandle;;
		
		
	stat=XDEVMAN_EXPANSION_DISK_GetState(&pLDevice,&ehdd_pState);
	printf("XDEVMAN_EXPANSION_DISK_GetState pState=%d stat=%d\n",ehdd_pState,stat);
		}
	
	if(stat ==X_OK){
	if(ihdd_pState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE & ehdd_pState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT)
		{
	Device_ADD_Remove(action);
	SCRIPT_SetNotifyPayload ( 0, E_XDEVMAN_NOTIFY_DEVICE_ACTIVITY , E_XDEVMAN_ACTIVITY_TYPE_PHYSICAL_DEVICE_DISCONNECTED, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
	if(stat ==X_OK)
	stat=DroidWait_Xdevman_Callback(pLDevice.hLDevice,XDEVMAN_DISK_ACTIVATION_STATE_DISCONNECTED,timeout);
	printf("droid stat1=%d\n",stat);
	if(stat ==X_OK)
	stat=DroidWait_Xdevman_Callback(pLDevice.hLDevice,XDEVMAN_DISK_ACTIVATION_STATE_UNDEF,timeout);
	
	//DroidWait(10000);
	printf("droid stat=%d\n",stat);
		}
	else
		stat=X_ERROR;
		
		}
	if(stat == XSTATUS_OK)
		status =XSTATUS_OK;
	else
		status =X_ERROR;

	
	
			
	printf("ExpansionDisk_five Status=%d ihdd_state =%d ehdd_state=%d\n",status, ihdd_pState,ehdd_pState);
	printf("ehdd_devhandle end of script 5=%d\n",ehdd_devhandle);	
	return status;

}


/******************************************************************************/

/*
	ExpansionDisk_six:Coldplugin  test:Insert the foreign ehdd ,Format the ehdd on getting Foreign format notification
	Pre Condition :Test should be run after ExpansionDisk_five
													
	Pre condition:Internal hdd and external hdd are working
	Expected result	:	ihdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE
						ehdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED (FSM: waiting)
	
*/
/******************************************************************************/


XSTATUS ExpansionDisk_6(unsigned long testcase_id)
{
	XSTATUS status=X_ERROR;
	XSTATUS stat;
	XDEVMAN_LOGICAL_DEVICE pLDevice;
	XUSHORT ihdd_pState=0, ehdd_pState=0;
	XCONMGR_EVENT action=XCONMGR_DEV_ADD;
	int timeout=10000;
	XDEVMAN_PROCESS_INFO processInfo;
	XCHAR driveLetter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]="B:";
	XCHAR diskLabel[XTV_DISK_LABEL_LENGTH];
	int timedepth=2;

	Initialise_Script();

	
	//internal hdd
	pLDevice.hLDevice=ihdd_devhandle;
			
	stat=XDEVMAN_EXPANSION_DISK_GetState(&pLDevice,&ihdd_pState);
	printf("XDEVMAN_EXPANSION_DISK_GetState pState=%d\n",ihdd_pState);	
	
	
	
	
	//Insert the device again
	Device_ADD_Remove(action);
	
	SCRIPT_SetNotifyPayload ( 0, E_XDEVMAN_NOTIFY_DEVICE_ACTIVITY , E_XDEVMAN_ACTIVITY_TYPE_PHYSICAL_DEVICE_DETECTED, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout);
	DroidWait(60);

	pLDevice.hLDevice=ehdd_devhandle;

	if(stat ==X_OK)
	stat=DroidWait_Xdevman_Callback(pLDevice.hLDevice,XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT,timeout);

	if(stat ==X_OK)
		{
	//external hdd
	
	stat=XDEVMAN_EXPANSION_DISK_GetState(&pLDevice,&ehdd_pState);
	printf("XDEVMAN_EXPANSION_DISK_GetState pState=%d\n",ehdd_pState);
		}	
	
	if(stat ==X_OK)
		{
	if((ihdd_pState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE) & (ehdd_pState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT))
	
		{
		
		printf("Formatting the ehdd\n");
		stat = XDEVMAN_SetDefaultProcessInfo(E_XDEVMAN_PROCESS_TYPE_FORMAT, &processInfo);
		if(stat ==X_OK)
			{
		processInfo.type = E_XDEVMAN_PROCESS_TYPE_FORMAT;
		processInfo.data.formatData.nCapabilitiesFlags = XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE;
		processInfo.data.formatData.bRebootRequired = XFALSE;

		stat=XDEVMAN_RunProcess(pLDevice.hLDevice,&processInfo);

		if(stat ==X_OK)
			{
			DroidWait(60);
					
		stat=DroidWait_Xdevman_Callback(pLDevice.hLDevice,XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED,timeout);
		printf("droid stat1=%d\n",stat);
		if(stat ==X_OK)
		stat=DroidWait_Xdevman_Callback(pLDevice.hLDevice,XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE,timeout);

		if(stat ==X_OK)
		stat=XDEVMAN_EXPANSION_DISK_GetState(&pLDevice,&ehdd_pState);

		if(stat ==X_OK)
			{
			if(ehdd_pState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE)
			stat =X_OK;
			else
			stat =X_ERROR;
			}
				

			}

		if(stat == X_OK)
			{

			stat=XTVFS_GetPartitionLabel(ehdddriveLetter_bind,diskLabel);

				if(stat == XTVFS_SUCCEED)
					{
	
					if(!strncmp((char*)diskLabel,(char *)XDEVMAN_EXTERNAL_DISK_LABEL,XTV_DISK_LABEL_LENGTH))
						 status=X_OK;
					else
						 status=X_ERROR;						 			
									

					}	
			}
			

			}
		
		}
	else 
		{
		stat=X_ERROR;
		}
		}
	
	if(stat == XSTATUS_OK)
		status =XSTATUS_OK;
	else
		status =X_ERROR;

	
	printf("ehdd_devhandle=%d\n",ehdd_devhandle);
			
	printf("ExpansionDisk_six Status=%d ihdd_state =%d ehdd_state=%d\n",status, ihdd_pState,ehdd_pState);
	
	return status;


}

/******************************************************************************/

/*
	ExpansionDisk_7:Coldplugin  test:Enable ehdd mode
	Pre Condition :Test should be run after ExpansionDisk_6
													
	Pre condition:Internal hdd and external hdd are working
	Expected result	:	ihdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE
						ehdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED (FSM: waiting)
	
*/
/******************************************************************************/

XSTATUS ExpansionDisk_7(unsigned long testcase_id)
{
	XSTATUS status=X_ERROR;
	XTVFSSTATUS stat;
	XCHAR driveLetter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH]="B:";
	XCHAR diskLabel[XTV_DISK_LABEL_LENGTH];
	XDEVMAN_LOGICAL_DEVICE pLDevice;
	XUSHORT ihdd_pState=0, ehdd_pState=-1;
	int timeout=10000;
	int timedepth=2;
	
	 Initialise_Script();
	 printf("ehdd_devhandle=%d\n",ehdd_devhandle);

	//internal hdd
	pLDevice.hLDevice=ihdd_devhandle;
			
	stat=XDEVMAN_EXPANSION_DISK_GetState(&pLDevice,&ihdd_pState);
	printf("XDEVMAN_EXPANSION_DISK_GetState pState=%d stat =%d\n",ihdd_pState,stat);	
	
	if(stat ==X_OK){
	//external hdd
	pLDevice.hLDevice=ehdd_devhandle;
		
		
	stat=XDEVMAN_EXPANSION_DISK_GetState(&pLDevice,&ehdd_pState);
	printf("XDEVMAN_EXPANSION_DISK_GetState for pLDevice.hLDevice =%d pState=%d stat=%d\n",pLDevice.hLDevice,ehdd_pState,stat);
		}
	
	if(stat ==X_OK)
		{
	if(ihdd_pState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE & ehdd_pState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE)
		{

	stat=XINIT_EnableMode (XINIT_MODE_eHDD,XTRUE) ;
	printf("return status of enablemode\n");

	DroidWait(60);
	
	
	if(stat ==X_OK)
		{
	SCRIPT_SetNotifyPayload ( 0, E_eHDDMGR_NOTIFY_eHDD_ACTIVITY , eHDD_ACTIVITY_ACTIVATION_START, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
		}

	if(stat ==X_OK)
		{
	SCRIPT_SetNotifyPayload ( 0, E_eHDDMGR_NOTIFY_eHDD_ACTIVITY , eHDD_ACTIVITY_GHOST_CLEANUP_START, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
		}

	if(stat ==X_OK)
		{
	SCRIPT_SetNotifyPayload ( 0, E_eHDDMGR_NOTIFY_eHDD_ACTIVITY , eHDD_ACTIVITY_CATALOG_SYNC_START, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
		}
		
	if(stat ==X_OK)
		{
	SCRIPT_SetNotifyPayload ( 0, E_eHDDMGR_NOTIFY_eHDD_ACTIVITY , eHDD_ACTIVITY_ACTIVATION_COMPLETE, &notify_payload ) ;
	stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
		}

	//DroidWait(10000);
	printf("droid stat=%d\n",stat);
		}
	else
		stat=X_ERROR;

		}

	
	if(stat == XSTATUS_OK)
		status =XSTATUS_OK;
	else
		status =X_ERROR;

	
	
			
	printf("ExpansionDisk_seven Status=%d ihdd_state =%d ehdd_state=%d\n",status, ihdd_pState,ehdd_pState);
		
	return status;


	
}

/******************************************************************************/

/*
	ExpansionDisk_eight:Coldplugin  test:Cold plugin  a  new hdd when internal disk is NOT connected
	Pre Condition :Test should be run without internal disk 
													
	Pre condition:Internal hdd and external hdd are working
	Expected result	:	ihdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE
						ehdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED (FSM: waiting)
	
*/
/******************************************************************************/

XSTATUS ExpansionDisk_8(unsigned long testcase_id)
{
	
	XSTATUS status=X_ERROR;
	XSTATUS stat;
	XDEVMAN_LOGICAL_DEVICE pLDevice;
	XUSHORT ehdd_pState=0;
		
	 Initialise_Script();
	
	//internal hdd
	pLDevice.hLDevice=ehdd_devhandle;
				
	stat=XDEVMAN_EXPANSION_DISK_GetState(&pLDevice,&ehdd_pState);
	printf("XDEVMAN_EXPANSION_DISK_GetState pState=%d\n",ehdd_pState);
		
	if(stat ==X_OK)
		{
	if(ehdd_pState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT)
	stat=X_OK;
	else
	stat=X_ERROR;
		}
	if(stat == XSTATUS_OK)
	status =XSTATUS_OK;
	else
	status =X_ERROR;
				
	printf("ExpansionDisk_eight Status=%d ehdd_state=%d\n",status,ehdd_pState);
	return status;
}

/******************************************************************************/

/*
	ExpansionDisk_nine:Coldplugin  test:Cold plugin  a  new hdd when internal disk is corrupted
	Pre Condition :Test should be run with corrupted internal disk 
													
	Pre condition:Internal hdd and external hdd are working
	Expected result	:	ihdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT
						ehdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT
	
*/
/******************************************************************************/


XSTATUS ExpansionDisk_9(unsigned long testcase_id)
{

	XSTATUS status=X_ERROR;
	XSTATUS stat;
	XDEVMAN_LOGICAL_DEVICE pLDevice;
	XUSHORT ihdd_pState=0, ehdd_pState=0;

	
	Initialise_Script();

	//internal hdd
	pLDevice.hLDevice=ihdd_devhandle;
		
	stat=XDEVMAN_EXPANSION_DISK_GetState(&pLDevice,&ihdd_pState);
	printf("XDEVMAN_EXPANSION_DISK_GetState pState=%d\n",ihdd_pState);	

	if(stat ==X_OK){
	//external hdd
	pLDevice.hLDevice=ehdd_devhandle;;
	
	
	stat=XDEVMAN_EXPANSION_DISK_GetState(&pLDevice,&ehdd_pState);
	printf("XDEVMAN_EXPANSION_DISK_GetState pState=%d\n",ehdd_pState);
		}

	if(stat ==X_OK){
	if(ihdd_pState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT & ehdd_pState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT)
		status=X_OK;
	else
		status=X_ERROR;
		}
	
	if(stat == XSTATUS_OK)
		status =XSTATUS_OK;
	else
		status =X_ERROR;

		
	printf("ExpansionDisk_nine Status=%d ihdd_state =%d ehdd_state=%d\n",status, ihdd_pState,ehdd_pState);
	
	return status;

	
}

/******************************************************************************/

/*
	ExpansionDisk_ten:Coldplugin  test:Cold plugin  a xtvfs formatted EHDD with label NDSHDD_001
	Pre Condition :Test should be run working internal HDD
													
	Pre condition:Internal hdd and external hdd are working
	Expected result	:	ihdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE
						ehdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE
	
*/
/******************************************************************************/

XSTATUS ExpansionDisk_10(unsigned long testcase_id)
{

	XSTATUS status=X_ERROR;
	XSTATUS stat;
	XDEVMAN_LOGICAL_DEVICE pLDevice;
	XUSHORT ihdd_pState=0, ehdd_pState=0;

	
	Initialise_Script();
	//internal hdd
	pLDevice.hLDevice=ihdd_devhandle;
		
	stat=XDEVMAN_EXPANSION_DISK_GetState(&pLDevice,&ihdd_pState);
	printf("XDEVMAN_EXPANSION_DISK_GetState pState=%d\n",ihdd_pState);	

	if(stat ==X_OK){
	//external hdd
	pLDevice.hLDevice=ehdd_devhandle;;
	
	
	stat=XDEVMAN_EXPANSION_DISK_GetState(&pLDevice,&ehdd_pState);
	printf("XDEVMAN_EXPANSION_DISK_GetState pState=%d\n",ehdd_pState);
		}

	if(stat ==X_OK){
	if(ihdd_pState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE & ehdd_pState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE)
		stat=X_OK;
	else
		stat=X_ERROR;
		}
	
	if(stat == XSTATUS_OK)
		status =XSTATUS_OK;
	else
		status =X_ERROR;

		
	printf("ExpansionDisk_ten Status=%d ihdd_state =%d ehdd_state=%d\n",status, ihdd_pState,ehdd_pState);

	return status;
}

	XSTATUS ExpansionDisk_14(unsigned long testcase_id)
	{
			XSTATUS test_status=X_ERROR;
			XSTATUS stat;
			XDEVMAN_LOGICAL_DEVICE pLDevice;
			XUSHORT ihdd_pState=0, ehdd_pState=0;
			int timeout=10000;
			XSTATUS notify_stat;
			int delta=0;
			XBOOL * conflict_exists=XFALSE;
			XBOOL do_commit;
			MWARE_TIME current_time;
			XULONG starttime;
			XULONG endtime;
			XULONG waittime;
			XULONG time_correction;
			XDURATION egt_duration;
			XPROGRAM_ID  prog_id ; 
			XPOSITION_OFFSET  origin ; 
			XLONG  position_in_ms ; 
			XDATA  data_val ; 
			XBOOL  bool_val ; 
			XUCHAR	string_val[XAPP_MAX_STRING_PROP]  ; 
			XLONG  speed ; 
	        int timedepth=10;
			int loop=0;
			int channel =101;
		
	        	Initialise_Script();
	
			stat= SCRIPT_InitTest ( 5, XTRUE, XTRUE, 120 ); 
			if (stat != XSTATUS_OK) { 
			XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
			return stat;
				}
			
			while(loop<5){
			channel=channel+loop;
					
			if(stat == XSTATUS_OK)
				{
			XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= Live view in channel[%d]*/\">",channel);
			stat=XAPP_LIVE_Viewing(channel);			
				}
	
			if(stat ==XSTATUS_OK)
				{
				XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= start review buffer in channel[101]*/\">");
				stat = XAPP_RB_Start();  
				DroidWait(300);//wait for 5 mins
				}
			loop++;
				}
			if(stat ==X_OK)
				test_status =X_OK;
			else
				test_status =X_ERROR;
						
			printf("ExpansionDisk_eleven Status=%d ihdd_state =%d ehdd_state=%d\n",test_status, ihdd_pState,ehdd_pState);
			return test_status;
	
	}
	



/******************************************************************************/

/*
	ExpansionDisk_11:Live view + Recording without RB
	steps:
	1)Live view on channel 1
	2)Start recording and wait for the recording to finish
	
	Expected result	:
	1)lIve starts and recording starts
						
	
*/
/******************************************************************************/

XSTATUS ExpansionDisk_12(unsigned long testcase_id)
{
		XSTATUS test_status=X_ERROR;
		XSTATUS stat;
		XDEVMAN_LOGICAL_DEVICE pLDevice;
		XUSHORT ihdd_pState=0, ehdd_pState=0;
		int timeout=10000;
		XSTATUS notify_stat;
		int delta=0;
		XBOOL * conflict_exists=XFALSE;
		XBOOL do_commit;
		MWARE_TIME current_time;
		XULONG starttime;
		XULONG endtime;
		XULONG waittime;
		XULONG time_correction;
		int timedepth=2;


		stat|= XAPP_AUTO_GetTimeCorrection (10, &time_correction);
		printf("time_correction is =%d\n",time_correction);
	

		stat= SCRIPT_InitTest ( 10,	XFALSE, XTRUE, 356 ); 
		if (stat != XSTATUS_OK) { 
		XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
		return stat;
			}
		Initialise_Script();

		
		if(stat == XSTATUS_OK)
			{
		XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= Live view in channel[101]*/\">");
		stat=XAPP_LIVE_Viewing(101);			
			}

		if(stat ==XSTATUS_OK)
			{
		//	XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= start review buffer in channel[101]*/\">");
		//	stat = XAPP_RB_Start();  
		//	DroidWait(120);//wait for 2 mins
		//	XAPP_Debug (XAPP_REPORT, "wating over");
		GetEventstartEndTime( 101,delta ,&starttime,&endtime);
		
		XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=Book for recording event[1] at start_time=T0+[0]min on channel[101] */\">");
 		stat|= XAPP_CTLG_BookRecordingAtDelta (101, delta,  &progs_handles.progs[0], 0); 
		progs_handles.num_progs++; 
    

		stat|= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 
		stat |= XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
		do_commit=XTRUE;   
		stat |= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 
		}

		stat = XAPP_SCHED_GetCurrentTime (&current_time);
		waittime=endtime-current_time.time;
		printf("waittime is =%d\n",waittime);
		

		
			
		SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_START_RECORD, 0, &notify_payload ) ;
		stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);

		if(waittime >0)
		DroidWait(waittime);
		DroidWait(60);
		if(stat == XSTATUS_OK)
			{
		XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= Live view in channel[101]*/\">");
		stat=XAPP_LIVE_Viewing(101);			
		printf("live veiw ststua=%d\n",stat);
			}
				
		if(stat ==X_OK)
			test_status =X_OK;
		else
			test_status =X_ERROR;
					
		printf("ExpansionDisk_eleven Status=%d ihdd_state =%d ehdd_state=%d\n",test_status, ihdd_pState,ehdd_pState);
		return test_status;

}



XSTATUS ExpansionDisk_13(unsigned long testcase_id)
{
		XSTATUS test_status=X_ERROR;
		XSTATUS stat;
		XDEVMAN_LOGICAL_DEVICE pLDevice;
		XUSHORT ihdd_pState=0, ehdd_pState=0;
		int timeout=10000;
		XSTATUS notify_stat;
		int delta=0;
		XBOOL * conflict_exists=XFALSE;
		XBOOL do_commit;
		MWARE_TIME current_time;
		XULONG starttime;
		XULONG endtime;
		XULONG waittime;
		XULONG time_correction;
		XDURATION egt_duration;
		XPROGRAM_ID  prog_id ; 
		XPOSITION_OFFSET  origin ; 
		XLONG  position_in_ms ; 
		XDATA  data_val ; 
		XBOOL  bool_val ; 
		XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
		XLONG  speed ; 
	



		stat|= XAPP_AUTO_GetTimeCorrection (10, &time_correction);
		printf("time_correction is =%d\n",time_correction);
	

		stat= SCRIPT_InitTest ( 10,	XTRUE, XTRUE, 356 ); 
		if (stat != XSTATUS_OK) { 
		XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
		return stat;
			}
		Initialise_Script();
		

		stat=XAPP_SETUP_GetEndRecordGuardTime(&egt_duration )  ;
		egt_duration=egt_duration/1000;//convert in seconds
		
		if(stat == XSTATUS_OK)
			{
		XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= Live view in channel[101]*/\">");
		stat=XAPP_LIVE_Viewing(101);			
			}

		if(stat ==XSTATUS_OK)
			{
			XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= start review buffer in channel[101]*/\">");
			stat = XAPP_RB_Start();  
			DroidWait(300);//wait for 5 mins
			}	
		if(stat ==X_OK)
			test_status =X_OK;
		else
			test_status =X_ERROR;
					
		printf("ExpansionDisk_eleven Status=%d ihdd_state =%d ehdd_state=%d\n",test_status, ihdd_pState,ehdd_pState);
		return test_status;

}




XSTATUS ExpansionDisk_11(unsigned long testcase_id)
{
 {
		XSTATUS test_status=X_ERROR;
		XSTATUS stat;
		XDEVMAN_LOGICAL_DEVICE pLDevice;
		XUSHORT ihdd_pState=0, ehdd_pState=0;
		int timeout=10000;
		XSTATUS notify_stat;
		int delta=0;
		XBOOL * conflict_exists=XFALSE;
		XBOOL do_commit;
		MWARE_TIME current_time;
		XULONG starttime;
		XULONG endtime;
		XULONG waittime;
		XULONG time_correction;
		XDURATION egt_duration;
		XPROGRAM_ID  prog_id ; 
		XPOSITION_OFFSET  origin ; 
		XLONG  position_in_ms ; 
		XDATA  data_val ; 
		XBOOL  bool_val ; 
		XUCHAR  string_val[XAPP_MAX_STRING_PROP]  ; 
		char  check_name[XAPP_MAX_NAME] ; 
		XLONG  speed ; 
		int timedepth=2;
		int channel =101;
		int index;
        XPROP_TYPE prop_type;
       		/* Test Initialisation*/
		
	    Initialise_Script();
		Script_InitHandlesArrays();

		stat= SCRIPT_InitTest ( 5, XTRUE, XTRUE, 120 ); 
		if (stat != XSTATUS_OK) { 
		XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
		return stat;
				}

		/* Test steps*/
		XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= Set RB=0*/\">");
		stat=XAPP_SETUP_SetReviewBufferDuration ( 0) ;

		
		if(stat == XSTATUS_OK)
			{
		XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= Live view in channel[101]*/\">");
		stat=XAPP_LIVE_Viewing(channel);			
			}

		if(stat ==XSTATUS_OK)
			{
		XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= Live pause buffer in channel[101]*/\">");
		stat = XAPP_RB_LivePause();  
			}	

		if(stat ==XSTATUS_OK)
			{
		
		delta=5;
		GetEventstartEndTime( channel,delta ,&starttime,&endtime);

		XAPP_SCHED_GetCurrentTime (&current_time);

		waittime=endtime-current_time.time;
		printf("waittime is =%d\n",waittime);

		waittime=waittime-1;

		if(waittime >0)
		DroidWait(waittime);
		
		
		SCRIPT_SetNotifyPayload ( 0, E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD, 0, &notify_payload ) ;
		stat=DroidWait_Xclient_Notification(&notify_payload,timeout,timedepth);
			}

		if(stat ==XSTATUS_OK)
			{

		stat= XAPP_RB_CATALOG_Open ((XUCHAR*)"xapp_rb_cat"); 
		index=0;	
		stat= XAPP_RB_GetItem (index, &rb_handles.progs[0], (XUCHAR*) check_name );  
			
		index=1;	
		stat= XAPP_RB_GetItem (index, &rb_handles.progs[1], (XUCHAR*) check_name );  
			
		stat= XAPP_RB_CATALOG_Close ();  
			
		
		XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+742sec--Save From Reviev Buffer rb_event[0],as event[0] */\">");
		stat=XAPP_RB_SaveItem	(rb_handles.progs[0]);	
		stat=SCRIPT_SetHandle	(SFRB_HANDLE, rb_handles.progs[0]);  
		stat= XAPP_RCM_DiskBooking (progs_handles.progs[0], &conflict_exists); 			
		stat = XAPP_RCM_TunerBooking (progs_handles.progs[0], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 			
		do_commit=XTRUE;   
		stat= XAPP_CTLG_FinishProcess (progs_handles.progs[0], do_commit); 


		XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+742sec--Save From Reviev Buffer rb_event[1],as event[1] */\">");
		stat=XAPP_RB_SaveItem	(rb_handles.progs[1]);	
		stat=SCRIPT_SetHandle	(SFRB_HANDLE, rb_handles.progs[1]);  
		stat= XAPP_RCM_DiskBooking (progs_handles.progs[1], &conflict_exists); 			
		stat = XAPP_RCM_TunerBooking (progs_handles.progs[1], XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 			
		do_commit=XTRUE;   
		stat= XAPP_CTLG_FinishProcess (progs_handles.progs[1], do_commit); 
		DroidWait(120);

		
		XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1418sec--Start Playback of event[0], at speed [1000], from [0]msec */\">");
		stat= XAPP_CTLG_GetProperty ( progs_handles.progs[0] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id,&prop_type); 
 		speed=1000;    
		origin=0;   
		position_in_ms=0;  
 		stat= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 
		DroidWait(2);

		XAPP_Debug (XAPP_REPORT, "</STEP><STEP name=\"/* T0+1418sec--Start Playback of event[1], at speed [1000], from [0]msec */\">");
		stat= XAPP_CTLG_GetProperty ( progs_handles.progs[1] ,  E_XCATALOG_PROP_PROGRAM_ID , &data_val ,  &bool_val, string_val, &prog_id,&prop_type); 
 		speed=1000;    
		origin=0;   
		position_in_ms=0;  
 		stat= XAPP_PLAY_Start (prog_id, speed, origin, position_in_ms); 
		DroidWait(2);
		
		XAPP_Debug (XAPP_REPORT, "</STEP><STEP name= Live view in channel[101]*/\">");
		stat=XAPP_LIVE_Viewing(channel);	

		}

		
		if(stat ==X_OK)
		test_status =X_OK;
		else
		test_status =X_ERROR;
					
		printf("ExpansionDisk_14 Status=%d ihdd_state =%d ehdd_state=%d\n",test_status, ihdd_pState,ehdd_pState);
		return test_status;

}

}

/******************************************************************************/

/*
	ExpansionDisk_15: 
	Transfer of partial events 

	Pre condition:Internal hdd and external hdd are working
	Expected result	:	ihdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE
						ehdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE
	
*/
/******************************************************************************/



XSTATUS ExpansionDisk_15(unsigned long testcase_id)
{
	XSTATUS status=X_ERROR;
	XSTATUS stat;
	XDEVMAN_LOGICAL_DEVICE pLDevice;
	XUSHORT ihdd_pState=0, ehdd_pState=-1;
	XCONMGR_EVENT action=XCONMGR_DEV_REMOVE;
	int timeout=10000;
	int timedepth=2;
	XBOOL flag1= XFALSE;
	XBOOL flag2= XFALSE;
	MWARE_TIME currentTime;
	XTIME xTime;
	XPROGHANDLE  prog_handle;
	XPROGHANDLE  prog_handle1;
	XBOOL conflict_exists;
	XPROGHANDLE prog_handle_check;
	XULONG pNumEntries;
	XBOOL do_commit;
	XCATHANDLE  pCat_handle;
	XCATHANDLE eHDD_cat_handle;
	filterFUNC eHDDContentFilterFunc =XNULL;
	/* XINIT_STATE */ int  pState;
	XPROGRAM_ID  p_prog_id;
	int i;
    
	stat=XAPP_GetCatalog(&pCat_handle);
   
	DroidWait(100);
    
	stat=validate_ihdd_ehdd();
    stat=XINIT_GetState(&pState);
    printf("\nXINIT_GetState =%d pstate=%d\n",stat,pState);
    stat=XINIT_EnableMode (XINIT_MODE_eHDD,XTRUE) ;
	printf("return status of enablemode=%d\n",stat);
	if(stat==X_OK)
		{
		  stat=XAPP_LIVE_Viewing(1);
		  DroidWait(20);
		  printf("\nXAPP_LIVE_Viewing =%d\n",stat);
		  MWARE_GetCurrentTime(&currentTime);
		  xTime.milli=currentTime.milli;
		  xTime.time=currentTime.time;
		  stat=XAPP_CTLG_BookRecording(1,&xTime,&prog_handle,XFALSE);
		  printf("\nXAPP_CTLG_BookRecordingAtDelta for recording1 %d\n",stat);
		  stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	      stat |= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	     
	      if(conflict_exists)
	      do_commit=XFALSE;   
	      else
	      do_commit=XTRUE;  
	      stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
         printf("\nXAPP_CTLG_FinishProcess1 stat=%d \n",stat);
	     /*1sr */
          DroidWait(3*60);
		 stat=XCATALOG_GetProgramId(pCat_handle,
prog_handle,&p_prog_id);
		 printf("\n XCATALOG_GetProgramId stat =%d prog_id=%u\n",stat,p_prog_id);
		 
		 stat=XPVR_StopCurrentRecording(p_prog_id);
		 printf("\nXPVR_StopCurrentRecording stat=%d\n",stat);
		 
		}
	else
		{
		  printf("\nvalidation failed\n");
		  return X_ERROR;
		}
	
	   DroidWait(4*60);  /* time delay for tranfer*/
	   DroidWait(4*60); 
	   XAPP_LIVE_Viewing(2);
	   DroidWait(4*60);

	      stat |= APPFUNC_GetFilterByType(E_XFILTER_EXTERNAL_DEVICE_SPECIFIC_RECORD,&eHDDContentFilterFunc);
		  stat |= CATALOG_OpenPSCCatalog (&eHDD_cat_handle,eHDDContentFilterFunc, XNULL,(unsigned char*)"CTLG_EXTERNAL_CONTENT");
		 
               if(stat == X_OK){
                stat = XCATALOG_SetFilterData(eHDD_cat_handle,(XULONG)ehdd_devhandle);
			    
                }
	   stat=XCATALOG_GetNumItems( eHDD_cat_handle,&pNumEntries);
	   printf("\n XCATALOG_GetNumItems =%d\n",pNumEntries);
	   for(i=0;i<pNumEntries;i++)
	   	{
	   	  stat=XCATALOG_GetItem(eHDD_cat_handle,&prog_handle_check,i);
		  if(prog_handle==prog_handle_check)
		  	flag1=XTRUE;
		  
	   	}
	   XCATALOG_Close(pCat_handle);
	   XCATALOG_Close(eHDD_cat_handle);
	   if(flag1==XTRUE)
	   	stat=X_OK;
       else
	   	stat=X_ERROR;
	
   return stat;

}

/******************************************************************************/

/*
	ExpansionDisk_16: 
	1) 
	Pre condition:Internal hdd and external hdd are working
	Expected result	:	ihdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE
						ehdd 	:=DISCONNECTED state	
*/
/******************************************************************************/

XSTATUS ExpansionDisk_16(unsigned long testcase_id)
{  
  /* first validate both the HDD 
        remove the ehdd*/
	XSTATUS stat=X_ERROR;
    XDEVMAN_LOGICAL_DEVICE pLDevice;
	XUSHORT ihdd_pState=0, ehdd_pState=0;
 	DroidWait(100);
    stat=validate_ihdd_ehdd();
    if(stat==X_OK)
    	{ 
    	  stat=remove_ehdd_device();
		  printf("\nremove_ehdd_device stat=%d\n",stat);
		  DroidWait(60);
		  pLDevice.hLDevice=ehdd_devhandle;
		  stat=XDEVMAN_EXPANSION_DISK_GetState( &pLDevice,&ehdd_pState);
          printf("XDEVMAN_EXPANSION_DISK_GetState for EHDD pState=%d stat =%d\n",ehdd_pState,stat);
		  if(ehdd_pState==XDEVMAN_DISK_ACTIVATION_STATE_UNDEF)
		  	stat=X_OK;
		  else
		  	stat = X_ERROR;

     	}
 return stat;

}

/******************************************************************************/

/*
	ExpansionDisk_17: 
	1) 
	Pre condition:Internal hdd and external hdd are working - RUN THIS SCRIPT FIRST
	Expected result	:	ihdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE
						ehdd 	:=DISCONNECTED state	
*/
/******************************************************************************/

XSTATUS ExpansionDisk_17(unsigned long testcase_id)
{
 XSTATUS stat=X_ERROR;
 XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevice[XDEVMAN_MAX_SUPPORTED_PHYSICAL_DEVICES];
 XUSHORT pReturnedDevicesNum;
 XBOOL  pIsExtraInfoValid=XTRUE;
// Sector
    XDEVMAN_LOGICAL_DEVICE pLDevice;
	   XUSHORT ihdd_pState=0, ehdd_pState=0;
  
 //
 
 DroidWait(100);
 stat=validate_ihdd_ehdd();
 if(!stat)
 	{
      stat=XDEVMAN_GetConnectedPhysicalDevices(E_XDEVMAN_PHYSICAL_DEVICE_TYPE_MASS_STORAGE_GENERIC,hPDevice,&pReturnedDevicesNum);
	  printf("\nXDEVMAN_GetConnectedPhysicalDevices stat=%d pReturnedDevicesNum=%u \n",stat,pReturnedDevicesNum);
      stat=XDEVMAN_GetPhysicalDeviceInfoInternalEx(hPDevice[1],&pDeviceInfoEx);
	  printf("\n XDEVMAN_GetPhysicalDeviceInfoInternalEx stat=%d name=%s\n",stat,pDeviceInfoEx.extraInfo.info.usbInfo.pManufacturer);
	  stat= XDEV_DISCOVERY_GetDeviceInfo(hPDevice[1],&pIsExtraInfoValid,&(pDeviceInfoEx.extraInfo),&Droid_pPDeviceInfo);
	  printf("\nXDEV_DISCOVERY_GetDeviceInfo stat=%d Max_sect=%u \n",stat,Droid_pPDeviceInfo.massStorage.nSectorSize);

	  if(stat==X_OK)
		   { 
			 stat=remove_ehdd_device();
			 printf("\nremove_ehdd_device stat=%d\n",stat);
			 DroidWait(60);
			 pLDevice.hLDevice=ehdd_devhandle;
			 stat=XDEVMAN_EXPANSION_DISK_GetState( &pLDevice,&ehdd_pState);
			 printf("XDEVMAN_EXPANSION_DISK_GetState for EHDD pState=%d stat =%d\n",ehdd_pState,stat);
			 if(ehdd_pState==XDEVMAN_DISK_ACTIVATION_STATE_UNDEF)
			   stat=X_OK;
			 if(!stat)
			 	{
			 	  DroidWait(20);
				  Device_ADD_Remove(XCONMGR_DEV_ADD);
				  DroidWait(100);
				  stat=XDEVMAN_EXPANSION_DISK_GetState( &pLDevice,&ehdd_pState);
			      printf("XDEVMAN_EXPANSION_DISK_GetState for EHDD pState=%d stat =%d\n",ehdd_pState,stat);
				  if(ehdd_pState==XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED || ehdd_pState==XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT ||  ehdd_pState==XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE )
			         stat=X_OK;
				  else
				  	 stat=X_ERROR;
			 	}
	
		   }
		 
 	}
 return stat;

}


/******************************************************************************/

/*
	ExpansionDisk_18 : Safe remove ehdd and reinsert the ehdd 
	1) 
	Pre condition:Internal hdd and external hdd are working
	Expected result	:	ihdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE
						ehdd 	:=XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE
*/
/******************************************************************************/

XSTATUS ExpansionDisk_18(unsigned long testcase_id)
{
	   XSTATUS stat=X_ERROR;
	   XDEVMAN_LOGICAL_DEVICE pLDevice;
	   XUSHORT ihdd_pState=0, ehdd_pState=0;
	  // DroidWait(100);
	   stat=validate_ihdd_ehdd();
	   if(stat==X_OK)
		   { 
			 stat=remove_ehdd_device();
			 printf("\nremove_ehdd_device stat=%d\n",stat);
			 DroidWait(60);
			 pLDevice.hLDevice=ehdd_devhandle;
			 stat=XDEVMAN_EXPANSION_DISK_GetState( &pLDevice,&ehdd_pState);
			 printf("XDEVMAN_EXPANSION_DISK_GetState for EHDD pState=%d stat =%d\n",ehdd_pState,stat);
			 if(ehdd_pState==XDEVMAN_DISK_ACTIVATION_STATE_UNDEF)
			   stat=X_OK;
			 if(!stat)
			 	{
			 	  DroidWait(20);
				  Device_ADD_Remove(XCONMGR_DEV_ADD);
				  DroidWait(100);
				  stat=XDEVMAN_EXPANSION_DISK_GetState( &pLDevice,&ehdd_pState);
			      printf("XDEVMAN_EXPANSION_DISK_GetState for EHDD pState=%d stat =%d\n",ehdd_pState,stat);
				  if(ehdd_pState==XDEVMAN_DISK_ACTIVATION_STATE_CONNECTED || ehdd_pState==XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT ||  ehdd_pState==XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE )
			         stat=X_OK;
				  else
				  	  stat=X_ERROR;
			 	}
	
		   }
	return stat;


}
/******************************************************************************/

/*
	ExpansionDisk_19 : SFRB
	1) 
	Pre condition:Internal hdd and external hdd are working
	Expected result	: save from RB shud happen
*/
/******************************************************************************/

XSTATUS ExpansionDisk_19(unsigned long testcase_id)
{
  //save from RB
  XCATHANDLE  pCat_handle;
  XULONG  pNumEntries;
  XPROGHANDLE  prog_handle;
  XSTATUS stat;
  int i=0;
  DroidWait(20);
  stat=XAPP_SETUP_SetReviewBufferDuration(360000);
  XAPP_LIVE_Viewing(21);
  DroidWait(20);
  stat=XAPP_RB_LivePause();
  DroidWait(20);
  if(!stat)
  	{
  	  DroidWait(5*60);
	  printf("\nwait 1\n");
	  DroidWait(5*60);
	  printf("\nwait 2\n");

	   stat=XAPP_GetCatalog(&pCat_handle);
       stat=XCATALOG_FilterSortType(pCat_handle,E_XFILTER_REVIEW_BUFFER,E_XSORT_NONE);

	   stat=XCATALOG_GetNumItems(pCat_handle,&pNumEntries);
	   printf("\nXCATALOG_GetNumItems  noe=%u\n",pNumEntries);
      for(i=0;i<pNumEntries;i++)
      	{
      	  stat=XCATALOG_GetItem(pCat_handle,&prog_handle,i);
		  stat=XAPP_RB_SaveItem(prog_handle);
		  DroidWait(10);
		 
      	}
	    DroidWait(40);
		XAPP_LIVE_Viewing(1);
	  
  	}
 
 return X_OK;

}
/******************************************************************************/

/*
	ExpansionDisk_20 : 
	 
	Format the eHDD when playback of eHDD content  is in progress
	 
	Pre condition:Internal hdd and external hdd are working
	Expected result	:	ehdd shud be formated

*/
/******************************************************************************/

XSTATUS ExpansionDisk_20(unsigned long testcase_id)
{
    XSTATUS status=X_ERROR;
	XSTATUS stat;
	XDEVMAN_LOGICAL_DEVICE pLDevice;
	XUSHORT ihdd_pState=0, ehdd_pState=-1;
	XCONMGR_EVENT action=XCONMGR_DEV_REMOVE;
	XBOOL is_playing=XFALSE;
	int timeout=10000;
	int timedepth=2;
	XBOOL flag1= XFALSE;
	XBOOL flag2= XFALSE;
	MWARE_TIME currentTime;
	XTIME xTime;
	XPROGHANDLE  prog_handle;
	XPROGHANDLE  prog_handle1;
	XBOOL conflict_exists;
	XPROGHANDLE prog_handle_check;
	XULONG pNumEntries;
	XBOOL do_commit;
	XCATHANDLE  pCat_handle;
	XCATHANDLE eHDD_cat_handle;
	filterFUNC eHDDContentFilterFunc =XNULL;
	DROID_CHANNEL_SET channel_list={0};
	/* XINIT_STATE */ int  pState;
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	XPROGRAM_ID  p_prog_id;
	int i;
	/* format */
	XDEVMAN_PROCESS_FORMAT_DATA  pData;
	XDEVMAN_LOGICAL_DEVICE_INFO DeviceInfo;
    stat=XAPP_GetCatalog(&pCat_handle);

	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);

	stat= SCRIPT_InitTest ( 5,	XFALSE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
   
	DroidWait(100);
    
	stat=validate_ihdd_ehdd();
    stat=XINIT_GetState(&pState);
    stat=XINIT_EnableMode (XINIT_MODE_eHDD,XTRUE) ;
	if(stat==X_OK)
		{
		  stat=XAPP_LIVE_Viewing(channel_list.channels_sd[0]);
		  DroidWait(20);
		  MWARE_GetCurrentTime(&currentTime);
		  xTime.milli=currentTime.milli;
		  xTime.time=currentTime.time;
		  stat=XAPP_CTLG_BookRecording(1,&xTime,&prog_handle,XFALSE);
		  stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	      stat|= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	     
	      if(conflict_exists)
	      do_commit=XFALSE;   
	      else
	      do_commit=XTRUE;  
	      stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
          printf("\nXAPP_CTLG_FinishProcess1 stat=%d \n",stat);
	  
          DroidWait(3*60);
		  stat=XCATALOG_GetProgramId(pCat_handle,
prog_handle,&p_prog_id);
		  stat=XPVR_StopCurrentRecording(p_prog_id);
		 
	
		}
	else
		{
		  printf("\nvalidation failed\n");
		  return X_ERROR;
		}
	
	   DroidWait(4*60);
	   DroidWait(4*60);	  
	   XAPP_LIVE_Viewing(2);
	   DroidWait(4*60);
	   DroidWait(2*60);

	      stat |= APPFUNC_GetFilterByType(E_XFILTER_EXTERNAL_DEVICE_SPECIFIC_RECORD,&eHDDContentFilterFunc);
		  stat |= CATALOG_OpenPSCCatalog (&eHDD_cat_handle,eHDDContentFilterFunc, XNULL,(unsigned char*)"CTLG_EXTERNAL_CONTENT");
		  
                if(stat == X_OK){
                stat = XCATALOG_SetFilterData(eHDD_cat_handle,(XULONG)ehdd_devhandle);
                }
	   
	     stat=XCATALOG_GetNumItems( eHDD_cat_handle,&pNumEntries);
	  
	   for(i=0;i<pNumEntries;i++)
	   	{
	   	  stat=XCATALOG_GetItem(eHDD_cat_handle,&prog_handle_check,i);
		  if(prog_handle==prog_handle_check)
		  {
		  	flag1=XTRUE;
		  }
	   	}
	   /* start playback of the event ehdd*/
       if(flag1==XTRUE)
       	{
       	  stat=XAPP_PLAY_Start(p_prog_id,1000,XPOSITION_OFFSET_START,0);
		  status = XCATALOG_GetPropBool(pCat_handle,
                                          prog_handle,
                                          E_XCATALOG_PROP_PLAYING,
                                          &is_playing);
		  if(is_playing==XTRUE)
		  	{
		  	   pLDevice.hLDevice=ehdd_devhandle;
		  	   printf("\n formating EHDD\n");
		  	   pData.ePartitionType=E_XPARTITION_TYPE_STREAM_AND_DATA;
			   pData.bForbidUpdateModificationTime=XFALSE;
			   pData.bRebootRequired=XFALSE;
			   pData.nCapabilitiesFlags=XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE;
		  	   stat= XDEVMAN_EXPANSION_DISK_Format(&pLDevice,&pData);
			   printf("\nXDEVMAN_EXPANSION_DISK_Format stat=%d\n",stat);
			  do 
			  {
				  XDEVMAN_GetDeviceInfo(pLDevice.hLDevice,&DeviceInfo);
				  
				  DroidWait(20);
				  if ( DeviceInfo.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE )
				  {
				  	break;
				  }
			  }	  
			  while( XTRUE );
		  	}
       	}
	  
	   XCATALOG_Close(pCat_handle);
	   XCATALOG_Close(eHDD_cat_handle);
	   
   return stat;

}
/******************************************************************************/

/*
	ExpansionDisk_21 : 
	 playback of eHDD content  
	Pre condition:Internal hdd and external hdd are working
	Expected result	:	playback of event shud start
*/
/******************************************************************************/

XSTATUS ExpansionDisk_21(unsigned long testcase_id)
{

    XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	XDEVMAN_LOGICAL_DEVICE pLDevice;
	XUSHORT ihdd_pState=0, ehdd_pState=-1;
	XCONMGR_EVENT action=XCONMGR_DEV_REMOVE;
	XBOOL is_playing=XFALSE;
	int timeout=10000;
	int timedepth=2;
	XBOOL flag1= XFALSE;
	XBOOL flag2= XFALSE;
	MWARE_TIME currentTime;
	XTIME xTime;
	XPROGHANDLE  prog_handle;
	XPROGHANDLE  prog_handle1;
	XBOOL conflict_exists;
	XPROGHANDLE prog_handle_check;
	XULONG pNumEntries;
	XBOOL do_commit;
	XCATHANDLE  pCat_handle;
	XCATHANDLE eHDD_cat_handle;
	filterFUNC eHDDContentFilterFunc =XNULL;
	DROID_CHANNEL_SET channel_list={0};
	/* XINIT_STATE */ int  pState;
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	XPROGRAM_ID  p_prog_id;
	int i;
	/* format */
	XDEVMAN_PROCESS_FORMAT_DATA  pData;
	XDEVMAN_LOGICAL_DEVICE_INFO DeviceInfo;
	
    stat=XAPP_GetCatalog(&pCat_handle);

	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);

	stat= SCRIPT_InitTest ( 5,	XFALSE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
   
	DroidWait(100);
    
	stat=validate_ihdd_ehdd();
    stat=XINIT_GetState(&pState);
    stat=XINIT_EnableMode (XINIT_MODE_eHDD,XTRUE) ;
	 
	if(stat==X_OK)
		{
		  stat=XAPP_LIVE_Viewing(channel_list.channels_sd[0]);
		  DroidWait(20);
		  MWARE_GetCurrentTime(&currentTime);
		  xTime.milli=currentTime.milli;
		  xTime.time=currentTime.time;
		  stat=XAPP_CTLG_BookRecording(1,&xTime,&prog_handle,XFALSE);
		  stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	      stat|= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	     
	      if(conflict_exists)
	      do_commit=XFALSE;   
	      else
	      do_commit=XTRUE;  
	      stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
          DroidWait(3*60);
		  stat=XCATALOG_GetProgramId(pCat_handle,
prog_handle,&p_prog_id);
		  stat=XPVR_StopCurrentRecording(p_prog_id);
		  
	
		}
	else
		{
		  printf("\nvalidation failed\n");
		  return X_ERROR;
		}
	
	   DroidWait(4*60);
	   DroidWait(4*60);
	   XAPP_LIVE_Viewing(2);
	   DroidWait(4*60);
	   DroidWait(2*60);

	      stat |= APPFUNC_GetFilterByType(E_XFILTER_EXTERNAL_DEVICE_SPECIFIC_RECORD,&eHDDContentFilterFunc);
		  stat |= CATALOG_OpenPSCCatalog (&eHDD_cat_handle,eHDDContentFilterFunc, XNULL,(unsigned char*)"CTLG_EXTERNAL_CONTENT");
		  
                if(stat == X_OK){
                 stat = XCATALOG_SetFilterData(eHDD_cat_handle,(XULONG)ehdd_devhandle);	 
                }
	   
	   stat=XCATALOG_GetNumItems( eHDD_cat_handle,&pNumEntries);
	   for(i=0;i<pNumEntries;i++)
	   	{
	   	  stat=XCATALOG_GetItem(eHDD_cat_handle,&prog_handle_check,i);
		  if(prog_handle==prog_handle_check)
		  {
		  	flag1=XTRUE;
		  }
	   	}
	   /* start playback of the event ehdd*/
       if(flag1==XTRUE)
       	{
       	  stat=XAPP_PLAY_Start(p_prog_id,1000,XPOSITION_OFFSET_START,0);
		  stat = XCATALOG_GetPropBool(pCat_handle,
                                          prog_handle,
                                          E_XCATALOG_PROP_PLAYING,
                                          &is_playing);
		  if(is_playing==XTRUE)
		  	{
		  	  test_status=X_OK;
			  stat=XCATALOG_SetPropBool(pCat_handle,prog_handle,E_XCATALOG_PROP_VIEWED,XTRUE);
			  stat = XCATALOG_SetPropBool(pCat_handle,prog_handle,E_XCATALOG_PROP_IS_EPG_PROPS_UPDATED,XTRUE);
		  	}

       	}
	  
	   XCATALOG_Close(pCat_handle);
	   XCATALOG_Close(eHDD_cat_handle);
	   
   return test_status;


}
/******************************************************************************/

/*
	ExpansionDisk_23 : 
	
	Format the eHDD during live
	  
	Pre condition:Internal hdd and external hdd are working
	Expected result	:	playback of event shud start
*/
/******************************************************************************/

XSTATUS ExpansionDisk_22(unsigned long testcase_id)
{
	 XSTATUS test_status=X_ERROR;
	 XSTATUS stat;
	 XDEVMAN_LOGICAL_DEVICE pLDevice;
	 XUSHORT ihdd_pState=0, ehdd_pState=-1;
	 XCONMGR_EVENT action=XCONMGR_DEV_REMOVE;
	 XBOOL is_playing=XFALSE;
	 int timeout=10000;
	 int timedepth=2;
	 XBOOL flag1= XFALSE;
	 XBOOL flag2= XFALSE;
	 MWARE_TIME currentTime;
	 XTIME xTime;
	 XPROGHANDLE  prog_handle;
	 XPROGHANDLE  prog_handle1;
	 XBOOL conflict_exists;
	 XPROGHANDLE prog_handle_check;
	 XULONG pNumEntries;
	 XBOOL do_commit;
	 XCATHANDLE  pCat_handle;
	 XCATHANDLE eHDD_cat_handle;
	 filterFUNC eHDDContentFilterFunc =XNULL;
	 DROID_CHANNEL_SET channel_list={0};
	 /* XINIT_STATE */ int	pState;
	 int num_sd_channels=0,num_hd_channels=0,num_others=0;
	 XPROGRAM_ID  p_prog_id;
	 int i;
	 /* format */
	 XDEVMAN_PROCESS_FORMAT_DATA  pData;
	 XDEVMAN_LOGICAL_DEVICE_INFO DeviceInfo;
	 
	 stat=XAPP_GetCatalog(&pCat_handle);
	
	 stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);
	
	 Initialise_Script();
	
	 DroidWait(100);
	 
	 stat=validate_ihdd_ehdd();
	 stat=XINIT_GetState(&pState);	
	 stat=XINIT_EnableMode (XINIT_MODE_eHDD,XTRUE) ;
	 if(stat==X_OK)
		 {
		  stat=XAPP_LIVE_Viewing(channel_list.channels_sd[0]);
		  DroidWait(20);
		    if(stat==X_OK)
		  	{
		  	   pLDevice.hLDevice=ehdd_devhandle;
			   pData.nCapabilitiesFlags=XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE|XDEVMAN_LD_CAPABILITY_DATABASE|XDEVMAN_LD_CAPABILITY_PVR;
		  	   stat= XUTIL_FormatLogicalDevice(pLDevice.hLDevice,pData.nCapabilitiesFlags);
			   printf("\nXDEVMAN_EXPANSION_DISK_Format stat=%d\n",stat);
			  do 
			  {
				  XDEVMAN_GetDeviceInfo(pLDevice.hLDevice,&DeviceInfo);
				  
				  DroidWait(20);
				  if ( DeviceInfo.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE )
				  {
				  	break;
				  }
			  }	  
			  while( XTRUE );
		  	}
			DroidWait(2*60);
	 	 }
        else
		{
		  printf("\nvalidation failed\n");
		  return X_ERROR;
		}
		return stat;

}
/******************************************************************************/

/*
	ExpansionDisk_23 : 
	Transfer of failed events ( should not happen ) 
	  
	Pre condition:Internal hdd and external hdd are working
	Expected result	:	playback of event shud start
*/
/******************************************************************************/

XSTATUS ExpansionDisk_23(unsigned long testcase_id)
{
    XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	XDEVMAN_LOGICAL_DEVICE pLDevice;
	XUSHORT ihdd_pState=0, ehdd_pState=-1;
	XCONMGR_EVENT action=XCONMGR_DEV_REMOVE;
	XBOOL is_playing=XFALSE;
	int timeout=10000;
	int timedepth=2;
	XBOOL flag1= XTRUE;
	XBOOL flag2= XFALSE;
	MWARE_TIME currentTime;
	XTIME xTime;
	XPROGHANDLE  prog_handle;
	XPROGHANDLE  prog_handle1;
	XBOOL conflict_exists;
	XPROGHANDLE prog_handle_check;
	XULONG pNumEntries;
	XBOOL do_commit;
	XCATHANDLE  pCat_handle;
	XCATHANDLE eHDD_cat_handle;
	filterFUNC eHDDContentFilterFunc =XNULL;
	DROID_CHANNEL_SET channel_list={0};
	/* XINIT_STATE */ int  pState;
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	XPROGRAM_ID  p_prog_id;
	int i;
	/* format */
	XDEVMAN_PROCESS_FORMAT_DATA  pData;
	XDEVMAN_LOGICAL_DEVICE_INFO DeviceInfo;
	
    stat=XAPP_GetCatalog(&pCat_handle);

	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);

	stat= SCRIPT_InitTest ( 5,	XFALSE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
   
	DroidWait(100);
    
	stat=validate_ihdd_ehdd();
    stat=XINIT_GetState(&pState);
    stat=XINIT_EnableMode (XINIT_MODE_eHDD,XTRUE) ;

	if(stat==X_OK)
		{
		  stat=XAPP_LIVE_Viewing(channel_list.channels_sd[0]);
		  DroidWait(20);
		  MWARE_GetCurrentTime(&currentTime);
		  xTime.milli=currentTime.milli;
		  xTime.time=currentTime.time;
		  stat=XAPP_CTLG_BookRecording(channel_list.channels_sd[0],&xTime,&prog_handle,XFALSE);
		  stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	      stat|= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	     
	      if(conflict_exists)
	      do_commit=XFALSE;   
	      else
	      do_commit=XTRUE;  
	      stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
          stat=XCATALOG_GetProgramId(pCat_handle,
prog_handle,&p_prog_id);
		  stat=XPVR_StopCurrentRecording(p_prog_id);
		 
	
		}
	else
		{
		  printf("\nvalidation failed\n");
		  return X_ERROR;
		}
	
	   DroidWait(4*60);
	   DroidWait(4*60);
	   XAPP_LIVE_Viewing(2);
	   DroidWait(4*60);
	   DroidWait(2*60);

	      stat |= APPFUNC_GetFilterByType(E_XFILTER_EXTERNAL_DEVICE_SPECIFIC_RECORD,&eHDDContentFilterFunc);
		  stat |= CATALOG_OpenPSCCatalog (&eHDD_cat_handle,eHDDContentFilterFunc, XNULL,(unsigned char*)"CTLG_EXTERNAL_CONTENT");
		  
                if(stat == X_OK){
                stat = XCATALOG_SetFilterData(eHDD_cat_handle,(XULONG)ehdd_devhandle);
			     
                }
	   
	   stat=XCATALOG_GetNumItems( eHDD_cat_handle,&pNumEntries);
	   for(i=0;i<pNumEntries;i++)
	   	{
	   	  stat=XCATALOG_GetItem(eHDD_cat_handle,&prog_handle_check,i);
		  if(prog_handle==prog_handle_check)
		  {
		  	flag1=XFALSE;
		  }
	   	}
	   /* start playback of the event ehdd*/
       if(flag1==XTRUE)
       	{
       	 test_status=X_OK;
       	}
	   else
	   	test_status=X_ERROR;
	  
	   XCATALOG_Close(pCat_handle);
	   XCATALOG_Close(eHDD_cat_handle);
	   
   return test_status;

}
/******************************************************************************/

/*
	ExpansionDisk_24 : 
	
	"Safe Removal of the eHDD while recording"
	
	  
	Pre condition:Internal hdd and external hdd are working
	Expected result	:	
*/
/******************************************************************************/

XSTATUS ExpansionDisk_24(unsigned long testcase_id)
{
	    XSTATUS test_status=X_ERROR;
		XSTATUS stat;
		XDEVMAN_LOGICAL_DEVICE pLDevice;
		XUSHORT ihdd_pState=0, ehdd_pState=0;
		XCONMGR_EVENT action=XCONMGR_DEV_REMOVE;
		XBOOL is_playing=XFALSE;
		int timeout=10000;
		int timedepth=2;
		XBOOL flag1= XFALSE;
		XBOOL flag2= XFALSE;
		MWARE_TIME currentTime;
		XTIME xTime;
		XPROGHANDLE  prog_handle;
		XPROGHANDLE  prog_handle1;
		XBOOL conflict_exists;
		XPROGHANDLE prog_handle_check;
		XULONG pNumEntries;
		XBOOL do_commit;
		XCATHANDLE	pCat_handle;
		XCATHANDLE eHDD_cat_handle;
		filterFUNC eHDDContentFilterFunc =XNULL;
		DROID_CHANNEL_SET channel_list={0};
		/* XINIT_STATE */ int  pState;
		int num_sd_channels=0,num_hd_channels=0,num_others=0;
		XPROGRAM_ID  p_prog_id;
		int i;
		/* format */
		XDEVMAN_PROCESS_FORMAT_DATA  pData;
		XDEVMAN_LOGICAL_DEVICE_INFO DeviceInfo;
	
		stat=XAPP_GetCatalog(&pCat_handle);
	
		stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);
	
		stat= SCRIPT_InitTest ( 5,	XFALSE, XTRUE, 60 ); 
		if (stat != XSTATUS_OK) { 
		XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
		return stat;
			}
		Initialise_Script();
	   
		DroidWait(100);
		
		stat=validate_ihdd_ehdd();
		stat=XINIT_GetState(&pState);
		stat=XINIT_EnableMode (XINIT_MODE_eHDD,XTRUE) ;
		
		if(stat==X_OK)
			{
			  stat=XAPP_LIVE_Viewing(channel_list.channels_sd[0]);
			  DroidWait(20);
			  MWARE_GetCurrentTime(&currentTime);
			  xTime.milli=currentTime.milli;
			  xTime.time=currentTime.time;
			  stat=XAPP_CTLG_BookRecording(channel_list.channels_sd[0],&xTime,&prog_handle,XFALSE);
			  stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
			  stat|= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
			 
			  if(conflict_exists)
			  do_commit=XFALSE;   
			  else
			  do_commit=XTRUE;	
			  stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
		    
			 stat=remove_ehdd_device();
		     DroidWait(60);
			 pLDevice.hLDevice=ehdd_devhandle;
			 stat=XDEVMAN_EXPANSION_DISK_GetState( &pLDevice,&ehdd_pState);
		     printf("XDEVMAN_EXPANSION_DISK_GetState for EHDD pState=%d stat =%d\n",ehdd_pState,stat);
		     if(ehdd_pState==XDEVMAN_DISK_ACTIVATION_STATE_UNDEF)
			 test_status=X_OK;
		     else
			 test_status = X_ERROR;
	
			}
		else
			{
			  printf("\nvalidation failed\n");
			  return X_ERROR;
			}
		

		  
		   XCATALOG_Close(pCat_handle);
		  
		   
	   return test_status;


}
/******************************************************************************/

/*
	ExpansionDisk_25 : 
	
	CQ
	
	  
	Pre condition:Internal hdd and external hdd are working
	Expected result	:	
*/
/******************************************************************************/

XSTATUS ExpansionDisk_25(unsigned long testcase_id)
{
    XSTATUS test_status=X_ERROR;
	XSTATUS stat;
	XDEVMAN_LOGICAL_DEVICE pLDevice;
	XUSHORT ihdd_pState=0, ehdd_pState=-1;
	XCONMGR_EVENT action=XCONMGR_DEV_REMOVE;
	XBOOL is_playing=XFALSE;
	int timeout=10000;
	int timedepth=2;
	XBOOL flag1= XFALSE;
	XBOOL flag2= XFALSE;
	MWARE_TIME currentTime;
	XTIME xTime;
	XPROGHANDLE  prog_handle;
	XPROGHANDLE  prog_handle1;
	XBOOL conflict_exists;
	XPROGHANDLE prog_handle_check;
	XULONG pNumEntries;
	XBOOL do_commit;
	XCATHANDLE  pCat_handle;
	XCATHANDLE eHDD_cat_handle;
	filterFUNC eHDDContentFilterFunc =XNULL;
	DROID_CHANNEL_SET channel_list={0};
	/* XINIT_STATE */ int  pState;
	int num_sd_channels=0,num_hd_channels=0,num_others=0;
	XPROGRAM_ID  p_prog_id;
	int i;
	/* format */
	XDEVMAN_PROCESS_FORMAT_DATA  pData;
	XDEVMAN_LOGICAL_DEVICE_INFO DeviceInfo;

    stat=XAPP_GetCatalog(&pCat_handle);

	stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);

	stat= SCRIPT_InitTest ( 5,	XFALSE, XTRUE, 60 ); 
	if (stat != XSTATUS_OK) { 
	XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	return stat;
		}
	Initialise_Script();
   
	DroidWait(100);    
	stat=validate_ihdd_ehdd();
    stat=XINIT_GetState(&pState);
    stat=XINIT_EnableMode (XINIT_MODE_eHDD,XTRUE) ;
	if(stat==X_OK)
		{
		   stat=XAPP_LIVE_Viewing(channel_list.channels_sd[0]);
		  DroidWait(20);
		  MWARE_GetCurrentTime(&currentTime);
		  xTime.milli=currentTime.milli;
		  xTime.time=currentTime.time;
		  stat=XAPP_CTLG_BookRecording(channel_list.channels_sd[0],&xTime,&prog_handle,XFALSE);
		  
		  stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
	      stat|= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
	     
	      if(conflict_exists)
	      do_commit=XFALSE;   
	      else
	      do_commit=XTRUE;  
	      stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
          DroidWait(3*60);
		  stat=XCATALOG_GetProgramId(pCat_handle,
prog_handle,&p_prog_id);
		  stat=XPVR_StopCurrentRecording(p_prog_id);
		
	
		}
	else
		{
		  printf("\nvalidation failed\n");
		  return X_ERROR;
		}
	
	   DroidWait(4*60);
	   DroidWait(4*60);
	   XAPP_LIVE_Viewing(2);
	   DroidWait(4*60);
	   DroidWait(2*60);

	      stat |= APPFUNC_GetFilterByType(E_XFILTER_EXTERNAL_DEVICE_SPECIFIC_RECORD,&eHDDContentFilterFunc);
		  stat |= CATALOG_OpenPSCCatalog (&eHDD_cat_handle,eHDDContentFilterFunc, XNULL,(unsigned char*)"CTLG_EXTERNAL_CONTENT");
                if(stat == X_OK){
                stat = XCATALOG_SetFilterData(eHDD_cat_handle,(XULONG)ehdd_devhandle);
                }
	   
	   stat=XCATALOG_GetNumItems( eHDD_cat_handle,&pNumEntries);
	   for(i=0;i<pNumEntries;i++)
	   	{
	   	  stat=XCATALOG_GetItem(eHDD_cat_handle,&prog_handle_check,i);
		  if(prog_handle==prog_handle_check)
		  {
		  	flag1=XTRUE;
		  }
	   	}
	   /* start playback of the event ehdd*/
       if(flag1==XTRUE)
       	{
       	    stat=remove_ehdd_device();
		     DroidWait(60);
			 pLDevice.hLDevice=ehdd_devhandle;
			 stat=XDEVMAN_EXPANSION_DISK_GetState( &pLDevice,&ehdd_pState);
		     printf("XDEVMAN_EXPANSION_DISK_GetState for EHDD pState=%d stat =%d\n",ehdd_pState,stat);
		     if(ehdd_pState==XDEVMAN_DISK_ACTIVATION_STATE_UNDEF)
		     	{
		     	  XCATALOG_GetNumItems(pCat_handle,&pNumEntries);
				  for(i=0;i<pNumEntries;i++)
				  	{
				  	  stat=XCATALOG_GetItem(pCat_handle,&prog_handle_check,i);
					  if(prog_handle==prog_handle_check)
					  	flag2=XTRUE;
				  	}
		     	} 
		     		     
      }
     if(flag2==XTRUE)
     	test_status=X_OK;
	 else
	 	test_status=X_ERROR;
	   
	  
	   XCATALOG_Close(pCat_handle);
	   XCATALOG_Close(eHDD_cat_handle);
	   
   return test_status;

}
/******************************************************************************/

/*
	ExpansionDisk_26 : 
	Safe Removal of the eHDD while playback of Ehdd content 
	  
	Pre condition:Internal hdd and external hdd are working
	Expected result	:	
*/
/******************************************************************************/

XSTATUS ExpansionDisk_26(unsigned long testcase_id)
	{
	   XSTATUS test_status=X_ERROR;
	   XSTATUS stat;
	   XDEVMAN_LOGICAL_DEVICE pLDevice;
	   XUSHORT ihdd_pState=0, ehdd_pState=-1;
	   XCONMGR_EVENT action=XCONMGR_DEV_REMOVE;
	   XBOOL is_playing=XFALSE;
	   int timeout=10000;
	   int timedepth=2;
	   XBOOL flag1= XFALSE;
	   XBOOL flag2= XFALSE;
	   MWARE_TIME currentTime;
	   XTIME xTime;
	   XPROGHANDLE	prog_handle;
	   XPROGHANDLE	prog_handle1;
	   XBOOL conflict_exists;
	   XPROGHANDLE prog_handle_check;
	   XULONG pNumEntries;
	   XBOOL do_commit;
	   XCATHANDLE  pCat_handle;
	   XCATHANDLE eHDD_cat_handle;
	   filterFUNC eHDDContentFilterFunc =XNULL;
	   DROID_CHANNEL_SET channel_list={0};
	   /* XINIT_STATE */ int  pState;
	   int num_sd_channels=0,num_hd_channels=0,num_others=0;
	   XPROGRAM_ID	p_prog_id;
	   int i;
	   /* format */
	   XDEVMAN_PROCESS_FORMAT_DATA	pData;
	   XDEVMAN_LOGICAL_DEVICE_INFO DeviceInfo;
	  
	   stat=XAPP_GetCatalog(&pCat_handle);
	
	   stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);
	
	   stat= SCRIPT_InitTest ( 5,  XFALSE, XTRUE, 60 ); 
	   if (stat != XSTATUS_OK) { 
	   XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	   return stat;
		   }
	   Initialise_Script();
	  
	   DroidWait(100);
	   
	   stat=validate_ihdd_ehdd();
	   stat=XINIT_GetState(&pState);
	   stat=XINIT_EnableMode (XINIT_MODE_eHDD,XTRUE) ;
	   if(stat==X_OK)
		   {
			 stat=XAPP_LIVE_Viewing(channel_list.channels_sd[0]);
			 DroidWait(20);
			 MWARE_GetCurrentTime(&currentTime);
			 xTime.milli=currentTime.milli;
			 xTime.time=currentTime.time;
			 stat=XAPP_CTLG_BookRecording(channel_list.channels_sd[0],&xTime,&prog_handle,XFALSE);
			 stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
			 stat|= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
			
			 if(conflict_exists)
			 do_commit=XFALSE;	 
			 else
			 do_commit=XTRUE;  
			 stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
			 DroidWait(3*60);
			 stat=XCATALOG_GetProgramId(pCat_handle,
prog_handle,&p_prog_id);
			 stat=XPVR_StopCurrentRecording(p_prog_id);
	   
		   }
	   else
		   {
			 printf("\nvalidation failed\n");
			 return X_ERROR;
		   }
	   
		  DroidWait(4*60);
		  DroidWait(4*60);
		  XAPP_LIVE_Viewing(2);
		  DroidWait(4*60);
		  DroidWait(2*60);
	
			 stat |= APPFUNC_GetFilterByType(E_XFILTER_EXTERNAL_DEVICE_SPECIFIC_RECORD,&eHDDContentFilterFunc);
			 stat |= CATALOG_OpenPSCCatalog (&eHDD_cat_handle,eHDDContentFilterFunc, XNULL,(unsigned char*)"CTLG_EXTERNAL_CONTENT");
				   if(stat == X_OK){
				   stat = XCATALOG_SetFilterData(eHDD_cat_handle,(XULONG)ehdd_devhandle);
				   }
		  
		  stat=XCATALOG_GetNumItems( eHDD_cat_handle,&pNumEntries);
		  for(i=0;i<pNumEntries;i++)
		   {
			 stat=XCATALOG_GetItem(eHDD_cat_handle,&prog_handle_check,i);
			 if(prog_handle==prog_handle_check)
			 {
			   flag1=XTRUE;
			 }
		   }
		  /* start playback of the event ehdd*/
		  if(flag1==XTRUE)
		   {
			 stat=XAPP_PLAY_Start(p_prog_id,1000,XPOSITION_OFFSET_START,0);
			 stat = XCATALOG_GetPropBool(pCat_handle,
											 prog_handle,
											 E_XCATALOG_PROP_PLAYING,
											 &is_playing);
			 if(is_playing==XTRUE)
			   {
				 
				 stat=XCATALOG_SetPropBool(pCat_handle,prog_handle,E_XCATALOG_PROP_VIEWED,XTRUE);
				 stat = XCATALOG_SetPropBool(pCat_handle,prog_handle,E_XCATALOG_PROP_IS_EPG_PROPS_UPDATED,XTRUE);
				 stat=remove_ehdd_device();
			     DroidWait(60);
			     pLDevice.hLDevice=ehdd_devhandle;
			     stat=XDEVMAN_EXPANSION_DISK_GetState( &pLDevice,&ehdd_pState);
		        
		         if(ehdd_pState==XDEVMAN_DISK_ACTIVATION_STATE_UNDEF)
				 	test_status=X_OK;
				 else
				 	test_status=X_ERROR;
			   }
	
		   }
		 
		  XCATALOG_Close(pCat_handle);
		  XCATALOG_Close(eHDD_cat_handle);
		  
	  return test_status;


}
/******************************************************************************/

/*
	ExpansionDisk_27 : 
	Format the eHDD when playback of iHdd content  is in progress  
	Pre condition:Internal hdd and external hdd are working
	Expected result	:	
*/
/******************************************************************************/

	
XSTATUS ExpansionDisk_27(unsigned long testcase_id)
	{
 
 
	   XSTATUS test_status=X_ERROR;
	   XSTATUS stat;
	   XDEVMAN_LOGICAL_DEVICE pLDevice;
	   XUSHORT ihdd_pState=0, ehdd_pState=-1;
	   XCONMGR_EVENT action=XCONMGR_DEV_REMOVE;
	   XBOOL is_playing=XFALSE;
	   int timeout=10000;
	   int timedepth=2;
	   XBOOL flag1= XFALSE;
	   XBOOL flag2= XFALSE;
	   MWARE_TIME currentTime;
	   XTIME xTime;
	   XPROGHANDLE	prog_handle;
	   XPROGHANDLE	prog_handle1;
	   XBOOL conflict_exists;
	   XPROGHANDLE prog_handle_check;
	   XULONG pNumEntries;
	   XBOOL do_commit;
	   XCATHANDLE  pCat_handle;
	   XCATHANDLE eHDD_cat_handle;
	   filterFUNC eHDDContentFilterFunc =XNULL;
	   DROID_CHANNEL_SET channel_list={0};
	   /* XINIT_STATE */ int  pState;
	   int num_sd_channels=0,num_hd_channels=0,num_others=0;
	   XPROGRAM_ID	p_prog_id;
	   int i;
	   /* format */
	   XDEVMAN_PROCESS_FORMAT_DATA	pData;
	   XDEVMAN_LOGICAL_DEVICE_INFO DeviceInfo;
	  
	   stat=XAPP_GetCatalog(&pCat_handle);
	 
	   stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);
	 
	   stat= SCRIPT_InitTest ( 5,  XFALSE, XTRUE, 60 ); 
	   if (stat != XSTATUS_OK) { 
	   XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	   return stat;
		   }
	   Initialise_Script();
	  
	   DroidWait(100);
	   
	   stat=validate_ihdd_ehdd();
	   stat=XINIT_GetState(&pState);
	   stat=XINIT_EnableMode (XINIT_MODE_eHDD,XTRUE) ;
	
	   if(stat==X_OK)
		   {
			 stat=XAPP_LIVE_Viewing(1);
			 DroidWait(20);
			 
			 MWARE_GetCurrentTime(&currentTime);
			 xTime.milli=currentTime.milli;
			 xTime.time=currentTime.time;
			 stat=XAPP_CTLG_BookRecording(1,&xTime,&prog_handle,XFALSE);
			 stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
			 stat|= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
			
			 if(conflict_exists)
			 do_commit=XFALSE;	 
			 else
			 do_commit=XTRUE;  
			 stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
			 DroidWait(3*60);
			 stat=XCATALOG_GetProgramId(pCat_handle, prog_handle,&p_prog_id);
			 stat=XPVR_StopCurrentRecording(p_prog_id);
	   
		   }
	   else
		   {
			 printf("\nvalidation failed\n");
			 return X_ERROR;
	    	} 
			 
		  /* start playback of the event ihdd*/
		 
			 stat=XAPP_PLAY_Start(p_prog_id,1000,XPOSITION_OFFSET_START,0);
			 stat = XCATALOG_GetPropBool(pCat_handle,
											 prog_handle,
											 E_XCATALOG_PROP_PLAYING,
											 &is_playing);
			 if(is_playing==XTRUE)
			   {
				 test_status=X_OK;
				 stat=XCATALOG_SetPropBool(pCat_handle,prog_handle,E_XCATALOG_PROP_VIEWED,XTRUE);
				 stat = XCATALOG_SetPropBool(pCat_handle,prog_handle,E_XCATALOG_PROP_IS_EPG_PROPS_UPDATED,XTRUE);
				 /*format the ehdd*/
                 pLDevice.hLDevice=ehdd_devhandle;
			     pData.nCapabilitiesFlags=XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE;
		  	     stat= XUTIL_FormatLogicalDevice(pLDevice.hLDevice,pData.nCapabilitiesFlags);
			     printf("\nXDEVMAN_EXPANSION_DISK_Format stat=%d\n",stat);
			    do 
			    {
				  XDEVMAN_GetDeviceInfo(pLDevice.hLDevice,&DeviceInfo);
				  
				  DroidWait(20);
				  if ( DeviceInfo.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE )
				  {
				  	break;
				  }
			    }while( XTRUE );

				 
			   }
	 
 
		 
		  XCATALOG_Close(pCat_handle);
		
 return stat;
 

}

/******************************************************************************/

/*
	ExpansionDisk_28: 
	"Format the eHDD while recording"
	 
	Pre condition:Internal hdd and external hdd are working
	Expected result	:	
*/
/******************************************************************************/

XSTATUS ExpansionDisk_28(unsigned long testcase_id)
	{
 	   XSTATUS test_status=X_ERROR;
	   XSTATUS stat;
	   XDEVMAN_LOGICAL_DEVICE pLDevice;
	   XUSHORT ihdd_pState=0, ehdd_pState=-1;
	   XCONMGR_EVENT action=XCONMGR_DEV_REMOVE;
	   XBOOL is_playing=XFALSE;
	   int timeout=10000;
	   int timedepth=2;
	   XBOOL flag1= XFALSE;
	   XBOOL flag2= XFALSE;
	   MWARE_TIME currentTime;
	   XTIME xTime;
	   XPROGHANDLE	prog_handle;
	   XPROGHANDLE	prog_handle1;
	   XBOOL conflict_exists;
	   XPROGHANDLE prog_handle_check;
	   XULONG pNumEntries;
	   XBOOL do_commit;
	   XCATHANDLE  pCat_handle;
	   XCATHANDLE eHDD_cat_handle;
	   filterFUNC eHDDContentFilterFunc =XNULL;
	   DROID_CHANNEL_SET channel_list={0};
	   /* XINIT_STATE */ int  pState;
	   int num_sd_channels=0,num_hd_channels=0,num_others=0;
	   XPROGRAM_ID	p_prog_id;
	   int i;
	   /* format */
	   XDEVMAN_PROCESS_FORMAT_DATA	pData;
	   XDEVMAN_LOGICAL_DEVICE_INFO DeviceInfo;
	  
	   stat=XAPP_GetCatalog(&pCat_handle);
	 
	   stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);
	 
	   stat= SCRIPT_InitTest ( 5,  XFALSE, XTRUE, 60 ); 
	   if (stat != XSTATUS_OK) { 
	   XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
	   return stat;
		   }
	   Initialise_Script();
	  
	   DroidWait(100);
	   
	   stat=validate_ihdd_ehdd();
	   printf("\nvalidate_ihdd_ehdd stat=%d\n",stat);
	 
	   stat=XINIT_GetState(&pState);
	   printf("\nXINIT_GetState =%d pstate=%d\n",stat,pState);
	 
	 
		stat=XINIT_EnableMode (XINIT_MODE_eHDD,XTRUE) ;
			 printf("return status of enablemode=%d\n",stat);
	   if(stat==X_OK)
		   {
			  stat=XAPP_LIVE_Viewing(1);
			 DroidWait(20);
			 printf("\nXAPP_LIVE_Viewing =%d\n",stat);
			 MWARE_GetCurrentTime(&currentTime);
			 xTime.milli=currentTime.milli;
			 xTime.time=currentTime.time;
			 stat=XAPP_CTLG_BookRecording(1,&xTime,&prog_handle,XFALSE);
			 printf("\nXAPP_CTLG_BookRecordingAtDelta for recording1 %d\n",stat);
			 stat|= XAPP_RCM_DiskBooking (prog_handle, &conflict_exists); 
			 stat|= XAPP_RCM_TunerBooking (prog_handle, XAPP_RCM_CLASH_TYPE_RECORDING, &conflict_exists); 
			
			 if(conflict_exists)
			 do_commit=XFALSE;	 
			 else
			 do_commit=XTRUE;  
			 stat |= XAPP_CTLG_FinishProcess (prog_handle, do_commit); 
			printf("\nXAPP_CTLG_FinishProcess1 stat=%d \n",stat);
		 
			
	   
		   }
	   else
		   {
			 printf("\nvalidation failed\n");
			 return X_ERROR;
	    	} 
			 
		  
				 
				 /*format the ehdd*/
                 pLDevice.hLDevice=ehdd_devhandle;
			     pData.nCapabilitiesFlags=XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE;
		  	     printf("\n formating EHDD\n");
		  	     stat= XUTIL_FormatLogicalDevice(pLDevice.hLDevice,pData.nCapabilitiesFlags);
			     printf("\nXDEVMAN_EXPANSION_DISK_Format stat=%d\n",stat);
			    do 
			    {
				  XDEVMAN_GetDeviceInfo(pLDevice.hLDevice,&DeviceInfo);
				  
				  DroidWait(20);
				  if ( DeviceInfo.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE )
				  {
				  	break;
				  }
			    }while( XTRUE );
		 
		  XCATALOG_Close(pCat_handle);
		
 return stat;
 

}
/******************************************************************************/

/*
	ExpansionDisk_29: 
    
	Format the eHDD while Live pause 	 
	Pre condition:Internal hdd and external hdd are working
	Expected result	:	
*/
/******************************************************************************/

XSTATUS ExpansionDisk_29(unsigned long testcase_id)
	{
	      XSTATUS test_status=X_ERROR;
		   XSTATUS stat;
		   XDEVMAN_LOGICAL_DEVICE pLDevice;
		   XUSHORT ihdd_pState=0, ehdd_pState=-1;
		   XCONMGR_EVENT action=XCONMGR_DEV_REMOVE;
		   XBOOL is_playing=XFALSE;
		   int timeout=10000;
		   int timedepth=2;
		   XBOOL flag1= XFALSE;
		   XBOOL flag2= XFALSE;
		   MWARE_TIME currentTime;
		   XTIME xTime;
		   XPROGHANDLE	prog_handle;
		   XPROGHANDLE	prog_handle1;
		   XBOOL conflict_exists;
		   XPROGHANDLE prog_handle_check;
		   XULONG pNumEntries;
		   XBOOL do_commit;
		   XCATHANDLE  pCat_handle;
		   XCATHANDLE eHDD_cat_handle;
		   filterFUNC eHDDContentFilterFunc =XNULL;
		   DROID_CHANNEL_SET channel_list={0};
		   /* XINIT_STATE */ int  pState;
		   int num_sd_channels=0,num_hd_channels=0,num_others=0;
		   XPROGRAM_ID	p_prog_id;
		   int i;
		   /* format */
		   XDEVMAN_PROCESS_FORMAT_DATA	pData;
		   XDEVMAN_LOGICAL_DEVICE_INFO DeviceInfo;
		  
		   stat=XAPP_GetCatalog(&pCat_handle);
		 
		   stat=MWARE_GetChannelList(&channel_list,&num_sd_channels,&num_hd_channels,&num_others);
		 
		   stat= SCRIPT_InitTest ( 5,  XFALSE, XTRUE, 60 ); 
		   if (stat != XSTATUS_OK) { 
		   XAPP_Debug(stat, "SCRIPT_InitTest failed!!!!!!!!.");
		   return stat;
			   }
		   Initialise_Script();
		  
		   DroidWait(100);
		   
		   stat=validate_ihdd_ehdd();
		   stat=XINIT_GetState(&pState);
		   stat=XINIT_EnableMode (XINIT_MODE_eHDD,XTRUE) ;
		   if(stat==X_OK)
			   {
				 stat=XAPP_LIVE_Viewing(channel_list.channels_sd[0]);
				 DroidWait(20);
				 stat=stat = XAPP_RB_LivePause();
			   }
		   else
			   {
				 printf("\nvalidation failed\n");
				 return X_ERROR;
				} 
					 
					 /*format the ehdd*/
					 pLDevice.hLDevice=ehdd_devhandle;
					 pData.nCapabilitiesFlags=XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE;
					 stat= XUTIL_FormatLogicalDevice(pLDevice.hLDevice,pData.nCapabilitiesFlags);
					 printf("\nXDEVMAN_EXPANSION_DISK_Format stat=%d\n",stat);
					do 
					{
					  XDEVMAN_GetDeviceInfo(pLDevice.hLDevice,&DeviceInfo);
					  
					  DroidWait(20);
					  if ( DeviceInfo.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE )
					  {
						break;
					  }
					}while( XTRUE );
			 
			  XCATALOG_Close(pCat_handle);
			
	 return stat;
	 


}
XSTATUS ExpansionDisk_30(unsigned long testcase_id)
	{
      
	  return X_OK;

}
XSTATUS ExpansionDisk_31(unsigned long testcase_id)
	{

return X_OK;

}
XSTATUS ExpansionDisk_32(unsigned long testcase_id)
	{
 return X_OK;

}
XSTATUS ExpansionDisk_33(unsigned long testcase_id)
	{
 return X_OK;

}
XSTATUS ExpansionDisk_34(unsigned long testcase_id)
	{
 return X_OK;

}
XSTATUS ExpansionDisk_35(unsigned long testcase_id)
	{
 return X_OK;

}
XSTATUS ExpansionDisk_36(unsigned long testcase_id)
	{
 return X_OK;

}
XSTATUS ExpansionDisk_37(unsigned long testcase_id)
	{
 return X_OK;

}
XSTATUS ExpansionDisk_38(unsigned long testcase_id)
	{
 return X_OK;

}
XSTATUS ExpansionDisk_39(unsigned long testcase_id)
	{
 return X_OK;

}
XSTATUS ExpansionDisk_40(unsigned long testcase_id)
	{
 return X_OK;

}
XSTATUS ExpansionDisk_41(unsigned long testcase_id)
	{
 return X_OK;

}
XSTATUS ExpansionDisk_42(unsigned long testcase_id)
	{
 return X_OK;

}
XSTATUS ExpansionDisk_43(unsigned long testcase_id)
	{
 return X_OK;

}
XSTATUS ExpansionDisk_44(unsigned long testcase_id)
	{
 return X_OK;

}
XSTATUS ExpansionDisk_45(unsigned long testcase_id)
	{
 return X_OK;

}
XSTATUS ExpansionDisk_46(unsigned long testcase_id)
	{
 return X_OK;

}
XSTATUS ExpansionDisk_47(unsigned long testcase_id)
	{
 return X_OK;

}
XSTATUS ExpansionDisk_48(unsigned long testcase_id)
	{
 return X_OK;

}
XSTATUS ExpansionDisk_49(unsigned long testcase_id)
	{
 return X_OK;

}
XSTATUS ExpansionDisk_50(unsigned long testcase_id)
	{
 return X_OK;

}

#endif


