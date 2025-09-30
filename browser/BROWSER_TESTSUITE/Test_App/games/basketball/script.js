// key code definitions

var KEY_UP				= 38;
var KEY_DOWN			= 40;
var KEY_LEFT			= 37;
var KEY_RIGHT			= 39;
var KEY_PLUS			= 107;
var KEY_MINUS			= 109;
var KEY_ENTER			= 13;
var KEY_YELLOW			= 405;
var KEY_BLUE			= 406;
var KEY_F7				= 118;
var KEY_F8				= 119;
var KEY_CHANNEL_UP		= 33; // 427 in HBBTV box
var KEY_CHANNEL_DOWN	= 34; // 428 in HBBTV box
var KEY_PLAY			= 415;
var KEY_FFD				= 417;
var KEY_REV				= 412;
var KEY_PAUSE			= 19;
var KEY_0				= 48; // 1: 49, 2: 50, 3: 51 etc.

// utilities

String.prototype.trim = function()
{
	return this.replace(/^\s+|\s+$/g,"");
}

String.prototype.ltrim = function()
{
	return this.replace(/^\s+/,"");
}

String.prototype.rtrim = function()
{
	return this.replace(/\s+$/,"");
}

String.prototype.lastIndexOf = function(searchstring, start)
{
	if (!start)
	{
		start = this.length;
	}

	var index = -1;
	while(true)
	{
		var tempIndex = this.indexOf(searchstring, index + 1);
		if (tempIndex < 0)
		{
			return index;
		}
		else if (tempIndex > start)
		{
			return index;
		}
		else
		{
			index = tempIndex;
		}
	}
}

function assert(expr, failmsg)
{
	if (!expr)
	{
		if (debugEnabled)
		{
			log("Assertion failed: " + failmsg);
		}
		else
		{
			alert("Assertion failed: " + failmsg);
		}
	}
}

function getCookie(name)
{
	if (document.cookie && document.cookie != "")
	{
		var nextPairStartPos = 0;
		while(nextPairStartPos < document.cookie.length)
		{
			// extract pair
			var nextColonPos = document.cookie.indexOf(";", nextPairStartPos);
			var currentPair = document.cookie.substring(nextPairStartPos, (nextColonPos<0)?document.cookie.length:nextColonPos);
			nextPairStartPos = (nextColonPos<0)?document.cookie.length:(nextColonPos + 1);
			// extract name & value
			var nextEqualPos = currentPair.indexOf("=", 0);
			if (nextEqualPos >= 0)
			{
				var currentName = currentPair.substring(0, nextEqualPos).trim();
				var currentValue = currentPair.substring(nextEqualPos + 1, currentPair.length).trim();
				if (currentName == name)
				{
					return currentValue;
				}
			}
		}
	}

	return null;
} 

/*
function setCookie(c_name, value)
{
	exdays = 30;
	var exdate=new Date();
	exdate.setDate(exdate.getDate() + exdays);
	var c_value=escape(value) + ((exdays==null) ? "" : "; expires="+exdate.toUTCString());
	document.cookie=c_name + "=" + c_value;
}
*/

function setCookie(name, value)
{
	document.cookie = name + "=" + value;
}

var debugDiv;
var debugLines;
var debugEnabled;
function log(str)
{
	if (!debugEnabled)
	{
		return;
	}

	if (!debugLines)
	{
		debugLines = new Array();
	}

	debugLines[debugLines.length] = str;

	if (debugDiv)
	{
		var html = "";
		for(var i=Math.max(0, debugLines.length - 44);i<debugLines.length;i++)
		{
			html = html + (i==0?"":"<br>") + i + ": " + debugLines[i];
		}
		debugDiv.innerHTML = html;
	}
}

// Sprite

function Sprite(filename, frameWidth, onLoad)
{
	// rewrite the Sprite prototype each time a Sprite is constructed, not very efficient yes...
	Sprite.prototype.setCurrentFrame = function(f)
	{
		assert(0 <= f && f < this.frameCount, "Invalid frame number: " + f + " of " + this.frameCount);
		this.currentFrame = f;
		this.image.style.left = (- Math.floor(f) * this.frameWidth) + "px";
		this.image.style.top = "0px";
	}

	Sprite.prototype.setPosition = function(x, y)
	{
		this.div.style.left = "" + Math.floor(x) + "px";
		this.div.style.top = "" + Math.floor(y) + "px";
	}

	Sprite.prototype.getPositionX = function()
	{
		return parseInt(this.div.style.left);
	}

	Sprite.prototype.getPositionY = function()
	{
		return parseInt(this.div.style.top);
	}

	Sprite.prototype.getFrameCount = function()
	{
		return this.frameCount;
	}

	Sprite.prototype.getCurrentFrame = function()
	{
		return this.currentFrame;
	}

	Sprite.prototype.getWidth = function()
	{
		return this.frameWidth;
	}

	Sprite.prototype.getHeight = function()
	{
		return this.frameHeight;
	}

	Sprite.prototype.load = function() // need to do a two-step loading procedure, loading in constructor causes problems in the HBBTV box when cache is used (did not check in NDS box)
	{
		this.image.onload = function()
		{
			this.sprite.frameHeight = this.height;
			this.sprite.frameCount = Math.floor(this.width / this.sprite.frameWidth);
			this.sprite.div.style.width = this.sprite.frameWidth + "px";
			this.sprite.div.style.height = this.height + "px";

			this.sprite.setCurrentFrame(0);
			if (this.sprite.onLoad)
			{
				this.sprite.onLoad();
			}
		}

		// NOTE: Make sure this assignment is done AFTER the onload() function is set,
		// because loading the image from cache will cause it to be called immediately
		// at this point. In fact, anything referred to in the onload() function (such as
		// this.frameWidth, Sprite.prototype.setCurrentFrame() or a global variable the
		// Sprite is assigned to) must have already been defined at this point, for the
		// same reason.
		this.image.src = this.filename;
	}

	this.frameWidth = frameWidth;
	this.frameHeight = 0;	// temp
	this.frameCount = 0;	// temp
	this.currentFrame = 0;
	this.filename = filename;
	this.onLoad = onLoad;

	this.image = new Image();
	this.image.sprite = this;
	this.image.style.position = "absolute";
	this.image.style.top = "0px";
	this.image.style.left = "0px";

	this.div = document.createElement("div");
	this.div.style.position = "absolute";
	this.div.style.overflow = "hidden";
	this.div.style.width = "0px";	// temp
	this.div.style.height = "0px";	// temp
	this.div.appendChild(this.image);
}

// Shot

function Shot()
{
	this.complete = false;	// if true, shot simulation has been stopped because it is complete
	this.ready = false;		// if true, shot results are ready (rest of the fields are valid and final) and the simulation of the ball can be stopped if desired
	this.clean = true;		// if true, shot is clean
	this.basket = false;	// if true, shot is a hit

	Shot.prototype.getResult = function()
	{
		if (this.ready)
		{
			if (this.basket)
			{
				return (this.clean ? "C" : "H");
			}
			else
			{
				return "M";
			}
		}
		else
		{
			return "";
		}
	}

	Shot.prototype.getScore = function()
	{
		var result = this.getResult();
		switch(result)
		{
			case "C":
				return 2;
				break;
			case "H":
				return 1;
				break;
			default: // "M" or unknown (!this.ready)
				return 0;
				break;
		}
	}
}

