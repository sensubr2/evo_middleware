package ams;

/**
 * a simple class to hold all Name parameters. 
 * @author agolbert
 * 
 */
public class NameParameter{
	
	private String _eventClassID, _minDuration, _minPlayDuration, _minSpeedDuration,_sampleID;
	private int _smartCard=1700030198;
	
	public NameParameter(){
		_sampleID="0001";
		_minDuration="001E";
		_minPlayDuration="001E";
		_minSpeedDuration="0002";
		_eventClassID="FFFF";	
	}
	
	public void setParameter(String sampleID,String minDuration, String minPlayDuration, 
			String minSpeedDuration, String eventClassID){
		_sampleID=sampleID;
		_minDuration=minDuration;
		_minPlayDuration=minPlayDuration;
		_minSpeedDuration=minSpeedDuration;
		_eventClassID=(eventClassID.equals("0000")? "FFFF":eventClassID);	
	}
	
	public String getEventClassID() {
		return _eventClassID;
	}

	public void setEventClassID(String eventClassID) {
		_eventClassID = (eventClassID.equals("0000")? "FFFF":eventClassID);	
	}

	public String getMinDuration() {
		return _minDuration;
	}

	public void setMinDuration(String duration) {
		_minDuration = duration;
	}

	public String getMinPlayDuration() {
		return _minPlayDuration;
	}

	public void setMinPlayDuration(String playDuration) {
		_minPlayDuration = playDuration;
	}

	public String getMinSpeedDuration() {
		return _minSpeedDuration;
	}

	public void setMinSpeedDuration(String speedDuration) {
		_minSpeedDuration = speedDuration;
	}

	public String getSampleID() {
		return _sampleID;
	}

	public void setSampleID(String sampleId) {
		_sampleID = sampleId;
	}

	public String getNameParameters() {
		return new StringBuffer(_sampleID).append(_minDuration).append(_minPlayDuration).append(_minSpeedDuration).append(_eventClassID).toString();
	}

	public int getSmartCard() {
		return _smartCard;
	}
}