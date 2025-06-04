package com.nds.droid.app.testcases.downloadManager;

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

/* Download an apllication and Get Downloaded  Application catalog  */
public class TestCase8 extends DSMCCTestCase implements AppDownloadListener{

	boolean appDownloaded = false;
	boolean downloadedCatalog = false;
	boolean downloadStarted = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		AppDownloadManager.getInstance().deleteAll();
		super.init(sequenceId, param);
		return true;
	}
	
	public void execute() {
		TestLog.debug("executed started");

		if (downloadedCatalog) {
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
		AppCatalog downlodedAppCatalog = null;
		Listener list = new Listener();
		if (event.getDownloadStatus() == AppDownloadEvent.DOWNLOAD_COMPLETE) {
			TestLog.debug(" App Download is sucess");
			appDownloaded = true;
			downlodedAppCatalog = AppDownloadManager.getInstance().getCatalog();
			downlodedAppCatalog.addCatalogListener(list);
			try {
				downlodedAppCatalog.open();
			} catch (AppStoreException e) {
				TestLog.debug("AppStoreException " + e.getMessageId());
				downlodedAppCatalog.removeCatalogListener(list);
				stall(0);
			}
		} else {
			TestLog.debug(" App Download is failure");
			appDownloaded = false;
			stall(0);
		}
	}

	public void catalogEventRecieved(AppCatalogEvent event) {
		TestLog.debug("catalogEventRecieved "+event.getPageStatus());
		ApplicationInfo[] appInfoArray = null;
		if (event.getPageStatus() == AppCatalogEvent.PAGE_ACQUIRED && !downloadStarted) {
			TestLog.debug("Page acquired");
			appInfoArray = event.getCatalog().getPageData();
			for(int i=0; i< appInfoArray.length; i++){
				if(appInfoArray[i].getAppStorageInfo().isStorageRequired()){
					downloadStarted = true;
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

	public class Listener implements AppCatalogListener {

		public void catalogEventRecieved(AppCatalogEvent event) {
			TestLog.debug("TestCase8.Listener.catalogEventRecieved "+event.getPageStatus());
			
			if (event.getPageStatus() == AppCatalogEvent.PAGE_ACQUIRED) {
				downloadedCatalog = event.getCatalog().getPageData().length == 1;
			} else if (event.getPageStatus() == AppCatalogEvent.PAGE_NOT_ACQUIRED) {
				downloadedCatalog = false;
			}else if(event.getPageStatus() == AppCatalogEvent.END_OF_CATALOG){
				event.getCatalog().removeCatalogListener(this);
				stall(0);
			}
		}
	}

}
