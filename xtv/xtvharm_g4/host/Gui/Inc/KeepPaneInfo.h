// KeepPaneInfo.h: interface for the CKeepPaneInfo class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_KEEPPANEINFO_H__AC7416F9_9EFD_46B7_9132_892F2941ACED__INCLUDED_)
#define AFX_KEEPPANEINFO_H__AC7416F9_9EFD_46B7_9132_892F2941ACED__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "StdAfx.h"
#include <afxtempl.h>
#include <map>
#include "aessettings.h"

#define MAX_FNAME_LEN 256
#define MAX_F2P_NAME_LEN (63)
#define PIDS_MAX 40 /* maximum amount of pids in a list, should be enough */
//#define CXCON_MAX 30 /*this should be enough for all */
#define MAX_SS_KEY_LENGTH  MAX_KEY_LENGTH

class TUNER_SETTINGS : public CObject
{

typedef struct __record_tab
{
	BOOL isRecordAppend;
	char recFileName[MAX_FNAME_LEN+1]; // record file name
	unsigned int videoEcmPids[PIDS_MAX];  /* audio pids */
	unsigned int audioEcmPids[PIDS_MAX];  /* video pids */
	unsigned int videoPids[PIDS_MAX];  /* audio pids */
	unsigned int audioPids[PIDS_MAX];  /* video pids */
	unsigned int PCR; /* PCR */
	BOOL scrambleFlag; /* isScrambled */
} RECORD_TAB_INFO;

typedef struct __play_tab
{
	int isLive; /* 1 = live; 0 = record; int for use with radio buttons */
	char playbackFile[MAX_FNAME_LEN+1]; /* playing file */
	unsigned int videoEcmPid;  /* audio pids */
	unsigned int audioEcmPid;  /* video pids */
	unsigned int videoPid;  /* audio pids */
	unsigned int audioPid;  /* video pids */
	unsigned int EMMPid; /* pid for the emm */
	unsigned int EMMXcon; /* xcon for the emm */
	unsigned int PCR; /* PCR */
	unsigned int seekMode;
	DWORD speed;
	XLONG position;
/* del */	XLONG decoder; 
	BOOL EmmEnabled;
	BOOL scrambleFlag; /* isScrambled */

} PLAY_TAB_INFO;

typedef struct __rasp_tab
{
	F_RASP_EV_MASK events[PIDS_MAX]; // bitmask
	F_RASP_EV_MASK payloads[PIDS_MAX]; // bitmask
	unsigned Pids[PIDS_MAX];  /* audio pids */
	BOOL printToLog;
	BOOL printTicks;
	BOOL stopAtLast;
	BOOL simulate;
	char simFile[MAX_FNAME_LEN+1];
	char targetResultsDir[MAX_F2P_NAME_LEN+1]; // Alex:path, where to put results of rasp in the target, ex: "A:\2_1_1_0"
} RASP_TAB_INFO;

// Secondary Scramblig Settings
typedef struct __ss_settings
{
	CAESSettings::AES_TYPES  ssType;
	BOOL isEnable;
	char baseKey[MAX_SS_KEY_LENGTH];
	char readKey[MAX_SS_KEY_LENGTH];
	char writeKey[MAX_SS_KEY_LENGTH];
} SS_SETTINGS_INFO;

typedef struct __xcon_settings
{
	unsigned int xCon;				/* xConnetion */
	int tuner;						/* tuner */
	int demux;						/* demux */
	int decoder;					/* decoder */
	XL_STREAM_CONFIG streamConfig;	/* Stream Config*/
	SS_SETTINGS_INFO ssConfig;      /* Secndary Scramblig */
	
} XCON_SETTINGS_INFO;

typedef struct __tabs_info{
	unsigned int          xCon;
	RECORD_TAB_INFO       recordInfo;
	PLAY_TAB_INFO         playInfo;
	RASP_TAB_INFO         raspInfo;
	XCON_SETTINGS_INFO    xconSettingsInfo;
} TAB_INFO;


private:
	TAB_INFO mTabInfo;
public:

	/* Set Record info */
	int SetRecInfo_AudioPids   (unsigned int index,unsigned int pid);
	int SetRecInfo_AudioECMPids(unsigned int index,unsigned int pid);
	int SetRecInfo_VideoPids   (unsigned int index,unsigned int pid);
	int SetRecInfo_VideoECMPids(unsigned int index,unsigned int pid);
	int SetRecInfo_PCRPid      (unsigned int pid);
	int SetRecInfo_FileName(const char* fileName,int length);
	int SetRecInfo_IsAppend(BOOL isAppend);
	int SetRecInfo_IsScrambled(BOOL IsScrambled);
		
	/* Get Record Info */
	int  GetRecInfo_AudioPids   (unsigned int index);
	int  GetRecInfo_AudioECMPids(unsigned int index);
	int  GetRecInfo_VideoPids   (unsigned int index);
	int  GetRecInfo_VideoECMPids(unsigned int index);
	int  GetRecInfo_PCRPid      (void);
	int  GetRecInfo_FileName    (char* fileName, int maxLength);
	BOOL GetRecInfo_IsAppend    (void);
	BOOL GetRecInfo_IsScrambled (void);

		
	/* Set Play Info */
	int SetPlayInfo_FileName(const char* fileName,int length);
	int SetPlayInfo_VideoPid	(unsigned int pid);
	int SetPlayInfo_VideoECMPid	(unsigned int pid);
	int SetPlayInfo_AudioPid	(unsigned int pid);
	int SetPlayInfo_AudioECMPid	(unsigned int pid);
	int SetPlayInfo_EMMPid		(unsigned int pid);
	int SetPlayInfo_EMMXconn	(unsigned int xcon);
	int SetPlayInfo_PCRPid		(unsigned int pid);
	int SetPlayInfo_SeekMode    (unsigned int SeekMode);
	int SetPlayInfo_Speed       (DWORD Speed);
	int SetPlayInfo_Position    (XLONG Position);
	int SetPlayInfo_IsLive      (BOOL IsLive);
	int SetPlayInfo_IsScrambled (BOOL IsScrambled);
	int SetPlayInfo_IsEMMEnabled(BOOL IsEMMEnabled);