// gameplay

// states
var STATE_AIM = 0;					// console player is aiming (the only point the console interface is active and receiving user input)
var STATE_SHOT = 1;					// console player has made a shot and the ball is flying to target
var STATE_MP_AIM = 2;				// multiplayer: waiting for the other player to aim
var STATE_MP_SHOT = 3;				// multiplayer: waiting for the other player to complete shot
var STATE_MP_INIT = 4;				// multiplayer: waiting for the initial multiplayer handshake to be complete (mpTicket, mpGame or mpPlayers might be undefined)
var state = -1;						// the current state

// dynamics and playfield geometry
var playground;						// HTML element the game is played in
var gravityY = 1;					// gravity
var frictionAttenuation = 0.99;		// multiplication factor to reduce ball speed on collisions in the direction of the friction
var collisionAttenuation = 0.75;	// multiplication factor to reduce ball speed on collisions in the direction of the reflection
var lastShot; // Shot				// Shot representing the current shot, valid in states STATE_SHOT and STATE_MP_SHOT
var crosshairSpeedX = 0;			// keyboard play: current X speed of the crosshair
var crosshairSpeedY = 0;			// keyboard play: current Y speed of the crosshair
var crosshair;						// Sprite representing the crosshair (crosshair cannot leave the field)
var ballSpeedX = 0;					// current X speed of the ball
var ballSpeedY = 0;					// current Y speed of the ball
var ball;							// Sprite representing the ball (ball cannot leave the field, inside the playground)
var shadow;							// Image representing the shadow of the ball
var tempLegendPrefix;				// can be used only once (reset in setLegend())
var legend;							// HTML element used to display informative messages and switch to multiplayer mode via the mouse
var scoreBoard;						// HTML element used to display score information
var arc;							// HTML image used to draw a rough, expected trajectory of the amed shot
var fieldX = 50;					// X position of the left wall of the playing field, inside playground (ball cannot leave this area)
var fieldY = 0;						// Y position of the ceiling of the playing field, inside playground (ball cannot leave this area)
var fieldWidth = 670;				// width of the playing field, indirectly determining the right wall (ball cannot leave this area)
var fieldHeight = 520;				// height of the playing field, indirectly determining the ground level (ball cannot leave this area)
var basketBoardX = 130;				// X position of the basket's board, normally inside the field
var basketBoardY = 57;				// Y position of the top of the basket's board, normally inside the field
var basketBoardHeight = 130;		// height of the basket's board, indirectly determining its bottom (width is zero), normally inside the field
var basketArmX = 132;				// X position of the left part of the iron arm connecting the basket's ring to the board, normally inside the field
var basketArmY = 170;				// Y position of the left part of the iron arm connecting the basket's ring to the board, normally inside the field
var basketArmWidth = 9;				// width of the iron arm connecting the basket's ring to the board, indirectly determining the X position of the leftmost part of the ring, normally inside the field
var basketRimX = basketArmX + 60;	// X position of the right part of the basket's ring, normally a little more than a ball's width to the right of the iron arm
var basketRimY = basketArmY;		// Y position of the right part of the basket's ring, normally equal to basketArmY
var loopOffsetX = -8;				// X offset correction to place the loop and net images, relative to basketArmX
var loopOffsetY = -10;				// Y offset correction to place the loop and net images, relative to basketArmY
var liteModeEnabled = true;		// lightweight mode, for NDS box

// single player
var spCookieName = "basketScore6";	// singleplayer: name of the cookie used to track previous high scores
var spScore = 0;					// singleplayer: current score of the player
var spBasketCount = 0;				// singleplayer: number of baskets scored in current session
var spShotCount = 0;				// singleplayer: number of shots attempted in current session

// multiplayer
var xmlhttp;						// multiplayer: XMLHttpRequest to communicate with the server
var mpMode = false;					// multiplayer: true means we're in multiplayer mode
var mpUrl = "http://dtv.momentum-dmt.com/dtv/hbbtv/basketball/basketball.php"; // multiplayer: multiplayer server url (this is the default, overridden with a local server n initialize())
var mpModeServerAvailable = false;	// multiplayer: true means multiplayer mode is available (server connection exists)
var mpModeGameAvailable = false;	// multiplayer: true means at least one game exists without a player (an available seat)
var mpModeUpdateCounter = 0;		// multiplayer: dummy counter to thin out server connections
var mpNick;							// multiplayer: player's nick, initialized on mp game start
var mpTicket;						// multiplayer: player's ticket, single player if null
var mpGame;							// multiplayer: id of the game being participated in
var mpPlayers;						// multiplayer: Array representing the players participating in the game

// multiplayer functionality

// parse multiplayer response
function parseTildes(response)
{
	var eofPos = response.indexOf("\n"); // get rid of the remaining lines (only the first line is coded result)
	response = response.substring(0, (eofPos<0)?response.length:eofPos);
	log("mpHandleResponse(\"" + response + "\")");
	var parsedArray = new Array();
	var nextPairStartPos = 0;
	while(nextPairStartPos < response.length)
	{
		// extract pair
		var nextTildePos = response.indexOf("~", nextPairStartPos);
		var currentPair = response.substring(nextPairStartPos, (nextTildePos<0)?response.length:nextTildePos);
		nextPairStartPos = (nextTildePos<0)?response.length:(nextTildePos + 1);
		// extract name & value
		var nextEqualPos = currentPair.indexOf("=", 0);
		if (nextEqualPos >= 0)
		{
			var currentName = currentPair.substring(0, nextEqualPos);
			var currentValue = currentPair.substring(nextEqualPos + 1, currentPair.length);
			var pair = new Object();
			pair.name = currentName;
			pair.value = currentValue;
			parsedArray[parsedArray.length] = pair;
		}
	}

	parsedArray.find = function(name)
	{
		for(var i=0;i<this.length;i++) { if (this[i].name == name) { return this[i].value; } }
		return null;
	}

	return parsedArray;
}

// query a multiplayer server
function mpQuery(queryString, override)
{
	log("mpQuery(\"" + queryString + "\", " + override + ")");
	if (!xmlhttp)
	{
		xmlhttp = window.XMLHttpRequest?new XMLHttpRequest():new ActiveXObject("Microsoft.XMLHTTP");
	}
	else if (xmlhttp.readyState != 0 && xmlhttp.readyState != 4) // do not need to abort in either case
	{
		if (override)
		{
			xmlhttp.abort();
		}
		else
		{
			return; // ignore request if busy, if not asked to override it
		}
	}

	xmlhttp.open("GET", mpUrl + "?" + queryString, true);
	xmlhttp.onreadystatechange = function() // this assignment MUST be done AFTER open()
	{
		if (xmlhttp.readyState == 4 && xmlhttp.status != 0)
		{
			if (xmlhttp.status == 200)
			{
				mpHandleResponse(queryString, parseTildes(xmlhttp.responseText));
			}
			else
			{
				mpHandleError(queryString, parseTildes(xmlhttp.responseText));
			}
		}
	}

	xmlhttp.send();
}

