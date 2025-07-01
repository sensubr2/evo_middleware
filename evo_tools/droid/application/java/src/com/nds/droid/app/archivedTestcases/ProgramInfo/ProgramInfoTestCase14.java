/* ***************************************************************************
 *  Created on Feb 9, 2009
 *  Copyright (c) 2009  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  NDS Core EPG Engine
 *  Task/Module Name    :  Programinfo TestCase
 *  File Name           :  TestCase14.java
 *  Author              :  Ravichandranr
 *
 *****************************************************************************
 */
package com.nds.droid.app.testcases.ProgramInfo;

import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceList;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.stream.StreamException;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.CAStatus;
import com.nds.epg.videoguard.CAStatusListener;
import com.nds.epg.videoguard.UserRestrictions;
import com.nds.epg.videoguard.VideoGuardManager;
import com.nds.epg.appbase.Locator;

/* Gets the info about whether FECM is available or not on this event */
public class ProgramInfoTestCase14 extends TestCase implements CAStatusListener {
    private DVBEventList eventList = null;
    private DVBServiceList serviceList;
    private DVBService service;
    private int flag;
    private boolean status = true;
    private boolean overrideRestriction;
    private ServiceSelector serviceSelector = new ServiceSelector();
    private TestCaseParam tcp = null;

    public boolean init(String SequenceId, TestCaseParam param) {

        TestLog.debug("[ProgramInfoTestCase14] [init()] ");
        tcp = param;
        try {
            TestLog.debug("registering CAStatusParentalListener:");
            VideoGuardManager.getInstance().registerCAStatusListener(this);

            TestLog.debug("tunning to channel:");
            serviceSelector.tuneToChannel(ParameterExtractor.getIntParamValue(
                    tcp, "CHANNEL_NUMBER"));

            stall(180000);
        } catch (IllegalArgumentException e) {
            TestLog.debug("Got IllegalArgumentException:");
            status = false;
        } catch (ServiceNotFoundException e) {
            TestLog.debug("Got ServiceNotFoundException:");
            status = false;
        } catch (InvalidLocatorException e) {
            TestLog.debug("Got InvalidLocatorException:");
            status = false;
        } catch (StreamException e) {
            TestLog.debug("Got StreamException:");
            status = false;
        } catch (InvalidParameterException e) {
            TestLog.debug("Got InvalidParameterException:");
            status = false;
        }

        return status;
    }

    public void execute() {
        int result = FAIL;
        TestLog.debug("[ProgramInfoTestCase14] [execute()] ");

        serviceList = (DVBServiceList) new ServiceSelector().getServiceList();
        TestLog
                .debug("[ProgramInfoTestCase14] [execute()] DVB ServiceList Size = "
                        + serviceList.size());
        if (serviceList.size() > 0) {
            try {
                int index = serviceList.findService(ParameterExtractor
                        .getIntParamValue(tcp, "CHANNEL_NUMBER"));
                service = (DVBService) serviceList.elementAt(index);

                eventList = (DVBEventList) service
                        .getServiceEventList((DVBEventFilter) DVBEventFilter
                                .getDVBEventFilter());
                TestLog
                        .debug("[ProgramInfoTestCase14] [execute()] EventList Size for service "
                                + service.getServiceChannelNumber()
                                + " = "
                                + eventList.size());

                if (eventList.size() > 0) {
                    for (int i = 0; i <= eventList.size(); i++) {
                        DVBEvent event = (DVBEvent) eventList.elementAt(i);
                        if (event.isFECMAvailable()) {
                            flag = 1;
                            result = PASS;
                            break;
                        }
                    }
                }
            } catch (InvalidServiceException e) {
                TestLog
                        .debug("[ProgramInfoTestCase14] [execute()] InvalidServiceException");
            } catch (InvalidEventFilterException e) {
                TestLog
                        .debug("[ProgramInfoTestCase14] [execute()] InvalidEventFilterException");
            } catch (IllegalArgumentException e) {
                TestLog.debug("got IllegalArgumentException:");

            } catch (ServiceNotFoundException e) {
                TestLog.debug("got ServiceNotFoundException:");

            }
            if (flag == 0)
                TestLog
                        .debug("[ProgramInfoTestCase14] [execute()]either the event list is zero or none of the events are having FECM");
        } else
            TestLog
                    .debug("[ProgramInfoTestCase14] [execute()] ServiceList is Empty!!!");
        setResult(result);
    }

    public void caStatusChange(CAStatus caStatus, int purchaseStatus,
            Locator eventLocator, int notificationType) {

        if (overrideRestriction == false) {
            TestLog.debug("Got caStatusChange Callback" + notificationType);
            TestLog.debug("Current Channel Number : "
                    + serviceSelector.getCurrentChannelNumber());
            CAMessage caMsg = caStatus.getCAMessage();
            TestLog.debug("caMsg.getNumber()" + caMsg.getNumber());

            if (caMsg.getNumber() == CAMessage.PARENTAL_RATING_EXCEEDED) {
                TestLog.debug("Got CA Status as PARENTAL_RATING_EXCEEDED");
                overrideRestriction = VideoGuardManager.getInstance()
                        .overrideUserRestrictions(
                                UserRestrictions.PARENTAL_SPENDING_LIMIT_MASK);
            } else {
                TestLog.debug("no CA Status as PARENTAL_RATING_EXCEEDED:");
            }
        } else {
            TestLog.debug("unexpected callback:");
        }
    }

    public void unInit() {
        TestLog.debug("[ProgramInfoTestCase14] [unInit()] ");

        try {
            VideoGuardManager.getInstance().deRegisterCAStatusListener(this);
        } catch (InvalidParameterException e) {
            TestLog.debug("ERR: Invalid Parameter : " + e.getMessage());
        }
        eventList = null;
        serviceList = null;
        service = null;
    }
}
