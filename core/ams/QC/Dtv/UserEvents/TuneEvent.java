package Dtv.UserEvents;

import TestEvents.UserEvent.AbstractTuneEvent;
import ams.AbstractAmsEngine;

import ams.BadAMSLogException;
/**
 * Tune event for Dogan
 * @author agolbert
 */
public class TuneEvent extends AbstractTuneEvent{
	
	public TuneEvent(AbstractAmsEngine ams) {
		super(ams);
	}
	
	/* (non-Javadoc)
	 * @see FitEvents.AbstractFitEvent#getFitLog(java.lang.String)
	 */
	@Override
	public String getFitLog(String log){
		String channel=_ams.getChannelName(log.substring(6,14));
		if (!_ams.isCurrentChannel(log.substring(6,14)))
			throw new BadAMSLogException("Error: In Tune, AMS logged a channel that is not the current channel: "+ log.substring(6,14)+" instead of"+ channel);
		if (!_ams.get_currVideoScid().equals(log.substring(14,18)))
			throw new BadAMSLogException("Error: In Tune, AMS logged a Video ID that is not the current VideoID: "+ log.substring(16,20) +" instead of " +_ams.get_currVideoScid());
		if (!_ams.get_currAudioScid().equals(log.substring(18,22)))
			throw new BadAMSLogException("Error: In Tune, AMS logged a AudioID that is not the current AudioID: "+ log.substring(20,24)+" instead of " +_ams.get_currAudioScid());
		if (!_ams.get_currDataScid().equals(log.substring(22,26)))
			throw new BadAMSLogException("Error: In Tune, AMS logged a DataID that is not the current DataID: "+ log.substring(24,28)+" instead of " +_ams.get_currDataScid());
		return "Tune("+channel+")";
	}
	
	protected String StringChannelPack() {
		return _channelPack.get_serviceRef().getServise_id();
	}
}
