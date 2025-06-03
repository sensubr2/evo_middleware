package com.nds.droid.app.testcases.downloadManager;

import com.nds.core.appstore.AppCatalogEvent;
import com.nds.core.appstore.AppDownloadEvent;
import com.nds.core.appstore.AppDownloadListener;
import com.nds.core.appstore.AppDownloadManager;
import com.nds.core.appstore.AppStoreException;
import com.nds.core.appstore.appinfo.ApplicationInfo;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* cancell all downloads */
public class TestCase12 extends DSMCCTestCase implements AppDownloadListener{

	boolean downloadCancell = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		AppDownloadManager.getInstance().deleteAll();
		super.init(sequenceId, param);
		return true;
	}
	public void execute() {

		TestLog.debug("executed started");
		if (downloadCancell) {
			TestLog.debug("downloadCanceled");
			setResult(PASS);
		} else {
			TestLog.debug("download not Cancell");
			setResult(FAIL);
		}

		TestLog.debug(" Execute ends");
	}

	public void appDownloadEventReceived(AppDownloadEvent event) {
		if (event.getDownloadStatus() == AppDownloadEvent.DOWNLOAD_COMPLETE) {
			downloadCancell = false;
			stall(0);
		}else if(event.getDownloadStatus() == AppDownloadEvent.DOWNLOAD_FAILED){
			downloadCancell = true;
			stall(0);
		}

	}

	public void catalogEventRecieved(AppCatalogEvent event) {
		ApplicationInfo appInfoArray[] = null;
		TestLog.debug("catalogEventRecieved "+event.getPageStatus());
		if (event.getPageStatus() == AppCatalogEvent.PAGE_ACQUIRED) {
			TestLog.debug("Page acquired : Now DownLoad started");
			event.getCatalog().removeCatalogListener(this);
			appInfoArray = event.getCatalog().getPageData();
			AppDownloadManager.getInstance().installDownloadListener(this);
			try {
				AppDownloadManager.getInstance().download(appInfoArray, false);
				TestLog.debug("cancelling download");
				AppDownloadManager.getInstance().cancelAllDownloads();
			} catch (AppStoreException e) {
				TestLog.debug("AppStoreException " + e.getMessageId());
				downloadCancell = false;
				stall(0);
			}
		} else if (event.getPageStatus() == AppCatalogEvent.PAGE_NOT_ACQUIRED) {
			TestLog.debug("Page not aquries");
			downloadCancell = false;
		} else if (event.getPageStatus() == AppCatalogEvent.END_OF_CATALOG) {
			event.getCatalog().removeCatalogListener(this);
		}
	}

	public void unInit() {
		TestLog.debug("unInit Start");
		AppDownloadManager.getInstance().installDownloadListener(null);
		super.unInit();
		TestLog.debug("unInit Ends");
	}
}
