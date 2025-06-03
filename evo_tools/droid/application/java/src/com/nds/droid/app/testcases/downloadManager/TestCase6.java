package com.nds.droid.app.testcases.downloadManager;

import com.nds.core.appstore.AppDownloadEvent;
import com.nds.core.appstore.AppDownloadListener;
import com.nds.core.appstore.AppDownloadManager;
import com.nds.core.appstore.AppStoreException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* downlaod  application by passing null with transactio disable*/
public class TestCase6 extends TestCase implements AppDownloadListener{
	boolean appDownloaded = false;
	boolean exceptionRaised = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("init started");
		int waitingTime = ParameterExtractor.getIntParamValue(param, "waitingTime");

		AppDownloadManager.getInstance().deleteAll();
		try {
			TestLog.debug("starting download...");
			AppDownloadManager.getInstance().download(null, false);
			stall(waitingTime);
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException "+e.getMessage());
			exceptionRaised = true;
			stall(0);
		} catch (AppStoreException e) {
			TestLog.debug("download Exception " + e.getMessageId());
			exceptionRaised = true;
			stall(0);
		}
		TestLog.debug("init ended");
		return true;
	}
	
	public void execute() {
		TestLog.debug("executed started");
		if (exceptionRaised && !appDownloaded) {
			TestLog.debug("exception raised");
			TestLog.debug("testcase pass");
			setResult(PASS);

		} else {
			TestLog.debug("exception Not raised testcase fail exceptionRaised "+exceptionRaised+", appDownloaded "+appDownloaded);
			setResult(FAIL);
		}

		TestLog.debug(" Execute ends");
	}

	public void appDownloadEventReceived(AppDownloadEvent event) {
		TestLog.debug(" Application Download status :"
				+ event.getDownloadStatus());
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
