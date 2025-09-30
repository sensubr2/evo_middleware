__author__ = 'kalvsing'

import pytest
import sqlite3
import json
import os
import telnetlib
import db_schema_config as schema


def setup_module(module):
    config = json.load(open("Path_config_IBSI.json"))
    ip = config["Box_ip"]
    global acqDbList
    global conn
    global cur
    global dirDbName
    global acqSegDbList
    global config

    #Telnet to the box and copy content of DCMP directory from box to a DBNEW folder location outside the box
    HOST = ip
    user = 'root'
    tn = telnetlib.Telnet(HOST)
    tn.read_until("login: ")
    tn.write(user + "\n")
    tn.read_until("# ")
    tn.write("rm -rf /NDS/DBNEW/ \r\n")
    tn.read_until("# ")
    tn.write("mkdir -p /NDS/DBNEW \r\n")
    tn.read_until("# ")
    tn.write("cp -fv /tmp/ram/dcmp/* /NDS/DBNEW \r\n")
    tn.read_until("# ")
    tn.write("chmod -R 777 /NDS/DBNEW \r\n")
    tn.read_until("# ")
    tn.write("exit\n")
    tn.close()

    def fOut(x): return not x.startswith("directory")
    def fIn(x): return x.startswith("directory")

    acqDbList = os.listdir(config["AcqDbPath"])
    acqSegDbList = filter(fOut, acqDbList)
    dirDbName = filter(fIn, acqDbList)

    conn = sqlite3.connect(config['AcqDbPath']+ '\\' + dirDbName[0])
    cur = conn.cursor()

def teardown_module(module):
    conn.close()


class Test_IBSI_DB:

    def getFileAndSize(self, fileName):
        return (fileName, int((os.lstat(config['AcqDbPath'] + '\\' + fileName)).st_size))

    def assert_db_schema(self, db, schemaConfig):
        lConn = sqlite3.connect(db)
        lCur = lConn.cursor()
        for table in schemaConfig['tables']:
            lCur.execute("PRAGMA table_info ('%s')" % table)
            dbSchema = lCur.fetchall()
            assert dbSchema == schemaConfig[table]
        lConn.close()

    def assert_row_count(self, db, schemaConfig):
        lConn = sqlite3.connect(db)
        lCur = lConn.cursor()
        for table in schemaConfig['tables']:
            lCur.execute("select count(*) from %s" % table)
            rows = lCur.fetchall()
            assert rows[0][0] > 0
        lConn.close()

    def test_directory_db_acquisition(self):
        assert "directory" in dirDbName[0]


    def test_directory_db_schema(self):
        self.assert_db_schema(config['AcqDbPath']+ "\\" + dirDbName[0], schema.db['directory'])

    def test_acquired_basic_db_name_size(self):
        # include static_strings db with d_usage = 8 when implemented in future
        cur.execute("select d_filename, d_size from Directory where d_usage = 1 OR d_usage = 2 OR d_usage = 3 order by d_filename")
        dirDbFileList = cur.fetchall()
        assert len(dirDbFileList) > 0
        acqDbFileList = map(self.getFileAndSize, acqSegDbList)
        for i in range(len(dirDbFileList)):
            assert dirDbFileList[i] in acqDbFileList

    def test_end_date_time_greater_than_start_date_time(self):
        cur.execute("select d_filename from Directory where d_start_date_time > d_end_date_time")
        count = cur.fetchall()
        assert len(count) == 0

    def test_invalid_character_encoding_and_language_code(self):
         cur.execute('select d_filename,d_lang,d_char_set from Directory where ((d_lang = "" and d_char_set != -1) or (d_lang != "" and d_char_set =-1))')
         result = cur.fetchall()
         assert len(result) == 0

    def test_basic_event_dbs_schema(self):
        cur.execute("select d_filename, d_usage from Directory where d_usage = 1 OR d_usage = 2 OR d_usage = 3 order by d_usage")
        basicDbList = cur.fetchall()
        assert len(basicDbList) > 0
        for i in range(len(basicDbList)):
            self.assert_db_schema(config['AcqDbPath'] + "\\" + basicDbList[i][0], schema.db[str(basicDbList[i][1])])


    def test_acquired_basic_event_dbs_for_non_empty(self):
        cur.execute("select d_filename, d_usage from Directory where d_usage = 2 OR d_usage = 3 order by d_filename")
        basicDbList = cur.fetchall()
        assert len(basicDbList) > 0
        for i in range(len(basicDbList)):
             self.assert_row_count(config['AcqDbPath'] + "\\" + basicDbList[i][0], schema.db[str(basicDbList[i][1])])

    @pytest.mark.RMD
    def test_acquired_rmd_db_name_size(self):
        cur.execute("select d_filename, d_size from Directory where d_usage = 16 OR d_usage = 17 order by d_filename")
        dirDbFileList = cur.fetchall()
        assert len(dirDbFileList) > 0
        acqDbFileList = map(self.getFileAndSize, acqSegDbList)
        for i in range(len(dirDbFileList)):
            assert dirDbFileList[i] in acqDbFileList

    @pytest.mark.RMD
    def test_rmd_dbs_schema(self):
        cur.execute("select d_filename, d_usage from Directory where d_usage = 16 OR d_usage = 17 order by d_filename")
        rmdDbList = cur.fetchall()
        assert len(rmdDbList)>0
        for i in range(len(rmdDbList)):
            self.assert_db_schema(config['AcqDbPath'] + "\\" +  rmdDbList[i][0], schema.db[str(rmdDbList[i][1])])

    @pytest.mark.RMD
    def test_acquired_rmd_dbs_for_non_empty(self):
        cur.execute("select d_filename, d_usage from Directory where d_usage = 16 OR d_usage = 17 order by d_filename")
        rmdDbList = cur.fetchall()
        assert len(rmdDbList) > 0
        for i in range(len(rmdDbList)):
            self.assert_row_count(config['AcqDbPath'] + "\\" +  rmdDbList[i][0], schema.db[str(rmdDbList[i][1])])


















