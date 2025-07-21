/* ***************************************************************************
 *  Copyright (c) 2013  : NDS Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 *****************************************************************************
 *
 *  Project Name            :  NDS Core EPG Engine
 *  Task/Module Name        :  Mosaic
 *  File Name               :  TestCase1.java
 *  Description             :  Get mosaic service from all service list and play.
 *  Author                  :  Reyna Bai
 *
 *****************************************************************************
 */

package com.nds.droid.app.testcases.Mosaic;

/* Frame work classes */
import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;

/* Helper Classes */
import com.nds.droid.app.helper.ParameterExtractor;
import com.nds.droid.app.helper.ServiceSelector;

/* epg Package */ 
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;

//import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.MosaicServiceInfo;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

/* core Package */ 
import com.nds.core.FeatureNotSupportedException;

/* This test case will:
 * 1.Get mosaic service from all service list.
 * 2.then play the mosaic service. check if play is succeed.
 * case pass when play mosaic service succeed.
 */
public class TestCase1 extends TestCase {       
    private ServiceSelector serviceSelector = null;
    private StreamManager streammanager = null;
    Listener listener = null;
    SIManager siManager = null;
    ServiceLocator mosaicserviceLocator = null;
    
    private int testCaseResult = FAIL;  

    public boolean init(String sequenceId, TestCaseParam param) {
        boolean status = false;
        TestLog.debug("Inside init");
        
        serviceSelector = new ServiceSelector();
        listener = new Listener();
        streammanager = StreamManager.getInstance();
        siManager = SIManager.getInstance();

        try {
            streammanager.registerListener(
                StreamListener.STREAM_STATE_LISTENER, listener);
            status = true;
        } catch (InvalidParameterException e) {
            TestLog.debug("InvalidParameterException" + e.getMessageId());
        }

        return status;
    }

    public void execute() {
        int serviceFilter = DVBServiceFilter.SVC_TYPE_ALL_MASK;
        ServiceList serviceList = null;

        TestLog.debug("Inside execute");
        
        try {
            
            serviceList = serviceSelector.createServiceList(serviceFilter);
            
            if (!serviceList.isEmpty())
            {
                for(int i = 0 ; i < serviceList.size(); i ++)
                {
                    DVBServiceLocator dvb = (DVBServiceLocator)serviceList.getServiceLocatorAt(i);
                    
                    TestLog.debug(i + ", onid="+
                    dvb.getOriginalNetworkId() + ", tsid="+
                    dvb.getTransportStreamId() + ",service_id:"+                    
                    dvb.getServiceId());
                       
                    if(dvb.getOriginalNetworkId() == MosaicSuite.MOSAIC_ONID &&
                        dvb.getTransportStreamId() == MosaicSuite.MOSAIC_TSID &&
                        dvb.getServiceId() == MosaicSuite.MOSAIC_SERVICEID)
                    {
                        TestLog.debug("get mosaic service, tune to it.");
                        streammanager.tune(dvb, true); 

                        /*
                        * wait to make sure play succeed, and SDT table are acquired.
                        */
                        stall(MosaicSuite.TUNE_TO_MOSAIC_WAIT);

                        break;
                    }
                }                
            }
            else
            {
                TestLog.debug("no services in H/E.");
            }
            
        } catch (InvalidParameterException e) {
        
            TestLog.debug("InvalidParameterException" + e.getMessageId());
            
        } catch (IllegalArgumentException e) {
        
            TestLog.debug("IllegalArgumentException");
            
        } catch (FeatureNotSupportedException e) {
        
            TestLog.debug("FeatureNotSupportedException" + e.getMessage());
            
        } catch (IndexOutOfBoundsException e){
        
            TestLog.debug("IndexOutOfBoundsException");
            
        }catch (InvalidServiceFilterException e){
        
            TestLog.debug("InvalidServiceFilterException" + e.getMessageId());
            
        } catch (InvalidLocatorException e){
        
            TestLog.debug("InvalidLocatorException" + e.getMessageId());
            
        } catch (StreamException e){
        
            TestLog.debug("StreamException" + e.getMessageId());           
        }
        
    }

    public class Listener implements StreamStateListener {

        public void streamStateChanged(int streamType, int newState) {
            TestLog.debug("Inside TestCase1 Listener, streamType:"+streamType + ", newState:" + newState);

            if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
                TestLog.debug("Inside TestCase1 Listener, play succeed...");
                testCaseResult = PASS;
            } 
        }
    }

    public void unInit() {
        
        TestLog.debug("Inside unInit");
                
        try {
        
            streammanager.deRegisterListener(
                StreamListener.STREAM_STATE_LISTENER, listener);
                
        } catch (InvalidParameterException e) {
            testCaseResult = FAIL;        
            TestLog.debug("Got InvalidParameterException" + e.getMessageId());       
        }

        if (serviceSelector != null) {
            serviceSelector = null;
        }

        if (listener != null) {
            listener = null;
        }

        if (streammanager != null) {
            streammanager = null;
        }
        
        if (siManager != null) {
            siManager = null;
        }
        
        setResult(testCaseResult);
    
    }

}
