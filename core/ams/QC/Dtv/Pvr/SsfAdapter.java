package Dtv.Pvr;

import ams.AbstractSsfAdapter;

public class SsfAdapter extends AbstractSsfAdapter {
		
	public int NativeClientGetItem(Integer clientId, String usageGroup, Integer name, Integer[] length, String[] data){	
		length[0]=10;
		data[0]=_ams.getNameParametes(name);
		_ams.log2File("Dtv NativeClientGetItem ("+clientId+","+usageGroup+","+name+","+length[0]+","+data[0]+")\n ");
		return 0;
	}
}
