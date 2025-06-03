package com.nds.droid.app.testcases.PIP;

import com.nds.droid.framework.testapp.TestCase;
import com.nds.droid.framework.testapp.TestCaseParam;
import com.nds.droid.framework.util.TestLog;
import com.nds.epg.appbase.InvalidLocatorException;
import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.playercontext.BlockedChannelStatusEvent;
import com.nds.epg.playercontext.PlayerContext;
import com.nds.epg.playercontext.PlayerContextEvent;
import com.nds.epg.playercontext.PlayerContextEventType;
import com.nds.epg.playercontext.PlayerContextException;
import com.nds.epg.playercontext.PlayerContextManager;
import com.nds.epg.playercontext.PlayerContextStatusListener;
import com.nds.epg.playercontext.StreamStateEvent;
import com.nds.epg.playercontext.ViewingStatusEvent;
import com.nds.epg.si.service.DVBService;
import com.nds.epg.stream.StreamException;
import com.nds.epg.stream.StreamListener;
import com.nds.epg.stream.StreamManager;
import com.nds.epg.stream.StreamStateListener;
import com.nds.epg.stream.StreamType;
import com.nds.epg.videoguard.CAMessage;
import com.nds.epg.videoguard.VideoGuardManager;

/**
 * @author chandrababuk
 *
 */
public class PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin extends TestCase  implements StreamStateListener {

	private StreamManager streamManager = null;
	private PlayerContextManager playerContextManager = null;
		
	private PlayerContext[] playerContexts = null;
	private PlayerContext playerContext = null;
	
	private DVBService service = null;
	private VideoGuardManager videoGuardManager = null;
	
	private PlayerContextStatusListenerImpl listener = new PlayerContextStatusListenerImpl();
	
	private boolean isPIPTuned = false;
	private boolean isMainTuned = false;
	private boolean isPipFirstTimeTuned = false;
	private boolean passwordVerify = false;
	private boolean isCAPasswordEntered = false;
	
	private int pipContextId = -1;
	
	public boolean init(String sequenceId, TestCaseParam param) {

		TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][init()] Inside init()");
		
		TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][init()] Remove Blocked Services");
		PIPSuite.removeBlockedServices();
		
		TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][init()] Get StreamManager");
		streamManager = StreamManager.getInstance();
		
		TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][init()] Get VideoGuardManager");
		videoGuardManager = VideoGuardManager.getInstance();

		try {
			TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][init()] Register Listener with StreamStateListener");
			streamManager.registerListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][init()] Tune in Main");
			streamManager.tune(PIPSuite.getServiceLocator(PIPSuite.MAIN_CHANNEL));
						
			TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][init()] Wait for 2 Sec");
			stall(PIPSuite.TUNE_STALL_TIME);
						
		} catch (InvalidLocatorException e) {
			TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][init()] Tune to service failed. InvalidLocatorException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][init()] Tune to service failed. StreamException "+e.getMessageId()+" : "+ e.getMessage());
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][init()] Register Listener failed. InvalidParameterException "+e.getMessageId()+" : "+ e.getMessage());
		}
		
		TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][init()] Exit from init()");
		return true;
	}
	
	public void execute() {
		TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][execute()] Inside execute()");
		
		try {
			
			if(isMainTuned){
				TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][execute()] Stop stream");
				streamManager.getStream().stop();
			}
			
			TestLog
					.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][execute()] Remove all Blocked Services");
			PIPSuite.removeBlockedServices();
			
			
			TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][execute()] De Register StreamStateListener from SteramManager");
			streamManager.deRegisterListener(StreamListener.STREAM_STATE_LISTENER, this);
			
			TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][execute()] Get PIP PlayerContext");
			playerContext = playerContextManager.getContext(pipContextId);
						
			if(playerContextManager != null && playerContext != null){
				
				if(isPIPTuned){
					TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][execute()] Stop PIP Player Context");
					playerContext.stop();
				}
								
				TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][execute()] Remove Listener from Player Context");
				playerContext.removeListener(listener);
								
			}
				
		} catch (InvalidParameterException e) {
			TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][execute()] InvalidParameterException : " + e.getMessage());
		} catch (PlayerContextException e) {
			TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][execute()] PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
		} catch (IllegalArgumentException e) {
			TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][execute()] Remove Listener failed. IllegalArgumetException : "+e.getMessage());
		} catch (StreamException e) {
			TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][execute()] StreamException : "+e.getMessageId()+" : "+ e.getMessage());
		}	
		
		
		TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][execute()] Exit from execute()");
	}
	

	public void unInit() {
		
		TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][unInit()] Inside unInit()");
		
		streamManager = null;
		playerContextManager = null;
		playerContexts = null;
		playerContext = null;
		listener = null;
		service = null;
				
		TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][unInit()] Exit from unInit()");
	}
	
	
	class PlayerContextStatusListenerImpl implements PlayerContextStatusListener {

		public void receivePlayerContextUpdate(PlayerContextEvent playerContextEvent) {
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Inside receivePlayerContextUpdate()");
			StreamStateEvent streamStateEvent = null;
			ViewingStatusEvent viewingStatusEvent = null;
			CAMessage caMsg = null;
			byte[] password = new byte[4];
			
			
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event Type : "+playerContextEvent.getType());
			
			switch (playerContextEvent.getType()) {
			
			case PlayerContextEventType.EVENT_TYPE_STREAM_STATE:
				
				TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Got StreamStaeEvent");
				streamStateEvent = (StreamStateEvent) playerContextEvent;
				TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Event State : "+streamStateEvent.getState()+" Type : "+streamStateEvent.getStreamType());
				
				if(streamStateEvent.getStreamType() == StreamStateEvent.STREAM_TYPE_LIVE){
					
					if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STARTED){
						
						isPIPTuned = true;
						
						if(!isPipFirstTimeTuned ){
							isPipFirstTimeTuned = true;
													
						} else {
							
							if(isPIPTuned){
								
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Stop PIP stream");
								try {
									playerContext.stop();
								} catch (PlayerContextException e) {
									TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] PlayerContextException "+e.getMessageId()+" : "+ e.getMessage());
								}
								stall(PIPSuite.STOP_STALL_TIME);
								
							}
							
						}
							
						
					} else if(streamStateEvent.getState() == StreamStateEvent.STREAM_STATE_STOPPED) {
						TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Stream state stopped");
						isPIPTuned = false;
						
						if(isPipFirstTimeTuned){
							
							try {
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Get PlayerContext");
								playerContext = playerContextManager.getContext(pipContextId);
								
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Get Service");
								service = (DVBService) PIPSuite.getService(PIPSuite.OTHER_CHANNEL);
								
								if(PIPSuite.blockService(service)){
									TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Tune to Locator in PIP Window");
									playerContext.select(service.getServiceLocator());
								}
							
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Wait for tune to blocked service");
								stall(PIPSuite.BLOCKED_CHANNEL_TUNE_STALL_TIME);
								
								
							} catch (PlayerContextException e) {
								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Get PlayerContext failed. PlayerContextException : "+e.getMessageId()+" : "+e.getMessage());
							}
							
						}
						
					}
					
				} else {
					TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Invalid Stream type. Stream Type : "+streamStateEvent.getStreamType());
					isPIPTuned = false;
				}			
				break;
				
			case PlayerContextEventType.EVENT_TYPE_VIEWING_STATUS:
				
				TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Got StreamStaeEvent");
				viewingStatusEvent = (ViewingStatusEvent) playerContextEvent;
				
				TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Got receivePlayerContextUpdate Callback : " + viewingStatusEvent.getType());

				TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Current Channel Number : "+ service.getServiceChannelNumber());

				TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Get CAMessage");
				caMsg = viewingStatusEvent.getCAMessage();

				TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] CA Message Number : " + caMsg.getNumber());
				
				switch (caMsg.getNumber()) {
				
					case CAMessage.CLEAR:
						TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Got CA Status as Clear ");
					
						break;

					default:
						break;
				}
			
				
			break;
				
			case PlayerContextEventType.EVENT_TYPE_BLOCKED_CHANNEL_STATUS:
				TestLog
					.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Got BlockedChannelStatusEvent");
				BlockedChannelStatusEvent blockedChannelStatusEvent = (BlockedChannelStatusEvent) playerContextEvent;
				TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] BlockedChannelStatusEvent Type : "+blockedChannelStatusEvent.getType());

				caMsg = blockedChannelStatusEvent.getCAMessage();

				TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] CA Message Number : " + caMsg.getNumber());
				
				switch (caMsg.getNumber()) {
				
				case CAMessage.CHANNEL_BLOCKED:
					
					if(isPipFirstTimeTuned){
						
						if(!isCAPasswordEntered){
							isCAPasswordEntered = true;
							TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Got CA Status as Channel blocked");
							//setResult(PASS);
							try {
								password = PIPSuite.WRONG_PASSWORD;
								
								passwordVerify = videoGuardManager.verifyPassword(password);

								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] PasswordVerify = " + passwordVerify);

								if (!passwordVerify) {

									TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Invalid Password : Testcase Passing");
									setResult(PASS);
									
								} else {
									TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Invalid Password : Testcase failed");
									setResult(FAIL);
								}

							} catch (Exception e) {

								TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] ERR: General Exception: "+ e.getMessage());
								//setResult(FAIL);
							}
							
							stall(5*1000);
						}
					}					
					break;
					
									
				default:
					break;
				}

			
				
			default:
				break;
			}
						
			TestLog.info("[PlayerContextStatusListenerImpl][receivePlayerContextUpdate()] Exit from receivePlayerContextUpdate()");
		}
				
	}


	public void streamStateChanged(int streamType, int newState) {

		TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][streamStateChanged()] Inside streamStateChanged()");
	    
		 TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][streamStateChanged()] Stream State : "+newState +"Stream Type : "+streamType);
		    
			if(streamType == StreamType.LIVE){
				if (newState == StreamStateListener.STREAM_STARTED) {

					isMainTuned = true;
					//isTuned = true;
					TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][streamStateChanged()] Get PlaterContext Manager");
					playerContextManager = PlayerContextManager.getInstance();
					
					
					//create MainWindow Context
					try {
						TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][streamStateChanged()] Get playerContexts");
						playerContexts = playerContextManager.getContext();
						TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][streamStateChanged()] Get PlayerContexts. Size : "+playerContexts.length);
					} catch (PlayerContextException e) {
						if(e.getMessageId() == PlayerContextException.GET_FAILED){
							TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][streamStateChanged()] Get Player Context Failed");
						}
					}
					
					//create PIP context
					for(int index = 0; index < playerContexts.length; index++){
						
						playerContext = playerContexts[index];
						
						if(!playerContext.isPrimary()){
							TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][streamStateChanged()] Add Listener with PIP PlayerContext");
							playerContext.addListener(listener);
							pipContextId = playerContext.getContextID();
							TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][streamStateChanged()] PIP ContextId : "+pipContextId);
							break;
						} else {
							//mainContextId = playerContext.getContextID();
							TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][streamStateChanged()] No PIP PlayerContext");
						}
					}

					try {
						TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][streamStateChanged()] Tune to Locator in PIP Window");
						playerContext.select(PIPSuite.getServiceLocator(3));
						
						TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][streamStateChanged()] Waiting for tune in PIP");
						stall(PIPSuite.TUNE_STALL_TIME);
						
					} catch (PlayerContextException e) {
						if(e.getMessageId() == PlayerContextException.OPERATION_FAILED){
							TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][streamStateChanged()] Select ServiceLocator Operation failed");
						}
					}
					
				} else if (newState == StreamStateListener.STREAM_STOPPED){
					isMainTuned = false;
				}
			}
			
		 TestLog.info("[PIP_022_ParentalLockTuneBlockedServiceInPIPWrongPin][streamStateChanged()] Exit from streamStateChanged()");
		
	
		
	}

}