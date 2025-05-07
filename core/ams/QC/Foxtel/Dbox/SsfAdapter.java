package Foxtel.Dbox;

import ams.AbstractSsfAdapter;

public class SsfAdapter extends AbstractSsfAdapter {
	
	public int NativeClientGetItem(Integer clientId, String usageGroup, Integer name, Integer[] length, String[] data){
		
		length[0]=10;
		data[0]=_ams.getNameParametes(name);
		_ams.log2File("Foxtel NativeClientGetItem ("+clientId+","+usageGroup+","+name+","+length[0]+","+data[0]+")\n ");
		return 0;
	}
	
	public int Write(Integer file_handle, String data, Integer data_length) throws Exception{
		if ((_offset==12)&&(data.length()==4)){// is writing file size to header
			_ams.log2File("Write file size to header: "+data);
			return 0;
		}
		return super.Write(file_handle, data, data_length);
	}
}
