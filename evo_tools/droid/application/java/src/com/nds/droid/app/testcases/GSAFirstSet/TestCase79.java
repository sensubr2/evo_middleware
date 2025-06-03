package com.nds.droid.app.testcases.GSAFirstSet;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.globalsearch.GlobalSearchFilter;

/* validate  subscriptionEntitlement  api of GlobalSearchFilter  by passing  valid value   */
public class TestCase79 extends TestCase {

	private GlobalSearchFilter gsFilter = null;
	private boolean subscriptionEntitlementEnabled;

	private boolean getSubscriptionEntitlement;
	private boolean status;

	public boolean init(String sequenceId, TestCaseParam param) {
		gsFilter = GlobalSearchFilter.getGlobalSearchFilter();
		subscriptionEntitlementEnabled = true;

		try {
			gsFilter.subscriptionEntitlement(subscriptionEntitlementEnabled);
			TestLog.debug("subscriptionEntitlementEnabled seted");
			status = true;
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException : while setting subscriptionEntitlementEnabled"
							+ e.getMessage());
			status = false;
		}
		return status;

	}

	public void execute() {

		try {
			getSubscriptionEntitlement = gsFilter.getSubscriptionEntitlement();
		} catch (IllegalArgumentException e) {
			TestLog
					.debug("IllegalArgumentException : while getting subscriptionEntitlementEnabled"
							+ e.getMessage());
		}
		if (subscriptionEntitlementEnabled == getSubscriptionEntitlement) {
			setResult(PASS);
			TestLog.debug("TestCase Pass");
		} else {
			setResult(FAIL);
			TestLog.debug("TestCase Fail Excepted behaviour: subscriptionEntitlementEnabled="
					+ subscriptionEntitlementEnabled + " actuall behaviour is" + getSubscriptionEntitlement);

		}
	}

	public void unInit() {
		TestLog.debug("Un init");
		gsFilter = null;
	}
}
