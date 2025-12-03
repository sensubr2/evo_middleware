/* ***************************************************************************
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
 *  Task/Module Name    :  com.nds.droid.app
 *  File Name           :  TestApp.java
 *  Author              :  basavantak
 *
 *****************************************************************************
 */

import java.util.NoSuchElementException;
import java.util.Vector;

import com.nds.core.CoreApp;
import com.nds.core.vod.Stream;
import com.nds.droid.app.helper.MemoryAnalyser;
import com.nds.droid.app.screen.AppResultScreen;
import com.nds.droid.framework.testapp.DroidConfiguration;
import com.nds.droid.framework.testapp.DroidKeyHandler;
import com.nds.droid.framework.testapp.TestEndListener;
import com.nds.droid.framework.testapp.TestHarnessController;
import com.nds.droid.framework.util.ExtendedReport;
import com.nds.droid.framework.util.Logger;
import com.nds.droid.framework.util.Report;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.droid.LogMessenger;
import com.nds.epg.droid.RunTimeConfig;
import com.nds.epg.si.MonitorSITableStatusListener;
import com.nds.epg.si.SIManager;
import com.nds.epg.si.ServiceListUpdateEvent;
import com.nds.epg.si.ServiceListUpdateListener;
import com.nds.epg.si.event.DVBEvent;
import com.nds.epg.si.event.DVBEventFilter;
import com.nds.epg.si.event.DVBEventList;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.si.service.DVBServiceFilter;
import com.nds.epg.si.service.DVBServiceList;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;
import com.nds.epg.system.transportstream.CableDeliveryDescriptor;
import com.nds.epg.system.transportstream.DVBDeliveryDescriptor;
import com.nds.epg.system.transportstream.LNBConfig;
import com.nds.epg.system.transportstream.SatelliteDeliveryDescriptor;
import com.nds.epg.system.transportstream.SignalLockStatusListener;
import com.nds.epg.system.transportstream.TransportStream;
import com.nds.epg.system.transportstream.TransportStreamException;
import com.nds.epg.system.transportstream.TransportStreamList;
import com.nds.epg.system.transportstream.TransportStreamManager;
import com.nds.epg.system.transportstream.TunerStatus;
import com.nds.epg.system.transportstream.IPDeliveryDescriptor;


public class TestApp extends CoreApp {

	private int transportStreamIndex = -1;
	private static final int LNB_CONFIG_INDEX = 0;
	TransportStreamManager TP_SRM_MGR = null;
	TransportStream TP_SRM = null;
	TransportStreamList TP_SRM_LST = null;
	DVBDeliveryDescriptor DVB_DEL_DESC = null;
	SatelliteDeliveryDescriptor SAT_DEL_DESC = null;
	CableDeliveryDescriptor CABLE_DEL_DESC = null;
	IPDeliveryDescriptor IP_DEL_DESC = null;
	SignalLockListener SIG_LOCK_LIS = null;
	SignalLockListener SIG_LOCK_LIS_HYB = null;
	AppResultScreen screen = null;
	SIManager SI_MGR = null;
	MemoryAnalyser memoryAnalyser = null;
	FrameWorkLogger frameWorkLogger = null;
	DefaultLogger defaultLogger = null;
	Logger logger = null;
	DroidConfiguration droidConfiguration = null;
	RunTimeConfig runTimeConfig = null;
	DefaultLogger testAppLogger = new DefaultLogger();
	SITableStatusListener SI_TABLE_LIS = null;
	SITableStatusListener SI_TABLE_LIS_HYB = null;
	private int[] frontEndTypes = null;
	private boolean isHybrid  = false;
	private int siTableAcquiredIndx = 0;
	private NewServiceListUpdateListener newServiceListUpdateListener;
	private NewServiceListUpdateListener newServiceListUpdateListenerHybrid;
	private NewServiceListUpdateListenerNvram newServiceListUpdateListenerNvram;
	private int notifyServiceListUpdateIndex;
	private boolean isDroidConfigured;
	private String isFeatureEnabled;


	private class FrameWorkLogger implements Logger {

