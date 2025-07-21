/**
 * 
 */
package com.nds.droid.app.testcases.sample;

import java.io.IOException;

import com.nds.core.CoreFile;
import com.nds.core.FileListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * @author Prashanthnh
 * 
 */
public class TestCase2 extends TestCase {

    private boolean result = false;

    CoreFile file = null;

    String fileName;

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestCase#init(java.lang.String,
     * com.nds.droid.testapp.TestCaseParam)
     */
    public boolean init(String sequenceId, TestCaseParam param) {
	// TODO Auto-generated method stub
	TestLog.debug("Entering: init ");
	fileName = "Dummy.ext";
	try {
	    file = new CoreFile(fileName, fileListener,
		    FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED
			    | FileListener.FILE_UPDATED);

	    TestLog.fwLog(" new CoreFile " + fileName);
	    file.open();
	    result = true;
	    // inform framework to wait
	    stall(1000);
	} catch (Exception e) {
	    TestLog.debug("File :" + fileName + " is Not Found.");
	    e.printStackTrace();
	}
	return result;
    }

    FileListener fileListener = new FileListener() {
	public void fileStateChanged(CoreFile theFile, int theState) {

	    TestLog.debug("Entering : fileStateChanged");

	    if (theState == FileListener.FILE_ACQUIRED) {
		// Do whatever is required
	    } else {
		// Intiamate framework that there is no point in going to
		// execute() method as the initialzation has failed
		setResult(FAIL);
	    }
	}
    };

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
	// TODO Auto-generated method stub
	TestLog.debug("Entering: executeSyncronusTestCase ");
	// Do something and return result
	return true;
    }

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestCase#unInit()
     */
    public void unInit() {
	// TODO Auto-generated method stub
	TestLog.debug("Entering: unInit ");
	try {
	    file.close();
	} catch (IOException e) {
	    // TODO Auto-generated catch block
	}
	file = null;
    }

}
