/*****************************************************************************
 *  
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 PDLLite         
 * 	 Task/Module Name 	:	 PDL
 * 	 File Name			:	 PDLLiteSuite.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 March 13, 2015           
 *****************************************************************************/
package com.nds.droid.app.testcases.PDLLite;

import java.io.IOException;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceException;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceMode;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.core.pluggable.device.StorageDevice;
import com.nds.core.pluggable.device.StorageDeviceStatus;
import com.nds.core.pluggable.device.StorageDeviceStatusListener;
import com.nds.core.pluggable.device.StorageDeviceValidationListener;
import com.nds.core.pluggable.device.StorageDeviceValidationReport;
import com.nds.core.pluggable.device.StorageDeviceValidator;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
import com.nds.epg.system.SystemStateChangeListener;

/*
 * In this suite file, pre-requisites operations are done for PDLLite box as mentioned in below steps
 * 1) read droid.cfg file which is specific to project
 * 2) wait till PDLLite box is ready for PVR mode
 */
public class PDLLiteSuite extends Suite implements SystemStateChangeListener, StorageDeviceStatusListener, StorageDeviceValidationListener{
	
	private String SN = "PDLLiteSuite, ";
	
	public static int normalChNum1 = 0;
	public static int normalChNum2 = 0;
	public static int normalChNum3 = 0;
	
	public static boolean pvrModeReady = false;
	
	public void init(TestCaseParam param) {
		TestLog.info(SN + "init, start");
		
		/* read project specific cfg params from droid.cfg file */
		readDroidCfgParam();
		
		/* check PVR_MODE setup */
		setupExternalPvr();

		stall(PDLLiteConstantFields.WAIT_TIME_60_SEC);
		TestLog.info(SN + "init, end");
	}

	
	public void unInit() {
		TestLog.info(SN + "unInit, start");		
		TestLog.info(SN + "unInit, end");
	}
	
	private void readDroidCfgParam(){
		TestLog.info(SN + "readDroidCfgParam, start");
		DroidConfig droidCfg = new DroidConfig();
		
		try {
			droidCfg.openDroidCfgFile();
						
			normalChNum1 = droidCfg.getInteger("REMINDER", "NORMAL_CH1");
			TestLog.info(SN + "init, normalChNum1 = " + normalChNum1);
			normalChNum2 = droidCfg.getInteger("REMINDER", "NORMAL_CH2");
			TestLog.info(SN + "init, normalChNum2 = " + normalChNum2);
			normalChNum3 = droidCfg.getInteger("REMINDER", "NORMAL_CH3");
			TestLog.info(SN + "init, normalChNum3 = " + normalChNum3);
			
			droidCfg.closeFile();
		} catch (IOException e) {
			TestLog.info(SN + "init, IOException");
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			TestLog.info(SN + "init, InvalidParameterException");
			e.printStackTrace();
		}
		
		TestLog.info(SN + "readDroidCfgParam, end");
	}
	
