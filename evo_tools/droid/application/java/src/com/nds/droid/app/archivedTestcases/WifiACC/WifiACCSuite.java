package com.nds.droid.app.testcases.WifiACC;

import java.util.StringTokenizer;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.core.pluggable.device.WifiDevice;
import com.nds.core.wifi.WifiAccessPoint;
import com.nds.core.wifi.WifiAccessPointInfo;
import com.nds.core.wifi.WifiConnectionInfo;
import com.nds.core.wifi.WifiException;
import com.nds.core.wifi.WifiManager;
import com.nds.core.wifi.WifiStatusEvent;
import com.nds.core.wifi.WifiStatusListener;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
//import com.nds.droid.framework.util.TestLog;

/* **********************************************************************************************************
 *  																										*
 * 1.Create a DeviceFilter.																					*
 * 																											*
 * 2.Set DeviceFilter with Device Type WIFI																	*
 * 																											*
 * 3.Get DeviceList form DeviceManager using Device Filter.													*
 * 					`																						*
 * 4.Check The WIFIDevice is on MotherBoard or USB.													 		*
 * 																											*
 * 5.Check The WIFIDevice is supporting MasterMode or not													*
 * 																											*
 * 6.If Supporting The WifiDevice is Access using WifiSuite Class.											*
 *  																										*
 ************************************************************************************************************/


public class WifiACCSuite extends Suite{

	public static final int WAITING_TIME_FOR_CLIENT = 10000;
	public static WifiManager wifiManager = WifiManager.getInstance();
	public static WifiDevice wifiDevice = null;
	private DeviceManager deviceManager = DeviceManager.getInstance();
	private DeviceFilter deviceFilter = null;
	private DeviceList deviceList = null;
	
	boolean isWifi = false;
	public static boolean isMasterMode = false;
	
	/**
	 * Method to initialize the WifiDevice using DeviceManager and WifiManager 
	 *
	 * @param param TestCaseParam
	 *           
	 */
	
	
	public void init(TestCaseParam param) {

		System.out.println("[WIFIACC_WifiACCSuite][init()] Enter into init()");
		
		//create devideFilter
		deviceFilter = new DeviceFilter();
		    
		try {
			    
			    //setting Device Filter in DeviceType WIFI
				deviceFilter.setDeviceType(DeviceType.WIFI);
			    
				//get DeviceList Which are Device Type WIFI
				deviceList = deviceManager.getDeviceList(deviceFilter);
				
				if(deviceList != null && deviceList.size() >0){
					
					for(int index = 0; index > deviceList.size(); index++){
						
						wifiDevice = (WifiDevice) deviceList.get(index);
						//check The Device is on board or USB
						if(wifiDevice.getBusInformation().getType() == BusType.USB){
							System.out.println("[WIFIACC_WifiACCSuite][init()] Found USB wifi");
							isWifi = false;
						}else{
							System.out.println("[WIFIACC_WifiACCSuite][init()] Found wifi on Motherboard");
							isWifi = true;
							break;
						}
						
					}
					
				}else{
					System.out.println("[WIFIACC_WifiACCSuite][init()] Wifi Devices are not found in STB");
					//TestLog.info("[WifiSuite] Wifi Devices not found");
					isWifi = false;
				}
				
		} catch (ObjectNotCreatedException e) {
			e.printStackTrace();
		}
		
		
		if(isWifi){
			
			//printing WifiDevice Information
			printInfo(wifiDevice);
			
			//checking The WifiDevice Supporting MasterMode or not
			if (wifiDevice.getOperatingMode() == wifiDevice.WIFI_OPERATING_MODE_MASTER) {
				
				System.out.println("[WIFIACC_WifiACCSuite][init()] wifiDevice is opreated in Master MOde");
				isMasterMode = true;
				
			} else{
				
				System.out.println("[WIFIACC_WifiACCSuite][init()] wifiDevice is not opreated in Managed MOde or Master Mode");
				isMasterMode = false;
			}
			
		}else{
			isMasterMode = false;
			System.out.println("[WIFIACC_WifiACCSuite][init()] it is USB wifiDevice");
		
		}
		
		System.out.println("[WIFIACC_WifiACCSuite][init()] Exit from init()");
		
		
	}

