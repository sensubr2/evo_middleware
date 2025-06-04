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
 *  File Name           	:  CableScan_016_GetNetworkName.java
 *  Description				:  TC to perform getNetworkConfig.getNetworkName
 *  Author              	:  Gururajk
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.CableScan;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.transportstream.TransportStreamManager;

/*TestCase to perform getNetworkConfig.getNetworkName */

public class CableScan_016_GetNetworkName extends TestCase {

	private TransportStreamManager tpStreamMgr;

	public boolean init(String SequenceId, TestCaseParam tcp) {

		TestLog.debug("CableScan_016_GetNetworkName init");
		
		/* Get TransportStreamManager instance for further use in the TC */
		tpStreamMgr = TransportStreamManager.getInstance();

		return true;
	}

	public void execute() {

		TestLog.debug("CableScan_016_GetNetworkName execute");
		{
			/* Get network name */
			TestLog.info("tpStream.getNetworkName() " + tpStreamMgr.getNetworkName());
			if(tpStreamMgr.getNetworkName() != null) {
				setResult(PASS);
			} else {
				setResult(FAIL);
			}
		} 
	}

	public void unInit() {

		TestLog.debug("CableScan_016_GetNetworkName uninit:");
		
		/* Deallocate the memory assigned for the objects */
		tpStreamMgr = null;

	}

}
