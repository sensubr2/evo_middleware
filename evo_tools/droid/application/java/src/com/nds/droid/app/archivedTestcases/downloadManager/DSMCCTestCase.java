package com.nds.droid.app.testcases.downloadManager;

import java.net.URL;

import com.nds.core.appstore.AppCatalog;
import com.nds.core.appstore.AppCatalogListener;
import com.nds.core.appstore.AppStoreException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.LinkageService;
import com.nds.epg.si.service.ServiceNotFoundException;

/**
 * Base class for all ACM test cases that require tunning to a service to
 * download application files from DSMCC.
 * 
 */
public abstract class DSMCCTestCase extends TestCase implements
		AppCatalogListener {

	TestCaseParam tcp = null;

	String transientCataligURL = null;

	int waitingTime;
	int pageSize;

	/**
	 * Since all downloads require catalog created from pait.xml, the init(...)
	 * method has been implemented to get service dvb url from NIT linkage
	 * descriptor and to create a catalog.
	 */
	public boolean init(String sequenceId, TestCaseParam param) {
		int linkageType = 0;
		AppCatalog appCatalog = null;

		TestLog.debug("init started");
		tcp = param;
		pageSize = ParameterExtractor.getIntParamValue(tcp, "pageSize");
		waitingTime = ParameterExtractor.getIntParamValue(tcp, "waitingTime");
		linkageType = ParameterExtractor.getIntParamValue(tcp, "linkageType");
		LinkageService lServices[] = null;

		try {
			TestLog.debug("linkage services for table ["
					+ SIManager.TABLE_TYPE_NIT + "], linkage type ["
					+ linkageType + "]");
			lServices = SIManager.getInstance().getLinkageServices(
					SIManager.TABLE_TYPE_NIT, linkageType);
			if (lServices != null && lServices.length > 0) {
				DVBServiceLocator loc = (DVBServiceLocator) lServices[0]
						.getLocator();
				URL url = loc.toURL();
				String transientCataligURL = url.toString() + "/pait.xml";
				this.transientCataligURL = transientCataligURL;

				appCatalog = new AppCatalog(transientCataligURL);
				appCatalog.setPageSize(pageSize);
				appCatalog.addCatalogListener(this);
				try {
					appCatalog.open();
					stall(waitingTime);
				} catch (AppStoreException e) {
					appCatalog.removeCatalogListener(this);
					setResult(FAIL);
					TestLog.debug("AppStoreException for open catalog"
							+ e.getMessageId());
				}
			}
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException message " + e.getMessage());
		} catch (ServiceNotFoundException e) {
			TestLog.debug("ServiceNotFoundException id " + e.getMessageId()
					+ "message " + e.getMessage());
		}

		TestLog.debug("init ended");
		return true;
	}

	public void unInit() {
		TestLog.debug("unInit Start");

		tcp = null;
		transientCataligURL = null;
		
		TestLog.debug("unInit Ends");
	}
}