	/**
	 * 
	 * Method to uninitialized  the DeviceManager, WifiManager, WifiDevice, DeviceFilters
	 * 
	 */
	public void unInit() {
	
		System.out.println("[WIFIACC_WifiACCSuite][unInit()] Enter into unInit()");
		
		deviceManager = null;
		wifiManager = null;
		wifiDevice = null;
		deviceFilter = null;
		if(deviceList != null){
			deviceList.destroy();
		}
		
		deviceList = null;
		
		isWifi = false;
		isMasterMode = false;
		
		System.out.println("[WIFIACC_WifiACCSuite][unInit()] Enter into unInit()");
		deviceManager = null;
		wifiManager = null;
		wifiDevice = null;
		deviceFilter = null;
		if(deviceList != null){
			deviceList.destroy();
		}
		
		deviceList = null;
		
		isWifi = false;
		isMasterMode = false;
		
	}
	
	/**
	 * 
	 * Method to print information of WifiDevice 
	 * @param device
	 *            - {@link WifiDevice}
	 *
	 */
	
	public void printInfo(WifiDevice device){
		
		System.out.println("[WIFIACC_WifiACCSuite][printInfo()] Enter into unInit()");
		
		System.out.println("[WIFIACC_WifiACCSuite][printInfo()]Device Name: "+device.getWifiDeviceName());
		System.out.println("[WIFIACC_WifiACCSuite][printInfo()]Device Mac Adress: "+device.getDeviceMacAddress());
		System.out.println("[WIFIACC_WifiACCSuite][printInfo()]Feature: "+device.getFeatures());
		System.out.println("[WIFIACC_WifiACCSuite][printInfo()]Operating Mode: "+device.getOperatingMode());
		//System.out.println(""+device.getWpsConfigMethods());
		
		System.out.println("[WIFIACC_WifiACCSuite][printInfo()] Exit into unInit()");
		
		
		
	}
	
	/**
	 * 
	 * Method to configure WifiDevice to MasterMode  
	 * @param supportMasterMode
	 *            - boolean
	 *
	 * @return - boolean isConfigured&&isPowerModeOn
	 **/
	
	public static boolean configureWifiDevicetoMasterMode(boolean supportMasterMode){
		
		System.out.println("[WIFIACC_WifiACCSuite][configureWifiDevicetoMasterMode()] Enter into WifiACCSuite configureWifiDevicetoMasterMode() : "+supportMasterMode);
		
		boolean isPowerModeOn = true;
		boolean isConfigured = false;
		int powerMode = -1;
		
		//Checking is this Device support MasterMode or not
		if( supportMasterMode){
			
			//getting Power Mode of Device
			try {
				 powerMode = wifiManager.getPowerMode();
				 System.out.println("[WIFIACC_WifiACCSuite][configureWifiDevicetoMasterMode()] Wifi Device Current Power Mode is : "+powerMode);
			} catch (WifiException e) {
				if(e.getExceptionID() == WifiException.INVALID_POWER_MODE){
					System.out.println("Invalid Power Mode");
				}
			}
			
			//if it is in Power Mode OFF then set to Power Mode OFF
			if(powerMode == WifiManager.WIFI_POWER_MODE_OFF){
				isPowerModeOn = false; 
			}else{
				//setting power mode  "off" for Device
				try {
					wifiManager.setPowerMode(WifiManager.WIFI_POWER_MODE_OFF);
					isPowerModeOn = false;
					System.out.println("[WIFIACC_WifiACCSuite][configureWifiDevicetoMasterMode()] Wifi Device is set Power Mode OFF");
				} catch (IllegalArgumentException e1) {
					System.out.println("[WIFIACC_WifiACCSuite][configureWifiDevicetoMasterMode()] input Parameter for setPowerMode is invalid ");
				} catch (WifiException e1) {
					if(e1.getExceptionID() == WifiException.WIFI_DEVICE_NOT_CONFIGURED){
						System.out.println("[WIFIACC_WifiACCSuite][configureWifiDevicetoMasterMode()] Wifi Device Handler is invalid ");
					}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_POWER_STATE_SAME){
						System.out.println("[WIFIACC_WifiACCSuite][configureWifiDevicetoMasterMode()] Wifi Device Power Same State[WIFI_POWER_MODE_OFF] ");
					}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_SET_POWER_MODE_FAILED){
						System.out.println("[WIFIACC_WifiACCSuite][configureWifiDevicetoMasterMode()] Wifi Device set Power mode failed ");
					}
				}	
			}		
			
