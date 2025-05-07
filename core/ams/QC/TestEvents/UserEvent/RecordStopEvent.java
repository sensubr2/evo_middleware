package TestEvents.UserEvent;

import ams.AbstractAmsEngine;
import ams.AmsEvent;
import ams.BadAMSLogException;
import ams.CatalogFile;
import ams.Converter;

public class RecordStopEvent extends AbstractUserEvent {

	public RecordStopEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public void run(String arg1) throws Exception {
		String isRB = "00";
		CatalogFile file = _ams.getStartRecord(arg1);
		int duration = file.getDuration();
		file.setEndTime(Integer.toString(_ams.getTime()));
		duration += _ams.getTime() - Integer.parseInt(file.getStartTime());
		file.setDuration(duration);
		_ams.addCatalogFile(file);
		if (arg1.equals(_ams.get_currChannel())) {
			isRB = "01";
			AbstractTuneEvent.setCutAndSave(arg1, true);
			return;
		}
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.RECORD_STOP
				+ file.get_serviceId()
				+ file.get_channelPack().get_programId() //instead of proghandle
				+ Converter.fromDecToHex(file.getStartTime(),8) 
				+ Converter.fromDecToHex(file.getEndTime(),8)
				+ Converter.fromDecToHex(duration*1000, 8) 
				+ isRB));
	}

	@Override
	public String getFitLog(String log) throws BadAMSLogException {
		String channelName = _ams.getChannelName(log.substring(6, 14));
		int int_startTime = Integer.parseInt(_ams.getFile(channelName).getEndTime())
				- _ams.getFile(channelName).getDuration();
		String startTime = Converter.fromDecToHex(int_startTime, 8);
		startTime = Converter.fromDecToHex(_ams.getFile(channelName)
				.getStartTime(), 8);
		int duration = _ams.getFile(channelName).getDuration();
		if (!log.substring(14, 22).equals(startTime)) {
			throw new BadAMSLogException(
					"ERROR: Start time is not the right time"
							+ log.substring(14, 22) + "instead of " + startTime);
		}
		return "Record(" + _ams.getChannelName(log.substring(6, 14)) + ", RB="
				+ log.substring(30, 32).equals("01") + ", duration=" + duration
				+ ")";
	}

	@Override
	protected String getTime(String log) {
		return log.substring(2, 6);
	}

}
