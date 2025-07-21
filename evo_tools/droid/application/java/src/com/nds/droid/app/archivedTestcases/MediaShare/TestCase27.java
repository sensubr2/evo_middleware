package com.nds.droid.app.testcases.MediaShare;

/* ***************************************************************************
 *  Copyright (c) 2010  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :   NDS Core EPG Engine
 *  Task/Module Name        :   MediaShare
 *  File Name               :   TestCase27.java
 *  Author                  :   SINDHU RAJ G
 *
 *****************************************************************************
 */

import com.nds.core.dlna.SortCriteria;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* TestCase to set valid SortType in SortCriteria and verify */

public class TestCase27 extends TestCase {

	private SortCriteria sortCriteria = null;

	private int sortType = -1;

	private TestCaseParam tcp = null;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Inside init");

		sortCriteria = new SortCriteria();
		tcp = param;

		return true;
	}

	public void execute() {

		TestLog.debug("inside Execute");

		try {
			sortType = ParameterExtractor.getIntParamValue(tcp, "sortType");
			TestLog.debug("after param:");
			sortCriteria.setSortType(sortType);
			TestLog.debug("trying to get Previously set value:");
			if (sortCriteria.getSortType() == sortType) {
				TestLog.debug("Testcase Passed:");
				setResult(PASS);
			} else {
				TestLog.debug("TestCase Failed:");
				setResult(FAIL);
			}

		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException");
			setResult(FAIL);

		}
	}

	public void unInit() {

		TestLog.debug("inside unInit");

		sortCriteria = null;

		tcp = null;

	}

}
