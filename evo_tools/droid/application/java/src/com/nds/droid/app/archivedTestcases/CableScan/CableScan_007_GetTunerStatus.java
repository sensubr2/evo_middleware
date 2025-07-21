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
 *  File Name           	:  CableScan_007_GetTunerStatus.java
 *  Description				:  TestCase to check working of getTunerStatus
 *  Author              	:  Gururajk
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.CableScan;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamManager;

/*TestCase to check working of getTunerStatus */

public class CableScan_007_GetTunerStatus extends TestCase {

	private TransportStreamManager tpStreamMgr;
	private int retValue = -1;

	public boolean init(String SequenceId, TestCaseParam tcp) {

		TestLog.debug("CableScan_007_GetTunerStatus inside init");

		/* Get an instance of the transport stream manager */
		tpStreamMgr = TransportStreamManager.getInstance();

		return true;
	}

	public void execute() {

		TestLog.debug("CableScan_007_GetTunerStatus execute");

		try {
			TestLog.debug("getTunerStatus... ");
			/* Get the tuner status */
			retValue = tpStreamMgr.getTunerStatus(TransportStreamManager.TUNER_1);
			TestLog.debug("getTunerStatus returns" + retValue);
			if(retValue < 0) {
				/* If return value is greater than 0 then 
				 * tuning status is valid hence TC is passed  */
				setResult(FAIL);
			} else {
				setResult(PASS);
			}

		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException:");
			setResult(FAIL);
		} catch (TransportStreamException e) {
			TestLog.debug("TransportStreamException :");
			setResult(FAIL);
		}
	}

	public void unInit() {

		TestLog.debug("CableScan_007_GetTunerStatus uninit:");

		/* Deallocate the memory assigned for the objects */
		tpStreamMgr = null;

	}

}
