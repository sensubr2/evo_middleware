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
 *  File Name           	:  CableScan_019_GetActiveTransportStreamInformation.java
 *  Description				:  TC to check working of getActiveTransportStreamInfo()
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
import com.nds.epg.system.transportstream.ActiveTransportStreamInfo;

/*TestCase to check working of getActiveTransportStreamInfo() */

public class CableScan_019_GetActiveTransportStreamInformation extends TestCase {

	private TransportStreamManager tpStreamMgr;
	private ActiveTransportStreamInfo activeTsInfo;

	public boolean init(String SequenceId, TestCaseParam tcp) {

		TestLog.debug("CableScan_019_GetActiveTransportStreamInformation init");
		
		/* Get TransportStreamManager instance for further use in the TC */
		tpStreamMgr = TransportStreamManager.getInstance();

		return true;
	}

	public void execute() {

		TestLog.debug("CableScan_019_GetActiveTransportStreamInformation execute");

		try {
			/* Get the active transport stream information */
			TestLog.debug("getActiveTransportStreamInfo... ");
			activeTsInfo = tpStreamMgr.getActiveTransportStreamInfo();

			if(activeTsInfo != null) {
				TestLog.debug("activeTsInfo.IsHomeTransponderActive() " + activeTsInfo.IsHomeTransponderActive());
				setResult(PASS);
			} else {
				TestLog.debug("activeTSInfo is null hence TC fails");
				setResult(FAIL);
			}

		} catch (TransportStreamException e) {
			TestLog.debug("TransportStream: ");
			setResult(FAIL);
		} 
	}

	public void unInit() {

		TestLog.debug("CableScan_019_GetActiveTransportStreamInformation uninit:");
		
		/* Deallocate the memory assigned for the objects */
		tpStreamMgr = null;

	}

}