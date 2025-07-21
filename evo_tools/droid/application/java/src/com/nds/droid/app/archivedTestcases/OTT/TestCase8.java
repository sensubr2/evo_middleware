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
 *  File Name           :  TestCase8.java
 *  Author              :  Anoop Samar
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.OTT;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.FrontEndType;
import com.nds.epg.videoguard.VideoGuardException;
import com.nds.epg.videoguard.VideoGuardManager;

/* Test case to validate the bouquet ID for the front end type HYB. */

public class TestCase8 extends TestCase {
	private VideoGuardManager vgManager = null;
	private SystemManager systemManager = null;
	public final static byte MAX_FRONT_END = 2;
	boolean status = true;
	private TestCaseParam tcp = null;
	int BouquetID_xml;
	int BouquetID_card;
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Inside init");
		vgManager = VideoGuardManager.getInstance();
		systemManager = SystemManager.getInstance();
		tcp = param;
		try {
			/* read the BouquetID from card */
			BouquetID_card=vgManager.getBouquetID();
			TestLog.debug("BouquetID from card is --->" + BouquetID_card);			
			/* read the BouquetID from xml */
			BouquetID_xml = ParameterExtractor.getIntParamValue(tcp, "BOUQUETID",
					16);
			TestLog.debug("BouquetID from xml is --->" + BouquetID_xml);
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException");
			e.printStackTrace();			
		}catch (VideoGuardException e) {
			TestLog.debug("VideoGuardExceptione");
			e.printStackTrace();			
		}
		return status;
	}

	public void execute() {
		TestLog.debug("Inside execute");
		int[] frontEndType = new int[MAX_FRONT_END];
		int count = 0;
		try {
			if(BouquetID_xml==BouquetID_card)
			{
			frontEndType[count] = FrontEndType.SATELLITE;
			frontEndType[count++] = FrontEndType.IP;
			systemManager.selectFrontEndTypes(frontEndType);
			vgManager.setBouquetID(BouquetID_xml);
			if (BouquetID_xml == vgManager.getBouquetID()) {
				setResult(PASS);
			} else {
				TestLog
						.debug("Bouquet ID set by user and in the NVRAM are not same");
				setResult(FAIL);
			}
		}
			 else {
				TestLog
						.debug("BouquetID of xml and BouquetID of card are not the same");
				setResult(FAIL);
			}
			}catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException");
			e.printStackTrace();
			setResult(FAIL);
		} catch (VideoGuardException e) {
			TestLog.debug("VideoGuardException");
			e.printStackTrace();
			setResult(FAIL);
		} catch (PersistentStoreException e) {
			TestLog.debug("PersistentStoreException");
			e.printStackTrace();
			setResult(FAIL);
		}
	}


	public void unInit() {
		TestLog.debug("Inside uninit");
		vgManager = null;
		systemManager = null;
		tcp = null;
	}
}

