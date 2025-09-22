// KeepPaneInfo.cpp: implementation of the CKeepPaneInfo class.
//
//////////////////////////////////////////////////////////////////////

#include "harmonizer.h"
#include "KeepPaneInfo.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif


//////////////////////////////////////////////////////////////////////
// TUNER_SETTINGS class
//////////////////////////////////////////////////////////////////////

IMPLEMENT_SERIAL( TUNER_SETTINGS, CObject, VERSIONABLE_SCHEMA | 2 );

void TUNER_SETTINGS::Serialize(CArchive &ar)
{
	if (ar.IsLoading())
	{
	//	ar.Read(&DATA, sizeof(DATA));
		ar.Read(&mTabInfo,sizeof(TAB_INFO)) ;
	}
	else
	{
	//	ar.Write(&DATA, sizeof(DATA));
		ar.Write(&mTabInfo,sizeof(TAB_INFO)) ;
	}
}



/* Set Record info */
int TUNER_SETTINGS::SetRecInfo_AudioPids   (unsigned int index,unsigned int pid)
{
	if (index>=PIDS_MAX)
		return 0;
	
	this->mTabInfo.recordInfo.audioPids[index] = pid;
	return 1;
}

int TUNER_SETTINGS::SetRecInfo_AudioECMPids(unsigned int index,unsigned int pid)
{
	if (index>=PIDS_MAX)
		return 0;
	
	this->mTabInfo.recordInfo.audioEcmPids[index] = pid;
	return 1;
}

int TUNER_SETTINGS::SetRecInfo_VideoPids   (unsigned int index,unsigned int pid)
{
	if (index>=PIDS_MAX)
		return 0;
	this->mTabInfo.recordInfo.videoPids[index] = pid;
	return 1;
}

int TUNER_SETTINGS::SetRecInfo_VideoECMPids(unsigned int index,unsigned int pid)
{
	if (index>=PIDS_MAX)
		return 0;
	
	this->mTabInfo.recordInfo.videoEcmPids[index] = pid;
	return 1;
}

int TUNER_SETTINGS::SetRecInfo_PCRPid      (unsigned int pid)
{
	this->mTabInfo.recordInfo.PCR = pid;
	return 1;
}

int TUNER_SETTINGS::SetRecInfo_FileName(const char* fileName,int length)
{
	if (length>MAX_FNAME_LEN)
		return 0;

	if (fileName == NULL)
		return 0;

	memcpy(this->mTabInfo.recordInfo.recFileName,fileName,length+1);
	return 1;
}

int TUNER_SETTINGS::SetRecInfo_IsAppend(BOOL isAppend)
{
	this->mTabInfo.recordInfo.isRecordAppend = isAppend;
	return 1;
}

int TUNER_SETTINGS::SetRecInfo_IsScrambled(BOOL IsScrambled)
{
	this->mTabInfo.recordInfo.scrambleFlag = IsScrambled;
	return 1;
}


/* Get Record Info */
int TUNER_SETTINGS::GetRecInfo_AudioPids   (unsigned int index)
{
	if (index>=PIDS_MAX)
		return -1;
	return this->mTabInfo.recordInfo.audioPids[index];
}

int TUNER_SETTINGS::GetRecInfo_AudioECMPids(unsigned int index)
{
	if (index>=PIDS_MAX)
		return -1;
	return this->mTabInfo.recordInfo.audioEcmPids[index];
}

int TUNER_SETTINGS::GetRecInfo_VideoPids   (unsigned int index)
{
	if (index>=PIDS_MAX)
		return -1;

	return this->mTabInfo.recordInfo.videoPids[index];
}

int TUNER_SETTINGS::GetRecInfo_VideoECMPids(unsigned int index)
{
	if (index>=PIDS_MAX)
		return -1;

	return this->mTabInfo.recordInfo.videoEcmPids[index];
}

int TUNER_SETTINGS::GetRecInfo_PCRPid      (void)
{
	return this->mTabInfo.recordInfo.PCR;
}

int TUNER_SETTINGS::GetRecInfo_FileName(char* fileName, int maxLength)
{
	if (fileName == NULL)
		return 0;

	memcpy(fileName,this->mTabInfo.recordInfo.recFileName,maxLength);
	return 1;
}

BOOL TUNER_SETTINGS::GetRecInfo_IsAppend(void)
{
	return this->mTabInfo.recordInfo.isRecordAppend;
}

BOOL TUNER_SETTINGS::GetRecInfo_IsScrambled(void)
{
	return this->mTabInfo.recordInfo.scrambleFlag;
}


	/* Set Play Info */

