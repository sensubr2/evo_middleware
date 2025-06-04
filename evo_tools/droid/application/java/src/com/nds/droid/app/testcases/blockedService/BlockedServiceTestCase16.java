package com.nds.droid.app.testcases.blockedService;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.si.service.DVBService;

/* Using the same filter, add block and favourite */
public class BlockedServiceTestCase16 extends TestCase implements BlockedServiceParams {

	private EPGServiceListFilter epgServiceListFilter;
	
	private boolean passed;

	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.debug("Entering TestCase16: init ");

		return true;
	}

	public void execute() {

		TestLog.debug("Inside testcase16 execute");

		try {

			TestLog.debug("Creating epgservicelistfilter");
			epgServiceListFilter = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();

			TestLog.debug("Setting networktype broadcaster network");
			epgServiceListFilter
					.setNetworkType(EPGServiceListFilter.NETWORK_TYPE_BROADCASTER_NETWORK);

			TestLog.debug("Setting List type AUTO");
			epgServiceListFilter
					.setListType(EPGServiceListFilter.LIST_TYPE_AUTO);

			TestLog.debug("Set block");
			epgServiceListFilter.setBlock(EPGServiceListFilter.BLOCK);
			TestLog
					.debug("Set favourite user filter in the same filter as blocked");
			/*Same filter used for blocked and favorites*/
			epgServiceListFilter.setUserID(DVBService.FAVOURITE_USER_ID_1);

			
			TestLog.debug("Testcase failed");

		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException " + e.getMessage());
			passed=true;
			TestLog.debug("TestCase passed");
        } catch (Exception e) {
			TestLog.debug("General exception " + e.getMessage());
		}
      }

	public void unInit() {

		TestLog.debug("inside TestCase16 uninit()");
		
		if(passed==true)
		{
			setResult(PASS);
		}
		else
		{
		    setResult(FAIL);	
		}

		epgServiceListFilter = null;

		TestLog.debug("End TestCase16");
	}
}