		private LogMessenger fileLogMessenger = null;
		FrameWorkLogger(int streamType, String filePath, boolean isReboot)
		{
			testAppLogger.log("fileLogMessenger: isReboot: " + isReboot);
			fileLogMessenger = new LogMessenger(streamType, -1, filePath, isReboot);
		}

		FrameWorkLogger(int streamType, int cache){
			fileLogMessenger = new LogMessenger(streamType, cache);
		}

		public void log(String msg) {
			fileLogMessenger.log(msg);
		}

		public void flush() {
			fileLogMessenger.write();
			fileLogMessenger.clear();
		}
		public void unInit()
		{
			fileLogMessenger.unInit();
		}

	}

	private class DefaultLogger implements Logger{


		DefaultLogger(){
		}
		DefaultLogger(int cache){
		}

		public void flush() {
		}

		public void log(String msg) {
			System.out.println(msg);
		}

		public void unInit(){
		}
	}

	public TestApp() {
		TestLog.setFWLogOn(false);
		testAppLogger.log("Droid TestApp >>");
	}

	public void start() {
		TestLog.info("Start >>");
		droidConfiguration = new DroidConfiguration();
		runTimeConfig = new RunTimeConfig();
		runTimeConfig.getRunTimeConfig();
		String configPath = runTimeConfig.getConfigFilePath();
		String streamFilePath = runTimeConfig.getStreamFilePath();
		isFeatureEnabled = runTimeConfig.getFeatureEnabled();
		int Front_End_Type = runTimeConfig.getFrontEndType();
		testAppLogger.log(" Front_End_type read from INI file (SAT = 0, CABLE = 1, IP = 2, TERRESTRIAL = 3) --> " +Front_End_Type);

		int i = 0;

		runTimeConfig.getRebootRunTimeConfig();
		/*
		 * changes for reboot handling
         * get reboot flag
		 */
		boolean rebootFlag = runTimeConfig.getRebootFlag();

		if (configPath != null) {
			droidConfiguration.setMasterConfigLinkPath(configPath);
			// droidConfiguration.setMasterConfigPath(configPath);
			// testAppLogger.log("Config file is : " + configPath);
			testAppLogger.log("MasterConfigLinkFile is : " + configPath);
		} else {
			droidConfiguration
					.setMasterConfigLinkPath("config/MasterConfigLink.xml");
			testAppLogger.log("MasterConfigLinkFile is : "
					+ "config/MasterConfigLink.xml");
		}

		if (streamFilePath != null
				&& runTimeConfig.getStreamType() == LogMessenger.STREAM_FILE) {
			frameWorkLogger = new FrameWorkLogger(LogMessenger.STREAM_FILE,
					streamFilePath, rebootFlag);
		} else {
			frameWorkLogger = new FrameWorkLogger(LogMessenger.STREAM_COM,
					null, rebootFlag);
		}
		/*
		 * if rebootFlag is true, then set droid configuration with
		 * rebootFlag, suiteCnt and test case count to be skipped
		 */
		if ( rebootFlag == true )
		{
			int suiteCount = runTimeConfig.getSuiteCount();
			int testCaseCount = runTimeConfig.getTestCaseCount();
			int sequenceCount = runTimeConfig.getSequenceCount();

			testAppLogger.log("rebootFlag is true, setting required values to droidConfiguration");
			droidConfiguration.setRebootFlag(rebootFlag);
			droidConfiguration.setSuiteCount(suiteCount);
			droidConfiguration.setTestCaseCount(testCaseCount);
			droidConfiguration.setSequenceCount(sequenceCount);
		}
		else
		{
			testAppLogger.log("rebootFlag is false, rebootFlag, suiteCount, testCaseCount are not set");
		}

		logger = frameWorkLogger;
		droidConfiguration.setLogger(frameWorkLogger);
		byte tranportStreamType = -1;

		droidConfiguration.setFwLog(runTimeConfig.getFwLog());
		droidConfiguration.setInterimLog(runTimeConfig.getInterimLog());

		try {
			SI_MGR = SIManager.getInstance();
			TP_SRM_MGR = TransportStreamManager.getInstance();
			TP_SRM_LST = TP_SRM_MGR.getTransportStreamList();
            
			/*
			 * setting Front_End_Type to MiddleWare passed from INI file
			 * */
			if((Front_End_Type >= 0)
					&& (Front_End_Type <= 3)) {
				int frontEnd[] = {Front_End_Type};
				testAppLogger.log(" Front_End_type going to set :" +frontEnd[0]);
				SystemManager.getInstance().setSelectedFrontEndTypes(frontEnd, true);
				testAppLogger.log("Front_End_type set with success");
			} else {
				testAppLogger.log("Front_End_type not setting from INI file or wrong Front_End_Type");
			}

			frontEndTypes = SystemManager.getInstance().getSelectedFrontEndTypes(SystemManager.FRONTEND_CONFIG_TYPE_UPDATED);
			testAppLogger.log(" frontEndTypes length:" +frontEndTypes.length);

			if (SystemManager.getInstance().isSetupDone()) {
				boolean GOT_NIT = false, GOT_BAT = false, GOT_SDT = false, GOT_TDT = false, GOT_TOT = false;
				testAppLogger.log("NVRAM set up done");
				GOT_NIT = SI_MGR
						.getSITableLoadStatus(MonitorSITableStatusListener.NIT_TABLE_ID);
				GOT_BAT = SI_MGR
						.getSITableLoadStatus(MonitorSITableStatusListener.BAT_TABLE_ID);
				GOT_SDT = SI_MGR
						.getSITableLoadStatus(MonitorSITableStatusListener.SDT_TABLE_ID);
				GOT_TDT = SI_MGR
						.getSITableLoadStatus(MonitorSITableStatusListener.TDT_TABLE_ID);
				GOT_TOT = SI_MGR
						.getSITableLoadStatus(MonitorSITableStatusListener.TOT_TABLE_ID);

				testAppLogger.log("GOT_NIT = " + GOT_NIT);
				testAppLogger.log("GOT_BAT = " + GOT_BAT);
				testAppLogger.log("GOT_SDT = " + GOT_SDT);
				testAppLogger.log("GOT_TDT = " + GOT_TDT);
				testAppLogger.log("GOT_TOT = " + GOT_TOT);

				if (GOT_NIT && GOT_BAT && GOT_SDT && GOT_TDT) // check if loaded already
				{
					testAppLogger.log("Got NIT, BAT, SDT and TDT. Configure Droid");
					ConfigureDroid();
				} else {
					if((isFeatureEnabled != null) && (isFeatureEnabled.trim().equals("FEATURE_MEDIA_GATEWAY_CLIENT"))) {
						testAppLogger.log(isFeatureEnabled);
						ConfigureDroid();
					} else {
						testAppLogger.log("Registering Listeners");
						SI_MGR.monitorSITableStatus(SIManager.ALL_TABLE_ID_MASK,
								new SITableStatusListenerNvram());
						/*
						 * adding new listener for getting NIT, BAT etc tables, 
						 * because going forward we need to use new listener for getting notified
						 * */
						SIManager.getInstance()
								.addServiceListUpdateListener(newServiceListUpdateListenerNvram = new NewServiceListUpdateListenerNvram());
					}
				}
			} else {
				for(i = 0; i < frontEndTypes.length; i++){
					transportStreamIndex = TP_SRM_MGR
							.getDefaultTransportStreamIndex(TransportStreamManager.TUNER_1);
					testAppLogger.log("transportStreamIndex is "
							+ transportStreamIndex);
					TP_SRM_LST.setCurrentIndex(transportStreamIndex);

					//TP_SRM = (TransportStream) TP_SRM_LST.getCurrentElement();
					
					/*
					* Getting the default transportstream values using frontend types, this gives the default values from client.h 
					* But before transportstream values was taking from array list (This was supports only for SAT & Cable descriptors) 
					*/
					testAppLogger.log("frontEndTypes["+i+"] " + frontEndTypes[i]);
					TP_SRM = (TransportStream)TP_SRM_MGR.getDefaultTransportStream(frontEndTypes[i]);

					tranportStreamType = TP_SRM.getTransportStreamType();
					testAppLogger.log("tranportStreamType: " + tranportStreamType);

					if(tranportStreamType == TransportStream.TS_TYPE_SATELLITE) {
						testAppLogger.log("Satellite  TS >>");
						SAT_DEL_DESC = (SatelliteDeliveryDescriptor) TP_SRM.getDeliveryDescriptorEx();
						TP_SRM.setDeliveryDescriptorEx(SAT_DEL_DESC);
					}
					else if(tranportStreamType == TransportStream.TS_TYPE_CABLE) {
						testAppLogger.log("Cable TS >>");
						CABLE_DEL_DESC = (CableDeliveryDescriptor) TP_SRM.getDeliveryDescriptorEx();
						TP_SRM.setDeliveryDescriptorEx(CABLE_DEL_DESC);
					}
					else if(tranportStreamType == TransportStream.TS_TYPE_IP) {
						testAppLogger.log("IP TS >>");
						IP_DEL_DESC = (IPDeliveryDescriptor) TP_SRM.getDeliveryDescriptorEx();
						TP_SRM.setDeliveryDescriptorEx(IP_DEL_DESC);
					}

					/*
					* Basically IP descriptor values doesn't stored in NVRAM.
					* On every bootup desc values reads directly from client.h.
					* So this below condition check will commits values to NVRAM only other than IP desc
					*/
					if(tranportStreamType != TransportStream.TS_TYPE_IP) {
						TP_SRM_MGR.commit(transportStreamIndex, TP_SRM);
						testAppLogger.log("TP_SRM Comit");
						TP_SRM_MGR.setDefaultTransportStream(TransportStreamManager.TUNER_1, transportStreamIndex, TP_SRM);
					}

					/*
					* As of now Hybrid box supports 2 frontend types.
					* Registering signal lock listner 2 times for Hybrid box else it register only once for normal box
 					*
					* NOTE: if box supports more than 2 frontend types in future, this below condition should be modify.
					*
					**/
					if(i == 0){
						TP_SRM_MGR.registerSignalListener(TransportStreamManager.TUNER_1, SIG_LOCK_LIS = new SignalLockListener());
					} else {
						TP_SRM_MGR.registerSignalListener(TransportStreamManager.TUNER_1, SIG_LOCK_LIS_HYB = new SignalLockListener());
					}

					TP_SRM_MGR.selectTransportStream(TransportStreamManager.TUNER_1,  TP_SRM);
					testAppLogger.log("Registered signal listener ");

					LNBConfig lnbConfig = (LNBConfig) TP_SRM_MGR.getLNBConfigList()
							.elementAt(LNB_CONFIG_INDEX);
					TP_SRM_MGR.selectLNBConfig(TransportStreamManager.TUNER_1,
							lnbConfig);
				}
			}
		} catch (IndexOutOfBoundsException e) {
			testAppLogger.log("ERR: Index OutOf Bounds : "+e.getMessage());
		} catch (NoSuchElementException e) {
			testAppLogger.log("ERR: NoSuch Element : "+e.getMessage());
		} catch (PersistentStoreException e) {
			testAppLogger.log("ERR: Persistent Store : "+e.getMessage());
		} catch (TransportStreamException e) {
			testAppLogger.log("ERR: TransportStreamException : "+e.getMessage());
			e.printStackTrace();
		} catch (InvalidParameterException e) {
			testAppLogger.log("ERR: InvalidParameterException : "+e.getMessage());
			e.printStackTrace();
		} catch (NullPointerException e) {
			// TODO: handle exception
		}
	}
	public class SignalLockListener implements SignalLockStatusListener {
		public void signalLockStatus(int tunerID, int lockStatus) {
			byte tranportStreamType = -1;
			tranportStreamType = TP_SRM.getTransportStreamType();
			testAppLogger.log("Got Signal Lock Status call back for the Tuner ID: "+tunerID);

			testAppLogger.log("tranportStreamType and lockStatus --> "+tranportStreamType+ "  "+lockStatus );
			if (lockStatus == TunerStatus.NOT_LOCKED) {
				testAppLogger.log("Signal is Not locked");
			} else if (lockStatus == TunerStatus.LOCKED) {
				testAppLogger.log("Signal is Locked");
				TestLog.info("Register MonitorSITableStatus >>");

				/*
				* Registering SI table listner 2 times only on hybrid box.
				* For normal box, this registers only once.
				*/
				if(!isHybrid) {
					isHybrid = true;
					if((isFeatureEnabled != null) && (isFeatureEnabled.trim().equals("FEATURE_MEDIA_GATEWAY_CLIENT"))) {
						testAppLogger.log(isFeatureEnabled);
						ConfigureDroid();
					} else {
						SIManager.getInstance().monitorSITableStatus(SIManager.ALL_TABLE_ID_MASK, SI_TABLE_LIS = new SITableStatusListener());
						SIManager.getInstance().addServiceListUpdateListener(newServiceListUpdateListener = new NewServiceListUpdateListener());
					}
				} else {
					SIManager.getInstance().monitorSITableStatus(SIManager.ALL_TABLE_ID_MASK, SI_TABLE_LIS_HYB = new SITableStatusListener());
					SIManager.getInstance().addServiceListUpdateListener(newServiceListUpdateListenerHybrid = new NewServiceListUpdateListener());
				}

				if(tranportStreamType == TransportStream.TS_TYPE_SATELLITE) {
					testAppLogger.log("Frequency: "+SAT_DEL_DESC.getFrequency());
					testAppLogger.log(" FECInnerRate: "+SAT_DEL_DESC.getFECInnerRate());
					testAppLogger.log(" ModType: "+SAT_DEL_DESC.getModType());
					testAppLogger.log(" SymbolRate: "+SAT_DEL_DESC.getSymbolRate());
					testAppLogger.log(" WestEastFlag: "+SAT_DEL_DESC.getWestEastFlag());
				}

				if(tranportStreamType == TransportStream.TS_TYPE_CABLE) {
					testAppLogger.log(" Frequency: "+CABLE_DEL_DESC.getFrequency());
					testAppLogger.log(" FECInnerRate: "+CABLE_DEL_DESC.getFECInnerRate());
					testAppLogger.log(" SymbolRate: "+CABLE_DEL_DESC.getSymbolRate());
				}
			} else {
				testAppLogger.log("No Signal !!!");
			}
		}
	}

