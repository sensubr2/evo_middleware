#ifndef SSF_MANAGER_H
#define SSF_MANAGER_H

#include "amsEvents.h"
#include "ssftypes.h"
#include "notifier.h"
#include "PersistData.h"

class HeaderCompactor;


const unsigned short HEADER_SIZE_OFFSET = 12;

typedef enum{
    PARTIAL_RECORD,
	FULL_RECORD 
} RecordFormat; 

typedef enum{
	MEMORY_FULL       = 0,
	MAX_FILES_REACHED = 1,
	SAMPLE_CHANGE     = 2
} DeleteFileReason;

class SsfMngr : public Notifier{
public:
	static SsfMngr*   GetInstance();
	void			  Init();	
	int               Open();
	void              Write(short recLen, char *recBuff, bool checkState);
	void              Close(bool open_new = true, unsigned short mode = SSF_CLOSE, bool write_eof = true);
	void              Forward();
	void              RandomizeForward();
	void    		  InitFiles();
	void              WriteSize();
	void              CallbackTimerArrived(const char *des);
	void              SendDeleteFile(DeleteFileReason reason);
#ifndef VERIFIER_WITHOUT_NATIVE_NOTIFICATION_API
	static unsigned short	forwardCallback(int handle, int session_state,
											unsigned char *desc, int desc_length);
#endif /* VERIFIER_WITHOUT_NATIVE_NOTIFICATION_API */
	void 			  ImmediateCallback( AmsEvent ev );
											
	long			  GetPreviousFileName(long fileName);
	long              GetOldestFile(long fileName);
	long              GetNewFileName(long name);
	int               UpdateForwardTime();
	int               IsFileOpen();
	int				  IsFileReadyToWrite(short recLen);	
	unsigned long	  GetConnectionWin()			{return startConnWin_;}
	void              SetInitTimeStamp(long time)	{InitTimeStamp_ = time;}
	long              GetInitTimeStamp()			{return InitTimeStamp_;}
	void			  SetFileHandle(int fHdl)		{fileHandle_ = fHdl;}
	int 			  GetFileHandle()				{return fileHandle_;}
	long              GetLastForwardTime();
	void              SetLastForwardTime(long time);
	char              GetPreviousRebootReason()					{return reboot_reason_;}
	void              SetPreviousRebootReason(char reboot_reason)		{reboot_reason_ = reboot_reason;}
		
private:
	SsfMngr();
	int               updateAMSForwardTime();
	int               updateConnectionWin();
	int               openNew();
	int               openExisting();
	void			  setDoForward();
	int				  prepareOpenFile(); 	
	long              getCardId();
	void              checkFileState();
	void              freeMemory();
	void              printFile(int fileHandle);
			    
	int               fileHandle_;
	long              fileName_;
	unsigned long	  startConnWin_; // may be forwardTime_ ??
	SsfAdapter*       adapter_;
	PersistData       persistency_;
	long			  InitTimeStamp_;
	unsigned char     Initsys_;
	int  	  		  SsfCallbackHandle_;
	char              reboot_reason_;
};


#endif
