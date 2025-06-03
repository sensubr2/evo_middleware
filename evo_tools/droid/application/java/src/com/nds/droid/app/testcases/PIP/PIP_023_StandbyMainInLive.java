package com.nds.droid.app.testcases.PIP;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.playercontext.StreamStateEvent;
import com.nds.epg.si.service.Service;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.system.SystemManager;
import com.nds.epg.system.persistentstore.PersistentStoreException;

/**
 * @author chandrababuk
 *
 */
public class PIP_023_StandbyMainInLive extends TestCase implements StreamStateListener {

	private StreamManager streamManager = null;
	private SystemManager systemManager = null;
		
	private Service mainService = null;

	private boolean isFirstTimeMainTuned = false;
	private boolean isMainTuned = false;
	private boolean isInSTBNormalMode = false;
		
	private int currentSTBMode = -2;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_023_StandbyMainInLive][init()] Inside init()");

		TestLog.info("[PIP_023_StandbyMainInLive][init()] Get SystemManager");
		systemManager = SystemManager.getInstance();
		
		TestLog.info("[PIP_023_StandbyMainInLive][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();

		try {
			TestLog.info("[PIP_023_StandbyMainInLive][init()] Register Listener with Stream Tune State Listener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			mainService = PIPSuite.getService(PIPSuite.MAIN_CHANNEL);
			
			TestLog.info("[PIP_023_StandbyMainInLive][init()] Tune in Main");
			streamManager.tune(mainService.getServiceLocator());
			
			TestLog.info("[PIP_023_StandbyMainInLive][init()] Wait for Sec");
			stall(PIPSuite.TUNE_STALL_TIME);
			
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_023_StandbyMainInLive][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_023_StandbyMainInLive][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_023_StandbyMainInLive][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_023_StandbyMainInLive][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_023_StandbyMainInLive][execute()] Inside execute()");
		
		try {
			
			if(isInSTBNormalMode &&(systemManager.getSTBOperatingMode()  == SystemManager.OPERATING_MODE_NORMAL)){
					
				TestLog.info("[PIP_023_StandbyMainInLive][execute()] Tune to Service in Main");
				streamManager.tune(mainService.getServiceLocator());
				
				TestLog.info("[PIP_023_StandbyMainInLive][execute()] Wait for tune service");
				stall(PIPSuite.TUNE_STALL_TIME);
				
			}
		
		} catch (InvalidLocatorException e) {
			TestLog
					.info("[PIP_023_StandbyMainInLive][execute()] InvalidLocatorException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (StreamException e) {
			TestLog
				.info("[PIP_023_StandbyMainInLive][execute()] StreamException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (PersistentStoreException e) {
			TestLog.info("[PIP_023_StandbyMainInLive][execute()] PersistentStoreException : "+e.getExceptionID());
		}
		TestLog.info("[PIP_023_StandbyMainInLive][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_023_StandbyMainInLive][unInit()] Inside unInit()");
		
		
		try {
		
			if(systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY){
				systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
			}
	
		} catch (InvalidParameterException e) {
			TestLog
					.info("[PIP_023_StandbyMainInLive][unInit()] InvalidParameterException : "+e.getMessageId());
		} catch (PersistentStoreException e) {
			TestLog
					.info("[PIP_023_StandbyMainInLive][unInit()] PersistentStoreException : "+e.getExceptionID());
		}
			
		
		
		streamManager = null;
		systemManager = null;
		mainService = null;
		
		
		TestLog.info("[PIP_023_StandbyMainInLive][unInit()] Exit from unInit()");
	}
	

	public void streamStateChanged(int streamType, int newState) {
		TestLog
			.info("[PIP_023_StandbyMainInLive][streamStateChanged()] Inside streamStateChanged()");
		
		TestLog.info("[PIP_023_StandbyMainInLive][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
				
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
				if(!isFirstTimeMainTuned){
					try {
											
						currentSTBMode = systemManager.getSTBOperatingMode();
						TestLog.info("[PIP_023_StandbyMainInLive][streamStateChanged()] Got current STB operation mode : "+currentSTBMode);
						
						if(currentSTBMode == SystemManager.OPERATING_MODE_NORMAL){
							
							TestLog.info("[PIP_023_StandbyMainInLive][streamStateChanged()] Stop stream");
							streamManager.getStream().stop();
							
							TestLog.info("[PIP_023_StandbyMainInLive][streamStateChanged()] Set STB operation mode to Standby");
							systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);
																					
							TestLog.info("[PIP_023_StandbyMainInLive][streamStateChanged()] Wait stall for standby");
							stall(PIPSuite.STANDBY_STALL_TIME);
							
						}
						isFirstTimeMainTuned = true;
					} catch (InvalidParameterException e) {
						TestLog
								.info("[PIP_023_StandbyMainInLive][streamStateChanged()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
					} catch (PersistentStoreException e) {
						TestLog
							.info("[PIP_023_StandbyMainInLive][streamStateChanged()] PersistentStoreException : "+e.getExceptionID()+" : "+e.getMessage());
					} catch (StreamException e) {
						TestLog
							.info("[PIP_023_StandbyMainInLive][streamStateChanged()] StreamException : "+e.getMessage());
					}
				} else {
					
					setResult(PASS);
					
					try {
						
						TestLog.info("[PIP_023_StandbyMainInLive][streamStateChanged()] De Register StreamTuneStateListener from SteramManager");
						streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
						
						if(isMainTuned){
							TestLog.info("[PIP_023_StandbyMainInLive][streamStateChanged()] Stop stream");
							streamManager.getStream().stop();
						}
						
						
					} catch (InvalidParameterException e) {
						TestLog.info("[PIP_023_StandbyMainInLive][streamStateChanged()] InvalidParameterException : " + e.getMessage());
					} catch (StreamException e) {
						TestLog.info("[PIP_023_StandbyMainInLive][streamStateChanged()] StreamException : " + e.getMessage());
					}
					
					stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
				}
				
			} else if (newState == StreamState.STREAM_STATE_STOPPED){
				isMainTuned = false;
				try {
					currentSTBMode = systemManager.getSTBOperatingMode();
					TestLog.info("[PIP_023_StandbyMainInLive][streamStateChanged()] Got current STB operation mode : "+currentSTBMode);
					
					if(currentSTBMode == SystemManager.OPERATING_MODE_STANDBY){
						
						TestLog.info("[PIP_023_StandbyMainInLive][streamStateChanged()] Set STB operation mode to Normal");
						systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
						
						TestLog.info("[PIP_023_StandbyMainInLive][streamStateChanged()] Wait for Normal");
						stall(PIPSuite.STANDBY_STALL_TIME);
						
						isInSTBNormalMode = true;
						
					}
					
				} catch (PersistentStoreException e1) {
					TestLog
							.info("[PIP_023_StandbyMainInLive][streamStateChanged()] PersistentStoreException : "+e1.getExceptionID()+" : "+e1.getMessage());
				} catch (InvalidParameterException e) {
					TestLog
					.info("[PIP_023_StandbyMainInLive][streamStateChanged()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
				}				
				
			}
			
		} else {
			setResult(FAIL);
		}
		
		TestLog.info("[PIP_023_StandbyMainInLive][streamStateChanged()] Exit from streamStateChanged()");
	}

}
