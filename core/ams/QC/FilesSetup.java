
import ams.AbstractAmsEngine;
import fitlibrary.SetUpFixture;

public class FilesSetup extends SetUpFixture{
	
	AbstractAmsEngine _ams=AbstractAmsEngine.getInstance();
	
	public void nameChannelRecordTime(String FileName, String	 Channel, String RecordTime){
		_ams.addCatalogFile(FileName, Channel, RecordTime);
	}	
}
