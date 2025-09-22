// XConSettings.cpp : implementation file
//

#include "stdafx.h"
#include "harmonizer.h"
#include "XConSettings.h"
#include "aessettings.h"
#include "xtvlite.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CXConSettings dialog
	
const char *CXConSettings::codings[] = {"MPEG2 (SD)","MPEG2 (HD)","AVC (SD)","AVC (HD)"};

const char *CXConSettings::transports[] =	{"DSS", "ATSC", "MPEG2"};

const char *CXConSettings::audioTypes[] =	{"MPEG1_2", "MPEG2", "MPEG4_AAC", "AC3_DD", "AC3_DD_PLUS"};

const char *CXConSettings::polarities[] =	{"LHCP","VERTICAL","HORIZONTAL","RHCP"};

const char *CXConSettings::fecs[] = {"1/2","2/3","3/4","5/6","7/8","6/7","None"};


CXConSettings::CXConSettings(unsigned int xCon, unsigned int tuner, unsigned int demux, unsigned int deocder,CWnd* pParent /*=NULL*/)
	: CDialog(CXConSettings::IDD, pParent)
{
	//{{AFX_DATA_INIT(CXConSettings)
    //}}AFX_DATA_INIT
	m_DemuxNum = demux;
	m_TunerNum = tuner;
	m_XConnectionNum = xCon;
	m_Frequency = 0;
	m_SymbolRate = 0;
	m_DecoderNum = deocder;

	
	// Clear m_StreamConfig to all zeros
	memset(&m_StreamConfig,0,sizeof(XL_STREAM_CONFIG));

#ifdef DVB_PLATFORM
    m_StreamConfig.transport = XL_TRANSPORT_MPEG2;
#endif

}

CXConSettings::CXConSettings(unsigned int xCon, CWnd* pParent /*=NULL*/)
	: CDialog(CXConSettings::IDD, pParent)
{
	m_DemuxNum = 0;
	m_TunerNum = 0;
	m_XConnectionNum = xCon;
	m_Frequency = 0;
	m_SymbolRate = 0;
	m_DecoderNum = 0;

	
	// Clear m_StreamConfig to all zeros
	memset(&m_StreamConfig,0,sizeof(XL_STREAM_CONFIG));

	// SS Settings
	ssEnable = FALSE;
	ssType   = CAESSettings::AES_ALGO_DES;
	memset(ssBaseKey,0,XCON_MAX_SS_KEY_LEN);
	memset(ssReadKey,0,XCON_MAX_SS_KEY_LEN);
	memset(ssWriteKey,0,XCON_MAX_SS_KEY_LEN);

#ifdef DVB_PLATFORM
    m_StreamConfig.transport = XL_TRANSPORT_MPEG2;
#endif

}



void CXConSettings::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CXConSettings)
	
	
	DDX_Text(pDX, IDC_TUNER, m_TunerNum);
	DDX_Text(pDX, IDC_DEMUX, m_DemuxNum);
	DDX_Text(pDX, IDC_DECODER, m_DecoderNum);
	DDX_Control(pDX, IDC_TRANSPORT, m_TransportCmb);
	DDX_Control(pDX, IDC_ENCODING, m_EncodingCmb);
	DDX_Control(pDX, IDC_AUDIO_TYPE, m_AudioTypeCmb);

	
	DDX_Text(pDX, IDC_FREQUENCY, m_Frequency);
	DDX_Control(pDX, IDC_FEC,      m_FEC);
	DDX_Text(pDX, IDC_SYMBOL_RATE, m_SymbolRate);
	DDX_Control(pDX, IDC_POLARITY, m_Polarity);
	
	//DDX_Text(pDX, IDC_XCONNECTION, m_XConnectionNum);

	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CXConSettings, CDialog)
	//{{AFX_MSG_MAP(CXConSettings)
	ON_BN_CLICKED(IDC_BTN_AES, OnBtnAes)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CXConSettings message handlers
