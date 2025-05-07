package ams;

/**
 * This call represents the struct that is an event for AMS. it holds the event and 
 * the payload. The default event is 4026531840.
 * @author agolbert
 */
public final class AmsEvent{

	public static final String defaultEvent = "4026531840";
	private String _event;
	private String _payload;
	
	/**
	 * @param event the given event 
	 * @param payload the given payload
	 */
	public AmsEvent(String event, String payload){
		_event = event;
		_payload=payload;
	}
	
	/**
	 * event will be set to defaultEvent
	 * @param payload the given payload
	 */
	public AmsEvent(String payload){
		_event = defaultEvent;
		_payload=payload;
	}
	
	/**
	 * @return the event
	 */
	public String getEvent(){
		return _event;
	}
	
	/**
	 * @return teh payload
	 */
	public String getPayLoad() {
		return _payload;
	}

	public void addPrefix(String ams) {
		_payload=ams+_payload;
	}
}
