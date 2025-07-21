package com.nds.droid.app.testcases.EMD;


import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.servicequery.CompositeServiceFilter;
import com.nds.epg.servicequery.EPGServiceList;
import com.nds.epg.servicequery.EPGServiceListFilter;
import com.nds.epg.servicequery.ServiceListFactory;
import com.nds.epg.si.RestartInfo;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceFilter;
import com.nds.epg.si.service.ServiceLocator;

import java.io.IOException;

public class ServiceRestartInfoCatchup extends TestCase {
    int restartServiceNumber;
    int catchupServiceNumber;
    Service restartService;
    Service catchupService;
    boolean restartServiceCheck;
    boolean catchUpCheck;

    public boolean init(String sequenceId, TestCaseParam param) {

        readConfigFileValues();
//        setRebootStatus(true);
        getServices();
        return true;
    }

    private void readConfigFileValues() {
        log("readConfigFileValues :: entered");
        DroidConfig config = new DroidConfig();
        try {

            config.openDroidCfgFile();
            restartServiceNumber = config.getInteger("SERVICE_NUMBER", "RESTART_INFO_SERVICE");
            log("readConfigFileValues:: restartService Number " + restartServiceNumber);
            catchupServiceNumber = config.getInteger("SERVICE_NUMBER", "CATCH_UP_SERVICE");
            log("readConfigFileValues:: catchup Service Number " + catchupServiceNumber);

        } catch (InvalidParameterException e) {
            e.printStackTrace();
            log("readConfigFileValues:: InvalidParameterException ");

        } catch (IOException e) {
            e.printStackTrace();
            log("readConfigFileValues:: InvalidParameterException ");
        }


    }


    private void getServices() {

        log("getServices start");
        ServiceFilter serviceFilter = EPGServiceListFilter
                .getEPGServiceListFilter();
        ServiceListFactory serviceListFactory = ServiceListFactory
                .getInstance();
        CompositeServiceFilter compositeServiceFilter = CompositeServiceFilter
                .getCompositeServiceFilter();
        ServiceLocator[] locator = new ServiceLocator[1];
        try {
            serviceFilter.setServiceFilterStartChannelNumber(1);
            serviceFilter.setServiceFilterEndChannelNumber(1000);
            compositeServiceFilter.add(serviceFilter);
            EPGServiceList epgServiceList = serviceListFactory
                    .getEPGServiceList(compositeServiceFilter);

            log("configureServiceLocator" + ", EpgServiceList size = "
                    + epgServiceList.size());

            int channelIndex = epgServiceList
                    .findService(restartServiceNumber);
            log(" getServices :: Restart channelIndex " + channelIndex);
            restartService = (Service) epgServiceList.get(channelIndex);
            log(" Restart INfo Service Name " + restartService.getServiceName());
            locator[0] = restartService.getServiceLocator();
            log(restartService.getServiceName());

            channelIndex = epgServiceList
                    .findService(catchupServiceNumber);
            log("getServices :: catchup Channel Index " + channelIndex);
            catchupService = (Service) epgServiceList.get(channelIndex);
            log(" Catch Up INfo Service Name " + catchupService.getServiceName());
//            tuneToChannel(service);

        } catch (InvalidParameterException e) {

            log("getServices " + ", IllegalArgumentException is occured !!!!!"
                    + e.getMessageId());

        } catch (ObjectNotCreatedException e) {

            log("getServices " + ", ObjectNotCreatedException is occured !!!!!"
                    + e.getMessage());

        } catch (InvalidServiceException e) {

            log("getServices " + ", InvalidServiceException is occured !!!!!"
                    + e.getMessageId());

        }
        log("getServices ends");
    }


    public void execute() {
        log(" execute :: entered ");

        if (restartService.getRestartInfo() != null) {
            log("execute Restart Info " + (restartService.getRestartInfo().isSupported() + "   Depth " + restartService.getRestartInfo().getDepth()));
            RestartInfo rsInfo = restartService.getRestartInfo();
            if (rsInfo.isSupported() && restartService.getRestartInfo().getDepth() > 0) {
                restartServiceCheck = true;
            }
        } else {
            log("execute::  RestartInfo is null");
        }

        if (catchupService != null) {
            log(" CatchUP Service:: catchup Available ?? " + catchupService.isCatchupAvailable());
            if (catchupService.isCatchupAvailable())
                catchUpCheck = true;
        } else {
            log("execute :: catchup Service is null");
        }

    }

    public void unInit() {

        if (restartServiceCheck && catchUpCheck)
            setResult(PASS);
        else
            setResult(FAIL);
    }

    private void log(String msg) {

        // System.out.println(msg);
        TestLog.info(" ServiceRestartInfoCatchup ::  " + msg);
    }
}
