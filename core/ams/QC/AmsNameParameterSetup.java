
import ams.AbstractAmsEngine;
import fitlibrary.SetUpFixture;

public class AmsNameParameterSetup extends SetUpFixture{
	
	public void sampleIDMin_durationMin_play_durationMin_Speed_durationClass_ID(String sampleID,String minDuration, String minPlayDuration, 
			String minSpeedDuration, String eventClassID){
		AbstractAmsEngine.getInstance().setData(sampleID, minDuration, minPlayDuration,  minSpeedDuration, eventClassID);
	}
}
