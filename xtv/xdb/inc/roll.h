#ifndef  ROLL_H
#define  ROLL_H

XSTATUS TblDbUpdate (TBL	*tbl, TBL_INIT *init);



XSTATUS ROLL_CreateFiles(TBL* tbl, XBOOL *is_found, XBOOL *is_old_format);



#ifdef XDB_PREVIOUS_ENGINE_VERSION_SUPPORT
XSTATUS ROLL_SyncRollbackRec(TBL* tbl, XUSHORT recnum, XCHAR *rec_data);

XSTATUS	ROLL_SynchRollbackRecords(TBL *tbl);

XSTATUS	RecordWritePrevEng(TBL* tbl, XUSHORT recnum, XBOOL write_secondary);


#endif

#endif