	public class TestEndStatusListener implements TestEndListener	{
		private  Logger statusLogs = new DefaultLogger();
		public void endReport(Report report) {
			switch(report.getScenario())	{
			/*case Report.TESTCASE_REPORT:
				statusLogs.log("End of TestCase --> " + report.getName());
				if(report.isPassed())	{
					statusLogs.log("CI_CHECKPOINT TEST PASSED");
				}
				else	{
					statusLogs.log("CI_CHECKPOINT TEST FAILED");
				}
				break;
			case Report.SUITE_REPORT:
				statusLogs.log("End of Suite --> " + report.getName());
				if(report.isPassed())	{
					statusLogs.log("CI_CHECKPOINT TEST PASSED");
				}
				else	{
					statusLogs.log("CI_CHECKPOINT TEST FAILED");
				}
				break;*/
				case Report.COMPLETE_REPORT:
					statusLogs.log("End of all Suites --> " + report.getName());
					logger.unInit();
					statusLogs.log("CI_CHECKPOINT TOTAL_TESTCASE_COUNT : "
							+ (((ExtendedReport) report)
							.getTotalTestCasesExecuted()));
					statusLogs.log("CI_CHECKPOINT TOTAL_PASS_COUNT : "
							+ (((ExtendedReport) report).getTotalPassCount()));
					statusLogs.log("CI_CHECKPOINT TOTAL_FAIL_COUNT : "
							+ (((ExtendedReport) report).getTotalFailCount()));
					statusLogs.log("CI_CHECKPOINT TOTAL_ERROR_COUNT : "
							+ (((ExtendedReport) report).getTotalErrorCount()));
					int ciFailCount = ((ExtendedReport) report)
							.getTotalErrorCount()
							+ ((ExtendedReport) report).getTotalFailCount();
					statusLogs
							.log("CI_COUNT -> "
									+ ciFailCount
									+ " FAIL of "
									+ ((ExtendedReport) report)
									.getTotalTestCasesExecuted());
					if(report.isPassed())	{
						statusLogs.log("CI_CHECKPOINT TEST PASSED");
					}
					else	{
						statusLogs.log("CI_CHECKPOINT TEST FAILED");
					}

					break;


			}
		}
	}

