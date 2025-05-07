package TestEvents.UserEvent;

import ams.AbstractAmsEngine;


public class TestNameEvent extends AbstractUserEvent{

	
	public TestNameEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public String getFitLog(String log) {
		return log;
	}

	@Override
	public String getTime(String log) {
		return log;
	}

	@Override
	public void run(String arg1){
		return;
	}
}
