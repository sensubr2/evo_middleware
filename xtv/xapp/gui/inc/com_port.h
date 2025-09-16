#pragma once


// CComPort dialog

class CComPort : public CDialog
{
	DECLARE_DYNAMIC(CComPort)

public:
	CComPort(CWnd* pParent = NULL);   // standard constructor
	BOOL OnInitDialog();
	int GetComPort(void);
	BOOL isCom();
	virtual ~CComPort();
	virtual void OnFinalRelease();

// Dialog Data
	enum { IDD = IDD_COM_PORT };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

	DECLARE_MESSAGE_MAP()
	DECLARE_DISPATCH_MAP()
	DECLARE_INTERFACE_MAP()
	
private:
	unsigned int 	m_ComPort;
	BOOL m_isCom;

public:
	CButton c_ComPort;
	CString m_IP;
	CButton c_IP;
	int m_Port;
	CString m_StbName;
	int m_StbLogPort;
	BOOL	m_AutoLogSave;
	int m_XappLogPort;

	afx_msg void OnBnClickedOk();
	afx_msg void OnBnClickedRadioIp();
	afx_msg void OnBnClickedRadioCom();
	afx_msg void OnEnChangeEdit1();
};
