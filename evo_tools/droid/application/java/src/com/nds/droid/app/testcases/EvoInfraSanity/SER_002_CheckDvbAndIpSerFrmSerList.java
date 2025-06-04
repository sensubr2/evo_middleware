/*****************************************************************************
 *  
Copyright (c) 2013  : Cisco Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Video Technologies India Pvt Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 * 	 Project Name   	:	 EvoInfra         
 * 	 Task/Module Name 	:	 Service list
 * 	 File Name			:	 SER_002_PopulateServiceList.java            
 * 	 Author				:	 Basawaraj B                  
 * 	 Date				:	 Mar 20, 2015           
 *****************************************************************************/
package com.nds.droid.app.testcases.EvoInfraSanity;



import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;

/*
 * HE Config: HE should have both DVB and IP service
 * 
 * Title: 
 * From service list, verify DVB and IP services are present
 * 
 * Steps:
 * 1) Get getEPGServiceList with proper service filter set
 * 
 * Validation:
 * 1) getEPGServiceList.size > 0
 * 2) verify both DVB and IP services listed
 *  
 */

public class SER_002_CheckDvbAndIpSerFrmSerList extends TestCase {

	private String TN = "SER_002_CheckDvbAndIpSerFrmSerList, ";	

	private ServiceFilter serviceFilter = null;
	private ServiceListFactory serviceListFactory = null;
	private CompositeServiceFilter compositeServiceFilter = null;
	private EPGServiceList epgServiceList = null;
	
	private int serviceListSize = 0;
	private int dvbServiceCount = 0;
	private int ipServiceCount = 0;


	public boolean init(String sequenceId, TestCaseParam param) {
	
		TestLog.info(TN + "init, start");
	
		getEpgServiceList();
		
		// 10 sec wait for service list population 
		stall(EvoInfraConstantFields.WAIT_TIME_10_SEC);
		
		TestLog.info(TN + "init, end");
		return true;
	}

	public void execute() {
		TestLog.info(TN + "execute, start");
		verifyServiceList();
		TestLog.info(TN + "execute, end");
	}

	public void unInit() {
		TestLog.info(TN + "unInit, start");	
		validation();
		cleanup();		
		TestLog.info(TN + "unInit, end");		
	}	
	
	
	private void getEpgServiceList(){
		TestLog.info(TN + "getEpgServiceList, start");
		
		int startChannelNumber = 1;
		int endChannelNumber = 1000;		

		serviceFilter = EPGServiceListFilter.getEPGServiceListFilter();
		serviceListFactory = ServiceListFactory.getInstance();
		compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		
		try {			
			serviceFilter.setServiceFilterStartChannelNumber(startChannelNumber);
			serviceFilter.setServiceFilterEndChannelNumber(endChannelNumber);
			compositeServiceFilter.add(serviceFilter);

			epgServiceList = serviceListFactory
					.getEPGServiceList(compositeServiceFilter);
			TestLog.info(TN + "getEpgServiceList epgServiceList size = " + epgServiceList.size());
			serviceListSize = epgServiceList.size();
						
		} catch (InvalidParameterException e) {
			TestLog.info(TN + "getEpgServiceList, InvalidParameterException is occured !!!!! "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {			
			TestLog.info(TN
					+ "getEpgServiceList, ObjectNotCreatedException is occured !!!!! "
					+ e.getMessage());
			e.printStackTrace();
		} 
		
		TestLog.info(TN + "getEpgServiceList, end");
	}
	
	private void verifyServiceList(){
		TestLog.info(TN + "verifyServiceList, start");
		TestLog.info(TN + "verifyServiceList, epgServiceList.size = " + epgServiceList.size());
		
		for(int serviceIndex = 0; serviceIndex < epgServiceList.size(); serviceIndex++){
			
			Service service = (Service) epgServiceList.get(serviceIndex);
			
			try {
				if(service.getServiceName() != null){
					//TestLog.info(" ");
					TestLog.info(TN + "verifyServiceList, service name[" + serviceIndex + "] = " + service.getServiceName() + ", DeliveryType = " + service.getAssociatedDeliveryType());
										
					switch(service.getAssociatedDeliveryType()){
						case Service.DELIVERY_TYPE_SATELLITE:
							//TestLog.info(TN + "verifyServiceList, service name[" + serviceIndex + "] = " + service.getServiceName() + ", is DELIVERY_TYPE_SATELLITE");
							dvbServiceCount++;							
						break;
						
						case Service.DELIVERY_TYPE_IP:
							//TestLog.info(TN + "verifyServiceList, service name[" + serviceIndex + "] = " + service.getServiceName() + ", is DELIVERY_TYPE_IP");
							ipServiceCount++;
						break;	

						default:
							TestLog.info(TN + "verifyServiceList, default Delivery Type !!!!! = " + service.getAssociatedDeliveryType());
							break;
					}
				}else{
					TestLog.info(TN + "verifyServiceList, service name null for serviceIndex = " + serviceIndex);
				}
			} catch (InvalidServiceException e) {
				TestLog.info(TN + "verifyServiceList, InvalidServiceException is occured !!!!! "
						+ e.getMessageId());
				e.printStackTrace();
			}			
		}
		TestLog.info(TN + "verifyServiceList, end");
	}
	
	private void validation(){
		TestLog.info(TN + "validation, start");
		
		TestLog.info(TN + "validation, serviceListSize = " + serviceListSize);
		TestLog.info(TN + "validation, dvbServiceCount = " + dvbServiceCount);
		TestLog.info(TN + "validation, ipServiceCount  = " + ipServiceCount);
		if((serviceListSize > 0) &&		
			(dvbServiceCount > 0) &&
			(ipServiceCount > 0)){
			TestLog.info(TN + "validation, Test case PASSED");
			setResult(PASS);
		}else{
			TestLog.info(TN + "validation, Test case FAILED");
			setResult(FAIL);
		}

		TestLog.info(TN + "validation, end");
	}
	
	private void cleanup(){
		TestLog.info(TN + "cleanup, start");

		if(epgServiceList != null){
			epgServiceList.destroy();
			TestLog.info(TN + "cleanup, epgServiceList.destroy");
		}		
		
		serviceFilter = null;
		serviceListFactory = null;
		compositeServiceFilter = null;
		epgServiceList = null;
		
		TestLog.info(TN + "cleanup, end");
	}
}