package com.cisco;

import java.io.UnsupportedEncodingException;
import java.math.BigInteger;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.sql.Connection;
import java.sql.DriverManager;
import java.sql.PreparedStatement;
import java.sql.ResultSet;
import java.sql.SQLException;
import java.sql.Statement;

public class EventDetailXMlParserHandler implements XMLParserHandler {
	private int count=0;
	private String file;
	private Connection connection ;
	private Statement statement ; 
	private PreparedStatement prepInsertIntoEventDetail;
	private PreparedStatement prepInsertIntoEventDetailCastAndCrew;
	private PreparedStatement prepInsertIntoEventDetailImages;
	private PreparedStatement prepSelectTMSIdHash;
	private PreparedStatement prepSelectTitleHash;
	private PreparedStatement prepSelectShortSynopsisHash;
	private PreparedStatement prepSelectLongSynopsisHash;
	private PreparedStatement prepSelectCastAndCrewHash;
	private PreparedStatement prepSelectImageHash;
	private MessageDigest digest = null;
	@Override
	public void initialize() {
		try {
			Class.forName("org.sqlite.JDBC");

			connection = DriverManager.getConnection("jdbc:sqlite:"+file);

			statement = connection.createStatement();

			statement.execute("PRAGMA journal_mode=OFF");
			statement.execute("PRAGMA synchronous=OFF");
			statement.execute("CREATE TABLE IF NOT EXISTS EventDetail( "
					+ "TMSID TEXT ,"
					+ "title TEXT ,"
					+ "lang TEXT ,"
					+ "rootId INTEGER ,"
					+ "seriesId INTEGER, "
					+ "seasonId Integer, "
					+ "connectorId TEXT, "
					+ "shortSynopsis TEXT, "
					+ "synopsis TEXT, "
					+ "longSynopsis TEXT, "
					+ "TMSIDhash INTEGER, "
					+ "titleHash INTEGER64, "
					+ "shortSynopsisHash INTEGER64, "
					+ "longSynopsisHash INTEGER64, "
					+ "episodeTitle TEXT,"
					+ "episodeNumber INTEGER ,"
					+ "seasonNumber INTEGER ,"
					+ "yearOfProduction INTEGER ,"
					+ "contentId INTEGER)"
					
					);  
			
			statement.execute("CREATE TABLE IF NOT EXISTS EventDetailCastCrew( TMSID TEXT ,name TEXT , type Text, nameHash INTEGER64)");
			statement.execute("CREATE TABLE IF NOT EXISTS EventDetailImages( TMSID TEXT ,assetID TEXT , URI Text, assetType TEXT,uriHash INTEGER64)");
			
			statement.execute("CREATE INDEX IF NOT EXISTS idx_EventDetail_TMSId ON EventDetail(TMSId)");
			statement.execute("CREATE INDEX IF NOT EXISTS idx_EventDetail_TMSIdHash ON EventDetail(TMSIDhash)");
			statement.execute("CREATE INDEX IF NOT EXISTS idx_EventDetail_titleHash ON EventDetail(titleHash)");
			statement.execute("CREATE INDEX IF NOT EXISTS idx_EventDetail_shortSynopsisHash ON EventDetail(shortSynopsisHash)");
			statement.execute("CREATE INDEX IF NOT EXISTS idx_EventDetail_longSynopsisHash ON EventDetail(longSynopsisHash)");
			statement.execute("CREATE INDEX IF NOT EXISTS idx_EventDetailCastCrew_TMSId ON EventDetailCastCrew(TMSId)");
			statement.execute("CREATE INDEX IF NOT EXISTS idx_EventDetailCastCrew_nameHash ON EventDetailCastCrew(nameHash)");
			statement.execute("CREATE INDEX IF NOT EXISTS idx_EventDetailImages_TMSId ON EventDetailImages(TMSId)");
			
			prepInsertIntoEventDetail = connection.prepareStatement("INSERT INTO EventDetail values (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?);");
			prepInsertIntoEventDetailCastAndCrew = connection.prepareStatement("INSERT INTO EventDetailCastCrew values (?,?,?,?);");
			
			prepSelectTMSIdHash = connection.prepareStatement("SELECT TMSId from EventDetail WHERE TMSIdHash=? limit 1");
			prepSelectTitleHash = connection.prepareStatement("SELECT title from EventDetail WHERE titleHash=? limit 1");
			prepSelectShortSynopsisHash = connection.prepareStatement("SELECT shortSynopsis from EventDetail WHERE shortSynopsisHash=? limit 1");
			prepSelectLongSynopsisHash = connection.prepareStatement("SELECT longSynopsis from EventDetail WHERE longSynopsisHash=? limit 1");
			prepSelectCastAndCrewHash= connection.prepareStatement("SELECT name||type from EventDetailCastCrew WHERE nameHash=? limit 1");

			prepInsertIntoEventDetailImages=connection.prepareStatement("INSERT INTO EventDetailImages values (?,?,?,?,?);");
			prepSelectImageHash=connection.prepareStatement("SELECT uri from EventDetailImages WHERE uriHash=? limit 1");
			statement.execute("BEGIN TRANSACTION");


			try {
				digest = MessageDigest.getInstance("MD5");
			} catch (NoSuchAlgorithmException e) {
				// TODO Auto-generated catch block
				e.printStackTrace();
			}

		} catch (SQLException | ClassNotFoundException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}


	}



