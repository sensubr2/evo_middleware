// HarmRegistry.cpp: implementation of the CHarmRegistry class.
//
//////////////////////////////////////////////////////////////////////

#include "harmonizer.h"
#include "HarmRegistry.h"
#include <winerror.h>

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

#define SIZE_KEY "size"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

BOOL CHarmRegistry::m_isInitialized = FALSE;
CRegKey CHarmRegistry::m_RegKeyObject;
CString CHarmRegistry::m_Branch = "Software\\NDS\\Harmonizer\\4.0\\"SYSTEM;
CString CHarmRegistry::m_KeysNames[] = {
		"\\HKRFN",           /* HARM_KEY_RASP_FILE_NAME */
		"\\HKPFN",           /* HARM_KEY_PLAY_FILE_NAME */
		"\\HKR2FN",          /* HARM_KEY_RECORD_FILE_NAME */
		"\\HKRSFN",          /* HARM_KEY_RASP_STREAM_FILE_NAME */
		"\\HKR2IFN",         /* HARM_KEY_RECORD_INTO_FILE_NAME */
		"\\HKDI",            /* HARM_KEY_DES_INIT */
		"\\HKCP",            /* HARM_KEY_COMPORT_PORT */
		"\\HKCIP",            /* HARM_KEY_COMPORT_IP */
		"\\HKFTTP",          /* HARM_KEY_FILE_TRANSFER_PIPE */
		"\\HKFTDN",          /* HARM_KEY_FILE_TRANSFER_DRIVE_NUM */
		"\\HKDEBS",          /* HARM_KEY_DES_ENCRYPTION_BLOCK_SIZE */
		"\\HKFTDSE",         /* HARM_KEY_FILE_TRANSF_DONT SWAP_ENDIANS */
		"\\HKFTIP",          /* HARM_KEY_FILE_TRANSFER_IP */
		"\\HKPCMPEGPTH",     /* HARM_KEY_PCMPEGFILE_PATH */
		"\\HKSSRK",          /* HARM_KEY_SS_READ_KEY */
		"\\HKSSWK",          /* HARM_KEY_SS_WRITE_KEY */
		"\\HKSSBK",          /* HARM_KEY_SS_BASE_KEY */
		"\\HKSCPD"        	 /* HARM_KEY_COM_PORT_DELAY */	
};


CHarmRegistry::CHarmRegistry()
{
}

CHarmRegistry::~CHarmRegistry()
{

}

void CHarmRegistry::Reset()
{
	Init();
	if (m_RegKeyObject.Open(HKEY_CURRENT_USER, m_Branch))
	{
		m_RegKeyObject.DeleteTree();
	}
	else
	{
		m_RegKeyObject.Create(HKEY_CURRENT_USER, m_Branch);
	}
	m_RegKeyObject.Close();
}

int CHarmRegistry::GetValue(HarmRegistryKey key, CString &value, const CString sDefault /*= ""*/)
{
	DWORD size;
	CString str = SIZE_KEY;

	Init();
	/* open the subfolder */
	m_RegKeyObject.Create(HKEY_CURRENT_USER ,m_Branch + m_KeysNames[(int)key]);
	/* get the "size" value in the subfolder */
	size = m_RegKeyObject.GetDWORDValue(str,0);
	/* get the last value from the subfolder */
	str.Format("%d",(int)size);
	size = MAX_FILE_NAME;
	value = m_RegKeyObject.GetStringValue(str ,sDefault);
	m_RegKeyObject.Close();
	return size;
}

void CHarmRegistry::SetValue(HarmRegistryKey key, CString value)
{
	/* verify always upper case */
	value.MakeUpper();
	SetValue(key, value, FALSE); /* problem to compile with the default initializer */
}


void CHarmRegistry::SetValue(HarmRegistryKey key, CString value, BOOL bUnique /*=FALSE*/)
{
	DWORD size = MAX_FILE_NAME;
	CString str = SIZE_KEY;
	CString *values;
	CString tmp = m_Branch + m_KeysNames[(int)key];
	int len;

	Init();
	/* check */
	/* verify always upper case */
	value.MakeUpper();
	if (value.GetLength() == 0)
		return; /* don't save empty strings */
	/* open the subfolder */
	m_RegKeyObject.Create(HKEY_CURRENT_USER ,m_Branch + m_KeysNames[(int)key]);

	if (bUnique) /* keep only one value there */
	{
		m_RegKeyObject.DeleteTree();
		m_RegKeyObject.DeleteKey("1");
		m_RegKeyObject.DeleteValue(str);
		size = 0;
	}
	else
	{
		/* get the "size" value in the subfolder */
		size = m_RegKeyObject.GetDWORDValue(str,0);
	}
	
	/* done atomic action, close for the next*/
	m_RegKeyObject.Close();

	/* first we get the list of currently existing values */
	len = GetValues(key,&values);
	if (len != size) // MAYDAY MAYDAY, data corrupt
		size = len; /* fix it - the size is the amount of values */
	for (int i = 0; i < len; i++)
	{
		if (values[i] == value) /* duplicate value, ignore it */
		{
			return;
		}
	}

	m_RegKeyObject.Create(HKEY_CURRENT_USER ,m_Branch + m_KeysNames[(int)key]);
	/* recalculate the new "SIZE" value */
	size++;
	/* save the last value into the subfolder */
	m_RegKeyObject.SetDWORDValue(str, size);
	str.Format("%ld",size);
	m_RegKeyObject.SetStringValue(str, value);
	m_RegKeyObject.Close();
	return;
}

int CHarmRegistry::GetValues(HarmRegistryKey key, CString *values[])
{
	DWORD size;
	int i, len;
	CString str = SIZE_KEY;

	Init();
	/* open the subfolder */
	m_RegKeyObject.Create(HKEY_CURRENT_USER ,m_Branch + m_KeysNames[(int)key]);
	/* get the "size" value in the subfolder */
	size = m_RegKeyObject.GetDWORDValue(str,0);
	len = (int) size;
	*values = new CString[len];
	for (i=1; i<=len; i++)
	{
		/* get the next value from the subfolder */
		str.Format("%d",i);
		size = MAX_FILE_NAME;
		(*values)[i-1] = m_RegKeyObject.GetStringValue(str ,"");
	}
	m_RegKeyObject.Close();
	return len;
}

void CHarmRegistry::Init()
{
	if (m_isInitialized)
		return;
	m_RegKeyObject.Create(HKEY_CURRENT_USER, m_Branch);
	m_RegKeyObject.Close();
	m_isInitialized = TRUE;
}
