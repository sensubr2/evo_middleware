package com.nds.droid.app.testcases.blockedService;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.service.DVBService;

/* Create second blocked list using different service mask without destroying first */

public class BlockedServiceTestCase17 extends TestCase implements BlockedServiceParams {

	private EPGServiceListFilter firstFilter;
	private CompositeServiceFilter firstCompositeFilter;
	private ServiceListFactory serviceListFactory;
	private EPGServiceList firstList;
	private boolean isAdded;
	private EPGServiceListFilter secondFilter;
	private CompositeServiceFilter secondCompositeFilter;
	private EPGServiceList secondList;
	private boolean passed; 
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug("Entering TestCase17: init ");

		boolean retValue = true;

		try {

			TestLog.debug("Creating epgservicelistfilter");
			firstFilter = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();

			TestLog.debug("Setting networktype broadcaster network");
			firstFilter
					.setNetworkType(EPGServiceListFilter.NETWORK_TYPE_BROADCASTER_NETWORK);

			TestLog.debug("Setting List type AUTO");
			firstFilter.setListType(EPGServiceListFilter.LIST_TYPE_AUTO);

			TestLog.debug("Set servicetype mask as digital TV");
			firstFilter.setDVBServiceTypeMask(DVBService.SVC_TYPE_DIGITAL_TV);

			TestLog.debug("Set block");
			
			firstFilter.setBlock(EPGServiceListFilter.BLOCK);

			TestLog.debug("Create composite filter");
			firstCompositeFilter = CompositeServiceFilter
					.getCompositeServiceFilter();

			TestLog.debug("Add epgserviceservicefilter to composite filter");
			isAdded = firstCompositeFilter.add(firstFilter);

			if (!isAdded) 
			{
				TestLog
						.debug("epgservicefilter not added to compositeservicefilter");
				return false;
			}

			TestLog.debug("Create servicelistfactory");
			serviceListFactory = ServiceListFactory.getInstance();

			TestLog.debug("Get epgservicelist");
			firstList = serviceListFactory
					.getEPGServiceList(firstCompositeFilter);

		} catch (InvalidParameterException e) {
			TestLog.debug("Invalid parameter exception in init");
			retValue = false;
		} catch (ObjectNotCreatedException e) {
			TestLog.debug("ObjectNotCreatedException in init");
			retValue = false;
		}

		return retValue;

	}

	public void execute() {

		TestLog.debug("Inside execute : ");

		try {
			TestLog.debug("Creating epgservicelistfilter");
			secondFilter = (EPGServiceListFilter) EPGServiceListFilter
					.getEPGServiceListFilter();

			TestLog.debug("Setting networktype broadcaster network");
			secondFilter
					.setNetworkType(EPGServiceListFilter.NETWORK_TYPE_BROADCASTER_NETWORK);

			TestLog.debug("Setting List type AUTO");
			secondFilter.setListType(EPGServiceListFilter.LIST_TYPE_AUTO);

			TestLog.debug("Set servicetype mask as digital radio");
			secondFilter
					.setDVBServiceTypeMask(DVBService.SVC_TYPE_DIGITAL_RADIO);

			TestLog.debug("Set block");
			/*Setting block with different Service Mask */
			secondFilter.setBlock(EPGServiceListFilter.BLOCK);

			TestLog.debug("Create composite filter");
			secondCompositeFilter = CompositeServiceFilter
					.getCompositeServiceFilter();

			TestLog.debug("Add epgserviceservicefilter to composite filter");
			isAdded = secondCompositeFilter.add(secondFilter);

			if (!isAdded) 
			{
				TestLog
						.debug("epgservicefilter not added to compositeservicefilter");
				
            }
			else
			{
				TestLog.debug("Get second epgservicelist");
				secondList = serviceListFactory
						.getEPGServiceList(secondCompositeFilter);
            }

		} catch (InvalidParameterException e) {
			TestLog.debug("InvalidParameterException " + e.getMessage());
			
        } catch (ObjectNotCreatedException e) {
			TestLog.debug("ObjectNotCreatedException " + e.getMessage());
			TestLog.debug("Testcase passed");
			passed=true;
		}
      }

	public void unInit() {

		TestLog.debug("Inside uninit()");
		
		if(passed==true)
		{
			setResult(PASS);
		}
		else
		{
			setResult(FAIL);
		}
		if (firstList != null)
		{
			firstList.destroy();
			firstList = null;
		}
		firstList = null;
		secondList = null;
		firstFilter = null;
		secondFilter = null;
		firstCompositeFilter = null;
		secondCompositeFilter = null;

	}
}
