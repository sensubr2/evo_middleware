package com.nds.droid.app.testcases.SIData;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;

import com.nds.epg.si.SIManager;
/* SIData_028_SDTAllAcquired is to validate SDT All acquired.
 */
public class SIData_028_SDTAllAcquired extends TestCase {
    private TestCaseParam tcp = null;

    public boolean init(String sequenceId, TestCaseParam param) {
	TestLog.debug("Inside SIData_028_SDTAllAcquired: init()");
	tcp = param;
	return true;
    }

    public void execute() {
	boolean status = false;

	TestLog.debug("Inside ServiceInfo SIData_028_SDTAllAcquired: execute()");
	try {
		status = SIManager.getInstance().getSITableLoadStatus(SIManager.SDT_ALL_TABLE_ID_MASK);
	} catch (IllegalArgumentException e) {
	    TestLog.debug("IllegalArgumentException occured");
	    e.printStackTrace();
	}

	if (status == true) {
	    setResult(PASS);
	} else {
	    setResult(FAIL);
	}

    }

    public void unInit() {
        TestLog.debug("Inside SIData_028_SDTAllAcquired: unInit()");
        tcp = null;
    }

}
