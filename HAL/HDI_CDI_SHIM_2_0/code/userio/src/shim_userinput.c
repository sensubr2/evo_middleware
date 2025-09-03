/*****************************************************************************
 *  Copyright (c) 2008  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  MOR
 *  Task/Module Name    :  HDI to CDI Conversion Layer
 *  File Name           :  shim_userinput.c
 *  Author               :
 *  Originated          :  14/08/2013
 *
 *  Description         :  Implementation of Userinput devices
 *
 ******************************************************************************
 *  Modification History  (Ref. CVS for Modification History)
 *  ---------------------------------------------------------------------------
 *  $Revision:   1.0  $$Author:                             $$Date:                                    $
 *  $Revision:   1.1  $$Author:   nagaraj  $$Date:   Aug 14 2013 19:09:29  $
 *******************************************************************************/
 
 /*
    CQ=>ULive01739760-Changes in SHIM to support the Input Helper CI_370

 */
#include <stdlib.h>
#include "shim_usrio_priv.h"

#include "swconfig.h"
#ifdef SHIM_CONFIG_USR_IO_FP_TEXT_DISPLAY_SUPPORT
#include "shim_textdisplay.h"
#endif

#ifdef SHIM_CONFIG_USER_INPUT_HELPER

#include "shim_relay.h"
#include "nds/xuserinput.h"


#include "shim_userinput_priv.h"

#define PATH_NAME "/NDS/config/userinput"

extern ULONG       hdiKey;
extern ULONG       *pPayload;
extern char hdiKey_string[USR_O_STR_LEN];
extern ULONG TaskUsrKeyStack[USRKEY_STACK_SIZE];
extern bool keyDown;
SHIM_USERINPUT_DEVICE gUserInputDevice;

SHIMInputDeviceType getUserInputDeviceType(char *keyword);
HDI_STATUS UserInputInitialise(int priority);

extern HDI_STATUS getHDI_FP_KeyValue(unsigned short cdiKey,unsigned long *pHdiKey, char *hdiString);
extern HDI_STATUS getHDI_IR_KeyValue(unsigned short cdiKey,unsigned long *pHdiKey, char *hdiString);
void SHIM_ActivateLed(void);
void SendUserInputKeyToCORE(void);
void SendRepeatUserInputKeyToCORE(void);


extern unsigned int GenerateTone(int duration);



typedef struct _dev_type_
{
	char device_type[USER_INPUT_DEVICE_TYPE__MAX_STR_LEN];
	SHIMInputDeviceType devType_val;
}DEV_TYPE_INFO;

static DEV_TYPE_INFO f_dev_type_info[MAX_USER_INPUT_DEVICES_SUPPORTED]={
											{"FRONT_PANEL", FRONTPANEL},
											{"REMOTE",REMOTE},
											{"KEYBOARD",KEYBOARD},
											{"MOUSE",MOUSE},
											{"TOUCHPAD",TOUCHPAD}
										};


extern SHIM_USERIO_IR_DEVICE gRemote;
int f_num_multipleKeys;
BOOLEAN b_multikeypressed = FALSE;
extern bool keyEventPosted,shimHandlesMultiKey;
extern int numKeysPressed,maxMultiKeyCombinations,maxKeysInMultiKey;
extern int **multikey;
extern int multikeypolltime;
extern bool key_Debug_State;
extern bool keyDown;

extern HDI_PL_FP_KEY_GROUP groupKey;

#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
    extern OS_EVENT *irkey_sem;
#endif

void processUserInputIRKey(int *poll_timer,int32_t dev_no);
int processUserInputIRKey_repeat( HDI_PL_KEY_HCI payload);

int processUserInputIRKey_up( HDI_PL_KEY_HCI payload,int *poll_timer);
int processUserInputIRKey_down(HDI_PL_KEY_HCI payload,int *poll_timer);

static void UserInputKeyTask(void *pdata);

void processUserInputFPKey(int *poll_timer, int32_t dev_no);

HDI_STATUS UserInputInitialise(int priority)
{
    	//int priority=0;
    	HDI_STATUS result = OK;
    	UBYTE os_err;	
	int retval=-1;
	uint32_t versions,i;
    	XUserInputDeviceInfo devInfo; 
	XUserInputDeviceCaps capabilities;
	/*add entry statement */
    	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_ENTRY," ");
	
    	retval = xuser_input_initialise(priority);/*In the example code it is given as 4*/
    	if(retval < 0)
	{
    		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"xuser_input_initialise Failed! retval[%d]",retval);
		result	= NOT_OK;
        	return(result);      
    	}

	/*get the interface versions.*/
    	xuser_input_get_interface_versions(&versions);
	
	/*get the interface*/
	 xuser_input_get_interface(versions,&gUserInputDevice.fps);
	
	/*load the configuration file*/

	gUserInputDevice.fps.loadMappingFunc(PATH_NAME,strlen(PATH_NAME));
	
	if(gUserInputDevice.fps.numDevicesFunc(&gUserInputDevice.numDevices)==0)
	{
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Number of devices found is %d",gUserInputDevice.numDevices);
		gUserInputDevice.userInputDev = (USER_INPUT_DEV *)malloc((gUserInputDevice.numDevices)*(sizeof(USER_INPUT_DEV)));
		if(gUserInputDevice.userInputDev ==NULL)
		{
			USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"gUserInputDevice.userInputDev memory allocation Failed! ");
			return NOT_OK;
		}
		
		for(i=0;i<gUserInputDevice.numDevices;i++)
		{	
			gUserInputDevice.userInputDev[i].keyHoldTime =DEFAULT_KEY_HOLD_TIME ;
			gUserInputDevice.userInputDev[i].keyRepeatTime = DEFAULT_KEY_REPEAT_TIME;
			gUserInputDevice.userInputDev[i].devInfo.device.name= NULL;
			gUserInputDevice.userInputDev[i].devInfo.device.name= (char *)malloc(NDS_MAX_DEV_LENGTH);
			if(gUserInputDevice.userInputDev[i].devInfo.device.name==NULL)
			{				
				USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Failed to allocate memory for device.name! ");
				break;
			}
			
			devInfo.device.name =(char *)malloc(NDS_MAX_DEV_LENGTH);
			devInfo.device.length = NDS_MAX_DEV_LENGTH;
			
			if(gUserInputDevice.fps.byNumFunc(i,&devInfo)<0)
			{
				USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Failed to get the device info by xuser_input_get_device_info_by_num_fp! ");	
				USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Trying to get the info by xuser_input_get_device_info_by_name_fp");
				/*I have not got the device name how can i call this*/
				if(gUserInputDevice.fps.byNameFunc(gUserInputDevice.userInputDev[i].devInfo.device,&devInfo)<0)
				//if(gUserInputDevice.fps.byNameFunc(gUserInputDevice.devInfo[i].device,&devInfo)<0)
				{					
					USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Failed to get the device info by xuser_input_get_device_info_by_name_fp! ");	
					return NOT_OK;
				}
				else
				{					
					USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Got the info by xuser_input_get_device_info_by_name_fp");
				}
				
			}
							
			USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"DEVICE_NAME: %s, vendorID : %x, productID : %x",devInfo.device.name,
				devInfo.vendorId,devInfo.productId);			
			
			memset((SHIMInputDeviceInfo*)&gUserInputDevice.userInputDev[i].devInfo,0,sizeof(SHIMInputDeviceInfo));			
			memcpy((SHIMInputDeviceInfo*)&gUserInputDevice.userInputDev[i].devInfo,&devInfo,sizeof(SHIMInputDeviceInfo));

			gUserInputDevice.userInputDev[i].fd =gUserInputDevice.fps.openFunc(&gUserInputDevice.userInputDev[i].devInfo.device);

			if(gUserInputDevice.userInputDev[i].fd <0)
			{			
				USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Opening of device failed for device %s\n",
					gUserInputDevice.userInputDev[i].devInfo.device.name);			
				result = NOT_OK;
			}			
			
			gUserInputDevice.fps.getCapabilitiesFunc(gUserInputDevice.userInputDev[i].fd,&capabilities);			
			
			memset((SHIMInputDeviceCaps *)&gUserInputDevice.userInputDev[i].caps,0,sizeof(SHIMInputDeviceCaps));
			memcpy((SHIMInputDeviceCaps *)&gUserInputDevice.userInputDev[i].caps,&capabilities,sizeof(SHIMInputDeviceCaps));
			if(capabilities.features && USER_INPUT_DEVICE_FEATURE_KEY_REPEAT)
			{
				gUserInputDevice.userInputDev[i].featureKeyRepeat = TRUE;
				USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"USER_INPUT_DEVICE_FEATURE_KEY_REPEAT supported");
			}
			else
			{
				gUserInputDevice.userInputDev[i].featureKeyRepeat = FALSE;
			}
			USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Event supported by the device %s are %d",gUserInputDevice.userInputDev[i].devInfo.device.name,
				gUserInputDevice.userInputDev[i].caps.events);	
		}
	}
	else
	{		
       	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Device list is empty ");
		result = NOT_OK;
	}
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Before creating task");
    	if((os_err = (UBYTE)OSAddTask(UserInputKeyTask, USRKEY_PRIORITY, TaskUsrKeyStack, USRKEY_STACK_SIZE)) != OS_NO_ERR)
    	{
	        USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"Can't create UserKeyTask() task os_err = %d", os_err);
	        return NOT_OK;
    	}	
	else
	{		
       	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"created task");
	}
   	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_EXIT,"result is %d ",result);
	return result;
}

