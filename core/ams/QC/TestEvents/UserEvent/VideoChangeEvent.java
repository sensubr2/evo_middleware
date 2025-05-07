package TestEvents.UserEvent;

import ams.AbstractAmsEngine;

public class VideoChangeEvent extends StreamChangeEvent{

	public VideoChangeEvent(AbstractAmsEngine ams) {
		super(ams);
		_componentType=AbstractAmsEngine.STREAMTYPEVIDEO;
		_componentName="Video";
	}

	@Override
	protected void setAmsStream() {
		_ams.set_currVideoScid(_SCID);
	}
}
