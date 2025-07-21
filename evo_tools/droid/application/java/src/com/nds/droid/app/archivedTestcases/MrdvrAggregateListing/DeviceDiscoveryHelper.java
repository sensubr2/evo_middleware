package com.nds.droid.app.testcases.MrdvrAggregateListing;

import java.util.Hashtable;

import com.nds.core.dlna.DLNADevice;
import com.nds.core.dlna.DLNADeviceDiscoveryFilter;
import com.nds.core.dlna.DLNADeviceHandler;
import com.nds.core.dlna.DLNADeviceList;
import com.nds.core.dlna.DLNAException;
import com.nds.core.dlna.DLNAManager;
import com.nds.core.dlna.DeviceDiscoveryStatus;
import com.nds.core.dlna.DeviceDiscoveryStatusListener;
import com.nds.droid.framework.util.TestLog;

public class DeviceDiscoveryHelper  implements DeviceDiscoveryStatusListener {

	private Hashtable deviceList = null;
	private DLNADeviceHandler dlnaDeviceHandler;
	private boolean isResultsReady = false;
	
	
	public void startDeviceDiscovery(DLNADeviceHandler handler) {
		
		TestLog.info("[DeviceDiscoveryHelper][startDeviceDiscovery()] Inside startDeviceDiscovery()");
		
		if( handler != null){
			
			handler.addDeviceDiscoveryStatusListener(this);
			
			try {
				
				handler.startDeviceDiscovery();
				
			} catch (DLNAException e) {
				TestLog.info("[DeviceDiscoveryHelper][startDeviceDiscovery()] DLNAException : "+ e.getExceptionId());
			}
			
		}
		
		TestLog.info("[DeviceDiscoveryHelper][startDeviceDiscovery()] Exit from startDeviceDiscovery()");

	}

	public DLNADeviceHandler getDeviceHandler(){
		TestLog.info("[DeviceDiscoveryHelper][getDeviceHandler()] Inside getDeviceHandler()");
		DLNADeviceHandler deviceHandler = null;
		
		DLNAManager dlnaManger = DLNAManager.getInstance();
		
		DLNADeviceDiscoveryFilter deviceDiscoveryFilter = new DLNADeviceDiscoveryFilter();
		deviceDiscoveryFilter.setDeviceType(DLNADeviceDiscoveryFilter.DISCOVERY_DEVICE_TYPE_DMS);
		deviceDiscoveryFilter.setFilterType(DLNADeviceDiscoveryFilter.DISCOVERY_DEVICE_FILTER_MRDVR);
		
		deviceHandler = dlnaManger.createDLNADeviceHandler(deviceDiscoveryFilter);
		
		TestLog.info("[DeviceDiscoveryHelper][getDeviceHandler()] Exit from getDeviceHandler()");
		
		dlnaDeviceHandler = deviceHandler;
		
		return deviceHandler;
	}
	
	public void destoyDeviceDiscovery(DLNADeviceHandler dlnaDeviceHandler){
		
		if(dlnaDeviceHandler != null){
			try {
				dlnaDeviceHandler.stopDeviceDiscovery();
			} catch (DLNAException e) {
				TestLog.info("[DeviceDiscoveryHelper][destoyDeviceDiscovery()] DLNAException : "+e.getExceptionId());
			}
		}
	}
	
	public Hashtable getDeviceList(){
		Hashtable list = null;
		
		if( (deviceList != null) && (deviceList.size() > 0)){
			list = deviceList;
		}
		
		return list;
		
	}
	
	public boolean isResultsReady(){
		TestLog.info("[DeviceDiscoveryHelper][isResultsReady()] I am in is Ready : "+isResultsReady);
		try {
			TestLog.info("List Size : "+dlnaDeviceHandler.getDeviceList().size());
		} catch (DLNAException e) {
			TestLog.info(" DLNAException : "+e.getExceptionId());
		}
		
		if(isResultsReady){
			TestLog.info("[DeviceDiscoveryHelper][isResultsReady()] Destroying Device Discovery");
			//destoyDeviceDiscovery(dlnaDeviceHandler);
		}
		
		return isResultsReady;
	}

	/*
	 * (non-Javadoc)
	 * 
	 * @see
	 * com.nds.core.dlna.DLNADeviceUpdateListener#deviceDiscoveryStatusReceived(com.nds
	 * .core.dlna.DeviceDiscoveryStatus)
	 */

	public void deviceDiscoveryStatusReceived(DeviceDiscoveryStatus deviceDiscoveryStatus) {
		
		TestLog.info(" [DeviceDiscoveryHelper][deviceDiscoveryStatusReceived()] Status: "+ deviceDiscoveryStatus.getDiscoveryStatus());
		
		DLNADevice dlnaDevice = null; 
		DLNADeviceList dlnaDeviceList = null;
		deviceList = new Hashtable();
		
		if (deviceDiscoveryStatus.getDiscoveryStatus() == DeviceDiscoveryStatus.DEVICE_DISCOVERY_STATUS_DISCOVERY_COMPLETED) {
				
			
			try {
				
				dlnaDeviceList = dlnaDeviceHandler.getDeviceList();
				TestLog.info("[DeviceDiscoveryHelper][deviceDiscoveryStatusReceived()] DLNA Device list is  " + dlnaDeviceList.size());
			} catch (DLNAException e) {
				TestLog.info("[DeviceDiscoveryHelper][deviceDiscoveryStatusReceived()] DLNAException while getting device dlist  " +e.getExceptionId() );
			}
			TestLog.info("DLNA Device list is  " + dlnaDeviceList.size());
			if (dlnaDeviceList != null && dlnaDeviceList.size() > 0) {
				isResultsReady = true;
				for (int i = 0; i < dlnaDeviceList.size(); i++) {
					
					dlnaDevice = (DLNADevice) dlnaDeviceList.get(i);

					deviceList.put(dlnaDevice.getUDN(), dlnaDevice.getFriendlyName());
										
					TestLog.info("[DeviceDiscoveryHelper][deviceDiscoveryStatusReceived()] Devcie type "+dlnaDevice.getDeviceType()  + " UDN: " + dlnaDevice.getUDN()
							+ " Friendly name:  " + dlnaDevice.getFriendlyName());
			
				}
			} else {
				isResultsReady =false;
			}
	
		}

	}

	public static String getDeviceFriendlyName(Hashtable dev_List, String udnValue){
		
		String friendlyName = null;
		
		if((dev_List != null) && (udnValue != null) && (dev_List.size() > 0)){
			
			friendlyName = (String) dev_List.get(udnValue);
			
		}
		
		return friendlyName;
	}
}