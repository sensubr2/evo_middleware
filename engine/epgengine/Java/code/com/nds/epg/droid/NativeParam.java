package com.nds.epg.droid;

public class NativeParam {
	
	private String name = null;
	
	private String stringValue = null;

	private int intValue= 0;

	private byte type = 0;
	
	public void setName(String name){
		this.name = name;
	}
	
	public String getName(){
		return name;
	}
	
	public void setType(String type){

		if(type.equals("int")){
			this.type = 1;
		}

		else if(type.equals("String")){
			this.type = 2;
		}
	}
	
	public byte getType(){
		return type;
	}
	
	public void setStringValue(String value){
		this.stringValue = value;
	}
	
	public String getStringValue(){
		return stringValue;
	}

	public void setIntValue(String value){
		this.intValue = Integer.parseInt(value);
	}

	public int getIntValue(){
		return intValue;
	}	

}
