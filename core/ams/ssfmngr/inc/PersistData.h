#ifndef PERSISTENCY_DATA_H
#define PERSISTENCY_DATA_H

class SsfAdapter;

class PersistData{
public:
	PersistData();
	void SaveFileName(long name);
	long ReadFileName();
	void SaveForwardTime(long forwardTime);
	void SetPersistentHandle(long hdl) {persistentHandle_ = hdl;}
	static long GetPersistentFileName(){ return PERSISTENT_FILE_NAME_; }
	long ReadLastForwardTime();


private:
   int openPersistency();
   void  readFile();
   void saveToFile();
   static long	persistFileName_;
   long			persistLastForwardTime_;
   int			persistentHandle_;
   SsfAdapter   *adapter_;
   static long  const   PERSISTENT_FILE_NAME_ = 100;

};




#endif


