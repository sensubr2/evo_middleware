/* ***************************************************************************
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name        	:  NDS Core EPG Engine
 *  Task/Module Name  :  Blocked service
 *  File Name           	:  TestCase15.java
 *  Author              	:  ashwinn
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.blockedService;

import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.util.TestLog;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.system.persistentstore.PersistentStoreManager;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.DVBServiceList;
import com.nds.core.ObjectNotCreatedException;

/* Remove a service which is already removed: 
 Not able to delete service : Test Case passed */

public class BlockedServiceTestCase15 extends TestCase implements BlockedServiceParams {

	ServiceSelector serviceSelector = null;

	ServiceListFactory serviceListFactory = null;

	EPGServiceList epgServiceList = null;

	EPGServiceListFilter epgServiceListFilter = null;

	CompositeServiceFilter compositeServiceFilter = null;

	PersistentStoreManager persistentStoreManager = null;

	DVBService service1 = null;

	DVBService service2 = null;

	DVBServiceList serviceList = null;
	
	private boolean passed;
	
	public boolean init(String SequenceId, TestCaseParam param) {

		TestLog.debug("Entering TestCase15: init ");

		boolean removeAll = false;

		boolean isAdded = false;

		boolean retValue = true;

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

			TestLog.debug("Create composite filter");
			compositeServiceFilter = CompositeServiceFilter
					.getCompositeServiceFilter();

			TestLog.debug("Add epgserviceservicefilter to composite filter");
			isAdded = compositeServiceFilter.add(epgServiceListFilter);

			if (!isAdded)
			{
				TestLog.debug("epgserviceservicefilter to composite filter");
				return false;
			}
			TestLog.debug("Create servicelistfactory");
			serviceListFactory = ServiceListFactory.getInstance();

			TestLog.debug("Get epgservicelist");
			epgServiceList = serviceListFactory
					.getEPGServiceList(compositeServiceFilter);

			persistentStoreManager = PersistentStoreManager.getInstance();

			removeAll = epgServiceList.removeAll();

			if (removeAll)
			{
				TestLog.debug("Removed all blocked channel");
				TestLog.debug("commit");
				persistentStoreManager
						.commit(EPGServiceList.LIST_CATEGORY_BLOCK);
			}
			else
			{
				TestLog
						.debug("Couldnt remove all blocked channels / list is empty");
				return false;
			}

		} catch (InvalidParameterException e) {
			TestLog.debug("Invalid parameter exception in init");
			retValue = false;
		} catch (ObjectNotCreatedException e) {
			TestLog.debug("ObjectNotCreatedException in init");
			retValue = false;
		} catch (PersistentStoreException e) {
			TestLog.debug("PersistentStoreException in init");
			retValue = false;
		}
		return retValue;
	}

	public void execute() {

		boolean addService1 = false;

		boolean addService2 = false;

		boolean removeService = false;

		boolean removeService1=false;
		TestLog.debug("Entering TestCase15: execute ");

		try {

			TestLog.debug("serviceSelector = new ServiceSelector()");
			serviceSelector = new ServiceSelector();

			TestLog.debug("Setting DVBService type DIGITAL_TV_MASK");
			serviceList = (DVBServiceList) serviceSelector
					.createServiceList(DVBServiceFilter.SVC_TYPE_DIGITAL_TV_MASK);

			TestLog.debug("Service list size : " + serviceList.size());

			if (serviceList.size() > 1) 
			{
				service1 = (DVBService) serviceList.elementAt(0);
				service2 = (DVBService) serviceList.elementAt(1);
				addService1 = epgServiceList.add(service1);
				addService2 = epgServiceList.add(service2);
			}
            else
            {
				TestLog.debug("NULL service. Testcase failed");
				
			}

			if (addService1 && addService2)
			{
				TestLog.debug("Service added to blocked list : "
						+ service1.getServiceChannelNumber() + " and  "
						+ service2.getServiceChannelNumber());
				persistentStoreManager
						.commit(EPGServiceList.LIST_CATEGORY_BLOCK);

				TestLog
						.debug("Blocked list size is : "
								+ epgServiceList.size());

				TestLog.debug("Removing a service ");

				TestLog.debug("Service to be removed : "
						+ service2.getServiceChannelNumber() + " name : "
						+ service2.getServiceName());

				removeService = epgServiceList.remove(service2);

				TestLog.debug("Blocked service list size is : "
						+ epgServiceList.size());

			}
			else
			{
				TestLog.debug("Service not added to blocked list");
			}

			if (removeService)
			{
				persistentStoreManager
						.commit(EPGServiceList.LIST_CATEGORY_BLOCK);
				TestLog.debug("Service removed from the blocked list");

				TestLog.debug("Trying to remove already removed service : "
						+ service2.getServiceChannelNumber());
				/*Trying to remove already removed service*/

				removeService1 = epgServiceList.remove(service2);

			}
			else
			{
				TestLog.debug("Unable to remove :  Testcase failed");
				
			}
			if(removeService1==true)
			{
              TestLog.debug("Test case failed");
            }
			else
			{
		    	passed=true;
		    }

		} catch (IndexOutOfBoundsException e) {
			TestLog
					.debug("IndexOutOfBoundsException : RunTime exception ");
		} catch (Exception e) {
			TestLog.debug("ERR: General Exception: " + e.getMessage());
		}
	}

	public void unInit() {

		boolean removeAll = false;

		TestLog.debug("Entering TestCase15: unInit");

		if(passed==true)
		{
			setResult(PASS);
		}
		else
		{
			setResult(FAIL);
		}
		try {

			if (epgServiceList != null) 
			{
				removeAll = epgServiceList.removeAll();

				if (removeAll)
				{
					TestLog.debug("Removed all blocked channel");
					persistentStoreManager
							.commit(EPGServiceList.LIST_CATEGORY_BLOCK);
				} 
				else
				{
					TestLog.debug("Couldnt remove all blocked channels");
				}

			}

		} catch (PersistentStoreException e) {
			TestLog.debug("PersistentStoreException in uninit");
		} catch (InvalidParameterException e) {
            TestLog.debug("ERR: Invalid Parameter : " + e.getMessage());
        }

		if (epgServiceList != null)
		{
			TestLog.debug("Destroying EPG service list");
			epgServiceList.destroy();
			epgServiceList = null;
		}

		TestLog.debug("servicelistfactory = null");
		serviceListFactory = null;

		TestLog.debug("epgservicelistfilter = null");
		epgServiceListFilter = null;

		TestLog.debug("compositeservicelistfilter = null");
		compositeServiceFilter = null;

		TestLog.debug("persistentstoremanager = null");
		persistentStoreManager = null;

		TestLog.debug("End TestCase15");

	}
}
