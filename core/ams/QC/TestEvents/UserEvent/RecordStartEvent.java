package TestEvents.UserEvent;

import ams.AbstractAmsEngine;
import ams.AmsEvent;
import ams.BadAMSLogException;
import ams.CatalogFile;
import ams.Converter;

public class RecordStartEvent extends AbstractUserEvent{

	public RecordStartEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public void run(String arg1) throws Exception {
		int duration =0;
		String isRB="00";
		String start="" ;
		CatalogFile file = _ams.getFile(arg1);
		if(file!=null){
			duration=file.getDuration();
			start = file.get_recordTime();
			file.setStartTime(Integer.toString(_ams.getTime()));
			_ams.addStartRecord(file);
			
		}else{
			start = Converter.fromNumtoString(_ams.getTime(),8);
			_ams.addStartRecord( arg1,  start);
		}
		if (arg1.equals(_ams.get_currChannel())){
			_ams.SetEvent(new AmsEvent(AbstractAmsEngine.RB_RECORD_START
					+_ams.getChannelPack(arg1).get_serviceId()
					+_ams.getChannelPack(arg1).get_programId()
					+Converter.fromDecToHex(start,8)
					+Converter.fromDecToHex(duration*1000,8) ));
		}else{
			_ams.SetEvent(new AmsEvent(AbstractAmsEngine.RECORD_START
					+_ams.getChannelPack(arg1).get_serviceId()
					+_ams.getChannelPack(arg1).get_programId()
					+Converter.fromDecToHex(start,8)
					+Converter.fromDecToHex(duration*1000,8) 
					+isRB));
		}
	}

	@Override
	public String getFitLog(String log) throws BadAMSLogException {
		throw new UnsupportedOperationException();
	}

	@Override
	protected String getTime(String log) {
		throw new UnsupportedOperationException();
	}

}
