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
 *  Task/Module Name		:  CableScan
 *  File Name           	:  CableScan_013_SetDefaultTransportStream.java
 *  Description				:  TestCase to setdefaultTransportStream and verify
 *  Author              	:  Gururajk
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.CableScan;

import java.util.NoSuchElementException;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.CableDeliveryDescriptor;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamList;
import com.nds.epg.system.transportstream.TransportStreamManager;

/* TestCase to setdefaultTransportStream and verify */

public class CableScan_013_SetDefaultTransportStream extends TestCase {

	private TransportStreamManager tpStreamMgr;
	private TransportStream tpStream;
	private TransportStream tpStreamDefault;
	private TransportStreamList tpStreamList;
	private int transportStreamIndex = -1;

	public boolean init(String SequenceId, TestCaseParam tcp) {

		TestLog.debug("CableScan_013_SetDefaultTransportStream init");
		
		/* Get TransportStreamManager instance for further use in the TC */
		tpStreamMgr = TransportStreamManager.getInstance();

		return true;
	}

	public void execute() {

		TestLog.debug("CableScan_013_SetDefaultTransportStream execute");

		try {
			transportStreamIndex = tpStreamMgr
					.getDefaultTransportStreamIndex(TransportStreamManager.TUNER_1);
			TestLog.debug("transportStreamIndex " + transportStreamIndex);

			tpStreamList = tpStreamMgr.getTransportStreamList();
			if (tpStreamList.size() > 1) {
				if (tpStreamList.size() > (transportStreamIndex + 1)) {
					transportStreamIndex++;
				} else {
					transportStreamIndex--;
				}
				tpStreamList.setCurrentIndex(transportStreamIndex);
				tpStream = (TransportStream) tpStreamList.getCurrentElement();

				tpStreamMgr.setDefaultTransportStream(
						TransportStreamManager.TUNER_1, transportStreamIndex,
						tpStream);

				tpStreamDefault = tpStreamMgr
						.getDefaultTransportStream(TransportStreamManager.TUNER_1);

				if (((CableDeliveryDescriptor) tpStreamDefault
						.getDeliveryDescriptorEx()).getFrequency() == ((CableDeliveryDescriptor) tpStream
						.getDeliveryDescriptorEx()).getFrequency()) {
					TestLog.debug("TestCase Passed:");
					setResult(PASS);
				} else {
					TestLog.debug("TestCase Failed:");
					setResult(FAIL);
				}

			} else {
				TestLog.debug("not enough TransportStreams:");
			}
		} catch (IndexOutOfBoundsException e) {
			TestLog.debug("IndexOutOfBoundsException:");
		} catch (NoSuchElementException e) {
			TestLog.debug("NoSuchElementException:");
		} catch (PersistentStoreException e) {
			TestLog.debug("PersistentStoreException:" );
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException:");
		}
	}

	public void unInit() {

		TestLog.debug("CableScan_013_SetDefaultTransportStream unInit");

		/* Reinitialize allocated memory for the objects to null */
		tpStreamMgr = null;
		tpStream = null;
		tpStreamList = null;
	}
}