function mpHandleResponse(queryString, parsedResponse)
{
	if (!mpMode)
	{
		mpModeServerAvailable = true;

		var hasgame = parsedResponse.find("hasgame");
		if (hasgame != null)
		{
			mpModeGameAvailable = (parseInt(hasgame)!=0);
			updateLegend(); // reinitialize legend text
		}

		return;
	}
	else if (parsedResponse.find("status") == "ok")
	{
		if (parsedResponse.find("message") == "game expired" || parsedResponse.find("message") == "match finished")
		{
			tempLegendPrefix = "Maç bitti.<br>";
			setMpMode(false);
			return;
		}

		if (state == STATE_MP_INIT)
		{
			if (!mpTicket)
			{
				mpTicket = parsedResponse.find("ticket");
				mpQuery("cmd=game&ticket=" + mpTicket, true); // init step 2: got a ticket, now request a game
			}
			else if (!mpGame)
			{
				mpGame = parsedResponse.find("game");
				mpQuery("cmd=ready&ticket=" + mpTicket + "&game=" + mpGame, true);  // init step 3: got a game, now request players
			}
			else if (!mpPlayers)
			{
				if (parsedResponse.find("message") == "play")
				{
					mpPlayers = new Array();
					mpPlayers[0] = new Object();
					mpPlayers[0].ticket = parsedResponse.find("player1");
					mpPlayers[0].nick = parsedResponse.find("nick1");
					mpPlayers[1] = new Object();
					mpPlayers[1].ticket = parsedResponse.find("player2");
					mpPlayers[1].nick = parsedResponse.find("nick2");
					mpQuery("cmd=play&ticket=" + mpTicket + "&game=" + mpGame, true); // init step 4: got players, start the game
				}
				else // if (parsedResponse.find("message") == "wait")
				{
					mpQuery("cmd=ready&ticket=" + mpTicket + "&game=" + mpGame, true);  // repeat init step 3
				}
			}
			else
			{
				if (parsedResponse.find("message") == "wait")
				{
					ball.setPosition(parseInt(parsedResponse.find("ballx")), parseInt(parsedResponse.find("bally"))); // can't do this in the next call to mpHandleResponse() because it would cause the ball to be uninitialized until then
					updateScoreBoard(parsedResponse);
					setState(STATE_MP_AIM);
					mpQuery("cmd=play&ticket=" + mpTicket + "&game=" + mpGame, true); // init step 5 (last): wait for opponent to play
				}
				else if (parsedResponse.find("message") == "shot")
				{
					ball.setPosition(parseInt(parsedResponse.find("ballx")), parseInt(parsedResponse.find("bally"))); // can't do this in the next call to mpHandleResponse() because it would cause the ball to be uninitialized until then
					updateScoreBoard(parsedResponse);
					setState(STATE_AIM);
					mpQuery("cmd=play&ticket=" + mpTicket + "&game=" + mpGame, true); // init step 5 (last): play
				}
				else
				{
					assert(false, "Unknown initial game state");
				}
			}
		}
		else if (state == STATE_AIM)
		{
			if (parsedResponse.find("message") == "shot")
			{
				//ball.setPosition(parseInt(parsedResponse.find("ballx")), parseInt(parsedResponse.find("bally")));
				mpQuery("cmd=play&ticket=" + mpTicket + "&game=" + mpGame, true); // nothing to do until the player shoots, just keep the communication with the server (to be notified of a timeout)
			}
			else if (parsedResponse.find("message") == "shot expired")
			{
				ball.setPosition(parseInt(parsedResponse.find("ballx")), parseInt(parsedResponse.find("bally"))); // can't do this in the next call to mpHandleResponse() because it would cause the ball to be uninitialized until then
				updateScoreBoard(parsedResponse);
				setState(STATE_MP_AIM);
				mpQuery("cmd=play&ticket=" + mpTicket + "&game=" + mpGame, true); // lost the turn, wait for opponent to play
			}
			else 
			{
				assert(false, "Unexpected game state");
			}
		}
		else if (state == STATE_SHOT)
		{
			if (parsedResponse.find("message") == "point")
			{
				if (lastShot.complete)
				{
					mpQuery("cmd=play&ticket=" + mpTicket + "&game=" + mpGame + "&point=" + lastShot.score + "&result=" + lastShot.getResult(), true); // server is asking for the result of the shot, return the score
				}
				else
				{
					mpQuery("cmd=play&ticket=" + mpTicket + "&game=" + mpGame, true); // server is asking for the result of the shot but the shot is not yet complete, just keep the communication with the server
				}
			}
			else if (parsedResponse.find("message") == "wait")
			{
				if (parseInt(parsedResponse.find("turn")) != mpTicket) // checking player index to make sure that it is a new turn (opponent's turn) the parameters are defined for)
				{
					ball.setPosition(parseInt(parsedResponse.find("ballx")), parseInt(parsedResponse.find("bally"))); // can't do this in the next call to mpHandleResponse() because it would cause the ball to be uninitialized until then
					updateScoreBoard(parsedResponse);
					setState(STATE_MP_AIM);
					mpQuery("cmd=play&ticket=" + mpTicket + "&game=" + mpGame, true); // opponent's turn
				}
				else
				{
					mpQuery("cmd=play&ticket=" + mpTicket + "&game=" + mpGame, true); // still our turn, maybe the server has not yet sent over the our score to the opponent
				}
			}
			else if (parsedResponse.find("message") == "shot expired")
			{
				ball.setPosition(parseInt(parsedResponse.find("ballx")), parseInt(parsedResponse.find("bally"))); // can't do this in the next call to mpHandleResponse() because it would cause the ball to be uninitialized until then
				updateScoreBoard(parsedResponse);
				setState(STATE_MP_AIM);
				mpQuery("cmd=play&ticket=" + mpTicket + "&game=" + mpGame, true); // lost the turn, wait for opponent to play
			}
			else 
			{
				assert(false, "Unexpected game state");
			}
		}
		else if (state == STATE_MP_AIM)
		{
			if (parsedResponse.find("message") == "wait" || parsedResponse.find("message") == "ready") // "ready" response is to circumvent a bug in the server (PHP)
			{
				var targetx = parsedResponse.find("targetx");
				var targety = parsedResponse.find("targety");
				if (targetx && targety)
				{
					ball.setPosition(parseInt(parsedResponse.find("ballx")), parseInt(parsedResponse.find("bally")));
					crosshair.setPosition(parseInt(targetx), parseInt(targety));

					// copied from keyDown
					shoot();
					setState(STATE_MP_SHOT);
					mpQuery("cmd=play&ticket=" + mpTicket + "&game=" + mpGame, true); // opponent has played, track the ball
				}
				else
				{
					//alert("it is his turn");
					//ball.setPosition(parseInt(parsedResponse.find("ballx")), parseInt(parsedResponse.find("bally")));
					mpQuery("cmd=play&ticket=" + mpTicket + "&game=" + mpGame, true); // still waiting for opponent to play
				}
			}
			else 
			{
				assert(false, "Unexpected game state");
			}
		}
		else if (state == STATE_MP_SHOT)
		{
			if (parsedResponse.find("message") == "ready")
			{
				if (lastShot.complete)
				{
					mpQuery("cmd=play&ticket=" + mpTicket + "&game=" + mpGame + "&ready=1", true); // server asks if we are ready to receive the turn, we are ready
				}
				else
				{
					mpQuery("cmd=play&ticket=" + mpTicket + "&game=" + mpGame, true); // server asks if we are ready to receive the turn, but the current shot is not yet complete
				}
			}
			else if (parsedResponse.find("message") == "shot")
			{
				//alert("it is my turn");
				ball.setPosition(parseInt(parsedResponse.find("ballx")), parseInt(parsedResponse.find("bally"))); // can't do this in the next call to mpHandleResponse() because it would cause the ball to be uninitialized until then
				updateScoreBoard(parsedResponse);
				setState(STATE_AIM);
				mpQuery("cmd=play&ticket=" + mpTicket + "&game=" + mpGame, true); // we receive the turn
			}
			else  if (parsedResponse.find("message") == "wait")
			{
				mpQuery("cmd=play&ticket=" + mpTicket + "&game=" + mpGame, true); // the server is not ready to yied the turn, maybe the shot result is not yet determined
			}
			else
			{
				assert(false, "Unexpected game state");
			}
		}
		else
		{
			assert(false, "unknown state");
		}
	}
	else // if (parsedResponse.find("status") == "error")
	{
		mpHandleError(queryString, parsedResponse);
	}
}