	/*
	 * This listener will be called when run Droid clearing NVRAM.
	 * This is new implementation for new listener {@link ServiceListUpdateListener}
	 * */
	private class NewServiceListUpdateListener implements ServiceListUpdateListener {
		boolean GOT_NIT = false, GOT_BAT = false;
		public void notifyServiceListUpdate(ServiceListUpdateEvent event) {
			testAppLogger.log("notifyServiceListUpdate >>>");
			if ((event.getSource() == ServiceListUpdateEvent.SOURCE_HOME_NETWORK)
					&& (event.getStatus() == ServiceListUpdateEvent.STATUS_SUCCESS)) {
				if(SIManager.NIT_TABLE_ID_MASK == (event.getTableType() & SIManager.NIT_TABLE_ID_MASK)) {
					GOT_NIT = true;
					testAppLogger.log("GOT NIT");
				}
				if(SIManager.BAT_TABLE_ID_MASK == (event.getTableType() & SIManager.BAT_TABLE_ID_MASK)) {
					GOT_BAT = true;
					notifyServiceListUpdateIndex++;
					testAppLogger.log("GOT BAT");
				}

				if(GOT_NIT && GOT_BAT
						&& (frontEndTypes.length == notifyServiceListUpdateIndex)) { //condition to avoid configuring Droid multiple times in Hybrid Box 
					try {
						SystemManager.getInstance().setupDone();
						if(newServiceListUpdateListener != null) {
							SIManager.getInstance()
									.removeServiceListUpdateListener(newServiceListUpdateListener);
						}
						if(newServiceListUpdateListenerHybrid != null) {
							SIManager.getInstance()
									.removeServiceListUpdateListener(newServiceListUpdateListenerHybrid);
						}
					} catch(PersistentStoreException e) {
						testAppLogger.log("ERR: PersistentStoreException : "+e.getMessage());
					}

					try {
						if(SIG_LOCK_LIS != null) {
							TP_SRM_MGR.deRegisterSignalListener(TransportStreamManager.TUNER_1, SIG_LOCK_LIS);
						}
						if(SIG_LOCK_LIS_HYB != null) {
							TP_SRM_MGR.deRegisterSignalListener(TransportStreamManager.TUNER_1, SIG_LOCK_LIS_HYB);
						}
					} catch (InvalidParameterException e) {
						testAppLogger.log("ERR: InvalidParameterException : "+e.getMessage());
					}
		            
		            /*
		             * checking below condition to avoid configuring Droid multiple times because of registering two listeners
		             * {@link MonitorSITableStatusListener}, {@link ServiceListUpdateListener}
		             * */
					if(!isDroidConfigured)
						ConfigureDroid();
				}
			}
		}
	}

