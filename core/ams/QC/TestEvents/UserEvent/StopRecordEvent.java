package TestEvents.UserEvent;

import ams.AbstractAmsEngine;
import ams.AmsEvent;
import ams.BadAMSLogException;
import ams.Converter;

public class StopRecordEvent extends AbstractUserEvent {

	public StopRecordEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public void run(String arg1) throws Exception {
		String serviceId=_ams.getChannelPack(arg1).get_serviceId();
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.RECORDING+serviceId+
				Converter.fromDecToHex(_ams.getTime()-300,8)+(_ams.isCurrentChannel(serviceId) ? "01":"00")));
	}

	@Override
	public String getFitLog(String log) throws BadAMSLogException {
		if (Converter.fromHextoInt(log.substring(14,22))!=Converter.fromHextoInt(log.substring(22,30))-300){
			throw new BadAMSLogException("ERROR: Start time is not the right time");
		}
		return "Record("+_ams.getChannelName(log.substring(6,14))+", RB="+log.substring(30,32).equals("01")+")";
	}

	@Override
	protected String getTime(String log) {
		return log.substring(2,6);
	}

}
