#if !defined(AFX_EXREDITCTRL_H__3F07F246_754F_11D5_B9B7_00D0B7172C57__INCLUDED_)
#define AFX_EXREDITCTRL_H__3F07F246_754F_11D5_B9B7_00D0B7172C57__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// ExREditCtrl.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CExREditCtrl window

class CExREditCtrl : public CRichEditCtrl
{
// Construction
public:
	enum{
		DSS_MAX_VALUE=0xfee,
		NON_DSS_MAX_VALUE=0x1fff,
		DATA_BYTE_MAX_VALUE=0xff
	};
	CExREditCtrl();

	void	SetMinMaxVal(long _minVal,long _maxVal){minVal=_minVal,maxVal=_maxVal;}
	void	SetTextFromLong(long Value);
	long	GetLong();
	short	GetShort();

	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CExREditCtrl)
	//}}AFX_VIRTUAL

	virtual ~CExREditCtrl();

	// Generated message map functions
protected:
	//{{AFX_MSG(CExREditCtrl)
	afx_msg void OnChange();
	afx_msg void OnLButtonDblClk(UINT nFlags, CPoint point);
	afx_msg void OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags);
	//}}AFX_MSG
	
private:
	long minVal,maxVal;


	DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_EXREDITCTRL_H__3F07F246_754F_11D5_B9B7_00D0B7172C57__INCLUDED_)
