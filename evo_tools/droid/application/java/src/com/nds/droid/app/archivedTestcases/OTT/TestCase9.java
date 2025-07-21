/* ***************************************************************************
 *  Created on Feb 15, 2011
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  OTT
 *  File Name           :  TestCase9.java
 *  Author              :  Anoop Samar
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTT;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.FrontEndType;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamManager;

/* Test case to validate the TS type for the front end type SAT thru new API. */

public class TestCase9 extends TestCase {
	private TransportStreamManager tsManager = null;
	boolean status = true;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside init");
		tsManager = TransportStreamManager.getInstance();
		return status;
	}

	public void execute() {
		TestLog.debug("Inside execute");
		TransportStream TSObj = null;
		int frontEndType = FrontEndType.SATELLITE;
		try {
			TSObj = tsManager.getDefaultTransportStream(frontEndType);
			if (TSObj.getTransportStreamType() == TransportStream.TS_TYPE_SATELLITE) {
				setResult(PASS);
			}
		} catch (PersistentStoreException e) {
			TestLog.debug("PersistentStoreException");
			e.printStackTrace();
			setResult(FAIL);
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException");
			e.printStackTrace();
			setResult(FAIL);
		}
	}

	public void unInit() {
		TestLog.debug("Inside uninit");
		tsManager = null;
	}

}

