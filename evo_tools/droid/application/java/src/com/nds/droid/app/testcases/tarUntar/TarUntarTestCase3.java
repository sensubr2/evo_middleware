/**
 * 
 */
package com.nds.droid.app.testcases.tarUntar;

import java.io.IOException;

import com.nds.core.CoreFile;
import com.nds.core.CoreFileInfo;
import com.nds.core.ArchiveFileInfo;
import com.nds.core.FileListener;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/**
 * @author ashishg
 * 
 */
public class TarUntarTestCase3 extends TestCase {

	boolean result = false;
	boolean stringsMatched = false;
	CoreFile file = null;
	CoreFile fileRegular = null;
	CoreFileInfo fileInfo = null;
	int numOfFilesInArchive = 3;
	int fileFoundInArchive = 0;
	int fileIndex = 0;
	int memberIndex = 0;
	String fileName;
	String root = null;
	String[] members = null;
	String[] membersOfArchive = { "cfg.bin", "images.bin", "images_1.bin" };
	TarUntarTestCase3 myTestCase = this;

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
				try {
					fileInfo = file.getInfo();
					if (fileInfo.getFileType() == CoreFileInfo.FILE_TYPE_ARCHIVE) {
						try {
							members = ((ArchiveFileInfo) fileInfo).getMembers();
							if (numOfFilesInArchive == members.length) {
								for (fileIndex = 0; fileIndex < numOfFilesInArchive; fileIndex++) {
									for (memberIndex = 0; memberIndex < numOfFilesInArchive; memberIndex++) {
										if (members[fileIndex]
												.indexOf(membersOfArchive[memberIndex]) != -1) {
											fileFoundInArchive += 1;
										}
									}
								}
								if (fileFoundInArchive == numOfFilesInArchive) {
									stringsMatched = true;
								} else {
									setResult(FAIL);
								}
							}
						} catch (Exception e) {
							e.printStackTrace();
							setResult(FAIL);
						}
						try {
							fileRegular = new CoreFile(members[0],
									regularFileListener,
									FileListener.FILE_ACQUIRED
											| FileListener.FILE_NOT_ACQUIRED
											| FileListener.FILE_UPDATED);
							TestLog.debug(" new CoreFile " + members[0]);
							fileRegular.open();
							// inform framework to wait
							myTestCase.stall(1000);
						} catch (Exception e) {
							TestLog.debug("File :" + members[0]
									+ " is Not Found.");
							e.printStackTrace();
							setResult(FAIL);
						}
					} else {
						TestLog.debug("Regular file");
						setResult(FAIL);
					}
				} catch (Exception e) {
					e.printStackTrace();
					setResult(FAIL);
				}
			} else {
				setResult(FAIL);
			}
		}
	};

	FileListener regularFileListener = new FileListener() {
		// Resume the testcase when the callback arrives
		public void fileStateChanged(CoreFile theFile, int theState) {
			TestLog.debug("Entering : fileStateChanged");
			if (theState == FileListener.FILE_ACQUIRED) {
				try {
					fileInfo = fileRegular.getInfo();
					if (fileInfo.getFileType() == CoreFileInfo.FILE_TYPE_ARCHIVE) {
						TestLog.debug("Archive file");
						setResult(FAIL);
					} else {
						if (stringsMatched == true) {
							TestLog.debug("Regular file");
							setResult(PASS);
						}
					}
				} catch (Exception e) {
					e.printStackTrace();
					setResult(FAIL);
				}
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
			fileRegular.close();
		} catch (IOException e) {
			// TODO Auto-generated catch block
		}
		file = null;
	}
}
