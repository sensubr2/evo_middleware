package TestEvents.UserEvent;
import ams.AbstractAmsEngine;

public abstract class AbstractSignalFailureEvent extends AbstractUserEvent {

	public AbstractSignalFailureEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	@Override
	public abstract void run(String arg1) throws Exception ;

	@Override
	public abstract String getFitLog(String log);
//	{
//		if (!log.substring(20,28).equals(_ams.getChannelObjectId())){
//			throw new BadAMSLogException("ERROR: signal failure sent a channel Id that is not the current channel, |"+
//					log.substring(16,24)+"| instead of |"+(_ams.getChannelObjectId())+"|");
//		}
//		if (!log.substring(14,18).equals(_ams.getOriginalNetworkId())){
//			throw new BadAMSLogException("ERROR: signal failure sent an OriginalNetwork Id that is not the current OriginalNetwork Id |"+
//					log.substring(14,18)+"| instead of |"+(_ams.getOriginalNetworkId())+"|");
//		}
//		if (!log.substring(18,20).equals(_ams.getTransponderId())){
//			throw new BadAMSLogException("ERROR: signal failure sent a Transponder Id that is not the current Transponder ID |"+
//					log.substring(18,20)+"| instead of |"+(_ams.getTransponderId())+"|");
//		}
//		return "Signal Failure";
//	}

	@Override
	protected String getTime(String log) {
		return log.substring(2,6);
	}
}