int TUNER_SETTINGS::SetPlayInfo_FileName(const char* fileName,int length)
{
	if (length>MAX_FNAME_LEN)
		return 0;

	if (fileName == NULL)
		return 0;

	memcpy(this->mTabInfo.playInfo.playbackFile,fileName,length+1);
	return 1;
}

int TUNER_SETTINGS::SetPlayInfo_VideoPid	(unsigned int pid)
{
	this->mTabInfo.playInfo.videoPid = pid;
	return 1;
}

int TUNER_SETTINGS::SetPlayInfo_VideoECMPid(unsigned int pid)
{
	this->mTabInfo.playInfo.videoEcmPid = pid;
	return 1;
}

int TUNER_SETTINGS::SetPlayInfo_AudioPid(unsigned int pid)
{
	this->mTabInfo.playInfo.audioPid = pid;
	return 1;
}


int TUNER_SETTINGS::SetPlayInfo_AudioECMPid(unsigned int pid)
{
	this->mTabInfo.playInfo.audioEcmPid = pid;
	return 1;
}

int TUNER_SETTINGS::SetPlayInfo_EMMPid(unsigned int pid)
{
	this->mTabInfo.playInfo.EMMPid = pid;
	return 1;
}

int TUNER_SETTINGS::SetPlayInfo_EMMXconn(unsigned int xcon)
{
	this->mTabInfo.playInfo.EMMXcon = xcon;
	return 1;
}

int TUNER_SETTINGS::SetPlayInfo_PCRPid		(unsigned int pid)
{
	this->mTabInfo.playInfo.PCR = pid;
	return 1;
}

int TUNER_SETTINGS::SetPlayInfo_SeekMode(unsigned int seekMode)
{
	this->mTabInfo.playInfo.seekMode = seekMode;
	return 1;
}

int TUNER_SETTINGS::SetPlayInfo_Speed(DWORD speed)
{
	this->mTabInfo.playInfo.speed = speed;
	return 1;
}

int TUNER_SETTINGS::SetPlayInfo_Position(XLONG Position)
{
	this->mTabInfo.playInfo.position = Position;
	return 1;
}

int TUNER_SETTINGS::SetPlayInfo_IsLive (BOOL IsLive)
{
	this->mTabInfo.playInfo.isLive = IsLive;
	return 1;
}

int TUNER_SETTINGS::SetPlayInfo_IsScrambled (BOOL IsScrambled)
{
	this->mTabInfo.playInfo.scrambleFlag = IsScrambled;
	return 1;
}

int TUNER_SETTINGS::SetPlayInfo_IsEMMEnabled(BOOL IsEMMEnabled)
{
	this->mTabInfo.playInfo.EmmEnabled = IsEMMEnabled;
	return 1;
}


/* Get Play Info */
int TUNER_SETTINGS::GetPlayInfo_FileName(char* fileName, int maxLength)
{
	if (fileName == NULL)
		return 0;

	memcpy(fileName,this->mTabInfo.playInfo.playbackFile,maxLength);
	return 1;
}

unsigned int TUNER_SETTINGS::GetPlayInfo_VideoPid(void)
{
	return this->mTabInfo.playInfo.videoPid;
}

unsigned int TUNER_SETTINGS::GetPlayInfo_VideoECMPid(void)
{
	return this->mTabInfo.playInfo.videoEcmPid;
}

unsigned int TUNER_SETTINGS::GetPlayInfo_AudioPid(void)
{
	return this->mTabInfo.playInfo.audioPid;
}

unsigned int TUNER_SETTINGS::GetPlayInfo_AudioECMPid(void)
{
	return this->mTabInfo.playInfo.audioEcmPid;
}

unsigned int TUNER_SETTINGS::GetPlayInfo_EMMPid(void)
{
	return this->mTabInfo.playInfo.EMMPid;
}

unsigned int TUNER_SETTINGS::GetPlayInfo_EMMXconn(void)
{
	return this->mTabInfo.playInfo.EMMXcon;
}

unsigned int TUNER_SETTINGS::GetPlayInfo_PCRPid(void)
{
	return this->mTabInfo.playInfo.PCR;
}

unsigned int TUNER_SETTINGS::GetPlayInfo_SeekMode(void)
{
	return this->mTabInfo.playInfo.seekMode;
}

DWORD TUNER_SETTINGS::GetPlayInfo_Speed(void)
{
	return this->mTabInfo.playInfo.speed;
}

