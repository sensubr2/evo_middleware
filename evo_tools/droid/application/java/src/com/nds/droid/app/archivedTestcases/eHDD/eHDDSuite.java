package com.nds.droid.app.testcases.eHDD;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceConnectionListener;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.PVRException;
import com.nds.epg.system.SystemManager;

/**
 * <Strong><h1>prerequisites :: Connect the HDD when it prompts on Screen</h1>
 * </strong> <Strong><h1>Test Suite to get the device list using filter for
 * USB2.0 and Mass Storage</h1></Strong>
 * 
 * <strong>Steps:</strong>
 * <p>
 * <ol>
 * <li>create systemManager instance <br>
 * systemManager = SystemManager.getInstance()</li>
 * 
 * <li>Enable PVRMODE using API systemManager.enablePVRMode()</li>
 * 
 * <li>create deviceManager instance <br>
 * deviceManager = DeviceManager.getInstance()</li>
 * 
 * <li>create filter instance <br>
 * filter = new DeviceFilter()</li>
 * 
 * <li>set filter to usb2.0 and mass storage using API
 * filter.setBusType(BusType.USB);
 * filter.setDeviceType(DeviceType.MASS_STORAGE);</li>
 * 
 * <li>register connection listener using API <br>
 * deviceManager.addConnectionListener(this) wait for notification</li>
 * 
 * <Strong><li>Getting deviceList in call back in deviceStatusChanged using API
 * deviceManager.getDeviceList(filter)</li></Strong>
 * 
 * <li>Getting Device from deviceList using API device = (Device)
 * deviceList.get(0)</li>
 * 
 * <li>if device bus type USB and device type is MASS-STORAGE set boolean Val
 * true</li>
 * 
 * <br>
 * 
 *</ol>
 *</p>
 * 
 */
public class eHDDSuite extends Suite implements DeviceConnectionListener{

	private SystemManager systemManager = null;
	private DeviceManager deviceManager = null;
	private static DeviceList deviceList = null;
	private DeviceFilter filter = null;
	private static boolean val = false;
	public static final int BUS_TYPE = -1;
	public static final int DEVICE_TYPE_1 = -2;
	public static final int DEVICE_TYPE_2 = 5;
	public static final int STALL_ZERO = 0;
	public static final int STALL_TIME_MIN = 10000;
	public static final int STALL_TIME = 20000;
	public static final int STALL_TIME_MAX = 30000;
	public static final int HDD_MIN_SIZE = 300;
	public static final int DEVICE_TYPE_UNKNOWN = -1;
	
	
	
	public void init(TestCaseParam param) {
		TestLog.info("Enabling PVRR in eHDD Suite");

		// get SystemManager instance using getInstance() API
		systemManager = SystemManager.getInstance();
		try {
			systemManager.enablePVRMode();
		} catch (PVRException e) {
			e.printStackTrace();
		}
		deviceManager = DeviceManager.getInstance();
		filter = new DeviceFilter();

		 //* setting Bus Type as USB and Device Type as MASS_STORAGE in filter  object.
		
		filter.setBusType(BusType.USB);
		filter.setDeviceType(DeviceType.MASS_STORAGE);
		deviceManager.addConnectionListener(this);
		// Need to Attach the HDD
		showMessage("Please Reattach Extended Hard Disk ... Waiting for 30 Sec");
		stall(STALL_TIME_MAX);

	}
	
	public void deviceStatusChanged(Device device, int deviceStatus) {
		try {
			// getting device list using getDeviceList()API
			TestLog
			.info("Suite execute() : deviceStatus  is "	+ deviceStatus);
			deviceList = deviceManager.getDeviceList(filter);
		} catch (ObjectNotCreatedException e) {
			TestLog.info("ObjectNotCreatedException in getDeviceList() : "
					+ e.getExceptionID());
		}

		TestLog
				.info("Suite execute() : Device list size is "
						+ deviceList.size());

		if ((deviceList != null) && (deviceList.size() >= 0)) {
			TestLog
			.info("Suite execute() : Device list size is "
					+ deviceList.size());
			eHDDSuite.setDeviceList(deviceList);
			// getting device using get() API
			device = (Device) deviceList.get(0);

			if ((device.getBusInformation().getType() == BusType.USB)
					&& (device.getType() == DeviceType.MASS_STORAGE)) {
				
				eHDDSuite.setVal(true);
				stall(STALL_ZERO);
				
			}
			
		}
		
	}
	

	public static DeviceList getDeviceList() {
		return deviceList;
	}
	public static void setDeviceList(DeviceList deviceList) {
		eHDDSuite.deviceList = deviceList;
	}
	public static void setVal(boolean val) {
		eHDDSuite.val = val;
	}
	public static boolean getVal() {
		return val;
	}
	
	
		public void unInit() {
			// TODO Auto-generated method stub
			
		}
	}
