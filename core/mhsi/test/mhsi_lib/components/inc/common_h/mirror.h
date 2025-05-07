/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/


/**
* @mainpage DBENGINE - MIRRORING mechanism
*
* MIRROR
*
*
* @author DBENGINE group
* @version 1.0.0 Draft A
* @date 01/06/2009
*
*
* This module is used to mirror all write operation make on db file to the mirror file registered
* Each time we open a db filename, we will stored the identifier that point to it under the structure mirrored_files
* Each time we call the function mirror_start_mirror, we will stored the mirror filename and its identifier under the structure mirrored_files
* Using this structure, each time we write on a db file, we can verify if mirror file are registered on it and mirror the write operation on the mirror file
* Journal_mode :
* If the db filename works with journal file, we will mirror the journal file too
* In fact, each time a journal file is opened, we search if the main file has mirror file in the struct mirrored_files and if it's the case
* we will mirror all the changes made on the journal file on the journal mirror file
*/

#ifndef MIRRORED_H
#define MIRRORED_H 1

#include "sqlite3.h"
#include "diag_log.h"

#include "bsd_list.h"

#define DEFAULT_MIRROR_DIR "C:\\"
#define MAX_FILENAME 80

extern DIAG_LOG_uiSegmentId_t DBENGINE_MIRROR_diag_segment_id;


#define COPY_BACKUP_DB_ON_MIRRORING_MECHANISM "EXT_BCK.DB"

int sqlite3MirrorInit(void);
int sqlite3MirrorTerm(void);

/**@brief sqlite3MirrorActivateMirroringMechanism() This function is used to ACTIAVTE mirroring mechanism on db file

@param[in] db_filename				The db filename
@retval #SQLITE_OK					if completed successfully
@retval #SQLITE_ERROR			    if an error occurred 
*/
void sqlite3MirrorActivateMirroringMechanism(const char *db_filename);

/**@brief sqlite3MirrorStart() This function is used to start mirroring mechanism on mirror_filename
After this  call all the write operation made on db_filename will be mirrored on mirror_filename

@param[in] db_filename				The db filename
@param[in] mirror_filename			The mirror filename
@retval #SQLITE_OK					if completed successfully
@retval #SQLITE_CANTOPEN		    if an error occurred of file access occurs
*/
int sqlite3MirrorStart(const char *db_filename, const char *mirror_filename,int flags);


/** @brief mirror_remove_mirror()  stop mirroring process on mirror_filename find the mirror_filename in the structure and remove it 

@param[in] mirror_filename		the mirror filename to remove
*/
void sqlite3MirrorStop(const char *mirror_filename);

/** @brief sqlite3MirrorCompareHeaderFile() compare the header file of two file 

@param[in] pf1				the first file
@param[in] pf2				The second file
@retval 1 if they are not identical and 0 if they are identical
*/
int sqlite3MirrorCompareHeaderFile(sqlite3_file *pf1, sqlite3_file *pf2);


/**@brief sqlite3MirrorGetFirstFileID() return the first mirrored file descriptors for this pId 

@param[in] pId				file identifier
@param[out] mid			first mirror file identifier.
*/
void sqlite3MirrorGetFirstMirrorFileID(const sqlite3_file *pId,sqlite3_file **mid ) ;

/**@brief sqlite3MirrorGetFirstMirrorFileName() return the first mirrored file name for this db_filename 

@param[in] db_filename				db file name 
@param[out] mirror_filename			first mirror file name.
*/
void sqlite3MirrorGetFirstMirrorFileName(const char * db_filename,char ** mirror_filename ) ;


/**@brief sqlite3MirrorGetNextMirrorFileName() return the next mirrored file name for this db_filename 

@param[in] db_filename				db file name 
@param[out] mirror_filename			first mirror file name.
*/
void sqlite3MirrorGetNextMirrorFileName(const char * db_filename,char ** mirror_filename) ;

/**@brief sqlite3MirrorGetNextFileID() return the next mirrored file descriptors for this pId 

@param[in] pId					file identifier
@param[out] mid			next mirror file identifier.
*/
void sqlite3MirrorGetNextMirrorFileID(const sqlite3_file *pId,sqlite3_file **mid ) ;


