package TestEvents.UserEvent;

import ams.AbstractAmsEngine;
import ams.AmsEvent;

/**
 * 
 * @author agolbert
 *leaving standby. starting feed
 */
public class StandbyOutEvent extends AbstractUserEvent {

	public StandbyOutEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public void run(String arg1) throws Exception {
		_ams.SetEvent(new AmsEvent("0800"));//(new AmsStandbyOut());
	}

	@Override
	public String getFitLog(String log) {
		return "Standby Out";
	}

	@Override
	public String getTime(String log) {
		return log.substring(2,6);
	}

}