SHIMInputDeviceType getUserInputDeviceType(char *keyword)
{	
	int i=0;
	SHIMInputDeviceType ret_val=-1;
    	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_ENTRY," KEYWORD is %s",keyword);
	for(i =0;i<gUserInputDevice.numDevices;i++)
	{			
		if(strcmp(f_dev_type_info[i].device_type,keyword)==0)
		{	
			ret_val = f_dev_type_info[i].devType_val;
			break;
		}
	}
	if(ret_val ==-1)
	{		
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"KEYWORD NOT FOUND IN THE LIST");
	}
    	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_EXIT,"ret_val is %d ",ret_val);
	return ret_val;	 
}


void SHIM_ActivateLed(void)
{

	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_ENTRY,"CommandLED set is %d ",gRemote.ShowCommandLED);
		
#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
	

	if (gRemote.ShowCommandLED)
	{
		OSSemPend(irkey_sem,OS_NO_TIMEOUT,&err);
		if(g_fe_locked==TRUE)
		{
			HDIActivateFrontPanelLED(COMMAND_LED, FALSE);
			OSTimeDly(gRemote.commandLEDBlinkingInterval);
			HDIActivateFrontPanelLED(COMMAND_LED, TRUE);
		}
		else
		{
			HDIActivateFrontPanelLED(COMMAND_LED, TRUE);
			OSTimeDly(gRemote.commandLEDBlinkingInterval);
			HDIActivateFrontPanelLED(COMMAND_LED, FALSE);
		}
		OSSemPost(irkey_sem); 
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_EXIT," ");
	}
#else
	
	if (gRemote.ShowCommandLED)
	{		
		
		/* Set the front panel LED to indicate that a key was pressed */			
		HDIActivateFrontPanelLED(COMMAND_LED, TRUE);		
		OSTimeDly(gRemote.commandLEDBlinkingInterval);			
		HDIActivateFrontPanelLED(COMMAND_LED, FALSE);
	}
	
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_EXIT," ");
								
#endif/*SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK*/
}

#if defined(PASS_THROUGH_KEY_HANDLING)
void processUserInputFPKey(int *poll_timer,int32_t dev_no)
{
	/*unsigned short cdiKey;*/
	int32_t length;
	int32_t loop;
	uint16_t		 cdiKey;

	XUserInputEvent buffer[64];//32*2


	OS_STATUS	 os_status;
	uint16_t		  currentMultiKey = 0;

	bool			   prevKeydown = TRUE,waitForMultiKey = FALSE;
	int 				multiKeyPressed = 0;

	int 				 i,j;
#if defined(PASS_THROUGH_KEY_HANDLING)|| defined(SHIM_CONFIG_KEY_REPEAT_ENHANCED) 	
	HDI_PL_KEY_HCI payload;
#endif
#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
	UBYTE err=OS_NO_ERR;
#endif

	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_ENTRY," ");

#if defined(PASS_THROUGH_KEY_HANDLING)|| defined(SHIM_CONFIG_KEY_REPEAT_ENHANCED) 
	payload.input_source = HCI_IR_REMOTE;	
