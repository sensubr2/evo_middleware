// PVRFunctions.cpp : implementation file
//

#include "stdafx.h"
#include "testappl.h"
#include "pvr_functions.h"
#include "log.h"
#include "testappl_dlg.h"

extern "C" {
}

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#if defined (XTVSER_CONFIG_PROJECT_MOR)
#define     SPEED_START_INDEX 5
#define MAX_SPEED_INDEX 11
#else
#define    SPEED_START_INDEX 4
#define MAX_SPEED_INDEX 9
#endif


int current_speed_index;
XLONG current_speed;
int		speed_array[MAX_SPEED_INDEX];

/////////////////////////////////////////////////////////////////////////////
// CPVRFunctions property page

IMPLEMENT_DYNCREATE(CPVRFunctions, CPropertyPage)

CPVRFunctions::CPVRFunctions() : CPropertyPage(CPVRFunctions::IDD)
{
	//{{AFX_DATA_INIT(CPVRFunctions)
	m_SetPositionOffset = -1;
	m_SetLiveSpeed = 0;
	m_SetPlaySpeed = 0;
	m_SetPositionMS = 0;
	m_Message = _T("");
	m_SpeedEdit = 0;
	m_PlaySpeedEdit = 0;
	m_MessagePlayback = _T("");

	//}}AFX_DATA_INIT
}

CPVRFunctions::~CPVRFunctions()
{
}

void CPVRFunctions::DoDataExchange(CDataExchange* pDX)
{
	CPropertyPage::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CPVRFunctions)
	DDX_Control(pDX, IDC_STOPLIVE2, m_StopLiveDummy);
	DDX_Control(pDX, IDC_LIVESPEED, m_LiveSpeed);
	DDX_CBIndex(pDX, IDC_SETPOSITIONCOMBO, m_SetPositionOffset);
	DDX_Text(pDX, IDC_SETPOSITIONMS, m_SetPositionMS);
	DDX_Text(pDX, IDC_MESSAGE, m_Message);
        DDX_Text(pDX, IDC_MESSAGE4, m_MessagePlayback);
	DDX_Text(pDX, IDC_SPEEDEDIT, m_SpeedEdit);
	DDX_Control(pDX, IDC_SPEEDEDIT, c_LiveSpeedEdit);
	DDV_MinMaxInt(pDX, m_SpeedEdit, -30000, 30000);
	DDX_Text(pDX, IDC_PLAYSPEEDEDIT, m_PlaySpeedEdit);
	DDX_Control(pDX, IDC_PLAYSPEEDEDIT, c_PlaySpeedEdit);
	DDV_MinMaxInt(pDX, m_PlaySpeedEdit, -30000, 30000);
	DDX_Control(pDX, IDC_STARTRB, m_StartRB);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CPVRFunctions, CPropertyPage)
	//{{AFX_MSG_MAP(CPVRFunctions)
	ON_BN_CLICKED(IDC_BOOKCURRENT, OnBookcurrent)
	ON_BN_CLICKED(IDC_FF, OnFf)
	ON_BN_CLICKED(IDC_LIVEPAUSE, OnLivepause)
	ON_BN_CLICKED(IDC_PAUSE, OnPause)
	ON_BN_CLICKED(IDC_PLAY, OnPlay)
	ON_BN_CLICKED(IDC_REW, OnRew)
	ON_BN_CLICKED(IDC_SAVEFROMRB, OnSavefromrb)
	ON_BN_CLICKED(IDC_SETPOSITION, OnSetposition)
	ON_BN_CLICKED(IDC_STARTRB, OnStartrb)
	ON_BN_CLICKED(IDC_STOP, OnStop)
	ON_BN_CLICKED(IDC_STOPLIVE, OnStoplive)
	ON_BN_CLICKED(IDC_STOPRB, OnStoprb)
	ON_BN_CLICKED(IDC_BACKTOLIVE, OnBacktolive)
	ON_BN_CLICKED(IDC_LIVESPEED, OnLivespeed)
	ON_BN_CLICKED(IDC_STOPLIVE2, OnStoplive2)
	ON_EN_CHANGE(IDC_SPEEDEDIT, OnChangeSpeededit)
	ON_BN_CLICKED(IDC_PLAYSPEED, OnPlayspeed)
	ON_WM_SHOWWINDOW()
	ON_BN_CLICKED(IDC_FFRB, OnFFrb)
	ON_BN_CLICKED(IDC_REWRB, OnRewRB)
	ON_BN_CLICKED(IDC_PLAYRB, OnPlayRB)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()


