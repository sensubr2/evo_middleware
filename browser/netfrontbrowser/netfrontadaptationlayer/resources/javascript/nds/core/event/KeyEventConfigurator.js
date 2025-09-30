/**
 * Provides a set of interfaces for setting the key list.
 * @class This is a static class (implicit object) that provides interface for
 *  registering the key list that application interested to consume <br>
 *  A default set of keys will be configured for the browser based on the project
 *  requirement, if application wants to override the default behaviour then
 *  application has to use this class to set the interested key list <br>
 *  Application registered key list will be applicable for the complete
 *  browser session until application overrides it with another list <br>
 *  For example, the inititial HTML page registers the key list, it is applicable
 *  for all the links of the page, until the browser is killed by exiting or
 *  a new key list is overridden <br>
 *  Key List can be configured only after the application is loaded, so the
 *  default key configuration of the project will be applicable when browser
 *  is loading the application <br>
 *  <b>NOTE 1 :</b> Application has to register the ARROW keys explicity if the
 *  application has navigation or else ARROW keys will be given to EPG <br>
 *  Registering 'null' for the key list implies that application is not
 *  intersted in any keys <br>
 *  <b>NOTE 2 :</b> All the keys listed here will not be recived for all the
 *  projects. This is a superset of key list. Application developers has to
 *  get the configured the list or request the new key codes to be added in
 *  configuration.
 *
 * @constructor
 * @name KeyEventConfigurator
 */