/** @brief sqlite3MirroRemoveMid() remove mirrored file from the structure mirroed_files. 

@param[in] mid					mirror file identifier to remove
*/
void sqlite3MirroRemoveMid(const sqlite3_file *mid);

/**@brief sqlite3MirrorIsJournalFileID() verify if the file is a journal file or not, if the last character of the file is 'J', it's a journal file 

@param[in] pId					file identifier
@retval #true	 if it's a journal file, false otherwise
*/
bool sqlite3MirrorIsJournalFileID(const sqlite3_file *pId);

/**@brief sqlite3MirrorIsJournalFileName() verify if the file is a journal file or not, if the last character of the file is 'J', it's a journal file 

@param[in] zPath				The file path
@retval #true	 if it's a journal file, false otherwise
*/
bool sqlite3MirrorIsJournalFileName(const char *zPath);


/**@brief sqlite3MirrorCloseByID() This function is called after closing a  file 
we need to free the id of the file we just close, and if it's the last id of the db_filename, we need to free the mf that stored
this db_filename and the mirror associated 

@param[in] id					file identifier to close 
*/
void sqlite3MirrorCloseByID(const sqlite3_file *id);

/**@brief sqlite3MirrorCloseByFileName() This function is called after delete a  file name and free the structure that stored this path on mirrored_files 

@param[in] zPath				path of the file to close
*/
void sqlite3MirrorCloseByFileName(const char *zPath);

/**@brief sqlite3MirrorStartOnJournalFile() 
We have a special behavior to handle mirroring on  journal fact
in fact the journal file is created on open at BEGIN TRANSACTION and close at the end of the transaction
It means that each time we open the journal file, we need to verify if there is mirror file on the main db file
and if it's the case, create the mirror journal file associated 

@param[in] db_filename			The db_filename
*/
void sqlite3MirrorStartOnJournalFile(const char *db_filename,int flags);

/**@brief sqlite3MirrorOpen() when open a new file, add it in the structure mirrored_file

@param[in] db_filename				The db_filename
@param[in] id						The identifier of the file
@param[in] vfs						The virtual file system
@param[in] flags					The flag
@retval none
*/
void sqlite3MirrorOpen(const char *db_filename, sqlite3_file *id, sqlite3_vfs *vfs, int flags);


void sqlite3MirrorAddFileIdActiavted(sqlite3_file *pId);
void sqlite3MirrorRemoveFileIdActiavted(sqlite3_file *pId);
bool sqlite3MirrorIsFileIdActivated(sqlite3_file *pId);
bool sqlite3MirrorIsFileNameActivated(const char * db_filename);

/*int MirrorPrintDebug();*/
int sqlite3MirrorSemWait(void);
int sqlite3MirrorSemPost(int* gen_status);


int sqlite3MirrorRestoreBackup(const char * filename);

void sqlite3MirrorGetStatusOnMirroredFile(sqlite3 * db_context,int *return_status);
void sqlite3MirrorSetDiskIOErrorOnMirroredFile(sqlite3_file * id);
void sqlite3MirrorResetDbContext(sqlite3 *database_context);
void sqlite3MirrorSetDbContext(const char * db_filename,sqlite3 *database_context);

#define DBG_MIRROR_PRINT(msg)    DIAG_LOG_INFO(DBENGINE_MIRROR_diag_segment_id,msg) 
#define DBG_MIRROR_ENTER(a)      DIAG_DECLARE_FUNCTION((a)); DIAG_LOG_FN_ENTRY(DBENGINE_MIRROR_diag_segment_id)
#define DBG_MIRROR_RETURN(a)     DIAG_LOG_FN_EXIT(DBENGINE_MIRROR_diag_segment_id, (a)) ; return((a))
#define DBG_MIRROR_ERROR(msg)    DIAG_LOG_ERROR(DBENGINE_MIRROR_diag_segment_id,msg)
#define DBG_PRINT_FATAL(msg)     DIAG_LOG_FATAL(DBENGINE_MIRROR_diag_segment_id,msg)


#endif
