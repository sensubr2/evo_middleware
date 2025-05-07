package TestEvents.UserEvent;

import ams.AbstractAmsEngine;
import ams.AmsEvent;

public abstract class StreamChangeEvent extends AbstractUserEvent{
	public StreamChangeEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	protected String _componentType;
	protected String _componentName;
	protected String _SCID;
	
	
	/**
	 * @param SCID the new SCID to change to
	 */
	public @Override void run(String SCID) throws Exception {
		_SCID=SCID;		
		//close stream
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.STREAM_CLOSE+_componentType));// new StreamCloseEvent(_componentType));
		//open stream
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.STREAM_OPEN+_componentType+_SCID));//;(new StreamOpenEvent(_componentType,_SCID));
		setAmsStream();
	}
	
	/**
	 * set the suitable stream
	 */
	protected abstract void setAmsStream();
	
	@Override
	public String getFitLog(String log) {
		return "Change"+_componentName+"("+log.substring(6,6+_ams.getReturningSCIDSize())+")";
	}

	@Override
	public String getTime(String log) {
		return log.substring(2,6);
	}	
}