			if (!isPowerModeOn) {
				//configuring Device in MasterMode
				try {
					wifiManager.configureDevice(wifiDevice, wifiDevice.WIFI_OPERATING_MODE_MASTER, "NDS");
					isConfigured = true;
					System.out.println("[WIFIACC_WifiACCSuite][configureWifiDevicetoMasterMode()] Wifi Device is Configured");
				} catch (IllegalArgumentException e) {
					System.out.println("[WIFIACC_WifiACCSuite][configureWifiDevicetoMasterMode()] Wifi operating mode is invalid ");
				} catch (NullPointerException e) {
					System.out.println("[WIFIACC_WifiACCSuite][configureWifiDevicetoMasterMode()] Wifi Device is Null or Domain in null in Master Mode"+wifiDevice);
				} catch (WifiException e) {
					if(e.getExceptionID() == WifiException.WIFI_DEVICE_CONFIGURATION_FAILED){
						System.out.println("[WIFIACC_WifiACCSuite][configureWifiDevicetoMasterMode()] Wifi Device Configuration failed");
					}
				}
			}
			
			if(!isPowerModeOn){
				//setting power mode  "on" for Device
				try {
					wifiManager.setPowerMode(WifiManager.WIFI_POWER_MODE_ON);
					isPowerModeOn = true;
				} catch (IllegalArgumentException e1) {
					System.out.println("[WIFIACC_WifiACCSuite][configureWifiDevicetoMasterMode()] input Parameter for setPowerMode is invalid "+ e1.getMessage());
				} catch (WifiException e1) {
					if(e1.getExceptionID() == WifiException.WIFI_DEVICE_NOT_CONFIGURED){
						System.out.println("[WIFIACC_WifiACCSuite][configureWifiDevicetoMasterMode()] Wifi Device Handler is invalid "+ e1.getExceptionID()+":"+e1.getMessage());
					}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_POWER_STATE_SAME){
						System.out.println("[WIFIACC_WifiACCSuite][configureWifiDevicetoMasterMode()] Wifi Device Power Same State[WIFI_POWER_MODE_ON] "+ e1.getExceptionID()+":"+e1.getMessage());
					}else if(e1.getExceptionID() == WifiException.WIFI_DEVICE_SET_POWER_MODE_FAILED){
						System.out.println("[WIFIACC_WifiACCSuite][configureWifiDevicetoMasterMode()] Wifi Device set Power mode failed "+ e1.getExceptionID()+":"+e1.getMessage());
					}
				}
			}				
			
		}else {
			
			System.out.println("[WIFIACC_WifiACCSuite][configureWifiDevicetoMasterMode()] Wifi Device is not Support Master Mode");
			isConfigured = false;
			
		}
		
		System.out.println("[WIFIACC_WifiACCSuite][configureWifiDevicetoMasterMode()] Exit from WifiACCSuite configureWifiDevicetoMasterMode() : "+(isConfigured&&isPowerModeOn));
		
		return isConfigured&&isPowerModeOn;
	}
	
	
	/**
	 * 
	 * Method to convert String to int WifiDevice to MasterMode  
	 * @param s
	 *          - String
	 *
	 * @return - int i
	 **/
	public static  int convertStringtoInt(String s){
		
		System.out.println("[WIFIACC_WifiACCSuite][convertStringtoInt()] Enter into WifiACCSuite convertStringtoInt"+s);
		
		int i = 0;
		String s1,s2;
		  StringTokenizer st = new StringTokenizer(s,".");
		  System.out.println("String Count"+st.countTokens());
		  if(st.countTokens() == 2){
			   s1 = st.nextToken();
			  if(s1.equals("WifiDevice")){
				  s2 = st.nextToken();
				 if (s2.equals("WIFI_FEATURE_ACL")) {
					 	i = WifiDevice.WIFI_FEATURE_ACL;
				 	} else if (s2.equals("WIFI_FEATURE_DENIED_LIST")) {
				 		i = WifiDevice.WIFI_FEATURE_DENIED_LIST;                
				 	} else if(s2.equals("WIFI_FEATURE_ESTIMATED_CONNECT_TIME")){
				 		i = WifiDevice.WIFI_FEATURE_ESTIMATED_CONNECT_TIME;
				 	} else if (s2.equals("WIFI_FEATURE_ESTIMATED_SCAN_TIME")) {
				 		i = WifiDevice.WIFI_FEATURE_ESTIMATED_SCAN_TIME;
				 	} else if(s2.equals("WIFI_FEATURE_UUID_AVAILABLE")){
				 		i = WifiDevice.WIFI_FEATURE_UUID_AVAILABLE;
				 	} else if (s2.equals("WIFI_FREQUENCY_BAND_MASK_2_4GHZ")) {
				 		i = WifiDevice.WIFI_FREQUENCY_BAND_MASK_2_4GHZ;
				 	} else if(s2.equals("WIFI_FREQUENCY_BAND_MASK_5GHZ")){
				 		i = WifiDevice.WIFI_FREQUENCY_BAND_MASK_5GHZ;
				 	} else if (s2.equals("WIFI_OPERATING_MODE_MANAGED")) {
				 		i = WifiDevice.WIFI_OPERATING_MODE_MANAGED;
				 	} else if(s2.equals("WIFI_OPERATING_MODE_MASTER")){
				 		i = WifiDevice.WIFI_OPERATING_MODE_MASTER;
				 	} else if (s2.equals("WIFI_OPERATING_MODE_NONE")) {
				 		i = WifiDevice.WIFI_OPERATING_MODE_NONE;
				 	} else if(s2.equals("WIFI_WPS_CONFIG_DISPLAY")){
				 		i = WifiDevice.WIFI_WPS_CONFIG_DISPLAY;
				 	} else if (s2.equals("WIFI_WPS_CONFIG_KEYPAD")) {
				 		i = WifiDevice.WIFI_WPS_CONFIG_KEYPAD;
				 	} else if(s2.equals("WIFI_WPS_CONFIG_LABEL")){
				 		i = WifiDevice.WIFI_WPS_CONFIG_LABEL;
				 	} else if (s2.equals("WIFI_WPS_CONFIG_NOT_SUPPORTED")) {
				 		i = WifiDevice.WIFI_WPS_CONFIG_NOT_SUPPORTED;
				 	} else if(s2.equals("WIFI_WPS_CONFIG_PUSH_BUTTON")){
				 		i = WifiDevice.WIFI_WPS_CONFIG_PUSH_BUTTON;
				 	}

			    				 
			  } else if(s1.equals("WifiConnectionInfo")){
				  s2 = st.nextToken();
				  if (s2.equals("WIFI_ENCRYPTION_NONE")) {
					 	i = WifiConnectionInfo.WIFI_ENCRYPTION_NONE;
				 	} else if (s2.equals("WIFI_ENCRYPTION_UNDEF")) {
				 		i = WifiConnectionInfo.WIFI_ENCRYPTION_UNDEF;                
				 	} else if(s2.equals("WIFI_ENCRYPTION_UNSUPPORTED")){
				 		i = WifiConnectionInfo.WIFI_ENCRYPTION_UNSUPPORTED;
				 	} else if (s2.equals("WIFI_ENCRYPTION_WEP128")) {
				 		i = WifiConnectionInfo.WIFI_ENCRYPTION_WEP128;
				 	} else if(s2.equals("WIFI_ENCRYPTION_WEP64")){
				 		i = WifiConnectionInfo.WIFI_ENCRYPTION_WEP64;
				 	} else if (s2.equals("WIFI_ENCRYPTION_WPA")) {
				 		i = WifiConnectionInfo.WIFI_ENCRYPTION_WPA;
				 	} else if(s2.equals("WIFI_ENCRYPTION_WPA2")){
				 		i = WifiConnectionInfo.WIFI_ENCRYPTION_WPA2;
				 	} else if (s2.equals("WIFI_WEP128_KEY_LENGTH")) {
				 		i = WifiConnectionInfo.WIFI_WEP128_KEY_LENGTH;
				 	} else if(s2.equals("WIFI_WEP64_KEY_LENGTH")){
				 		i = WifiConnectionInfo.WIFI_WEP64_KEY_LENGTH;
				 	} else if (s2.equals("WIFI_WEP_AUTH_ALG_NONE")) {
				 		i = WifiConnectionInfo.WIFI_WEP_AUTH_ALG_NONE;
				 	} else if(s2.equals("WIFI_WEP_AUTH_ALG_OPEN")){
				 		i = WifiConnectionInfo.WIFI_WEP_AUTH_ALG_OPEN;
				 	} else if (s2.equals("WIFI_WEP_AUTH_ALG_SHARED_KEY")) {
				 		i = WifiConnectionInfo.WIFI_WEP_AUTH_ALG_SHARED_KEY;
				 	} else if(s2.equals("WIFI_WPA_AND_WPA2_ASCII_KEY_MAX_LENGTH")){
				 		i = WifiConnectionInfo.WIFI_WPA_AND_WPA2_ASCII_KEY_MAX_LENGTH;
				 	} else if (s2.equals("WIFI_WPA_AND_WPA2_ASCII_KEY_MIN_LENGTH")) {
				 		i = WifiConnectionInfo.WIFI_WPA_AND_WPA2_ASCII_KEY_MIN_LENGTH;
				 	}
				  
			  }else if(s1.equals("WifiAccessPoint")){
				  s2 = st.nextToken();
				 if(s2.equals("")){
					 i = WifiAccessPoint.WIFI_ACCESS_POINT_NAME_MAX_LENGTH;
				 }
				  
			  }else if(s1.equals("WifiAccessPointInfo")){
				  	 s2 = st.nextToken();
					 if(s2.equals("MAX_ENCRYPTIONS_SUPPORTED_BY_AP")){
						i = WifiAccessPointInfo.MAX_ENCRYPTIONS_SUPPORTED_BY_AP; 
					 }else if(s2.equals("WIFI_STANDARD_802_11_A")){
						i = WifiAccessPointInfo.WIFI_STANDARD_802_11_A; 
					 }else if(s2.equals("WIFI_STANDARD_802_11_B")){
						i = WifiAccessPointInfo.WIFI_STANDARD_802_11_B; 
					 }else if(s2.equals("WIFI_STANDARD_802_11_G")){
						i = WifiAccessPointInfo.WIFI_STANDARD_802_11_G;
					 }else if(s2.equals("WIFI_STANDARD_802_11_N")){
						i = WifiAccessPointInfo.WIFI_STANDARD_802_11_N;
					 }
					  
				  }
			  
		  }
		  
		System.out.println("[WIFIACC_WifiACCSuite][convertStringtoInt()] Exit from WifiACCSuite convertStringtoInt : "+ i);
		return i;

	}
	
	/**
	 * 
	 * Method to convert String to Hexdecimal byte array  
	 * @param str
	 *            - String
	 *
	 * @return - byte[] bytes
	 **/
	public static byte[] hex2Byte(String str)
    {
	   
	   System.out.println("[WIFIACC_WifiACCSuite][hex2Byte()] Enter into WifiACCSuite hex2Byte"+str);
       byte[] bytes = new byte[str.length() / 2];
       for (int i = 0; i < bytes.length; i++)
       {
          bytes[i] = (byte) Integer.parseInt(str.substring(2 * i, 2 * i + 2), 16);
       }
       
       System.out.println("[WIFIACC_WifiACCSuite][hex2Byte()] Exit from WifiACCSuite hex2Byte"+bytes);
       return bytes;
    }
	
	/**
	 * 
	 * Method to convert String to byte array  
	 * @param str
	 *            - String
	 *
	 * @return - byte[] bytes
	 **/
	public static byte[] straing2Byte(String str)
    {
		
	   System.out.println("[WIFIACC_WifiACCSuite][straing2Byte()] Enter into WifiACCSuite straing2Byte"+str);
       byte[] bytes = new byte[str.length() / 2];
       for (int i = 0; i < bytes.length; i++)
       {
          bytes[i] = (byte) Integer.parseInt(str.substring(2 * i, 2 * i + 2));
       }
       
       System.out.println("[WIFIACC_WifiACCSuite][straing2Byte()] Exit from WifiACCSuite straing2Byte"+bytes);
       return bytes;
    }

}
