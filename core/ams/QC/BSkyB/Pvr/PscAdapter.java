package BSkyB.Pvr;

import ams.AbstractAmsEngine;

public class PscAdapter {

//	public void FreeProgramHandle (){}
//	public long GetChannelObjectId (){return 0;}
//	public long GetRecordedTime (){return 0;}
//	public long GetRecordedPosition (){return 0;}
//	public long GetSpeed (){return 0;}
//	public long GetSpeed(long speed){return 0;}
//	public char IsReviewBuffer (){return 0;}
	public String OpenCatalog(String filter){
		AbstractAmsEngine.getInstance().log2File("Psc::openCatalog filter= "+filter+"\n");
		return "01";
	}
//	public int FindCatProgHandle(int id){return 0;}
//	public int GetCatProgramId(int identifier){return 0;}
}