function mpHandleError(queryString, parsedResponse)
{
	mpModeServerAvailable = false;

	if (mpMode)
	{
		var message = parsedResponse.find("message");
		if (message)
		{
			tempLegendPrefix = "Çevrimiçi bağlantı hatası: " + message + ".<br>";
			setMpMode(false);
		}
		else
		{
			tempLegendPrefix = "Çevrimiçi bağlantı koptu.<br>";
			setMpMode(false);
		}
	}
}

function setState(s)
{
	state = s;
	updateLegend();
	switch(state)
	{
		case STATE_AIM:
			log("entering state STATE_AIM");
			crosshairSpeedX = 0;
			crosshairSpeedY = 0;
			crosshair.div.style.visibility = "visible";
			arc.style.visibility = liteModeEnabled?"hidden":"visible"; // disabled due to performance reasons on NDS box

			if (!mpMode) // randomize ball position in singleplayer mode
			{
				var minBallPositionX = basketRimX + 50;
				var maxBallPositionX = fieldX + fieldWidth - ball.getWidth();
				var minBallPositionY = basketRimY;
				var maxBallPositionY = fieldY + fieldHeight - ball.getHeight();
				var ballPositionX = minBallPositionX + Math.floor(Math.random() * (maxBallPositionX - minBallPositionX));
				var ballPositionY = minBallPositionY + Math.floor(Math.random() * (maxBallPositionY - minBallPositionY));
				ball.setPosition(ballPositionX, ballPositionY);
				crosshair.setPosition(basketRimX + ((ballPositionX + ball.getWidth()/2) - basketRimX) / 3 - crosshair.getWidth()/2, (ballPositionY + ball.getHeight()) / 3 - crosshair.getHeight()/2);
			}
			break;
		case STATE_SHOT:
			log("entering state STATE_SHOT");
			lastShot = new Shot();
			crosshair.div.style.visibility = "hidden";
			arc.style.visibility = "hidden";
			break;
		case STATE_MP_AIM:
			log("entering state STATE_MP_AIM");
			crosshair.div.style.visibility = "hidden";
			arc.style.visibility = "hidden";
			break;
		case STATE_MP_SHOT:
			log("entering state STATE_MP_SHOT");
			lastShot = new Shot();
			crosshair.div.style.visibility = "hidden";
			arc.style.visibility = "hidden";
			break;
		case STATE_MP_INIT:
			log("entering state STATE_MP_INIT");
			crosshair.div.style.visibility = "hidden";
			arc.style.visibility = "hidden";
			break;
		default:
			assert(false, "Unknown state (2)");
			break;
	}
}

function setMpMode(mode)
{
	log("entering multiplayer: " + mode);
	mpMode = mode;
	if (mpMode)
	{
		mpMode = true;
		mpNick = null;
		mpTicket = null;
		mpGame = null;
		mpPlayers = null;
		setState(STATE_MP_INIT); // enter the wait state so that the UI is disabled and when the time to shoot comes, aim state can be properly entered

		if (!mpNick) { mpNick = "" + (1 + Math.floor(Math.random() * 100)); }
		mpQuery("cmd=ticket&nick=" + mpNick, true); // init step 1: request a ticket
	}
	else
	{
		mpMode = false;
		spScore = 0;
		spBasketCount = 0;
		spShotCount = 0;
		updateScoreBoard();
		setState(STATE_AIM);
	}
}

function shoot()
{
	if (mpMode)
	{
		if (state == STATE_AIM)
		{
			mpQuery("cmd=play&ticket=" + mpTicket + "&game=" + mpGame + "&targetx=" + crosshair.getPositionX() + "&targety=" + crosshair.getPositionY(), true);
		}
		else // state == STATE_MP_AIM ... it is the opponent's turn, so do not send a query (shoot() was called to do his simulation only)
		{
		}
	}
	else
	{
		spShotCount = spShotCount + 1;
	}

	var dX = crosshair.getPositionX() + crosshair.getWidth()/2 - ball.getPositionX() - ball.getWidth()/2;
	var dY = crosshair.getPositionY() + crosshair.getHeight()/2 - ball.getPositionY() - ball.getHeight()/2;
	ballSpeedX = dX * Math.sqrt(Math.abs(gravityY)) / Math.sqrt(2 * Math.abs(dY));
	ballSpeedY = -Math.sqrt(2 * Math.abs(dY) * Math.abs(gravityY));
}