//=============================================================================
//called when pvr_functions dialog is open
//=============================================================================
BOOL CPVRFunctions::OnInitDialog()
{

	CDialog::OnInitDialog();

#if defined (XTVSER_CONFIG_PROJECT_MOR)

	#if defined(PROJECT_ASTRO)
	speed_array [0] = -32000;										
	#else
	speed_array [0] = -30000;
	#endif
	speed_array [1] = -16000;
	speed_array [2] = -8000;
	speed_array [3] = -4000;
	speed_array [4] = -2000;
	speed_array [5] = 1000; //SPEED_START_INDEX 5
	speed_array [6] = 2000;
	speed_array [7] = 4000;
	speed_array [8] = 8000;
	speed_array [9] = 16000;
	#if defined(PROJECT_ASTRO)
	speed_array [10] = 32000;
	#else
	speed_array [10] = 30000;
	#endif
#else
	speed_array [0] = -30000;
	speed_array [1] = -12000;
	speed_array [2] = -6000;
	speed_array [3] = -2000;
	speed_array [4] = 1000; //SPEED_START_INDEX 4
	speed_array [5] = 2000; 
	speed_array [6] = 6000;
	speed_array [7] = 12000;
	speed_array [8] = 30000;

#endif

	c_LiveSpeedEdit.EnableWindow (FALSE);
	c_PlaySpeedEdit.EnableWindow(FALSE);
	
	return TRUE;
}

/************************** internal functions *****************************/

int CPVRFunctions::GetIndexBySpeedValue (XLONG speed){
     int i;
 
	 for (i=0; speed_array[i] != speed && i < MAX_SPEED_INDEX; i++);

	 if (i == MAX_SPEED_INDEX){
		 if (current_speed_index == MAX_SPEED_INDEX){
				updateMessagePlayback("WRONG SPEED!!!!!!", 4);
				current_speed_index = SPEED_START_INDEX;	
			}
		 
		 return SPEED_START_INDEX;
	 }
	 return i; 
}
/************************** end internal functions *************************/

/////////////////////////////////////////////////////////////////////////////
// CPVRFunctions message handlers

/*---------------------------------------------------------------------------*/
void CPVRFunctions::OnShowWindow ( BOOL bShow, UINT nStatus ) 
/*!<
  \Description: 
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
    XBOOL is_playback;//JU@NDS

	CDialog::OnShowWindow ( bShow, nStatus ) ;
    updateMessage("");

	if (bShow){// we enter the window
   
		XAPP_PLAY_IsActive(&is_playback);
	
		if (is_playback){
			m_StartRB.EnableWindow (FALSE);
			 //TO ADD OTHER BUTTONS!!!!!!!!!!!!!!!!!!
			XAPP_PLAY_GetSpeed (&current_speed);  
			current_speed_index = GetIndexBySpeedValue (current_speed);
			updateMessagePlayback("Current speed", 1);
		}

		XAPP_RB_IsPlayBackActive(&is_playback);
		if (is_playback){
			 //TO ADD OTHER BUTTONS!!!!!!!!!!!!!!!!!!
			XAPP_RB_GetSpeed (&current_speed);  
			current_speed_index = GetIndexBySpeedValue (current_speed);
			updateMessagePlayback("Current RB speed", 1);
		}
	}else{ //We leave the window and need to return init state of all buttons
       m_StartRB.EnableWindow (TRUE);
	   //TO ADD OTHER BUTTONS!!!!!!!!!!!!!!!!!!
	}
    
	UpdateData ( FALSE );
}


void CPVRFunctions::OnBookcurrent() 
{
	UpdateData();
	updateMessage("Booking, please wait");

	theApp.GetSchedPage()->OnRecord();
	
	updateMessage("");
}

/*---------------------------------------------------------------------------*/
void CPVRFunctions::OnLivepause() 
{
	XSTATUS status ; 
	
	UpdateData();
	updateMessage("Live Pause, please wait");
	
	status = XAPP_RB_LivePause () ;
	
	if (status == XSTATUS_OK){
		current_speed = FILE_SPEED_PAUSE ;  
		current_speed_index = MAX_SPEED_INDEX; //Illegal index
		updateMessagePlayback("Live Pause: current speed", 1);
	} 

	updateMessage("");
}