#endif

	length=gUserInputDevice.fps.readFunc(gUserInputDevice.userInputDev[dev_no].fd,buffer,sizeof(buffer));
	
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"length value is %d",length);
	
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"sizeof(XUserInputEvent) %d",sizeof(XUserInputEvent));
	memcpy((SHIMInputEvent *)&gUserInputDevice.userInputDev[dev_no].input_event,buffer,sizeof(SHIMInputEvent)); 	

	length /= sizeof(XUserInputEvent);
	
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"length value is %d",length);
	
	
	f_num_multipleKeys = length;
	
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"f_num_multipleKeys value is %d",f_num_multipleKeys);
	if(length>1)
	{
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"MULTIPLE KEY PRESSED");
		b_multikeypressed = TRUE;
	}

	if(!shimHandlesMultiKey || keyEventPosted == TRUE)
	{
		numKeysPressed=0;
	}
	for(loop=0;loop<length;loop++)
	{
		switch(buffer[loop].type)
		{
			case USER_INPUT_EVENT_KEY:			

			/*if shim handles Multi Key " numKeysPressed "  cant be made zero as it has the total number of keys pressed for a multi-key*/

			/* CDI key is stored in the first 16 bits of the keymap buffer */
				cdiKey = buffer[loop].code;
				USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"processFPKey:  cdiKey = %#x\n", cdiKey);

				if(getHDI_FP_KeyValue(cdiKey, &hdiKey, hdiKey_string) != OK)
				{
					USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "processFPKey: not able to find mapping of FP key\n");
					continue;
				}

			/* Set the HDI key in the group Key Payload */
				USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"FP Key  :%x\n", hdiKey);

			/* Check if the key is key down event or key up event */
				if(buffer[loop].value == USER_INPUT_KEY_VALUE_DOWN)
				{
					USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"numKeysPressed[%d]\n", numKeysPressed);
					keyEventPosted = FALSE;
					groupKey.event_name[numKeysPressed] = hdiKey;
					numKeysPressed++;
					/* Set the payload. This is to be used incase of single key press*/
					payload.button_state = HCI_KEY_DOWN;
					payload.button_pressed = hdiKey;
					/* Incase of FP, it is possible to get two key down events at the same time.
					Ex: For resetting the device to factory defaults. */
					if (prevKeydown == TRUE || shimHandlesMultiKey)
					{
						multiKeyPressed++;
					}

					USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Key-down : multiKeyPressed[%d]\n", multiKeyPressed);

					prevKeydown = true;
					keyDown = true;
					if ( shimHandlesMultiKey)
					{
						for(i = 0 ; i <  maxMultiKeyCombinations ; i++)
						{
							for(j = 0; j < maxKeysInMultiKey; j++)
							{
								if(multikey[i][j] == cdiKey )
								{
									currentMultiKey = cdiKey;
				  					   USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," a key in multi key combination pressed [%d]\n", cdiKey);
									break;
								}
							}
							if( currentMultiKey != 0)
							{
								break;
							}
						}
						if( currentMultiKey != 0)
						{
						/*a key among the multi key group pressed , so wait for multikey poll time */

							if(numKeysPressed  <  maxKeysInMultiKey)
							{
								/*maximum numder of keys in a multi key combination not reached  , so poll for multikeypolltime*/
								waitForMultiKey= TRUE;
								USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," Maximum number of multi key combination not reached [%d]\n", numKeysPressed);
								*poll_timer = multikeypolltime;
							}
							else
							{
								/*maximum numder of keys in a multi key combination pressed , so can send event to core*/
								waitForMultiKey= FALSE;
								USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," Maximum number of multi key combination reached [%d]\n", numKeysPressed);
							}

						}

					}
				}
				else if(buffer[loop].value == USER_INPUT_KEY_VALUE_UP)
				{
					payload.button_state = HCI_KEY_UP;
					payload.button_pressed = hdiKey;
					USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Key-up : multiKeyPressed[%d]\n", multiKeyPressed);
					
					USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"cdiKey:->0x%x, hdiKey:->0x%x ",cdiKey,payload.button_pressed);
					/* For debugging purpose, if we are interested in printing the key pressed, we can do so by
					using the configuration file userio.cfg by setting HDI_CHANNEL_CHANGE_DBG=1 */
					if (key_Debug_State)
					{
						printf("SHIM:FrontPanel CDI Key Received : 0x%x, HDI Key = 0x%lx Time (in ticks) : ^%lu!\n",cdiKey,hdiKey,OSTimeGet());
					}
					os_status = OSQPostToCore(HDI_EV_KEY_HCI, &payload,(USHORT)sizeof(HDI_PL_KEY_HCI));

					if (os_status != OK)
					{
						USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "processFPKey: OSQPostToCore returned %u\n", os_status);
					}
				}

				if (keyDown == true)
				{   //Valid key down
					if((multiKeyPressed > SINGLE_KEY_PRESSED && !shimHandlesMultiKey) ||  (shimHandlesMultiKey && ( numKeysPressed> SINGLE_KEY_PRESSED) &&  waitForMultiKey == FALSE))
					{
						groupKey.num_keys = multiKeyPressed;
						USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"processFPKey: Number of Keys pressed : %d multiKeyPressed[%d]\n", groupKey.num_keys, multiKeyPressed);
						pPayload = (ULONG *)&groupKey;
						USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"UserKeyTask:Sending Group Key info to Core \n");

						//Sending HDI_EV_FP_KEY_GROUP when multiple keys are pressed.
						os_status = OSQPostToCore(HDI_EV_FP_KEY_GROUP, pPayload,(USHORT)sizeof(HDI_EV_FP_KEY_GROUP));
						if(os_status != OK)
						{
							USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "processFPKey: HDI_EV_FP_KEY_GROUP: OSQPostToCore returned %u\n", os_status);
						}
						keyEventPosted = TRUE;
					}
					else if(waitForMultiKey == FALSE)
					{						
						USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"cdiKey:->0x%x, hdiKey:->0x%x ",cdiKey,payload.button_pressed);
						os_status = OSQPostToCore(HDI_EV_KEY_HCI, &payload,(USHORT)sizeof(HDI_PL_KEY_HCI));
						if (os_status != OK)
						{
							USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "processFPKey: HDI_EV_KEY_HCI: OSQPostToCore returned %u\n", os_status);
						}
						keyEventPosted = TRUE;
					}
				}
			
    
				break;

				case USER_INPUT_EVENT_SYN:
						
						USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"USER_INPUT_KEY_VALUE_SYN");
					break;
				case USER_INPUT_EVENT_REL:
					break;
				case USER_INPUT_EVENT_ABS:
					break;
				default: 
					
					break;
		}
	}
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_EXIT," ");	
}

#elif defined(SHIM_CONFIG_KEY_REPEAT_ENHANCED) 
void processUserInputFPKey(int *poll_timer,int32_t dev_no)
{
	/*unsigned short cdiKey;*/
	int32_t length;
	int32_t loop;
	uint16_t		 cdiKey;
		
	OS_STATUS    os_status;
	XUserInputEvent buffer[64];//32*2	
	uint16_t		 currentMultiKey = 0;

	bool			   prevKeydown = TRUE,waitForMultiKey = FALSE;
	int 				multiKeyPressed = 0;
	int 				numKeys = 0;
	int 				keypressed = 0;
	int 				 i,j;
#if defined(PASS_THROUGH_KEY_HANDLING)|| defined(SHIM_CONFIG_KEY_REPEAT_ENHANCED) 	
	HDI_PL_KEY_HCI payload;
#endif
#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
		UBYTE err=OS_NO_ERR;
#endif

	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_ENTRY," ");

#if defined(PASS_THROUGH_KEY_HANDLING)|| defined(SHIM_CONFIG_KEY_REPEAT_ENHANCED) 
	payload.input_source = HCI_IR_REMOTE;	
