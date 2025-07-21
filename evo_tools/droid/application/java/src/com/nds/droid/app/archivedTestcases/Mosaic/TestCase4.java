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
 *  File Name               :  TestCase4.java
 *  Description             :  Move Mosaic cells and call onFocus.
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
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.app.helper.TimerListener;

/* epg Package */ 
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.DataNotAvailableException;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.DVBServiceLocator;
import com.nds.epg.si.service.InvalidServiceException;
import com.nds.epg.si.service.InvalidServiceFilterException;
import com.nds.epg.si.service.ServiceList;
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

/* java util */
import java.util.Random;
import java.lang.Math;

/* This test case will:
 * 1. Get mosaic service from service list which filtered by SVC_TYPE_MOSAIC_MASK.
 * 2. play the mosaic service. 
 * 3. when play succeed, move the mosaic focus and call onFocus, check the mosaic cell info after move.
 * case passed when the moving foucs have been done as required repeat time, and after every moving, the new logical cell info is correct.
 */
public class TestCase4 extends TestCase implements TimerListener{   
    TestCaseParam tcp = null;
    
    private int curLogicalCellId = 0;
    private int refLogicalCellId = 0;
    private int direction = 0;  
    
    private int repeatTimes = 0;
    private int curRepeatTimes = 0;
    private int curMoveTimes = 0;
    
    private static final int UP = 0;
    private static final int DOWN = 1;
    private static final int PREVIOUS = 2;
    private static final int NEXT = 3;
        
    /** 
     * a sequence of moving focus
     */
    private static final int TIMES_OF_MOVE = 68;
    private static final int moveSequence[] = {3,3,3,3,1,2,2,2,2,1,3,3,3,3,1,2,2,2,2,0,3,3,3,3,0,2,2,2,2,0,3,3,3,3,0,0,0,0,2,1,1,1,1,2,0,0,0,0,2,1,1,1,1,3,0,0,0,0,3,1,1,1,1,3,0,0,0,0};
    
    private int testCaseResult = FAIL;
    
    TimerManager timer = null;  
    
    private ServiceSelector serviceSelector = null;
    private StreamManager streammanager = null;
    private Listener listener = null;
    private SIManager siManager = null;
    private ServiceLocator mosaicserviceLocator = null;
    private MosaicCellList mosaicCellList = null;

    public boolean init(String sequenceId, TestCaseParam param) {
        boolean status = false;
        TestLog.debug("Inside init");
        
        tcp = param;
        repeatTimes = ParameterExtractor.getIntParamValue(tcp, "repeatTimes");
    
        serviceSelector = new ServiceSelector();
        listener = new Listener();
        streammanager = StreamManager.getInstance();
        siManager = SIManager.getInstance();        
        timer = TimerManager.getInstace();      

        try {
            streammanager.registerListener(
                StreamListener.STREAM_STATE_LISTENER, listener);
            timer.registerTimerListener(this);
            status = true;
        } catch (InvalidParameterException e) {
        
            TestLog.debug("InvalidParameterException" + e.getMessageId());
        }

        return status;
    }
    
    /**
     * The Method invoked when the wait duration is complete
     */
    public void waitTimeComplete() {
        TestLog.debug("enter waitTimeComplete.");
        java.util.Random random=new Random();
        int curDirection = 0;

        try {
            
            if (curRepeatTimes < repeatTimes) {
                
                /**
                 * 1. get current cell and cellRef;
                 */
                MosaicCell cell = (MosaicCell)mosaicCellList.getCurrentCell();
                MosaicCellData cellRef = MosaicSuite.getMosaicCellData(cell.getLogicalCellID());
                
                if (curMoveTimes < TIMES_OF_MOVE) {
                    
                    TestLog.debug("current sequence:"+curRepeatTimes+", current move:"+curMoveTimes);                       
                    
                    TestLog.debug("current cell, logicalID:"+cell.getLogicalCellID()+"x:"+cell.getX()+",y:"+cell.getY()+",height:"+cell.getHeight()+",width:"+cell.getWidth());

                    curDirection = moveSequence[curMoveTimes];

                    /** 
                     * 2. move cell according the curDirection. update cell.
                     */
                    if ( NEXT == curDirection ){
                        
                        refLogicalCellId = cellRef.getCellNext();
                        cell = (MosaicCell)mosaicCellList.next();
                        cell.onFocus();
                        TestLog.debug("after move to next, logicalID:"+cell.getLogicalCellID()+"x:"+cell.getX()+",y:"+cell.getY()+",height:"+cell.getHeight()+",width:"+cell.getWidth());
                        
                    } else if( PREVIOUS == curDirection ){
                    
                        refLogicalCellId = cellRef.getCellPrevious();
                        cell = (MosaicCell)mosaicCellList.previous();
                        cell.onFocus();
                        TestLog.debug("after move to previous, logicalID:"+cell.getLogicalCellID()+"x:"+cell.getX()+",y:"+cell.getY()+",height:"+cell.getHeight()+",width:"+cell.getWidth());
                        
                    }else if( UP == curDirection ){
                    
                        refLogicalCellId = cellRef.getCellUp();
                        cell = (MosaicCell)mosaicCellList.up();
                        cell.onFocus();
                        TestLog.debug("after move to up, logicalID:"+cell.getLogicalCellID()+"x:"+cell.getX()+",y:"+cell.getY()+",height:"+cell.getHeight()+",width:"+cell.getWidth()); 
                        
                    }else if( DOWN == curDirection ){
                    
                        refLogicalCellId = cellRef.getCellDown();
                        cell = (MosaicCell)mosaicCellList.down();
                        cell.onFocus();
                        TestLog.debug("after move to down, logicalID:"+cell.getLogicalCellID()+"x:"+cell.getX()+",y:"+cell.getY()+",height:"+cell.getHeight()+",width:"+cell.getWidth());  
                        
                    }else {
                    
                        TestLog.debug("moveTo param error.");                   
                    } 

                    /** 
                     * 3. Update cellRef. 
                     */
                    cellRef = MosaicSuite.getMosaicCellData(refLogicalCellId); 

                    /** 
                     * 4. compare cell and cellRef. 
                     */
                    if ( !(cell.getLogicalCellID() == cellRef.getLogicalCellID() &&
                            cell.getX() == cellRef.getX() &&
                            cell.getY() == cellRef.getY() &&
                            cell.getHeight() == cellRef.getHeight() &&
                            cell.getWidth() == cellRef.getWidth()) ){
                            
                            TestLog.debug("case fail as after move, the mosaic cell is not correct");
                            
                            return;                             
                    }
                    
                    /** 
                     * 5. update curRepeatTimes and curMoveTimes. wait for another move focus. 
                     */
                    timer.setWaitTime(MosaicSuite.MOVE_FOCUS_WAIT);

                    curMoveTimes++;
                    
                    if (TIMES_OF_MOVE == curMoveTimes){
                        
                        curMoveTimes = 0;
                        curRepeatTimes++;
                        
                        curLogicalCellId = Math.abs(random.nextInt()) % MosaicSuite.MOSAIC_CELL_COUNT;
                        mosaicCellList.setCurrentIndex(curLogicalCellId);                           
                    }
                }
            }
            
            /** 
             * 6. if moving foucus have been done for required repeat time. then case passed. 
             */
            if (curRepeatTimes == repeatTimes) {
                testCaseResult = PASS;
            }
        } catch(DataNotAvailableException e) {
        
            TestLog.debug("DataNotAvailableException" + e.getMessageId());        
        }
    }

