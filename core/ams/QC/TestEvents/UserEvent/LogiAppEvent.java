package TestEvents.UserEvent;

import java.io.UnsupportedEncodingException;
import java.text.DecimalFormat;
import java.text.FieldPosition;
import java.text.NumberFormat;

import ams.AbstractAmsEngine;
import ams.AmsEvent;
import ams.BadAMSLogException;
import ams.Converter;

public class LogiAppEvent extends AbstractUserEvent {

	public LogiAppEvent(AbstractAmsEngine ams) {
		super(ams);
	}

	DecimalFormat f;
	int _dataSize;
	byte[] _data;
	
	String _application_id="00000000";
	String _provider_id="00000000";
	
	@Override
	public void run(String data) throws Exception {
		f=new DecimalFormat();
		f.setMinimumIntegerDigits(2);
		f.setGroupingSize(0);		
		_dataSize=data.length();
		_data=data.getBytes();
		
		StringBuffer res=new StringBuffer(_application_id + _provider_id);
		int i;
		for (i=0; i<_dataSize;i++){		
			String s=Converter.fromDecToHex(Integer.valueOf(_data[i]),2);
			res.append(s);
		}
		for (; i<16;i++){
			res.append("00");
		}
		f.format(_dataSize,res,new FieldPosition(NumberFormat.INTEGER_FIELD));
		_ams.SetEvent(new AmsEvent(AbstractAmsEngine.APP_DATA+res.toString()));
		//_ams.SetEvent(new IAPPLog(_provider_id,_application_id,data));
	}

	@Override
	public String getFitLog(String log) {
		StringBuffer ret = new StringBuffer("Log iApp(");
		byte[] b=new byte[1];
		try{
			for (int i=0 ; i<8; i++){
				int temp=Integer.parseInt(log.substring(24+i*2,26+i*2),16);
				if (temp==0)
					continue;
				if ((temp>31)&&(temp<127)){						
					b[0]=(byte)(temp);
					ret.append(new String( b , "Cp1252" /* encoding */ ));
				}else
					throw new BadAMSLogException("ERROR: AMS loged an unsupportedEncoding in Log iApp :"+ log);
			}			
			return ret.append(")").toString();
		}catch (UnsupportedEncodingException e) {
			throw new BadAMSLogException("ERROR: AMS loged an unsupportedEncoding in Log iApp :"+ log);
		}
	}

	@Override
	public String getTime(String log) {
		return log.substring(2,6);
	}
}
