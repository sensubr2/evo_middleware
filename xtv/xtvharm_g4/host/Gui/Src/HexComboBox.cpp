// HexComboBox.cpp : implementation file
//

#include "stdafx.h"
#include "..\inc\harmonizer.h"
#include "..\inc\HexComboBox.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CHexComboBox

CHexComboBox::CHexComboBox()
{
	// define m_RegistryKey as "Un-initialized"
	m_RegistryKey = CHarmRegistry::HARM_KEY_LAST;
	m_MaxLength = -1;
}

CHexComboBox::~CHexComboBox()
{
}


BEGIN_MESSAGE_MAP(CHexComboBox, CComboBox)
	//{{AFX_MSG_MAP(CHexComboBox)
	ON_CONTROL_REFLECT(CBN_DROPDOWN, OnDropdown)
	ON_CONTROL_REFLECT(CBN_KILLFOCUS, OnKillfocus)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CHexComboBox message handlers
BOOL CHexComboBox::PreTranslateMessage(MSG* pMsg) 
{
	// TODO: Add your specialized code here and/or call the base class
	CString text;

	this->GetWindowText(text);
	char head=0,second=0;
	if(text.GetLength()>0) head=text.GetAt(0);
	if(text.GetLength()>1) second=text.GetAt(1);
	static bool bCut=true;

	if (pMsg->message == WM_KEYDOWN)
	{
		// case of Ctrl+V - "Paste"
		if(pMsg->wParam=='V')
		{
			// Check if the Ctrl key is down (being press)
			if(::GetKeyState(VK_CONTROL)<0)
			{
				//Paste
				bool bPaste=true;
				
				// Determines whether the clipboard contains data in TEXT format. 
				if(!IsClipboardFormatAvailable(CF_TEXT))
					bPaste=false;

				// Open the clipboard
				if(!this->OpenClipboard())
					::AfxMessageBox("Cannot open clipboard!");

				// Get the text.
				HGLOBAL   hglb; 
				LPTSTR    lptstr; 
				hglb=GetClipboardData(CF_TEXT);
				if (hglb != NULL) 
				{ 
					lptstr =(LPTSTR) GlobalLock(hglb);
					//Check invalid hex string and make it upper case
					if(!this->IsHexConvertableText(lptstr))
					{
						bPaste=false;
						GlobalUnlock(hglb); 
					}
					//else
					//{
					//	
					//	GlobalUnlock(hglb); 
					//	
					//	// Place the handle on the clipboard. 
					//	SetClipboardData(CF_TEXT, hglb); 
					//}
				}

				// Close the clipboard
				CloseClipboard();

				if(!bPaste) 
					return TRUE;
				//else
				//	return CComboBox::PreTranslateMessage(pMsg);
			}
			//else 
			return CComboBox::PreTranslateMessage(pMsg);
		}
	}
	else 
	
	if (pMsg->message == WM_CHAR)
	{

		int c=(int)pMsg->wParam;

		//Control codes - do nothing
		if(pMsg->wParam<32)
		{
			return CComboBox::PreTranslateMessage(pMsg);//Control code
		}

		if(((c>='0') && (c<='9')) || ((c>='A') && (c<='F')))
			return CComboBox::PreTranslateMessage(pMsg);
		else if((c>='a')&&(c<='f'))
		{
			// Make it upper case
			pMsg->wParam-=32;
			return CComboBox::PreTranslateMessage(pMsg);
		}
		else 
			return TRUE;
	}
	else
		return CComboBox::PreTranslateMessage(pMsg);

	return CComboBox::PreTranslateMessage(pMsg);
}

bool CHexComboBox::IsHexConvertableText(LPTSTR _text)
{

	bool bPaste=true;

	for(int i=0;i<strlen(_text);i++)
	{
		char c=_text[i];
		if(!(((c>='0')&&(c<='9'))||((c>='A')&&(c<='F'))||((c>='a')&&(c<='f'))))
		{
			bPaste=false;
			break;
		}
	}
	return bPaste;
}