	@Override
	public void finalise() {
		try {
			statement.execute("END TRANSACTION");
		} catch (SQLException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
		System.out.println("Count " + count);
	}

	@Override
	public void newRecord(Record record) {
		// TODO Auto-generated method stub
		int i=0;
		EventDetail eventDetail=(EventDetail)record;
		count++;
//		System.out.println("count " + count);
		String title;
		String shortSynopsis;
		String synopsis;
		String longSynopsis;
		String episodeTitle;
		try {
			prepInsertIntoEventDetail.setString(1, eventDetail.TMSId);
			title=eventDetail.titles.get(0);
					
			prepInsertIntoEventDetail.setString(2,title );
			prepInsertIntoEventDetail.setString(3, eventDetail.lang);
			if(eventDetail.rootId!=0) prepInsertIntoEventDetail.setInt(4, eventDetail.rootId);
			if(eventDetail.seriesId!=0)prepInsertIntoEventDetail.setInt(5, eventDetail.seriesId);
			if(eventDetail.seasonId!=0)prepInsertIntoEventDetail.setInt(6, eventDetail.seasonId);
			prepInsertIntoEventDetail.setString(7, eventDetail.connectorId);
			shortSynopsis=eventDetail.synopsis.get(0);
			prepInsertIntoEventDetail.setString(8, shortSynopsis);
			prepInsertIntoEventDetail.setInt(11, getTMSIDHash(eventDetail.TMSId));
			if(title!=null )prepInsertIntoEventDetail.setLong(12, getTitleHash(title));
			if(shortSynopsis!=null )prepInsertIntoEventDetail.setLong(13, getShortSynopsisHash(shortSynopsis));
			
			episodeTitle=eventDetail.episodeTitles.get(0);
			prepInsertIntoEventDetail.setString(15, episodeTitle);
			if(eventDetail.episodeNumber>0)prepInsertIntoEventDetail.setInt(16, eventDetail.episodeNumber);
			if(eventDetail.seasonNumber>0)prepInsertIntoEventDetail.setInt(17, eventDetail.seasonNumber);
			
			if(eventDetail.yearOfProduction>0)prepInsertIntoEventDetail.setInt(18, eventDetail.yearOfProduction);
			if(eventDetail.seasonId!=0)prepInsertIntoEventDetail.setInt(19, eventDetail.contentId);
			prepInsertIntoEventDetail.execute();
			prepInsertIntoEventDetail.clearParameters();

			for (i=0;i<eventDetail.actors.size();i++){
				prepInsertIntoEventDetailCastAndCrew.setString(1, eventDetail.TMSId);
				prepInsertIntoEventDetailCastAndCrew.setString(2, eventDetail.actors.get(i));
				prepInsertIntoEventDetailCastAndCrew.setString(3, "Actor");
				prepInsertIntoEventDetailCastAndCrew.setLong(4, getCastCrewHash(eventDetail.actors.get(i)+ "Actor"));
				prepInsertIntoEventDetailCastAndCrew.execute();
				prepInsertIntoEventDetailCastAndCrew.clearParameters();
			}
			for (i=0;i<eventDetail.directors.size();i++){
				prepInsertIntoEventDetailCastAndCrew.setString(1, eventDetail.TMSId);
				prepInsertIntoEventDetailCastAndCrew.setString(2, eventDetail.directors.get(i));
				prepInsertIntoEventDetailCastAndCrew.setString(3, "Director");
				prepInsertIntoEventDetailCastAndCrew.setLong(4, getCastCrewHash(eventDetail.directors.get(i)+ "Director"));
				prepInsertIntoEventDetailCastAndCrew.execute();
				prepInsertIntoEventDetailCastAndCrew.clearParameters();
			}
			for (i=0;i<eventDetail.writers.size();i++){
				prepInsertIntoEventDetailCastAndCrew.setString(1, eventDetail.TMSId);
				prepInsertIntoEventDetailCastAndCrew.setString(2, eventDetail.writers.get(i));
				prepInsertIntoEventDetailCastAndCrew.setString(3, "Writer");
				prepInsertIntoEventDetailCastAndCrew.setLong(4, getCastCrewHash(eventDetail.writers.get(i)+ "Writer"));
				prepInsertIntoEventDetailCastAndCrew.execute();
				prepInsertIntoEventDetailCastAndCrew.clearParameters();
			}
			if(eventDetail.images.size()>0){
				prepInsertIntoEventDetailImages.setString(1, eventDetail.TMSId);
				
				//prepInsertIntoEventDetailImages.setString(2, eventDetail.images.get(i).assetId);
				prepInsertIntoEventDetailImages.setString(3, eventDetail.images.get(eventDetail.images.size()-1).URI);
				
				//prepInsertIntoEventDetailImages.setString(4, eventDetail.images.get(i).assetId.substring(eventDetail.images.get(i).assetId.indexOf("_")+1));
				prepInsertIntoEventDetailImages.setLong(5, getImageHash(eventDetail.images.get(eventDetail.images.size()-1).URI));
				prepInsertIntoEventDetailImages.execute();
				prepInsertIntoEventDetailImages.clearParameters();
			}

		} catch (SQLException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
	}



	private long getImageHash(String uri) {
		// TODO Auto-generated method stub
		return  getHashWithoutCollision(uri,prepSelectImageHash,64);
		
	}



	private long getCastCrewHash(String castCrew){
		
		return  getHashWithoutCollision(castCrew,prepSelectCastAndCrewHash,64);
	}



	private long getLongSynopsisHash(String longSynopsis) {
		return  getHashWithoutCollision(longSynopsis,prepSelectLongSynopsisHash,64);
	}



	private long getShortSynopsisHash(String shortSynopsis) {
		return  getHashWithoutCollision(shortSynopsis,prepSelectShortSynopsisHash,64);
	}



	private int getTMSIDHash(String tMSId) {
		return (int) getHashWithoutCollision(tMSId,prepSelectTMSIdHash,32);
				
	}



	private long  getHashWithoutCollision(String string, PreparedStatement prep, int hashSize) {
		long hash;
		if(hashSize==32){
			hash=md5hash32bit(string);
		}else{
			hash=md5hash64bit(string);
		}
		try {
			if(hashSize==32){
				prep.setInt(1,(int)hash);
			}else{
				prep.setLong(1,hash);
			}
			
			
			ResultSet rs=prep.executeQuery();

			if (rs.next()){
				if(rs.getString(1).equals(string)){
					return hash;
				}else{
					System.out.println("Hash collision");
					int hashInc=1;
					int hashDir=1;
					boolean hashFound = false;
					while(!hashFound){
						prep.clearParameters();
						if(hashSize==32){
							prep.setInt(1, (int)( hash+(hashInc*hashDir)));
						}else{
							prep.setLong(1, ( hash+(hashInc*hashDir)));
						}
						rs=prep.executeQuery();
						if (rs.next()){
							if(rs.getString(1).equals(string)){
								return hash+(hashInc*hashDir);
							}
						}else{
							return hash+(hashInc*hashDir);
						}
						hashDir*=-1;
						if(hashDir>0) hashInc++;
					}
				}
			}else{
				return hash;
			}
		} catch (SQLException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
		return hash;

		
	}



	private long getTitleHash(String title) {
		
		return  getHashWithoutCollision(title,prepSelectTitleHash,64);
	}

	private long md5hash64bit(String s){
		
		try {
			digest.update(s.getBytes("UTF-8"));
		} catch (UnsupportedEncodingException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
		byte[] hash = digest.digest();
		BigInteger b= new BigInteger(hash);
		return b.longValue();

	}
	private int md5hash32bit(String s){
		try {
			digest.update(s.getBytes("UTF-8"));
		} catch (UnsupportedEncodingException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
		byte[] hash = digest.digest();
		BigInteger b= new BigInteger(hash);
		return b.intValue();
		

	}
	



	@Override
	public void setParseFile(String file) {
		this.file=file+".db";

	}

	private  String getDataAsPerConfig(int maxLen, String... titles) {
		int i=0;
		for (i=0;i<titles.length;i++){
			if(titles[i] != null){
				if (titles[i].length()<=maxLen){
					return titles[i];
				}else {
					return titles[i].substring(0, maxLen);
				}
			}
		}
		return null;
	}
}