	private void setupExternalPvr() {
		DeviceFilter filter = null;
		DeviceList deviceList = null;
		Device device;
		StorageDevice storageDevice;
		
		TestLog.info(SN + "setupExternalPvr start");		
		
		filter = new DeviceFilter();
		filter.setBusType(BusType.USB);
		filter.setDeviceType(DeviceType.MASS_STORAGE);

		try {
			/*
			 * registering for System State Change using
			 * registerSystemStateChangeListener() API
			 */
			SystemManager.getInstance().registerSystemStateChangeListener(this);
			deviceList = DeviceManager.getInstance().getDeviceList(filter);
			TestLog.info(SN + "deviceList.size: " + deviceList.size());			
			TestLog.info(SN + "getSystemState: "
					+ SystemManager.getInstance().getSystemState());
			
		} catch (IllegalArgumentException e) {
			TestLog.info(SN + "IllegalArgumentException in registerSystemStateChangeListener() "
					+ e.getMessage());
		} catch (ObjectNotCreatedException e) {
			TestLog.info(SN + "ObjectNotCreatedException in getDeviceList() "
					+ e.getMessage());
		}

		if(deviceList.size() != 0) {
			device = (Device) deviceList.get(0);
	
			TestLog.info(SN + "Device Name: " + device.getName() + ", Device Type:"
					+ device.getType());	
	
			if ((device.getBusInformation().getType() == BusType.USB)
					&& (device.getType() == DeviceType.MASS_STORAGE)) {
	
				storageDevice = (StorageDevice) device;
	
				/*
				 * Register to listen storage device validation notification using
				 * addValidationListener()API and addStatusListener API
				 */			
				try {
					storageDevice.addValidationListener(this);	
					storageDevice.addStatusListener(this);					
				} catch (IllegalArgumentException e) {
					TestLog.info(SN + "IllegalArgumentException in addValidationListener()"
							+ e.getMessage());
				}
	
				StorageDeviceValidator deviceValidator = new StorageDeviceValidator(
						storageDevice);
	
				/*
				 * initiate the device validation process using initiateValidation()
				 * API
				 */
				try {
					TestLog.info(SN + "StreamState Suite : Initaiting Device Validation");	
					deviceValidator.initiateValidation();
					
				} catch (DeviceException e) {
					TestLog.info(SN + "DeviceException in initiateValidation()"
							+ e.getExceptionID());
				}
			}
		}else{
			TestLog.info(SN + "deviceList.size() is zero");
		}			
		
		TestLog.info(SN + "setupExternalPvr end");
	}

	public void storageDeviceStatusChanged(StorageDevice storageDevice,
			int storageDeviceStatus) {
		
		TestLog.info(SN + "storageDeviceStatusChanged start");
		TestLog.info(SN + "storageDeviceStatusChanged : storageDeviceStatus: "
				+ storageDeviceStatus);

		switch (storageDeviceStatus) {

			case StorageDeviceStatus.STORAGE_DEVICE_ACTIVATED:	
				TestLog.info(SN + "STORAGE_DEVICE_ACTIVATED");				
				break;
	
			case StorageDeviceStatus.STORAGE_DEVICE_MOUNTING_SUCCESS:	
				TestLog.info(SN + "STORAGE_DEVICE_MOUNTING_SUCCESS");				
				break;
				
			case StorageDeviceStatus.STORAGE_DEVICE_FORMAT_SUCCESS:	
				TestLog.info(SN + "STORAGE_DEVICE_FORMAT_SUCCESS");
				break;
	
			default:
				TestLog.info(SN + "storageDeviceStatusChanged default case");
				break;
		}		
		
		TestLog.info(SN + "storageDeviceStatusChanged end");
	}

	public void notifySystemStateChanged(int state) {
		TestLog.info(SN + "notifySystemStateChange start");
		
		if (state == SystemState.PVR_MODE) {
			TestLog.info(SN + "notifySystemStateChanged state is PVR_MODE and PVR_MODE ready");
			pvrModeReady = true;	
		} else {
			TestLog.info(SN + "notifySystemStateChanged state is not PVR_MODE");
			//stall(PDLLiteConstantFields.WAIT_TIME_60_SEC);
		}
		
		TestLog.info(SN + "notifySystemStateChange end");		
	}
	
	public void notifyValidationReport(StorageDevice storageDevice,
			StorageDeviceValidationReport storageDeviceValidationReport) {
		TestLog.info(SN + "notifyValidationReport start");
		
		try {
			/*
			 * setting device mode as XTV in storageDevice object using
			 * setMode() API
			 */
			TestLog.info(SN + "notifyValidationReport setMode called to set device mode as PVR");
			storageDevice.setMode(DeviceMode.XTV, true);
			
		} catch (IllegalArgumentException e) {
			TestLog.info(SN + "IllegalArgumentException in setMode() "
					+ e.getMessage());
		} catch (DeviceException e) {
			TestLog.info(SN + "DeviceException in setMode() " + e.getExceptionID());
		}
		
		TestLog.info(SN + "notifyValidationReport end");
	}

}