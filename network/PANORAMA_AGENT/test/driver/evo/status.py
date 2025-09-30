def makeComponentStatus(comp_id, module, severity, status):
    s = ((comp_id & 0x3ff) << 22) | ((severity & 0x3) << 16) | ((module & 0xF) << 12) | (status & 0xFFF)
    return s

#TODO E replace that with EVO
def FUSION_STATUS_IsOk(status):
    if (status & 0x30000) == 0:
        return True
    else:
        return False


SEC_IN_MINUTE = 60
SEC_IN_HOUR = SEC_IN_MINUTE * 60
SEC_IN_DAY = SEC_IN_HOUR * 24
SEC_IN_YEAR = SEC_IN_DAY * 365
#note the zero date is [2000, 01, 01, 0, 0, 0]
def makeSystemTimeDate(timeDateList): # timeDateList is a list of the following format: [YYYY, M, D, h, m, s] all integers
    timedate = 0
    timedate = timedate + ((timeDateList[0]-2000) * SEC_IN_YEAR)
    if timeDateList[1] == 2:
        timedate = timedate + (timeDateList[1] * SEC_IN_DAY * 28)
    elif timeDateList[1] in [1,3,5,7,8,10,12]:
        timedate = timedate + (timeDateList[1] * SEC_IN_DAY * 31)
    else:
        timedate = timedate + (timeDateList[1] * SEC_IN_DAY * 30)
    timedate = timedate + (timeDateList[2] * SEC_IN_DAY)
    timedate = timedate + (timeDateList[3] * SEC_IN_HOUR)
    timedate = timedate + (timeDateList[4] * SEC_IN_MINUTE)
    timedate = timedate + timeDateList[5]
    ret = []
    ret.append(timedate)
    return ret

SEVERITY_NONE    = 0x0
SEVERITY_WARNING = 0x1
SEVERITY_SEVERE  = 0x2
SEVERITY_FATAL   = 0x3