/////////////////////////////////////////////////////////////////////////////
void CXConSettings::OnOK() 
{
    // Get data from window
    UpdateData(TRUE);
	

	// update internal member from window data
	m_StreamConfig.coding    = (XL_ENCODING_TYPE)m_EncodingCmb.GetCurSel();
	m_StreamConfig.transport = (XL_TRANSPORT_TYPE)m_TransportCmb.GetItemData(m_TransportCmb.GetCurSel());
	m_StreamConfig.audioType = (XL_AUDIO_TYPE)m_AudioTypeCmb.GetCurSel();
	m_StreamConfig.tuningConfig.frequency = m_Frequency;
	m_StreamConfig.tuningConfig.polarity = (XL_POLARITY)m_Polarity.GetCurSel();
	m_StreamConfig.tuningConfig.symbol_rate = m_SymbolRate;
	m_StreamConfig.tuningConfig.FEC = (XL_FEC_RATES)m_FEC.GetCurSel();

	

	CDialog::OnOK();
}
/////////////////////////////////////////////////////////////////////////////
BOOL CXConSettings::OnInitDialog()
{
	if (CDialog::OnInitDialog())
	{
		int i, tsCounter;
		CString title;
        // Set window text
		title.Format("Stream Settings - xConnection (%d)", m_XConnectionNum);
		SetWindowText(title);
		
		/* transport */
        tsCounter = 0;
		m_TransportCmb.ResetContent();
		for (i=0; i<(int)XL_TRANSPORT_LAST; i++)
		{
            switch(i)
            {
#if defined(A3_PLATFORM) || defined(DSS_PLATFORM)
                case XL_TRANSPORT_DSS:
    			    m_TransportCmb.InsertString(tsCounter,transports[i]);
                    m_TransportCmb.SetItemData(tsCounter++, i);
                    break;
#endif
#if defined(A3_PLATFORM)
                case XL_TRANSPORT_ATSC:
    			    m_TransportCmb.InsertString(tsCounter,transports[i]);
                    m_TransportCmb.SetItemData(tsCounter++, i);
                    break;
#endif
#if defined(A3_PLATFORM) || defined(DVB_PLATFORM)
                case XL_TRANSPORT_MPEG2:
    			    m_TransportCmb.InsertString(tsCounter,transports[i]);
                    m_TransportCmb.SetItemData(tsCounter++, i);
                    break;
#endif
            }
		}

		// find the current select
        for(i=0;
            (i<m_TransportCmb.GetCount()) && 
            (m_StreamConfig.transport != m_TransportCmb.GetItemData(i));
            i++);
		m_TransportCmb.SetCurSel(i);
	
		/* encoding */
		m_EncodingCmb.ResetContent();
		for (i=0; i<(int)XL_ENCODING_LAST; i++)
		{
			m_EncodingCmb.InsertString(i,codings[i]);
		}
		m_EncodingCmb.SetCurSel((int)m_StreamConfig.coding);
	
		/* Audio type */
		m_AudioTypeCmb.ResetContent();
		for (i=0; i<(int)XL_AUDIO_LAST; i++)
		{
			m_AudioTypeCmb.InsertString(i,audioTypes[i]);
		}
		m_AudioTypeCmb.SetCurSel((int)m_StreamConfig.audioType);


		/* polarity */
		m_Polarity.ResetContent();
		for (i=0; i<(int)XL_POLARITY_NONE; i++)
		{
			m_Polarity.InsertString(i,polarities[i]);
		}
		m_Polarity.SetCurSel((int)m_StreamConfig.tuningConfig.polarity);
	
		/* FEC */
		m_FEC.ResetContent();
		for (i=0; i<((int)XL_FEC_6_7+2); i++)
		{
			m_FEC.InsertString(i,fecs[i]);
		}
		m_FEC.SetCurSel((m_StreamConfig.tuningConfig.FEC==XL_FEC_NONE)?
			(int)XL_FEC_6_7+1
			:(int)m_StreamConfig.tuningConfig.FEC);

		/* Frequency */
		m_Frequency  = m_StreamConfig.tuningConfig.frequency;
	
		/* Symbol Rate */
		m_SymbolRate = m_StreamConfig.tuningConfig.symbol_rate;

		


		UpdateData(FALSE);

		return TRUE;
	}
	else
		return FALSE;
}
/////////////////////////////////////////////////////////////////////////////
CString CXConSettings::GetSettingsString()
{
	CString res;
	CString transp, code, fec, pol;

	// Convert parameters to Strings
	transp = transports[(int)m_StreamConfig.transport];
	code   = codings   [(int)m_StreamConfig.coding];
	pol    = polarities[(int)m_StreamConfig.tuningConfig.polarity];
	fec    = fecs      [(int)m_StreamConfig.tuningConfig.FEC];
	
	//fec    = (m_StreamConfig.tuningConfig.FEC==XL_FEC_NONE)?"None":fecs[(int)m_StreamConfig.tuningConfig.FEC];
	//m_Frequency = m_StreamConfig.tuningConfig.frequency;

	// Build the format string
	res.Format("Xcon\t: %04d\nTuner\t: %02d\nDemux\t: %02d\nDDecoder\t: %02d\nFrequency : %ld\n"
		"Symbol Rate %ld\nTransport : \"%s\"\nFEC\t: \"%s\"\n"
		"Polarity\t: \"%s\"\nEncoding : \"%s\".",
		m_XConnectionNum,
		m_TunerNum,
		m_DemuxNum,
		m_DecoderNum,
		m_Frequency,
		m_SymbolRate,
		transp,
		fec,
		pol,
		code);
	return res;
}
/////////////////////////////////////////////////////////////////////////////
XL_STREAM_CONFIG* CXConSettings::GetStructData()
{
	return &m_StreamConfig;
}
/////////////////////////////////////////////////////////////////////////////
int CXConSettings::GetXCon()
{
	return m_XConnectionNum;
}
/////////////////////////////////////////////////////////////////////////////
void CXConSettings::SetXCon(int xcon)
{
	m_XConnectionNum = xcon;
}
/////////////////////////////////////////////////////////////////////////////
int CXConSettings::GetDemux()
{
	return m_DemuxNum;
}
/////////////////////////////////////////////////////////////////////////////
int CXConSettings::GetTuner()
{
	return m_TunerNum;
}

