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
 *  File Name           	:  TestCase5.java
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
import com.nds.epg.system.transportstream.SignalQualityListener;
import com.nds.epg.system.transportstream.DVBDeliveryDescriptor;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.CableDeliveryDescriptor;
import com.nds.epg.system.transportstream.SignalLockStatusListener;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.SatelliteDeliveryDescriptor;

/**
 *
 * @author tusharp
 *
 */

public class TestCase5 extends TestCase {

	private int				transportStreamIndex	= 0;
	private byte				tranportStreamType		= -1;

	TransportStreamManager	tpStreamMgr			= null;
	TransportStream			tpStream				= null;
	TransportStreamList		tpStreamList				= null;

	DVBDeliveryDescriptor		dvbDelDesc				= null;
	SatelliteDeliveryDescriptor	satDelDesc				= null;
	CableDeliveryDescriptor	cableDelDesc			= null;

	SignalLockListener			sigLockLis				= null;
	SignalQualityListener		sigQltyLis				= null;

	public boolean init(String SequenceId, TestCaseParam tcp) {
		
	TestLog.fwLog("Entering TestCase5: init ");
		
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

			if (lockStatus == TunerStatus.NOT_LOCKED || lockStatus == TunerStatus.LOCKED)
			{
				try {
					 tpStreamMgr.registerSignalListener(TransportStreamManager.TUNER_1, sigQltyLis = new SignalMonitorListener());
					 
					 TestLog.debug("Starting Signal Monitoring");
					 
					 tpStreamMgr.startSignalQualityMonitoring(TransportStreamManager.TUNER_1);
				}
				catch (InvalidParameterException e) {
					
					TestLog.debug("ERR: Invalid Parameter : "+e.getMessage());
					setResult(FAIL);
					
				} catch (TransportStreamException e) {
				
					TestLog.debug("ERR: Signal Monitoring Start Unsuccessful: "+e.getMessage());
					setResult(FAIL);
					
				}
			}
			else
			{
					TestLog.debug("No Signal !!!");
			}
		}
	}

	public class SignalMonitorListener implements SignalQualityListener
	{

		public void signalQuality(int tunerID, int bitErrorRate, int signalStrength, int signalQuality)
		{
			if (tunerID == TransportStreamManager.TUNER_1)
			{
				 TestLog.debug("Got Signal Quality call back for the Tuner ID: "+tunerID);
	 			 setResult(PASS);
			}
			else
			{
				TestLog.debug("No Signal Quality call back for the Tuner ID: "+tunerID);
				setResult(FAIL);
			}
			try {
				TestLog.debug("Stopping Signal Monitoring");
				tpStreamMgr.stopSignalQualityMonitoring(TransportStreamManager.TUNER_1);
			}
			catch (InvalidParameterException e) {
				
				TestLog.debug("ERR: Invalid Parameter : "+e.getMessage());
				setResult(FAIL);
				
			} catch (TransportStreamException e) {
			
				TestLog.debug("ERR: Signal Monitoring Start Unsuccessful: "+e.getMessage());
				setResult(FAIL);
				
			}
		}
	}

	public void unInit() {
		
		TestLog.fwLog("Entering TestCase5: unInit");
		
		try {
			
			tpStreamMgr.deRegisterSignalListener(TransportStreamManager.TUNER_1, sigLockLis);
			
		} catch (InvalidParameterException e) {
		
			e.printStackTrace();
			
		}
		
		try {
			
			tpStreamMgr.deRegisterSignalListener(TransportStreamManager.TUNER_1, sigQltyLis);
			
		} catch (InvalidParameterException e) {
		
			e.printStackTrace();
			
		}

		tpStreamMgr	= null;
		tpStream		= null;
		tpStreamList	= null;

		dvbDelDesc	= null;
		satDelDesc	= null;

		sigLockLis	= null;
		sigQltyLis		= null;

	}
}

