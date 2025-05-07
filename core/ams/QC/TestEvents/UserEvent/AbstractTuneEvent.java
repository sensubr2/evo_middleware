package TestEvents.UserEvent;

import ams.AbstractAmsEngine;
import ams.AmsEvent;
import ams.CatalogFile;
import ams.ChannelPack;
import ams.Converter;
import ams.Service_ref;  

/**
 * Tune event for Dogan
 * @author agolbert
 */
public abstract class AbstractTuneEvent extends AbstractUserEvent {
	
	public AbstractTuneEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	protected ChannelPack _channelPack;
	private static boolean _isCutAndSave=false;
	private static String _cutAndSaveChannel;	
	
	@Override
	public void run(String channel) throws Exception {
		_channelPack=_ams.getChannelPack(channel);
		
		_ams.closeStreams();
		_ams.setStateLive();
		
		Service_ref serviceRef=_channelPack.get_serviceRef();
		_ams.set_currServiceRef(serviceRef);
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.PROGRAM_OPEN+this.StringChannelPack()));//(new ProgramOpenEvent(serviceRef));
		
		if (_isCutAndSave){
			CatalogFile file=_ams.getFile(_cutAndSaveChannel);
			_ams.SetEvent(new AmsEvent(AbstractAmsEngine.CUT_AND_SAVE 
					+file.get_serviceId()
					+file.get_channelPack().get_programId()
					+Converter.fromDecToHex(file.get_recordTime(),8)
					+Converter.fromDecToHex(file.getEndTime(),8)
					+Converter.fromDecToHex(file.getDuration()*1000,8) ));
			_isCutAndSave=false;
		}
		
		_ams.set_currChannel(channel);
		_ams.openStreams(_channelPack);
		_ams.set_currFile(null);
		_ams.set_RBFlag("01");
	}
	
	protected abstract String StringChannelPack() ;
	
	/* (non-Javadoc)
	 * @see FitEvents.AbstractFitEvent#getFitLog(java.lang.String)
	 */
	@Override
	public abstract String getFitLog(String log);
	
	@Override
	public String getTime(String log) {
		return log.substring(2,6);
	}

	public static void setCutAndSave(String channel, boolean b) {
		_isCutAndSave=b;
		_cutAndSaveChannel=channel;
	}
}
