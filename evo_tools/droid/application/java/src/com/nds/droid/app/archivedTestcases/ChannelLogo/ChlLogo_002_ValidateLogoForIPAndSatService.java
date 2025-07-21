/* ***************************************************************************
 *  Copyright (c) 2014  : CISCO Video Technologies India Pvt Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  ChannelLogo/Droid
 *  Task/Module Name    :  ChannelLogo
 *  File Name           :  ChlLogo_002_ValidateLogoForIPAndSatService.java
 *  Author              :  Ajayk
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ChannelLogo;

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
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;

/**
 * Test to validate channel logo for sat,ip and other services have got. steps:-
 * Take all the services and check for channel logo status based on delivery
 * type. Increment each counter when url length is greater than zero. in
 * validation chek the size of each counter it should be greater than zero.
 * 
 * 
 * @author ajayk
 * 
 */
public class ChlLogo_002_ValidateLogoForIPAndSatService extends TestCase {

	private String TN = "ChlLogo_002_ValidateLogoForIPAndSatService ";
	private EPGServiceList epgServiceList;
	private int urlCountforSatService = 0;
	private int urlCountforIPService = 0;

	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.debug(TN + "init, start");

		ServiceFilter serviceFilter = EPGServiceListFilter
				.getEPGServiceListFilter();
		ServiceListFactory serviceListFactory = ServiceListFactory
				.getInstance();
		CompositeServiceFilter compositeServiceFilter = CompositeServiceFilter
				.getCompositeServiceFilter();
		try {
			serviceFilter.setServiceFilterStartChannelNumber(1);
			serviceFilter.setServiceFilterEndChannelNumber(1000);
			compositeServiceFilter.add(serviceFilter);

			epgServiceList = serviceListFactory
					.getEPGServiceList(compositeServiceFilter);
			TestLog.debug(TN + "setFilterAndGetEventData"
					+ ", epgServiceList size = " + epgServiceList.size());
		} catch (InvalidParameterException e) {
			TestLog.debug(TN
					+ "init, InvalidParameterException is occured !!!!! "
					+ e.getMessageId());
			e.printStackTrace();
		} catch (ObjectNotCreatedException e) {
			TestLog.debug(TN
					+ "init, ObjectNotCreatedException is occured !!!!! "
					+ e.getMessage());
			e.printStackTrace();
		}
		stall(10000);
		return true;
	}

	public void execute() {
		TestLog.info(TN + "execute, start");
		for (int index = 0; index < epgServiceList.size(); index++) {
			DVBService service = null;
			service = (DVBService) epgServiceList.get(index);
			try {
				TestLog.debug(TN + " service Name = "
						+ service.getServiceName());
				TestLog.debug(TN + " channel number = "
						+ service.getServiceChannelNumber());
				TestLog.debug(TN + " delivery type = "
						+ service.getAssociatedDeliveryType());
				String channelLogoURL = null;
				channelLogoURL = service
						.getThumbnailURL(DVBService.IMAGE_MASK_ALL);
				if (service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_SATELLITE) {
					if ((channelLogoURL != null)
							&& (channelLogoURL.length() > 0)) {
						TestLog.debug(TN
								+ " channel Logo URL for satelite service = "
								+ channelLogoURL);
						urlCountforSatService++;
					}
				}
				if (service.getAssociatedDeliveryType() == Service.DELIVERY_TYPE_IP) {
					if ((channelLogoURL != null)
							&& (channelLogoURL.length() > 0)) {
						TestLog.debug(TN
								+ " channel Logo URL for IP service = "
								+ channelLogoURL);
						urlCountforIPService++;
					}
				}
			} catch (InvalidServiceException e) {
				TestLog.debug(TN + " InvalidServiceException is got  id = "
						+ e.getMessageId());
				e.printStackTrace();
			}
		}

	}

	public void unInit() {
		TestLog.debug(TN + "unInit, start ");
		TestLog.debug(TN + "unInit validation start");
		TestLog.debug(TN + "urlCountforSatService = " + urlCountforSatService);
		TestLog.debug(TN + "urlCountforIPService = " + urlCountforIPService);
		TestLog.debug(TN + "unInit validation end");
		if ((urlCountforSatService > 0) && (urlCountforIPService > 0)) {
			setResult(PASS);
		} else {
			setResult(FAIL);
		}
		TestLog.debug(TN + "unInit, end ");
	}
}