#TODO edit this list as needed
AEM_COMP_ID           = 1 # Application Engine Management 
AUD_COMP_ID           = 2 # Audio Engine 
BEM_COMP_ID           = 3 # Back-End Management 
BN_COMP_ID            = 4 # Broadcast Notification 
BSL_COMP_ID           = 5 # Boot-Strap Loader 
CAMM_COMP_ID          = 6 # CA Module Management 
CAPPRES_COMP_ID       = 7 # Caption Presentation 
DBENGINE_COMP_ID      = 8 # Database Engine 
DIAG_COMP_ID          = 9 # Diagnostic Library 
DIAGCTL_COMP_ID       =10 # Diagnostic Controller 
FAVS_COMP_ID          =11 # Favourites 
FDM_COMP_ID           =12 # File Delivery Management 
FEM_COMP_ID           =13 # Front-End Management 
GFX_COMP_ID           =14 # Graphics Engine 
GUIDE_COMP_ID         =15 # Guide 
IPC_COMP_ID           =16 # Inter Process Communication 
MCM_COMP_ID           =17 # Media Connection Management 
MDM_COMP_ID           =18 # Media Device Management 
MEMMAN_COMP_ID        =19 # Memory Management 
MODEM_COMP_ID         =20 # Modem Management 
MPM_COMP_ID           =21 # Media Presentation Management 
MSM_COMP_ID           =22 # Media Streaming Management 
PCAT_COMP_ID          =23 # Program Catalogue 
PERIPH_COMP_ID        =24 # Peripheral Device Management 
PLANNER_COMP_ID       =25 # Planner 
PLAYER_COMP_ID        =26 # Content Player 
PREFS_COMP_ID         =27 # User Preferences 
PSCHED_COMP_ID        =28 # Program Scheduler 
REMBOOK_COMP_ID       =29 # Remote Booking 
RMF_COMP_ID           =30 # Resource Management Framework 
RMFPLUGIN_COMP_ID     =31 # Resource Management Plug-ins 
RNC_COMP_ID           =32 # Remote Notification Client 
SADP_COMP_ID          =33 # Sync Auxiliary Data Processing 
SBM_COMP_ID           =34 # System Booking Management 
SDM_COMP_ID           =35 # Software Download Management 
SEG_COMP_ID           =36 # Segmented Content Management 
SERIAL_COMP_ID        =37 # Serial Port Communication 
SFM_COMP_ID           =38 # Section Filter Management 
SIM_COMP_ID           =39 # Service Information Management 
SSM_COMP_ID           =40 # System Service Management 
SYSINIT_COMP_ID       =41 # System Init 
TMS_COMP_ID           =42 # Timesheet Management 
VGC_COMP_ID           =43 # Videoguard Client 
VGV_COMP_ID           =44 # Security Services 
VRM_COMP_ID           =45 # Viewing and Recording Management 
WIN_COMP_ID           =46 # Window Management 
SYSTEMLOCATOR_COMP_ID =47 # System Locators 
SYSTEMLANG_COMP_ID    =48 # System Language 
SYSTEMTIME_COMP_ID    =49 # System Time 
SYSTEMSTRING_COMP_ID  =50 # System String 
SYSTEMCOMMON_COMP_ID  =51 # System Common Declarations this file 
PPPD_COMP_ID          =52 # PPPD 
HTTP_COMP_ID          =53 # HTTP 
DHCP_COMP_ID          =54 # DHCP 
SPM_COMP_ID           =55 # SPM  
SC_COMP_ID            =56 # SC 
ADM_COMP_ID           =57 # ADM 
ASM_COMP_ID           =58 # ASM 
SM_COMP_ID            =59 # SM 
STATMAN_COMP_ID       =60 # STAT Management 
OFS_COMP_ID           =61 # Object File System 
RTSP_COMP_ID          =62 # RTSP 
CAPPROC_COMP_ID       =63 # Caption Processing 
SYSTEMOBJECT_COMP_ID  =64 # System Object Library 
SYSTEMCONFIG_COMP_ID  =65 # System Configuration 
SYSTEMALARM_COMP_ID   =66 # System Alarm 
VODCLIENT_COMP_ID     =67 # VOD Client 
PREMIEREUTIL_COMP_ID  =68 # PremierUtil 
SRM_COMP_ID           =69 # SRM 
DAL_COMP_ID           =70 # DAL 
SYSTEMUTIL_COMP_ID    =71 # System Util 
SSL_COMP_ID           =72 # SSL 
NCM_COMP_ID           =73 # Network Connection Manager 
SOFTUPMAN_COMP_ID     =74 # Software Update Manager 
PDM_COMP_ID           =75 # Peripheral Device Manager 
ATG_COMP_ID           =76 # Anytime Guide 
DLM_COMP_ID           =77 # Download manager 
OIGC_COMP_ID          =78 # OIGC 
CTM_COMP_ID           =79 # Content Transfer Manager 
BOOKMAN_COMP_ID       =80 # Booking Manager 
UAM_COMP_ID           =81 # User Activity Monitor 
FAS_COMP_ID           =82 # FAS 
NFHTMLPROXY_COMP_ID   =83 # NFHTMLPROXY 
BSFLASHPROXY_COMP_ID  =84 # BSFLASHPROXY 
DARWIN_TXTPROXY_COMP_ID  =85 # Teletext features
ZLIB_COMP_ID          =86 # ZLIB
WLM_COMP_ID           =87 # Wireless LAN Management 
SCM_COMP_ID           =88 # SCM 
HTTPSERVER_COMP_ID	  =89 # HTTPSERVER 
MHC_COMP_ID	          =90 # MHC 
UPNP_COMP_ID	      =91 # UPNP 
CMDC_COMP_ID          =92 # CMDC Client 
GSA_COMP_ID           =93 # GSA 
ATM_COMP_ID           =94 # ATM 
CA_KERNEL_COMP_ID     =95 # CA Kernel 
SYSTEMCOUNTRY_COMP_ID =96 # SYSTEMCOUNTRY 
SDV_COMP_ID           =97 # Switched Digital Video
PANORAMA_AGENT_COMP_ID =98 # Panorama Agent
CPTC_COMP_ID          = 1000
INTEGRATION_TOOLBOX_COMP_ID = 1001
DMS_COMP_ID           = 1002
CMS_COMP_ID           = 1003
IS_A_COMP_ID          = 1004
IS_B_COMP_ID          = 1005
MS_1_1_COMP_ID        = 1006
MS_1_2_COMP_ID        = 1007
MS_2_0_COMP_ID        = 1008 #Replaced by MSH_COMP_ID 
PS_A_COMP_ID          = 1009
USM_COMP_ID           = 1010
MSH_COMP_ID           = 1011




