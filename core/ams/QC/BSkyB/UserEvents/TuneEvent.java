package BSkyB.UserEvents;

import TestEvents.UserEvent.AbstractTuneEvent;
import ams.AbstractAmsEngine;
import ams.BadAMSLogException;
import ams.ChannelPack;
import ams.Converter;

public class TuneEvent extends AbstractTuneEvent {
	
	public TuneEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public String getFitLog(String log){
		try{
			String channel=_ams.getChannelName(log.substring(14,18),4);
			ChannelPack currPack=_ams.getChannelPack(channel);
			if (!log.substring(6,10).equals(Converter.fromDecToHex(currPack.get_originalNetworkId(),4))){
				throw new BadAMSLogException("Error: In Tune, AMS logged an Original network Id that does not match the given service Id. |"+ log.substring(6,10));
			}
			if (!log.substring(10,14).equals(currPack.get_transponderStreamId().substring(4,8))){
				throw new BadAMSLogException("Error: In Tune, AMS logged an Transport_stream_id that does not match the given service Id. : |"+ log.substring(10,14));
			}
			if (!currPack.get_videoServiceId().substring(6,8).equals(log.substring(18,20)))
				throw new BadAMSLogException("Error: In Tune, AMS logged a Video ID that that does not match the given service Id: "+ log.substring(18,20) +" instead of " +currPack.get_videoServiceId());
			if (!currPack.get_audioServiceId().substring(6,8).equals(log.substring(20,22)))
				throw new BadAMSLogException("Error: In Tune, AMS logged a AudioID that that does not match the given service Id: "+ log.substring(20,22)+" instead of " +currPack.get_audioServiceId());
			
			if (!currPack.get_dataServiceId().substring(6,8).equals(log.substring(22,24)))
				throw new BadAMSLogException("Error: In Tune, AMS logged a DataID that that does not match the given service Id: "+ log.substring(22,24)+" instead of " +currPack.get_dataServiceId());
			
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
