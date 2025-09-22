// GeneralTabStreamInfo.h: interface for the CGeneralTabStreamInfo class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_GENERALTABSTREAMINFO_H__759249A8_4D3B_4645_9762_C200D94ED75E__INCLUDED_)
#define AFX_GENERALTABSTREAMINFO_H__759249A8_4D3B_4645_9762_C200D94ED75E__INCLUDED_

extern "C" {
#include "xtvlite.h"// Added by ClassView
}
#include "Harmonizer.h"


#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

// Max Secondary Key (protocol with target)
#define GEN_TAB_SS_MAX_KEY_LEN 8

class CGeneralTabStreamInfo 
{
public:
	CGeneralTabStreamInfo();
	virtual ~CGeneralTabStreamInfo();
protected:
/* pure virtual methods */
	virtual void UpdatePlatform()=0; // updates all the fields according to the new platform
	virtual void UpdateAllControls()=0; // updates all the controls according to the new tuner
	virtual void SaveAllControls(){}; // saves all the controls according to the old tuner
				// RASPTAB doesn't implement this (YET!)
	virtual void UpdateXconnData() =0; // runs the CWnd::UpdateData(FALSE) for the dialog
/* virtual methods */
	virtual void Initialize(); // initializes the lists
	virtual void SetXConnections(); // sets the xconnections' list in the combo control
	//virtual void SetTuners(); // sets the tuners' list in the combo control
	virtual long GetXConnection(); // returns the XConnection per tuner
	virtual XL_TRANSPORT_TYPE GetTransport(void); // returns the transport per tuner
	virtual void UpdateStreamSettings(BOOL dlgShow=FALSE); // updates the settings
//	virtual void ClearStreamSettings(void); // Clear all settings
			// if dlgShow == TRUE - shows the dialog, otherwise only updates the control
	virtual int GetTuner(); // returns the currently selected xConn
	virtual int GetDemux(); // returns the demux for the currently selected xConn
	virtual int GetDecoder(); // returns the decoder for the currently selected xConn
	
	virtual void ltoc(XULONG in, XUCHAR *out); // serializes long
	virtual void stoc(XUSHORT in, XUCHAR *out); // serializes short
	virtual void ManageSettingsExhibition(CXConSettings *xConSettings); // manages the exhibition
												// of the settings info on the m_StreamInfoList
/* event handlers */
	virtual void OnSetFocusXConnection();
	virtual void OnChangeXConnection();
	virtual void OnButtonSettings(); // whatever needs to be done when the button for the settings
							// is pressed
	//virtual void OnChangeTuner();	// whatever needs to be done when tuner selection changes
	//virtual void OnSetFocusTuner();	// whatever needs to be done before tuner selection changes
	//virtual void OnKillFocusTuner();// whatever needs to be done after tuner selection changes
/* inheritable control variables */
//	CComboBox	m_TunerToUse; // tuners combo box
	CListCtrl	m_StreamInfoList; // settings info exhibition control
	CComboBox	m_XConnection;
};

#endif // !defined(AFX_GENERALTABSTREAMINFO_H__759249A8_4D3B_4645_9762_C200D94ED75E__INCLUDED_)
