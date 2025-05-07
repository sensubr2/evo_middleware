#ifndef SSF_MANAGER_H
#define SSF_MANAGER_H


#include "ssftypes.h"
#include <framework/inc/notifier.h>
#include <ssfmngr/inc/PersistData.h>


class HeaderCompactor;


const unsigned short HEADER_SIZE_OFFSET = 12;

typedef enum{
    PARTIAL_RECORD,
	FULL_RECORD 
} RecordFormat; 

class SsfMngr : public Notifier{
public:
	static SsfMngr*   GetInstance();
	void			  Init();	
	int               Open();
	void              Write(short recLen, char *recBuff, bool checkState);
	void              Close(bool openNew = true, unsigned short mode = SSF_CLOSE, bool write_eof = true);
	void              Forward();
	void    		  InitFiles();
	void              WriteSize();
	void              ForwardArrived(const char *des);
/* Ghost file. CQ075540: AMS daily callback does not work */
	void              CloseSsfSession(const char *des);
	int		    	  OpenGhost();
	int			      CloseGhost();
/* END_of Ghost file */
	long			  GetPreviousFileName(long fileName);
	long              GetOldestFile(long fileName);
	long              GetNewFileName(long name);
	int               IsFileOpen();
	void              SetInitTimeStamp(long time) {InitTimeStamp_ = time;}
	long              GetInitTimeStamp()          {return InitTimeStamp_;}
	void			  SetFileHandle(int fHdl){fileHandle_ = fHdl;}
	long              isDuringConnectionWindows();
	static unsigned short	forwardCallback(int handle, int session_state,
											unsigned char *desc, int desc_length);
private:
	SsfMngr();
	int               openNew();
	int               openExisting();
	void			  setDoForwad();
	int				  prepareOpenFile(); 	
	long              getCardId();
	void              checkFileState();
	void              freeMemory();
	void              printFile(int fileHandle);
			    
	int               fileHandle_;
	long              fileName_;
/* Ghost file. CQ075540: AMS daily callback does not work */
	int               ghostFileHandle_;
	long              ghostFileName_;
/* END_of Ghost file */
	SsfAdapter*       adapter_;
	PersistData       persistency_;
	long			  InitTimeStamp_;
	unsigned char     Initsys_;
	int  	  		  SsfCallbackHandle_;
        bool              inThresholdSession_;
	long              lastThresholdForward_;
};


#endif
