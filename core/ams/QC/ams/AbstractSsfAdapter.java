package ams;

/**
 * @author agolbert
 *
 */
public abstract class AbstractSsfAdapter {
	private final int MAXFILENAME =21;
	protected AbstractAmsEngine _ams=AbstractAmsEngine.getInstance();
	private static AbstractSsfAdapter  instance;
	private int _freeSpace=1800;
	private int[] _fileSize=new int[MAXFILENAME];
	protected int _offset;
	private int _currFile=1;
	private int[] _isOpen=new int[MAXFILENAME];
	private int[] _lastHeader=new int[MAXFILENAME];
	private int[] _forwardMode= new int[MAXFILENAME];
	
	private static final int SSF_OPEN_EXISTING=0;
	private static final int SSF_OPEN_ALWAYS=1;
	private static final int SSF_CREATE_NEW=2;
	private static final int SSF_CREATE_ALWAYS=3;
	
	private static final int FILE_NOT_EXIST=0;
	private static final int FILE_CLOSE=1;
	private static final int FILE_OPEN=2;
	
	private static final int SSF_DO_FORWARD=1;
	private static final int SSF_DO_NOT_FORWARD=2;
	private static final int AMS_CLIENT_HANDLE = 1;
	public AbstractSsfAdapter(){
		for (int i =0; i<MAXFILENAME;i++){
			_fileSize[i]=0;
			_isOpen[i]=FILE_NOT_EXIST;
			_forwardMode[i]=SSF_DO_FORWARD;
			_lastHeader[i]=0;
		}
		instance=this;
	}
	
	/**
	 * @return instance. Beware doesn't initialize instance if it's not already. This is to ensure only one 
	 * instance since bmock calls the constructor.
	 */
	public static AbstractSsfAdapter getInstance(){
		return instance;
	}
	
	public int RegisterNativeClient(Integer clientId,Integer func,String usageGroup,Integer minName,Integer MaxName){
		_ams.log2File("RegisterNativeClient ("+clientId+","+func+","+usageGroup+","+minName+","+MaxName+")\n"  );
		return 0;
	}
	
	public abstract int NativeClientGetItem(Integer clientId, String usageGroup, Integer name, Integer[] length, String[] data);
	
	public int Write(Integer file_handle, String data, Integer data_length) throws Exception{
		if (_ams.isMediaBusy()){
			_ams.log2File("write failed to file = "+file_handle+" , media busy\n");
			return 11;
		}
		
		if (file_handle!=100){
			_ams.write(data=(data+"$"+Converter.fromNumtoString(file_handle, 2)));
			_ams.log2File("SsfAdapter Write: |"+ data+"| to file handle "+ file_handle+"\n");
			_fileSize[file_handle]=Math.max(_fileSize[file_handle],100);
			
		}else{
			_currFile=Converter.fromHextoInt(data);
			_ams.log2File("SsfAdapter Write: currFile writen = "+_currFile+"\n");
		}
		return 0;
	}
	
	public int Close(Integer fileHandle, Integer mode){
		_ams.log2File("SsfAdapter Close: "+ fileHandle+ " curr file = "+ _currFile+"\n" );
		if (fileHandle!=100){
			//_ams.addAction("Close File");
			_isOpen[fileHandle]=FILE_CLOSE;
		}
		return 0;
	}
	