var KeyEventConfigurator = (function(){
	var KeyConfigInstance = {};
	KeyConfigInstance.theObject = document.getElementById('KeyConfigInstance');
	try
	{
        if(KeyConfigInstance.theObject == undefined)
        {
            KeyConfigInstance.theObject    = document.createElement('object');
            KeyConfigInstance.theObject.id = '__$NDS$_KeyEventConfigurator';
            KeyConfigInstance.theObject.setAttribute('type','application/NDS-JS-EXT-KeyEventConfigurator');
            KeyConfigInstance.theObject.setAttribute('width','0');
            KeyConfigInstance.theObject.setAttribute('height','0');

            document.body.appendChild(KeyConfigInstance.theObject);
        }
	}catch(ex)
	{
	   alert("KeyEventConfigurator Object Creation Exception : " + ex.message);
	}

    /************************ HTML & Java Script Standard Key definitions ***********************/
   /**
    * A constant that defines the key ENTER and it's value.
    *<br/> <b>NOTE:</b> This key value has to be used in accordance with the keycode parameter of onkeyup and onkeydown  listeners.
    * This value is not applicable for onkeypress listener as this listener will use the charcode values which will be 13 for '\n'.
    *
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_ENTER
    * @value 10
    */
    KeyConfigInstance.KEY_EVENT_ENTER         = 10;

   /**
    * A constant that defines the pause key and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_PAUSE
    * @value 19
    */
	KeyConfigInstance.KEY_EVENT_PAUSE	      = 19;

   /**
    * A constant that defines the escape key and it's value
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_ESCAPE
    * @value 27
    */
    KeyConfigInstance.KEY_EVENT_ESCAPE        = 27;

   /**
    * A constant that defines the left key and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_LEFT
    * @value 37
    */
    KeyConfigInstance.KEY_EVENT_LEFT          = 37;

   /**
    * A constant that defines the up key and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_UP
    * @value 38
    */
    KeyConfigInstance.KEY_EVENT_UP            = 38;

   /**
    * A constant that defines the right key and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_RIGHT
    * @value 39
    */
    KeyConfigInstance.KEY_EVENT_RIGHT         = 39;

   /**
    * A constant that defines the down key and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_DOWN
    * @value 40
    */
    KeyConfigInstance.KEY_EVENT_DOWN          = 40;

   /**
    * A constant that defines the back space key and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_BACK_SCAPE
    * @value 8
    */
    KeyConfigInstance.KEY_EVENT_BACK_SPACE    = 8;

    /**
    * A constant that defines the Page Up key and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_PAGE_UP
    * @value 8
    */
    KeyConfigInstance.KEY_EVENT_PAGE_UP       = 33;
    
    /**
    * A constant that defines the Page Down key and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_PAGE_DOWN
    * @value 8
    */
    KeyConfigInstance.KEY_EVENT_PAGE_DOWN     = 34;


   /**
    * A constant that defines the key zero and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_0
    * @value 48
    */
    KeyConfigInstance.KEY_EVENT_0 = 48;

   /**
    * A constant that defines the key one and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_1
    * @value 49
    */
    KeyConfigInstance.KEY_EVENT_1 = 49;

   /**
    * A constant that defines the key two and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_2
    * @value 50
    */
    KeyConfigInstance.KEY_EVENT_2 = 50;

   /**
    * A constant that defines the key three and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_3
    * @value 51
    */
    KeyConfigInstance.KEY_EVENT_3 = 51;

   /**
    * A constant that defines the key four and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_4
    * @value 52
    */
    KeyConfigInstance.KEY_EVENT_4 = 52;

   /**
    * A constant that defines the key five and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_5
    * @value 53
    */
    KeyConfigInstance.KEY_EVENT_5 = 53;

   /**
    * A constant that defines the key six and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_6
    * @value 54
    */
    KeyConfigInstance.KEY_EVENT_6 = 54;

   /**
    * A constant that defines the key seven and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_7
    * @value 55
    */
    KeyConfigInstance.KEY_EVENT_7 = 55;


   /**
    * A constant that defines the key eight and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_8
    * @value 56
    */
    KeyConfigInstance.KEY_EVENT_8 = 56;

   /**
    * A constant that defines the key nine and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_9
    * @value 57
    */
    KeyConfigInstance.KEY_EVENT_9 = 57;

   /**
    * A constant that defines the help key and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_HELP
    * @value 156
    */
    KeyConfigInstance.KEY_EVENT_HELP          = 156;


    /*************  CEA 2014 A Standard Key Definitions ****************/

   /**
    * A constant that defines the red key and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_RED
    * @value 403
    */
    KeyConfigInstance.KEY_EVENT_RED           = 403;

   /**
    * A constant that defines the enter key and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_GREEN
    * @value 404
    */
    KeyConfigInstance.KEY_EVENT_GREEN         = 404;

   /**
    * A constant that defines the key yellow and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_YELLOW
    * @value 405
    */
    KeyConfigInstance.KEY_EVENT_YELLOW        = 405;

   /**
    * A constant that defines the key blue and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_BLUE
    * @value 406
    */
    KeyConfigInstance.KEY_EVENT_BLUE          = 406;

   /**
    * A constant that defines the key rewind and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_REWIND
    * @value 412
    */
    KeyConfigInstance.KEY_EVENT_REWIND        = 412;

   /**
    * A constant that defines the key stop and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_STOP
    * @value 413
    */
    KeyConfigInstance.KEY_EVENT_STOP          = 413;

   /**
    * A constant that defines the key play and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_PLAY
    * @value 415
    */
    KeyConfigInstance.KEY_EVENT_PLAY          = 415;

   /**
    * A constant that defines the key record and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_RECORD
    * @value 416
    */
    KeyConfigInstance.KEY_EVENT_RECORD        = 416;

   /**
    * A constant that defines the key fast forward and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_FASTFORWARD
    * @value 417
    */
    KeyConfigInstance.KEY_EVENT_FASTFORWARD   = 417;

   /**
    * A constant that defines the key channel up and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_CHANNEL_UP
    * @value 427
    */
    KeyConfigInstance.KEY_EVENT_CHANNEL_UP    = 427;

   /**
    * A constant that defines the key channel down and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_CHANNEL_DN
    * @value 428
    */
    KeyConfigInstance.KEY_EVENT_CHANNEL_DN    = 428;

   /**
    * A constant that defines the key volume up and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_VOLUME_UP
    * @value 447
    */
    KeyConfigInstance.KEY_EVENT_VOLUME_UP     = 447;

   /**
    * A constant that defines the key volume dowm and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_VOLUME_DN
    * @value 448
    */
    KeyConfigInstance.KEY_EVENT_VOLUME_DN     = 448;

   /**
    * A constant that defines the key mute and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_MUTE
    * @value 449
    */
    KeyConfigInstance.KEY_EVENT_MUTE          = 449;

   /**
    * A constant that defines the info and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_INFO
    * @value 457
    */
    KeyConfigInstance.KEY_EVENT_INFO          = 457;

   /**
    * A constant that defines the key guide and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_GUIDE
    * @value 458
    */
    KeyConfigInstance.KEY_EVENT_GUIDE         = 458;

   /**
    * A constant that defines the key teletext and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_TELETEXT
    * @value 450
    */
    KeyConfigInstance.KEY_EVENT_TELETEXT      = 459;

   /**
    * A constant that defines the key subtitle and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_SUBTITLE
    * @value 460
    */
    KeyConfigInstance.KEY_EVENT_SUBTITLE      = 460;

   /**
    * A constant that defines the key back and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_BACK
    * @value 461
    */
    KeyConfigInstance.KEY_EVENT_BACK          = 461;

   /**
    * A constant that defines the key menu and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_MENU
    * @value 462
    */
    KeyConfigInstance.KEY_EVENT_MENU          = 462;


    /*************  Custom Private Key Configuration ****************/

   /**
    * A constant that defines the key privateKey000 and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_PRIV_000
    * @value 1000
    */
    KeyConfigInstance.KEY_EVENT_PRIV_000       = 1000;

   /**
    * A constant that defines the key privateKey001 and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_PRIV_001
    * @value 1001
    */
    KeyConfigInstance.KEY_EVENT_PRIV_001       = 1001;

   /**
    * A constant that defines the key privateKey002 and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_PRIV_002
    * @value 1002
    */
    KeyConfigInstance.KEY_EVENT_PRIV_002       = 1002;

   /**
    * A constant that defines the key privateKey003 and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_PRIV_003
    * @value 1003
    */
    KeyConfigInstance.KEY_EVENT_PRIV_003       = 1003;

   /**
    * A constant that defines the key privateKey004 and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_PRIV_004
    * @value 1004
    */
    KeyConfigInstance.KEY_EVENT_PRIV_004       = 1004;

   /**
    * A constant that defines the key privateKey005 and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_PRIV_005
    * @value 1005
    */
    KeyConfigInstance.KEY_EVENT_PRIV_005       = 1005;

   /**
    * A constant that defines the key privateKey006 and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_PRIV_006
    * @value 1006
    */
    KeyConfigInstance.KEY_EVENT_PRIV_006       = 1006;

   /**
    * A constant that defines the key privateKey007 and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_PRIV_007
    * @value 1007
    */
    KeyConfigInstance.KEY_EVENT_PRIV_007       = 1007;

   /**
    * A constant that defines the key privateKey008 and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_PRIV_008
    * @value 1008
    */
    KeyConfigInstance.KEY_EVENT_PRIV_008       = 1008;

   /**
    * A constant that defines the key privateKey009 and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_PRIV_009
    * @value 1009
    */
    KeyConfigInstance.KEY_EVENT_PRIV_009       = 1009;

   /**
    * A constant that defines the key privateKey010 and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_PRIV_010
    * @value 1010
    */
    KeyConfigInstance.KEY_EVENT_PRIV_010       = 1010

   /**
    * A constant that defines the key privateKey011 and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_PRIV_011
    * @value 1011
    */
    KeyConfigInstance.KEY_EVENT_PRIV_011       = 1011;

   /**
    * A constant that defines the key privateKey012 and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_PRIV_012
    * @value 1012
    */
    KeyConfigInstance.KEY_EVENT_PRIV_012       = 1012;

   /**
    * A constant that defines the key privateKey013 and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_PRIV_013
    * @value 1013
    */
    KeyConfigInstance.KEY_EVENT_PRIV_013       = 1013;

   /**
    * A constant that defines the key privateKey014 and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_PRIV_014
    * @value 1014
    */
    KeyConfigInstance.KEY_EVENT_PRIV_014       = 1014;

   /**
    * A constant that defines the key privateKey015 and it's value.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name KEY_EVENT_PRIV_015
    * @value 1015
    */
    KeyConfigInstance.KEY_EVENT_PRIV_015       = 1015;


    /*************  Key Grouping ****************/

   /**
    * A constant that make a gruop for all numeric keys.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name NUMERIC_KEYS
    * @value 5000
    */
    KeyConfigInstance.NUMERIC_KEYS       = 5000;

   /**
    * A constant that make a gruop for all color keys.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name COLOR_KEYS
    * @value 5001
    */
    KeyConfigInstance.COLOR_KEYS       = 5001;

   /**
    * A constant that make a gruop for all play back keys.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name PLAYBACK_KEYS
    * @value 5002
    */
    KeyConfigInstance.PLAYBACK_KEYS       = 5002;

   /**
    * A constant that make a gruop for all arrow keys
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name ARROW_KEYS
    * @value 5003
    */
    KeyConfigInstance.ARROW_KEYS       = 5003;

    /*************** Custom Key Configuration *******************/

    KeyConfigInstance.KEY_EVENT_TV_RADIO       = KeyConfigInstance.theObject.KEY_EVENT_TV_RADIO;
    KeyConfigInstance.KEY_EVENT_EXIT           = KeyConfigInstance.theObject.KEY_EVENT_EXIT;
    KeyConfigInstance.KEY_EVENT_ITV            = KeyConfigInstance.theObject.KEY_EVENT_ITV;
    KeyConfigInstance.KEY_EVENT_OPT            = KeyConfigInstance.theObject.KEY_EVENT_OPT;
    KeyConfigInstance.KEY_EVENT_EPG            = KeyConfigInstance.theObject.KEY_EVENT_EPG;
    KeyConfigInstance.KEY_EVENT_SEARCH         = KeyConfigInstance.theObject.KEY_EVENT_SEARCH;
    KeyConfigInstance.KEY_EVENT_ARCHIV         = KeyConfigInstance.theObject.KEY_EVENT_ARCHIV;
    KeyConfigInstance.KEY_EVENT_TEXT           = KeyConfigInstance.theObject.KEY_EVENT_TEXT;

   /**
    * A constant that defines the maximum number of key list can be register.
    * @static
    * @constant
    * @memberOf KeyEventConfigurator
    * @name MAX_KEY_LIST_SIZE
    * @value 100
    */
    KeyConfigInstance.MAX_KEY_LIST_SIZE        = KeyConfigInstance.theObject.MAX_KEY_LIST_SIZE;

   /**
    * Method to enbale keyevent handling in default mode.
    *
    * @static
    * @function
    * @memberOf KeyEventConfigurator
    * @name defaultKeyHandling
    * @param none
    * @return {Boolean} true if the tune request is successfully accepted.
    *                   In case of failure, returns false.
    */


	KeyConfigInstance.defaultKeyHandling = function(){
	    var ret = false;
		if(KeyConfigInstance.theObject != undefined)
		{
			ret = KeyConfigInstance.theObject.defaultKeyHandling();
		}
		return ret;
	};

   /**
    * Method for registering the key list.
    *
    * @static
    * @function
    * @memberOf KeyEventConfigurator
    * @name registerKeyEventList
    * @param keyList   {Array} List of keys.<br/>
    *                          Example: <br/>
    *                          1:<br/> keyList = new Array();<br/>
    *				       keyList[0] = KeyEventConfigurator.KEY_EVENT_1;<br/>
    *				       keyList[1] = KeyEventConfigurator.KEY_EVENT_2;<br/>
    *				       keyList[2] = KeyEventConfigurator.KEY_EVENT_3;<br/>
    *                          2: <br/>keyList = new Array();<br/>
    *				       keyList[0] = KeyEventConfigurator.NUMERIC_KEYS;<br/>
    * @return {Boolean} true if the tune request is successfully accepted.
    *                   In case of failure, returns false.
    */

    KeyConfigInstance.registerKeyEventList = function(keyList){
	    var ret = false;
		if(KeyConfigInstance.theObject != undefined)
		{
		    if(keyList != null && keyList.length < KeyConfigInstance.MAX_KEY_LIST_SIZE)
				ret = KeyConfigInstance.theObject.registerKeyEventList(keyList);
			else if(keyList == null)
			    ret = KeyConfigInstance.theObject.registerKeyEventList(keyList);
		}
		return ret;
	};


	return KeyConfigInstance;
}()); /*end of KeyEventConfigurator*/
