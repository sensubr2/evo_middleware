	/*don't change the value as it is in sync with keyconfigurator plug-in & system*/
    /*color keys*/
	var VK_RED      = 403;
	var VK_GREEN    = 404;
	var VK_YELLOW   = 405;
	var VK_BLUE     = 406;
	
	/*navigation keys*/
	var VK_LEFT     = 37;
	var VK_UP       = 38;
	var VK_RIGHT    = 39;
	var VK_DOWN     = 40;
	var VK_ENTER    = 10;
	
	/*numeric keys*/
	var VK_0        = 48;
	var VK_1        = 49;
	var VK_2        = 50;
	var VK_3        = 51;
	var VK_4        = 52;
	var VK_5        = 53;
	var VK_6        = 54;
	var VK_7        = 55;
	var VK_8        = 56;
	var VK_9        = 57;
	
	/*trick mode key*/
	var VK_PLAY     = 415;
	var VK_PAUSE    = 19;
	var VK_STOP     = 413;
	var VK_FAST_FWD = 417;
	var VK_REWIND   = 412;
	
	/*back key*/
	var VK_BACK_ESCAPE = 27;
	var VK_BACK_SPACE = 8;
	var VK_BACK       = 461;	
	
	var VK_TELETEXT = 459;
	
	
	
	

	
	

	function listofconsumedkeybyapp()
	{
		var keyList = new Array();
		keyList[0] = KeyEventConfigurator.KEY_EVENT_LEFT;
        keyList[1] = KeyEventConfigurator.KEY_EVENT_UP;
        keyList[2] = KeyEventConfigurator.KEY_EVENT_RIGHT;
        keyList[3] = KeyEventConfigurator.KEY_EVENT_DOWN;
        keyList[4] = KeyEventConfigurator.KEY_EVENT_0;
        keyList[5] = KeyEventConfigurator.KEY_EVENT_1;
        keyList[6] = KeyEventConfigurator.KEY_EVENT_2;
        keyList[7] = KeyEventConfigurator.KEY_EVENT_3;
        keyList[8] = KeyEventConfigurator.KEY_EVENT_4;
        keyList[9] = KeyEventConfigurator.KEY_EVENT_5;
        keyList[10] = KeyEventConfigurator.KEY_EVENT_6;
        keyList[11] = KeyEventConfigurator.KEY_EVENT_7;
        keyList[12] = KeyEventConfigurator.KEY_EVENT_8;
        keyList[13] = KeyEventConfigurator.KEY_EVENT_9;		
        keyList[14] = KeyEventConfigurator.KEY_EVENT_BLUE;
        keyList[15] = KeyEventConfigurator.KEY_EVENT_ENTER;
        keyList[16] = KeyEventConfigurator.KEY_EVENT_REWIND;
        keyList[17] = KeyEventConfigurator.KEY_EVENT_PLAY;
        keyList[18] = KeyEventConfigurator.KEY_EVENT_PAUSE;
        keyList[19] = KeyEventConfigurator.KEY_EVENT_STOP;
        keyList[20] = KeyEventConfigurator.KEY_EVENT_FASTFORWARD; 
        keyList[21] = KeyEventConfigurator.KEY_EVENT_BACK;
        keyList[22] = KeyEventConfigurator.KEY_EVENT_ESCAPE;
        keyList[23] = KeyEventConfigurator.KEY_EVENT_BACK_SPACE;
 
    		 
		KeyEventConfigurator.registerKeyEventList(keyList);		

	}

	
	function listofnonconsumedkey()
	{
		var keyListNotConsumed = new Array();
		keyListNotConsumed[0] = "	KEY_EVENT_HELP \t";
        keyListNotConsumed[1] = "	KEY_EVENT_GUIDE \t";
        keyListNotConsumed[2] = "	KEY_EVENT_MENU \t";
        keyListNotConsumed[3] = "	KEY_EVENT_TV_RADIO \t";
        keyListNotConsumed[4] = "	KEY_EVENT_CHANNEL_DN \t";
        keyListNotConsumed[5] = "	KEY_EVENT_CHANNEL_UP \t";
        keyListNotConsumed[6] = "	KEY_EVENT_OPT \t";
        keyListNotConsumed[7] = "	KEY_EVENT_INFO \t";
        keyListNotConsumed[8] = "	KEY_EVENT_TEXT \t";
        keyListNotConsumed[9] = "	KEY_EVENT_ARCHIV \t";
        keyListNotConsumed[10] = "	KEY_EVENT_ITV \t";
		keyListNotConsumed[11] = "	KEY_EVENT_RECORD \t";		
        keyListNotConsumed[12] = "	KEY_EVENT_VOLUME_UP \t";
        keyListNotConsumed[13] = "	KEY_EVENT_VOLUME_DN \t";
		keyListNotConsumed[14] = "	KEY_EVENT_MUTE \t";		
        keyListNotConsumed[15] = "	BMAIL \t";
		keyListNotConsumed[16] = "	SYNOPSIS \t";
		keyListNotConsumed[17] = "	KEY_EVENT_TV_RADIO \t";
		keyListNotConsumed[18] = "	VOD \t";   
	
		keyListNotConsumed[19] = "	KEY_EVENT_GREEN \t";
		keyListNotConsumed[20] = "	KEY_EVENT_YELLOW \t"; 
		keyListNotConsumed[21] = "	KEY_EVENT_RED \t";
		
		return keyListNotConsumed;	
	}
	
	function listofnfcfgconfig()
	{
		var keyListdefinedinProject = new Array();
		keyListdefinedinProject[0] = "KEY_EVENT_BACK_SPACE \t";
		return keyListdefinedinProject;
	}
