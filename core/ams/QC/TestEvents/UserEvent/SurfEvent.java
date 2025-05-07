package TestEvents.UserEvent;

import TestEvents.AbstractFitEvent;
import ams.AbstractAmsEngine;

public class SurfEvent extends AbstractFitEvent {

	public SurfEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public String getFitLog(String log) {
		return "Surf";
	}

	@Override
	protected String getTime(String log) {
		return log.substring(2,6);
	}
}
