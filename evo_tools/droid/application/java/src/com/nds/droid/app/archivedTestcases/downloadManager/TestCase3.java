package com.nds.droid.app.testcases.downloadManager;

import com.nds.core.appstore.AppDownloadEvent;
import com.nds.core.appstore.AppDownloadListener;
import com.nds.core.appstore.AppDownloadManager;
import com.nds.core.appstore.AppStoreException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* pass  null app info  and try to download if exception raised than TestCase pass*/
public class TestCase3 extends TestCase implements AppDownloadListener{
	boolean appDownloaded = false;
	boolean exceptionRaised = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		int waitingTime = ParameterExtractor.getIntParamValue(param, "waitingTime");
		AppDownloadManager.getInstance().deleteAll();
		AppDownloadManager.getInstance().installDownloadListener(this);
		
		try {
			AppDownloadManager.getInstance().download(null);
			stall(waitingTime);
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException " + e.getMessage());
			exceptionRaised = true;
			stall(0);
		} catch (AppStoreException e) {
			TestLog.debug("AppStroreExpection  " + e.getMessageId());
			exceptionRaised = true;
			stall(0);
		}
		return true;
	}
	
	public void execute() {
		TestLog.debug("executed started");
		if (exceptionRaised) {
			TestLog.debug("exception raised");
			TestLog.debug("Testcase pass");
			setResult(PASS);
			stall(0);
		} else {
			TestLog.debug("exception not raised");
			TestLog.debug("testcase fail");
			setResult(FAIL);
		}
		TestLog.debug(" Execute ends");
	}

	public void appDownloadEventReceived(AppDownloadEvent event) {
		if (event.getDownloadStatus() == AppDownloadEvent.DOWNLOAD_COMPLETE) {
			TestLog.debug(" App Download is sucess");
			appDownloaded = true;
			stall(0);
		} else {
			TestLog.debug(" App Download is failure");
			appDownloaded = false;
			stall(0);
		}
	}

	public void unInit() {
		TestLog.debug("unInit Start");
		AppDownloadManager.getInstance().installDownloadListener(null);
		TestLog.debug("unInit Ends");
	}
}