XLONG TUNER_SETTINGS::GetPlayInfo_Position(void)
{
	return this->mTabInfo.playInfo.position;
}

BOOL TUNER_SETTINGS::GetPlayInfo_IsLive(void)
{
	return this->mTabInfo.playInfo.isLive;
}

BOOL TUNER_SETTINGS::GetPlayInfo_IsScrambled(void)
{
	return this->mTabInfo.playInfo.scrambleFlag;
}

BOOL TUNER_SETTINGS::GetPlayInfo_IsEMMEnabled(void)
{
	return this->mTabInfo.playInfo.EmmEnabled;
}




/* Set Rasp Info */ 
int TUNER_SETTINGS::SetRaspInfo_EventsMask  (unsigned int index, F_RASP_EV_MASK bitMask)
{
	if (index>=PIDS_MAX)
		return 0;

	this->mTabInfo.raspInfo.events[index] = bitMask;
	return 1;
}
int TUNER_SETTINGS::SetRaspInfo_PayloadsMask(unsigned int index, F_RASP_EV_MASK bitMask)
{
	
	if (index>=PIDS_MAX)
		return 0;

	this->mTabInfo.raspInfo.payloads[index] = bitMask;
	return 1;
}

int TUNER_SETTINGS::SetRaspInfo_RecPids     (unsigned int index, unsigned int pid)
{
	if (index>=PIDS_MAX)
		return 0;

	this->mTabInfo.raspInfo.Pids[index] = pid;
	return 1;
}

int TUNER_SETTINGS::SetRaspInfo_PrintToLog(BOOL enable)
{
	this->mTabInfo.raspInfo.printToLog = enable;
	return 1;
}

int TUNER_SETTINGS::SetRaspInfo_PrintTicks(BOOL enable)
{
	this->mTabInfo.raspInfo.printTicks = enable;
	return 1;
}

int TUNER_SETTINGS::SetRaspInfo_StopAtLast(BOOL enable)
{
	this->mTabInfo.raspInfo.stopAtLast = enable;
	return 1;
}

int TUNER_SETTINGS::SetRaspInfo_Simulate(BOOL enable)
{
	this->mTabInfo.raspInfo.simulate = enable;
	return 1;
}

int TUNER_SETTINGS::SetRaspInfo_SimFileName(const char* fileName,int length)
{
	if (length>MAX_FNAME_LEN)
		return 0;

	if (fileName == NULL)
		return 0;


	memcpy(this->mTabInfo.raspInfo.simFile,fileName,length+1);
	return 1;
}

// Alex:sets a new path name, where output RASP results in STB
// returns 0 on error, 1 on success.
int TUNER_SETTINGS::SetRaspInfo_targetResultsDir(const char* pathName,int length)
{
	if (length>MAX_F2P_NAME_LEN)
		return 0;

	if (pathName == NULL)
		return 0;


	memcpy(this->mTabInfo.raspInfo.targetResultsDir,pathName,length+1);
	this->mTabInfo.raspInfo.targetResultsDir[length]='\0';
	return 1;
}

/* Get Rasp Info */ 
F_RASP_EV_MASK TUNER_SETTINGS::GetRaspInfo_EventsMask  (unsigned int index)
{
	if (index>=PIDS_MAX)
		return 0;

	return this->mTabInfo.raspInfo.events[index];
}

F_RASP_EV_MASK TUNER_SETTINGS::GetRaspInfo_PayloadsMask(unsigned int index)
{
	if (index>=PIDS_MAX)
		return 0;

	return this->mTabInfo.raspInfo.payloads[index];
}

unsigned int TUNER_SETTINGS::GetRaspInfo_RecPids     (unsigned int index)
{
	if (index>=PIDS_MAX)
		return 0;

	return this->mTabInfo.raspInfo.Pids[index];
}

BOOL TUNER_SETTINGS::GetRaspInfo_PrintToLog(void)
{
	return this->mTabInfo.raspInfo.printToLog;
}

BOOL TUNER_SETTINGS::GetRaspInfo_PrintTicks(void)
{
	return this->mTabInfo.raspInfo.printTicks;
}

BOOL TUNER_SETTINGS::GetRaspInfo_StopAtLast(void)
{
	return this->mTabInfo.raspInfo.stopAtLast;
}

BOOL TUNER_SETTINGS::GetRaspInfo_Simulate(void)
{
	return this->mTabInfo.raspInfo.simulate;
}

int TUNER_SETTINGS::GetRaspInfo_SimFileName(char* fileName, int maxLength)
{
	if (fileName == NULL)
		return 0;

	memcpy(fileName,this->mTabInfo.raspInfo.simFile,maxLength);
	return 1;
}

