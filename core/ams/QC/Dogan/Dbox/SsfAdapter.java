package Dogan.Dbox;

import ams.AbstractSsfAdapter;

public class SsfAdapter extends AbstractSsfAdapter {
	
	public int RegisterNativeClient(Integer clientId,Integer func,String usageGroup,Integer minName,Integer MaxName){
		return super.RegisterNativeClient( clientId, func, usageGroup, minName, MaxName);
	}
	
	public int NativeClientGetItem(Integer clientId, String usageGroup, Integer name, Integer[] length, String[] data){
		
		length[0]=10;
		data[0]=_ams.getNameParametes(name);
		_ams.log2File("Dogan NativeClientGetItem ("+clientId+","+usageGroup+","+name+","+length[0]+","+data[0]+")\n ");
		return 0;
	}
}
