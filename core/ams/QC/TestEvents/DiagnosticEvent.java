package TestEvents;

import ams.AbstractAmsEngine;
import ams.BadAMSLogException;
import TestEvents.UserEvent.AbstractUserEvent;

public class DiagnosticEvent extends AbstractUserEvent {

	public DiagnosticEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public void run(String arg1) throws Exception {
		throw new Exception("run is not supported you shouldn't be here :>");
	}

	@Override
	public String getFitLog(String log) throws BadAMSLogException {
		if(!log.substring(6,8).equals("00"))
			throw new BadAMSLogException("ERROR: Network partition was expected recieved"+ log.substring(6,8));
		if(!log.substring(8,16).equals("00000014"))
			throw new BadAMSLogException("ERROR: Free space size 14 expected recieved"+ log.substring(8,16));
		if(!log.substring(16,18).equals(_ams.getDiagnosticRecord()))
			throw new BadAMSLogException("ERROR: AMS wrote only one diagnostic partition");
		if(!log.substring(18,22).equals(log.substring(2,6)))
			throw new BadAMSLogException("ERROR: second diagnostic report has different time stamp");
		if(!log.substring(22,24).equals("01"))
			throw new BadAMSLogException("ERROR: Network partition was expected recieved"+ log.substring(22,24));
		if(!log.substring(24,32).equals("00000014"))
			throw new BadAMSLogException("ERROR: Free space size 14 expected recieved"+ log.substring(8,16));
		return "Diagnostic" ;
	}

	@Override
	protected String getTime(String log) {
		return log.substring(2,6);
	}

}
