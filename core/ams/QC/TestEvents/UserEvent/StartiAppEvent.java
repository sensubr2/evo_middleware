package TestEvents.UserEvent;

import ams.AbstractAmsEngine;
import ams.AmsEvent;

public class StartiAppEvent extends AbstractUserEvent {

	String _application_id="00001234";
	String _provider_id="00004321";
	
	public StartiAppEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public void run(String arg1) throws Exception {
		String temp=AbstractAmsEngine.APP_START;
		_ams.SetEvent(new AmsEvent(temp+_application_id+_provider_id));
	}
	
	@Override
	public String getFitLog(String log) {
		return "Start iApp";
	}

	@Override
	public String getTime(String log) {
		return log.substring(2,6);
	}
}
