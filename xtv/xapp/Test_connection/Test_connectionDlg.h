// Test_connectionDlg.h : header file
//

#pragma once


// CTest_connectionDlg dialog
class CTest_connectionDlg : public CDialog
{
// Construction
public:
	CTest_connectionDlg(CWnd* pParent = NULL);	// standard constructor
	int GetComPort(void);
	BOOL isCom();

// Dialog Data
	enum { IDD = IDD_TEST_CONNECTION_DIALOG };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support


// Implementation
protected:
	HICON m_hIcon;

	// Generated message map functions
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()

private:
	unsigned int 	m_ComPort;
	BOOL m_isCom;
public:
	CButton c_ComPort;
	CString m_IP;
	CButton c_IP;
	int m_Port;
	CButton c_IpPort;
    CString m_StrToSend;


	afx_msg void OnBnClickedOk();
	afx_msg void OnBnClickedSend();
	afx_msg void OnEnChangeEdit1();
	afx_msg void OnBnClickedRadioCom();
	afx_msg void OnBnClickedRadioIp();
	afx_msg void OnEnChangeEditport();
};