#endif

	length=gUserInputDevice.fps.readFunc(gUserInputDevice.userInputDev[dev_no].fd,buffer,sizeof(buffer));
	
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"length value is %d",length);
	
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"sizeof(XUserInputEvent) %d",sizeof(XUserInputEvent));
	memcpy((SHIMInputEvent *)&gUserInputDevice.userInputDev[dev_no].input_event,buffer,sizeof(SHIMInputEvent)); 	

	length /= sizeof(XUserInputEvent);
	
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"length value is %d",length);
	
	
	f_num_multipleKeys = length;
	
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"f_num_multipleKeys value is %d",f_num_multipleKeys);
	if(length>1)
	{
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"MULTIPLE KEY PRESSED");
		b_multikeypressed = TRUE;
	}
	 if(!shimHandlesMultiKey || keyEventPosted == TRUE)
        {
            numKeysPressed=0;
        }
	for(loop=0;loop<length;loop++)
	{
		switch(buffer[loop].type)
		{
			case USER_INPUT_EVENT_KEY:
			{
			/* Get the key */

				   
				/* CDI key is stored in the first 16 bits of the keymap buffer */
				cdiKey = buffer[loop].code;
					if(getHDI_FP_KeyValue(cdiKey, &hdiKey, hdiKey_string) != OK)
					{
						USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "processFPKey: not able to find mapping of FP key\n");
						continue;
					}
					
					USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[FrontPanel] Key Pressed: CDI Key: 0x%x, HDI Key: 0x%x  ",cdiKey,payload.button_pressed);
				/* Check if the key is key down event or key up event */
					if(buffer[loop].value == USER_INPUT_KEY_VALUE_DOWN)
					{
						USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"numKeysPressed[%d]\n", numKeysPressed);
						keyEventPosted = FALSE;
						groupKey.event_name[numKeysPressed ] = cdiKey;
						numKeysPressed++;
						payload.button_state = HCI_KEY_DOWN;
						payload.button_pressed = hdiKey;
						/* Incase of FP, it is possible to get two key down events at the same time.
						Ex: For resetting the device to factory defaults. */
						if (prevKeydown == TRUE || shimHandlesMultiKey)
						{
						multiKeyPressed++;
						}
						USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Key-down : multiKeyPressed[%d]\n", multiKeyPressed);

						prevKeydown = TRUE;
						keyDown = TRUE;
						if(!shimHandlesMultiKey)
						{
						/*poll time of 1000MS to send a repeat even if there is no up event */
						*poll_timer = POLL_UNTIL_1000MS;
						}
						else
						{
							for(i = 0 ; i <  maxMultiKeyCombinations ; i++)
							{
								for(j = 0; j < maxKeysInMultiKey; j++)
								{
									if(multikey[i][j] == cdiKey )
									{
										currentMultiKey = cdiKey;
										USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," a key in multi key combination pressed [%d]\n", cdiKey);
										break;
									}
								}
								if( currentMultiKey != 0)
								{
									break;
								}
							}
							if( currentMultiKey != 0)
							{
								/*a key among the multi key group pressed , so wait for multikey poll time */

								if(numKeysPressed  <  maxKeysInMultiKey)
								{
									/*maximum numder of keys in a multi key combination not reached  , so poll for multikeypolltime*/
									waitForMultiKey= TRUE;
									USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," Maximum number of multi key combination [%d ] not reached [%d]\n", maxKeysInMultiKey,numKeysPressed);
									*poll_timer = multikeypolltime;
								}
								else
								{
									/*maximum numder of keys in a multi key combination pressed , so can send event to core*/
									waitForMultiKey= FALSE;
									USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," Maximum number of multi key combination reached [%d]\n", numKeysPressed);
									*poll_timer = POLL_UNTIL_1000MS;
								}

							}
							else if(currentMultiKey == 0)
							{
								/*Not a MultiKey so poll for 1000ms */
								*poll_timer = POLL_UNTIL_1000MS;
							}

						}

					}
					else if(buffer[loop].value == USER_INPUT_KEY_VALUE_UP)
					{
						payload.button_state = HCI_KEY_UP;
						payload.button_pressed = hdiKey;
						USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"HCI_KEY_UP");
						USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Key-up : multiKeyPressed[%d]\n", multiKeyPressed);

						/* For debugging purpose, if we are interested in printing the key pressed, we can do so by
						using the configuration file userio.cfg by setting HDI_CHANNEL_CHANGE_DBG=1 */
						if (key_Debug_State)
						{
							printf("SHIM:FrontPanel CDI Key Received : 0x%x, HDI Key = 0x%lx Time (in ticks) : ^%lu!\n",cdiKey,hdiKey,OSTimeGet());
						}
						
		               	       USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[FrontPanel] Key Pressed: CDI Key: 0x%x, HDI Key: 0x%x  ",cdiKey,payload.button_pressed);
						os_status = OSQPostToCore(HDI_EV_KEY_HCI, &payload,(USHORT)sizeof(HDI_PL_KEY_HCI));

						if (os_status != OK)
						{
							USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "processFPKey: OSQPostToCore returned %u\n", os_status);
						}
						*poll_timer= POLL_UNTIL_KEY_PRESSED;
					}
					 USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"numKeysPressed[%d] multiKeyPressed[%d]\n", numKeysPressed, multiKeyPressed);

		            /* Process all the key down events */
		            if(!shimHandlesMultiKey)
		            {
		                keypressed = 0;
		            }
		            else
		            {
		                keypressed = (numKeysPressed - multiKeyPressed);    /*this is to find the count of the key read of the multi key */
		                
		            }
		            /* Process all the key down events */
		            for (numKeys = keypressed ; numKeys < numKeysPressed ;numKeys++)
		            {
		                cdiKey = (uint32_t)groupKey.event_name[numKeys];
		                if(getHDI_FP_KeyValue(cdiKey, &hdiKey, hdiKey_string) != OK)
		                {
		                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Not able to find mapping of FP cdiKey = 0x%x ",cdiKey);
		                }
		                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"numKeysPressed[%d] numKeys[%d]\n", numKeysPressed, numKeys);

		                /* Replace the CDI keys with the HDI keys */
		                groupKey.event_name[numKeys] = hdiKey;
		                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[FrontPanel] Key Pressed: CDI Key: 0x%x, HDI Key: 0x%x (%s) ",cdiKey,hdiKey,hdiKey_string);
		            }

		           	 if ((hdiKey > 0) && (numKeysPressed > 0)) /* valid key press */
				{
				/* If we received multiple keydown events then we have to inform the core about the Group keys
				otherwise normal key press */
					if((multiKeyPressed > SINGLE_KEY_PRESSED && !shimHandlesMultiKey) ||  (shimHandlesMultiKey && ( numKeysPressed> SINGLE_KEY_PRESSED) &&  waitForMultiKey == FALSE))
					{
						USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"multiKeyPressed[%d]\n", multiKeyPressed);
						if(shimHandlesMultiKey)
						{
							groupKey.num_keys = numKeysPressed;
						}
						else
						{
							groupKey.num_keys = multiKeyPressed;
						}
					/*payload.button_pressed= (ULONG *)&groupKey;
					payload.button_state = HCI_KEY_DOWN;*/
						pPayload =(ULONG *)&groupKey;
						USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"HCI_KEY_DOWN");
						USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Sending Group Key event to CORE. Num keys pressed = %d",groupKey.num_keys);
						os_status = OSQPostToCore(HDI_EV_FP_KEY_GROUP, pPayload,(USHORT)sizeof(HDI_EV_FP_KEY_GROUP));
						if(os_status != OK)
						{
							USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %d", os_status);
						}
						keyEventPosted = TRUE; /*once we post key to core we need to set the value so that repeat key wont be sent for multi key */
					}
					else if(waitForMultiKey == FALSE)
					{
						USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[FrontPanel] Posting Single KEY_PRESS Event. CDI Key: 0x%x, HDI Key: 0x%x (%s) to CORE",cdiKey,hdiKey,hdiKey_string);

						pPayload = &hdiKey;
						USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"HCI_KEY_DOWN");
						/* For debugging purpose, if we are interested in printing the key pressed, we can do so by
						using the configuration file userio.cfg by setting HDI_CHANNEL_CHANGE_DBG=1 */
						if (key_Debug_State)
						{
							printf("SHIM:FrontPanel CDI Key Received : 0x%x, HDI Key = 0x%lx Time (in ticks) : ^%lu!\n",cdiKey,hdiKey,OSTimeGet());
						}

						/* Post HDI key to Core */
						os_status = OSQPostToCore(HDI_EV_KEY_HCI, &payload,(USHORT)sizeof(HDI_PL_KEY_HCI));
						if (os_status != OK)
						{
							USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %u ", os_status);
						}
						keyEventPosted = TRUE; /*once we post key to core we need to set the value so that repeat key wont be sent for multi key */
					}
					else
					{
					USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[FrontPanel] Not Posting Single KEY_PRESS Event. CDI Key: 0x%x, HDI Key: 0x%x (%s) to CORE",cdiKey,hdiKey,hdiKey_string);
					}
				}

			}
				break;

				case USER_INPUT_EVENT_SYN:
						
						USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"USER_INPUT_KEY_VALUE_SYN");
					break;
				case USER_INPUT_EVENT_REL:
					break;
				case USER_INPUT_EVENT_ABS:
					break;
				default: 
					
					break;
		}
	}
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_EXIT," ");	
}

