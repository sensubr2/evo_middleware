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
import com.nds.epg.playercontext.TuneStatusEvent;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamState;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.appbase.Locator;

public class PIP_072_FastChannelZapinPIP extends TestCase implements StreamStateListener{
	
	private StreamManager streamManager = null;
	PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	
	private PlayerContextStatusListenerImpl listener = new PlayerContextStatusListenerImpl();
	
	private boolean isMainTuned = false;
	private boolean isPIPTuned = false;
	private boolean isPIPFirstTimeTuned = false;
	
	//private int mainContextId = -1;
	private int pipContextId = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {
		TestLog.info("[PIP_072_FastChannelZapinPIP][init()] Inside init()");

		TestLog.info("[PIP_072_FastChannelZapinPIP][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();

		try {
			TestLog.info("[PIP_072_FastChannelZapinPIP][init()] Register Listener with Stream State Listener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_072_FastChannelZapinPIP][init()] Tune in Main");
			streamManager.tune(PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL));
						
			TestLog.info("[PIP_072_FastChannelZapinPIP][init()] Waiting for tune");
			stall(PIPSuite.TUNE_STALL_TIME);
					
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_072_FastChannelZapinPIP][init()] InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_072_FastChannelZapinPIP][init()] StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_072_FastChannelZapinPIP][init()] InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_072_FastChannelZapinPIP][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_072_FastChannelZapinPIP][execute()] Inside execute()");
		
		try {
			
			if(streamManager != null){
				if(isMainTuned){
					
					TestLog.info("[PIP_072_FastChannelZapinPIP][execute()] Stop stream");
					streamManager.getStream().stop(); 
																
				}
			}
						
			if(playerContext != null){
				
				if(isPIPTuned){
					TestLog.info("[PIP_072_FastChannelZapinPIP][execute()] Stop PIP Player Context");
					playerContext.stop();
				}
			}
			
			stall(PIPSuite.STOP_STALL_TIME);
			
		} catch (StreamException e) {
			TestLog.info("[PIP_072_FastChannelZapinPIP][execute()] StreamException : "+e.getMessageId()+" : "+ e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_072_FastChannelZapinPIP][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		}
		
		TestLog.info("[PIP_072_FastChannelZapinPIP][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_072_FastChannelZapinPIP][unInit()] Inside unInit()");
		
		try {
			
			TestLog.info("[PIP_072_FastChannelZapinPIP][unInit()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
						
			if(playerContext != null){
				
				TestLog.info("[PIP_072_FastChannelZapinPIP][unInit()] Remove Listener from Player Context");
				playerContext.removeListener(listener);
				
			}
			
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_072_FastChannelZapinPIP][unInit()] InvalidParameterException : " + e.getMessage());
		}
		
		/*TestLog.info("[PIP_072_FastChannelZapinPIP][unInit()] Is Main Tuned Status : "+isMainTuned +" Is Pip Tuned Status : "+isPIPTuned +"Is Pip First Time Tuned"+isPIPFirstTimeTuned);
		
		if(isMainTuned && isPIPTuned && isPIPFirstTimeTuned){
			setResult(PASS);
		} else {
			setResult(FAIL);
		}*/
		
		TestLog.info("[PIP_072_FastChannelZapinPIP][unInit()] Is Main Status : "+isMainTuned +" Is Pip Status : "+isPIPTuned);
		
		
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		listener = null;
		
		
		TestLog.info("[PIP_072_FastChannelZapinPIP][unInit()] Exit from unInit()");
	}
	
	class PlayerContextStatusListenerImpl implements PlayerContextStatusListener {

		public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
			
			StreamStateEvent streamStateEvent = null;
			int tuneState = -1;
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
			
			switch (playerContextEvent.getType()){
			
			case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
				TestLog
				.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Got StreamStateEvent");
				streamStateEvent = (StreamStateEvent) playerContextEvent;
				
				TestLog
						.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event Status : "+streamStateEvent.getState());
				if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
					
					if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
						if(!isPIPFirstTimeTuned){

							isPIPFirstTimeTuned = true;
						
							//setResult(PASS);
							isPIPTuned = true;
							
							try {
								
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Tune to Locator in PIP Window");
								for(int i = 3 ; i < 10; i++){
                                                    Locator locator1 = PIPSuite.getServiceLocator(i);
                                                    if (null != locator1)
									tuneState = playerContext.select(locator1);
									TestLog
											.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] TuneState : "+tuneState);
								}
								
								if(tuneState ==  TuneStatusEvent.TUNE_SKIPPED){
                                    TestLog.info("testcase passed");
									setResult(PASS);
								} else {
									setResult(FAIL);
								}
								
								//TestLog.info("[PIP_072_FastChannelZapinPIP][execute()] Waiting for tune");			
								//stall(PIPSuite.TUNE_STALL_TIME);
								
							} catch (PlayerContextException e) {
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
							}
							
						}				
					} else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
						TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Stream state stopped");
						isPIPTuned = false;
					}
					
				} else {
					TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Invalid Stream type. Stream Type : "+streamStateEvent.getStreamType());
					isPIPTuned = false;
				}
								
				break;
				
			default:
				break;
			} 
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Is PIP status : "+isPIPTuned);
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
		}
		
		
	}


	public void streamStateChanged(int streamType, int newState) {
		
		TestLog.info("[PIP_072_FastChannelZapinPIP][streamStateChanged()] Inside streamStateChanged()");
		
		TestLog.info("[PIP_072_FastChannelZapinPIP][streamStateChanged()] StreamType : "+streamType+"  NewState : "+newState);
		if(streamType == StreamStateEvent.STREAM_TYPE_LIVE){
			
			if(newState == StreamState.STREAM_STATE_STARTED){
				isMainTuned = true;
				TestLog.info("[PIP_072_FastChannelZapinPIP][streamStateChanged()] Get PlaterContext Manager");
				playerContextManager = PlayerContextManager.getInstance();
				
				TestLog.info("[PIP_072_FastChannelZapinPIP][streamStateChanged()] Create playerContextManager");
				//create MainWindow Context
				try {
					playerContexts = playerContextManager.getContext();
					TestLog.info("[PIP_072_FastChannelZapinPIP][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
					
					//create PIP context
					for(int index = 0; index < playerContexts.length; index++){
						
						playerContext = playerContexts[index];
						
						if(!playerContext.isPrimary()){
							TestLog.info("[PIP_072_FastChannelZapinPIP][streamStateChanged()] Add Listener with PIP PlayerContext");
							playerContext.addListener(listener);
							pipContextId = playerContext.getContextID();
							TestLog.info("[PIP_072_FastChannelZapinPIP][streamStateChanged()] PIP ContextId : "+pipContextId);
							break;
						} else {
							//mainContextId = playerContext.getContextID();
							pipContextId = playerContext.getContextID();
							TestLog.info("[PIP_072_FastChannelZapinPIP][streamStateChanged()] Main ContextId : "+pipContextId);
						}
					}
					
					TestLog.info("[PIP_072_FastChannelZapinPIP][streamStateChanged()] Tune to Locator in PIP Window");
					playerContext.select(PIPSuite.getServiceLocator(PIPSuite.PIP_CHANNEL));
					
					TestLog.info("[PIP_072_FastChannelZapinPIP][streamStateChanged()] Wait for 2 Secs");
					stall(PIPSuite.TUNE_STALL_TIME);
					
				} catch (PlayerContextException e) {
					if(e.getMessageId() == PlayerContextException.GET_FAILED){
						TestLog.info("[PIP_072_FastChannelZapinPIP][streamStateChanged()] Get Player Context Failed");
					}
				}
									
				
			} else if(newState == StreamState.STREAM_STATE_STOPPED){
				
				TestLog.info("[PIP_072_FastChannelZapinPIP][streamStateChanged()] Stream state stopped");
				isMainTuned = false;
			}
			
		} else {
			TestLog.info("[PIP_072_FastChannelZapinPIP][streamStateChanged()] Invalid Stream type. Stream Type : "+streamType);
			isMainTuned = false;
		}
		
		TestLog.info("[PIP_072_FastChannelZapinPIP][streamStateChanged()] Is Main Status : "+isMainTuned);
		
		TestLog.info("[PIP_072_FastChannelZapinPIP][streamStateChanged()] Exit from streamStateChanged()");
	}

}