	/* Get Play Info */
	int  GetPlayInfo_FileName    (char* fileName, int maxLength);
	unsigned int GetPlayInfo_VideoPid	(void);
	unsigned int GetPlayInfo_VideoECMPid(void);
	unsigned int GetPlayInfo_AudioPid(void);
	unsigned int GetPlayInfo_AudioECMPid(void);
	unsigned int GetPlayInfo_EMMPid		(void);
	unsigned int GetPlayInfo_EMMXconn	(void);
	unsigned int GetPlayInfo_PCRPid		(void);
	unsigned int GetPlayInfo_SeekMode	(void);
	DWORD GetPlayInfo_Speed				(void);
	XLONG GetPlayInfo_Position			(void);
	BOOL GetPlayInfo_IsLive				(void);
	BOOL GetPlayInfo_IsScrambled		(void);
	BOOL GetPlayInfo_IsEMMEnabled		(void);


	/* Set Rasp Info */ 
	int SetRaspInfo_EventsMask  (unsigned int index, F_RASP_EV_MASK bitMask);
	int SetRaspInfo_PayloadsMask(unsigned int index, F_RASP_EV_MASK bitMask);
	int SetRaspInfo_RecPids     (unsigned int index, unsigned int pid);
	int SetRaspInfo_PrintToLog(BOOL enable);
	int SetRaspInfo_PrintTicks(BOOL enable);
	int SetRaspInfo_StopAtLast(BOOL enable);
	int SetRaspInfo_Simulate(BOOL enable);
	int SetRaspInfo_SimFileName(const char* fileName,int length);
	int SetRaspInfo_targetResultsDir(const char* pathName,int length);
	
		
	/* Get Rasp Info */ 
	F_RASP_EV_MASK GetRaspInfo_EventsMask  (unsigned int index);
	F_RASP_EV_MASK GetRaspInfo_PayloadsMask(unsigned int index);
	unsigned int GetRaspInfo_RecPids     (unsigned int index);
	BOOL GetRaspInfo_PrintToLog(void);
	BOOL GetRaspInfo_PrintTicks(void);
	BOOL GetRaspInfo_StopAtLast(void);
	BOOL GetRaspInfo_Simulate(void);
	int GetRaspInfo_SimFileName(char* fileName, int maxLength);
	int GetRaspInfo_targetResultsDir(char* pathName, int maxLength);
	

	/* Set XConnection Settings Info */

	int SetXConnInfo_XConn  (unsigned int xConnId);
	int SetXConnInfo_Tuner  (unsigned int tunerId);
	int SetXConnInfo_Demux  (unsigned int DemuxId);
	int SetXConnInfo_Decoder(unsigned int DecoderId);
	int SetXConnInfo_StreamConfig(const XL_STREAM_CONFIG *pStreamConfig);
	int SetXConnInfo_SS_type(CAESSettings::AES_TYPES  ssType);
	int SetXConnInfo_SS_Enable  (BOOL Enable);
	int SetXConnInfo_SS_BaseKey (const char *key, int length);
	int SetXConnInfo_SS_ReadKey (const char *key, int length);
	int SetXConnInfo_SS_WriteKey(const char *key, int length);


	/* Get XConnection Settings Info */

	unsigned int GetXConnInfo_XConn  (void);
	unsigned int GetXConnInfo_Tuner  (void);
	unsigned int GetXConnInfo_Demux  (void);
	unsigned int GetXConnInfo_Decoder(void);
	int GetXConnInfo_StreamConfig(XL_STREAM_CONFIG *pStreamConfig);
	CAESSettings::AES_TYPES GetXConnInfo_SS_type();
	BOOL GetXConnInfo_SS_Enable ();
	int GetXConnInfo_SS_BaseKey (char *key, int maxLength);
	int GetXConnInfo_SS_ReadKey (char *key, int maxLength);
	int GetXConnInfo_SS_WriteKey(char *key, int maxLength);





	// Constractor
	TUNER_SETTINGS(long xcon = 0, CString fname = "")
	{
		// set all memory to zero.
		memset(&mTabInfo,0,sizeof(TAB_INFO));

		// initialize parameters
		mTabInfo.xconSettingsInfo.xCon =  xcon; /* key - must*/
		
		mTabInfo.raspInfo.stopAtLast = 1;

		#ifdef DVB_PLATFORM
		mTabInfo.xconSettingsInfo.streamConfig.transport = XL_TRANSPORT_MPEG2;
		#endif
		mTabInfo.playInfo.speed = 1000;
	}
	
	~TUNER_SETTINGS(){};

	DECLARE_SERIAL(TUNER_SETTINGS);

	virtual void Serialize(CArchive &ar);

} ;



class CKeepPaneInfo
{
public:

	static TUNER_SETTINGS* GetXConSettings(unsigned xcon);
	static void SetXConSettings(unsigned xcon, TUNER_SETTINGS *settings);

	static void Serialize(CArchive &ar);

private: /* static class, will not be initiated */

	typedef map<unsigned, TUNER_SETTINGS*> settingsMap;
	static settingsMap tunerSettings;

	CKeepPaneInfo();
	virtual ~CKeepPaneInfo();

};

#endif // !defined(AFX_KEEPPANEINFO_H__AC7416F9_9EFD_46B7_9132_892F2941ACED__INCLUDED_)
