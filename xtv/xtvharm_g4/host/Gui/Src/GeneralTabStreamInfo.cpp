// GeneralTabStreamInfo.cpp: implementation of the CGeneralTabStreamInfo class.
//
//////////////////////////////////////////////////////////////////////

#include "harmonizer.h"
#include "GeneralTabStreamInfo.h"
#include "xconsettings.h"
#include "KeepPaneInfo.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif


//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

/*===========================================================================*/
CGeneralTabStreamInfo::CGeneralTabStreamInfo()
{
}

/*===========================================================================*/
CGeneralTabStreamInfo::~CGeneralTabStreamInfo()
{
}

/*===========================================================================*/


/*===========================================================================*/
void CGeneralTabStreamInfo::UpdateStreamSettings(BOOL dlgShow)
{
//	CString str;
	TUNER_SETTINGS *ts;
	XL_STREAM_CONFIG  streamConfig;
	char  key[GEN_TAB_SS_MAX_KEY_LEN];
	static BOOL mutex; // to prevent recursion
	
	if (mutex)
		return;
	mutex = TRUE;

	// retrieve the Transport Setting according to the current xConnection 
	ts = CKeepPaneInfo::GetXConSettings(GetXConnection());

	// create new object
	CXConSettings *xConSettings = new CXConSettings(ts->GetXConnInfo_XConn());
	
	// Update all parameters
	xConSettings->SetDemux     (ts->GetXConnInfo_Demux());
	xConSettings->SetTuner     (ts->GetXConnInfo_Tuner());
	xConSettings->SetDecoder   (ts->GetXConnInfo_Decoder());

	ts->GetXConnInfo_StreamConfig(&streamConfig);
	xConSettings->SetStructData(streamConfig);
	
	xConSettings->SetSSType(ts->GetXConnInfo_SS_type());
	xConSettings->SetSSEnable(ts->GetXConnInfo_SS_Enable());

	ts->GetXConnInfo_SS_BaseKey(key,GEN_TAB_SS_MAX_KEY_LEN);
	xConSettings->SetSSBaseKey(key,GEN_TAB_SS_MAX_KEY_LEN);

	ts->GetXConnInfo_SS_ReadKey(key,GEN_TAB_SS_MAX_KEY_LEN);
	xConSettings->SetSSReadKey(key,GEN_TAB_SS_MAX_KEY_LEN);

	ts->GetXConnInfo_SS_WriteKey(key,GEN_TAB_SS_MAX_KEY_LEN);
	xConSettings->SetSSWriteKey(key,GEN_TAB_SS_MAX_KEY_LEN);


	// Show window
	if (dlgShow)
	{
		if (xConSettings->DoModal() == IDOK)
{

			// retrieve info form the window to the object.
			ts->SetXConnInfo_StreamConfig(xConSettings->GetStructData());
			ts->SetXConnInfo_Demux  ((unsigned int)xConSettings->GetDemux());
			ts->SetXConnInfo_XConn  ((unsigned int)xConSettings->GetXCon());
			ts->SetXConnInfo_Tuner  ((unsigned int)xConSettings->GetTuner());
			ts->SetXConnInfo_Decoder((unsigned int)xConSettings->GetDecoder());

			ts->SetXConnInfo_SS_Enable(xConSettings->GetSSEnable());
			ts->SetXConnInfo_SS_type(xConSettings->GetSSType());
	
			xConSettings->GetSSBaseKey(key,GEN_TAB_SS_MAX_KEY_LEN);
			ts->SetXConnInfo_SS_BaseKey(key,GEN_TAB_SS_MAX_KEY_LEN);

			xConSettings->GetSSReadKey(key,GEN_TAB_SS_MAX_KEY_LEN);
			ts->SetXConnInfo_SS_ReadKey(key,GEN_TAB_SS_MAX_KEY_LEN);
	
			xConSettings->GetSSWriteKey(key,GEN_TAB_SS_MAX_KEY_LEN);
			ts->SetXConnInfo_SS_WriteKey(key,GEN_TAB_SS_MAX_KEY_LEN);
		}
	}

	// update the stream info window
	ManageSettingsExhibition(xConSettings);

	delete xConSettings;

	UpdateXconnData();

	UpdatePlatform();

	mutex = FALSE;
}

/*===========================================================================*/
void CGeneralTabStreamInfo::ltoc(XULONG in, XUCHAR *out)
{
    XUCHAR ret[4];

    if (out == NULL)
        return;

    ret[3] = (XUCHAR) ((in >> 0 ) & 0x000000FF);
    ret[2] = (XUCHAR) ((in >> 8 ) & 0x000000FF);
    ret[1] = (XUCHAR) ((in >> 16) & 0x000000FF);
    ret[0] = (XUCHAR) ((in >> 24) & 0x000000FF);
	memcpy (out, ret, 4);

	return;
}

