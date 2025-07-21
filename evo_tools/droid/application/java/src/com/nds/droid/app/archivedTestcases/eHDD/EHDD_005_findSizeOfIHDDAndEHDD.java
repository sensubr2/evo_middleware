/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   MHC Droid
 *  Task/Module Name        :   com.nds.droid.app.testcases.eHDD
 *  File Name               :   EHDD_005_findSizeOfIHDDAndEHDD.java
 *  Author                  :   Ranjeet kumar
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.eHDD;

import com.nds.core.epg.system.DiskControlImpl;
import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.Device;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.core.pluggable.device.StorageDevice;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.DiskControl;
import com.nds.epg.system.DiskException;
import com.nds.epg.system.DiskPartitionType;
import com.nds.epg.system.DiskSpace;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.persistentstore.PersistentStoreManager;



/**
 * </strong> <Strong><h1>Test Suite to  find size of both extended hard disk and internal hard disk</h1></Strong>
 * 
 * <strong>Steps:</strong>
 * <p>
 * <ol>
 * <li><h1>Check TRUE value for the API eHDDSuite.getVal() from SUITE</h1>
 * get deviceList from API eHDDSuite.getDeviceList()
 * <li> get Device object from the device list using API deviceList.get(0) </li>
 * systemManager = SystemManager.getInstance()</li>
 * <li> Check BUS Information and BUS type are USB and MASS_STORAGE using API </li>
 * device.getBusInformation().getType() and device.getType()
 *	<li>get diskControl using diskControl = systemManager.getXTVDiskControl() <br>
 *<li>get storage device object using API storageDevice = (StorageDevice) device</li>
 *<li>check size of IHDD and EHDD </li>
 *
 *</ol>
 *</p>
 */

/*
 * Test Case Description:
 * [Steps]-
 * 1)find size of both extended hard disk and internal hard disk
 */
public class EHDD_005_findSizeOfIHDDAndEHDD extends TestCase {

	private DeviceList deviceList = null;
	private Device device = null;
	private StorageDevice storageDevice = null;
	private long sizeEHDD = 0;
	private long sizeIHDD = 0;
	private DiskControl diskControl = null;
	private boolean resultStatus;
	private SystemManager systemManager;

	private String className = "EHDD_005_findSizeOfIHDDAndEHDD";

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info(className+" Init() Start");
		
		if(eHDDSuite.getVal())
		{
			deviceList = eHDDSuite.getDeviceList();
			if ((deviceList != null) && (deviceList.size() >= 0)) {
				// getting device using get() API
				device = (Device) deviceList.get(0);

				if ((device.getBusInformation().getType() == BusType.USB)
						&& (device.getType() == DeviceType.MASS_STORAGE)) {
					
					TestLog.info(className+" init(): Device Attached Success ");
					
					
					storageDevice = (StorageDevice) device;

					// get size of extended Hard disk using getCapacity() API
					sizeEHDD = storageDevice.getCapacity();

					TestLog
							.info(className+" execute() : sizeEHDD is "
									+ sizeEHDD);
				}
			}

			try {
				// get SystemManager instance using getInstance() API
				systemManager = SystemManager.getInstance();
				diskControl = systemManager.getXTVDiskControl();
			} catch (PersistentStoreException ex) {
				// TODO Auto-generated catch block
				ex.printStackTrace();
			}
			TestLog
			.info(className+" execute() : sizeEHDD is after"
					+ sizeEHDD);
			try {
				// get DiskSpace object using getDiskSpace() API
				DiskSpace diskSpace = diskControl
						.getDiskSpace(DiskPartitionType.MASTER);

				// get size of internal Hard disk using getFullSize() API
				sizeIHDD = diskSpace.getFullSize();

				TestLog
						.info(className+" execute() : sizeIHDD is "
								+ sizeIHDD);
			} catch (IllegalArgumentException e) {
				TestLog.info("IllegalArgumentException in getDiskSpace() : "
						+ e.getMessage());
			} catch (DiskException e) {
				TestLog.info("DiskException in getDiskSpace() : "
						+ e.getExceptionId());
			}
			
		
			if ((sizeEHDD > 0) && (sizeIHDD > 0)) {
				resultStatus = true;
			} else {
				resultStatus = false;
			}

		}
		return true;
	}

	public void execute() {
		TestLog.info(className+" execute() start");
		}
		
	
	public void unInit() {
		TestLog.info("EHDD_005_findSizeOfIHDDAndEHDD unInit() start");
		device = null;
		diskControl = null;
		

		if (resultStatus) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

}
