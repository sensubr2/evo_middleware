#if defined XAPP_PROJECT_DIRECTV__ //TODO: IF@NDS to change it back once someone want the segmention working

#if !defined(AFX_SEGMENTATION_H__BA952843_4FE0_47A9_925A_81444C3F4DB7__INCLUDED_)
#define AFX_SEGMENTATION_H__BA952843_4FE0_47A9_925A_81444C3F4DB7__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// Segmentation.h : header file
//
#ifdef _DEBUG
/* 
	disables the warning regarding the symbol names' length (the name
	of the map type will be longer than 255 and thus not debugable.
*/
#pragma warning (push)
#pragma warning (disable : 4786)
#endif 

extern "C" {
	#include "xseg.h"
}

#include <map>
#include "notifications.h"	// Added by ClassView
typedef struct 	{
	unsigned short hours;
	unsigned short 	minutes;
	unsigned short 	seconds;
	unsigned short 	frames;
} TimeCode;

/////////////////////////////////////////////////////////////////////////////
// Notification function

void NotifyCallback(XSEG_MSG_TYPE *msg_type, 
							  XSEG_MSG_PAYLOAD *payload);

void FunctionCallCallback(XSEG_MSG_TYPE *msg_type, 
							  XSEG_MSG_PAYLOAD *payload);

/////////////////////////////////////////////////////////////////////////////
// CSegment class

class CSegment  
{
private:
	XSEG_CONTENT_HANDLE m_Con;
	XSEG_SEGMENT_HANDLE m_Handle;
	XSEG_SEGMENT_INFO m_Seg_Info;

	void Refresh(void);

protected:
public:
	XSEG_SEGMENT_HANDLE const GetHandle(void);
	XSEG_STATUS SetNotifyMask(XBOOL bNotify = XTRUE);
	CSegment();
	CSegment(XSEG_CONTENT_HANDLE con, TimeCode *tStart, TimeCode *tEnd);
	TimeCode *Start();
	TimeCode *End();
	BOOL Notify();
	virtual ~CSegment();

};

/////////////////////////////////////////////////////////////////////////////
// CSegmentation dialog

class CSegmentation : public CPropertyPage
{
	DECLARE_DYNCREATE(CSegmentation)

// Construction
public:
	void AddNotification(CString str);
	CNotifications m_NotifyDlg;
	typedef std::map< XSEG_SEGMENT_HANDLE, CSegment *> SEGMENTS_MAP;
	XSEG_CALLBACK m_CallBack;

	CSegmentation();
	CSegmentation(XCONNECTION con);
	~CSegmentation();

// Dialog Data
	//{{AFX_DATA(CSegmentation)
	enum { IDD = IDD_IXTVPAGE };
	CIPAddressCtrl	m_EndIP;
	CIPAddressCtrl	m_StartIP;
	CListCtrl	m_NotList;
	CListCtrl	m_SegmentsList;
	TimeCode	m_EndTime;
	TimeCode	m_StartTime;
	BOOL	m_Notify;
	//}}AFX_DATA


// Overrides
	// ClassWizard generate virtual function overrides
	//{{AFX_VIRTUAL(CSegmentation)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	XSEG_CONTENT_HANDLE m_Content;
	XLONG m_Speed;
	XCONNECTION m_Con;
	CString *createListString(const XSEG_SEGMENT_HANDLE &Item, const TimeCode &start, const TimeCode &end, const BOOL &Notify);
	void parseListString(int Item, XSEG_SEGMENT_HANDLE &hndl, TimeCode &start, TimeCode &end, BOOL &Notify);
	// Generated message map functions
	//{{AFX_MSG(CSegmentation)
	afx_msg void OnAdd();
	virtual void OnOK();
	virtual void OnCancel();
	afx_msg void OnRemove();
	afx_msg void OnDblclkSegmentsList(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnKeydownSegmentsList(NMHDR* pNMHDR, LRESULT* pResult);
	virtual BOOL OnInitDialog();
	afx_msg void OnPlay();
	afx_msg void OnFf();
	afx_msg void OnRewind();
	afx_msg void OnStop();
	afx_msg void OnPause();
	afx_msg void OnNotifycheck();
	afx_msg void OnCallback();
	afx_msg void OnShownotifications();
	afx_msg void OnSave();
	afx_msg void OnFieldchangedEndip(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnFieldchangedStartip(NMHDR* pNMHDR, LRESULT* pResult);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
private :
	BOOL m_Saved;
	void Register(XCONNECTION con=XCONNECTION_INVALID);
	BOOL CheckTime(TimeCode &Time);
	void ShowTimeFormatErrorBox(void);
	
	unsigned m_ListIndex;
	BOOL m_Registered;
};

#ifdef _DEBUG
/* pops back the warning level */
#pragma warning (pop)
#endif 

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SEGMENTATION_H__BA952843_4FE0_47A9_925A_81444C3F4DB7__INCLUDED_)
#endif
