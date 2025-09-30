package com.cisco;
import java.io.BufferedInputStream;
import java.io.BufferedOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.net.URL;
import java.sql.Connection;
import java.sql.DriverManager;
import java.sql.PreparedStatement;
import java.sql.ResultSet;
import java.sql.SQLException;
import java.sql.Statement;
import java.util.HashMap;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public class GNScheduleReader {
	static	class WorkerThread implements Runnable {  

		private String realURL;
		private String localName;
		private String posterPath;

		public WorkerThread(String realURL,String localName, String posterPath){  
			this.realURL=realURL;
			this.localName=localName;
			this.posterPath=posterPath;
		}  
		public void run() {  
			//System.out.println(Thread.currentThread().getName()+" (Start) message = "+sourceUrl);  

			downloadPosterFromServer();

		}

		private  void downloadPosterFromServer() {
			// TODO Auto-generated method stub

			String fileName=posterPath+File.separator+"I"+localName;
			OutputStream imageWriter = null;
			boolean closeFile=false;
			try 
			{
				URL imageUrl = new URL(realURL);
				InputStream imageReader = new BufferedInputStream(
						imageUrl.openStream());
				imageWriter = new BufferedOutputStream(
						new FileOutputStream( fileName+realURL.substring(realURL.lastIndexOf("."))));
				int readByte;

				while ((readByte = imageReader.read()) != -1)
				{
					imageWriter.write(readByte);
				}
				closeFile=true;
			}  catch (IOException e) {
				// TODO Auto-generated catch block
				e.printStackTrace();
			}finally{
				try {
					if(closeFile) imageWriter.close();
				} catch (IOException e) {
					// TODO Auto-generated catch block
					e.printStackTrace();
				}
			}
		}
	}

	public static void main(String[] args) {
		boolean parseEventSchedule=true;
		boolean parseEventDetail=true;
		boolean createNormalizedDB=true;
		boolean downloadPosters=true;
		String filePath= args[0];//new String("E:\\Venkatesh\\Projects\\IB\\GraceNote\\Schedule\\Kbde\\on_kbde4_tv_schedules_v23_20161026.xml\\on_kbde4_tv_schedules_v23_20161026.xml");
		//String eventDetailFile= args[1];//new String("E:\\Venkatesh\\Projects\\IB\\GraceNote\\Schedule\\Kbde\\on_kbde4_tv_programs_v23_20161026.xml\\on_kbde4_tv_programs_v23_20161026.xml");
		////Users/veniyeng/Venkatesh/Projects/743/SkyNzMAC/TVAs from Prod
		//String IBSIFilePath = new String(eventDetailFile.substring(0,eventDetailFile.lastIndexOf(File.separator)));
		long numberDays =  4;
		
		if(args[1]!=null){
			numberDays = Long.valueOf(args[1]).longValue();			
		}

		if(parseEventSchedule){
			EventScheduleXMLParserHandler eventScheduleXMLParserHandler =new EventScheduleXMLParserHandler(); 
			EventScheduleParser eventScheduleParser = new EventScheduleParser(eventScheduleXMLParserHandler);
			File XMLFiles = new File(filePath);

			File[] filesList = XMLFiles.listFiles();
			System.out.println(filesList.length);
			for(File f : filesList){

				if(f.isFile()){
					System.out.println(f.getPath());
					eventScheduleParser.parse(f.getPath());
				}
			}

			eventScheduleParser.SaveDB();
			System.out.println("Schedule Done");
		}
		if(parseEventDetail){
			EventDetailXMlParserHandler eventDetailXMLParserHandler=new EventDetailXMlParserHandler();
			EventDetailParser eventDetailParser = new EventDetailParser(eventDetailXMLParserHandler);

			File XMLFiles = new File(filePath);

			File[] filesList = XMLFiles.listFiles();
			System.out.println(filesList.length);
			for(File f : filesList){

				if(f.isFile()){
					System.out.println(f.getPath());
					eventDetailParser.parse(f.getPath());
				}
			}

			eventDetailParser.SaveDB();
			System.out.println("EventDetailDone");
		}
		if(createNormalizedDB){
			CreateNormalizedDB("Schedule.db","EventDetail.db","./IBSI/", numberDays);
		}
		if(downloadPosters){
			downloadPosters("EventDetail.db","./IBSI/tempPosters");
		}
		System.out.println("Done");

	}

	private static void downloadPosters(String eventDetailFile, String posterPath) {
		// TODO Auto-generated method stub
		Connection connEventDetail ;
		PreparedStatement prepSelectEventDetailImages;
		ResultSet rsEventDetailImages;
		HashMap <String,String> downloadedPosters=new HashMap <String,String>();
		final int MAX_THERADS=100;
		ExecutorService executor = Executors.newFixedThreadPool(MAX_THERADS);
		int count=1;
		try {
			Class.forName("org.sqlite.JDBC");
			connEventDetail = DriverManager.getConnection("jdbc:sqlite:"+eventDetailFile);
			prepSelectEventDetailImages=connEventDetail.prepareStatement("SELECT URI,uriHash FROM EventDetailImages  ");
			rsEventDetailImages=prepSelectEventDetailImages.executeQuery();
			while(rsEventDetailImages.next()){
				if( downloadedPosters.get(rsEventDetailImages.getString("uriHash"))==null){
					Runnable worker=new WorkerThread(rsEventDetailImages.getString("URI"),rsEventDetailImages.getString("uriHash"),posterPath); 
					executor.execute(worker);


					System.out.println("Downloaded " + count++);
					downloadedPosters.put(rsEventDetailImages.getString("uriHash"), rsEventDetailImages.getString("URI"));
				}
			}
			executor.shutdown();
			rsEventDetailImages.close();
			prepSelectEventDetailImages.close();
			connEventDetail.close();

		} catch (ClassNotFoundException | SQLException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}

	}



	private static void CreateNormalizedDB(String eventScheduleFile, String eventDetailFile, String IBSIFilePath, long numDays) {
		Connection connEventSchedule ;
		Connection connIBSIBasic = null;
		Connection connIBSIBasicString = null;
		Connection connIBSIRMD = null;
		Connection connIBSIRMDString = null;
		Connection connIBSIENC = null;
		Connection connBasicDirectory=null;
		Connection connRMDDirectory=null;

		Statement stmtEventSchedule;


		Statement stmtIBSIENC = null;
		Statement stmtIBSIBasic = null;
		Statement stmtIBSIBasicString = null;
		Statement stmtIBSIRMD = null;
		Statement stmtIBSIRMDString = null;
		Statement stmtBaiscDirectory=null;
		Statement stmtRMDDirectory=null;

		PreparedStatement prepSelectScheduleAndEventDetail = null;
		PreparedStatement prepSelectScheduleAndCastCrew;
		PreparedStatement prepSelectScheduleAndImage;

		PreparedStatement prepInsertIntoBasic = null;
		PreparedStatement prepInsertIntoRMD=null;
		PreparedStatement prepInsertIntoBasicStringIndex = null;
		PreparedStatement prepInsertIntoBasicString=null;
		PreparedStatement prepInsertIntoRMDStringIndex = null;
		PreparedStatement prepInsertIntoRMDString=null;
		PreparedStatement prepInsertIntoENC=null;
		PreparedStatement prepInsertIntoENCBasic=null;
		PreparedStatement prepInsertIntoBasicDirectory=null;
		PreparedStatement prepInsertIntoRMDDirectory=null;

		int pk_Poster=1;

		String currSegDate=new String("");

		ResultSet rsScheduleAndEventDetail;
		ResultSet rsScheduleAndCashCrew;
		ResultSet rsScheduleAndImage;

		HashMap<Long, Integer> basicStringIndexMap = new HashMap<Long, Integer>();
		HashMap<Long, Integer> rmdStringIndexMap = new HashMap<Long, Integer>();
		HashMap<Integer, Integer> basicEventIdMap = new HashMap<Integer, Integer>();
		HashMap<Integer,Integer> maxSegKeyHandle = new HashMap<Integer, Integer>();

		Integer stringIndexInMap; 
		int basicCurrStringIndex=0;
		int basicStringIndex=0;
		int rmdCurrStringIndex=0;
		int rmdStringIndex=0;
		String nameType;
		int nameTypeAsInt=0;
		boolean newString=false;

		long nameHash;
		String URI;
		final int expireDateTimeinUTC=1596553683;
		int key_handle=1;
		long basicEventKeyStart=1;
		long basicEventKeyEnd=0;
		long basicStringKeyStart=1;
		long basicStringKeyEnd=0;
		long rmdStringKeyStart=1;
		long rmdStringKeyEnd=0;

		try {
			Class.forName("org.sqlite.JDBC");
			boolean dayCrossOver=false;
			//We need to travers through the intermediate dbs twice. 
			//One for regular event and next time for day cross over events.
			//Day cross over events has to be added in next days schedule
			//As it is mock we assume day cross over event's duration is not more than 24 hrs.
			int phase=1; //phase =1 => normal, phase =2 day cross over
			while(phase<3){
				long startUTC=0;
				int currSegCount=-1;
				connEventSchedule = DriverManager.getConnection("jdbc:sqlite:"+eventScheduleFile);
				stmtEventSchedule = connEventSchedule.createStatement();
				stmtEventSchedule.execute("ATTACH DATABASE '" + eventDetailFile + "' AS 'ED';");
				if(!dayCrossOver){
					prepSelectScheduleAndEventDetail=connEventSchedule.prepareStatement("SELECT "
							+ "EventSchedule.TMSId, TMsIdHash,StartDateTime,shortSynopsis, shortSynopsisHash,sourceId,title,titleHash, utcDay,utcTime,duration,contentId,"
							+ "seasonId,yearOfProduction,seasonNumber,episodeNumber"
							+ " FROM EventSchedule LEFT JOIN EventDetail ON  EventSchedule.TMSId=EventDetail.TMSId "
							+ "order by pk_utcDay_sourceId_utcTime " 
							+ "where utcDay<"+numDays+" ");
				}else{
					prepSelectScheduleAndEventDetail=connEventSchedule.prepareStatement("SELECT "
							+ "EventSchedule.TMSId, TMsIdHash,StartDateTime,shortSynopsis, shortSynopsisHash,sourceId,title,titleHash, utcDay,utcTime,duration,contentId,"
							+ "seasonId,yearOfProduction,seasonNumber,episodeNumber"
							+ " FROM EventSchedule LEFT JOIN EventDetail ON  EventSchedule.TMSId=EventDetail.TMSId "
							+ "where (utcDay+utcTime+duration)>(utcDay+(24*3600)) and "
							+ "utcDay<"+numDays+" and "
							+ "utcday < (select max(utcday) from  EventSchedule) "
							+ "order by pk_utcDay_sourceId_utcTime");
				}
				prepSelectScheduleAndCastCrew=connEventSchedule.prepareStatement("SELECT EventSchedule.TMSId, name, nameHash, type "
						+ "FROM EventSchedule LEFT JOIN EventDetailCastCrew  ON  EventSchedule.TMSId=EventDetailCastCrew.TMSId "
						+ "WHERE EventSchedule.TMSId=? and StartDateTime=?"+ " and utcDay<"+numDays);
				prepSelectScheduleAndImage=connEventSchedule.prepareStatement("SELECT URI,uriHash"
						+ " FROM EventSchedule LEFT JOIN EventDetailImages  ON  EventSchedule.TMSId=EventDetailImages.TMSId "
						+ "WHERE EventSchedule.TMSId=? and StartDateTime=? "+ " and utcDay<"+numDays+" LIMIT 1");

				if(!dayCrossOver){
					connBasicDirectory = DriverManager.getConnection("jdbc:sqlite:"+IBSIFilePath+File.separator+"directory.db");
					stmtBaiscDirectory = connBasicDirectory.createStatement();
					stmtBaiscDirectory.execute("PRAGMA journal_mode=OFF");
					stmtBaiscDirectory.execute("PRAGMA synchronous=OFF");
					stmtBaiscDirectory.execute("BEGIN TRANSACTION");

					stmtBaiscDirectory.execute("CREATE TABLE IF NOT EXISTS Directory (d_version INTEGER,d_size INTEGER,d_compressed_size INTEGER,d_start_date_time INTEGER,d_end_date_time INTEGER,d_filename TEXT,d_model_id INTEGER,d_usage INTEGER,d_key_start INTEGER,d_key_end INTEGER,d_schema_version INTEGER,d_lang TEXT,d_char_set INTEGER);");
					prepInsertIntoBasicDirectory=connBasicDirectory.prepareStatement("INSERT INTO Directory VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?)");


					connRMDDirectory = DriverManager.getConnection("jdbc:sqlite:"+IBSIFilePath+File.separator+"rmd_enc_directory.db");
					stmtRMDDirectory = connRMDDirectory.createStatement();
					stmtRMDDirectory.execute("PRAGMA journal_mode=OFF");
					stmtRMDDirectory.execute("PRAGMA synchronous=OFF");
					stmtRMDDirectory.execute("BEGIN TRANSACTION");
					stmtRMDDirectory.execute("CREATE TABLE  IF NOT EXISTS Directory (d_version INTEGER,d_size INTEGER,d_compressed_size INTEGER,d_start_date_time INTEGER,d_end_date_time INTEGER,d_filename TEXT,d_model_id INTEGER,d_usage INTEGER,d_key_start INTEGER,d_key_end INTEGER,d_schema_version INTEGER,d_lang TEXT,d_char_set INTEGER);");
					prepInsertIntoRMDDirectory=connRMDDirectory.prepareStatement("INSERT INTO Directory VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?)");
					//
					prepInsertIntoBasicDirectory.setInt(1, 1);
					prepInsertIntoBasicDirectory.setInt(2,0);
					prepInsertIntoBasicDirectory.setInt(3,0);
					prepInsertIntoBasicDirectory.setLong(4,-1);
					prepInsertIntoBasicDirectory.setLong(5,-1);
					prepInsertIntoBasicDirectory.setString(6,"services_seq.db");
					prepInsertIntoBasicDirectory.setInt(7, 1);
					prepInsertIntoBasicDirectory.setInt(8, 1);
					prepInsertIntoBasicDirectory.setLong(9, -1);
					prepInsertIntoBasicDirectory.setLong(10, -1);
					prepInsertIntoBasicDirectory.setInt(11, 1);

					prepInsertIntoBasicDirectory.setInt(13, -1);
					prepInsertIntoBasicDirectory.execute();
					prepInsertIntoBasicDirectory.clearParameters();

					prepInsertIntoBasicDirectory.setInt(1, 1);
					prepInsertIntoBasicDirectory.setInt(2,0);
					prepInsertIntoBasicDirectory.setInt(3,0);
					prepInsertIntoBasicDirectory.setLong(4,-1);
					prepInsertIntoBasicDirectory.setLong(5,-1);
					prepInsertIntoBasicDirectory.setString(6,"static-strings.db");
					prepInsertIntoBasicDirectory.setInt(7, 1);
					prepInsertIntoBasicDirectory.setInt(8, 8);
					prepInsertIntoBasicDirectory.setLong(9, -1);
					prepInsertIntoBasicDirectory.setLong(10, -1);
					prepInsertIntoBasicDirectory.setInt(11, 1);

					prepInsertIntoBasicDirectory.setInt(13, -1);
					prepInsertIntoBasicDirectory.execute();
					prepInsertIntoBasicDirectory.clearParameters();
				}

				//
				rsScheduleAndEventDetail = prepSelectScheduleAndEventDetail.executeQuery();
				startUTC=rsScheduleAndEventDetail.getLong("utcDay");
				while(rsScheduleAndEventDetail.next()){
					if(!currSegDate.equals(rsScheduleAndEventDetail.getString("StartDateTime").substring(0, 11))){
						currSegDate=rsScheduleAndEventDetail.getString("StartDateTime").substring(0, 11);

						if(currSegCount!=-1){
							stmtIBSIBasic.execute("END TRANSACTION");
							connIBSIBasic.close();

							stmtIBSIBasicString.execute("END TRANSACTION");
							connIBSIBasicString.close();


							stmtIBSIRMD.execute("END TRANSACTION");
							connIBSIRMD.close();

							stmtIBSIRMDString.execute("END TRANSACTION");
							connIBSIRMDString.close();


							stmtIBSIENC.execute("END TRANSACTION");
							connIBSIENC.close();
							//d_version 1,d_size 2,d_compressed_size 2,d_start_date_time 4,d_end_date_time 5,d_filename 6,
							//d_model_id 7,d_usage 8,d_key_start 9,d_key_end 10,d_schema_version 11,d_lang 12,d_char_set 13
							if(!dayCrossOver){
								maxSegKeyHandle.put(currSegCount, key_handle);
								key_handle+=999; //buffer
								basicEventKeyEnd=key_handle;
								prepInsertIntoBasicDirectory.setInt(1, 1);
								prepInsertIntoBasicDirectory.setInt(2,0);
								prepInsertIntoBasicDirectory.setInt(3,0);
								prepInsertIntoBasicDirectory.setLong(4,startUTC);
								prepInsertIntoBasicDirectory.setLong(5,startUTC+(24*3600-1));
								prepInsertIntoBasicDirectory.setString(6,"events-segment"+ currSegCount+ ".db");
								prepInsertIntoBasicDirectory.setInt(7, 1);
								prepInsertIntoBasicDirectory.setInt(8, 2);
								prepInsertIntoBasicDirectory.setLong(9, basicEventKeyStart);
								prepInsertIntoBasicDirectory.setLong(10, basicEventKeyEnd);
								prepInsertIntoBasicDirectory.setInt(11, 1);

								prepInsertIntoBasicDirectory.setInt(13, -1);
								prepInsertIntoBasicDirectory.execute();
								prepInsertIntoBasicDirectory.clearParameters();

								basicStringKeyEnd=basicCurrStringIndex;
								prepInsertIntoBasicDirectory.setInt(1, 1);
								prepInsertIntoBasicDirectory.setInt(2,0);
								prepInsertIntoBasicDirectory.setInt(3,0);
								prepInsertIntoBasicDirectory.setLong(4,startUTC);
								prepInsertIntoBasicDirectory.setLong(5,startUTC+(24*3600-1));
								prepInsertIntoBasicDirectory.setString(6,"eng-strings-segment"+ currSegCount+ ".db");
								prepInsertIntoBasicDirectory.setInt(7, 1);
								prepInsertIntoBasicDirectory.setInt(8, 3);
								prepInsertIntoBasicDirectory.setLong(9, basicStringKeyStart);
								prepInsertIntoBasicDirectory.setLong(10, basicStringKeyEnd);
								prepInsertIntoBasicDirectory.setInt(11, 1);
								prepInsertIntoBasicDirectory.setString(12,"eng");
								prepInsertIntoBasicDirectory.setInt(13, 100);
								prepInsertIntoBasicDirectory.execute();
								prepInsertIntoBasicDirectory.clearParameters();
								//RMD
								prepInsertIntoRMDDirectory.setInt(1, 1);
								prepInsertIntoRMDDirectory.setInt(2,0);
								prepInsertIntoRMDDirectory.setInt(3,0);
								prepInsertIntoRMDDirectory.setLong(4,startUTC);
								prepInsertIntoRMDDirectory.setLong(5,startUTC+(24*3600-1));
								prepInsertIntoRMDDirectory.setString(6,"rich_meta_data-segment"+ currSegCount+ ".db");
								prepInsertIntoRMDDirectory.setInt(7, 1);
								prepInsertIntoRMDDirectory.setInt(8, 50);
								prepInsertIntoRMDDirectory.setLong(9, 0);
								prepInsertIntoRMDDirectory.setLong(10, 0);
								prepInsertIntoRMDDirectory.setInt(11, 1);

								prepInsertIntoRMDDirectory.setInt(13, -1);
								prepInsertIntoRMDDirectory.execute();
								prepInsertIntoBasicDirectory.clearParameters();

								rmdStringKeyEnd=rmdCurrStringIndex;
								prepInsertIntoRMDDirectory.setInt(1, 1);
								prepInsertIntoRMDDirectory.setInt(2,0);
								prepInsertIntoRMDDirectory.setInt(3,0);
								prepInsertIntoRMDDirectory.setLong(4,startUTC);
								prepInsertIntoRMDDirectory.setLong(5,startUTC+(24*3600-1));
								prepInsertIntoRMDDirectory.setString(6,"eng-rich_meta_data-strings-segment"+ currSegCount+ ".db");
								prepInsertIntoRMDDirectory.setInt(7, 1);
								prepInsertIntoRMDDirectory.setInt(8, 51);
								prepInsertIntoRMDDirectory.setLong(9, rmdStringKeyStart);
								prepInsertIntoRMDDirectory.setLong(10, rmdStringKeyEnd);
								prepInsertIntoRMDDirectory.setInt(11, 1);
								prepInsertIntoRMDDirectory.setString(12,"eng");
								prepInsertIntoRMDDirectory.setInt(13, 100);
								prepInsertIntoRMDDirectory.execute();
								prepInsertIntoBasicDirectory.clearParameters();

								//ENC
								prepInsertIntoRMDDirectory.setInt(1, 1);
								prepInsertIntoRMDDirectory.setInt(2,0);
								prepInsertIntoRMDDirectory.setInt(3,0);
								prepInsertIntoRMDDirectory.setLong(4,startUTC);
								prepInsertIntoRMDDirectory.setLong(5,startUTC+(24*3600-1));
								prepInsertIntoRMDDirectory.setString(6,"enc-segment"+ currSegCount+ ".db");
								prepInsertIntoRMDDirectory.setInt(7, 1);
								prepInsertIntoRMDDirectory.setInt(8, 52);
								prepInsertIntoRMDDirectory.setLong(9, 0);
								prepInsertIntoRMDDirectory.setLong(10, 0);
								prepInsertIntoRMDDirectory.setInt(11, 1);

								prepInsertIntoRMDDirectory.setInt(13, -1);
								prepInsertIntoRMDDirectory.execute();
								prepInsertIntoBasicDirectory.clearParameters();



								//set keys
								basicCurrStringIndex+=1000;
								rmdCurrStringIndex+=1000;
								
								basicEventKeyStart=key_handle;
								basicStringKeyStart=basicCurrStringIndex;
								rmdStringKeyStart=rmdCurrStringIndex;
							}
							startUTC+=(24*3600);

						}

						currSegCount++;
						currSegDate=rsScheduleAndEventDetail.getString("StartDateTime").substring(0, 11);

						if(!dayCrossOver){
							connIBSIBasic=DriverManager.getConnection("jdbc:sqlite:"+IBSIFilePath+File.separator+"events-segment"+ currSegCount+ ".db");
						}
						else{
							connIBSIBasic=DriverManager.getConnection("jdbc:sqlite:"+IBSIFilePath+File.separator+"events-segment"+ (currSegCount+1)+ ".db");
							key_handle=maxSegKeyHandle.get(currSegCount+1)+1;
						}
						stmtIBSIBasic=connIBSIBasic.createStatement();
						stmtIBSIBasic.execute("PRAGMA journal_mode=OFF");
						stmtIBSIBasic.execute("PRAGMA synchronous=OFF");
						stmtIBSIBasic.execute("BEGIN TRANSACTION");
						if(!dayCrossOver){
							stmtIBSIBasic.execute("CREATE TABLE Event (e_row_id INTEGER PRIMARY KEY,e_duration INTEGER,e_parental_rating INTEGER,e_genre INTEGER,e_sub_genre INTEGER,e_flags INTEGER,"
									+ "e_epg_info_bits INTEGER,e_content_id INTEGER,e_content_id_expiry_date INTEGER,e_group_id INTEGER,e_group_expiry_date INTEGER,e_group_type INTEGER,"
									+ "e_event_id INTEGER,e_oppv TEXT,e_key_handle INTEGER,e_project_specific TEXT);");
						}
						prepInsertIntoBasic=connIBSIBasic.prepareStatement("INSERT OR REPLACE INTO Event(e_row_id,e_duration,e_content_id,e_content_id_expiry_date,e_group_id,e_group_expiry_date,e_group_type,e_event_id,e_key_handle,e_flags) VALUES(?,?,?,?,?,?,?,?,?,?)");



						if(!dayCrossOver){
							connIBSIBasicString=DriverManager.getConnection("jdbc:sqlite:"+IBSIFilePath+File.separator+"eng-strings-segment"+ currSegCount+ ".db");
						}
						else{
							connIBSIBasicString=DriverManager.getConnection("jdbc:sqlite:"+IBSIFilePath+File.separator+"eng-strings-segment"+ (currSegCount+1)+ ".db");
						}
						stmtIBSIBasicString=connIBSIBasicString.createStatement();
						stmtIBSIBasicString.execute("PRAGMA journal_mode=OFF");
						stmtIBSIBasicString.execute("PRAGMA synchronous=OFF");
						stmtIBSIBasicString.execute("BEGIN TRANSACTION");
						if(!dayCrossOver){
							stmtIBSIBasicString.execute("CREATE TABLE String_Index (e_row_id INTEGER PRIMARY KEY,"
									+ "e_string_handle_for_name INTEGER references String(e_string_handle),"
									+ "e_string_handle_for_synopsis INTEGER references String(e_string_handle)); "
									);
							stmtIBSIBasicString.execute("CREATE TABLE String (e_string_handle INTEGER PRIMARY KEY,e_string TEXT,e_string_type INTEGER references Static_Strings(st_handle));");
						}
						prepInsertIntoBasicStringIndex=connIBSIBasicString.prepareStatement("INSERT OR REPLACE INTO String_Index VALUES(?,?,?)");
						prepInsertIntoBasicString=connIBSIBasicString.prepareStatement("INSERT INTO String VALUES(?,?,?)");


						if(!dayCrossOver){
							connIBSIRMD=DriverManager.getConnection("jdbc:sqlite:"+IBSIFilePath+File.separator+"rich_meta_data-segment"+ currSegCount+ ".db");
						}
						else{
							connIBSIRMD=DriverManager.getConnection("jdbc:sqlite:"+IBSIFilePath+File.separator+"rich_meta_data-segment"+ (currSegCount+1)+ ".db");
						}
						stmtIBSIRMD=connIBSIRMD.createStatement();
						stmtIBSIRMD.execute("PRAGMA journal_mode=OFF");
						stmtIBSIRMD.execute("PRAGMA synchronous=OFF");
						stmtIBSIRMD.execute("BEGIN TRANSACTION");
						if(!dayCrossOver){
							stmtIBSIRMD.execute("CREATE TABLE Rich_Meta_Data (e_content_id INTEGER PRIMARY KEY,e_audio_type INTEGER,e_video_format INTEGER,e_production_year INTEGER,"
									+ "e_related_material TEXT,e_subtitle_languages TEXT,"
									+ "e_season_number INTEGER,e_episode_number INTEGER,e_audio_languages TEXT);");
						}
						prepInsertIntoRMD=connIBSIRMD.prepareStatement("INSERT OR REPLACE INTO Rich_Meta_Data(e_content_id,e_production_year,e_season_number,e_episode_number) VALUES(?,?,?,?)");



						if(!dayCrossOver){
							connIBSIRMDString=DriverManager.getConnection("jdbc:sqlite:"+IBSIFilePath+File.separator+"eng-rich_meta_data-strings-segment"+ currSegCount+ ".db");
						}
						else{
							connIBSIRMDString=DriverManager.getConnection("jdbc:sqlite:"+IBSIFilePath+File.separator+"eng-rich_meta_data-strings-segment"+ (currSegCount+1)+ ".db");
							
						}

						stmtIBSIRMDString=connIBSIRMDString.createStatement();
						stmtIBSIRMDString.execute("PRAGMA journal_mode=OFF");
						stmtIBSIRMDString.execute("PRAGMA synchronous=OFF");
						stmtIBSIRMDString.execute("BEGIN TRANSACTION");
						if(!dayCrossOver){
							stmtIBSIRMDString.execute("CREATE TABLE Rich_Meta_Data_String_Index(e_content_id INTEGER,e_string_type INTEGER,e_string_handle INTEGER)");
							stmtIBSIRMDString.execute("CREATE TABLE Rich_Meta_Data_String (e_string_handle INTEGER PRIMARY KEY,e_string TEXT,e_string_type INTEGER)");
						}
						prepInsertIntoRMDStringIndex=connIBSIRMDString.prepareStatement("INSERT INTO Rich_Meta_Data_String_Index VALUES(?,?,?)");
						prepInsertIntoRMDString=connIBSIRMDString.prepareStatement("INSERT INTO Rich_Meta_Data_String VALUES(?,?,?)");


						if(!dayCrossOver){
							connIBSIENC=DriverManager.getConnection("jdbc:sqlite:"+IBSIFilePath+File.separator+"enc-segment"+ currSegCount+ ".db");
						}
						else{
							connIBSIENC=DriverManager.getConnection("jdbc:sqlite:"+IBSIFilePath+File.separator+"enc-segment"+ (currSegCount+1)+ ".db");
						}
						stmtIBSIENC=connIBSIENC.createStatement();
						stmtIBSIENC.execute("PRAGMA journal_mode=OFF");
						stmtIBSIENC.execute("PRAGMA synchronous=OFF");
						stmtIBSIENC.execute("BEGIN TRANSACTION");
						if(!dayCrossOver){
							stmtIBSIENC.execute("CREATE TABLE Enc(e_content_id INTEGER PRIMARY KEY,e_base_media_url_index INTEGER,e_partial_url TEXT)");
							stmtIBSIENC.execute("CREATE TABLE Enc_Base_Url (e_base_media_url_index INTEGER PRIMARY KEY,e_base_media_url TEXT)");
						}
						prepInsertIntoENC=connIBSIENC.prepareStatement("INSERT OR REPLACE INTO Enc VALUES(?,?,?)");
						if(!dayCrossOver){
						stmtIBSIENC.execute("INSERT INTO Enc_Base_Url VALUES(0,\"/NDS/posters/\")");
						}




					}

					//BasicEvent
					int sourceId= rsScheduleAndEventDetail.getInt("sourceId");
					long endTime=0;
					if(!dayCrossOver){
						endTime= rsScheduleAndEventDetail.getLong("utcTime") +rsScheduleAndEventDetail.getLong("duration");
					}
					else{
						endTime= rsScheduleAndEventDetail.getLong("utcTime") +rsScheduleAndEventDetail.getLong("duration")-(24*3600);
					}
					int basic_pk=(int) ((sourceId<<19)|endTime);
					//System.out.println("sid " + sourceId + " endtime " + endTime);
					//e_row_id,e_duration,e_content_id,e_content_id_expiry_date,e_group_id,e_group_expiry_date,e_group_type,e_event_id,e_key_handle
					prepInsertIntoBasic.setInt(1, basic_pk);
					prepInsertIntoBasic.setInt(2, (int)rsScheduleAndEventDetail.getLong("duration"));
					int eventId=0;
					if(basicEventIdMap.get(sourceId)==null){
						basicEventIdMap.put(sourceId, 1);

					}
					eventId=basicEventIdMap.get(sourceId);
					basicEventIdMap.put(sourceId, eventId+1);
					int contentId=rsScheduleAndEventDetail.getInt("contentId");
					if(rsScheduleAndEventDetail.wasNull()){
						contentId=(int) ((sourceId<<19)|eventId);
					}else{
						prepInsertIntoBasic.setInt(4, expireDateTimeinUTC);
						prepInsertIntoBasic.setInt(5, rsScheduleAndEventDetail.getInt("seasonId"));
						prepInsertIntoBasic.setInt(6, expireDateTimeinUTC);
						prepInsertIntoBasic.setInt(7, 1);
					}

					prepInsertIntoBasic.setInt(3, contentId);	
					prepInsertIntoBasic.setInt(8, eventId);	
					
					prepInsertIntoBasic.setInt(9, key_handle++);
					
					prepInsertIntoBasic.setInt(10, ((sourceId<7)?13:5));
					prepInsertIntoBasic.execute();
					prepInsertIntoBasic.clearParameters();

					//BasicString
					boolean newBasicNameString=false;
					boolean newBasicSynopsisString=false;
					int basicNameStringIndex=0;
					int basicSynopsisStringIndex=0;
					long shortSynopsisHash;
					long basicNameHash;
					basicNameHash=rsScheduleAndEventDetail.getLong("titleHash");
					if(!rsScheduleAndEventDetail.wasNull()){
						stringIndexInMap= basicStringIndexMap.get(basicNameHash);
						if(stringIndexInMap==null){
							basicNameStringIndex=++basicCurrStringIndex;
							newBasicNameString=true;
							basicStringIndexMap.put(rsScheduleAndEventDetail.getLong("titleHash"), basicNameStringIndex);
						}else{
							basicNameStringIndex=stringIndexInMap;
							newBasicNameString=false;
						}
					}else{
						basicNameStringIndex=-1;
					}

					shortSynopsisHash=rsScheduleAndEventDetail.getLong("shortSynopsisHash");
					if(!rsScheduleAndEventDetail.wasNull()){
						stringIndexInMap= basicStringIndexMap.get(shortSynopsisHash);
						if(stringIndexInMap==null){
							basicSynopsisStringIndex=++basicCurrStringIndex;
							newBasicSynopsisString=true;
							basicStringIndexMap.put(rsScheduleAndEventDetail.getLong("shortSynopsisHash"), basicSynopsisStringIndex);
						}else{
							basicSynopsisStringIndex=stringIndexInMap;
							newBasicSynopsisString=false;
						}
					}else{
						basicSynopsisStringIndex=-1;
					}

					prepInsertIntoBasicStringIndex.setInt(1, basic_pk);
					prepInsertIntoBasicStringIndex.setInt(2,basicNameStringIndex);
					prepInsertIntoBasicStringIndex.setInt(3, basicSynopsisStringIndex);
					prepInsertIntoBasicStringIndex.execute();
					prepInsertIntoBasicStringIndex.clearParameters();

					if(newBasicNameString){
						prepInsertIntoBasicString.setInt(1, basicNameStringIndex);
						prepInsertIntoBasicString.setString(2, rsScheduleAndEventDetail.getString("title"));
						prepInsertIntoBasicString.setInt(3, 1);
						prepInsertIntoBasicString.execute();
						prepInsertIntoBasicString.clearParameters();
					}
					if(newBasicSynopsisString){
						prepInsertIntoBasicString.setInt(1, basicSynopsisStringIndex);
						prepInsertIntoBasicString.setString(2, rsScheduleAndEventDetail.getString("shortSynopsis"));
						prepInsertIntoBasicString.setInt(3, 2);
						prepInsertIntoBasicString.execute();
						prepInsertIntoBasicString.clearParameters();
					}

					//RMD : e_content_id,e_production_year,e_season_number,e_episode_number
					prepInsertIntoRMD.setInt(1, contentId);
					int data=0;
					data=rsScheduleAndEventDetail.getInt("yearOfProduction");
					if(!rsScheduleAndEventDetail.wasNull())prepInsertIntoRMD.setInt(2, data);

					data=rsScheduleAndEventDetail.getInt("seasonNumber");
					if(!rsScheduleAndEventDetail.wasNull())prepInsertIntoRMD.setInt(3, data);

					data=rsScheduleAndEventDetail.getInt("episodeNumber");
					if(!rsScheduleAndEventDetail.wasNull())prepInsertIntoRMD.setInt(4, data);

					prepInsertIntoRMD.execute();
					prepInsertIntoRMD.clearParameters();


					//RMD String

					prepSelectScheduleAndCastCrew.setString(1, rsScheduleAndEventDetail.getString("TMSId"));
					prepSelectScheduleAndCastCrew.setString(2, rsScheduleAndEventDetail.getString("StartDateTime"));
					rsScheduleAndCashCrew=prepSelectScheduleAndCastCrew.executeQuery();
					while(rsScheduleAndCashCrew.next()){
						nameHash=rsScheduleAndCashCrew.getLong("nameHash");
						if(!rsScheduleAndCashCrew.wasNull()){
							stringIndexInMap= rmdStringIndexMap.get(nameHash);
							if(stringIndexInMap==null){
								rmdStringIndex=++rmdCurrStringIndex;
								newString=true;
								rmdStringIndexMap.put(rsScheduleAndCashCrew.getLong("nameHash"), rmdStringIndex);
							}else{
								rmdStringIndex=stringIndexInMap;
								newString=false;
							}
							prepInsertIntoRMDStringIndex.setInt(1, contentId);

							nameType=rsScheduleAndCashCrew.getString("type");
							if(nameType.equals("Actor")){
								nameTypeAsInt=20;
							}else if(nameType.equals("Director")){
								nameTypeAsInt=21;
							}else{
								nameTypeAsInt=22;
							}

							prepInsertIntoRMDStringIndex.setInt(2, nameTypeAsInt);
							prepInsertIntoRMDStringIndex.setInt(3, rmdStringIndex);
							prepInsertIntoRMDStringIndex.execute();
							prepInsertIntoRMDStringIndex.clearParameters();

							if(newString){
								prepInsertIntoRMDString.setInt(1, rmdStringIndex);
								prepInsertIntoRMDString.setString(2, rsScheduleAndCashCrew.getString("name"));
								prepInsertIntoRMDString.setInt(3, nameTypeAsInt);
								prepInsertIntoRMDString.execute();
								prepInsertIntoRMDString.clearParameters();
							}
						}
					}
					//Images
					prepSelectScheduleAndImage.setString(1, rsScheduleAndEventDetail.getString("TMSId"));
					prepSelectScheduleAndImage.setString(2, rsScheduleAndEventDetail.getString("StartDateTime"));
					rsScheduleAndImage = prepSelectScheduleAndImage.executeQuery();
					if(rsScheduleAndImage.next()){
						URI=rsScheduleAndImage.getString("URI");
						if(!rsScheduleAndImage.wasNull()){
							long imageHash=rsScheduleAndImage.getLong("uriHash");
							String imageURI=  "I" + imageHash +".jpg";
							prepInsertIntoENC.setInt(1, contentId);
							prepInsertIntoENC.setInt(2, 0);
							prepInsertIntoENC.setString(3, imageURI);

							prepInsertIntoENC.execute();
							prepInsertIntoENC.clearParameters();
						}
					}
				}
				stmtIBSIBasic.execute("END TRANSACTION");
				connIBSIBasic.close();

				stmtIBSIBasicString.execute("END TRANSACTION");
				connIBSIBasicString.close();
				basicCurrStringIndex+=1000;

				stmtIBSIRMD.execute("END TRANSACTION");
				connIBSIRMD.close();

				stmtIBSIRMDString.execute("END TRANSACTION");
				connIBSIRMDString.close();
				rmdCurrStringIndex+=1000;

				stmtIBSIENC.execute("END TRANSACTION");
				connIBSIENC.close();
				//d_version 1,d_size 2,d_compressed_size 2,d_start_date_time 4,d_end_date_time 5,d_filename 6,
				//d_model_id 7,d_usage 8,d_key_start 9,d_key_end 10,d_schema_version 11,d_lang 12,d_char_set 13
				if(!dayCrossOver){
					maxSegKeyHandle.put(currSegCount, key_handle);
					key_handle+=999; //buffer
					basicEventKeyEnd=key_handle;
					
					prepInsertIntoBasicDirectory.setInt(1, 1);
					prepInsertIntoBasicDirectory.setInt(2,0);
					prepInsertIntoBasicDirectory.setInt(3,0);
					prepInsertIntoBasicDirectory.setLong(4,startUTC);
					prepInsertIntoBasicDirectory.setLong(5,startUTC+(24*3600-1));
					prepInsertIntoBasicDirectory.setString(6,"events-segment"+ currSegCount+ ".db");
					prepInsertIntoBasicDirectory.setInt(7, 1);
					prepInsertIntoBasicDirectory.setInt(8, 2);
					prepInsertIntoBasicDirectory.setLong(9, basicEventKeyStart);
					prepInsertIntoBasicDirectory.setLong(10, basicEventKeyEnd);
					prepInsertIntoBasicDirectory.setInt(11, 1);

					prepInsertIntoBasicDirectory.setInt(13, -1);
					prepInsertIntoBasicDirectory.execute();
					prepInsertIntoBasicDirectory.clearParameters();

					basicStringKeyEnd=basicStringIndex;
					prepInsertIntoBasicDirectory.setInt(1, 1);
					prepInsertIntoBasicDirectory.setInt(2,0);
					prepInsertIntoBasicDirectory.setInt(3,0);
					prepInsertIntoBasicDirectory.setLong(4,startUTC);
					prepInsertIntoBasicDirectory.setLong(5,startUTC+(24*3600-1));
					prepInsertIntoBasicDirectory.setString(6,"eng-strings-segment"+ currSegCount+ ".db");
					prepInsertIntoBasicDirectory.setInt(7, 1);
					prepInsertIntoBasicDirectory.setInt(8, 3);
					prepInsertIntoBasicDirectory.setLong(9, basicStringKeyStart);
					prepInsertIntoBasicDirectory.setLong(10, basicStringKeyEnd);
					prepInsertIntoBasicDirectory.setInt(11, 1);
					prepInsertIntoBasicDirectory.setString(12,"eng");
					prepInsertIntoBasicDirectory.setInt(13, 100);
					prepInsertIntoBasicDirectory.execute();
					prepInsertIntoBasicDirectory.clearParameters();
					//RMD
					prepInsertIntoRMDDirectory.setInt(1, 1);
					prepInsertIntoRMDDirectory.setInt(2,0);
					prepInsertIntoRMDDirectory.setInt(3,0);
					prepInsertIntoRMDDirectory.setLong(4,startUTC);
					prepInsertIntoRMDDirectory.setLong(5,startUTC+(24*3600-1));
					prepInsertIntoRMDDirectory.setString(6,"rich_meta_data-segment"+ currSegCount+ ".db");
					prepInsertIntoRMDDirectory.setInt(7, 1);
					prepInsertIntoRMDDirectory.setInt(8, 50);
					prepInsertIntoRMDDirectory.setLong(9, 0);
					prepInsertIntoRMDDirectory.setLong(10, 0);
					prepInsertIntoRMDDirectory.setInt(11, 1);

					prepInsertIntoRMDDirectory.setInt(13, -1);
					prepInsertIntoRMDDirectory.execute();
					prepInsertIntoBasicDirectory.clearParameters();

					rmdStringKeyEnd=rmdStringIndex;
					prepInsertIntoRMDDirectory.setInt(1, 1);
					prepInsertIntoRMDDirectory.setInt(2,0);
					prepInsertIntoRMDDirectory.setInt(3,0);
					prepInsertIntoRMDDirectory.setLong(4,startUTC);
					prepInsertIntoRMDDirectory.setLong(5,startUTC+(24*3600-1));
					prepInsertIntoRMDDirectory.setString(6,"eng-rich_meta_data-strings-segment"+ currSegCount+ ".db");
					prepInsertIntoRMDDirectory.setInt(7, 1);
					prepInsertIntoRMDDirectory.setInt(8, 51);
					prepInsertIntoRMDDirectory.setLong(9, rmdStringKeyStart);
					prepInsertIntoRMDDirectory.setLong(10, rmdStringKeyEnd);
					prepInsertIntoRMDDirectory.setInt(11, 1);
					prepInsertIntoRMDDirectory.setString(12,"eng");
					prepInsertIntoRMDDirectory.setInt(13, 100);
					prepInsertIntoRMDDirectory.execute();
					prepInsertIntoBasicDirectory.clearParameters();

					//ENC
					prepInsertIntoRMDDirectory.setInt(1, 1);
					prepInsertIntoRMDDirectory.setInt(2,0);
					prepInsertIntoRMDDirectory.setInt(3,0);
					prepInsertIntoRMDDirectory.setLong(4,startUTC);
					prepInsertIntoRMDDirectory.setLong(5,startUTC+(24*3600-1));
					prepInsertIntoRMDDirectory.setString(6,"enc-segment"+ currSegCount+ ".db");
					prepInsertIntoRMDDirectory.setInt(7, 1);
					prepInsertIntoRMDDirectory.setInt(8, 52);
					prepInsertIntoRMDDirectory.setLong(9, 0);
					prepInsertIntoRMDDirectory.setLong(10, 0);
					prepInsertIntoRMDDirectory.setInt(11, 1);

					prepInsertIntoRMDDirectory.setInt(13, -1);
					prepInsertIntoRMDDirectory.execute();
					prepInsertIntoBasicDirectory.clearParameters();

					stmtBaiscDirectory.execute("END TRANSACTION");
					connBasicDirectory.close();
					stmtRMDDirectory.execute("END TRANSACTION");
					connRMDDirectory.close();
				}
				phase++;
				
				if(2==phase){
					dayCrossOver=true;
				}
			}

		} catch (ClassNotFoundException | SQLException e) {

			e.printStackTrace();
		}



	}


}