// Alex: gets the path name, where output RASP results in STB
// returns 0 on error, 1 on success.
int TUNER_SETTINGS::GetRaspInfo_targetResultsDir(char* pathName, int maxLength)
{
	if (pathName == NULL)
		return 0;

	memcpy(pathName,this->mTabInfo.raspInfo.targetResultsDir,maxLength);
	pathName[maxLength]='\0';
	return 1;
}


	/* Set XConnection Settings Info */

int TUNER_SETTINGS::SetXConnInfo_XConn  (unsigned int xConnId)
{
	this->mTabInfo.xconSettingsInfo.xCon = xConnId;
	return 1;
}

int TUNER_SETTINGS::SetXConnInfo_Tuner  (unsigned int tunerId)
{
	this->mTabInfo.xconSettingsInfo.tuner = tunerId;
	return 1;
}

int TUNER_SETTINGS::SetXConnInfo_Demux  (unsigned int DemuxId)
{
	this->mTabInfo.xconSettingsInfo.demux = DemuxId;
	return 1;
}

int TUNER_SETTINGS::SetXConnInfo_Decoder(unsigned int DecoderId)
{
	this->mTabInfo.xconSettingsInfo.decoder = DecoderId;
	return 1;
}

int TUNER_SETTINGS::SetXConnInfo_StreamConfig(const XL_STREAM_CONFIG *pStreamConfig)
{
	if (pStreamConfig == NULL)
		return 0;

	memcpy(&(this->mTabInfo.xconSettingsInfo.streamConfig), pStreamConfig, sizeof(XL_STREAM_CONFIG));
	return 1;
}



int TUNER_SETTINGS::SetXConnInfo_SS_type(CAESSettings::AES_TYPES  ssType)
{
	mTabInfo.xconSettingsInfo.ssConfig.ssType = ssType;
	return 1;
}

int TUNER_SETTINGS::SetXConnInfo_SS_Enable  (BOOL Enable)
{
	mTabInfo.xconSettingsInfo.ssConfig.isEnable = Enable;
	return 1;
}

int TUNER_SETTINGS::SetXConnInfo_SS_BaseKey (const char *key, int length)
{
	if (length>MAX_SS_KEY_LENGTH)
		length = MAX_SS_KEY_LENGTH;

	memcpy(mTabInfo.xconSettingsInfo.ssConfig.baseKey,key,length);
	return 1;
}

int TUNER_SETTINGS::SetXConnInfo_SS_ReadKey (const char *key, int length)
{
	if (length>MAX_SS_KEY_LENGTH)
		length = MAX_SS_KEY_LENGTH;

	memcpy(mTabInfo.xconSettingsInfo.ssConfig.readKey,key,length);
	return 1;
}

int TUNER_SETTINGS::SetXConnInfo_SS_WriteKey(const char *key, int length)
{
	if (length>MAX_SS_KEY_LENGTH)
		length = MAX_SS_KEY_LENGTH;

	memcpy(mTabInfo.xconSettingsInfo.ssConfig.writeKey,key,length);
	return 1;
}





/* Get XConnection Settings Info */

unsigned int TUNER_SETTINGS::GetXConnInfo_XConn  (void)
{
	return this->mTabInfo.xconSettingsInfo.xCon;
}

unsigned int TUNER_SETTINGS::GetXConnInfo_Tuner  (void)
{
	return this->mTabInfo.xconSettingsInfo.tuner;
}

unsigned int TUNER_SETTINGS::GetXConnInfo_Demux  (void)
{
	return this->mTabInfo.xconSettingsInfo.demux;
}

unsigned int TUNER_SETTINGS::GetXConnInfo_Decoder(void)
{
	return this->mTabInfo.xconSettingsInfo.decoder;
}

int TUNER_SETTINGS::GetXConnInfo_StreamConfig(XL_STREAM_CONFIG *pStreamConfig)
{
	if (pStreamConfig == NULL)
		return 0;

	memcpy(pStreamConfig,&(this->mTabInfo.xconSettingsInfo.streamConfig), sizeof(XL_STREAM_CONFIG));

	return 1;
}






CAESSettings::AES_TYPES TUNER_SETTINGS::GetXConnInfo_SS_type()
{
	return mTabInfo.xconSettingsInfo.ssConfig.ssType;
}

BOOL TUNER_SETTINGS::GetXConnInfo_SS_Enable ()
{
	return mTabInfo.xconSettingsInfo.ssConfig.isEnable;
}

