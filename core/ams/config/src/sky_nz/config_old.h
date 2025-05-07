#ifndef CONFIG_H_
#define CONFIG_H_

#include <framework/inc/notifier.h>
#include <ssfmngr/inc/ssfAdapter.h>
#include "configParams.h"

class SsfMngr;

#define CLIENT_ID        1
#define MAX_DISPLAY		 5	
#define PROCESS_TIME     2
#define INVALID_NP       0xFFFF

class Config : public Notifier 
{
public:
	static Config* GetInstance();
	short          Init();
	
	//Get private var. values
	unsigned short   GetPanelId();
	unsigned short   GetMinDuration();
	unsigned short   GetSpeedMinDuration();
	unsigned short   GetPlayMinDuration();
	unsigned short   GetEventClass();
	unsigned short   OnceCalbackPerPeriod()     {return onceCallback_;}
	unsigned short   NoSendEmptyFile()		    {return noSendEmptyFile_;}
	unsigned short	 GetMaxFileSize()		    {return maxFileSize_;}
	unsigned short	 GetThresholdSize()		    {return thresholdSize_;}
	unsigned short	 GetFillFileToMaxSize()  	{return fillFileToMaxSize_;}
	short		     GetSignalLossMinDuration() {return DEFAULT_SIGNAL_LOSS_DURATION;}

	//Set function are called only by UnitTest
	void    SetPanelId   (unsigned short panel)         {panelId_ = panel;} 
	void    SetEventClass(unsigned short eventClass)    {eventClass_ = eventClass;} 
	void	SetMaxFileSize(unsigned short size)			{maxFileSize_ = size;}
	void	SetThresholdSize(unsigned short size)		{thresholdSize_ = size;}
	void	SetFillFileToMaxSize(unsigned short	flag)	{fillFileToMaxSize_ = flag;}
	void	SetOnceCallback(unsigned short	flag)		{onceCallback_ = flag;}

	
	void           UpdateCallbackWin(unsigned char* CallbackWinProp);
	static void    npCallback(int n, NP_ITEM_ACTION *nt);
	unsigned short GetNP(unsigned short name);
	void		   UpdateNp(const char *des);
					
private:
	Config();
	void		        printNP();
    unsigned short		panelId_;
	unsigned short		minDuration_;
	unsigned short		playMinDuration_;
	unsigned short		speedMinDuration_;
	unsigned short		eventClass_;
	unsigned short		onceCallback_;
	unsigned short		noSendEmptyFile_;
	unsigned short		maxFileSize_;
	unsigned short		thresholdSize_;
	unsigned short		fillFileToMaxSize_;

	SsfAdapter          *ssf_;
};


#endif
