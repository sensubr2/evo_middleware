package com.nds.core.epg.system.pin;

import com.nds.epg.system.pin.PinStateChangeEvent;

public class PinStateChangeEventImpl implements PinStateChangeEvent {

	int pinType;
	int state;
	
	PinStateChangeEventImpl(final int pinType, final int state)
	{
		this.pinType = pinType;
		this.state = state;
	}
	public int getPinType() {
		return this.pinType;
	}

	public int getState() {
		return this.state;
	}

}
