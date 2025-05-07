package TestEvents.UserEvent;

import ams.AbstractAmsEngine;
import ams.AmsEvent;
import ams.BadAMSLogException;
import ams.CatalogFile;
import ams.Converter;

public class PlayEOFEvent extends AbstractPlayEvent {

	private static String _EOFtime;
	
	public PlayEOFEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public void run(String arg1) throws Exception {
		_EOFtime=Converter.fromDecToHex(_ams.getTime(),8);
		String serviceId;
		CatalogFile file=_ams.get_currFile();
		if (file==null){
			serviceId=_ams.get_currServiceRef().getServise_id();	
		}else{
			serviceId=file.get_serviceId();
		}
		
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.PLAY_EOF+serviceId+_EOFtime
				+_RBFlag));		
	}

	@Override
	public String getFitLog(String log) throws BadAMSLogException {
		if (!_ams.get_currServiceRef().getServise_id().equals(log.substring(6,14)))
			throw new BadAMSLogException("Error: In PlayEOFEvent, AMS logged a channel that is not the current channel: "+ log.substring(6,14)+" instead of"+ _ams.get_currChannel());
		if (!log.substring(14,22).equals(_EOFtime)){
			throw new BadAMSLogException("ERROR: In PlayEOFEvent, AMS logged a wrong recording time: |"+ log.substring(14,22)+"| instead of |"+_EOFtime+"|");//Converter.fromDecToHex(_ams.getRecordedTime(currChannel),8)+"| ");
		}
		if (!log.substring(22,24).equals("00")&&!log.substring(22,24).equals("01")){
			throw new BadAMSLogException("ERROR: AMS wrote an RB flag that is not 01 or 00");
		}
		return "Play EOF";
	}

	@Override
	protected String getTime(String log) {
		return log.substring(2,6);
	}

}
