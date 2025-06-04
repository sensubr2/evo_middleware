package com.nds.droid.app.testcases.downloadManager;

import java.util.Vector;

import com.nds.core.appstore.AppCatalogEvent;
import com.nds.core.appstore.AppDownloadEvent;
import com.nds.core.appstore.AppDownloadListener;
import com.nds.core.appstore.AppDownloadManager;
import com.nds.core.appstore.AppStoreException;
import com.nds.core.appstore.appinfo.ApplicationInfo;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* Download all downloadable applications of catalog in transanction mode on and get last download time  */
public class TestCase10 extends DSMCCTestCase implements AppDownloadListener{

	Vector appInfoVec = null;

	boolean appDownloaded = false;
	boolean catalogStatus = true;
	boolean timeAcquired = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		AppDownloadManager.getInstance().deleteAll();
		appInfoVec = new Vector();
		super.init(sequenceId, param);
		return true;
	}
	
	public void execute() {
		TestLog.debug("executed started");
		if (timeAcquired) {
			TestLog.debug("got last download time");
			setResult(PASS);
		} else {
			TestLog.debug("did not get last download time.");
			setResult(FAIL);
		}

		TestLog.debug(" Execute ends");
	}

	public void appDownloadEventReceived(AppDownloadEvent event) {
		if (event.getDownloadStatus() == AppDownloadEvent.DOWNLOAD_COMPLETE) {
			TestLog.debug(" App Download is sucess");
			appDownloaded = true;
			try {
				int time = AppDownloadManager.getInstance().getLastDownloadTime();
				if (time > 0) {
					timeAcquired = true;
				} else {
					timeAcquired = false;
				}

			} catch (AppStoreException e) {
				TestLog.debug("AppStoreException" + e.getMessageId());
			}
			stall(0);
		} else {
			TestLog.debug(" App Download is failure");
			appDownloaded = false;
			stall(0);
		}

	}

	public void catalogEventRecieved(AppCatalogEvent event) {
		
		ApplicationInfo appInfoArr[] = null;
		
		TestLog.debug("catalogEventRecieved");
		if (event.getPageStatus() == AppCatalogEvent.PAGE_ACQUIRED) {
			TestLog.debug("Page acquired : Now DownLoad started");
			appInfoArr = event.getCatalog().getPageData();
			for(int i=0; appInfoArr != null && i < appInfoArr.length; i++){
				if(appInfoArr[i].getAppStorageInfo().isStorageRequired()){
					appInfoVec.addElement(appInfoArr[i]);
				}
			}
			event.getCatalog().acquireNextPage();
			
		} else if (event.getPageStatus() == AppCatalogEvent.END_OF_CATALOG) {
			TestLog.debug("END_OF_CATALOG");
			event.getCatalog().removeCatalogListener(this);
			if (catalogStatus) {
				appInfoArr = new ApplicationInfo[appInfoVec.size()];
				for(int i=0; i<appInfoArr.length; i++){
					appInfoArr[i] = (ApplicationInfo)appInfoVec.elementAt(i);
				}
				AppDownloadManager.getInstance().installDownloadListener(this);
				try {
					AppDownloadManager.getInstance().download(appInfoArr, true);
					TestLog.debug("down load start");
				} catch (AppStoreException e) {
					TestLog.debug("download Exception " + e.getMessageId());
				}
			}
		} else if (event.getPageStatus() == AppCatalogEvent.PAGE_NOT_ACQUIRED) {
			TestLog.debug("Page Not acquired");
			catalogStatus = false;
		}
		TestLog.debug("End  catalogEventRecieved callback");
	}

	public void unInit() {
		TestLog.debug("unInit Start");
		AppDownloadManager.getInstance().installDownloadListener(null);
		appInfoVec.destroy();
		appInfoVec = null;
		super.unInit();
		TestLog.debug("unInit Ends");
	}
}
