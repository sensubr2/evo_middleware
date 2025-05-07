package TestEvents.UserEvent;

import ams.AbstractAmsEngine;
import ams.AmsEvent;

public class ExitiAppEvent extends AbstractUserEvent {

	String _application_id="00000000";
	String _provider_id="00000000";
	
	public ExitiAppEvent(AbstractAmsEngine ams) {
		super(ams);
	}
	@Override
	public void run(String arg1) throws Exception {
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.APP_END+_application_id+_provider_id));
		//_ams.SetEvent(new IAPPExit(_provider_id,_application_id));
	}
	@Override
	public String getFitLog(String log) {
		return "Exit iApp";
	}

	@Override
	public String getTime(String log) {
		return log.substring(2,6);
	}


}
