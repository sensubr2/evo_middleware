#ifndef CONFIG_H_
#define CONFIG_H_

#include <framework/inc/notifier.h>
#include <ssfmngr/inc/ssfAdapter.h>
#include "configParams.h"
#include "amsDebug.h"

class SsfMngr;

#define CLIENT_ID		1
#define FS_CLIENT_ID	3
#define MAX_DISPLAY		5	
#define PROCESS_TIME	2
#define INVALID_NP		0xFFFF

#define NP_BUFF_LEN		40
#define FS_CLIENT_ID	3

#define AMS_NP_START_RANGE          0x8100
#define AMS_NP_END_RANGE			0x8106

#ifndef DISK_REPORT_TIME_INTERVAL
#define DISK_REPORT_TIME_INTERVAL false
#endif
#define	SEC_PER_HR	(60*60)  
#define	HDD_DIAG_REPORT_WINDOW_TIME  (24*SEC_PER_HR) //Reporting only once in a day
#define GIGABYTES_IN_KB (1024*1024)

class Config : public Notifier 
{
public:
	
	static Config* GetInstance();
	short          Init();
	void           UpdateCallbackWin(unsigned char* CallbackWinProp);
	static void    npCallback(int n, NP_ITEM_ACTION *nt);
	unsigned short GetNP(unsigned short name);
	void		   UpdateNp(const char *des);
	
	//Get private var. values
	bool	 		IsAmsForwardParams()		{return amsForwardParams_;}
	bool	 		IsAmsIntervalMethod()		{return amsIntervalMethod_;}
	unsigned short	GetPanelId()				{return panelId_;}
	unsigned short	GetMinDuration()			{return liveMinDuration_;}
	unsigned short	GetSpeedMinDuration()		{return speedMinDuration_;}
	unsigned short	GetPlayMinDuration()		{return playMinDuration_;}
	unsigned short	GetEventClass()				{return eventClass_;}
	unsigned short	GetMaxFileSize()			{return maxFileSize_;}
	unsigned short	GetThresholdSize()			{return thresholdSize_;}
	unsigned short	GetMaxFilesNum()			{return maxFilesNum_;}
	unsigned short	OnceCalbackPerPeriod()		{return onceCallback_;}
	unsigned short	SendEmptyFile()				{return sendEmptyFile_;}
	unsigned short	GetFillFileToMaxSize()		{return fillFileToMaxSize_;}
	unsigned short	GetSignalLossMinDuration()	{return signalLossDuration_;}
	unsigned short  GetTimerInterval()			{return timerInterval_;}
	unsigned short  GetSafetyValue()			{return safetyValue_;}
	unsigned long   GetForwardRecurrence()      {return forwardRecurrence_;}
	unsigned long   GetForwardStartTime()       {return forwardStartTime_;}	
	unsigned long   GetNetworkQuotaFreeSpace()      {return networkQuotaFreeSpace_;}
	unsigned long   GetUserQuotaFreeSpace()      {return userQuotaFreeSpace_;}
	bool			IsDtuneIncluded()			{return isDtune_;}
	bool            OneThresholdCallback()		{return oneThresholdCallBack_;}

	//returns value in seconds
	unsigned short	 GetRecordMinDuration()		{return recordMinDuration_;}

	//Set function are called only by UnitTest
	void    SetPanelId   (unsigned short panel)         {panelId_ = panel;} 
	void    SetEventClass(unsigned short eventClass)    {eventClass_ = eventClass;} 
	void	SetMaxFileSize(unsigned short size)			{maxFileSize_ = size;}
	void	SetThresholdSize(unsigned short size)		{thresholdSize_ = size;}
	void	SetFillFileToMaxSize(unsigned short	flag)	{fillFileToMaxSize_ = flag;}
	void	SetOnceCallback(unsigned short	flag)		{onceCallback_ = flag;}
	void	SetAmsForwardParams(bool b)					{amsForwardParams_ = b;}
	void    SetForwardRecurrence(unsigned long rec)     {forwardRecurrence_ = rec;}
	void    SetNetworkQuotaFreeSpace(unsigned long free_space)     {networkQuotaFreeSpace_ = free_space;}
	void    SetUserQuotaFreeSpace(unsigned long free_space)     {userQuotaFreeSpace_ = free_space;}
							
private:
	Config();
	void		        printNP();
	bool				IsEventClassEqual(const unsigned short ec1, const unsigned short ec2)
						{
							if(ec1==ec2)return true;
							else if((0==ec1)&&(DEFAULT_EVENT_CLASS==ec2))return true;
							else if((0==ec2)&&(DEFAULT_EVENT_CLASS==ec1))return true;
							return false;
						};
	void				updateConfigurationNP(char *npBuf);
	void                updateTestNP(char *npBuf);
	bool 				updateForwardNP(char *npBuf);
	unsigned short		panelId_;
	unsigned short		liveMinDuration_;
	unsigned short		playMinDuration_;
	unsigned short		speedMinDuration_;
	unsigned short		eventClass_;
	unsigned short		maxFileSize_;
	unsigned short		thresholdSize_;
	unsigned short		onceCallback_;
	unsigned short		sendEmptyFile_;
	unsigned short		fillFileToMaxSize_;
	unsigned short      maxFilesNum_;
	bool				amsForwardParams_;
	bool				amsIntervalMethod_;
	unsigned short      signalLossDuration_;
	unsigned short      recordMinDuration_;
	unsigned short      safetyValue_;
	unsigned short      timerInterval_;
	unsigned long       forwardRecurrence_;
	unsigned long 		networkQuotaFreeSpace_;
	unsigned long 		userQuotaFreeSpace_;
	unsigned long       forwardStartTime_;
	bool				isDtune_;
	unsigned char       NPlen_;
	bool				oneThresholdCallBack_;
	SsfAdapter          *ssf_;
};


#endif
