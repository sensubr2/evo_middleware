#if !defined(AFX_XCONSETTINGS_H__06CB4309_23F4_4393_B9A4_C3C9B10AC5B2__INCLUDED_)
#define AFX_XCONSETTINGS_H__06CB4309_23F4_4393_B9A4_C3C9B10AC5B2__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// xconsettings.h : header file
//
#include "xtvlite.h"
#include "aessettings.h"
/////////////////////////////////////////////////////////////////////////////
// CXConSettings dialog
#define CXCON_EVENTS_MAX 30
#define XCON_MAX_SS_KEY_LEN MAX_KEY_LENGTH

class CXConSettings : public CDialog
{
// Construction
public:

	// Convert Stream parameters to Srting (static functions for general use) 
	static CString FECToString(XL_FEC_RATES fec);
	static CString EncodingToString(XL_ENCODING_TYPE en);
	static CString AudioTypeToString(XL_AUDIO_TYPE at);
	static CString PolarityToString(XL_POLARITY po);
	static CString TransportToString(XL_TRANSPORT_TYPE tr);
	
	// Convert Stream parameters to Srting
	CString FECToString();
	CString EncodingToString();
	CString AudioTypeToString();
	CString PolarityToString();
	CString TransportToString();

	// "Set" functions to the object
	void SetStructData(const XL_STREAM_CONFIG &sConfig);
	void SetTuner(int Tuner);
	void SetDemux(int Demux);
	void SetDecoder(int Decoder);
	void SetXCon(int xcon);
	void SetSSEnable(BOOL enable);
	void SetSSType    (CAESSettings::AES_TYPES ssType);
	void SetSSBaseKey (char* key, int length);
	void SetSSReadKey (char* key, int length);
	void SetSSWriteKey(char* key, int length);
	
	// Get function from the object
	int GetTuner();
	int GetDemux();
	int GetDecoder();
	int GetXCon();
	XL_STREAM_CONFIG* GetStructData();
	BOOL GetSSEnable();
	CAESSettings::AES_TYPES GetSSType();
	void GetSSBaseKey (char* key, int maxLength);
	void GetSSReadKey (char* key, int maxLength);
	void GetSSWriteKey(char* key, int maxLength);

	// ToString
	CString GetSettingsString(void);
	
	// Constructors
	CXConSettings(unsigned int xCon, unsigned int tuner, unsigned int demux, unsigned int decoder,CWnd* pParent = NULL);   // standard constructor
	CXConSettings(unsigned int xCon, CWnd* pParent = NULL);
	

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CXConSettings)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	virtual BOOL OnInitDialog(void);
	
	static const char *codings[int(XL_ENCODING_LAST)];
	static const char *transports[int(XL_TRANSPORT_LAST)];
	static const char *audioTypes[int(XL_AUDIO_LAST)];
	static const char *polarities[int(XL_POLARITY_NONE)];
	static const char *fecs[int(XL_FEC_6_7)+2];

private:
	XL_STREAM_CONFIG m_StreamConfig;

	// Secondary Scramblig Data
	BOOL ssEnable;
	CAESSettings::AES_TYPES ssType;
	char ssBaseKey[XCON_MAX_SS_KEY_LEN];
	char ssReadKey[XCON_MAX_SS_KEY_LEN];
	char ssWriteKey[XCON_MAX_SS_KEY_LEN];




// Dialog Data
	//{{AFX_DATA(CXConSettings)
	enum { IDD = IDD_XCONSETTINGS };
	CComboBox	m_Polarity;
	CComboBox	m_FEC;
	CComboBox	m_TransportCmb;
	CComboBox	m_EncodingCmb;
	CComboBox	m_AudioTypeCmb;
	UINT	m_DemuxNum;
	UINT	m_TunerNum;
	UINT	m_XConnectionNum;
	XULONG	m_Frequency;
	UINT	m_SymbolRate;
	UINT	m_DecoderNum;
	//}}AFX_DATA

	// Generated message map functions
	//{{AFX_MSG(CXConSettings)
	virtual void OnOK();
	afx_msg void OnBtnAes();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.
#endif // !defined(AFX_XCONSETTINGS_H__06CB4309_23F4_4393_B9A4_C3C9B10AC5B2__INCLUDED_)