int CHexComboBox::SetRegistryKey(CHarmRegistry::HarmRegistryKey key)
{
	m_RegistryKey = key;
	return 1;
}

void CHexComboBox::OnDropdown() 
{
	// TODO: Add your control notification handler code here
	CString *Values;
	CString str;

	// check if m_RegistryKey was initialized 
	if (m_RegistryKey == CHarmRegistry::HARM_KEY_LAST)
		return;

	// First save the current value
	GetWindowText(str);
	CHarmRegistry::SetValue(m_RegistryKey,str);
		
	// Fill the drop-dwon list with values from the Registry
	int size = CHarmRegistry::GetValues(m_RegistryKey, &Values);
	this->ResetContent();
	for (int i = 0; i < size; i++)
	{
		AddString(Values[i]);
	}
	delete [] Values;
}

void CHexComboBox::OnKillfocus() 
{
	// TODO: Add your control notification handler code here
	CString str;
	
	// check if m_RegistryKey was initialized 
	if (m_RegistryKey == CHarmRegistry::HARM_KEY_LAST)
		return;

	GetWindowText(str);
	CHarmRegistry::SetValue(m_RegistryKey,str);
}


int CHexComboBox::LimitText(int nMaxChars)
{
	int ret;

	ret = CComboBox::LimitText(nMaxChars);
	
	if (ret != 0)  // ret != 0 in case of success
	{
		m_MaxLength = nMaxChars;
	}
	return ret;
}

int CHexComboBox::GetTextLimit(void)
{
	return m_MaxLength;
}

int CHexComboBox::GetBuffer(char *buffer, int maxBytes)
{
	CString str; 
	char c;
	int strLen;

	if (buffer == NULL)
		return 0;
	
	GetWindowText(str);
	strLen = str.GetLength();


	for (int i=0,j=0;i<(maxBytes*2);i++)
	{
		if (i>(strLen-1))
		{
			c = '0';
		}
		else
		{
			c = str.GetAt(i);
		}

		if (i%2 == 0)
		{
			// MSB
			buffer[j] = (TextToVal(c)<<4);
		}
		else
		{
			// LSB
			buffer[j] |= TextToVal(c);
			j++;
		}
	}

	return 1;
}


int CHexComboBox::SetBuffer(char *buffer,int lengthBytes)
{
	CString str;
	int BufferLen;
	char msb_c;
	char lsb_c;
	
	if (m_MaxLength == -1)
		BufferLen = lengthBytes;
	else if (lengthBytes > m_MaxLength)
		BufferLen = m_MaxLength;
	else
		BufferLen = lengthBytes;

	

	for (int i=0,j=0;i<BufferLen;i++)
	{

		msb_c = ValToText(buffer[i]>>4);
		lsb_c = ValToText(buffer[i]&0x0f);

	//	str.SetAt(++j,msb_c);
	//	str.SetAt(++j,lsb_c);
		str += msb_c;
		str += lsb_c;
	}


	SetWindowText(str);
	return 1;
}

// convert hex text to real value
char CHexComboBox::TextToVal(char c_txt)
{
	char c_val = 0;

	if ((c_txt>='0') && (c_txt<='9'))
		c_val = c_txt - '0';

	else if ((c_txt>='A') && (c_txt<='F'))
		c_val = (c_txt - 'A') + 10;
	
	else if ((c_txt>='a') && (c_txt<='f'))
		c_val = (c_txt - 'a') + 10;
			
	return c_val;

}


// convert hex text to real value
char CHexComboBox::ValToText(char c_val)
{
	char c_txt = 0;

	c_val = c_val&0x0f;

	if ((c_val>=0) && (c_val<=9))
		c_txt = c_val + '0';

	else if ((c_val>= 10) && (c_val<=15))
		c_txt = (c_val + 'A') - 10;
	
	return c_txt;

}