/*---------------------------------------------------------------------------*/
void CPVRFunctions::OnSavefromrb() 
{
	UpdateData();
	updateMessage("SFRB, please wait");

	theApp.GetSchedPage()->OnSaverb();
	 
	updateMessage("");
}

/*---------------------------------------------------------------------------*/
void CPVRFunctions::OnStartrb() 
{
	XSTATUS status ;
	XDURATION duration;

	UpdateData();
	updateMessage("Start RB, please wait");
	
	status =  XAPP_SETUP_GetReviewBufferDuration (&duration);
	if (duration > 0){
	status = XAPP_RB_Start () ;
	}else{ 
		AfxMessageBox ( "RB Off", MB_OK ) ;
	}

	updateMessage("");
}

/*---------------------------------------------------------------------------*/
void CPVRFunctions::OnStoprb() 
{
	XSTATUS status ;

	UpdateData();
	updateMessage("Stop RB, please wait");

	status = XAPP_RB_Stop () ;
	#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad:Added support for new 37 API
  	status=CleanReviewBuffer();
	#endif

	updateMessage("");
}

/*---------------------------------------------------------------------------*/
void CPVRFunctions::SetSpeed(int speed, int destination)
{
	XSTATUS status ; 

	UpdateData();
	updateMessage("Set speed, please wait");

	status = XAPP_PLAY_SetSpeed ( speed ) ; 

	updateMessage("");
}

/*---------------------------------------------------------------------------*/
void CPVRFunctions::OnPlay() 
{
	int dest;

	UpdateData();
	updateMessage("Play, please wait");

	dest = theApp.GetAppWindow()->GetDestination();
	SetSpeed(FILE_SPEED_NORMAL_PLAY, dest);
	
	current_speed = FILE_SPEED_NORMAL_PLAY;
    current_speed_index = SPEED_START_INDEX;
	
	updateMessagePlayback("Current speed", 1);
}

/*---------------------------------------------------------------------------*/
void CPVRFunctions::OnStop() 
{
	
	UpdateData();
	updateMessage("Stop playback, please wait");

	StopPlayback();
	updateMessagePlayback("Playback is stopped", 4);
	
	updateMessage("");
}

/*---------------------------------------------------------------------------*/
void CPVRFunctions::OnFf() 
{
	int dest;
	
	UpdateData();
	updateMessage("FF, please wait");

	dest = theApp.GetAppWindow()->GetDestination();

    XAPP_PLAY_GetSpeed (&current_speed);  

	if (current_speed == FILE_SPEED_PAUSE){ //JU@NDS the case of Puase or EOF
      	current_speed_index = SPEED_START_INDEX+1;
	}else{
	   current_speed_index++; 
	}

	if (current_speed_index < MAX_SPEED_INDEX){
	    current_speed = speed_array[current_speed_index];
		SetSpeed(current_speed, dest);	
	}else{
		current_speed_index--;
		updateMessagePlayback("FF reached the MAX speed", 3);
        return;
	}

	XAPP_PLAY_GetSpeed (&current_speed); // to check if we still in EOF
	  if (current_speed == FILE_SPEED_PAUSE){ //even afer setting of speed we have speed 0 because of EOF
	      current_speed_index--;
          updateMessagePlayback("FF reached the EOF", 4);
	  }else{
		   updateMessagePlayback("Current speed", 1);  //regular speed
	  }
	
	updateMessage("");
	UpdateData ( FALSE );
}

