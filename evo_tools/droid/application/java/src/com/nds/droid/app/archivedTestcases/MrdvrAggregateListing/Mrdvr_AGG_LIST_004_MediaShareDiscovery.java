package com.nds.droid.app.testcases.MrdvrAggregateListing;

import com.nds.core.dlna.DLNADevice;
import com.nds.core.dlna.DLNADeviceHandler;
import com.nds.core.dlna.DLNADeviceUpdateEvent;
import com.nds.core.dlna.DLNADeviceUpdateListener;
import com.nds.core.dlna.DLNAException;
import com.nds.core.dlna.DLNAManager;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

public class Mrdvr_AGG_LIST_004_MediaShareDiscovery extends TestCase implements DLNADeviceUpdateListener {

	private final int STALL_DEVICE_DISCOVERY = 2*60*1000;
		
	private DLNAManager dlnaManger = null;
	private DLNADeviceHandler dlnaDeviceHandler = null;
		
	private boolean isTestCasePassed = false;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[Mrdvr_AGG_LIST_004_MediaShareDiscovery][init()] Inside init()");
		
		TestLog.info("[Mrdvr_AGG_LIST_004_MediaShareDiscovery][init()] get dlna Manager");
		dlnaManger = DLNAManager.getInstance();

		TestLog.info("[Mrdvr_AGG_LIST_004_MediaShareDiscovery][init()] Get dlna Device Handler");
		dlnaDeviceHandler = dlnaManger.getDLNADeviceHandler(DLNADeviceHandler.DISCOVERY_DEVICE_TYPE_DMS);

		TestLog.info("[Mrdvr_AGG_LIST_004_MediaShareDiscovery][init()] Set device discovery filter");
		dlnaDeviceHandler.setDeviceDiscoveryFilter(DLNADeviceHandler.DISCOVERY_DEVICE_FILTER_MEDIASHARE);

		try {
			TestLog.info("[Mrdvr_AGG_LIST_004_MediaShareDiscovery][init()] Add device update listener");
			dlnaDeviceHandler.addDeviceUpdateListener(this);
			
			TestLog.info("[Mrdvr_AGG_LIST_004_MediaShareDiscovery][init()] Start device discovery");
			dlnaDeviceHandler.startDeviceDiscovery();
			
			TestLog.info("[Mrdvr_AGG_LIST_004_MediaShareDiscovery][init()] Wait for device discovery");
			stall(STALL_DEVICE_DISCOVERY);
			
		} catch (DLNAException e) {
			TestLog.info("[Mrdvr_AGG_LIST_004_MediaShareDiscovery][init()]  DLNAException : "+e.getExceptionId()+" : "+e.getMessage());
		}
		
		TestLog.info("[Mrdvr_AGG_LIST_004_MediaShareDiscovery][init()] Exit from init()");
		return true;
	}

	
	public void execute() {
		
		if(isTestCasePassed){
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}
	
	public void unInit() {
		
		try {
			
			if(dlnaDeviceHandler != null){
				TestLog.info("[Mrdvr_AGG_LIST_004_MediaShareDiscovery][unInit()] Stop device discovery");
				dlnaDeviceHandler.stopDeviceDiscovery();
			}
						
		} catch (DLNAException e) {
			TestLog.info("[Mrdvr_AGG_LIST_004_MediaShareDiscovery][unInit()] DLNAException: "+e.getMessage());
		}	
		
		dlnaManger = null;
		dlnaDeviceHandler = null;
		
		
	}

	
	public void deviceUpdateReceived(DLNADeviceUpdateEvent deviceUpdateEvent) {
		
		TestLog.info("[Mrdvr_AGG_LIST_004_MediaShareDiscovery][deviceUpdateReceived()] Inside deviceUpdateReceived()");

		DLNADevice dlnaDevice = null;
		boolean deviceGot = false;
	
		TestLog.info(" [Mrdvr_AGG_LIST_004_MediaShareDiscovery][deviceUpdateReceived()]  Id : " + deviceUpdateEvent.getId());
		
		if (deviceUpdateEvent.getId() == DLNADeviceUpdateEvent.COMPATIBLE_DEVICE_ADDED) {
	
			// deviceDiscoverySucess = true;
			if (deviceGot == false) {
		
				dlnaDevice = (DLNADevice) deviceUpdateEvent.getDevice();
				TestLog.info("[Mrdvr_AGG_LIST_004_MediaShareDiscovery][deviceUpdateReceived()] Devcie type " + dlnaDevice.getDeviceType());
				TestLog.info("[Mrdvr_AGG_LIST_004_MediaShareDiscovery][deviceUpdateReceived()] Device ID " + dlnaDevice.getDeviceID() + " Friendly name  "+ dlnaDevice.getFriendlyName());
		
				isTestCasePassed = true;
				
			}
		}

		TestLog.info("[Mrdvr_AGG_LIST_004_MediaShareDiscovery][deviceUpdateReceived()] Device got status "+deviceGot);
	}

}
