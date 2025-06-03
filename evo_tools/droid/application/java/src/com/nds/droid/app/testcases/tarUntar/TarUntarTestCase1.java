/**
 * 
 */
package com.nds.droid.app.testcases.tarUntar;

import java.io.IOException;

import com.nds.core.CoreFile;
import com.nds.core.CoreFileInfo;
import com.nds.core.FileListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * @author ashishg
 * 
 */
public class TarUntarTestCase1 extends TestCase {

	boolean result = false;
	CoreFile file = null;
	String fileName;

	/*
	 * (non-Javadoc)
	 * 
	 * @see com.nds.droid.testapp.TestCase#init(java.lang.String,
	 *      com.nds.droid.testapp.TestCaseParam)
	 */
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Entering: init ");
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
		fileName = "http://10.201.73.77/Black_DU1.nsa";
		try {
			file = new CoreFile(fileName, fileListener,
					FileListener.FILE_ACQUIRED | FileListener.FILE_NOT_ACQUIRED
							| FileListener.FILE_UPDATED);
			TestLog.debug(" new CoreFile " + fileName);
			file.setPriority(file.CORE_FILE_PRIORITY_HIGH);
			file.open();
			// inform framework to wait
			stall(1000);
		} catch (Exception e) {
			TestLog.debug("File :" + fileName + " is Not Found.");
			e.printStackTrace();
			setResult(FAIL);
		}
	}

	FileListener fileListener = new FileListener() {
		// Resume the testcase when the callback arrives
		public void fileStateChanged(CoreFile theFile, int theState) {
			TestLog.debug("Entering : fileStateChanged");
			if (theState == FileListener.FILE_ACQUIRED) {
				setResult(PASS);
			} else {
				setResult(FAIL);
			}
		}
	};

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