	/*
	* This Listner will be called only when run DROID without clearing NVRAM.
	* This takes the descriptor values from NVRAM.
	*/
	private class NewServiceListUpdateListenerNvram implements ServiceListUpdateListener {
		boolean GOT_NIT = false, GOT_BAT = false;
		public void notifyServiceListUpdate(ServiceListUpdateEvent event) {
			testAppLogger.log("notifyServiceListUpdate in NewServiceListUpdateListenerNvram >>>");
			if ((event.getSource() == ServiceListUpdateEvent.SOURCE_HOME_NETWORK)
					&& (event.getStatus() == ServiceListUpdateEvent.STATUS_SUCCESS)) {
				if(SIManager.NIT_TABLE_ID_MASK == (event.getTableType() & SIManager.NIT_TABLE_ID_MASK)) {
					GOT_NIT = true;
					testAppLogger.log("GOT NIT");
				}
				if(SIManager.BAT_TABLE_ID_MASK == (event.getTableType() & SIManager.BAT_TABLE_ID_MASK)) {
					GOT_BAT = true;
					testAppLogger.log("GOT BAT");
				}

				if(GOT_NIT && GOT_BAT) {
					try {
						SystemManager.getInstance().setupDone();
						SIManager.getInstance()
								.removeServiceListUpdateListener(newServiceListUpdateListenerNvram);
					} catch(PersistentStoreException e) {
						testAppLogger.log("ERR: PersistentStoreException : "+e.getMessage());
					}
		            
		            /*
		             * checking below condition to avoid configuring Droid multiple times because of registering two listeners
		             * {@link MonitorSITableStatusListener}, {@link ServiceListUpdateListener}
		             * */
					if(!isDroidConfigured)
						ConfigureDroid();
				}
			}
		}
	}

