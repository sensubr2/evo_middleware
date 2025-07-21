package com.nds.droid.app.testcases.downloadManager;

import com.nds.core.appstore.AppCatalogEvent;
import com.nds.core.appstore.AppDownloadEvent;
import com.nds.core.appstore.AppDownloadListener;
import com.nds.core.appstore.AppDownloadManager;
import com.nds.core.appstore.AppStoreException;
import com.nds.core.appstore.appinfo.ApplicationInfo;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* Download  first  application  from the list*/
public class TestCase1 extends DSMCCTestCase implements AppDownloadListener {

	boolean appDownloaded = false;

	int downloadingApplicationID;
	int downloadedApplicationID;

	public boolean init(String sequenceId, TestCaseParam param) {
		AppDownloadManager.getInstance().deleteAll();
		super.init(sequenceId, param);
		return true;
	}
	
	public void execute() {
		if (appDownloaded) {
			TestLog.debug("appDownloded");
			TestLog.debug("Download Complete");
			setResult(PASS);
		} else {
			TestLog.debug("Download fail");
			setResult(FAIL);
		}

		TestLog.debug(" Execute ends");
	}

	public void appDownloadEventReceived(AppDownloadEvent event) {
		if (event.getDownloadStatus() == AppDownloadEvent.DOWNLOAD_COMPLETE) {
			TestLog.debug(" App Download is sucess");

			downloadedApplicationID = event.getAppInfos()[0].getID();

			if (downloadedApplicationID == downloadingApplicationID) {
				appDownloaded = true;
			} else {
				TestLog.debug("downloaded application is not the requested application");
				appDownloaded = false;

			}
			stall(0);
		} else {
			TestLog.debug(" App Download is failure");
			appDownloaded = false;
			stall(0);
		}
	}

	public void catalogEventRecieved(AppCatalogEvent event) {
		ApplicationInfo[] appInfoArray = null;
		boolean downloadStarted = false;
		TestLog.debug("catalogEventRecieved "+event.getPageStatus());
		if (event.getPageStatus() == AppCatalogEvent.PAGE_ACQUIRED) {
			TestLog.debug("Page acquired");
			appInfoArray = event.getCatalog().getPageData();
			for(int i=0; i< appInfoArray.length; i++){
				if(appInfoArray[i].getAppStorageInfo().isStorageRequired()){
					downloadStarted = true;
					downloadingApplicationID = appInfoArray[i].getID();
					AppDownloadManager.getInstance().installDownloadListener(this);
					try {
						TestLog.debug("starting download...");
						AppDownloadManager.getInstance().download(appInfoArray[i]);
					} catch (AppStoreException e) {
						TestLog.debug("AppStoreException " + e.getMessageId());
					}
					break;
				}
			}
			if(downloadStarted){
				event.getCatalog().removeCatalogListener(this);
			}else{
				event.getCatalog().acquireNextPage();
			}
		} else if (event.getPageStatus() == AppCatalogEvent.PAGE_NOT_ACQUIRED) {
			TestLog.debug("Page Not acquired");
			setResult(FAIL);
			appDownloaded = false;
		}else if(event.getPageStatus() == AppCatalogEvent.END_OF_CATALOG){
			TestLog.debug("END_OF_CATALOG");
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