    public void execute() {
        int serviceFilter = DVBServiceFilter.SVC_TYPE_MOSAIC_MASK;
        ServiceList serviceList = null;     

        TestLog.debug("Inside execute");
        
        try {
            
            serviceList = serviceSelector.createServiceList(serviceFilter);
            
            if (!serviceList.isEmpty()){
                
                for(int i = 0 ; i < serviceList.size(); i ++){
                    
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

                        /**
                         * wait to make sure play succeed, and SDT table are acquired.
                         */
                        int seconds = MosaicSuite.TUNE_TO_MOSAIC_WAIT + (MosaicSuite.MOVE_FOCUS_WAIT * TIMES_OF_MOVE * repeatTimes) + MosaicSuite.ADDITIONAL_WAIT * repeatTimes;
                        TestLog.debug("wait " + seconds + " million seconds in this TestCase.");
                        stall(seconds);

                        break;
                    }
                }                
            }
            else
            {
                TestLog.debug("no mosaic service in H/E.");
            }
            
        } catch (InvalidLocatorException e) {
        
            TestLog.debug("InvalidLocatorException" + e.getMessageId());
            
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
            
        } catch (StreamException e){
        
            TestLog.debug("StreamException" + e.getMessageId());
        }
        
    }

    public class Listener implements StreamStateListener {

        public void streamStateChanged(int streamType, int newState) {
            TestLog.debug("Inside Listener, streamType:"+streamType + ", newState:" + newState);

            if ((newState == STREAM_STARTED) && (streamType == StreamType.LIVE)) {
            
                TestLog.debug("Inside Listener, play succeed...");

                try {

                    /**
                     * get Mosaic Service info
                     */
                    Stream stream = streammanager.getStream();
                    mosaicserviceLocator = stream.getServiceLocator();

                    DVBServiceLocator dvb = (DVBServiceLocator) mosaicserviceLocator;
                    TestLog.debug("serviceid="+dvb.getServiceId());
                    
                    MosaicServiceInfo mosaicInfo = siManager.getMosaicServiceInfo(mosaicserviceLocator);

                    TestLog.debug("get mosaicInfo.");
                    byte rows = mosaicInfo.getNumberOfHorizontalCells();
                    byte cols = mosaicInfo.getNumberOfVerticalCells();

                    TestLog.debug("mosaic rows=" + rows + ", cols=" + cols);

                    /**
                     * check mosaic rows and cols
                     */
                    if (rows!=MosaicSuite.MOSAIC_ROWS && cols!=MosaicSuite.MOSAIC_COLS){
                        TestLog.debug("case fail as mosaic rows or cols are not correct.");
                        return;
                    }
                    
                    mosaicCellList = mosaicInfo.getMosaicCellList();
                    
                    /**           
                     * init the current index as 0.
                     */
                    mosaicCellList.setCurrentIndex(0);

                    /**           
                     * test moving focus after wait for a while, to make sure PMT acquired. 
                     */
                    timer.setWaitTime(MosaicSuite.MOVE_FOCUS_WAIT);
                
                } catch (InvalidLocatorException e){
                
                    TestLog.debug("InvalidLocatorException" + e.getMessageId());
                    
                } catch (InvalidServiceException e){
                
                    TestLog.debug("InvalidServiceException" + e.getMessageId());

                } catch (StreamException e){
                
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
