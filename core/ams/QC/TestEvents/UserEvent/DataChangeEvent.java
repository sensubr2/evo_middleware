package TestEvents.UserEvent;

import ams.AbstractAmsEngine;

public class DataChangeEvent extends StreamChangeEvent {

	public DataChangeEvent(AbstractAmsEngine ams) {
		super(ams);
		_componentType=AbstractAmsEngine.STREAMTYPEDATA;	
		_componentName="Data";
	}

	@Override
	protected void setAmsStream() {
		_ams.set_currDataScid(_SCID);
	}
}