/*---------------------------------------------------------------------------*/
void CPVRFunctions::OnRew() 
{
	int dest;

	UpdateData();
	updateMessage("Rewind, please wait");

	dest = theApp.GetAppWindow()->GetDestination();

	 XAPP_PLAY_GetSpeed (&current_speed);  

	if (current_speed == FILE_SPEED_PAUSE){ //JU@NDS the case of Puase or BOF
      	current_speed_index = SPEED_START_INDEX-1;
	}else{
	   current_speed_index--; 
	}
    
	if (current_speed_index >= 0){
		current_speed = speed_array[current_speed_index];
		SetSpeed(current_speed, dest);
	}else{
		current_speed_index++;
		updateMessagePlayback("REW reached the MAX speed", 2);
        return;
	}
   
	 XAPP_PLAY_GetSpeed (&current_speed); // to check if we still in BOF
	  if (current_speed == FILE_SPEED_PAUSE){ //even afer setting of speed we have speed 0 because of BOF
	      current_speed_index++;
          updateMessagePlayback("REW reached the BOF", 4);
	  }else{
		   updateMessagePlayback("Current speed", 1);  //regular speed
	  }

	updateMessage("");
	UpdateData ( FALSE );
}

/*---------------------------------------------------------------------------*/
void CPVRFunctions::OnPause() 
{

	XSTATUS status ;

	updateMessage("Pause, please wait");
	
	status = XAPP_PLAY_Pause () ;
	current_speed = FILE_SPEED_PAUSE ;
    current_speed_index = MAX_SPEED_INDEX; //Illegal index
	updateMessagePlayback("Pause: current speed", 1);

	updateMessage("");
}

/*---------------------------------------------------------------------------*/
void CPVRFunctions::OnSetposition() 
{	

	XSTATUS status ;

	UpdateData();
	updateMessage("Set position, please wait");
	
	status = XAPP_PLAY_SetPosition ( (XPOSITION_OFFSET) m_SetPositionOffset, m_SetPositionMS ) ;		

	updateMessage ("") ;
}

/*---------------------------------------------------------------------------*/
void CPVRFunctions::OnStoplive() 
{
	XSTATUS status;

	UpdateData();
	updateMessage("Stop live, please wait");

	status = XAPP_LIVE_Stop();
	#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad:support for new 37 API
  	status=CleanReviewBuffer();
	#endif

	updateMessage("");
}

/*---------------------------------------------------------------------------*/
void CPVRFunctions::SetRBSpeed(int speed, int destination) 
{

	XSTATUS status;

	updateMessage("Set RB speed, please wait");
	status = XAPP_RB_SetSpeed(speed);

	updateMessage("");
}

/*---------------------------------------------------------------------------*/
void CPVRFunctions::StopLive(int dest)
{
	OnStoplive();
}

/*---------------------------------------------------------------------------*/
void CPVRFunctions::OnBacktolive() 
{
	XSTATUS status ; 

	updateMessage ( "Catch up to live, please wait" ) ;

	status = XAPP_RB_CatchUpToLive () ; 
	updateMessagePlayback("", 4);
	updateMessage("");
}

