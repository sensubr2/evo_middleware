package Foxtel.UserEvents;

import TestEvents.UserEvent.AbstractTuneEvent;
import ams.AbstractAmsEngine;
import ams.BadAMSLogException;
import ams.Converter;

public class TuneEvent extends AbstractTuneEvent {
	
	public TuneEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public String getFitLog(String log){
		try{
			String channel=_ams.get_currChannel();
			if (!log.substring(6,10).equals(Converter.fromDecToHex(_ams.getOriginalNetworkId(),4))){
				throw new BadAMSLogException("Error: In Tune, AMS logged an Original network Id that is not the current Original network Id: |"+ log.substring(6,10)+"| instead of |"+ _ams.getOriginalNetworkId()+"|");
			}
			if (!log.substring(10,14).equals(_ams.get_currServiceRef().getTransport_stream_id().substring(4,8))){
				throw new BadAMSLogException("Error: In Tune, AMS logged an Transport_stream_id that is not the current Transport_stream_id: |"+ log.substring(10,14)+"| instead of |"+ _ams.get_currServiceRef().getTransport_stream_id()+"|");
			}
			if (!_ams.isCurrentChannel(log.substring(14,18),4))
				throw new BadAMSLogException("Error: In Tune, AMS logged a channel that is not the current channel: "+ log.substring(14,18)+" instead of"+ channel);
			
			if (!_ams.get_currVideoScid().substring(0,8).equals(log.substring(18,26)))
				throw new BadAMSLogException("Error: In Tune, AMS logged a Video ID that is not the current VideoID: "+ log.substring(18,20) +" instead of " +_ams.get_currVideoScid());
			if (!_ams.get_currAudioScid().substring(0,8).equals(log.substring(26,34)))
				throw new BadAMSLogException("Error: In Tune, AMS logged a AudioID that is not the current AudioID: "+ log.substring(20,22)+" instead of " +_ams.get_currAudioScid());
			if (!_ams.get_currDataScid().substring(0,8).equals(log.substring(34,42)))
				throw new BadAMSLogException("Error: In Tune, AMS logged a DataID that is not the current DataID: "+ log.substring(22,24)+" instead of " +_ams.get_currDataScid());
			
			return "Tune("+channel+")";
		}catch(Exception e){
			throw new Error(e.getMessage()+" "+log);
		}
	}
	
	protected String StringChannelPack() {
		String s1=_channelPack.get_transponderStreamId();
		String s2=_channelPack.get_serviceId();
		return s1+s2;
	}
	
}
