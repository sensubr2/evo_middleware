package com.nds.droid.app.testcases.downloadManager;

import java.util.Vector;

import com.nds.core.appstore.AppCatalog;
import com.nds.core.appstore.AppCatalogEvent;
import com.nds.core.appstore.AppCatalogListener;
import com.nds.core.appstore.AppDownloadEvent;
import com.nds.core.appstore.AppDownloadListener;
import com.nds.core.appstore.AppDownloadManager;
import com.nds.core.appstore.AppStoreException;
import com.nds.core.appstore.appinfo.ApplicationInfo;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* Download all application with transaction mode  enable  and delete all downloaded application*/
public class TestCase9 extends DSMCCTestCase implements AppDownloadListener{

	Vector appInfoVec = null;

	boolean deleletedAllApp = false;
	boolean catalogStatus = true;

	public boolean init(String sequenceId, TestCaseParam param) {
		AppDownloadManager.getInstance().deleteAll();
		appInfoVec = new Vector();
		super.init(sequenceId, param);
		return true;
	}
	
	public void execute() {

		TestLog.debug("executed started");
		if (deleletedAllApp) {
			TestLog.debug("app  deleted");
			TestLog.debug("Testacse pass");
			setResult(PASS);
		} else {
			TestLog.debug("Testcase fail");
			setResult(FAIL);
		}
		TestLog.debug(" Execute ends");
	}

	public void appDownloadEventReceived(AppDownloadEvent event) {
		AppCatalog downloadedCatalog = null;
		Listener listener = null;

		if (event.getDownloadStatus() == AppDownloadEvent.DOWNLOAD_COMPLETE) {
			TestLog.debug(" App Download is sucess");
			TestLog.debug("deleting all apps...");
			AppDownloadManager.getInstance().deleteAll();

			listener = new Listener();
			TestLog.debug("trying to open catalog from local data source...");

			downloadedCatalog = AppDownloadManager.getInstance().getCatalog();
			downloadedCatalog.addCatalogListener(listener);

			try {
				downloadedCatalog.open();
			} catch (AppStoreException e) {
				downloadedCatalog.removeCatalogListener(listener);
				TestLog.debug("AppStoreException " + e.getMessageId());
				deleletedAllApp = true;
				stall(0);
			}
		}
	}

	public void catalogEventRecieved(AppCatalogEvent event) {
		
		ApplicationInfo appInfoArr[] = null;
		TestLog.debug("TestCase9.catalogEventRecieved() "+event.getPageStatus());
		if (event.getPageStatus() == AppCatalogEvent.PAGE_ACQUIRED) {
			TestLog.debug("Page acquired");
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
				TestLog.debug("starting download...");
				AppDownloadManager.getInstance().installDownloadListener(this);
				try {
					AppDownloadManager.getInstance().download(appInfoArr, true);
				} catch (AppStoreException e) {
					TestLog.debug("download Exception " + e.getMessageId());
				}
			}
		} else if (event.getPageStatus() == AppCatalogEvent.PAGE_NOT_ACQUIRED) {
			TestLog.debug("Page Not acquired");
			catalogStatus = false;
		}
	}

	public void unInit() {
		TestLog.debug("unInit Start");
		AppDownloadManager.getInstance().installDownloadListener(null);
		appInfoVec.destroy();
		appInfoVec = null;
		super.unInit();
		TestLog.debug("unInit Ends");
	}

	class Listener implements AppCatalogListener {

		public void catalogEventRecieved(AppCatalogEvent event) {

			TestLog.debug("TestCase9.Listener.catalogEventRecieved "+event.getPageStatus());
			if (event.getPageStatus() == AppCatalogEvent.PAGE_NOT_ACQUIRED) {
				TestLog.debug("PAGE_NOT_ACQUIRED");
				deleletedAllApp = true;
			}else if (event.getPageStatus() == AppCatalogEvent.PAGE_ACQUIRED) {
				TestLog.debug("PAGE_ACQUIRED");
				deleletedAllApp = false;
			}else if(event.getPageStatus() == AppCatalogEvent.END_OF_CATALOG){
				event.getCatalog().removeCatalogListener(this);
				stall(0);
			}
		}
	}

}
