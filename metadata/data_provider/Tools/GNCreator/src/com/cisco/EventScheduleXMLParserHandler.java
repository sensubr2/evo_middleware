package com.cisco;

import java.sql.Connection;
import java.sql.DriverManager;
import java.sql.PreparedStatement;
import java.sql.SQLException;
import java.sql.Statement;
import java.text.SimpleDateFormat;

public class EventScheduleXMLParserHandler implements XMLParserHandler {

	private String file;
	private Connection connection ;
	private Statement statement ; 
	private PreparedStatement prep;
	private SimpleDateFormat simpleDateTimeFormat = new SimpleDateFormat("yyyy-MM-dd HH:mm");
	 
	@Override
	public void initialize() {
		try {
			Class.forName("org.sqlite.JDBC");

			connection = DriverManager.getConnection("jdbc:sqlite:"+file);

			statement = connection.createStatement();
			statement.execute("PRAGMA journal_mode=OFF");
			statement.execute("PRAGMA synchronous=OFF");
			statement.execute("CREATE TABLE IF NOT EXISTS EventSchedule( TMSID TEXT ,StartDateTime TEXT ,sourceId INTEGER, prgSvcId INTEGER, duration String, utcDay INTEGER, utcTime INTEGER, pk_utcDay_sourceId_utcTime INTEGER PRIMARY KEY )");  
			
			statement.execute("CREATE INDEX IF NOT EXISTS idx_EventSchedule_TMSId ON EventSchedule(TMSId)");
			prep = connection.prepareStatement("INSERT INTO EventSchedule values (?, ?,?,?,?,?,?,?);");
			statement.execute("BEGIN TRANSACTION");

		} catch (SQLException | ClassNotFoundException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
	}

	@Override
	public void newRecord(Record record) {
		// TODO Auto-generated method stub
		EventSchedule eventSchedule=(EventSchedule )record;  
		try {
			prep.setString(1, eventSchedule.TMSId);

			prep.setString(2, eventSchedule.StartDateTime);
			prep.setInt(3, eventSchedule.sourceId);
			prep.setInt(4, eventSchedule.prgSvcId);
			prep.setInt(5, eventSchedule.duration);
			
			prep.setLong(6, eventSchedule.utcDay);
			prep.setLong(7, eventSchedule.utcTime);
			prep.setLong(8, eventSchedule.pk_utcDay_source_id_utcTime);
			//System.out.println(eventSchedule.StartDateTime + " sid " + eventSchedule.sourceId + " ud " + eventSchedule.utcDay + " ut " + eventSchedule.utcTime + " pk " + eventSchedule.pk_utcDay_source_id_utcTime);
			prep.execute();
			prep.clearParameters();
		} catch (SQLException e) {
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

	}

	@Override
	public void setParseFile(String file) {
		this.file=file + ".db";
		
	}

}
