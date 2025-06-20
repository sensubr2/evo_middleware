#if !defined(AFX_COLUMNTREE_H__A8BFB9AE_C7AA_47B6_AF5F_FCF050E3AB36__INCLUDED_)
#define AFX_COLUMNTREE_H__A8BFB9AE_C7AA_47B6_AF5F_FCF050E3AB36__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// ColumnTree.h : header file
//

#import <msxml3.dll> 
using namespace MSXML2;

#include "ColumnTreeWnd.h"

/////////////////////////////////////////////////////////////////////////////
// CColumnTree dialog

class CColumnTree : public CDialog
{
private:

	IXMLDOMDocumentPtr	pFormatVersionXMLHandle;
	IXMLDOMDocumentPtr	pUpdateVersionXMLHandle;


	BOOLEAN NVRAM_ParseEPGStructDump (_bstr_t,USHORT,USHORT,UBYTE*,UBYTE*,HTREEITEM*,DUMP_PARSING_MODE,ULONG*);
	DATA_TYPE_CLASS NVRAM_FindDataTypeClass(_bstr_t,USHORT*);
	ULONG NVRAM_ReadAsInteger (USHORT,UBYTE *);
	VOID  NVRAM_ReadAsString  ( UBYTE *,USHORT,UBYTE * );
	USHORT NVRAM_GetArraySize ( _bstr_t );
	_bstr_t NVRAM_GetUnionStructureDataType ( _bstr_t );
	BOOLEAN	NVRAM_LoadXMLScript( void );
	VOID	NVRAM_ExpandAllItems( HTREEITEM,UBYTE );
	VOID NVRAM_ExportAllItems		(	HTREEITEM ,
										UBYTE *);	
// Construction
public:
	CColumnTree(CWnd* pParent = NULL);   // standard constructor

		// Dump browsing api
	BOOLEAN NVRAM_ParseNvramDescription ( void );
	
	//To browse the XML DOM reference pointer
	IXMLDOMDocumentPtr NVRAM_GetFormatVersionXMLDomHandle ( void );
	void NVRAM_SetFormatVersionXMLDomHandle ( IXMLDOMDocumentPtr );

	IXMLDOMDocumentPtr NVRAM_GetUpdateVersionXMLDomHandle ( void );
	void NVRAM_SetUpdateVersionXMLDomHandle ( IXMLDOMDocumentPtr );
// Dialog Data
	//{{AFX_DATA(CColumnTree)
	enum { IDD = COLUMN_TREE };
	CButton	m_ExpandButton;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CColumnTree)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	CColumnTreeWnd	m_TreeWnd;
	CImageList 		m_ImgList;
protected:

	// Generated message map functions
	//{{AFX_MSG(CColumnTree)
	afx_msg void NVRAM_ExpandItemList();
	afx_msg void NVRAM_ExportEPGInfo();
	virtual void OnOK();
//oid ChangeExpandButtonText();	
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_COLUMNTREE_H__A8BFB9AE_C7AA_47B6_AF5F_FCF050E3AB36__INCLUDED_)