function initialize(playgroundId)
{
	var pathSeparatorIndex = document.URL.lastIndexOf("/");
	if (pathSeparatorIndex < 0)
	{
		pathSeparatorIndex = document.URL.lastIndexOf("\\");
	}
	mpUrl = document.URL.substring(0, pathSeparatorIndex + 1) + "basketball.php";

	tempLegendPrefix = "Basketbol oyununa hoşgeldiniz... Sürüm 1.0.0.<br>";

	playground = document.getElementById(playgroundId);
	if (playground)
	{
		playground.style.fontFamily = "sans-serif";
		playground.style.position = "relative";
		playground.style.overflow = "hidden";
		playground.style.margin = "0px";
		playground.style.padding = "0px";
		playground.style.backgroundImage = "url('background.jpg')";
		playground.style.backgroundRepeat = "no-repeat";
		playground.style.width = "720px";
		playground.style.height = "570px";
		playground.style.zIndex = "-70";

		// HACK: initialize some of the properties for both the HBBTV and the NDS boxes. PC browsers work fine without them
		playground.clientWidth = 720;
		playground.clientHeight = 570;
	}
	else
	{
		return;
	}

	debugDiv = document.createElement("div");
	debugDiv.innerHTML = "";
	debugDiv.style.color = "white";
	debugDiv.style.fontFamily = "Arial Narrow";
	debugDiv.style.fontSize = "50%";
	debugDiv.style.fontWeight = "900";
	debugDiv.style.opacity = ".5";
	debugDiv.style.position = "absolute";
	debugDiv.style.overflow = "hidden";
	debugDiv.style.left = "0px";
	debugDiv.style.top = "0px";
	debugDiv.style.width = playground.clientWidth + "px";
	debugDiv.style.height = playground.clientHeight + "px";
	debugDiv.style.zIndex = "60"; // in the front, not -60 as is suggested by the declaration order
	playground.appendChild(debugDiv);

	scoreBoard = document.createElement("div");
	scoreBoard.innerHTML = "";
	scoreBoard.style.color = "yellow";
	scoreBoard.style.fontSize = "125%";
	scoreBoard.style.fontWeight = "900";
	scoreBoard.style.position = "absolute";
	scoreBoard.style.overflow = "hidden";
	scoreBoard.style.left = "419px";
	scoreBoard.style.top = "434px";
	scoreBoard.style.width = "219px";
	scoreBoard.style.height = "51px";
	scoreBoard.style.zIndex = "-50";
	playground.appendChild(scoreBoard);

	var loop1 = new Image();
	loop1.src = "loop1.png";
	loop1.style.position = "absolute";
	loop1.style.left = basketArmX + loopOffsetX + "px";
	loop1.style.top = basketArmY + loopOffsetY + "px";
	loop1.style.opacity = "1";
	loop1.style.zIndex = "-40";
	playground.appendChild(loop1);

	var net1 = new Sprite("net1.png", 76, null);
	net1.load();
	net1.setPosition(basketArmX + loopOffsetX, basketArmY + loopOffsetY);
	net1.div.style.zIndex = "-30";
	playground.appendChild(net1.div);

	shadow = new Image();
	shadow.src = "shadow.png";
	shadow.onload = function(){ shadow.originalWidth = shadow.width; shadow.originalHeight = shadow.height; };
	shadow.style.position = "absolute";
	shadow.style.zIndex = "-20";
	playground.appendChild(shadow);

	arc = new Image();
	arc.src = "arc.png";
	arc.style.position = "absolute";
	arc.style.opacity = liteModeEnabled?"1":".5"; // NDS box does not seem to support CSS opacity
	arc.style.zIndex = "-10"; // NDS box requires explicit zIndex usage
	playground.appendChild(arc);

	ball = new Sprite("ball.png", 38, function(){ this.setPosition(400, 300); setMpMode(false); });
	ball.div.style.position = "absolute";
	ball.div.style.zIndex = "0";
	playground.appendChild(ball.div);

	var board2 = new Image();
	board2.src = "board2.png";
	board2.style.position = "absolute";
	board2.style.right = (playground.clientWidth - basketBoardX) + "px";
	board2.style.top = "0px";
	board2.style.zIndex = "10";
	playground.appendChild(board2);

	var net2 = new Sprite("net2.png", 76, null);
	net2.load();
	net2.setPosition(basketArmX + loopOffsetX, basketArmY + loopOffsetY);
	net2.div.style.zIndex = "20";
	playground.appendChild(net2.div);

	var loop2 = new Image();
	loop2.src = "loop2.png";
	loop2.style.position = loop1.style.position;
	loop2.style.left = loop1.style.left;
	loop2.style.top = loop1.style.top;
	loop2.style.zIndex = "30";
	playground.appendChild(loop2);

	crosshair = new Sprite("crosshair.png", 64, null);
	crosshair.setPosition(300, 150);
	crosshair.div.style.zIndex = "40";
	playground.appendChild(crosshair.div);

	legend = document.createElement("div");
	legend.innerHTML = "";
	legend.style.color = "white";
	legend.style.fontFamily = "Arial Narrow";
	legend.style.fontSize = "100%";
	legend.style.fontWeight = "900";
	legend.style.fontStyle="italic";
	legend.style.background = "url(legend.png)";
	legend.style.backgroundRepeat = "no-repeat";
	legend.style.position = "absolute";
	legend.style.overflow = "hidden";
	legend.style.left = "25px";
	legend.style.bottom = "25px";
	legend.style.width = (400 - 2 * 10) + "px";
	legend.style.height = (80 - 2 * 10) + "px";
	legend.style.padding = "10px";
	legend.style.zIndex = "50";
	playground.appendChild(legend);

	// this is called in ball's onLoad() handler
	// setMpMode(false);
	ball.load();
	crosshair.load();

	// UI handlers
	// for PC browsers and HBBTV box, but not the NDS box:
	// window.addEventListener("keydown", keyDown, true);
	// window.addEventListener("mousedown", mouseDown, true);
	// window.addEventListener("mouseup", mouseUp, true);
	// window.addEventListener("mousemove", mouseMove, true);
	document.onkeydown = keyDown;
	document.onmousedown = mouseDown;
	document.onmouseup = mouseUp;
	document.onmousemove= mouseMove;
	window.setInterval("update()", 20);
}

function keyDown(e)
{
	if (e.which == KEY_F8 || e.which == KEY_BLUE)
	{
		debugEnabled = !debugEnabled;
	}
	if (state == STATE_AIM)
	{
		switch(e.which)
		{
			case KEY_UP:
				crosshairSpeedY = Math.max(crosshairSpeedY - 4, -12);
				break;
			case KEY_DOWN:
				crosshairSpeedY = Math.min(crosshairSpeedY + 4, 12);
				break;
			case KEY_LEFT:
				crosshairSpeedX = Math.max(crosshairSpeedX - 4, -12);
				break;
			case KEY_RIGHT:
				crosshairSpeedX = Math.min(crosshairSpeedX + 4, 12);
				break;
			case KEY_ENTER:
				shoot();
				setState(STATE_SHOT);
				break;
			case KEY_F7:
			case KEY_YELLOW:
				if (mpMode)
				{
					setMpMode(false);
				}
				else if (mpModeServerAvailable)
				{
					setMpMode(true);
				}
				break;
		}
	}
}

function mouseDown(e)
{
	if (state == STATE_AIM && e.button == 0) // left mouse button
	{
		var legendWidth = parseInt(legend.style.width);
		var legendHeight = parseInt(legend.style.height);
		var legendX = parseInt(legend.style.left);
		var legendY = playground.clientHeight - parseInt(legend.style.bottom) - legendHeight;
		if (e.clientX > legendX && e.clientY > legendY && e.clientX < legendX + legendWidth && e.clientY < legendY + legendHeight)
		{
			// copied from keyDown
			if (mpMode)
			{
				setMpMode(false);
			}
			else if (mpModeServerAvailable)
			{
				setMpMode(true);
			}
		}
	}
}