#else
void processUserInputFPKey(int *poll_timer, int32_t dev_no)
{
	/*unsigned short cdiKey;*/
	int32_t length;
	int32_t loop;
	uint16_t		 cdiKey;
	
	XUserInputEvent buffer[64];//32*2
	int multiKeyPressed=0;

	
	OS_STATUS    os_status;
	uint16_t         currentMultiKey = 0;
	
	bool               prevKeydown = TRUE,waitForMultiKey = FALSE;
	int                 numKeys = 0;
	int                 keypressed = 0;
	int                  i,j;
#if defined(PASS_THROUGH_KEY_HANDLING)|| defined(SHIM_CONFIG_KEY_REPEAT_ENHANCED) 	
	HDI_PL_KEY_HCI payload;
#endif
#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
		UBYTE err=OS_NO_ERR;
#endif

	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_ENTRY," ");

#if defined(PASS_THROUGH_KEY_HANDLING)|| defined(SHIM_CONFIG_KEY_REPEAT_ENHANCED) 
	payload.input_source = HCI_IR_REMOTE;	
#endif

	length=gUserInputDevice.fps.readFunc(gUserInputDevice.userInputDev[dev_no].fd,buffer,sizeof(buffer));
	
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"length value is %d",length);
	
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"sizeof(XUserInputEvent) %d",sizeof(XUserInputEvent));
	memcpy((SHIMInputEvent *)&gUserInputDevice.userInputDev[dev_no].input_event,buffer,sizeof(SHIMInputEvent));		

	length /= sizeof(XUserInputEvent);
	
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"length value is %d",length);
	
	
	f_num_multipleKeys = length;
	
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"f_num_multipleKeys value is %d",f_num_multipleKeys);
	if(length>1)
	{
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"MULTIPLE KEY PRESSED");
		b_multikeypressed = TRUE;
	}
	for(loop=0;loop<length;loop++)
	{
		switch(buffer[loop].type)
		{
			case USER_INPUT_EVENT_KEY:
								
				memset(&groupKey,0,sizeof(groupKey));
									
			        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"numKeys read [%d]\n", (rval/KEY_SIZE));
			        /*if shim handles Multi Key " numKeysPressed "  cant be made zero as it has the total number of keys pressed for a multi-key*/
			        if(!shimHandlesMultiKey || keyEventPosted == TRUE)
			        {
			            numKeysPressed=0;
			        }
		     
		           	 /* Get the key */
		       

		             /* CDI key is stored in the first 16 bits of the keymap buffer */
		             cdiKey = buffer[loop].code;

			            /* Check if the key is key down event or key up event */
			      if(buffer[loop].value == USER_INPUT_KEY_VALUE_DOWN)
		            {
		                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"numKeysPressed[%d]\n", numKeysPressed);
		                keyEventPosted = FALSE;
		                groupKey.event_name[numKeysPressed ] = cdiKey;
		                numKeysPressed++;
		                /* Incase of FP, it is possible to get two key down events at the same time.
		                               Ex: For resetting the device to factory defaults. */
		                if (prevKeydown == TRUE || shimHandlesMultiKey)
		                {
		                    multiKeyPressed++;
		                }
		                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Key-down : multiKeyPressed[%d]\n", multiKeyPressed);

		                prevKeydown = TRUE;
		                keyDown = TRUE;
		                if(!shimHandlesMultiKey)
		                {
		                    /*poll time of 1000MS to send a repeat even if there is no up event */
		                  *poll_timer = POLL_UNTIL_1000MS;
		                }
		                else
		                {
		                    for(i = 0 ; i <  maxMultiKeyCombinations ; i++)
		                    {
		                        for(j = 0; j < maxKeysInMultiKey; j++)
		                        {
		                            if(multikey[i][j] == cdiKey )
		                            {
		                                currentMultiKey = cdiKey;
		                                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," a key in multi key combination pressed [%d]\n", cdiKey);
		                                break;
		                            }
		                        }
		                        if( currentMultiKey != 0)
		                        {
		                            break;
		                        }
		                    }
		                    if( currentMultiKey != 0)
		                    {
		                        /*a key among the multi key group pressed , so wait for multikey poll time */

		                        if(numKeysPressed  <  maxKeysInMultiKey)
		                        {
		                            /*maximum numder of keys in a multi key combination not reached  , so poll for multikeypolltime*/
		                            waitForMultiKey= TRUE;
		                            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," Maximum number of multi key combination [%d ] not reached [%d]\n", maxKeysInMultiKey,numKeysPressed);
		                            *poll_timer = multikeypolltime;
		                        }
		                        else
		                        {
		                            /*maximum numder of keys in a multi key combination pressed , so can send event to core*/
		                            waitForMultiKey= FALSE;
		                            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH," Maximum number of multi key combination reached [%d]\n", numKeysPressed);
		                                             *poll_timer = POLL_UNTIL_1000MS;
		                        }

		                    }
		                    else if(currentMultiKey == 0)
		                    {
		                        /*Not a MultiKey so poll for 1000ms */
		                        *poll_timer = POLL_UNTIL_1000MS;
		                    }

		                }

		            }
		            else if(buffer[loop].value==USER_INPUT_KEY_VALUE_UP)
		            {
		                keyDown = FALSE;
		                prevKeydown =FALSE;
		                *poll_timer = POLL_UNTIL_KEY_PRESSED;
		                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Key-up : multiKeyPressed[%d]\n", multiKeyPressed);
		            }
			        

			        USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"numKeysPressed[%d] multiKeyPressed[%d]\n", numKeysPressed, multiKeyPressed);

			        /* Process all the key down events */
			        if(!shimHandlesMultiKey)
			        {
			            keypressed = 0;
			        }
			        else
			        {
			            keypressed = (numKeysPressed - multiKeyPressed);    /*this is to find the count of the key read of the multi key */
			        }
			        /* Process all the key down events */
			        for (numKeys = keypressed ; numKeys < numKeysPressed ;numKeys++)
			        {
			            cdiKey = (uint32_t)groupKey.event_name[numKeys];
			            if(getHDI_FP_KeyValue(cdiKey, &hdiKey, hdiKey_string) != OK)
			            {
			                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Not able to find mapping of FP cdiKey = 0x%x ",cdiKey);
			            }
			            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"numKeysPressed[%d] numKeys[%d]\n", numKeysPressed, numKeys);

			            /* Replace the CDI keys with the HDI keys */
			            groupKey.event_name[numKeys] = hdiKey;
			            USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[FrontPanel] Key Pressed: CDI Key: 0x%x, HDI Key: 0x%x (%s) ",cdiKey,hdiKey,hdiKey_string);
			        }

			        if ((hdiKey > 0) && (numKeysPressed > 0)) /* valid key press */
			        {
			            /* If we received multiple keydown events then we have to inform the core about the Group keys
			               otherwise normal key press */
			            if((multiKeyPressed > SINGLE_KEY_PRESSED && !shimHandlesMultiKey) ||  (shimHandlesMultiKey && ( numKeysPressed> SINGLE_KEY_PRESSED) &&  waitForMultiKey == FALSE))
			            {
			                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"multiKeyPressed[%d]\n", multiKeyPressed);
			                if(shimHandlesMultiKey)
			                {
			                    groupKey.num_keys = numKeysPressed;
			                }
			                else
			                {
			                    groupKey.num_keys = multiKeyPressed;
			                }
			                pPayload = (ULONG *)&groupKey;
			                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Sending Group Key event to CORE. Num keys pressed = %d",groupKey.num_keys);
			                os_status = OSQPostToCore(HDI_EV_FP_KEY_GROUP, pPayload,(USHORT)sizeof(HDI_EV_FP_KEY_GROUP));
			                if(os_status != OK)
			                {
			                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %d", os_status);
			                }
			                keyEventPosted = TRUE; /*once we post key to core we need to set the value so that repeat key wont be sent for multi key */
			            }
			            else if(waitForMultiKey == FALSE)
			            {
			                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[FrontPanel] Posting Single KEY_PRESS Event. CDI Key: 0x%x, HDI Key: 0x%x (%s) to CORE",cdiKey,hdiKey,hdiKey_string);
			                pPayload = &hdiKey;

			                /* For debugging purpose, if we are interested in printing the key pressed, we can do so by
			                using the configuration file userio.cfg by setting HDI_CHANNEL_CHANGE_DBG=1 */
			                if (key_Debug_State)
			                {
			                    printf("SHIM:FrontPanel CDI Key Received : 0x%x, HDI Key = 0x%lx Time (in ticks) : ^%lu!\n",cdiKey,hdiKey,OSTimeGet());
			                }

			                /* Post HDI key to Core */
			                os_status = OSQPostToCore(hdiKey, pPayload,(USHORT)sizeof(HDI_EV_KEY_PRESS));
			                if (os_status != OK)
			                {
			                    USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %u ", os_status);
			                }
			                keyEventPosted = TRUE; /*once we post key to core we need to set the value so that repeat key wont be sent for multi key */
			            }
			            else
			            {
			                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[FrontPanel] Not Posting Single KEY_PRESS Event. CDI Key: 0x%x, HDI Key: 0x%x (%s) to CORE",cdiKey,hdiKey,hdiKey_string);
			            }
			        }
			    
			
			
				break;

				case USER_INPUT_EVENT_SYN:
						
						USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"USER_INPUT_KEY_VALUE_SYN");
					break;
				case USER_INPUT_EVENT_REL:
					break;
				case USER_INPUT_EVENT_ABS:
					break;
				default: 
					
					break;
		}
	}
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_EXIT," ");	
}

