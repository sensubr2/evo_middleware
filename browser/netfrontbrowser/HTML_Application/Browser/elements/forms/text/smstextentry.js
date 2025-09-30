// global vars (can be set externally)
var SMSTEXTENTRY_CapsLock = true;
var SMSTEXTENTRY_KeyTimeoutMS = 1000; // default to 1 second

// static vars
var SMSTEXTENTRY_lastkey=-1;
var SMSTEXTENTRY_lastkeyconverted=-1;
var SMSTEXTENTRY_lastkeytimer=-1;

// This function catches the text entry into a form to allow SMS-style text entry using numeric keys
function SMSTEXTENTRY_FormTextChanged(formtextentry, e)
{
	var textlength=formtextentry.value.length;
	var newkey=e.which;
	var ret=true;

	if ((newkey == 43) || (newkey == 524608)) // 524608 is NDS "+"/"INFO" key on remote
	{
		// "+" key toggles capslock
		SMSTEXTENTRY_CapsLock = !SMSTEXTENTRY_CapsLock;
		SMSTEXTENTRY_lastkey=-1;
		SMSTEXTENTRY_lastkeyconverted=-1;

		// reset last keypress timer
		clearTimeout(SMSTEXTENTRY_lastkeytimer);
		SMSTEXTENTRY_lastkeytimer=-1;

		// override default keypress event
		ret=false; 
	}
	else if ((newkey >= 48) && (newkey <= 57)) // keycodes "0" - "9"
	{
		var convertedkey="";

		// convert ascii to decimal (0-9)
		newkey-=48;

		//check for previous char
		if ((newkey==SMSTEXTENTRY_lastkey) || (SMSTEXTENTRY_lastkey==-1))
		{
			if (SMSTEXTENTRY_lastkey!=-1)
			{
				// delete the previous char from the form value
				formtextentry.value = formtextentry.value.substring(0, textlength-1);
			}

			// do the numeric to alpha conversion
			switch(newkey)
			{
				case 1:
					switch(SMSTEXTENTRY_lastkeyconverted)
					{
						default:
						case -1:
							convertedkey=" ";
							break;
						case " ":
							convertedkey="@";
							break;
						case "@":
							convertedkey="1";
							break;
					}
					break;
				case 2:
					switch(SMSTEXTENTRY_lastkeyconverted)
					{
						default:
						case -1:
							convertedkey=(SMSTEXTENTRY_CapsLock?"A":"a");
							break;
						case "a":
						case "A":
							convertedkey=(SMSTEXTENTRY_CapsLock?"B":"b");
							break;
						case "b":
						case "B":
							convertedkey=(SMSTEXTENTRY_CapsLock?"C":"c");
							break;
						case "c":
						case "C":
							convertedkey="2";
							break;
					}
					break;
				case 3:
					switch(SMSTEXTENTRY_lastkeyconverted)
					{
						default:
						case -1:
							convertedkey=(SMSTEXTENTRY_CapsLock?"D":"d");
							break;
						case "d":
						case "D":
							convertedkey=(SMSTEXTENTRY_CapsLock?"E":"e");
							break;
						case "e":
						case "E":
							convertedkey=(SMSTEXTENTRY_CapsLock?"F":"f");
							break;
						case "f":
						case "F":
							convertedkey="3";
							break;
					}
					break;
				case 4:
					switch(SMSTEXTENTRY_lastkeyconverted)
					{
						default:
						case -1:
							convertedkey=(SMSTEXTENTRY_CapsLock?"G":"g");
							break;
						case "g":
						case "G":
							convertedkey=(SMSTEXTENTRY_CapsLock?"H":"h");
							break;
						case "h":
						case "H":
							convertedkey=(SMSTEXTENTRY_CapsLock?"I":"i");
							break;
						case "i":
						case "I":
							convertedkey="4";
							break;
					}
					break;
				case 5:
					switch(SMSTEXTENTRY_lastkeyconverted)
					{
						default:
						case -1:
							convertedkey=(SMSTEXTENTRY_CapsLock?"J":"j");
							break;
						case "j":
						case "J":
							convertedkey=(SMSTEXTENTRY_CapsLock?"K":"k");
							break;
						case "k":
						case "K":
							convertedkey=(SMSTEXTENTRY_CapsLock?"L":"l");
							break;
						case "l":
						case "L":
							convertedkey="5";
							break;
					}
					break;
				case 6:
					switch(SMSTEXTENTRY_lastkeyconverted)
					{
						default:
						case -1:
							convertedkey=(SMSTEXTENTRY_CapsLock?"M":"m");
							break;
						case "m":
						case "M":
							convertedkey=(SMSTEXTENTRY_CapsLock?"N":"n");
							break;
						case "n":
						case "N":
							convertedkey=(SMSTEXTENTRY_CapsLock?"O":"o");
							break;
						case "o":
						case "O":
							convertedkey="6";
							break;
					}
					break;
				case 7:
					switch(SMSTEXTENTRY_lastkeyconverted)
					{
						default:
						case -1:
							convertedkey=(SMSTEXTENTRY_CapsLock?"P":"p");
							break;
						case "p":
						case "P":
							convertedkey=(SMSTEXTENTRY_CapsLock?"Q":"q");
							break;
						case "q":
						case "Q":
							convertedkey=(SMSTEXTENTRY_CapsLock?"R":"r");
							break;
						case "r":
						case "R":
							convertedkey=(SMSTEXTENTRY_CapsLock?"S":"s");
							break;
						case "s":
						case "S":
							convertedkey="7";
							break;
					}
					break;
				case 8:
					switch(SMSTEXTENTRY_lastkeyconverted)
					{
						default:
						case -1:
							convertedkey=(SMSTEXTENTRY_CapsLock?"T":"t");
							break;
						case "t":
						case "T":
							convertedkey=(SMSTEXTENTRY_CapsLock?"U":"u");
							break;
						case "u":
						case "U":
							convertedkey=(SMSTEXTENTRY_CapsLock?"V":"v");
							break;
						case "v":
						case "V":
							convertedkey="8";
							break;
					}
					break;
				case 9:
					switch(SMSTEXTENTRY_lastkeyconverted)
					{
						default:
						case -1:
							convertedkey=(SMSTEXTENTRY_CapsLock?"W":"w");
							break;
						case "w":
						case "W":
							convertedkey=(SMSTEXTENTRY_CapsLock?"X":"x");
							break;
						case "x":
						case "X":
							convertedkey=(SMSTEXTENTRY_CapsLock?"Y":"y");
							break;
						case "y":
						case "Y":
							convertedkey=(SMSTEXTENTRY_CapsLock?"Z":"z");
							break;
						case "z":
						case "Z":
							convertedkey="9";
							break;
					}
					break;
				case 0:
					switch(SMSTEXTENTRY_lastkeyconverted)
					{
						default:
						case -1:
							convertedkey=" ";
							break;
						case " ":
							convertedkey=".";
							break;
						case ".":
							convertedkey=",";
							break;
						case ",":
							convertedkey="!";
							break;
						case "!":
							convertedkey="0";
							break;
					}
					break;
			}
		}

		SMSTEXTENTRY_lastkey = newkey;

		// restart the inter-keypress timeout
		clearTimeout(SMSTEXTENTRY_lastkeytimer);
		SMSTEXTENTRY_lastkeytimer=-1;
		SMSTEXTENTRY_lastkeytimer = setTimeout("SMSTEXTENTRY_KeyTimerCallback()", SMSTEXTENTRY_KeyTimeoutMS);

		if (convertedkey != "")
		{
			newkey=convertedkey;
			SMSTEXTENTRY_lastkeyconverted=convertedkey;
		}

		// add the new character to the form text entry value		
		formtextentry.value += newkey;
		
		// override default keypress event
		ret=false; 
	}
	else
	{
		// non numeric key
		SMSTEXTENTRY_lastkey=-1;
		SMSTEXTENTRY_lastkeyconverted=-1;

		// reset last keypress timer
		clearTimeout(SMSTEXTENTRY_lastkeytimer);
		SMSTEXTENTRY_lastkeytimer=-1;

		// pass the event to the default handler
		ret=true;
	}
	return ret;
}

