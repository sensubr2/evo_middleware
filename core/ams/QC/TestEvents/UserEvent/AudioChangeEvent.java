package TestEvents.UserEvent;

import ams.AbstractAmsEngine;

public class AudioChangeEvent extends StreamChangeEvent {

	public AudioChangeEvent(AbstractAmsEngine ams) {
		super(ams);
		_componentType=AbstractAmsEngine.STREAMTYPEAUDIO;
		_componentName="Audio";
	}

	@Override
	protected void setAmsStream() {
		_ams.set_currAudioScid(_SCID);
	}
}
