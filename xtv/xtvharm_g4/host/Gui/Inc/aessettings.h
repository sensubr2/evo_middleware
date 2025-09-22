#if !defined(AFX_AESSETTINGS_H__22FF32AC_4EBA_48E2_BC71_F9511F7BB75A__INCLUDED_)
#define AFX_AESSETTINGS_H__22FF32AC_4EBA_48E2_BC71_F9511F7BB75A__INCLUDED_

#include "XtvTypes.h"	// Added by ClassView
#include "HexComboBox.h"
#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// aessettings.h : header file
//

#define AES_MAX_KEYS 5
#define MAX_KEY_LENGTH 8

/////////////////////////////////////////////////////////////////////////////
// CAESSettings dialog


class CAESSettings : public CDialog
{
public:
typedef enum {
		AES_ALGO_DES=0,
		AES_ALGO_ECB,
		AES_ALGO_LAST	
} AES_TYPES;

typedef struct _supported_algo
{
	AES_TYPES   Algo_id;
	char		Algo_name[10];
} supported_algo;


// Construction
public:
	CAESSettings(XCONNECTION xCon,CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CAESSettings)
	enum { IDD = IDD_DIALOG_AES_SETTINGS };
	CHexComboBox	m_BaseKey;
	CHexComboBox	m_ReadKey;
	CHexComboBox    m_WriteKey;
	CComboBox	m_AlgoCombo;
	BOOL		m_bSSEnable;
	//}}AFX_DATA

// Implementation
protected:


	virtual BOOL OnInitDialog();


	static supported_algo m_Algos[AES_ALGO_LAST];
	CString m_Xconnection;
	char    m_BaseKeyBuffer [MAX_KEY_LENGTH];
	char	m_ReadKeyBuffer [MAX_KEY_LENGTH];
	char    m_WriteKeyBuffer[MAX_KEY_LENGTH];
	AES_TYPES     m_SelectedAlgo;
	BOOL    isEnable;

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CAESSettings)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

	// Generated message map functions
	//{{AFX_MSG(CAESSettings)
	virtual void OnCancel();
	virtual void OnOK();
	afx_msg void OnSelchangeSSAlgorithm();
	afx_msg void OnCheckEnableSs();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()


public: 
	// Get Keys methods
	int GetReadKey (char* key, int MaxLength);
	int GetWriteKey(char* key, int MaxLength);
	int GetBaseKey (char* key, int MaxLength);

	// Set Keys methods
	int SetReadKey (char* key, int length);
	int SetWriteKey(char* key, int length);
	int SetBaseKey (char* key, int length);

	// Get/Set Secondary Scramblig type
	void SetSSType(AES_TYPES type);
	AES_TYPES GetSSType();


	// Enable/Disable Secondary Scramblig
	void EnableSS(BOOL enable = TRUE);

	// Get Enable status
	BOOL IsEnable();

private:
	int PrevSel; // remember the previous selection of the Algorithm DropDown 


};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_AESSETTINGS_H__22FF32AC_4EBA_48E2_BC71_F9511F7BB75A__INCLUDED_)
