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
 *  File Name           	:  CableScan_020_GetDeliveryDescriptorWithNwIdandTsId.java
 *  Description				:  TC to check working of getDeliveryDescriptor(nwId, tsId)
 *  Author              	:  Gururajk
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.CableScan;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.DVBDeliveryDescriptor;

/*TestCase to check working of getDeliveryDescriptor(nwId, tsId) */

public class CableScan_020_GetDeliveryDescriptorWithNwIdandTsId extends TestCase {

	private TestCaseParam tcp = null;
	private TransportStreamManager tpStreamMgr;
	private DVBDeliveryDescriptor dvbDeliveryDesc;
	
	/* Local variable declarations */
	private int nwID;
	private int tsID;

	public boolean init(String SequenceId, TestCaseParam param) {
		TestLog.debug("CableScan_020_GetDeliveryDescriptorWithNwIdandTsId init");
		tcp = param;
		
		/* Get TransportStreamManager instance for further use in the TC */
		tpStreamMgr = TransportStreamManager.getInstance();

		/* Get network ID and Transport Stream ID from associated .xml file*/
		nwID = ParameterExtractor.getIntParamValue(tcp, "nwID");
		tsID = ParameterExtractor.getIntParamValue(tcp, "tsID");
		
		return true;
	}

	public void execute() {

		TestLog.debug("CableScan_020_GetDeliveryDescriptorWithNwIdandTsId execute");

		try {
			dvbDeliveryDesc = (DVBDeliveryDescriptor) tpStreamMgr.getDeliveryDescriptor(nwID, tsID);
			if(dvbDeliveryDesc.getFrequency() > 0) {
				TestLog.debug("dvbDeliveryDesc.getFrequency() pass" + dvbDeliveryDesc.getFrequency());
				setResult(PASS);
			}
			else {
				TestLog.debug("dvbDeliveryDesc.getFrequency() fail");
				setResult(FAIL);
			}

		} catch (TransportStreamException e) {
			TestLog.debug("TransportStream: ");
			setResult(FAIL);
		} 
	}

	public void unInit() {

		TestLog.debug("CableScan_020_GetDeliveryDescriptorWithNwIdandTsId uninit:");
		
		/* Deallocate the memory assigned for the objects */
		tpStreamMgr = null;

	}

}