int TUNER_SETTINGS::GetXConnInfo_SS_BaseKey (char *key, int maxLength)
{
	if (maxLength>MAX_SS_KEY_LENGTH)
		maxLength = MAX_SS_KEY_LENGTH;

	memcpy(key,mTabInfo.xconSettingsInfo.ssConfig.baseKey,maxLength);
	return 1;
}

int TUNER_SETTINGS::GetXConnInfo_SS_ReadKey (char *key, int maxLength)
{
	if (maxLength>MAX_SS_KEY_LENGTH)
		maxLength = MAX_SS_KEY_LENGTH;

	memcpy(key,mTabInfo.xconSettingsInfo.ssConfig.readKey,maxLength);
	return 1;
}

int TUNER_SETTINGS::GetXConnInfo_SS_WriteKey(char *key, int maxLength)
{
	if (maxLength>MAX_SS_KEY_LENGTH)
		maxLength = MAX_SS_KEY_LENGTH;

	memcpy(key,mTabInfo.xconSettingsInfo.ssConfig.writeKey,maxLength);
	return 1;
}





//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CKeepPaneInfo::settingsMap	CKeepPaneInfo::tunerSettings;

CKeepPaneInfo::CKeepPaneInfo()
{

}

CKeepPaneInfo::~CKeepPaneInfo()
{
	CString key;
	CKeepPaneInfo::settingsMap::iterator i = tunerSettings.begin();
	while(i != tunerSettings.end())
	{
		if (i->second != NULL)
		delete i->second;
	}
}
	
//TUNER_SETTINGS* CKeepPaneInfo::GetTunerSettings(CString tuner)
//{
//	CString str;
//	TUNER_SETTINGS *ts = tunerSettings[tuner];
//	if (ts==NULL)
//	{
//		long t = atoi(tuner.Right(4));
//		str.Format("T%04d",t);
//		if (str != tuner)
//		{
//			ts = new TUNER_SETTINGS(-1,tuner);
//		}
//		else
//		{
//			ts = new TUNER_SETTINGS(t);
//		}
//		tunerSettings[tuner] = ts;
//	}
//	return ts;
//}
//
//TUNER_SETTINGS* CKeepPaneInfo::GetTunerSettings(unsigned tuner)
//{
//	CString str;
//	if (tuner >= 0) /* tuner == -1 => the key is playback file */
//	{
//		str.Format("T%04d",tuner);
//		return GetTunerSettings(str);
//	}
//	else
//	{
//		return NULL;
//	}
//}
//
//void CKeepPaneInfo::SetTunerSettings(unsigned tuner, TUNER_SETTINGS *settings)
//{
//	CString str;
//	if (tuner >= 0) /* tuner == -1 => the key is playback file */
//	{
//		str.Format("T%04d",tuner);
//	}
//	else
//	{
//		str = settings->GetPlayInfo()->playbackFile;
//	}
//	SetTunerSettings(str, settings);
//}
//
//void CKeepPaneInfo::SetTunerSettings(CString tuner, TUNER_SETTINGS *settings)
//{
//	tunerSettings[tuner] = settings;
//}

void CKeepPaneInfo::SetXConSettings(unsigned xcon, TUNER_SETTINGS *settings)
{
	if (tunerSettings[xcon] != NULL)
		delete tunerSettings[xcon];

	tunerSettings[xcon] = settings;
}

TUNER_SETTINGS* CKeepPaneInfo::GetXConSettings(unsigned xcon)
{
	CString str;
	TUNER_SETTINGS *ts = tunerSettings[xcon];
	if (ts==NULL)
	{
		ts = new TUNER_SETTINGS(xcon);
		tunerSettings[xcon] = ts;
	}
	return ts;
}

void CKeepPaneInfo::Serialize(CArchive &ar)
{
	unsigned count;
	if (ar.IsLoading())
	{
		/* loading tuners' settings from an archive */
		ar >> count;
		for (int i = 0; i < count; i++)
		{
			TUNER_SETTINGS *ts = new TUNER_SETTINGS;
			ts->Serialize(ar);
			SetXConSettings(ts->GetXConnInfo_XConn(), ts);
		}
	}
	else
	{
		/* storing tuners' settings to an archive */
		count = tunerSettings.size();
		ar << count;
		CKeepPaneInfo::settingsMap::iterator i = tunerSettings.begin();
		while(i != tunerSettings.end())
		{
			i->second->Serialize(ar);
			i++;
		}
	}
}




