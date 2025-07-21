/* ***************************************************************************
 *  Created on Aug 9, 2009
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  DVRLiteLiveToPVR
 *  File Name           :  USBPlugginTestCase3.java
 *  Author              :  Anoop Samar
 *
 *****************************************************************************/

package com.nds.droid.app.testcases.DVRLiteLiveToPVR;

import com.nds.core.ObjectNotCreatedException;
import com.nds.core.pluggable.device.BusType;
import com.nds.core.pluggable.device.DeviceException;
import com.nds.core.pluggable.device.DeviceFilter;
import com.nds.core.pluggable.device.DeviceList;
import com.nds.core.pluggable.device.DeviceManager;
import com.nds.core.pluggable.device.DeviceType;
import com.nds.core.pluggable.device.StorageDevice;
import com.nds.core.pluggable.device.StorageDeviceValidationListener;
import com.nds.core.pluggable.device.StorageDeviceValidationReport;
import com.nds.core.pluggable.device.StorageDeviceValidator;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*TC Description - User initiates the storage device validation */
public class USBPlugginTestCase3 extends TestCase {

	private TestCaseParam tcp = null;

	private StorageDevice storageDevice = null;

	private StorageDeviceValidationListenerImpl validationListener = new StorageDeviceValidationListenerImpl();

	private DeviceFilter filter = new DeviceFilter();

	private boolean testCasePassed = false;

	public boolean init(String Id, TestCaseParam param) {
		tcp = param;
		boolean ret = true;

		filter.setBusType(BusType.USB);
		filter.setDeviceType(DeviceType.MASS_STORAGE);
		DeviceList deviceList = null;
		try {
			deviceList = DeviceManager.getInstance().getDeviceList(filter);
		} catch (ObjectNotCreatedException e) {
			TestLog
					.debug(" [init()] Exception IllegalArgumentException thrown by addConnectionListener()");
			e.printStackTrace();
			ret = false;
		}
		TestLog.debug("Device List size is" + deviceList.size());

		if (deviceList.size() != 0) {
			storageDevice = (StorageDevice) deviceList.get(ParameterExtractor
					.getIntParamValue(tcp, "INDEX"));
			try {
				TestLog
						.debug(" Registering the storage device validation listener ");
				storageDevice.addValidationListener(validationListener);
			} catch (IllegalArgumentException e) {
				TestLog
						.debug(" [init()] Exception IllegalArgumentException thrown by addValidationListener()");
				e.printStackTrace();
				ret = false;
			}
		} else {
			TestLog.debug(" MASS_STORAGE device is not connected ");
			ret= false;
		}
		return ret;
	}

	public void execute() {
		try {
			StorageDeviceValidator validator = new StorageDeviceValidator(
					storageDevice);
			validator.initiateValidation();
			stall(10000);
		} catch (IllegalArgumentException e) {
			TestLog
					.debug(" [unInit()] Exception IllegalArgumentException thrown by StorageDeviceValidator()");
			e.printStackTrace();
			testCasePassed = false;
		} catch (DeviceException e) {
			TestLog
					.debug(" [unInit()] Exception DeviceException thrown by initiateValidation()");
			e.printStackTrace();
			testCasePassed = false;
		}
	}

	private class StorageDeviceValidationListenerImpl implements
			StorageDeviceValidationListener {
		public void notifyValidationReport(StorageDevice storageDev,
				StorageDeviceValidationReport validatonReport) {
			storageDevice = storageDev;
			TestLog.debug(" Got storage device validation notification ");
			if ((validatonReport.getValidationStatus() <= StorageDeviceValidationReport.FAIL)
					|| (validatonReport.getValidationStatus() >= StorageDeviceValidationReport.WHITE_LIST_PASS)) {
				TestLog.debug(" Storage device validation status is "
						+ validatonReport.getValidationStatus());
				testCasePassed = true;
			} else {
				TestLog.debug(" Storage device validation status is "
						+ validatonReport.getValidationStatus()
						+ "which is wrong");
				testCasePassed = false;
			}
		}
	}

	public void unInit() {

		try {
			TestLog
					.debug(" Deregistering the storage device validation listener ");
			storageDevice.removeValidationListener(validationListener);
		} catch (IllegalArgumentException e) {
			TestLog
					.debug(" [unInit()] Exception IllegalArgumentException thrown by removeValidationListener()");
			e.printStackTrace();
			testCasePassed = false;
		}
		if (testCasePassed == true) {
			TestLog.debug(" USBPlugginTestCase3 : PASSED ");
			setResult(PASS);
		} else {
			TestLog.debug(" USBPlugginTestCase3 : FAILED ");
			setResult(FAIL);
		}
	}
}
