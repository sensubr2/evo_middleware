SYSINIT_INITIALIZE = 1
SYSINIT_PREPARE   = 2
SYSINIT_ACTIVE    = 3
SYSINIT_PVR       = 4
SYSINIT_SHUTDOWN  = 6

#statuses for panorama
SEVERITY_NONE    = 0x0
SEVERITY_WARNING = 0x1
SEVERITY_SEVERE  = 0x2
SEVERITY_FATAL   = 0x3

def makeComponentStatus(comp_id, module, severity, status):
    s = ((comp_id & 0x3ff) << 22) | ((severity & 0x3) << 16) | ((module & 0xF) << 12) | (status & 0xFFF)
    return s
    
PANORAMA_AGENT_COMP_ID =99 # Panorama Agent

SYSINIT_STATUS_OK = 0xA400000 
PANORAMA_AGENT_STATUS_OK =                 makeComponentStatus(PANORAMA_AGENT_COMP_ID, 1, SEVERITY_NONE, 0)
PANORAMA_AGENT_STATUS_FAILURE =            makeComponentStatus(PANORAMA_AGENT_COMP_ID, 1, SEVERITY_SEVERE, 1)
PANORAMA_AGENT_STATUS_INVALID_PARAMETERS = makeComponentStatus(PANORAMA_AGENT_COMP_ID, 1, SEVERITY_SEVERE, 4)

PAN_STAT_OK								= makeComponentStatus(0, 0, SEVERITY_NONE, 0)
PAN_STAT_ERR							= makeComponentStatus(0, 0, SEVERITY_SEVERE, 1)
PAN_STAT_NOT_SUPPORTED					= makeComponentStatus(0, 0, SEVERITY_SEVERE, 2)
PAN_STAT_INVALID_ARGUMENTS				= makeComponentStatus(0, 0, SEVERITY_SEVERE, 3)
PAN_STAT_INVALID_INSTANCE_NUMBER		= makeComponentStatus(0, 0, SEVERITY_SEVERE, 4)
PAN_STAT_FAILED_TO_RETRIVE_DATA			= makeComponentStatus(0, 0, SEVERITY_SEVERE, 5)
PAN_STAT_READ_ONLY_ATTR					= makeComponentStatus(0, 0, SEVERITY_SEVERE, 6)
PAN_STAT_BUFFER_OVERFLOW				= makeComponentStatus(0, 0, SEVERITY_SEVERE, 7)

PAN_FT_FILETYPE_UNKNOWN = 0
PAN_FT_FILETYPE_DOWN_1_FIRMWARE_UPGRADE_IMAGE =1
PAN_FT_FILETYPE_DOWN_2_WEB_CONTENT =2
PAN_FT_FILETYPE_DOWN_3_FIRMWARE_UPGRADE_IMAGE =3
PAN_FT_FILETYPE_UP_1_VENDOR_CONFIGURATION_FILE =4
PAN_FT_FILETYPE_UP_2_VENDOR_LOG_FILE =5
PAN_FT_FILETYPE_LAST = 6

PAN_FT_STATUS_UNKNOWN =0
PAN_FT_STATUS_NEW =1
PAN_FT_STATUS_REQUESTED =2
PAN_FT_STATUS_STARTED =3
PAN_FT_STATUS_COMPLETED =4
PAN_FT_STATUS_APPLIED =5
PAN_FT_STATUS_FAILED =6

from xml.dom import minidom
from xml.dom import Node

def getDefaultCfg(profileName="UPC_GATEWAY"):
    DEFAULT_CFG_DICT = {}
    root=minidom.parse('framework/pan_master_config.xml')      
    pan_cfg =root.getElementsByTagName('file')[0]
    for section in pan_cfg.getElementsByTagName('section'):
        keys = {}
        for key in section.getElementsByTagName('key'):
            value = key.getAttribute('value')
            if key.getAttribute('type')=='INTEGER':
                value = int(value)
            elif key.getAttribute('type')=='STRING':
                value = '"' + value + '"'
            keys[key.getAttribute('name')]=value
        DEFAULT_CFG_DICT[section.getAttribute('name')]=keys
    #overwrite generic values with values of the relevant profile     
    profiles = root.getElementsByTagName('profile')
    for profile in profiles:
        name = profile.getAttribute('name')
        if (name == profileName):
            profilePanCfg = profile.getElementsByTagName('file')[0]
            for profileSection in profilePanCfg.getElementsByTagName('section'):
                #the whole section might be missing from the BASESET:
                if (profileSection.getAttribute('name') in DEFAULT_CFG_DICT):
                    sectionToModify = DEFAULT_CFG_DICT[profileSection.getAttribute('name')]
                else:
                    sectionToModify = {}
                for profileKey in profileSection.getElementsByTagName('key'):
                    profileValue = profileKey.getAttribute('value')
                    if profileKey.getAttribute('type')=='INTEGER':
                        profileValue = int(profileValue)
                    elif profileKey.getAttribute('type')=='STRING':
                        profileValue = '"' + profileValue + '"'
                    sectionToModify[profileKey.getAttribute('name')]=profileValue
                DEFAULT_CFG_DICT[profileSection.getAttribute('name')]=sectionToModify
    return DEFAULT_CFG_DICT
