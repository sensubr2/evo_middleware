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
 *  File Name           :  TestCase13.java
 *  Author              :  Anoop Samar
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTT;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.FrontEndType;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamManager;

/* Test case to validate the TS type for the front end type IP thru old API. */

public class TestCase13 extends TestCase {
	private TransportStreamManager tsManager = null;
	private SystemManager systemManager = null;
	private final static byte MAX_FRONT_END = 1;
	boolean status = true;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside init");
		tsManager = TransportStreamManager.getInstance();
		systemManager = SystemManager.getInstance();
		return status;
	}

	public void execute() {
		TestLog.debug("Inside execute");
		TransportStream TSObj = null;
		int[] frontEndType = new int[MAX_FRONT_END];
		int count = 0;
		byte tunerId = 0;

		try {
			frontEndType[count] = FrontEndType.IP;
			systemManager.selectFrontEndTypes(frontEndType);
			TSObj = tsManager.getDefaultTransportStream(tunerId);
			TestLog.debug("selected TSObj is:" + TSObj);
			if (TSObj.getTransportStreamType() == TransportStream.TS_TYPE_IP) {
				setResult(PASS);
			}
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException");
			e.printStackTrace();
			setResult(FAIL);
		} catch (PersistentStoreException e) {
			TestLog.debug("PersistentStoreException");
			e.printStackTrace();
			setResult(FAIL);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException");
			e.printStackTrace();
			setResult(FAIL);
		}
	}

	public void unInit() {
		TestLog.debug("Inside uninit");
		tsManager = null;
		systemManager = null;
	}

}

