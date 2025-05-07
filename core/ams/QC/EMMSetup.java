
import ams.AbstractAmsEngine;
import ams.EMM;
import fitlibrary.SetUpFixture;

public class EMMSetup extends SetUpFixture{

	AbstractAmsEngine _ams=AbstractAmsEngine.getInstance();
				
	public void eMMNameSample_IDMin_durationMin_play_durationMin_Speed_durationClass_ID(String name, String SampleID, 
			String Min_duration, String Min_play_duration, String Min_Speed_duration, String Class_ID){
		EMM currEMM= new EMM(SampleID, Min_duration, Min_play_duration, Min_Speed_duration, Class_ID);
		_ams.addEMM(name,currEMM);
		}	 
}