/*===========================================================================*/
void CGeneralTabStreamInfo::stoc(XUSHORT in, XUCHAR *out)
{
    XUCHAR ret[4];

    if (out == NULL)
        return;

    ret[1] = (XUCHAR) ((in >> 0 ) & 0x000000FF);
    ret[0] = (XUCHAR) ((in >> 8 ) & 0x000000FF);
	
	memcpy (out, ret, 2);

	return;
}

/*===========================================================================*/
inline int CGeneralTabStreamInfo::GetTuner()
{
	return CKeepPaneInfo::GetXConSettings(GetXConnection())->GetXConnInfo_Tuner();
}

/*===========================================================================*/
inline long CGeneralTabStreamInfo::GetXConnection()
{
	CString str;
	m_XConnection.GetWindowText(str);
	return atol(str);
}

/*===========================================================================*/
inline int CGeneralTabStreamInfo::GetDemux()
{
	return CKeepPaneInfo::GetXConSettings(GetXConnection())->GetXConnInfo_Demux();
}

/*===========================================================================*/
inline int CGeneralTabStreamInfo::GetDecoder()
{
	return CKeepPaneInfo::GetXConSettings(GetXConnection())->GetXConnInfo_Decoder();
}

/*===========================================================================*/



/*===========================================================================*/
inline XL_TRANSPORT_TYPE CGeneralTabStreamInfo::GetTransport()
{

	XL_STREAM_CONFIG streamConfig;

	CKeepPaneInfo::GetXConSettings(GetXConnection())->GetXConnInfo_StreamConfig(&streamConfig);
	
	return streamConfig.transport;
}


/*===========================================================================*/
void CGeneralTabStreamInfo::OnButtonSettings()
{
	// Save all controls data to Data-Base
 	SaveAllControls();

	// open "Setting Dialog box" and update the stream info window
 	UpdateStreamSettings(TRUE);

    // Update all controls with data from Data-Base
	UpdateAllControls();
}

/*===========================================================================*/
void CGeneralTabStreamInfo::ManageSettingsExhibition(CXConSettings *xConSettings)
{
	CString str;
	/* Load list control */
	m_StreamInfoList.DeleteColumn(0);
	m_StreamInfoList.InsertColumn(0, "", LVCFMT_LEFT, 70);
	m_StreamInfoList.DeleteColumn(1);
	m_StreamInfoList.InsertColumn(1, "", LVCFMT_LEFT, 100);

	m_StreamInfoList.DeleteAllItems();

	m_StreamInfoList.InsertItem (0, "Tuner");
	str.Format(": %d", xConSettings->GetTuner());
	m_StreamInfoList.SetItemText(0, 1, str);

	m_StreamInfoList.InsertItem(1, "Demux");
	str.Format(": %d", xConSettings->GetDemux());
	m_StreamInfoList.SetItemText(1, 1, str);

	m_StreamInfoList.InsertItem(2, "Decoder");
	str.Format(": %d", xConSettings->GetDecoder());
	m_StreamInfoList.SetItemText(2, 1, str);

	m_StreamInfoList.InsertItem(3, "Transport");
	str = ": " + xConSettings->TransportToString();
	m_StreamInfoList.SetItemText(3, 1, str);

	m_StreamInfoList.InsertItem(4, "Video Coding");
	str = ": " + xConSettings->EncodingToString();
	m_StreamInfoList.SetItemText(4, 1, str);

	m_StreamInfoList.InsertItem(5, "Audio Type");
	str = ": " + xConSettings->AudioTypeToString();
	m_StreamInfoList.SetItemText(5, 1, str);

	m_StreamInfoList.InsertItem(6, "Frequency");
	str.Format(": %d", xConSettings->GetStructData()->tuningConfig.frequency);
	m_StreamInfoList.SetItemText(6, 1, str);

	m_StreamInfoList.InsertItem(7, "FEC");
	str = ": " + xConSettings->FECToString();
	m_StreamInfoList.SetItemText(7, 1, str);

	m_StreamInfoList.InsertItem(8, "Symbol Rate");
	str.Format(": %d", xConSettings->GetStructData()->tuningConfig.symbol_rate);
	m_StreamInfoList.SetItemText(8, 1, str);

	m_StreamInfoList.InsertItem(9, "Polarity");
	str = ": " + xConSettings->PolarityToString();
	m_StreamInfoList.SetItemText(9, 1, str);
}

void CGeneralTabStreamInfo::SetXConnections()
{
	/* Load the Xconnection combo box */
	CString str;
	m_XConnection.ResetContent();
	for(int i=0;i < MAX_XCONNECTION_COUNT; i++)
	{
		str.Format("%d", i);
		m_XConnection.InsertString(i, str);
		m_XConnection.SetItemData(i, i);
	}
}

void CGeneralTabStreamInfo::Initialize()
{

	// Load the Xconnection combo box
	SetXConnections();
	m_XConnection.SetCurSel(0);

}

void CGeneralTabStreamInfo::OnChangeXConnection()
{
	// update the stream info window
 	UpdateStreamSettings(FALSE);

	UpdateAllControls();
}

void CGeneralTabStreamInfo::OnSetFocusXConnection()
{
	SaveAllControls();
}
