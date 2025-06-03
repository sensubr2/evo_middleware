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
 *  File Name           	:  CableScan_021_GetDeliveryDescriptorWithInvalidNwIdandTsId.java
 *  Description				:  TC to check working of getDeliveryDescriptor(nwId, tsId),
 *  						:  with invalid arguments. 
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

/*TestCase TC to check working of getDeliveryDescriptor(nwId, tsId), with invalid arguments. */

public class CableScan_021_GetDeliveryDescriptorWithInvalidNwIdandTsId extends TestCase {

	private TestCaseParam tcp = null;
	private TransportStreamManager tpStreamMgr;
	private DVBDeliveryDescriptor dvbDeliveryDesc;
	
	/* Local variable declarations */
	private int nwID;
	private int tsID;

	public boolean init(String SequenceId, TestCaseParam param) {

		TestLog.debug("CableScan_021_GetDeliveryDescriptorWithInvalidNwIdandTsId init");
		tcp = param;

		/* Get TransportStreamManager instance for further use in the TC */
		tpStreamMgr = TransportStreamManager.getInstance();

		/* Get network ID and Transport Stream ID from associated .xml file*/
		nwID = ParameterExtractor.getIntParamValue(tcp, "nwID");
		tsID = ParameterExtractor.getIntParamValue(tcp, "tsID");
		
		return true;
	}

	public void execute() {

		TestLog.debug("CableScan_021_GetDeliveryDescriptorWithInvalidNwIdandTsId execute");

		try {
			dvbDeliveryDesc = (DVBDeliveryDescriptor) tpStreamMgr.getDeliveryDescriptor(nwID, tsID);
			if(dvbDeliveryDesc == null) {
				TestLog.debug("dvbDeliveryDesc is null here ");
				setResult(PASS);
			}
			else {
				TestLog.debug("dvbDeliveryDesc is not null, TC failed");
				setResult(FAIL);
			}

		} catch (TransportStreamException e) {
			TestLog.debug("TransportStream: ");
			setResult(PASS);
		} 
	}

	public void unInit() {

		TestLog.debug("CableScan_021_GetDeliveryDescriptorWithInvalidNwIdandTsId uninit:");
		
		/* Deallocate the memory assigned for the objects */
		tpStreamMgr = null;

	}

}
