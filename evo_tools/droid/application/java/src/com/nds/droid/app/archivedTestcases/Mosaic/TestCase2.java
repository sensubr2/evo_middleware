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
 *  File Name               :  TestCase2.java
 *  Description             :  Check mosaic info.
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
import com.nds.epg.si.event.DVBEventLocator;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;

//import com.nds.epg.si.service.ServiceNotFoundException;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.MosaicCell;
import com.nds.epg.si.service.MosaicCellList;
import com.nds.epg.si.service.MosaicServiceInfo;
import com.nds.epg.stream.Stream;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;

/* core Package */ 
import com.nds.core.FeatureNotSupportedException;

/* This test case will: 
 * 1.Get mosaic service from service list which filtered by SVC_TYPE_MOSAIC_MASK.
 * 2.play the mosaic service. 
 * 3. when play succeed, check the mosaic info according to the config in xml.
 * case pass when check mosaic info succeed.
 */
public class TestCase2 extends TestCase {       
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
        int serviceFilter = DVBServiceFilter.SVC_TYPE_MOSAIC_MASK;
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
						stall(MosaicSuite.TUNE_TO_MOSAIC_WAIT + MosaicSuite.ADDITIONAL_WAIT);

						break;                  
                    }
                }                
            }
            else
            {
                TestLog.debug("no mosaic service in H/E.");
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
            TestLog.debug("Inside TestCase2 Listener, streamType:"+streamType + ", newState:" + newState);

            if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
                
                TestLog.debug("Inside TestCase2 Listener, play succeed...");                
        
                try {                   
                    Stream stream = streammanager.getStream();
                    mosaicserviceLocator = stream.getServiceLocator();

                    DVBServiceLocator dvb = (DVBServiceLocator) mosaicserviceLocator;
                    TestLog.debug("serviceid="+dvb.getServiceId());
                    
                    MosaicServiceInfo mosaicInfo = siManager.getMosaicServiceInfo(mosaicserviceLocator);

                    TestLog.debug("get mosaicInfo.");
                    byte rows = mosaicInfo.getNumberOfHorizontalCells();
                    byte cols = mosaicInfo.getNumberOfVerticalCells();

                    TestLog.debug("mosaic rows=" + rows + ", cols=" + cols);

                    /*
                    /*check mosaic rows and cols
                    */
                    if (rows!=MosaicSuite.MOSAIC_ROWS && cols!=MosaicSuite.MOSAIC_COLS){
                        TestLog.debug("case fail as mosaic rows or cols are not correct.");
                        return;
                    }

                    /*
                    /*check mosaic cell list
                    */
                    MosaicCellList mosaicCellList = mosaicInfo.getMosaicCellList();
                    int mosaicCellListSize = mosaicCellList.size();
                    TestLog.debug("mosaicCellListSize="+mosaicCellListSize + ", mosaicCellDatas.length=" + MosaicSuite.mosaicCellDatas.length);
                    if (mosaicCellListSize != MosaicSuite.mosaicCellDatas.length)
                    {
                        TestLog.debug("case fail as mosaic cell list size is not correct.mosaicCellListSize:" + mosaicCellListSize + ",mosaicCellDatas.length:" + MosaicSuite.mosaicCellDatas.length);
                        return;
                    }

                    for (int i=0; i<mosaicCellListSize; i++){
                        MosaicCell cell = (MosaicCell)mosaicCellList.elementAt(i);
                        
                        MosaicCellData cellRef = MosaicSuite.getMosaicCellData(cell.getLogicalCellID());
                        
                        TestLog.debug(i + " cell logical id=" + cell.getLogicalCellID() + 
                            ", x=" + cell.getX()+
                            ", y=" + cell.getY()+
                            ", height=" + cell.getHeight()+
                            ", width=" + cell.getWidth());
                        
                        TestLog.debug(i + " cellref logical id=" + cellRef.getLogicalCellID() + 
                            ", x=" + cellRef.getX()+
                            ", y=" + cellRef.getY()+
                            ", height=" + cellRef.getHeight()+
                            ", width=" + cellRef.getWidth());
                        
                        if ( !(cell.getLogicalCellID() == cellRef.getLogicalCellID() &&
                            cell.getX() == cellRef.getX() &&
                            cell.getY() == cellRef.getY() &&
                            cell.getHeight() == cellRef.getHeight() &&
                            cell.getWidth() == cellRef.getWidth()) ){
                            TestLog.debug("case fail as element "+i+" not correct.");
                            return;
                        }
                    }
                    
                    testCaseResult = PASS;
                
                } catch (InvalidLocatorException e) {
                        
                    TestLog.debug("InvalidLocatorException" + e.getMessageId());
                                
                } catch (InvalidServiceException e) {   
                    
                    TestLog.debug("InvalidServiceException" + e.getMessageId());
                    
                } catch (StreamException e) {   
                    
                    TestLog.debug("StreamException" + e.getMessageId());                    
                }                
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