#endif


int processUserInputIRKey_down( HDI_PL_KEY_HCI payload,int *poll_timer)

{	
	OS_STATUS	os_status;
	int			ret_val=-1;
	
#ifdef SHIM_CONFIG_KEY_INTERVAL_FOR_DISCARD
			 static ULONG prevKey=0;
			 static ULONG currKey;
			 static ULONG currTime=0,prevTime=0;
#endif
	 
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_ENTRY," ");  
	 keyDown=TRUE;
	  /* If tone generation is required, we have to generate tone for every key press */ 
	if (gRemote.generateTone)
	{
		GenerateTone(0X01);
	}
	keyDown = true;
	SHIM_ActivateLed();					
	
#if (defined(PASS_THROUGH_KEY_HANDLING)|| defined(SHIM_CONFIG_KEY_REPEAT_ENHANCED) )&&(!defined(SHIM_CONFIG_KEY_INTERVAL_FOR_DISCARD))
	
	payload.button_pressed = hdiKey;
	payload.button_state = HCI_KEY_DOWN;

#ifdef FEATURE_ANDROID_PROFILE
            if(OK != Android_WriteToEventDevice(hdiKey, HCI_KEY_DOWN))
            {
                USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Key sending to android failed");
            }
#endif  /*FEATURE_ANDROID_PROFILE*/


#ifndef PASS_THROUGH_KEY_HANDLING
	*poll_timer = gRemote.keyHoldTime+gRemote.keyRepeatTime;
#endif

	pPayload = &hdiKey;
	os_status = OSQPostToCore(HDI_EV_KEY_HCI, &payload,(USHORT)sizeof(HDI_PL_KEY_HCI));
	if(os_status != OK)
	{
		USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "UserKeyTask: OSQPostToCore returned %u\n", os_status);
		
	}
	else
	{
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Posted the key to CORE");
		ret_val=0;
	}
	
#else	/*PASS_THROUGH_KEY_HANDLING || SHIM_CONFIG_KEY_REPEAT_ENHANCED*/
#ifdef SHIM_CONFIG_KEY_INTERVAL_FOR_DISCARD	
		/* Between two successive keystrokes we are expecting a time gap
		of 500ms. If we receive the same key more than once in 500ms, we 
		simply discard that key */
		currKey = hdiKey;
		currTime = OSTimeGet();
		if (( (currKey == prevKey) && ((currTime - prevTime) < (SHIM_CONFIG_KEY_INTERVAL_FOR_DISCARD/10)) && (prevTime >0)) )
		{
			/* Same key received once again, discard it */
			USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[IR] Discarding the HDI Key 0x%x as it is pressed before 500 ms",currKey);
		}
		else
		{
			prevTime = currTime;
		}
		prevKey = currKey; 
#endif

	pPayload = &hdiKey;
	os_status = OSQPostToCore(hdiKey, pPayload,(USHORT)sizeof(HDI_EV_KEY_PRESS));
	if(os_status!=OK)
	{
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"OSQPostToCore returned %d ", os_status);				
	}		
	else
	{
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Posted the key to CORE");
		ret_val=0;
	}
#endif	/*PASS_THROUGH_KEY_HANDLING || SHIM_CONFIG_KEY_REPEAT_ENHANCED*/


	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_EXIT," "); 
	return ret_val;
}

int processUserInputIRKey_up( HDI_PL_KEY_HCI payload,int *poll_timer)
{
	int			ret_val=-1;	
	OS_STATUS	os_status;
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_ENTRY," ");  
	
