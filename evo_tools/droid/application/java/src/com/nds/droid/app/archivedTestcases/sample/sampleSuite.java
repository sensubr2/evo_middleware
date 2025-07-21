/**
 * 
 */
package com.nds.droid.app.testcases.sample;

import com.nds.core.CoreFile;
import com.nds.core.FileListener;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * @author Prashanthnh
 * 
 */
public class sampleSuite extends Suite {

    /*
     * (non-Javadoc)
     * 
     * @see
     * com.nds.droid.testapp.Suite#init(com.nds.droid.testapp.TestCaseParam)
     */
    boolean result = false;

    CoreFile file = null;

    String fileName;

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.TestCase#execute()
     */
    FileListener fileListener = new FileListener() {
	// Resume the testcase when the callback arrives
	public void fileStateChanged(CoreFile theFile, int theState) {

	    TestLog.debug("Entering ConfigFileParser: fileStateChanged");

	    if (theState == FileListener.FILE_ACQUIRED) {
		// Proceed only if the file is acquired
		setResult(PASS);
	    } else {
		setResult(FAIL);
	    }
	}
    };

    public void init(TestCaseParam param) {
	// TODO Auto-generated method stub
	TestLog.debug("Entering: init ");
	fileName = ParameterExtractor.getStringParamValue(param, "Sample1");
	TestLog.debug("sampleSuite - init: " + fileName + " "
		+ ParameterExtractor.getStringParamValue(param, "Sample2")
		+ " "
		+ ParameterExtractor.getStringParamValue(param, "Sample3")
		+ " "
		+ ParameterExtractor.getStringParamValue(param, "Sample4")
		+ " "
		+ ParameterExtractor.getStringParamValue(param, "Sample5"));
	try {
	    file = new CoreFile(fileName, fileListener,
		    FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED
			    | FileListener.FILE_UPDATED);
	    file.open();
	    // inform framework to wait
	    stall(1000);
	} catch (Exception e) {
	    TestLog.debug("File :" + fileName + " is Not Found.");
	    e.printStackTrace();
	    setResult(FAIL);
	}
    }

    /*
     * (non-Javadoc)
     * 
     * @see com.nds.droid.testapp.Suite#unInit()
     */
    public void unInit() {
	// TODO Auto-generated method stub
	TestLog.debug("Entering: unInit ");
    }

}