	private class SITableStatusListener implements MonitorSITableStatusListener {
		boolean GOT_NIT = false, GOT_BAT = false , GOT_SDT = false, GOT_TDT = false, GOT_TOT = false;
		StreamManager SRM_MGR = StreamManager.getInstance();
		Stream CURRENT_STREAM = null;
		EventLocator  CURRENT_EVENT_LOCATOR = null;
		Service SERVICE = null;
		ServiceLocator SERVICE_LOCATOR = null;
		DVBServiceFilter DVB_SRV_FILTER = null;
		DVBEventFilter DVB_EVT_FILTER = null;
		DVBServiceList DVB_SRV_LST = null;
		DVBService DVB_SRV = null;
		DVBEventList DVB_EVT_LIST = null;
		DVBEvent DVB_EVT = null;
		public void siTableAquired(int tableID, Vector object) {
			testAppLogger.log("SITableAcquired >>> [Table ID : "+tableID+"]");
			if(tableID == MonitorSITableStatusListener.NIT_TABLE_ID) {
				GOT_NIT = true;
				siTableAcquiredIndx++;
				testAppLogger.log("GOT NIT");
			} else if(tableID == MonitorSITableStatusListener.BAT_TABLE_ID) {
				GOT_BAT = true;
				testAppLogger.log("GOT BAT");
			} else if(tableID == MonitorSITableStatusListener.SDT_TABLE_ID) {
				GOT_SDT = true;
				testAppLogger.log("GOT SDT");
			} else if(tableID == MonitorSITableStatusListener.TDT_TABLE_ID) {
				GOT_TDT = true;
				testAppLogger.log("GOT TDT");
			} else if(tableID == MonitorSITableStatusListener.TOT_TABLE_ID) {
				GOT_TOT = true;
				testAppLogger.log("GOT TOT");
			}

			if(GOT_NIT && GOT_BAT && GOT_SDT && GOT_TDT &&
					(frontEndTypes.length == siTableAcquiredIndx)) /* This condition is to avoid to configure DROID multiple times on Hybrid box */
			{
				try {
					SystemManager.getInstance().setupDone();
				} catch(PersistentStoreException e)     {
					testAppLogger.log("ERR: PersistentStoreException : "+e.getMessage());
					e.printStackTrace();
				}

				try {
					if(SIG_LOCK_LIS != null) {
						TP_SRM_MGR.deRegisterSignalListener(TransportStreamManager.TUNER_1, SIG_LOCK_LIS);
					}
					if(SIG_LOCK_LIS_HYB != null) {
						TP_SRM_MGR.deRegisterSignalListener(TransportStreamManager.TUNER_1, SIG_LOCK_LIS_HYB);
					}
				} catch (InvalidParameterException e) {
					testAppLogger.log("ERR: InvalidParameterException : "+e.getMessage());
					e.printStackTrace();
				}

				if(null != SI_TABLE_LIS){
					SI_MGR.clearSITableStatusMonitor(SIManager.ALL_TABLE_ID_MASK, SI_TABLE_LIS);
				}
				if(null != SI_TABLE_LIS_HYB){
					SI_MGR.clearSITableStatusMonitor(SIManager.ALL_TABLE_ID_MASK, SI_TABLE_LIS_HYB);
				}
            
            /*
             * checking below condition to avoid configuring Droid multiple times because of registering two listeners
             * {@link MonitorSITableStatusListener}, {@link ServiceListUpdateListener}
             * */
				if(!isDroidConfigured)
					ConfigureDroid();
			}
		}
	}

