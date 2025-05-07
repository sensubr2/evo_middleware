package TestEvents.UserEvent;

import ams.AbstractAmsEngine;
import ams.AmsEvent;
import ams.BadAMSLogException;

public class APGBootEndEvent extends AbstractUserEvent {

	public APGBootEndEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public void run(String arg1) throws Exception {
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.APG_BOOTEND));
	}

	@Override
	public String getFitLog(String log) throws BadAMSLogException {
		return "APGBootEnd";
	}

	@Override
	protected String getTime(String log) {
		return log.substring(2,6);
	}

}