/////////////////////////////////////////////////////////////////////////////
int CXConSettings::GetDecoder()
{
	return m_DecoderNum;
}
/////////////////////////////////////////////////////////////////////////////
BOOL CXConSettings::GetSSEnable()
{
	return this->ssEnable;
}

/////////////////////////////////////////////////////////////////////////////
CAESSettings::AES_TYPES CXConSettings::GetSSType()
{
	return this->ssType;
}

/////////////////////////////////////////////////////////////////////////////
void CXConSettings::GetSSBaseKey (char* key, int maxLength)
{
	if (maxLength>XCON_MAX_SS_KEY_LEN)
		maxLength = XCON_MAX_SS_KEY_LEN;

	memcpy(key,this->ssBaseKey,maxLength);
	return;
}

/////////////////////////////////////////////////////////////////////////////
void CXConSettings::GetSSReadKey (char* key, int maxLength)
{
	if (maxLength>XCON_MAX_SS_KEY_LEN)
		maxLength = XCON_MAX_SS_KEY_LEN;

	memcpy(key,this->ssReadKey,maxLength);
	return;
}

/////////////////////////////////////////////////////////////////////////////
void CXConSettings::GetSSWriteKey(char* key, int maxLength)
{
	if (maxLength>XCON_MAX_SS_KEY_LEN)
		maxLength = XCON_MAX_SS_KEY_LEN;

	memcpy(key,this->ssWriteKey,maxLength);
	return;
}

/////////////////////////////////////////////////////////////////////////////


/////////////////////////////////////////////////////////////////////////////
void CXConSettings::SetDemux(int Demux)
{
	m_DemuxNum = Demux;
}
/////////////////////////////////////////////////////////////////////////////
void CXConSettings::SetTuner(int Tuner)
{
	m_TunerNum = Tuner;
}
/////////////////////////////////////////////////////////////////////////////
void CXConSettings::SetDecoder(int Decoder)
{
	m_DecoderNum = Decoder;
}

/////////////////////////////////////////////////////////////////////////////
void CXConSettings::SetStructData(const XL_STREAM_CONFIG &sConfig)
{
	memcpy(&m_StreamConfig,&sConfig,sizeof(XL_STREAM_CONFIG));




    // !!! Patch for properly supporting a DVB only build
//#ifdef DVB_PLATFORM
//   m_StreamConfig.transport = XL_TRANSPORT_MPEG2;
//#endif
}


