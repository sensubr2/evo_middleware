/**
 * 
 */
package com.nds.droid.app.testcases.sample;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * @author Prashanthnh
 * 
 */
public class TestCase1 extends TestCase {

    private boolean result = false;

    TestCaseParam testCaseParam = null;

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestCase#init(java.lang.String,
     * com.nds.droid.testapp.TestCaseParam)
     */
    public boolean init(String sequenceId, TestCaseParam param) {

	// TODO Auto-generated method stub
	TestLog.debug("Entering: init ");
	testCaseParam = param;
	result = initalizeSyncronusTestCase();
	return result;
    }

    /**
     * @return
     */
    private boolean initalizeSyncronusTestCase() {
	// TODO Auto-generated method stub
	TestLog.debug("Entering: initalizeSyncronusTestCase ");
	// My code to initalize my test case
	return true;
    }

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestCase#execute()
     */
    public void execute() {
	// TODO Auto-generated method stub
	TestLog.debug("Entering: execute ");
	result = executeSyncronusTestCase();
	if (result) {
	    setResult(PASS);
	} else {
	    setResult(FAIL);
	}
    }

    /**
     * @return
     */
    private boolean executeSyncronusTestCase() {
	int inputParam1 = 0, inputParam2 = 0;

	inputParam1 = ParameterExtractor.getIntParamValue(testCaseParam,
		"InputParam1");
	inputParam2 = ParameterExtractor.getIntParamValue(testCaseParam,
		"InputParam2");
	TestLog.debug("inputParam1: " + inputParam1 + " inputParam2: "
		+ inputParam2);
	// TODO Auto-generated method stub
	TestLog.debug("Entering: executeSyncronusTestCase ");
	// Do something and return result
	return false;
    }

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestCase#unInit()
     */
    public void unInit() {
	// TODO Auto-generated method stub
	TestLog.debug("Entering: unInit ");
    }

}
