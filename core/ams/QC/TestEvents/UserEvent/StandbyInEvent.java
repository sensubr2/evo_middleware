package TestEvents.UserEvent;
import ams.AbstractAmsEngine;
import ams.AmsEvent;
/**
 * 
 * @author agolbert
 *STB is entering Standby. 
 */
public class StandbyInEvent extends TestEvents.UserEvent.AbstractUserEvent {

	public StandbyInEvent(AbstractAmsEngine ams) {
		super(ams);
	}
	@Override
	public void run(String arg1) throws Exception {
		_ams.SetEvent(new AmsEvent("0701"));//(new AmsStandbyInEvent());
	}
	@Override
	public String getFitLog(String log) {
		return "Standby In";
	}

	@Override
	public String getTime(String log) {
		return log.substring(2,6);
	}
}