/////////////////////////////////////////////////////////////////////////////
void CXConSettings::SetSSEnable(BOOL enable)
{
	this->ssEnable = enable;
	return;
}

/////////////////////////////////////////////////////////////////////////////
void CXConSettings::SetSSType    (CAESSettings::AES_TYPES Type)
{
	this->ssType = Type;
	return;
}

/////////////////////////////////////////////////////////////////////////////
void CXConSettings::SetSSBaseKey (char* key, int length)
{
	if (length>XCON_MAX_SS_KEY_LEN)
		length = XCON_MAX_SS_KEY_LEN;

	memcpy(ssBaseKey,key,length);
	return;
}

/////////////////////////////////////////////////////////////////////////////
void CXConSettings::SetSSReadKey (char* key, int length)
{
	if (length>XCON_MAX_SS_KEY_LEN)
		length = XCON_MAX_SS_KEY_LEN;

	memcpy(ssReadKey,key,length);
	return;
}

/////////////////////////////////////////////////////////////////////////////
void CXConSettings::SetSSWriteKey(char* key, int length)
{
	if (length>XCON_MAX_SS_KEY_LEN)
		length = XCON_MAX_SS_KEY_LEN;

	memcpy(ssWriteKey,key,length);
	return;
}

/////////////////////////////////////////////////////////////////////////////




/////////////////////////////////////////////////////////////////////////////
void CXConSettings::OnBtnAes() 
{
	// TODO: Add your control notification handler code here

	// create the dialog box
	CAESSettings *AESSet = new CAESSettings(m_XConnectionNum);

	// Set initial values
	AESSet->SetSSType (ssType);
	AESSet->EnableSS  (ssEnable);
	AESSet->SetBaseKey(ssBaseKey,XCON_MAX_SS_KEY_LEN);
	AESSet->SetReadKey(ssReadKey,XCON_MAX_SS_KEY_LEN);
	AESSet->SetWriteKey(ssWriteKey,XCON_MAX_SS_KEY_LEN);

	// make the dialog
	if (AESSet->DoModal() == IDOK)
	{
		// update the object with the result
		AESSet->GetBaseKey (ssBaseKey,XCON_MAX_SS_KEY_LEN);
		AESSet->GetReadKey (ssReadKey,XCON_MAX_SS_KEY_LEN);
		AESSet->GetWriteKey(ssWriteKey,XCON_MAX_SS_KEY_LEN);
		ssEnable = AESSet->IsEnable();
		ssType   = AESSet->GetSSType();
	}

	delete AESSet;
}
/////////////////////////////////////////////////////////////////////////////
CString CXConSettings::TransportToString(XL_TRANSPORT_TYPE tr)
{
	return transports[tr];
}
/////////////////////////////////////////////////////////////////////////////
CString CXConSettings::PolarityToString(XL_POLARITY po)
{
	return polarities[po];
}
/////////////////////////////////////////////////////////////////////////////
CString CXConSettings::EncodingToString(XL_ENCODING_TYPE en)
{
	return codings[en];
}
/////////////////////////////////////////////////////////////////////////////
CString CXConSettings::AudioTypeToString(XL_AUDIO_TYPE at)
{
	return audioTypes[at];
}
/////////////////////////////////////////////////////////////////////////////
CString CXConSettings::FECToString(XL_FEC_RATES fec)
{
	if (fec == XL_FEC_NONE)
		return "None";
	else
		return fecs[fec];
}
/////////////////////////////////////////////////////////////////////////////
CString CXConSettings::TransportToString()
{
	return TransportToString(m_StreamConfig.transport);
}
/////////////////////////////////////////////////////////////////////////////
CString CXConSettings::PolarityToString()
{
	return PolarityToString(m_StreamConfig.tuningConfig.polarity);
}
/////////////////////////////////////////////////////////////////////////////
CString CXConSettings::EncodingToString()
{
	return EncodingToString(m_StreamConfig.coding);
}
/////////////////////////////////////////////////////////////////////////////
CString CXConSettings::AudioTypeToString()
{
	return AudioTypeToString(m_StreamConfig.audioType);
}

/////////////////////////////////////////////////////////////////////////////
CString CXConSettings::FECToString()
{
	return FECToString(m_StreamConfig.tuningConfig.FEC);
}
/////////////////////////////////////////////////////////////////////////////