function mouseUp(e)
{
	if (state == STATE_AIM && e.button == 0) // left mouse button
	{
		// copied from keyDown
		shoot();
		setState(STATE_SHOT);
	}
}

function mouseMove(e)
{
	if (state == STATE_AIM)
	{
		if (e.clientX - crosshair.getWidth()/2 > fieldX && e.clientY - crosshair.getHeight()/2 > fieldY && e.clientX + crosshair.getWidth()/2 < fieldX + fieldWidth && e.clientY + crosshair.getHeight()/2 < fieldY + fieldHeight)
		{
			crosshairSpeedX = 0;
			crosshairSpeedY = 0;
			crosshair.setPosition(e.clientX - crosshair.getWidth()/2, e.clientY - crosshair.getHeight()/2);
		}
	}
}

function collidesWithBoard(ballPositionX, ballPositionY)
{
	return (ballPositionY + ball.getHeight() > basketBoardY &&
			ballPositionY < basketBoardY + basketBoardHeight &&
			Math.abs(ballPositionX + ball.getWidth() / 2 - basketBoardX) < ball.getWidth() / 2);
}

function collidesWithArm(ballPositionX, ballPositionY)
{
	return (ballPositionX + ball.getWidth() > basketArmX &&
			ballPositionX < basketArmX + basketArmWidth &&
			Math.abs(ballPositionY + ball.getHeight() / 2 - basketArmY) < ball.getHeight() / 2);
}

function collidesWithRim(ballPositionX, ballPositionY)
{
	return (Math.abs(ballPositionX + ball.getWidth() / 2 - basketRimX) < ball.getWidth() / 2 &&
			Math.abs(ballPositionY + ball.getHeight() / 2 - basketRimY) < ball.getHeight() / 2);
}

function updateBall(idle)
{
	if (idle) // ball idle animation
	{
		if (ball.getFrameCount() > 0) // if loaded
		{
			ball.setCurrentFrame((ball.getCurrentFrame() - 0.25 + ball.getFrameCount()) % ball.getFrameCount());
		}
	}
	else // ball movement
	{
		if (ball.getFrameCount() > 0) // if loaded
		{
			var deltaFrame = Math.max(-ball.getFrameCount()/10, Math.min(ball.getFrameCount()/10, ballSpeedX / 10));
			ball.setCurrentFrame((ball.getCurrentFrame() - deltaFrame + ball.getFrameCount()) % ball.getFrameCount());
		}

		ballSpeedY = Math.min(ballSpeedY + gravityY, 100);

		// piece-wise ball movement for board, arm and rim collisions (to improve collision accuracy)
		var collisionRatioCorrection = 1.05;		// correction ratio to improve collision response
		var minimumRollSpeedX = 2;					// minimum absolute X speed before any rolling occurs
		var ballPositionX = ball.getPositionX();	// temp variable
		var ballPositionY = ball.getPositionY();	// temp variable
		var stepCount = 5;
		for(var i=0;i<stepCount;i++)
		{
			ballSpeedStepX = ballSpeedX / stepCount;
			ballSpeedStepY = ballSpeedY / stepCount;
			ballPositionX = ballPositionX + ballSpeedStepX;
			ballPositionY = ballPositionY + ballSpeedStepY;

			// ball basket collisions
			if (lastShot.ready) // do not calculate any more collisions if a basket has been decided (in case a collision knocks the ball off the basket, causing change in decision)
			{
				continue;
			}
			else if (collidesWithBoard(ballPositionX, ballPositionY))
			{
				lastShot.clean = false;
				ballSpeedX = -ballSpeedX * collisionAttenuation;
				ballSpeedY = ballSpeedY * frictionAttenuation;

				ballSpeedStepX = ballSpeedX / stepCount;
				ballSpeedStepY = ballSpeedY / stepCount;
				for(var j=0;collidesWithBoard(ballPositionX, ballPositionY);j++)
				{
					ballPositionX = ballPositionX + ballSpeedStepX;
					ballPositionY = ballPositionY + ballSpeedStepY;
				}
			}
			else if (collidesWithArm(ballPositionX, ballPositionY))
			{
				lastShot.clean = false;
				var ratioX = (ballPositionX + ball.getWidth() / 2 - (basketArmX + basketArmWidth / 2)) / (basketArmWidth / 2 + ball.getWidth() / 2);
				ballSpeedX = Math.abs(ballSpeedX) * ratioX * frictionAttenuation * collisionRatioCorrection; // no bounce, just lose some momentum
				ballSpeedY = -ballSpeedY * Math.sqrt(1 - ratioX * ratioX) * collisionAttenuation;

				if (ballSpeedX > -minimumRollSpeedX && ballSpeedX <= 0)
				{
					ballSpeedX = -minimumRollSpeedX;
				}
				else if (ballSpeedX < minimumRollSpeedX && ballSpeedX >= 0)
				{
					ballSpeedX = minimumRollSpeedX;
				}

				ballSpeedStepX = ballSpeedX / stepCount;
				ballSpeedStepY = ballSpeedY / stepCount;
				for(var j=0;collidesWithArm(ballPositionX, ballPositionY);j++)
				{
					ballPositionX = ballPositionX + ballSpeedStepX;
					ballPositionY = ballPositionY + ballSpeedStepY;
				}
			}
			else if (collidesWithRim(ballPositionX, ballPositionY))
			{
				lastShot.clean = false;
				var speed = Math.max(3, Math.sqrt(ballSpeedX * ballSpeedX + ballSpeedY * ballSpeedY)) * collisionAttenuation; // ensure a minimum speed so that piecewise movement can remove the collision
				var rbY = (ballPositionY + ball.getHeight()/2 - basketRimY);
				var rbX = (ballPositionX + ball.getWidth()/2 - basketRimX);
				var angleRB = (rbY>0?(3.14159/2):(-3.14159/2)) + 0.1; // avoid divide-by-zero at 90 and -90 degree angles
				if (Math.abs(rbX) > 0.01)
				{
					angleRB = Math.atan(rbY / rbX);
				}
				if (rbX < 0)
				{
					angleRB = (3.14159 + angleRB);
				}
				var angleInvVelocity = (ballSpeedY>0?(3.14159/2):(-3.14159/2)) + 0.1; // avoid divide-by-zero at 90 and -90 degree angles
				if (Math.abs(ballSpeedX) > 0.01)
				{
					angleInvVelocity = Math.atan(ballSpeedY / ballSpeedX);
				}
				if (ballSpeedX < 0)
				{
					angleInvVelocity = (3.14159 + angleInvVelocity);
				}
				angleInvVelocity = (3.14159 + angleInvVelocity);
				var newAngleVelocity = (angleRB + (angleRB - angleInvVelocity) + 2 * 3.14159) % (2 * 3.14159);
				//log("rbY:"+(Math.floor(100*rbY)/100)+",rbX:"+(Math.floor(100*rbX)/100)+",angleRB:"+(Math.floor(100*(angleRB*180/3.14159))/100)+",bSpeedY:"+(Math.floor(100*ballSpeedY)/100)+",bSpeedX:"+(Math.floor(100*ballSpeedX)/100)+",sp:"+(Math.floor(100*speed)/100)+",angleInvVelocity:"+(Math.floor(100*(angleInvVelocity*180/3.14159))/100)+",newAngleVelocity:"+(Math.floor(100*(newAngleVelocity*180/3.14159))/100)+",newSx="+(Math.floor(100*(speed * Math.cos(newAngleVelocity)))/100)+",newSy="+(Math.floor(100*(speed * Math.sin(newAngleVelocity))/100))+",i="+i);
				ballSpeedX = speed * Math.cos(newAngleVelocity);
				ballSpeedY = speed * Math.sin(newAngleVelocity);

				ballSpeedStepX = ballSpeedX / stepCount;
				ballSpeedStepY = ballSpeedY / stepCount;
				for(var j=0;collidesWithRim(ballPositionX, ballPositionY);j++)
				{
					ballPositionX = ballPositionX + ballSpeedStepX;
					ballPositionY = ballPositionY + ballSpeedStepY;
				}
			}
		}

		// ball border collisions
		if (ballPositionX < fieldX)
		{
			ballSpeedX = -ballSpeedX * collisionAttenuation;
			ballSpeedY = ballSpeedY * frictionAttenuation;
			ballPositionX = fieldX;
		}
		if (ballPositionX + ball.getWidth() > fieldX + fieldWidth)
		{
			ballSpeedX = -ballSpeedX * collisionAttenuation;
			ballSpeedY = ballSpeedY * frictionAttenuation;
			ballPositionX = fieldX + fieldWidth - ball.getWidth();
		}
		/* ball does not hit the ceiling (in case the ball is larger than crosshair)
		if (ballPositionY < fieldY)
		{
			ballSpeedX = ballSpeedX * frictionAttenuation;
			ballSpeedY = -ballSpeedY * collisionAttenuation;
			ballPositionY = fieldY;
		}
		*/
		if (ballPositionY + ball.getHeight() > fieldY + fieldHeight)
		{
			ballSpeedX = ballSpeedX * frictionAttenuation;
			ballSpeedY = -ballSpeedY * collisionAttenuation;
			ballPositionY = fieldY + fieldHeight - ball.getHeight();
		}

		ball.setPosition(ballPositionX, ballPositionY);
	}

	// shadow size and position (for both idle and non-idle modes)
	if (shadow.originalWidth > 0 && shadow.originalHeight > 0)
	{
		// NOTE: The shadow image can be scaled only if shadow.originalWidth
		// and shadow.originalHeight have already been initialized, meaning
		// the image has already been loaded (otherwise width and height are
		// overwritten). Also note that modifying shadow.style.width seems to
		// also update shadow.width, so cannot rely on that to keep the original
		// dimensions.
		// Shadow size calculation works but is too slow to use in NDS box. Hence,
		// it is disabled for now.
		if (!liteModeEnabled)
		{
			shadow.style.width = Math.max(0, Math.floor(shadow.originalWidth * ((ball.getPositionY() - fieldHeight / 2) / (fieldHeight / 2)))) + "px";
			shadow.style.height = Math.max(0, Math.floor(shadow.originalHeight * ((ball.getPositionY() - fieldHeight / 2) / (fieldHeight / 2)))) + "px";
		}
	}
	shadow.style.left = (ball.getPositionX() + ball.getWidth() / 2 - shadow.width / 2) + "px";
	shadow.style.top = (fieldHeight - shadow.height) + "px";
}

