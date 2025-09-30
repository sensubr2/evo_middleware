 //
 // Provides a set of Key events constants for configure the key list.
 //  A default set of keys will be configured for the browser based on the project
 //  requirement, if application wants to override the default behaviour then
 //  application has to use this CONSTANTS to set the interested key list <br>
 //
 //  Application registered key list will be applicable for the complete
 //  browser session until application overrides it with another list <br>
 //
 //  For example, the inititial HTML page registers the key list, it is applicable
 //  for all the links of the page, until the browser is killed by exiting or
 //  a new key list is overridden <br>
 //
 //  Key List can be configured only after the application is loaded, so the
 //  default key configuration of the project will be applicable when browser
 //  is loading the application <br>
 //
 //  <b>NOTE 1 :</b> Application has to register ARROW/NUMERICS keys, explicity if the
 // application has navigation or else ARROW/NUMERICS keys will be given to EPG <br>
 // Registering 'null' for the key list implies that application is not
 //  intersted in any keys <br>
 //
 // <b>NOTE 2 :</b> All the keys listed here will not be recived for all the
 //  projects. This is a superset of key list. Application developers has to
 // get the configured the list or request the new key codes to be added in
 // configuration.

(function() {
	'use strict';
	var KeyEvent = {};

	// Standard Key definitions
	KeyEvent.KEY_EVENT_ENTER	= 10;
	KeyEvent.KEY_EVENT_PAUSE	= 19;
	KeyEvent.KEY_EVENT_ESCAPE	= 27;
	KeyEvent.KEY_EVENT_LEFT		= 37;
	KeyEvent.KEY_EVENT_UP		= 38;
	KeyEvent.KEY_EVENT_RIGHT	= 39;
	KeyEvent.KEY_EVENT_DOWN		= 40;
	KeyEvent.KEY_EVENT_BACK_SPACE	= 8;
	KeyEvent.KEY_EVENT_PAGE_UP	= 33;
	KeyEvent.KEY_EVENT_PAGE_DOWN	= 34;

	// Standard numeric keys
	KeyEvent.KEY_EVENT_0		= 48;
	KeyEvent.KEY_EVENT_1		= 49;
	KeyEvent.KEY_EVENT_2		= 50;
	KeyEvent.KEY_EVENT_3		= 51;
	KeyEvent.KEY_EVENT_4		= 52;
	KeyEvent.KEY_EVENT_5		= 53;
	KeyEvent.KEY_EVENT_6		= 54;
	KeyEvent.KEY_EVENT_7		= 55;
	KeyEvent.KEY_EVENT_8		= 56;
	KeyEvent.KEY_EVENT_9		= 57;

	KeyEvent.KEY_EVENT_HELP		= 156;

	// CEA 2014 A Standard Key Definitions
	KeyEvent.KEY_EVENT_RED		= 403;
	KeyEvent.KEY_EVENT_GREEN	= 404;
	KeyEvent.KEY_EVENT_YELLOW	= 405;
	KeyEvent.KEY_EVENT_BLUE		= 406;

	// Media Key
	KeyEvent.KEY_EVENT_REWIND	= 412;
	KeyEvent.KEY_EVENT_STOP		= 413;
	KeyEvent.KEY_EVENT_PLAY		= 415;
	KeyEvent.KEY_EVENT_RECORD	= 416;
	KeyEvent.KEY_EVENT_FASTFORWARD	= 417;

	KeyEvent.KEY_EVENT_CHANNEL_UP	= 427;
	KeyEvent.KEY_EVENT_CHANNEL_DN	= 428;
	KeyEvent.KEY_EVENT_VOLUME_UP	= 447;
	KeyEvent.KEY_EVENT_VOLUME_DN	= 448;
	KeyEvent.KEY_EVENT_MUTE		= 449;
	KeyEvent.KEY_EVENT_INFO		= 457;
	KeyEvent.KEY_EVENT_GUIDE	= 458;
	KeyEvent.KEY_EVENT_TELETEXT	= 459;
	KeyEvent.KEY_EVENT_SUBTITLE	= 460;
	KeyEvent.KEY_EVENT_BACK		= 461;
	KeyEvent.KEY_EVENT_MENU		= 462;

	// Custom Private Key Configuration
	KeyEvent.KEY_EVENT_PRIV_000	= 1000;
	KeyEvent.KEY_EVENT_PRIV_001	= 1001;
	KeyEvent.KEY_EVENT_PRIV_002	= 1002;
	KeyEvent.KEY_EVENT_PRIV_003	= 1003;
	KeyEvent.KEY_EVENT_PRIV_004	= 1004;
	KeyEvent.KEY_EVENT_PRIV_005	= 1005;
	KeyEvent.KEY_EVENT_PRIV_006	= 1006;
	KeyEvent.KEY_EVENT_PRIV_007	= 1007;
	KeyEvent.KEY_EVENT_PRIV_008	= 1008;
	KeyEvent.KEY_EVENT_PRIV_009	= 1009;
	KeyEvent.KEY_EVENT_PRIV_010	= 1010;
	KeyEvent.KEY_EVENT_PRIV_011	= 1011;
	KeyEvent.KEY_EVENT_PRIV_012	= 1012;
	KeyEvent.KEY_EVENT_PRIV_013	= 1013;
	KeyEvent.KEY_EVENT_PRIV_014	= 1014;
	KeyEvent.KEY_EVENT_PRIV_015	= 1015;

	// Key Grouping
	KeyEvent.NUMERIC_KEYS		= 5000;
	KeyEvent.COLOR_KEYS		= 5001;
	KeyEvent.PLAYBACK_KEYS		= 5002;
	KeyEvent.ARROW_KEYS		= 5003;

	// A constant that defines the to reset to default key list
	KeyEvent.KEY_DEFAULT 		= 0;
	// Create the "cisco" namespace in the global scope if it does not exist.
	window.cisco = window.cisco || {};
	window.cisco.KeyEvent = KeyEvent;
}());
