/* ***************************************************************************
 *	Copyright (c) 2009	: NDS Ltd.
 *
 *	P R O P R I E T A R Y		 C O N F I D E N T I A L
 *
 *	The copyright of this document is vested in NDS Ltd. without
 *	whose prior written permission its contents must not be published,adapted
 *	or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *	Project Name			:	NDS Core EPG Engine
 *	Task/Module Name		:	rf4ce
 *	File Name				:	UnPairDevice.java
 *	Author					:	Tomy Joseph
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.rf4ce;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.droid.DroidConfig;
import com.nds.core.rf4ce.RF4CEDeviceStatusListener;
import com.nds.core.rf4ce.RF4CEDeviceManager;
import com.nds.core.rf4ce.RF4CEDevice;
import com.nds.core.rf4ce.RF4CEDeviceStatusEvent;
import com.nds.core.rf4ce.RF4CEDeviceException;

/** Unpair the paired RF4CE device */

public class UnPairDevice extends TestCase implements RF4CEDeviceStatusListener {

	RF4CEDeviceManager rf4ceMgr = null;
	RF4CEDevice[] rf4ceDevice = null;
	boolean getDeviceStatus = false;
	boolean unPairDeviceStatus = false;
	boolean unPairDeviceStatusReceived = false;
	public void handleDeviceStatus(RF4CEDeviceStatusEvent event) {
		TestLog.debug("Inside handleDeviceStatus: status = "+ event.getStatus());
		if (event.getStatus() == RF4CEDeviceStatusEvent.RF4CE_DEVICE_STATUS_EVENT_TYPE_UNPAIRING_STATUS) {
			TestLog.debug("Inside handleDeviceStatus: UnPair Status = "+ event.getData());
			unPairDeviceStatusReceived = true;
		}
	}
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside init");
		rf4ceMgr = RF4CEDeviceManager.getInstance();
		return true;
	}

	public void execute() {
		try {
			rf4ceDevice = rf4ceMgr.getPairedDeviceList();
			getDeviceStatus = true;
			TestLog.debug("RF4CE size = "+rf4ceDevice.length);
			rf4ceMgr.addRF4CEDeviceStatusListener(this);
			/* Right now only one rf4ceDevice Pairing/Unpairing is supported. */
			rf4ceMgr.unPairDevice(rf4ceDevice[0]);
			unPairDeviceStatus = true;
			stall(2 * 1000);
		} catch (RF4CEDeviceException re) {
				TestLog.debug(" UnPairDevice RF4CEDeviceException, id = "+re.getExceptionID());
		} catch (Exception e) {
				TestLog.debug(" GetPairedDeviceList RF4CEDeviceException");
		}
	}
	
	public void unInit() {
		TestLog.debug("Inside unInit: getDeviceStatus = "+getDeviceStatus + "unPairDeviceStatus = "+unPairDeviceStatus + "unPairDeviceStatusReceived = "+unPairDeviceStatusReceived);
		if ((getDeviceStatus == true) && (unPairDeviceStatus == true) && (unPairDeviceStatusReceived == true)) { 
			TestLog.debug("UnPairDevice: SUCCESSFUL ");
			setResult(PASS);
		} else {
			TestLog.debug("UnPairDevice: FAILED!!!!!!!!! ");
			setResult(FAIL);
		}
		try {
			rf4ceMgr.removeRF4CEDeviceStatusListener(this);
		} catch (Exception e) {
			TestLog.debug("got General Exception:");
		}
		rf4ceMgr = null;
		rf4ceDevice = null;
	}
}
