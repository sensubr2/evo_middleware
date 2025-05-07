package TestEvents.UserEvent;

import ams.AbstractAmsEngine;
import ams.AmsEvent;
import ams.CatalogFile;
import ams.Converter;

public abstract class AbstractPlayBackEvent extends AbstractPlayEvent {

	public AbstractPlayBackEvent(AbstractAmsEngine ams) {
		super(ams);
		_speed="000003e8";
		_RBFlag="00";
	}

	@Override
	public void run(String fileName) throws Exception {
		_ams.closeStreams();
		_ams.setStateplay();
		
		CatalogFile file=_ams.getFile(fileName);
		_recordedTime=Converter.fromDecToHex(file.get_recordTime(),8);
		String servisId= file.get_serviceId();
		
		_ams.set_currFile(file);
//		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.PLAYSTART+servisId+_recordedTime
//				+_speed+_RBFlag));
//		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.PLAYOPEN+servisId+_recordedTime
//				+_speed+_RBFlag));
//		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.PLAY_OPEN_IMMEDIATE+servisId+_recordedTime
//				+_speed+_RBFlag));
//		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.PLAY_OPEN_MIN_DURATION+servisId+_recordedTime
//				+_speed+_RBFlag));
//		
		
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.PLAYSTART+servisId+_recordedTime
				+_speed+_RBFlag));
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.PLAYOPEN+servisId+_recordedTime
				+_speed+_RBFlag));
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.PLAY_OPEN_IMMEDIATE+servisId+_recordedTime
				+_speed+_RBFlag));
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.PLAY_OPEN_MIN_DURATION+servisId+_recordedTime
				+_speed+_RBFlag));
		
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.OFFSET+servisId+_recordedTime
				+_speed+_RBFlag));
		
		//open play back streams
		
		String Scid;
		if (!(Scid=file.get_channelPack().get_videoServiceId()).equals("FFFF"))
				_ams.SetEvent(new AmsEvent(AbstractAmsEngine.STREAM_OPEN+AbstractAmsEngine.STREAMTYPEVIDEO+Scid));
		if (!(Scid=file.get_channelPack().get_audioServiceId()).equals("FFFF"))
			_ams.SetEvent(new AmsEvent(AbstractAmsEngine.STREAM_OPEN+AbstractAmsEngine.STREAMTYPEAUDIO+Scid));
		if (!(Scid=file.get_channelPack().get_dataServiceId()).equals("FFFF"))
			_ams.SetEvent(new AmsEvent(AbstractAmsEngine.STREAM_OPEN+AbstractAmsEngine.STREAMTYPEDATA+Scid));
		
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.SPEEDCHANGE+servisId+_recordedTime
				+_speed+_RBFlag));
		
		_ams.set_currServiceRef(file.get_channelPack().get_serviceRef());
		
		_ams.set_RBFlag(_RBFlag);
		
		_ams.openStreams(file.get_channelPack());
	}
}