function updateShot(prevBallPositionX, prevBallPositionY)
{
	prevBallPositionX = prevBallPositionX + ball.getWidth()/2;
	prevBallPositionY = prevBallPositionY + ball.getHeight()/2;
	var ballPositionX = ball.getPositionX() + ball.getWidth()/2;
	var ballPositionY = ball.getPositionY() + ball.getHeight()/2;

	if (!lastShot.ready) // no more updates if shot is already complete or is already determined to be a basket
	{
		// ball path line
		var px1 = prevBallPositionX;
		var py1 = prevBallPositionY;
		var px2 = ballPositionX;
		var py2 = ballPositionY;

		// basket line
		var bx1 = basketArmX + basketArmWidth;
		var by1 = basketArmY;
		var bx2 = basketRimX;
		var by2 = basketRimY;

		if (ballPositionY > prevBallPositionY) // if movement is downward (upward movement produces no result)
		{
			var div = (px1 - px2) * (by1 - by2) - (py1 - py2) * (bx1 - bx2);
			if (div != 0) // if there is an intersection between the two lines
			{
				var x = ((px1 * py2 - py1 * px2) * (bx1 - bx2) - (px1 - px2) * (bx1 * by2 - by1 * bx2)) / div;
				var y = ((px1 * py2 - py1 * px2) * (by1 - by2) - (py1 - py2) * (bx1 * by2 - by1 * bx2)) / div;
				if (((x >= px1 && x <= px2) || (x >= px2 && x <= px1)) && ((y >= py1 && y <= py2) || (y >= py2 && y <= py1))) // if intersection is in actual ball path (not the infinite extension)... note that the line can have a + or a - slope
				{
					if (((x >= bx1 && x <= bx2) || (x >= bx2 && x <= bx1)) && ((y >= by1 && y <= by2) || (y >= by2 && y <= by1))) // if intersection is in actual basket line (not the infinite extension)... note that the line can have a + or a - slope
					{
						lastShot.ready = true;
						lastShot.basket = true;
						lastShot.score = (lastShot.clean?2:1);
						spBasketCount = spBasketCount + 1;
						setLegend("" + lastShot.score + " sayılık basket.");
					}
					else
					{
						lastShot.ready = true;
						lastShot.basket = false;
						lastShot.score = 0;
						setLegend("Atış başarısız.");
					}
				}
				else if (ballPositionY > basketRimY) // we already checked for going downward
				{
					lastShot.ready = true;
					lastShot.basket = false;
					lastShot.score = 0;
					setLegend("Atış başarısız.");
				}
			}
		}
	}

	if ((Math.abs(ballSpeedX) < 0.1 && Math.abs(ballSpeedY) < 0.1) || (ballPositionY > fieldY + 3 * fieldHeight / 4 && ballPositionY > basketRimY && Math.abs(ballSpeedX) < 12 && Math.abs(ballSpeedY) < 2))
	{
		lastShot.complete = true;
		assert(lastShot.ready, "Shot not ready");

		if (mpMode)
		{
			// no state transitions here, transitions are handled in mpHandleResponse() with regard to lastShot.complete parameter
		}
		else
		{
			spScore = Math.max(0, spScore + lastShot.score); // do not allow negative scores (in case spPenalty mode is on)
			updateScoreBoard();
			setState(STATE_AIM);
		}
	}
}

