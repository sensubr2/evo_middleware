// CatalogDisplayPage.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "event_display_page.h"

extern "C" {}

IMPLEMENT_DYNAMIC(CEventDisplayPage, CPropertyPage)

/*================================================================================*/
CEventDisplayPage::CEventDisplayPage() : CPropertyPage()
{
	m_MaxNumber = MAX_EVENTS_NUMBER;
	m_MaxActualNumber = 0;
}

/*================================================================================*/
CEventDisplayPage::CEventDisplayPage(XUSHORT Idd) : CPropertyPage(Idd)
{
	m_MaxNumber = MAX_EVENTS_NUMBER;
	m_MaxActualNumber = 0;
}

/*================================================================================*/
CEventDisplayPage::~CEventDisplayPage()
{
}

/*================================================================================*/
void CEventDisplayPage::SetMaxItems(XUSHORT MaxItems)
{
	m_MaxNumber = MaxItems ;
}

/*================================================================================*/
XSTATUS  CEventDisplayPage::UpdateListData(int index)
{
	XSTATUS	status = XSTATUS_OK;
	int i=0;

	m_EventListProgress.SetPos(0);
	
	XUSHORT max_items = GetMaxItems(); 
  
	SetMaxItems(max_items);
	status = PreUpdateAction();
	if ((XSTATUS_OK == status)&&(max_items!=0))
	{
		for(i=0;(i <  m_MaxNumber )&&(XSTATUS_OK == status);i++)
		{
			m_EventListProgress.SetPos((100/max_items)*i);
		    status = UpdateDataItem(i);
		}
		m_EventListProgress.SetPos(100);		
	}
	
	m_MaxActualNumber = max_items;
	return status;
}

/*================================================================================*/
XSTATUS CEventDisplayPage::DisplayListData()
{
   XSTATUS	status = XSTATUS_OK;
   XULONG	index = 0;
   XULONG max_items = GetMaxActualItems();
   m_EventListCtrl->DeleteAllItems(); 
   for(index = 0;((index < max_items) && (XSTATUS_OK == status)); ++index )
   {
      status = DisplayDataItem((XUSHORT)index); 	  
   }

   if (m_EventListCtrl->GetSelectionMark() == -1)
      m_EventListCtrl->SetSelectionMark(0);
   
   m_EventListCtrl->SetItemState(0, LVIS_SELECTED, LVIS_SELECTED | LVIS_FOCUSED);
   m_EventListCtrl->EnsureVisible(0, FALSE);

   /* display the events */
   UpdateData(FALSE);
	return status;

}

/*================================================================================*/
XSTATUS CEventDisplayPage::PreUpdateAction()
{
	return XSTATUS_OK;
}

/*================================================================================*/
XSTATUS CEventDisplayPage::PostUpdateAction()
{
	return XSTATUS_OK;
}

/*================================================================================*/
void CEventDisplayPage::SetEventTimeToString(CString &str,CEventData &event)
{
	event.SetEventTimeToString(str);
}

/*================================================================================*/
void CEventDisplayPage::DisplayTitles()
{
	m_EventListCtrl->InsertColumn(1, "Name",		LVCFMT_LEFT, 120);
	m_EventListCtrl->InsertColumn(2, "Start Time",LVCFMT_LEFT, 120);	
	m_EventListCtrl->InsertColumn(3, "Duration",	LVCFMT_LEFT, 80);	
	DisplaySpecificTitles();
}

/*================================================================================*/
bool  CEventDisplayPage::CheckDisplay(int index)
{
   bool valid = true;
   return valid;
}

/*================================================================================*/
XULONG CEventDisplayPage::GetMaxActualItems()
{
   return m_MaxActualNumber; 
}

/*================================================================================*/
XSTATUS  CEventDisplayPage::UpdateDataItem(XUSHORT index)
{
   XSTATUS status = XSTATUS_OK;
   return status;
}

/*================================================================================*/
XSTATUS   CEventDisplayPage::DisplayDataItem(XUSHORT index)
{
   XSTATUS status = XSTATUS_OK;
   return status;
}

/*================================================================================*/
void CEventDisplayPage::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
}

/*================================================================================*/
void CEventDisplayPage::DisplaySpecificTitles()
{
}

/*================================================================================*/
BOOL CEventDisplayPage::OnInitDialog()
{
	if (CPropertyPage::OnInitDialog())
	{
		m_EventListProgress.SetRange(0, 1000);
		return TRUE;
	}
	return FALSE;
}

/*================================================================================*/
void CEventDisplayPage::SetMaxEvents(UINT mEvents)
{
	m_MaxNumber = mEvents;
}