/*---------------------------------------------------------------------------*/
void CPVRFunctions::OnLivespeed() 
{

	XSTATUS status ;

	UpdateData();

	updateMessage("set RB speed, please wait");

	if (speed_array[m_SetLiveSpeed] != 99999)//other
		status = XAPP_RB_SetSpeed (speed_array[m_SetLiveSpeed]);
	else
	status = XAPP_RB_SetSpeed (m_SpeedEdit) ;

	updateMessage("");
}
/*--------------------------------------------------------------------------------------*/
void CPVRFunctions::OnSelchangeLiveSpeed ( void ) 
/*!<
  \Description: When selecting 'other' as live speed, enable the live speed text box.
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{  	
	UpdateData();

	c_LiveSpeedEdit.EnableWindow (FALSE);

	if (speed_array[m_SetLiveSpeed] == 99999)//other
		c_LiveSpeedEdit.EnableWindow (TRUE);
	
}
/*--------------------------------------------------------------------------------------*/
void CPVRFunctions::OnSelchangePlaySpeed ( void ) 
/*!<
  \Description: When selecting 'other' as play speed, enable the play speed text box.
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{  	
	UpdateData();

	c_PlaySpeedEdit.EnableWindow (FALSE);
	
	if (speed_array[m_SetPlaySpeed] == 99999)//other
		c_PlaySpeedEdit.EnableWindow (TRUE);
	
}

/*---------------------------------------------------------------------------*/
void CPVRFunctions::updateMessage ( CString msg )
/*!<
  \Description: Sets the information string to be the given one, and displays 
				it in the PVRFunctions tab
  \Parameters: 			   
	  \- msg		- the message to be set 		
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	m_Message = msg;
	UpdateData ( XFALSE ) ;
}

/*---------------------------------------------------------------------------*/
void CPVRFunctions::updateMessagePlayback ( CString msg, int type )
/*!<
  \Description: Sets the information string to be the given one, and displays 
				it in the PVRFunctions tab in Current Mode of Playback
  \Parameters: 			   
	  \- msg		- the message to be set 		
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	char messageString [200];

	switch (type){
		case 1:  //to print speed
			sprintf_s(messageString, sizeof(messageString), "%s %d", msg, current_speed);
			break;
		case 2: //REW
			sprintf_s(messageString, sizeof(messageString), "%s %d", msg, speed_array[current_speed_index]);
			break;
		case 3: //FF
			sprintf_s(messageString, sizeof(messageString), "%s %d", msg, speed_array[current_speed_index]);
			break;
		case 4: //Simple string
			strcpy_s(messageString, sizeof(messageString),msg);
			break;
	}

	m_MessagePlayback = messageString;
	UpdateData ( XFALSE ) ;
}


/*---------------------------------------------------------------------------*/
void CPVRFunctions::StopLiveViewing ()
/*!<
  \Description: Stops the live viewing. This function does not involve the GUI
				in any way, so it can be called before the initialization of the
				PVRFunctions tab (i.e from the SchedPage tab)
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ; 

	status = XAPP_LIVE_Stop () ; 
	#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad:Support for new 37 API
  	status=CleanReviewBuffer();
	#endif
}


/*---------------------------------------------------------------------------*/
void CPVRFunctions::StopRB()
/*!<
  \Description: Stops the RB. This function does not involve the GUI
				in any way, so it can be called before the initialization of the
				PVRFunctions tab (i.e from the SchedPage tab)
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS status;

	status = XAPP_RB_Stop ();

	#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad:support for new 37 API
  	status=CleanReviewBuffer();
	#endif
}


/*---------------------------------------------------------------------------*/
void CPVRFunctions::StopPlayback()
/*!<
  \Description: Stops the currnet playback. This function does not involve the GUI
				in any way, so it can be called before the initialization of the
				PVRFunctions tab (i.e from the SchedPage tab)
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS status ; 
	status = XAPP_PLAY_Stop () ; 
}


/*---------------------------------------------------------------------------*/
void CPVRFunctions::StartRB()
/*!<
  \Description: Starts a RB on the current live. This function does not involve the GUI
				in any way, so it can be called before the initialization of the
				PVRFunctions tab (i.e from the SchedPage tab)
  \Parameters: 			   
	  \- None
  \Returns: None 
\*---------------------------------------------------------------------------*/
{
	XSTATUS status;

	status = XAPP_RB_Start();
}

/***************************************/
void CPVRFunctions::OnStoplive2() 
{	
	XSTATUS status ; 

	status = XAPP_LIVE_Stop () ; 

	#ifdef XTVSER_CONFIG_RB_CLEAN_LATER	//Snigdhad:Support for new 37 API
  	status=CleanReviewBuffer();
	#endif
}


void CPVRFunctions::OnChangeSpeededit() 
{
	// TODO: If this is a RICHEDIT control, the control will not
	// send this notification unless you override the CPropertyPage::OnInitDialog()
	// function and call CRichEditCtrl().SetEventMask()
	// with the ENM_CHANGE flag ORed into the mask.
	
	// TODO: Add your control notification handler code here
	
}