#TODO edit this list as needed


FOO_API_STATUS_OK                   = makeComponentStatus(PANORAMA_AGENT_COMP_ID, 0, SEVERITY_NONE, 0)
FOO_API_STATUS_FAILURE              = makeComponentStatus(PANORAMA_AGENT_COMP_ID, 0, SEVERITY_SEVERE, 1) 


#UAM
UAM_IF_UNDEF = 0

UAM_API_STATUS_OK                   = makeComponentStatus(UAM_COMP_ID, UAM_IF_UNDEF, SEVERITY_NONE, 0)
UAM_API_STATUS_FAILURE              = makeComponentStatus(UAM_COMP_ID, UAM_IF_UNDEF, SEVERITY_SEVERE, 1) 
UAM_API_STATUS_WRONG_PARAM          = makeComponentStatus(UAM_COMP_ID, UAM_IF_UNDEF, SEVERITY_SEVERE, 8)
UAM_API_STATUS_QUEUE_FULL           = makeComponentStatus(UAM_COMP_ID, UAM_IF_UNDEF, SEVERITY_SEVERE, 9)
UAM_API_STATUS_NOT_INITIALIZED      = makeComponentStatus(UAM_COMP_ID, UAM_IF_UNDEF, SEVERITY_SEVERE, 10)
UAM_API_STATUS_END_OF_PAYLOAD       = makeComponentStatus(UAM_COMP_ID, UAM_IF_UNDEF, SEVERITY_SEVERE, 11)

#RMF
RMF_QUOTA_IF_ID = 5
RMF_QUOTA_STATUS_OK				 = makeComponentStatus(	RMF_COMP_ID, RMF_QUOTA_IF_ID, SEVERITY_NONE,   0)
RMF_QUOTA_STATUS_FAILURE		 = makeComponentStatus(	RMF_COMP_ID, RMF_QUOTA_IF_ID, SEVERITY_SEVERE, 1)
RMF_QUOTA_STATUS_UNKNOWN_QUOTA	 = makeComponentStatus(	RMF_COMP_ID, RMF_QUOTA_IF_ID, SEVERITY_SEVERE, 2)
RMF_QUOTA_STATUS_CANT_ALLOCATE	 = makeComponentStatus(	RMF_COMP_ID, RMF_QUOTA_IF_ID, SEVERITY_SEVERE, 3)
RMF_QUOTA_STATUS_ILLEGAL_HANDLE  = makeComponentStatus(	RMF_COMP_ID, RMF_QUOTA_IF_ID, SEVERITY_SEVERE, 4)
RMF_QUOTA_STATUS_LISTENER_CRITERIA_UNDEF  = makeComponentStatus(RMF_COMP_ID, RMF_QUOTA_IF_ID, SEVERITY_SEVERE, 5)
RMF_QUOTA_STATUS_ILLEGAL_RUN_LEVEL  = makeComponentStatus(RMF_COMP_ID, RMF_QUOTA_IF_ID, SEVERITY_SEVERE, 6)

#RNC
RNC_CFG_IF_ID = 2
RNC_CFG_STATUS_OK                = makeComponentStatus( RNC_COMP_ID, RNC_CFG_IF_ID, SEVERITY_NONE, 0)
