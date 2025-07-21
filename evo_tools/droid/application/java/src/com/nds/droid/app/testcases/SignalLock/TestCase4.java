/* ***************************************************************************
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
 *  Task/Module Name    :  Signal Lock
 *  File Name           :  TestCase4.java
 *  Author              :  tusharp
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.SignalLock;

import java.util.NoSuchElementException;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.DVBDeliveryDescriptor;
import com.nds.epg.system.transportstream.SatelliteDeliveryDescriptor;
import com.nds.epg.system.transportstream.SignalLockStatusListener;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamList;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.TunerStatus;

/**
 *
 * @author tusharp
 *
 */

public class TestCase4 extends TestCase {


	private static final int orbitalPosition 	= 0x00;
	private static final int polarisationType 	= 0x01;
	private static final int westeastFlag	 	= 0x0;
	private int transportStreamIndex 			= 0;

	TransportStreamManager tpStreamMgr 			= null;
	TransportStream tpStream 					= null;
	TransportStreamList tpStreamList 			= null;

	DVBDeliveryDescriptor dvbDelDesc 			= null;
	SatelliteDeliveryDescriptor satDelDesc 		= null;

	SignalLockListener sigLockLis 				= null;

	public boolean init(String SequenceId, TestCaseParam tcp) {
	TestLog.fwLog("Entering TestCase4: init ");
	return true;
    }

	public void execute() {
		try {
			tpStreamMgr = TransportStreamManager.getInstance();
			transportStreamIndex = tpStreamMgr.getDefaultTransportStreamIndex(TransportStreamManager.TUNER_1);
			tpStreamList = tpStreamMgr.getTransportStreamList();
			tpStreamList.setCurrentIndex(transportStreamIndex);
			tpStream = (TransportStream) tpStreamList.getCurrentElement();
			dvbDelDesc = tpStream.getDeliveryDescriptor();

			if(dvbDelDesc instanceof SatelliteDeliveryDescriptor) {
				TestLog.debug("Satellite Delivery Descriptor >>");
				satDelDesc = (SatelliteDeliveryDescriptor) dvbDelDesc;
				satDelDesc.setOrbitalPosition(orbitalPosition);
				satDelDesc.setPolarisation(polarisationType);
				satDelDesc.setWestEastFlag(westeastFlag);

				tpStream.setDeliveryDescriptor(satDelDesc);
			}

			tpStreamMgr.commit(transportStreamIndex, tpStream);
			TestLog.debug("tpStream Comit");


			tpStreamMgr.setDefaultTransportStream(TransportStreamManager.TUNER_1, transportStreamIndex, tpStream);
			TestLog.debug("Tuner_1 setDefault");

			tpStreamMgr.registerSignalListener(TransportStreamManager.TUNER_1, sigLockLis = new SignalLockListener());

			tpStreamMgr.selectTransportStream(TransportStreamManager.TUNER_1, tpStream);
			TestLog.debug("Tune To TransportStream");

			stall(10000);

		} catch (IndexOutOfBoundsException e) {
			TestLog.debug("ERR: Index Out Of Bounds : "+e.getMessage());
		} catch (NoSuchElementException e) {
			TestLog.debug("ERR: No Such Element : "+e.getMessage());
		} catch (PersistentStoreException e) {
			TestLog.debug("ERR: Persistent Store Error: "+e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.debug("ERR: Invalid Parameter : "+e.getMessage());
		} catch (TransportStreamException e) {
			TestLog.debug("ERR: Signal Select Unsuccessful: "+e.getMessage());
		}
	}

	public class SignalLockListener implements SignalLockStatusListener {

		public void signalLockStatus(int tunerID, int lockStatus) {
			TestLog.debug("Got Signal Lock Status call back for the Tuner ID: "+tunerID);

			if (lockStatus == TunerStatus.NOT_LOCKED) {
				TestLog.debug("Signal is Not locked");
				setResult(FAIL);
			} else if (lockStatus == TunerStatus.LOCKED) {
				TestLog.debug("Signal is Locked");
				setResult(PASS);
			} else {
				TestLog.debug("No Signal !!!");
			}
		}
	}

	public void unInit() {
		TestLog.fwLog("Entering TestCase4: unInit");
		try {
			tpStreamMgr.deRegisterSignalListener(TransportStreamManager.TUNER_1, sigLockLis);
		} catch (InvalidParameterException e) {
			e.printStackTrace();
		}

		tpStreamMgr 	 = null;
		tpStream 		 = null;
		tpStreamList 	 = null;

		dvbDelDesc 		 = null;
		satDelDesc 		 = null;

		sigLockLis 		 = null;
	}
}

