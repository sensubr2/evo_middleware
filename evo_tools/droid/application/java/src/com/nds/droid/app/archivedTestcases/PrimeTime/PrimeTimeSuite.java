/* ***************************************************************************
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  DBS
 *  Task/Module Name    :  Prime Time
 *  File Name           :  PrimeTimeSuite.java
 *  Author              :  avinashm
 *
 *****************************************************************************
 */
 
package com.nds.droid.app.testcases.PrimeTime;

import java.io.IOException;

import com.nds.core.ObjectNotCreatedException;
import com.nds.droid.app.helper.TimerListener;
import com.nds.droid.app.helper.TimerManager;
import com.nds.droid.framework.testapp.Suite;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.EPGTime;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.DroidConfig;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.SystemState;
import com.nds.epg.system.SystemStateChangeListener;
import com.nds.epg.system.PVRException;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.Event;
import com.nds.epg.si.event.EventList;
import com.nds.epg.si.event.EventFilter;
import com.nds.epg.si.event.InvalidEventFilterException;
import com.nds.epg.xtvsi.BookingException;
import com.nds.epg.xtvsi.XTVCollectionInfoList;
import com.nds.epg.xtvsi.XTVCollectionInfo;
import com.nds.epg.xtvsi.XTVManager;
import com.nds.epg.xtvsi.CancelOption;
import com.nds.epg.xtvsi.BookingOptions;
import com.nds.epg.xtvsi.BookingType;
import com.nds.droid.app.helper.ServiceSelector;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceList;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.service.InvalidServiceException;

public class PrimeTimeSuite extends Suite{

    static final int TWO_MIN_BUFFER = 120;
    static final int WAIT_FOR_EIT_SEC = 600; /*Waiting time for EIT to load, in seconds*/
    static final int ONE_HOUR_IN_SEC = 3600;
    static final int GUARD_TIME_IN_SEC = 3600;

    private SystemManager systemManager = null;

    public static int channelNumber1;
    public static int channelNumber2;
    public static int channelNumber3;
    
    
    public void init(TestCaseParam param) {
        TestLog.info("init start");
        
        /* read project specific cfg params from droid.cfg file */
        readDroidCfgParam();
        systemManager = SystemManager.getInstance();
        try{
            systemManager.enablePVRMode();
        }catch(PVRException e){
        TestLog.info("Caught PVR exception: " );
        e.printStackTrace();
            }
            
        stall(WAIT_FOR_EIT_SEC * 1000); /*Stall for ten minutes for EIT table to be loaded*/
        TestLog.info("init end");
    }

    public void unInit() {
        TestLog.info("unInit start");
        
        TestLog.info("unInit end");
    }

    public void readDroidCfgParam(){
        TestLog.info("Inside readDroidCfgParam ");
        DroidConfig droidCfg = new DroidConfig();
        
        TestLog.info("readDroidCfgParam start");
        
        try {
            droidCfg.openDroidCfgFile();
            channelNumber1 = droidCfg.getInteger("PRIME_TIME", "PRIME_TIME_CH_NUM_1");
            channelNumber2 = droidCfg.getInteger("PRIME_TIME", "PRIME_TIME_CH_NUM_2");
            channelNumber3 = droidCfg.getInteger("PRIME_TIME", "PRIME_TIME_CH_NUM_3");
            
            TestLog.debug("init channelNumber1: " + channelNumber1);
            TestLog.debug("init channelNumber2: " + channelNumber2);
            TestLog.debug("init channelNumber3: " + channelNumber3);
            
            droidCfg.closeFile();
        } catch (IOException e) {
            TestLog.info("readDroidCfgParam IOException while openDroidCfgFile or closeFile call " + e.getMessage());          
            e.printStackTrace();
        }catch (InvalidParameterException e1) {
            TestLog.info("readDroidCfgParam InvalidParameterException while openDroidCfgFile or closeFile call " + e1.getMessage());           
            e1.printStackTrace();
        }
        
        TestLog.info("readDroidCfgParam end");
    }
}