keyDown = false;
#if defined(PASS_THROUGH_KEY_HANDLING)|| defined(SHIM_CONFIG_KEY_REPEAT_ENHANCED) 								
	payload.button_pressed = hdiKey;
	payload.button_state = HCI_KEY_UP; 
	
	os_status = OSQPostToCore(HDI_EV_KEY_HCI, &payload,(USHORT)sizeof(HDI_PL_KEY_HCI));
	if(os_status != OK)
	{
		USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "UserKeyTask: OSQPostToCore returned %u\n", os_status);
	}
	else
	{
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Posted the key to CORE");
		ret_val=0;
	}	
	*poll_timer = POLL_UNTIL_KEY_PRESSED;
#else
     	*poll_timer = POLL_UNTIL_KEY_PRESSED;
       USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"[IR] KeyUp poll_timer[-1]");
#endif	

	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_EXIT," ");
	return ret_val;

}


int processUserInputIRKey_repeat( HDI_PL_KEY_HCI payload)
{
	int 		ret_val=-1;
#if defined( SHIM_CONFIG_KEY_REPEAT_ENHANCED)||!defined (PASS_THROUGH_KEY_HANDLING)
	OS_STATUS	os_status;	
#endif
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_ENTRY," ");  
#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
		SHIM_ActivateLed();						
#endif

#ifdef SHIM_CONFIG_KEY_REPEAT_ENHANCED
	payload.button_pressed = hdiKey;
	payload.button_state = HCI_KEY_REPEAT; 
		
	os_status = OSQPostToCore(HDI_EV_KEY_HCI, &payload,(USHORT)sizeof(HDI_PL_KEY_HCI));
	if(os_status != OK)
	{
		USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "UserKeyTask: OSQPostToCore returned %u\n", os_status);
	}	
	else
	{
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Posted the key to CORE");
		ret_val =0;
	}
			
#else /*for Normal Key repeat */
#ifndef PASS_THROUGH_KEY_HANDLING
	
	pPayload = &hdiKey;
	os_status = OSQPostToCore(hdiKey, pPayload,(USHORT)sizeof(HDI_EV_KEY_PRESS));
	if(os_status != OK)
	{
		USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR, "UserKeyTask: OSQPostToCore returned %u\n", os_status);
	}

	else
	{
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"Posted the key to CORE");	
		ret_val =0;
	}
#endif	
#endif		
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"USER_INPUT_KEY_VALUE_REPEAT");
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_EXIT," ");
	return ret_val;

}


void processUserInputIRKey(int *poll_timer, int32_t dev_no)
{
	/*unsigned short cdiKey;*/
	int32_t 		length;
	int32_t 		loop;
	uint16_t         cdiKey;

	XUserInputEvent buffer[64];//32*2


	
#if defined(PASS_THROUGH_KEY_HANDLING)|| defined(SHIM_CONFIG_KEY_REPEAT_ENHANCED) 	
	HDI_PL_KEY_HCI payload;
#endif
#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
	UBYTE err=OS_NO_ERR;
#endif

	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_ENTRY," ");

#if defined(PASS_THROUGH_KEY_HANDLING)|| defined(SHIM_CONFIG_KEY_REPEAT_ENHANCED) 
	payload.input_source = HCI_IR_REMOTE;	
#endif


	length=gUserInputDevice.fps.readFunc(gUserInputDevice.userInputDev[dev_no].fd,buffer,sizeof(buffer));
	
	memcpy((SHIMInputEvent *)&gUserInputDevice.userInputDev[dev_no].input_event,buffer,sizeof(SHIMInputEvent));

	length /= sizeof(XUserInputEvent);
	for(loop=0;loop<length;loop++)
	{
		switch(buffer[loop].type)
		{
			case USER_INPUT_EVENT_KEY:
				cdiKey	= buffer[loop].code;
				if(getHDI_IR_KeyValue(cdiKey,&hdiKey,hdiKey_string)!=OK)
				{	
					*poll_timer = POLL_UNTIL_KEY_PRESSED;
					USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"getHDI_IR_KeyValue failed");
				}	
				
				USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"cdiKey:->0x%x, hdiKey:->0x%x ",cdiKey,hdiKey);
			
				if(buffer[loop].value == USER_INPUT_KEY_VALUE_DOWN)
				{					
					 if(processUserInputIRKey_down(payload,poll_timer)!=0)
					 {					 	
						USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"processIRKey_down failed");
					 }
				}
	
				else if(buffer[loop].value == USER_INPUT_KEY_VALUE_UP)
				{					
					if(processUserInputIRKey_up(payload,poll_timer)!=0)
					{					 	
						USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"processIRKey_up failed");
					}
				}
	
				else if(buffer[loop].value == USER_INPUT_KEY_VALUE_REPEAT)
				{					
					if(processUserInputIRKey_repeat(payload)!=0)
					{
						USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"processIRKey_repeat failed");						
					}
				}
		
				else
				{
					USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"USER_INPUT_KEY_VALUE_UNKNOWN");
				}
				break;

				case USER_INPUT_EVENT_SYN:
						
						USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"USER_INPUT_KEY_VALUE_SYN");
					break;
				case USER_INPUT_EVENT_REL:
					break;
				case USER_INPUT_EVENT_ABS:
					break;
				default: 
					
					break;
		}
	}
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_EXIT," ");	
}


void SendUserInputKeyToCORE(void)
{
	OS_STATUS	os_status;
	USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"SendKeyToCORE [%d]\n", numKeysPressed);
	if (numKeysPressed <= SINGLE_KEY_PRESSED)
	{
		if (keyDown == TRUE)
		{
			/* Post the keyevent to core */
			USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_DEBUG_MSG,"[IR/FP] Posting  key event to core. HDIKey = 0x%x (%s)",hdiKey,hdiKey_string);
			os_status = OSQPostToCore(hdiKey, pPayload,(USHORT)sizeof(HDI_EV_KEY_PRESS));
			if(os_status != OK)
			{
				USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_ERROR,"OSQPostToCore returned %d", os_status);
			}
			keyEventPosted = TRUE;
		}
	}
	else if(numKeysPressed > SINGLE_KEY_PRESSED)
	{
		USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"multiKeyPressed[%d]\n", numKeysPressed);
		groupKey.num_keys = numKeysPressed;
		pPayload = (ULONG *)&groupKey;
		USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_DEBUG_HIGH,"Sending Group Key event to CORE. Num keys pressed = %d",groupKey.num_keys);
		os_status = OSQPostToCore(HDI_EV_FP_KEY_GROUP, pPayload,(USHORT)sizeof(HDI_EV_FP_KEY_GROUP));
		if(os_status != OK)
		{
			USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"OSQPostToCore returned %d", os_status);
		}
		keyEventPosted = TRUE; /*once we post key to core we need to set the value so that repeat key wont be sent for multi key */

	}
}

