package TestEvents;

import ams.AbstractAmsEngine;
import ams.BadAMSLogException;
import ams.Converter;

public abstract class AbstractFitEvent {
	protected AbstractAmsEngine _ams;
	
	/**
	 * @param ams the given AmsEngine
	 */
	public AbstractFitEvent(AbstractAmsEngine ams) {
		this._ams = ams;
	}
	
	abstract public String getFitLog(String log) throws BadAMSLogException;
	
	public String getOffset(String log){
		int file=Integer.parseInt(log.substring(log.length()-2,log.length()));
		return Integer.toString(_ams.getTime()-(Converter.fromHextoInt(getTime(log))+_ams.getLastHeader(file)));
	}

	protected abstract String getTime(String log);

}
