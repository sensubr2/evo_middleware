package com.cisco;

import java.util.ArrayList;
import java.util.HashMap;

public class EventDetail extends Record{
	public String TMSId;
	public HashMap<Integer, String> titles = new HashMap<Integer, String>();
	public HashMap<Integer, String> episodeTitles = new HashMap<Integer, String>();
	public int rootId;
	public String connectorId;
	public int seasonId;
	public int seriesId;
	public String lang;
	public HashMap<Integer, String> synopsis = new HashMap<Integer, String>();;
	public ArrayList<String> actors =new ArrayList<String>();
	public ArrayList<String> directors= new ArrayList<String>();
	public ArrayList<String> writers= new ArrayList<String>();
	public int episodeNumber;
	public int seasonNumber;
	public int yearOfProduction;
	public int contentId;
	
	
	public ArrayList<ImageInfo> images = new ArrayList<ImageInfo>();
	public class ImageInfo{
		String assetId;
		String URI;
		String assetType;
	}
}
