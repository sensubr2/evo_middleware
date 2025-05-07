package TestEvents.UserEvent;

import ams.AbstractAmsEngine;
import ams.AmsEvent;
import ams.BadAMSLogException;

public class APGBootScanEvent extends AbstractUserEvent {

	public APGBootScanEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public void run(String arg1) throws Exception {
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.APG_BOOTSCAN));
	}

	@Override
	public String getFitLog(String log) throws BadAMSLogException {
		return "APGBootScan";
	}

	@Override
	protected String getTime(String log) {
		return log.substring(2,6);
	}

}
