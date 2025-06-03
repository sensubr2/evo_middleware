//[FEATURE_GLOBAL_SEARCH_START]//
package com.nds.droid.app.helper.gsa;

import java.util.Enumeration;
import java.util.Hashtable;
/**
 * Parameter store for making the global search query.
 * @author Subrata Saha
 *
 */
public class GlobalSearchParamBag  {
	
	private final Hashtable paramBag = new Hashtable();
	
	public GlobalSearchParamBag(){
		
	}
	
	public void setParam(Integer key , Object value){
		paramBag.put(key, value);
	}
	
	public Object getParamValue(int paramType) {
		Integer key = new Integer(paramType);
		return paramBag.get(key);
	}
	
	public int getSize(){
		return paramBag.size();
	}
	
	public Enumeration getElements(){
		return paramBag.elements();
	}
	
	public Enumeration getKeys(){
		return paramBag.keys();
	}
}
//[FEATURE_GLOBAL_SEARCH_END]//
