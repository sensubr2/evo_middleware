/******************************************************************************  
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 Engine Droid         
 * 	 Task/Module Name 	:	 NPVR
 * 	 File Name			:	 NPVRSuite            
 * 	 Author				:	 Pratap S                  
 * 	 Date				:	 June 3, 2013           
 *****************************************************************************
 */

package com.nds.droid.app.testcases.NPVR;

import com.nds.droid.app.testcases.NPVR.NPVRHelper.NPVRContantFields;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * <strong>nPVR Suite </strong>
 * */
public class NPVRSuite extends Suite {

	public void init(TestCaseParam param) {
		TestLog.info("Suite INIT start");
		stall(NPVRContantFields.WAIT_FOR_EVENT_LIST_ACQUIRE);
		TestLog.info("Suite INIT end");
	}

	public void unInit() {
		TestLog.info("Suite UNINIT start");
		TestLog.info("Suite UNINIT end");
	}
}
