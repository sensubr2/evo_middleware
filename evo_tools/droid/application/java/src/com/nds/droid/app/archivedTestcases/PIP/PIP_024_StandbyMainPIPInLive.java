package com.nds.droid.app.testcases.PIP;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.playercontext.PlayerContext;
import com.nds.epg.playercontext.PlayerContextEvent;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextManager;
import com.nds.epg.playercontext.PlayerContextStatusListener;
import com.nds.epg.playercontext.StreamStateEvent;
import com.nds.epg.si.service.DVBService;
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
public class PIP_024_StandbyMainPIPInLive extends TestCase implements StreamStateListener,PlayerContextStatusListener{

	private StreamManager streamManager = null;
	private SystemManager systemManager = null;
	private PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
		
	private Service mainService = null;
	private Service pipService = null;
	
	private boolean isMainTuned = false;
	private boolean isPIPTuned = false;
	private boolean isFirstTimeMainTuned = false;
	private boolean isFirstTimePIPTuned = false;
	private boolean isInSTBNormalMode = false;
	
	private int currentSTBMode = -2;
	
	private int pipContextId = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_024_StandbyMainPIPInLive][init()] Inside init()");

		TestLog.info("[PIP_024_StandbyMainPIPInLive][init()] Get SystemManager");
		systemManager = SystemManager.getInstance();
		
		TestLog.info("[PIP_024_StandbyMainPIPInLive][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		try {
			
			TestLog.info("[PIP_024_StandbyMainPIPInLive][init()] Register Listener with Stream State Listener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			mainService = PIPSuite.getService(PIPSuite.MAIN_CHANNEL);
			
			TestLog.info("[PIP_024_StandbyMainPIPInLive][init()] Tune in Main");
			streamManager.tune(mainService.getServiceLocator());
			
			TestLog.info("[PIP_024_StandbyMainPIPInLive][init()] Wait for tune");
			stall(PIPSuite.TUNE_STALL_TIME);
			
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_024_StandbyMainPIPInLive][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_024_StandbyMainPIPInLive][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_024_StandbyMainPIPInLive][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_024_StandbyMainPIPInLive][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_024_StandbyMainPIPInLive][execute()] Inside execute()");
		
		if(isInSTBNormalMode){
						
			try {
				TestLog.info("[PIP_024_StandbyMainPIPInLive][execute()] Tune in Main");
				streamManager.tune(mainService.getServiceLocator());
				
				TestLog.info("[PIP_024_StandbyMainPIPInLive][execute()] Wait for tune in main");
				stall(PIPSuite.TUNE_STALL_TIME * 2);
				
			} catch (InvalidLocatorException e) {
				TestLog.info("[PIP_024_StandbyMainPIPInLive][execute()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
			} catch (StreamException e) {
				TestLog.info("[PIP_024_StandbyMainPIPInLive][execute()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
			}
			
		}		
		
		TestLog.info("[PIP_024_StandbyMainPIPInLive][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_024_StandbyMainPIPInLive][unInit()] Inside unInit()");
		
		try {
			
			if(systemManager.getSTBOperatingMode() == SystemManager.OPERATING_MODE_STANDBY){
				systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
			}
		
		} catch (InvalidParameterException e) {
			TestLog
					.info("[PIP_024_StandbyMainPIPInLive][unInit()] InvalidParameterException : "+e.getMessageId());
		} catch (PersistentStoreException e) {
			TestLog
					.info("[PIP_024_StandbyMainPIPInLive][unInit()] PersistentStoreException : "+e.getExceptionID());
		}
		
		streamManager = null;
		systemManager = null;
		playerContextManager = null;
		mainService = null;
		pipService = null;
		playerContexts = null;
		playerContext = null;
		
		TestLog.info("[PIP_024_StandbyMainPIPInLive][unInit()] Exit from unInit()");
	}
	
	public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
		StreamStateEvent streamStateEvent = null;
		TestLog.info("[PIP_024_StandbyMainPIPInLive][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
		
		TestLog.info("[PIP_024_StandbyMainPIPInLive][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
		try {
			
			switch (playerContextEvent.getType()) {
			
			case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
				
				
				TestLog.info("[PIP_024_StandbyMainPIPInLive][receivePlayerContextUpdate()] Got StreamStaeEvent");
				streamStateEvent = (StreamStateEvent) playerContextEvent;
				
				TestLog.info("[PIP_024_StandbyMainPIPInLive][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
								
				if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
					
					if(streamStateEvent.getState() == StreamState.STREAM_STATE_STARTED){
						isPIPTuned = true;
						if(!isFirstTimePIPTuned){
							
							if(isMainTuned){
												
								TestLog.info("[PIP_024_StandbyMainPIPInLive][receivePlayerContextUpdate()] Stop stream");
								streamManager.getStream().stop();						
								
								TestLog.info("[PIP_024_StandbyMainPIPInLive][receivePlayerContextUpdate()] Stall for stopping main stream");
								stall(PIPSuite.STOP_STALL_TIME);
								
							} else {
								setResult(FAIL);
							}
							
							isFirstTimePIPTuned = true;
							
						} else {
							
							setResult(PASS);
							
							
							
							TestLog.info("[PIP_024_StandbyMainPIPInLive][receivePlayerContextUpdate()] De Register StreamTuneStateListener,StreamStateListener from SteramManager");
							streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
							
							if(isMainTuned){
								TestLog.info("[PIP_024_StandbyMainPIPInLive][receivePlayerContextUpdate()] Stop stream");
								streamManager.getStream().stop();
							}
							
							TestLog.info("[PIP_024_StandbyMainPIPInLive][receivePlayerContextUpdate()] Get PIP PlayerContext");
							playerContext = playerContextManager.getContext(pipContextId);
							
							TestLog.info("[PIP_024_StandbyMainPIPInLive][receivePlayerContextUpdate()] Remove Listener from Player Context");
							playerContext.removeListener(this);
							
							if(isPIPTuned){
								TestLog.info("[PIP_024_StandbyMainPIPInLive][receivePlayerContextUpdate()] Stop PIP Player Context");
								playerContext.stop();
							}
									
							
							stall(PIPSuite.STALL_FOR_STOPALL_STREAMS);
						}
						
					} else if(streamStateEvent.getState() == StreamState.STREAM_STATE_STOPPED){
						
						isPIPTuned = false;
						
						currentSTBMode = systemManager.getSTBOperatingMode();
						TestLog.info("[PIP_024_StandbyMainPIPInLive][receivePlayerContextUpdate()] Got current STB operation mode : "+currentSTBMode);
						
						if(currentSTBMode == SystemManager.OPERATING_MODE_STANDBY){
											
							TestLog.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] Set STB operation mode to Normal");
							systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_NORMAL);
							
							TestLog.info("[PIP_024_StandbyMainPIPInLive][receivePlayerContextUpdate()] Wait stall for normal");
							stall(PIPSuite.STANDBY_STALL_TIME);
							
							isInSTBNormalMode = true;
						}
											
					}
					
				} else {
					//setResult(FAIL);
				}
				
				
				
				break;	
			
			default:
				break;
			} 

		} catch (StreamException e) {
			TestLog.info("[PIP_024_StandbyMainPIPInLive][receivePlayerContextUpdate()] StreamException : "+e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_024_StandbyMainPIPInLive][receivePlayerContextUpdate()] InvalidParameterException : " + e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_024_StandbyMainPIPInLive][receivePlayerContextUpdate()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (PersistentStoreException e) {
			TestLog.info("[PIP_024_StandbyMainPIPInLive][receivePlayerContextUpdate()] PersistentStoreException : "+e.getExceptionID()+" : "+e.getMessage());
		} 

		TestLog.info("[PIP_024_StandbyMainPIPInLive][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
	}


	public void streamStateChanged(int streamType, int newState) {
		TestLog
			.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] Inside streamStateChanged()");
		
		TestLog.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
		
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
				if(!isFirstTimeMainTuned){
					
					isMainTuned = true;
					//isTuned = true;
					TestLog.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] Get PlaterContext Manager");
					playerContextManager = PlayerContextManager.getInstance();
					
					
					//create MainWindow Context
					try {
						TestLog.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] Get playerContexts");
						playerContexts = playerContextManager.getContext();
						TestLog.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
					} catch (PlayerContextException e) {
						if(e.getMessageId() == PlayerContextException.GET_FAILED){
							TestLog.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] Get Player Context Failed");
						}
					}
					
					//create PIP context
					for(int index = 0; index < playerContexts.length; index++){
						
						playerContext = playerContexts[index];
						
						if(!playerContext.isPrimary()){
							TestLog.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] Add Listener with PIP PlayerContext");
							playerContext.addListener(this);
							pipContextId = playerContext.getContextID();
							TestLog.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] PIP ContextId : "+pipContextId);
							break;
						} else {
							//mainContextId = playerContext.getContextID();
							TestLog.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] No PIP PlayerContext");
						}
					}

					try {
						TestLog.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] Tune to Locator in PIP Window");
						pipService = (DVBService) PIPSuite.getService(PIPSuite.PIP_CHANNEL);
						playerContext.select(pipService.getServiceLocator());
						
						TestLog.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] Waiting for tune in PIP");
						stall(PIPSuite.TUNE_STALL_TIME);
						
					} catch (PlayerContextException e) {
						if(e.getMessageId() == PlayerContextException.OPERATION_FAILED){
							TestLog.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] Select ServiceLocator Operation failed");
						}
					}
				
					isFirstTimeMainTuned = true;
				
				} else {
					
					try {
						TestLog.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] Tune to Locator in PIP Window");
						pipService = (DVBService) PIPSuite.getService(1);
						playerContext.select(pipService.getServiceLocator());
						
						TestLog.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] Waiting for tune in PIP");
						stall(PIPSuite.TUNE_STALL_TIME);
						
					} catch (PlayerContextException e) {
						if(e.getMessageId() == PlayerContextException.OPERATION_FAILED){
							TestLog.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] Select ServiceLocator Operation failed");
						}
					}
				}
				
			} else if (newState == StreamState.STREAM_STATE_STOPPED){
				isMainTuned = false;
				if(isPIPTuned){
					
					try {
						TestLog.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] Stop PIP Player Context");
						playerContext.stop();
						
						currentSTBMode = systemManager.getSTBOperatingMode();
						TestLog.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] Got current STB operation mode : "+currentSTBMode);
						
						if(currentSTBMode == SystemManager.OPERATING_MODE_NORMAL){
							
							TestLog.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] Set STB operation mode to Standby");
							systemManager.setSTBOperatingMode(SystemManager.OPERATING_MODE_STANDBY);
							
							isInSTBNormalMode = false;
							
							TestLog.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] Wait for standby");
							stall(PIPSuite.STANDBY_STALL_TIME);
							
						}
						
					} catch (PersistentStoreException e) {
						TestLog
								.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] PersistentStoreException : "+e.getExceptionID()+" : "+e.getMessage());
					} catch (InvalidParameterException e) {
						TestLog
						.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] InvalidParameterException : "+e.getMessageId()+" : "+e.getMessage());
					} catch (PlayerContextException e) {
						TestLog
						.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] PersistentStoreException : "+e.getMessage());
					}	
					
					
					TestLog.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] Stall for stopping pip stream");
					stall(PIPSuite.STOP_STALL_TIME);
				}							
				
			}
			
		} else {
			setResult(FAIL);
		}
		

		TestLog
			.info("[PIP_024_StandbyMainPIPInLive][streamStateChanged()] Exit from streamStateChanged()");
	}

}