package com.nds.droid.app.testcases.downloadManager;

import com.nds.core.appstore.AppDownloadManager;
import com.nds.core.appstore.AppStoreException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* get last download  time of an application when there is no application downladed*/
public class TestCase11 extends TestCase {
	int timeToDownload = 0;
	boolean exceptionRaised;

	public boolean init(String sequenceId, TestCaseParam param) {
		AppDownloadManager.getInstance().deleteAll();
		try {
			timeToDownload = AppDownloadManager.getInstance().getLastDownloadTime();
			exceptionRaised = false;
		} catch (AppStoreException e) {
			TestLog.debug("AppStoreException" + e.getMessageId());
			exceptionRaised = true;
		}
		return true;
	}

	public void execute() {
		if (exceptionRaised) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
	}

	public void unInit() {
	}
}
