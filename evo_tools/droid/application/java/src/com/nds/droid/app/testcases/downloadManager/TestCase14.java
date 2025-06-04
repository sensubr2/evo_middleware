package com.nds.droid.app.testcases.downloadManager;

import com.nds.core.appstore.AppCatalogEvent;
import com.nds.core.appstore.AppDownloadEvent;
import com.nds.core.appstore.AppDownloadListener;
import com.nds.core.appstore.AppDownloadManager;
import com.nds.core.appstore.AppStoreException;
import com.nds.core.appstore.appinfo.ApplicationInfo;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/*  start downloading more than one applications at time */
public class TestCase14 extends DSMCCTestCase implements AppDownloadListener{

	private int numOfApps=0, numOfDownloadedApps=0;

	public boolean init(String sequenceId, TestCaseParam param) {
		AppDownloadManager.getInstance().deleteAll();

		super.init(sequenceId, param);
		return true;
	}

	public void execute() {
		TestLog.debug("executed started");
		if (numOfApps == numOfDownloadedApps) {
			TestLog.debug("Download Complete");
			setResult(PASS);
			if(numOfApps <2){
				TestLog.debug("WARNING : total number of downloadable apps is ["+numOfApps+"]. There must be atleast 2 apps for download to justify this testcase.");
			}
		} else {
			TestLog.debug("Download fail");
			setResult(FAIL);
		}

		TestLog.debug(" Execute ends");
	}

	public void appDownloadEventReceived(AppDownloadEvent event) {

		TestLog.debug(" Application Download status :"
				+ event.getDownloadStatus());
		if (event.getDownloadStatus() == AppDownloadEvent.DOWNLOAD_COMPLETE) {
			TestLog.debug(" App Download is sucess");
			numOfDownloadedApps++;
			if (numOfApps == numOfDownloadedApps) {
				stall(0);
			}
		} else {
			TestLog.debug(" App Download is failure");
			stall(0);
		}

	}

	public void catalogEventRecieved(AppCatalogEvent event) {
		
		ApplicationInfo appInfoArr[] = null;
		
		TestLog.debug("catalogEventRecieved "+event.getPageStatus());

			if (event.getPageStatus() == AppCatalogEvent.START_OF_CATALOG) {
				AppDownloadManager.getInstance().installDownloadListener(this);
			}else if (event.getPageStatus() == AppCatalogEvent.PAGE_ACQUIRED) {
			TestLog.debug("Page acquired");
			appInfoArr = event.getCatalog().getPageData();
			for(int i=0; appInfoArr != null && i < appInfoArr.length; i++){
				if(appInfoArr[i].getAppStorageInfo().isStorageRequired()){
					numOfApps++;
					try {
						TestLog.debug("downloading app number "+numOfApps);
						AppDownloadManager.getInstance().download(appInfoArr[i]);
					} catch (AppStoreException e) {
						TestLog.debug("download Exception " + e.getMessageId());
					}
				}
			}
			event.getCatalog().acquireNextPage();
		}else if (event.getPageStatus() == AppCatalogEvent.END_OF_CATALOG) {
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