	public int Delete(Integer name){
		_ams.log2File("SsfAdapter Delete: "+ name+"\n");
		_ams.addAction("DeleteFile("+ name+")");
		_fileSize[name]=0;
		_isOpen[name]=FILE_NOT_EXIST;
		return 0;
	}
	
	
	public int Open(Integer file_name, Integer mode, Integer[] file_handle){
		if (file_name==100){
			_ams.log2File("SsfAdapter Open Persist: \n");
			file_handle[0]=100;
			return 0;
		}
		//_ams.addAction("Open File");// action is logged even if file open was not succesfull
		if (mode==SSF_OPEN_EXISTING){
			if (_isOpen[file_name]==FILE_NOT_EXIST){
				_ams.log2File("SsfAdapter Open existing: "+ file_name+" doesn't exist. return 8 - failed \n");
				file_handle[0]=file_name;
				return 8;
			}else if (_isOpen[file_name]==FILE_OPEN){
				_ams.log2File("SsfAdapter Open existing: "+ file_name+" already open. return 7 - failed \n");
				file_handle[0]=file_name;
				return 7;
			}
		}
		if (mode==SSF_OPEN_ALWAYS){
			if (_isOpen[file_name]==FILE_NOT_EXIST){
				_ams.log2File("SsfAdapter Open existing: "+ file_name+" doesn't exist. return 8 - failed \n");
				file_handle[0]=file_name;
				return 8;
			}	
		}else if (mode==SSF_CREATE_NEW){
			if (_isOpen[file_name]!=FILE_NOT_EXIST){
				_ams.log2File("SsfAdapter Open new: "+ file_name+" exist. return 6 - failed \n");
				file_handle[0]=file_name;
				return 6;
			}
		}
		_ams.log2File("SsfAdapter Open : "+ file_name+"\n");
		file_handle[0]=file_name;
		_isOpen[file_name]=FILE_OPEN;
		
		return 0;		
	}
	
	public int SetForwardMode(Integer file_handle,Integer mode,Integer flags){
		if (file_handle!=100)
			_forwardMode[file_handle]=mode;
		_ams.log2File("SsfAdapter SetForwardMode : file handle:"+ file_handle+" mode: "+mode+"\n");
		return 0;
	}
		
	public int Seek(Integer file_handle, Integer offset, Integer origin){
		_ams.log2File("SsfAdapter Seek : file handle:"+ file_handle+" offset "+offset+" origin "+origin+"curent file="+ _currFile+" \n");
		_offset=offset;
		return _currFile;
	}
	
	public int Read(Integer file_handle, String[] data,Integer[] data_length){
		data[0]=Converter.fromDecToHex(_currFile,8);
		data_length[0]=1;
		_ams.log2File("SsfAdapter Read : file handle: "+ file_handle+" data = "+data[0]+"\n");
		return 0;
	}

	public void set_freeSpace(int space) {
		_freeSpace = space;
		_ams.log2File("free space is now "+ space +"\n");
		
	}

	public int FreeSpace(Integer file_handle){
		_ams.log2File("SsfAdapter FreeSpace on file_handle("+ file_handle+") is "+_freeSpace+" \n");
		return _freeSpace;
	}
	
	public int FileProperty(Integer file_handle, Integer property_id,Integer property_length, String property){
		_ams.log2File("SsfAdapter FileProperty : "+1+"file handle:"+ file_handle+"\n");
		return 0;
	}
	
	public int FileSize(Integer file_handle){
		_ams.log2File("SsfAdapter FileSize on file_handle("+ file_handle+") is "+_fileSize[file_handle]+"\n");
		return _fileSize[file_handle];
	}

	public void set_FileSize(int n) {
		for (int i=0;i<MAXFILENAME;i++) //reset all open files to be size n
			if (_isOpen[i]==FILE_OPEN)
				_fileSize[i]=n;
		_ams.log2File("file size is now "+n+"\n");
	}	
	
	public int RequestImmediateForward(Integer name, Integer rand_depth){
		int filesToSend=0;
		_ams.log2File("Ssf Adapter Request Immdediate forward\n");
		for (int i=0;i< MAXFILENAME;i++){
			if ((_isOpen[i]==FILE_CLOSE)&&(_forwardMode[i]==SSF_DO_FORWARD)){
				filesToSend++;
				_fileSize[i]=0;
				_isOpen[i]=FILE_NOT_EXIST;
			}
		}
		_ams.addAction("RequestImmediateForward "+ filesToSend);
		_freeSpace=1800;
		return 0;
	}

	public Integer getLastHeader(int file) {
		return _lastHeader[file];
	}

	public void setLastHeader(int time, int file) {
		_lastHeader[file]=time;
	}
	
	public int Flush(Integer file_handle){
		return 0;
	}
	
	public int RegisterForwardCallback(String callback, Integer[] handle) {
		handle[0] = AMS_CLIENT_HANDLE;
		_ams.log2File("RegisterForwardCallback\n");
		return 0;
	}

}