	/*
	* This Listner will be called only when run DROID without clearing NVRAM.
	* This takes the descriptor values from NVRAM.
	*/
	private class SITableStatusListenerNvram implements MonitorSITableStatusListener {
		boolean GOT_NIT = false, GOT_BAT = false , GOT_SDT = false, GOT_TDT = false, GOT_TOT = false;
		StreamManager SRM_MGR = StreamManager.getInstance();
		Stream CURRENT_STREAM = null;
		EventLocator  CURRENT_EVENT_LOCATOR = null;
		Service SERVICE = null;
		ServiceLocator SERVICE_LOCATOR = null;
		DVBServiceFilter DVB_SRV_FILTER = null;
		DVBEventFilter DVB_EVT_FILTER = null;
		DVBServiceList DVB_SRV_LST = null;
		DVBService DVB_SRV = null;
		DVBEventList DVB_EVT_LIST = null;
		DVBEvent DVB_EVT = null;
		public void siTableAquired(int tableID, Vector object) {
			testAppLogger.log("SITableAcquired >>> [Table ID : "+tableID+"]");
			if(tableID == MonitorSITableStatusListener.NIT_TABLE_ID)
			{
				GOT_NIT = true;
				testAppLogger.log("GOT NIT");
			} else if(tableID == MonitorSITableStatusListener.BAT_TABLE_ID) {
				GOT_BAT = true;
				testAppLogger.log("GOT BAT");
			} else if(tableID == MonitorSITableStatusListener.SDT_TABLE_ID) {
				GOT_SDT = true;
				testAppLogger.log("GOT SDT");
			} else if(tableID == MonitorSITableStatusListener.TDT_TABLE_ID) {
				GOT_TDT = true;
				testAppLogger.log("GOT TDT");
			} else if(tableID == MonitorSITableStatusListener.TOT_TABLE_ID) {
				GOT_TOT = true;
				testAppLogger.log("GOT TOT");
			}

			if(GOT_NIT && GOT_BAT && GOT_SDT && GOT_TDT) {
				try {
					SystemManager.getInstance().setupDone();
				} catch(PersistentStoreException e)		{
					testAppLogger.log("ERR: PersistentStoreException : "+e.getMessage());
					e.printStackTrace();
				}

				if(SIG_LOCK_LIS != null){
					try {
						TP_SRM_MGR.deRegisterSignalListener(TransportStreamManager.TUNER_1, SIG_LOCK_LIS);
					} catch (InvalidParameterException e) {
						testAppLogger.log("ERR: InvalidParameterException : "+e.getMessage());
						e.printStackTrace();
					}
				}
				SI_MGR.clearSITableStatusMonitor(SIManager.ALL_TABLE_ID_MASK, this);
		
		/*
         * checking below condition to avoid configuring Droid multiple times because of registering two listeners
         * {@link MonitorSITableStatusListener}, {@link ServiceListUpdateListener}
         * */
				if(!isDroidConfigured)
					ConfigureDroid();
			}
		}
	}

	private void ConfigureDroid()	{	
		/*  Dont remove below log : used by CI  */
		isDroidConfigured = true;
		testAppLogger.log("Configuring Droid");
		screen = AppResultScreen.getInstance();
		droidConfiguration.setDebugLogMask(DroidConfiguration.DEBUG_MSG_FAILURE);
		droidConfiguration.setAppEngineCacheSize(60*1024); //60KB
		droidConfiguration.setScreenObj(screen);
		memoryAnalyser = new MemoryAnalyser();
		droidConfiguration.setMemoryAnalyser(memoryAnalyser);
		TestHarnessController testHarnessController = TestHarnessController.getInstance();
		testHarnessController.init(droidConfiguration);
		testHarnessController
				.registerTestCaseStatusListner(new TestEndStatusListener());
		testHarnessController.openLinkConfigFile();
	}

	public boolean keyDown(java.awt.Event e, int key)
	{
		boolean isKeyConsumed = false;
		DroidKeyHandler DKHObj = new DroidKeyHandler();
		if(DKHObj != null)
		{
			isKeyConsumed = DKHObj.droidKeydown(e, key);
		}
		return isKeyConsumed;
	}

	public void stop() {
		testAppLogger.log("Stop >>");
	}

}




