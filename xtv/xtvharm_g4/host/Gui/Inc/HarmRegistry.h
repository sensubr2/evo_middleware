// HarmRegistry.h: interface for the CHarmRegistry class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_HARMREGISTRY_H__50EC987F_410B_4498_BB5D_6157A2EC31F6__INCLUDED_)
#define AFX_HARMREGISTRY_H__50EC987F_410B_4498_BB5D_6157A2EC31F6__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define MAX_FILE_NAME 256

#include <regkey.h> /* include needed for the CRegKey class */


/* static clase, never will be instanced */
class CHarmRegistry  
{
public:
	typedef enum _HarmRegistryKeys{
		HARM_KEY_RASP_FILE_NAME,
		HARM_KEY_PLAY_FILE_NAME,
		HARM_KEY_RECORD_FILE_NAME,
		HARM_KEY_RASP_STREAM_FILE_NAME,
		HARM_KEY_RECORD_INTO_FILE_NAME,
		HARM_KEY_DES_INIT,
		HARM_KEY_COMPORT_PORT,
		HARM_KEY_COMPORT_IP,
		HARM_KEY_FILE_TRANSFER_PIPE,
		HARM_KEY_FILE_TRANSFER_DRIVE_NUM,
		HARM_KEY_DES_ENCRYPTION_BLOCK_SIZE,
		HARM_KEY_FILE_TRANSF_DONT_SWAP_ENDIANS,
		HARM_KEY_FILE_TRANSFER_IP,
		HARM_KEY_PCMPEGFILE_PATH,
		HARM_KEY_SS_READ_KEY,
		HARM_KEY_SS_WRITE_KEY,
		HARM_KEY_SS_BASE_KEY,
		HARM_KEY_COM_PORT_DELAY,
		HARM_KEY_LAST,
	} HarmRegistryKey;
	
	CHarmRegistry();
	virtual ~CHarmRegistry();
	/* strings will allways be saved in UPPER case */
	static int GetValues(HarmRegistryKey key, CString *values[]);
	static void SetValue(HarmRegistryKey key, CString value);
	static void SetValue(HarmRegistryKey key, CString value, BOOL bUnique);
	static int GetValue(HarmRegistryKey key, CString &value, const CString sDefault="");
	static void Reset();
protected:
	static void Init();
private:
	static BOOL m_isInitialized;
	static CString m_KeysNames[HARM_KEY_LAST];
	static CString m_Branch;
	static CRegKey m_RegKeyObject;
};

#endif // !defined(AFX_HARMREGISTRY_H__50EC987F_410B_4498_BB5D_6157A2EC31F6__INCLUDED_)
