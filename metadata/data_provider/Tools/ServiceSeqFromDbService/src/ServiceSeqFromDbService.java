import java.sql.Connection;
import java.sql.DriverManager;
import java.sql.PreparedStatement;
import java.sql.ResultSet;
import java.sql.SQLException;
import java.sql.Statement;

public class ServiceSeqFromDbService {

	public static void main(String[] args) {
		// TODO Auto-generated method stub
		String db_service_file=args[0];
		Connection connDbService;
		Connection connServiceSeq;
		
		Statement stmtDbService;
		Statement stmtServiceSeq;
		PreparedStatement prepInsertIntoServiceSeq;
		
		try {
			Class.forName("org.sqlite.JDBC");
			connDbService = DriverManager.getConnection("jdbc:sqlite:"+db_service_file);
			stmtDbService = connDbService.createStatement();
			connServiceSeq = DriverManager.getConnection("jdbc:sqlite:services_seq.db");
			stmtServiceSeq = connServiceSeq.createStatement();
			stmtServiceSeq.execute("PRAGMA journal_mode=OFF");
			stmtServiceSeq.execute("PRAGMA synchronous=OFF");
			stmtServiceSeq.execute("BEGIN TRANSACTION");
			stmtServiceSeq.execute("CREATE TABLE IF NOT EXISTS Service ( s_service_id INTEGER,s_ts_id INTEGER,s_network_id INTEGER,s_handle INTEGER,PRIMARY KEY (s_service_id, s_ts_id, s_network_id) );");
			prepInsertIntoServiceSeq=connServiceSeq.prepareStatement("INSERT INTO Service VALUES(?,?,?,?)");
			
			
			ResultSet rs=stmtDbService.executeQuery("SELECT s_ServiceTriplet FROM Service ORDER BY s_LCN");
			int sHandle=1;
			while (rs.next()){
				long st=rs.getLong("s_ServiceTriplet");
				int sid= (int) ((st>>32) & 0xffff);
				int tsid= (int) ((st>>16) & 0xffff );
				int nid= (int) (st & 0xffff);
				if(nid!=47){
				prepInsertIntoServiceSeq.setInt(1, sid);
				prepInsertIntoServiceSeq.setInt(2, tsid);
				prepInsertIntoServiceSeq.setInt(3, nid);
				prepInsertIntoServiceSeq.setInt(4, sHandle++);
				prepInsertIntoServiceSeq.execute();
				prepInsertIntoServiceSeq.clearParameters();
				}
				
			}
			rs.close();
			stmtServiceSeq.execute("COMMIT TRANSACTION");
			connDbService.close();
			connServiceSeq.close();
			
		} catch (ClassNotFoundException | SQLException e) {
			// TODO Auto-generated catch block
			e.printStackTrace();
		}
		System.out.println("Done");
		
	}

}