function updateCrosshair()
{
	// crosshair idle animation
	if (crosshair.getFrameCount() > 0) // if loaded
	{
		crosshair.setCurrentFrame((crosshair.getCurrentFrame() + 0.5 + crosshair.getFrameCount()) % crosshair.getFrameCount());
	}

	// crosshair movement
	crosshairSpeedX = (crosshairSpeedX>0?1:-1) * Math.max(0, Math.abs(crosshairSpeedX) - 0.5);
	crosshairSpeedY = (crosshairSpeedY>0?1:-1) * Math.max(0, Math.abs(crosshairSpeedY) - 0.5);
	crosshair.setPosition(crosshair.getPositionX() + crosshairSpeedX, crosshair.getPositionY() + crosshairSpeedY);

	// crosshair border collisions
	if (crosshair.getPositionX() < fieldX)
	{
		crosshairSpeedX = 0;
		crosshair.setPosition(fieldX, crosshair.getPositionY());
	}
	if (crosshair.getPositionX() + crosshair.getWidth() > fieldX + fieldWidth)
	{
		crosshairSpeedX = 0;
		crosshair.setPosition(fieldX + fieldWidth - crosshair.getWidth(), crosshair.getPositionY());
	}
	if (crosshair.getPositionY() < fieldY)
	{
		crosshairSpeedY = 0;
		crosshair.setPosition(crosshair.getPositionX(), fieldY);
	}
	if (crosshair.getPositionY() + crosshair.getHeight() > fieldY + fieldHeight)
	{
		crosshairSpeedY = 0;
		crosshair.setPosition(crosshair.getPositionX(), fieldY + fieldHeight - crosshair.getHeight());
	}

	// arc works fine but is disabled due to performance reasons on NDS box
	if (!liteModeEnabled && ball.getPositionX() + ball.getWidth()/2 > crosshair.getPositionX() + crosshair.getWidth()/2 && ball.getPositionY() + ball.getHeight()/2 > crosshair.getPositionY() + crosshair.getHeight()/2)
	{
		arc.style.visibility = "visible";
		arc.style.left = (crosshair.getPositionX() + crosshair.getWidth()/2) + "px";
		arc.style.top = (crosshair.getPositionY() + crosshair.getHeight()/2) + "px";
		arc.width = (ball.getPositionX() + ball.getWidth()/2 - crosshair.getPositionX() - crosshair.getWidth()/2);
		arc.height = (ball.getPositionY() + ball.getHeight()/2 - crosshair.getPositionY() - crosshair.getHeight()/2);
	}
	else
	{
		arc.style.visibility = "hidden";
	}
}

function update()
{
	var prevBallPositionX = ball.getPositionX();
	var prevBallPositionY = ball.getPositionY();

	switch(state)
	{
		case STATE_AIM:
			updateBall(true);
			updateCrosshair();
			break;
		case STATE_SHOT:
			updateBall(false);
			updateShot(prevBallPositionX, prevBallPositionY);
			break;
		case STATE_MP_AIM:
			updateBall(true);
			break;
		case STATE_MP_SHOT:
			updateBall(false);
			updateShot(prevBallPositionX, prevBallPositionY);
			break;
		case STATE_MP_INIT:
			updateBall(true);
			break;
	}

	mpModeUpdateCounter = (mpModeUpdateCounter + 1) % 100;
	if (mpModeUpdateCounter == 0 && !mpMode)
	{
		mpQuery("cmd=hasgame", false); // server availability check
	}
}

function setLegend(str)
{
	if (tempLegendPrefix)
	{
		legend.innerHTML = tempLegendPrefix + str;
		tempLegendPrefix = null;
	}
	else
	{
		if (legend.innerHTML != str)
		{
			legend.innerHTML = str;
		}
	}
}

function updateLegend()
{
	switch(state)
	{
		case STATE_AIM:
			setLegend(mpMode?
				("Sıra sizde, lütfen atış yapınız.<br>Tek başına oynamak için <img src='yellow.png' style='vertical-align: middle'> tuşuna basınız."):
				(mpModeServerAvailable?
					(mpModeGameAvailable?"Lütfen atış yapınız.<br>Çevrimiçi oyuna katılmak için <img src='yellow.png' style='vertical-align: middle'> tuşuna basınız.":"Lütfen atış yapınız.<br>Çevrimiçi oyun açmak için <img src='yellow.png' style='vertical-align: middle'> tuşuna basınız."):
					("Lütfen atış yapınız.<br>Çevrimiçi bağlantı mevcut değil.")));
			break;
		case STATE_SHOT:
			setLegend("");
			break;
		case STATE_MP_AIM:
			setLegend("Sıra rakibinizde, lütfen bekleyiniz.");
			break;
		case STATE_MP_SHOT:
			setLegend("");
			break;
		case STATE_MP_INIT:
			setLegend("Bağlanılıyor, lütfen bekleyiniz.");
			break;
		default:
			assert(false, "Unknown state (3)");
			break;
	}
}

function updateScoreBoard(parsedResponse)
{
	if (mpMode && parsedResponse && mpPlayers)
	{
		var point1 = parsedResponse.find("point1");
		var point2 = parsedResponse.find("point2");
		if (point1) { mpPlayers[0].point = parseInt(point1); }
		if (point2) { mpPlayers[1].point = parseInt(point2); }
	}

	if (mpMode)
	{
		scoreBoard.style.color = "red";

		if (mpNick && mpPlayers)
		{
			var playerIndex = (mpNick==mpPlayers[0].nick?0:1);
			var opponentIndex = 1 - playerIndex;
			scoreBoard.innerHTML = "<table style='width: 100%'><tr><td style='text-align: center; font-size: 75%; width: 50%'>" + (opponentIndex==0?"Rakip":"Oyuncu"/*mpPlayers[0].nick*/) + "</td><td style='text-align: center; font-size: 75%; width: 50%'>" + (opponentIndex==1?"Rakip":"Oyuncu"/*mpPlayers[1].nick*/) + "</td></tr><tr><td style='width: 50%; text-align: center;'>" + (mpPlayers[0].point?mpPlayers[0].point:0) + "</td><td style='width: 50%; text-align: center;'>" + (mpPlayers[1].point?mpPlayers[1].point:0) + "</td></tr></table>";
		}
	}
	else
	{
		scoreBoard.style.color = "white";

		var spScoreValue = spScore + spBasketCount - spShotCount; // derived value to keep the actually superior score, taking into account the spBasketCount and spShotCount besides spScore
		var oldSpScoreValueCookie = getCookie(spCookieName);
		if (oldSpScoreValueCookie)
		{
			var oldSpScoreValue = parseInt(oldSpScoreValueCookie);
			if (spScoreValue > oldSpScoreValue)
			{
				scoreBoard.style.color = "yellow";
				setCookie(spCookieName, "" + spScoreValue);
			}
		}
		else
		{
			setCookie(spCookieName, "" + spScoreValue);
		}

		scoreBoard.innerHTML = "<table style='width: 100%'><tr><td>Skor: </td><td>" + spScore + "</td></tr><tr style='font-size: 75%; vertical-align: middle'><td>Atış: </td><td>" + spBasketCount + "/" + spShotCount + " (%" + (Math.floor(100*spBasketCount/(spShotCount==0?1:spShotCount))) + ")</td></tr></table>";
	}
}