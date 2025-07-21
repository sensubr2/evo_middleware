/* ***************************************************************************
 *  Copyright (c) 2011  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   xpush
 *  File Name               :   XpushInteractiveTestCase12.java
 *  Author                  :   Prathik R
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.InteractiveXpush;

import com.nds.core.epg.system.DiskControlImpl;
import com.nds.droid.app.testcases.xpush.XpushUtils;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.DiskException;
import com.nds.epg.system.DiskPartitionType;

/**
 * Testcase to find Network Disk information
 * 
 */
public class XpushInteractiveTestCase12 extends TestCase {

	private int TOTAL_DISK_SIZE = 0;

	private int FREE_SPACE = 2;

	private int USED_SPACE = 1;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("[XpushInteractiveTestCase12] [init] ");
		return XpushUtils.isXpushGroupInformationPresent();
	}

	public void execute() {
		try {
			DiskControlImpl diskHandler = new DiskControlImpl();

			TestLog
					.debug("[XpushInteractiveTestCase12] [execute] Total Disk size "
							+ diskHandler.getDiskSize(
									DiskPartitionType.NETWORK, TOTAL_DISK_SIZE));
			TestLog
					.debug("[XpushInteractiveTestCase12] [execute] Free space avaialble on the network quota"
							+ diskHandler.getDiskSize(
									DiskPartitionType.NETWORK, FREE_SPACE));
			TestLog
					.debug("[XpushInteractiveTestCase12] [execute] Total used space on the network quota"
							+ diskHandler.getDiskSize(
									DiskPartitionType.NETWORK, USED_SPACE));
			setResult(PASS);
		} catch (DiskException e) {
			TestLog.debug("Err: DiskException" + e.getMessage()
					+ e.getExceptionId());
			setResult(FAIL);
		} catch (InvalidParameterException e) {
			TestLog.debug("Err: InvalidParameterException" + e.getMessage());
			setResult(FAIL);
		}
	}

	public void unInit() {
		TestLog.debug("[XpushInteractiveTestCase12] [unInit] ");
	}

}