function SMSTEXTENTRY_KeyTimerCallback()
{
	// the last keypress has timeout out
	SMSTEXTENTRY_lastkeytimer = -1;	

	// reset the last keypress information
	SMSTEXTENTRY_lastkey=-1;
	SMSTEXTENTRY_lastkeyconverted=-1;
}

// This function outputs help text for SMS text entry to the document
function SMSTEXTENTRY_OutputHelpText()
{
	document.write("<table><tbody>");
	document.write("<tr><td colspan=3>Text Entry</td></tr>");
	document.write("<tr><td>1&nbsp;&nbsp;&nbsp;&nbsp;</td><td>2&nbsp;&nbsp;&nbsp;&nbsp;</td><td>3&nbsp;&nbsp;&nbsp;&nbsp;</td></tr>");
	document.write("<tr><td>&nbsp;@&nbsp;&nbsp;&nbsp;</td><td>abc&nbsp;&nbsp;</td><td>def&nbsp;&nbsp;</td></tr>");
	document.write("<tr><td>4&nbsp;&nbsp;&nbsp;&nbsp;</td><td>5&nbsp;&nbsp;&nbsp;&nbsp;</td><td>6&nbsp;&nbsp;&nbsp;&nbsp;</td></tr>");
	document.write("<tr><td>ghi&nbsp;&nbsp;</td><td>jkl&nbsp;&nbsp;</td><td>mno&nbsp;&nbsp;</td></tr>");
	document.write("<tr><td>7&nbsp;&nbsp;&nbsp;&nbsp;</td><td>8&nbsp;&nbsp;&nbsp;&nbsp;</td><td>9&nbsp;&nbsp;&nbsp;&nbsp;</td></tr>");
	document.write("<tr><td>pqrs&nbsp;</td><td>tuv&nbsp;&nbsp;</td><td>wxyz&nbsp;</td></tr>");
	document.write("<tr><td>0&nbsp;&nbsp;&nbsp;&nbsp;</td><td>+&nbsp;&nbsp;&nbsp;&nbsp;</td><td>&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;</td></tr>");
	document.write("<tr><td>&nbsp;.,!&nbsp;&nbsp;</td><td>CAPS&nbsp;</td><td>&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;</td></tr>");
	document.write("</tbody></table>");
}
