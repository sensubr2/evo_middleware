/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name	:  Signal Lock
 *  File Name           	:  TestCase2.java
 *  Author              	:  tusharp
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.SignalLock;

import java.util.NoSuchElementException;

import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.transportstream.TunerStatus;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamList;
import com.nds.epg.system.transportstream.DVBDeliveryDescriptor;
import com.nds.epg.system.transportstream.CableDeliveryDescriptor;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.SignalLockStatusListener;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.SatelliteDeliveryDescriptor;

/**
 *
 * @author tusharp
 *
 */

public class TestCase2 extends TestCase {

	private int				transportStreamIndex	= 0;
	private byte				tranportStreamType		= -1;

	TransportStreamManager	tpStreamMgr			= null;
	TransportStream			tpStream				= null;
	TransportStreamList		tpStreamList				= null;

	DVBDeliveryDescriptor		dvbDelDesc				= null;
	SatelliteDeliveryDescriptor	satDelDesc				= null;
	CableDeliveryDescriptor	cableDelDesc			= null;

	SignalLockListener			sigLockLis				= null;

	public boolean init(String SequenceId, TestCaseParam tcp) {
		
	TestLog.fwLog("Entering TestCase2: init ");
	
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
			
			tranportStreamType = tpStream.getTransportStreamType();

			if(tranportStreamType == TransportStream.TS_TYPE_SATELLITE)
			{
				TestLog.debug("Satellite Delivery Descriptor >>");
				
				satDelDesc = (SatelliteDeliveryDescriptor) dvbDelDesc;

				tpStream.setDeliveryDescriptor(satDelDesc);
			}
			else if(tranportStreamType == TransportStream.TS_TYPE_CABLE)
			{
				TestLog.debug("Cable Delivery Descriptor >>");
				
				cableDelDesc = (CableDeliveryDescriptor) dvbDelDesc;

				tpStream.setDeliveryDescriptor(cableDelDesc);
			}

			tpStreamMgr.registerSignalListener(TransportStreamManager.TUNER_1, sigLockLis = new SignalLockListener());

			tpStreamMgr.selectTransportStream(TransportStreamManager.TUNER_1, tpStream);
			
			TestLog.debug("Tune To Transport Stream");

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

			if (lockStatus == TunerStatus.NOT_LOCKED)
			{
				TestLog.debug("Signal is Not locked");
				setResult(FAIL);
			}
			else if (lockStatus == TunerStatus.LOCKED)
			{
				TestLog.debug("Signal is Locked");
				setResult(PASS);
			}
			else
			{
				TestLog.debug("No Signal !!!");
			}
		}
	}

	public void unInit() {
		
		TestLog.fwLog("Entering TestCase2: unInit");
		
		try {
			
			tpStreamMgr.deRegisterSignalListener(TransportStreamManager.TUNER_1, sigLockLis);
			
		} catch (InvalidParameterException e) {
		
			e.printStackTrace();
			
		}

		tpStreamMgr	= null;
		tpStream		= null;
		tpStreamList	= null;

		dvbDelDesc	= null;
		satDelDesc	= null;

		sigLockLis	= null;
		
	}
}

