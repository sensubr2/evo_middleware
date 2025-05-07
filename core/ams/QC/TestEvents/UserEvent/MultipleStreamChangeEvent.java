package TestEvents.UserEvent;
import TestEvents.AbstractFitEvent;
import ams.AbstractAmsEngine;
import ams.BadAMSLogException;

public class MultipleStreamChangeEvent extends AbstractFitEvent {

	public MultipleStreamChangeEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public String getFitLog(String log) throws BadAMSLogException {
		int offset=_ams.getReturningSCIDSize();
		return "MultipleStreamChange("+log.substring(6,6+offset)+","+log.substring(6+offset,6+offset*2)+","+log.substring(6+offset*2,6+offset*3)+")";
	}

	@Override
	protected String getTime(String log) {
		return log.substring(2,6);
	}

}
