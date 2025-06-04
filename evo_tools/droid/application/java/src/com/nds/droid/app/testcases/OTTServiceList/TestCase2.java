package com.nds.droid.app.testcases.OTTServiceList;

import com.nds.core.FeatureNotSupportedException;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.FrontEndType;

/**
 * Set the front end mode of the system to SAT, create the service list and
 * check that all the services delivery type mask is DELIVERY_TYPE_SAT only
 **/

public class TestCase2 extends TestCase {
	private SystemManager sysMgr = null;
	private final static byte MAX_FRONT_END = 1;
	private ServiceSelector serviceSelector = null;
	private Service service = null;
	private ServiceList serviceList = null;
	boolean status = false;

	public boolean init(String sequenceId, TestCaseParam param) {
		serviceSelector = new ServiceSelector();
		sysMgr = SystemManager.getInstance();
		int[] frontEndType = new int[MAX_FRONT_END];
		int count = 0;
		TestLog.debug("###Inside OTT ServiceList TestCase2: init###");
		try {
			frontEndType[count] = FrontEndType.SATELLITE;
			sysMgr.selectFrontEndTypes(frontEndType);
			serviceList = serviceSelector
					.createServiceList(DVBServiceFilter.SVC_TYPE_ALL_MASK);
		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException");
			e.printStackTrace();
		} catch (InvalidServiceFilterException e) {
			TestLog.debug("InvalidServiceFilterException");
			e.printStackTrace();
		} catch (FeatureNotSupportedException e) {
			TestLog.debug("FeatureNotSupportedException");
			e.printStackTrace();
		} catch (IllegalArgumentException e) {
			TestLog.debug("IllegalArgumentException");
			e.printStackTrace();
		} catch (PersistentStoreException e) {
			TestLog.debug("PersistentStoreException");
			e.printStackTrace();
		}
		return true;
	}

	public void execute() {
		int index = -1;
		TestLog.debug("###Inside OTT ServiceList TestCase2: Execute###");
		if (!serviceList.isEmpty()) {
			TestLog.debug("Size of Service List is  = " + serviceList.size());
			status = true;
			for (index = 0; index < serviceList.size(); index++) {
				service = (Service) serviceList.elementAt(index);
				if (service.getAvailableDeliveryTypeMask() != Service.DELIVERY_TYPE_SATELLITE) {
					TestLog.debug("Service is not of SATELLITE Type");
					status = false;
					break;
				}
			}
			if (status == true) {
				setResult(PASS);
			} else {
				setResult(FAIL);
			}
		}
	}

	public void unInit() {
		TestLog.debug("###Inside OTT ServiceList TestCase2: unInit ###");
		serviceSelector = null;
		sysMgr = null;
		serviceList = null;
		service = null;
	}

}
