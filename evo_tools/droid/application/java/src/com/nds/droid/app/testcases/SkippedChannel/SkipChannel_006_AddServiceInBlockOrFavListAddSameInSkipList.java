/*****************************************************************************
 *  Copyright (c) 2009  : CISCO Video Technologies Pvt. Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  EPG Engine DROID
 *  Task/Module Name   		:  SkippedChannel
 *  File Name               :  SkipChannel_006_AddServiceInBlockOrFavListAddSameInSkipList.java
 *  Author                  :  Asif Kamal
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.SkippedChannel;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceListHelper;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.user.UserManager;

/*
 *add a service in the blocked/favorite service list, then add the same service in the "skip services list" 
 *and check the blocked/favorite list
 *
 * Steps
 * ::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 * remove all block/favorite services
 * add service to block/favorite list
 * remove all skip services 
 * add same service to skip list 
 * create skip list 
 * after adding service to skip list, refresh block/favorite list
 * create block/favorite list
 * pass the testcase if after adding service to skip list, is not present in the block/favorite list
 * :::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::::
 * 
 */

public class SkipChannel_006_AddServiceInBlockOrFavListAddSameInSkipList extends TestCase {

	private String testCaseName = "SkipChannel_006_AddServiceInBlockOrFavListAddSameInSkipList";
	SkipServiceHelper skipServiceHelper = null;
	TestCaseParam tcp = null;
	EPGServiceList serviceList = null;
	DVBService service = null;
	DVBService serviceForBlockFavMatch = null;
    EPGServiceList epgServiceListForBlockFav = null;
    EPGServiceList epgServiceListForSkipped = null;
    DVBService serviceForSkippedMatch = null;
    ServiceListHelper serviceListHelper = null;
    private boolean result = false;
    private int blockFavMask = 0;
    
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
		.debug(testCaseName + "  init() : Start ");
		 tcp = param;
	     boolean status = false;
	     try {
	    	 skipServiceHelper = new SkipServiceHelper();
	    	 serviceListHelper = new ServiceListHelper();
	    	 blockFavMask = ParameterExtractor
	    	 				.getIntParamValue(tcp, "BlockFavMaskValue");
            switch(blockFavMask) {
            case SkippedChannelSuite.BLOCK_MASK:
            	serviceListHelper.removeAllBlockedServices();
            	TestLog
           		.debug("removed all blocked services");
            	 break;
            case SkippedChannelSuite.FAV_MASK:
            	skipServiceHelper.removeAllFavorites();
            	TestLog
           		.debug("removed all fav services");
            	break;
            }
           
            /*
             *creating the service list and adding service to block and fav list
             */
            serviceList =  serviceListHelper
            				.getDigitalTvServiceList();
            TestLog
            .debug("Service list size : " + serviceList.size());
            if ((serviceList != null)
            		&& (serviceList.size() > SkippedChannelSuite.ZERO_VALUE_MASK)) {
				service = (DVBService) serviceList
							.get(SkippedChannelSuite.ZERO_INDEX_MASK);
				} else {
					/*FAIL THE TEST CASE */
					TestLog.debug("Service lit is empty. Testcase failed");
				}
	            if (service != null) {
	            	switch(blockFavMask) {
	            	case SkippedChannelSuite.BLOCK_MASK:
	            		serviceListHelper
	            			.addServiceToBlockedList(service);
	            		epgServiceListForBlockFav = serviceListHelper.getBlockedServiceList();
	            		break;
	            	case SkippedChannelSuite.FAV_MASK:
	            		skipServiceHelper
	            			.addServiceToFavoriteList(service);
	            		epgServiceListForBlockFav = skipServiceHelper.getFavoriteServiceList();
	            		break;
	            	}
	                TestLog
	                .debug("Current Channel number added to block/fav list : "
	                		+ service.getServiceChannelNumber());
	                /*
	                 *checking  epgServiceListForBlockFav value after adding service
	                 */
	                if((epgServiceListForBlockFav!= null) 
	                		&& (epgServiceListForBlockFav.size() > SkippedChannelSuite.ZERO_VALUE_MASK)) {
	                	TestLog
	                	.debug("after adding block/fav  list is : "+epgServiceListForBlockFav.size());
	                	serviceForBlockFavMatch = (DVBService) epgServiceListForBlockFav
	                								.get(SkippedChannelSuite.ZERO_INDEX_MASK);
	                	if(service.getServiceChannelNumber() == serviceForBlockFavMatch.getServiceChannelNumber()) {
	                		status = true;
	                		TestLog
	                		.info("serviceForBlockFavMatch matched with normal service");
	                	} else {
	                		/*FAIL THE TEST CASE */
	                		TestLog
	                		.info("serviceForBlockFavMatch not matching with normal service");
	                	}
	                } else {
	                	/*FAIL THE TEST CASE */
	                	TestLog
	                	.info("epgServiceListForBlockFav is null or less than one");
	                }
	            } else {
	            	/*FAIL THE TEST CASE */
	            	TestLog
	            	.info("service is null");
	            }
        } catch (InvalidParameterException e) {
            TestLog
            	.debug("InvalidParameterException init");
        } catch (ObjectNotCreatedException e) {
            TestLog
            	.debug("ObjectNotCreatedException in init");
        } catch (PersistentStoreException e) {
            TestLog
            	.debug("PersistentStoreException in init");   
        } catch (IllegalArgumentException e) {
            TestLog
        	.debug("IllegalArgumentException in execute");
        } 
        TestLog
		.debug(testCaseName + "  init() : end ");
        return status;
	}
	
	public void execute() {
		TestLog
		.debug(testCaseName + "  execute() : Start ");
		try {
			serviceListHelper
				.removeAllSkippedServices();    
			if (service != null) {
				serviceListHelper
					.addServiceToSkippedList(service);
				TestLog
				.debug("Channel number and name added to skip list : "
						+ service.getServiceChannelNumber()+" "+service.getServiceName());
				
				/*
				 * creating the epgServiceList again after adding the skipped
				 * channel
				 */	
				epgServiceListForSkipped = serviceListHelper
											.getSkippedServiceList();
				if ((epgServiceListForSkipped != null)
						&& (epgServiceListForSkipped.size() > SkippedChannelSuite.ZERO_VALUE_MASK)) {
					TestLog
					.debug("after adding skipped  list is : "
							+ epgServiceListForSkipped.size());
					/*
					 * getting the skipped service which is currently added to
					 * the skipped list
					 */
					serviceForSkippedMatch = (DVBService) epgServiceListForSkipped
											.get(SkippedChannelSuite.ZERO_VALUE_MASK);
	            	
	            	if(service.getServiceChannelNumber() == serviceForSkippedMatch.getServiceChannelNumber()) {
	            		TestLog
	            		.info("skip service matched with normal service");
	            		switch(blockFavMask) {
	            		case SkippedChannelSuite.BLOCK_MASK:
	            			UserManager.getInstance()
        						.refreshServiceList(UserManager.LIST_REFRESH_ON_SKIPPED_SERVICE_UPDATE,	DVBServiceFilter.BLOCK);
	            			if(epgServiceListForBlockFav != null) {
	            				epgServiceListForBlockFav.destroy();
	            				epgServiceListForBlockFav = null;
	            				TestLog
		            			.info("epgServiceListForBlockFav is destroying after refresh on skip update");
	            			}
	            			TestLog
	            			.debug("block list refreshed on skip update ");
	            			
	            			/*
		            		 *creating again the block list after refresh
		            		 */
	            			epgServiceListForBlockFav = serviceListHelper
	            										.getBlockedServiceList();
	            			break;
	            		case SkippedChannelSuite.FAV_MASK:
	            			UserManager.getInstance()
        						.refreshServiceList(UserManager.LIST_REFRESH_ON_SKIPPED_SERVICE_UPDATE,	DVBServiceFilter.FAVOURITE);
	            			if(epgServiceListForBlockFav != null) {
	            				epgServiceListForBlockFav.destroy();
	            				epgServiceListForBlockFav = null;
	            				TestLog
		            			.info("epgServiceListForBlockFav is distroying after refresh on skip update");
	            			}
	            			TestLog
	            			.debug("fav list is refreshed on skip update ");
	            			/*
		            		 *creating again the favorite list after refresh
		            		 */
	            			epgServiceListForBlockFav = skipServiceHelper
	            										.getFavoriteServiceList();
	            			break;
	            		}
	            		TestLog
	            		.debug("epgServiceListForBlockFav size, after refreshServiceList() : "
	            					+epgServiceListForBlockFav.size());
	            		/*
	            		 * checking epgServiceListForBlockFav list after refresh
	            		 */
	            		if((epgServiceListForBlockFav != null) 
	            				&& (epgServiceListForBlockFav.size() == SkippedChannelSuite.ZERO_VALUE_MASK) ) {
	            			result = true;
	            			TestLog
		            		.debug("epgServiceListForBlockFav is zero, so test case is passed");
	            		}
	            	} else {
	            		/*FAIL THE TEST CASE */
	            		TestLog
	            		.info("serviceForSkippedMatch is not matching with normal service");
	            	}
	            } else {
	            	/*FAIL THE TEST CASE */
	            	TestLog
	            	.info("epgServiceListForSkipped is null or less than zero");
	            }
	        } else {
	        	/*FAIL THE TEST CASE */
	        	TestLog
            	 	.debug("Service is null");   
	        }
	    } catch (InvalidParameterException e) {
	    	TestLog
	      	.debug("InvalidParameterException in execute");    
	    } catch (PersistentStoreException e) {
	    	TestLog
	      	.debug("PersistentStoreException in execute");
	    } catch (IllegalArgumentException e) {
	    	TestLog
	      	.debug("IllegalArgumentException in execute");
	    } catch (ObjectNotCreatedException e) {
	    	TestLog
	      	.debug("ObjectNotCreatedException in execute");
		} catch (InvalidServiceException e) {
			TestLog
	      	.debug("InvalidServiceException in execute");
		}
		TestLog
		.debug(testCaseName + "  execute() : end ");
	}

	public void unInit() {
		TestLog
		.debug(testCaseName + "  unInit() : Start ");
		if(result) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		if(serviceList != null) {
			serviceList.destroy();
			serviceList = null;
		}
		if(epgServiceListForBlockFav !=  null) {
			epgServiceListForBlockFav.destroy();
			epgServiceListForBlockFav = null;
		}
		if(epgServiceListForSkipped != null) {
			epgServiceListForSkipped.destroy();
			epgServiceListForSkipped = null;
		}
		try {
			switch(blockFavMask) {
			case SkippedChannelSuite.BLOCK_MASK:
				serviceListHelper.removeAllBlockedServices();
				TestLog
				.debug("removed all blocked services in uninit");
				break;
			case SkippedChannelSuite.FAV_MASK:
				skipServiceHelper.removeAllFavorites();
				TestLog
				.debug("removed all fav services in uninit");
				break;
        }
    	serviceListHelper
    		.removeAllSkippedServices();
    	
		} catch (PersistentStoreException e) {
			TestLog
			.debug("PersistentStoreException in uninit");
		} catch (InvalidParameterException e) {
			TestLog
			.debug("InvalidParameterException in uninit");
		} catch (ObjectNotCreatedException e) {
			TestLog
			.debug("ObjectNotCreatedException in uninit");
		}
		service = null;
		serviceForBlockFavMatch = null;
		serviceForSkippedMatch  =null;
		serviceListHelper = null;
		skipServiceHelper = null;
		TestLog
		.debug(testCaseName + "  unInit() : Start ");
	}
}