void SendRepeatUserInputKeyToCORE(void)
{
	OS_STATUS	os_status;
#if SHIM_CONFIG_KEY_REPEAT_ENHANCED
	HDI_PL_KEY_HCI payload;
#endif
#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
	UBYTE err=OS_NO_ERR;
#endif
	
	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_ENTRY," ");
	
	if (numKeysPressed <= SINGLE_KEY_PRESSED)
	{
		if (keyDown == TRUE)
		{
#ifdef USR_IO_FP_LED_SUPPORTED
#ifdef SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK
		 	if (gRemote.ShowCommandLED)
			{
				OSSemPend(irkey_sem,OS_NO_TIMEOUT,&err);
				if(g_fe_locked==TRUE)
				{
					HDIActivateFrontPanelLED(COMMAND_LED, FALSE);
					OSTimeDly(gRemote.commandLEDBlinkingInterval);
					HDIActivateFrontPanelLED(COMMAND_LED, TRUE);
				}
				else
				{
					HDIActivateFrontPanelLED(COMMAND_LED, TRUE);
					OSTimeDly(gRemote.commandLEDBlinkingInterval);
					HDIActivateFrontPanelLED(COMMAND_LED, FALSE);
				}
				OSSemPost(irkey_sem); 
			}
#else
			if (gRemote.ShowCommandLED)
			{
				/* Set the front panel LED to indicate that a key was pressed */
				HDIActivateFrontPanelLED(COMMAND_LED, TRUE);
				OSTimeDly(gRemote.commandLEDBlinkingInterval);
				HDIActivateFrontPanelLED(COMMAND_LED, FALSE);
			}
#endif/*SHIM_CONFIG_ACTIVATE_LED_ON_SIGNAL_LOCK*/
#endif /* USR_IO_FP_LED_SUPPORTED */
	
				/* Post the keyevent to core */
			USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_DEBUG_MSG,"[IR/FP] Posting repeat key event to core. HDIKey = 0x%x (%s)",hdiKey,hdiKey_string);
#if SHIM_CONFIG_KEY_REPEAT_ENHANCED
	
#ifdef FEATURE_ANDROID_PROFILE
			if(OK != Android_WriteToEventDevice(hdiKey, HCI_KEY_REPEAT))
			{
				USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,SHIM_LOG_ERROR,"Key sending to android failed");
			}
#endif
			USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_DEBUG_MSG,"SHIM_CONFIG_KEY_REPEAT_ENHANCED supported");
			payload.button_pressed=*pPayload;
			payload.button_state = HCI_KEY_REPEAT;
			os_status = OSQPostToCore(HDI_EV_KEY_HCI, &payload,(USHORT)sizeof(HDI_PL_KEY_HCI));
#else
			USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_DEBUG_MSG,"BEFORE POSTING TO CORE");
					
			os_status = OSQPostToCore(hdiKey, pPayload,(USHORT)sizeof(HDI_EV_KEY_PRESS));
#endif
	
			if(os_status != OK)
			{
				USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_ERROR,"OSQPostToCore returned %d", os_status);
			}
			else
			{
				USERIO_DBG(FEATURE_USERIO_IR_FP_KEY_INPUT,LOG_DEBUG_MSG,"OSQPostToCore success");
			}
		}
	}
		USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_EXIT," ");
}


static void UserInputKeyTask(void *pdata)
{

    	UBYTE   os_err;
    	int 	numFdsToPoll=gUserInputDevice.numDevices;

	int 	dev_num=0;
    	int 	poll_timer= POLL_UNTIL_KEY_PRESSED;
    	struct  pollfd *pollfds;
	
	int retval=0;
	SHIMInputDeviceType userInputDevtype;
	char key_word[32];

    	OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
    	OSSemPost(driver_sync_sem);
	
   	USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_ENTRY," ");
	
	pollfds = (struct  pollfd *)malloc( (gUserInputDevice.numDevices)*sizeof(struct  pollfd));
   	for(dev_num=0;dev_num<gUserInputDevice.numDevices;dev_num++)
   	{
   		memset(&pollfds[dev_num],0, sizeof(struct pollfd));	
   		pollfds[dev_num].fd=gUserInputDevice.userInputDev[dev_num].fd;
		pollfds[dev_num].events = POLLIN;

		if(gUserInputDevice.fps.getKeywordFunc(
						gUserInputDevice.userInputDev[dev_num].fd,
						USER_INPUT_KEYWORD_DEVICE_TYPE,
						32,
						key_word)<0)
		{			
			USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"getKeywordFunc FAILED");
			return;
		}
		else
		{
			userInputDevtype=getUserInputDeviceType(key_word);				
			USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG,"DEVICE TYPE VALUE IS %d",userInputDevtype);			
			if(userInputDevtype<0)
			{
				USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"DEVICE TYPE NOT FOUND VALUE IS %d",userInputDevtype);
			}
			gUserInputDevice.userInputDev[dev_num].dev_type= userInputDevtype;	
		}		
		
	}

	while(true)
	{
		retval=poll(pollfds,numFdsToPoll,poll_timer);
	
		if(retval>0)
		{					
			for(dev_num=0;dev_num<gUserInputDevice.numDevices;dev_num++)
			{				
				if(pollfds[dev_num].revents == POLLIN)
				{						
					USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG," Poll Wake up for FD:%d, device_num is %d",pollfds[dev_num].fd,dev_num);
					
					 USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG," Poll Wake up for FD:%d,gUserInputDevice.userInputDev[dev_num].fd %d",pollfds[dev_num].fd,gUserInputDevice.userInputDev[dev_num].fd);
					
						
						switch(gUserInputDevice.userInputDev[dev_num].dev_type)
						{
							case FRONTPANEL:
								USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG," USER_INPUT_EVENT_KEY:FRONTPANEL");
								processUserInputFPKey(&poll_timer,dev_num);
								break;
							case REMOTE:
								USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG," USER_INPUT_EVENT_KEY:REMOTE");
								processUserInputIRKey(&poll_timer,dev_num);										
								break;

							case KEYBOARD:
								USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG," USER_INPUT_EVENT_KEY:KEYBOARD");
								break;
								
							case MOUSE:
								USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG," USER_INPUT_EVENT_KEY:MOUSE");
								break;
								
							case TOUCHPAD:
								USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_DEBUG_MSG," USER_INPUT_EVENT_KEY:MOUSE");
								break;
							default:
								break;
						}					
														
				}
				/*end of pollfds[dev_num].revents*/
			}
			
			/*end of for dev_num */
			
		}
		else if(retval==-1)
		{
			USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_ERROR,"POLL() returned failure, errno = %d ",errno);
			continue;			
		}
#if !defined(PASS_THROUGH_KEY_HANDLING)
		else 
		{
			if((keyEventPosted == FALSE) && shimHandlesMultiKey )
            		{
              	  /*for multikey on timeout because of multikey not pressed send the event here if
              		  is not already posted*/
               		 SendUserInputKeyToCORE();
               		 poll_timer = POLL_UNTIL_1000MS;
            		}
                /*move the !defined(PASS_THROUGH_KEY_HANDLING) check outside to here if shim multikey support is needed for
                projects with PASS_THROUGH_KEY_HANDLING */
                	else
                	{
				SendRepeatUserInputKeyToCORE();
				  /* Incase of a key down event, we set the polltimer to some specific duration.
			               If poll returns timed out, then it means that the key was not released. Based on this
			               information we can send the Key Repeat event to the core */
			                /* Incase of humax and zapper, we are waiting for 500+250ms and then sending
			               the repeat key. Further repeat key would be send for every 250ms */
				poll_timer=gRemote.keyRepeatTime;
				
                	}		

		}
#endif		
		
	
	}
    USERIO_DBG(FEATURE_USERIO_REST_ALL,LOG_FUNCTION_EXIT," ");
}


#endif