void CPVRFunctions::OnPlayspeed() 
{
	XSTATUS status ;

	UpdateData();

	updateMessage("set Play speed, please wait");

	if (speed_array[m_SetPlaySpeed] != 99999)//other
		status = XAPP_PLAY_SetSpeed (speed_array[m_SetPlaySpeed]);
	else
	status = XAPP_PLAY_SetSpeed (m_PlaySpeedEdit) ;

	updateMessage("");
	
}


/*---------------------------------------------------------------------------*/
void CPVRFunctions::OnPlayRB() 
{
	int dest;
	
	UpdateData();
	updateMessage("Play RB, please wait");

	XAPP_RB_SetSpeed(FILE_SPEED_NORMAL_PLAY);

	current_speed = FILE_SPEED_NORMAL_PLAY;
    current_speed_index = SPEED_START_INDEX;
	
	updateMessagePlayback("Current RB speed", 1);
}


/*---------------------------------------------------------------------------*/
void CPVRFunctions::OnFFrb() 
{
	int dest;
	XBOOL rb_playback;
	
	UpdateData();
	updateMessage("FF, please wait");

	XAPP_RB_IsPlayBackActive(&rb_playback);

	if (rb_playback){ //There is RB playback already with some speed
    XAPP_RB_GetSpeed (&current_speed);  
	}else{
       updateMessagePlayback("There is live, FF of RB isn't enabled!", 4);
        return;
	}

	if (current_speed == FILE_SPEED_PAUSE){ //JU@NDS the case of Puase or EOF
      	current_speed_index = SPEED_START_INDEX+1;
	}else{
	   current_speed_index++; 
	}

	if (current_speed_index < MAX_SPEED_INDEX){
	    current_speed = speed_array[current_speed_index];
		XAPP_RB_SetSpeed(current_speed);	
	}else{
		current_speed_index--;
		updateMessagePlayback("FF reached the MAX speed", 3);
        return;
	}
    
	 XAPP_RB_GetSpeed (&current_speed); // to check if we still in EOF
	  if (current_speed == FILE_SPEED_PAUSE){ //even afer setting of speed we have speed 0 because of EOF
	      current_speed_index--;
          updateMessagePlayback("FF reached the EOF", 4);
	  }else{
		   updateMessagePlayback("Current RB speed", 1);  //regular speed
	  }

	updateMessage("");
	UpdateData ( FALSE );
}

/*---------------------------------------------------------------------------*/
void CPVRFunctions::OnRewRB() 
{
	int dest;
    XBOOL rb_playback;

	UpdateData();
	updateMessage("Rewind, please wait");

	XAPP_RB_IsPlayBackActive(&rb_playback);
	if (rb_playback){ //There is RB playback already with some speed
	 XAPP_RB_GetSpeed (&current_speed);  
	}else{
        current_speed = FILE_SPEED_PAUSE;  //We start RB playback and REW should be from LP speed
	} 

	if (current_speed == FILE_SPEED_PAUSE){ //JU@NDS the case of Puase or BOF or start of RB playback  from live by REW
      	current_speed_index = SPEED_START_INDEX-1;
	}else{
	   current_speed_index--; 
	}

	if (current_speed_index >= 0){
		current_speed = speed_array[current_speed_index];
		XAPP_RB_SetSpeed(current_speed);
	}else{
		current_speed_index++;
		updateMessagePlayback("REW reached the MAX speed", 2);
        return;
	}

	XAPP_RB_GetSpeed (&current_speed); // to check if we still in BOF
	  if (current_speed == FILE_SPEED_PAUSE){ //even afer setting of speed we have speed 0 because of BOF
	      current_speed_index++;
          updateMessagePlayback("REW reached the BOF", 4);
	  }else{
		   updateMessagePlayback("Current RB speed", 1);  //regular speed
	  }

	updateMessage("");
	UpdateData ( FALSE );
}


