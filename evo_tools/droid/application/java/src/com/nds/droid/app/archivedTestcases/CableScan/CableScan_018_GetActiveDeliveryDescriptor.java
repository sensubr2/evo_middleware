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
 *  File Name           	:  CableScan_018_GetActiveDeliveryDescriptor.java
 *  Description				:  TC to check working of getActiveDeliveryDescriptor()
 *  Author              	:  Gururajk
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.CableScan;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.CableDeliveryDescriptor;


/*TestCase to check working of getActiveDeliveryDescriptor() without tuning to any service */

public class CableScan_018_GetActiveDeliveryDescriptor extends TestCase {

	private TransportStreamManager tpStreamMgr;
	private CableDeliveryDescriptor cableDeliveryDesc;

	public boolean init(String SequenceId, TestCaseParam tcp) {

		TestLog.debug("CableScan_018_GetActiveDeliveryDescriptor init");
		
		/* Get TransportStreamManager instance for further use in the TC */
		tpStreamMgr = TransportStreamManager.getInstance();
		return true;
	}

	public void execute() {
		TestLog.debug("CableScan_018_GetActiveDeliveryDescriptor execute");
		TestLog.debug("An attempt to get activeDeliveryDescriptor without tuning to any service");
		try {
			/* This API could be used when tuned to any channel from the service list.
			 * In other case when used TransportStream exception is thrown.
			 */
			TestLog.debug("getActiveDeliveryDescriptor() ... ");
			cableDeliveryDesc = (CableDeliveryDescriptor)tpStreamMgr.getActiveDeliveryDescriptor();

			if(cableDeliveryDesc == null) {
				TestLog.debug("here delivery descriptor is null");
				setResult(PASS);
			} else {
				setResult(FAIL);
			}
		} catch (TransportStreamException e) {
			TestLog.debug("TransportStream: ");
			setResult(PASS);
		}
	}

	public void unInit() {

		TestLog.debug("CableScan_018_GetActiveDeliveryDescriptor uninit:");
		
		/* Deallocate the memory assigned for the objects */
		tpStreamMgr = null;

	}

}
