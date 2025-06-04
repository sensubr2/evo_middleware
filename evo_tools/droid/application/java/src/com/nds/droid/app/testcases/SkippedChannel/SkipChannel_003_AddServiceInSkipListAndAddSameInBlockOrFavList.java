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
 *  File Name               :  SkipChannel_003_AddServiceInSkipListAndAddSameInBlockOrFavList.java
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
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/*
*add a service in the "skip services list" and add the same service in the block/favorite list, then check block/fav list
*
*Steps
*::::::::::::::::::::::::::::::::::::::
*remove all skipped services
*add service to skip list
*create skip list
*remove all block/favorite services
*add same service to block/favorite list
*create block/favorite service list
*pass the testcase if service is added to block/favorite list, after adding to skip list
*:::::::::::::::::::::::::::::::::::::::
*/

public class SkipChannel_003_AddServiceInSkipListAndAddSameInBlockOrFavList extends TestCase {

	private String testCaseName = "SkipChannel_003_AddServiceInSkipListAndAddSameInBlockOrFavList";
	SkipServiceHelper skipServiceHelper = null;
	ServiceListHelper serviceListHelper = null;
	TestCaseParam tcp = null;
	EPGServiceList serviceList = null;
	DVBService service = null;
    EPGServiceList epgSkippedServiceList = null;
    DVBService serviceForSkipMatch = null;
    DVBService serviceForBlockFavMatch = null;
    EPGServiceList epgServiceListForBlockFav = null;
    private int blockFavMask = 0;
    private boolean result = false;
    
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog
		.debug(testCaseName + "  init() : Start ");
		tcp = param;
		boolean status = false;
	    try { 	
	    	skipServiceHelper = new SkipServiceHelper();
	    	serviceListHelper = new ServiceListHelper();
	   	 	/*
	   	 	 *reading the blockFavMask value from the xml file
	   	 	 */
	    	blockFavMask = ParameterExtractor
	    				.getIntParamValue(tcp, "BlockFavMaskValue");
	    	TestLog
	    	.debug("SkipChannel_001_AddServiceInSkipList blockFavMask is : "+blockFavMask);
	    	
	    	serviceListHelper
					.removeAllSkippedServices();
	    	
	    	/*
	    	 *adding service to the skipped list 
	    	 */
	    	serviceList =  serviceListHelper
							.getServiceListWithAllServices();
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
					serviceListHelper
						.addServiceToSkippedList(service);
					TestLog
					.debug("Channel number and name added to skip list : "
							+ service.getServiceChannelNumber()+" "+service.getServiceName());
					/*
					 * creating the epgServiceList after adding the skipped
					 * channel
					 */	
					epgSkippedServiceList = serviceListHelper
											.getSkippedServiceList();
					if ((epgSkippedServiceList != null)
							&& (epgSkippedServiceList.size() > SkippedChannelSuite.ZERO_VALUE_MASK)) {
						TestLog.debug("after adding skipped  list is : "
								+ epgSkippedServiceList.size());
						
						/*
						 * getting the skipped service which is currently added to
						 * the skipped list
						 */
						serviceForSkipMatch = (DVBService) epgSkippedServiceList
												.get(SkippedChannelSuite.ZERO_VALUE_MASK);
						
						/*
						 * checking the skipped service with the same dvb service
						 * which is currently added to the skip list
						 */
						if ((serviceForSkipMatch != null)
								&& (service.getServiceChannelNumber() == serviceForSkipMatch
										.getServiceChannelNumber())) {
							TestLog
							.debug("after adding, skipped service matched with normal service ");
							status = true;
	            	} else {
	            		/*FAIL THE TEST CASE */
	            		TestLog
						.debug("skipped service not matching with normal  ");
	            	}  
					} else {
						/*FAIL THE TEST CASE */
						TestLog
						.info("epgSkippedServiceList is null or zero");
					}
				} else {
					/*FAIL THE TEST CASE */
					TestLog
					.info("service is null");
				}
	    } catch (InvalidParameterException e) {
	        TestLog
	        .debug("Invalid parameter exception in execute");   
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
		.debug(testCaseName + "  init() : end ");
	    return status;
	}

	public void execute() {
		TestLog
		.debug(testCaseName + "  execute() : start ");
		 try {
			  switch(blockFavMask) {
			  case SkippedChannelSuite.BLOCK_MASK:
	        	serviceListHelper
	        		.removeAllBlockedServices();
	        	TestLog
	       		.debug("removed all blocked services");
	        	 break;
			  case SkippedChannelSuite.FAV_MASK:
	        	skipServiceHelper
	        		.removeAllFavorites();
	        	TestLog
	       		.debug("removed all fav services");
	        	break;
			  }
			  
			  /*
			   *adding the service to the block or fav list 
			   */
			  if (service != null) {
				  switch(blockFavMask) {
				  case SkippedChannelSuite.BLOCK_MASK:
					  serviceListHelper
	            		.addServiceToBlockedList(service);
					  epgServiceListForBlockFav = serviceListHelper
					  								.getBlockedServiceList();
					  break;
				  case SkippedChannelSuite.FAV_MASK:
	            		skipServiceHelper
	            			.addServiceToFavoriteList(service);
	            		epgServiceListForBlockFav = skipServiceHelper
	            									.getFavoriteServiceList();
	            		break;
	            	}
	                TestLog
	                .debug("Channel number added to block/fav list : "
	                		+ service.getServiceChannelNumber());
	                if((epgServiceListForBlockFav != null) 
	                		&& (epgServiceListForBlockFav.size() > SkippedChannelSuite.ZERO_VALUE_MASK)) {
	                	TestLog
	                	.debug("after adding block/fav  list size is : "
	                			+epgServiceListForBlockFav.size());
	                	
	                	/*
	                	 *getting service which currently added   
	                	 */
	                	serviceForBlockFavMatch = (DVBService) epgServiceListForBlockFav
	                								.get(SkippedChannelSuite.ZERO_INDEX_MASK);
	                	if(service.getServiceChannelNumber() == serviceForBlockFavMatch.getServiceChannelNumber()) {
	                		result = true;
	                		TestLog
		                	.debug("serviceForBlockFavMatch Service matched with noramal service ");
	                	} else {
	                		/*FAIL THE TEST CASE */
	                		TestLog
		                	.debug("serviceForBlockFavMatch did not matched with noramal service ");
	                	}
	                } else {
	                	/*FAIL THE TEST CASE */
	                	TestLog
	                	.debug("epgServiceListForBlockFav is null or zero");
	                }
	            } else {
	            	/*FAIL THE TEST CASE */
	                TestLog
	                .debug("Service not added to skipped list");   
	            }
			  } catch (InvalidParameterException e) {
				  TestLog
				  .debug("InvalidParameterException in excute");
			  } catch (ObjectNotCreatedException e) {
				  TestLog
				  .debug("ObjectNotCreatedException in excute");
			  } catch (PersistentStoreException e) {
				  TestLog
				  .debug("PersistentStoreException in excute");   
			  } catch (IllegalArgumentException e) {
				  TestLog
				  .debug("IllegalArgumentException in execute");
			  } 
			  TestLog
			  .debug(testCaseName + "  execute() : end ");
	}
	
	public void unInit() {
		TestLog
		.debug(testCaseName + "  unInit() : start ");
		if(result) {
			setResult(PASS);
		} else {
			setResult(FAIL);	
        }
		if(serviceList != null) {
			serviceList.destroy();
			serviceList = null;
		}
		if(epgSkippedServiceList != null) {
			epgSkippedServiceList.destroy();
			epgSkippedServiceList = null;
		}
		if(epgServiceListForBlockFav != null) {
			epgServiceListForBlockFav.destroy();
			epgServiceListForBlockFav = null;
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
       		.debug("removed all fav services");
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
		skipServiceHelper = null;
		serviceListHelper = null;
		service = null;
		serviceForBlockFavMatch = null;
		serviceForSkipMatch  =null;
		TestLog
		.debug(testCaseName + "  unInit() : end ");
		}
}
