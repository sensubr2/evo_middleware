/*
 *
 * Type        : USER SCRIPT
 * JSClass     : keyboard
 * Discription : This is the static class that provides keyboard
 *		 information and interfaces to set and get the text via keyboard.
 *
 */
var keyboard = (function()
{
	var kIns = {};

	kIns.ob = document.getElementById('__$NDS$_keyboard');
	try
	{
        if(kIns.ob == undefined)
        {
            kIns.ob    = document.createElement('object');
            kIns.ob.id = '__$NDS$_keyboard';
            kIns.ob.setAttribute('type', 'Application/NDS-JS-EXT-Keyboard');
			kIns.ob.setAttribute('onActive', 'keyboard.defaultonActive();');
			kIns.ob.setAttribute('height', '0');
			kIns.ob.setAttribute('width', '0');
			document.body.appendChild(kIns.ob);
        }
	}
	catch(ex)
	{
	   alert("keyboard Object Creation Exception : " + ex.message);
	}

	/**
     * The getText is a static method of keyboard class, used to get the already existing text from the input box.
     *
     * @static
     * @function
     * @memberOf keyboard
     * @name getText
     * @return  {string}  Returns the string present in the input text box.
     *
     */
	kIns.getText = function()
    {
        var ret = null;
        if(kIns.ob != undefined)
        {
            ret = kIns.ob.getText();
        }
        else
        {
            alert("keyboard Object Not Yet Created ");
        }
        return ret;
    };

	/**
     * The setText is a static method of keyboard class, used to set the text back to the input box.
     *
     * @static
     * @function
     * @memberOf keyboard
     * @name setText
     * @return
     *
     */
	kIns.setText = function(text)
	{
		if(kIns.ob != undefined)
		{
			var str;
			if(text == null)
	        {
	           str = "";
	        }
	        else
	        {
	       	   str = text;
	        }
			kIns.ob.setText(str);
		}
		else
		{
		     alert("kIns Not Yet Created ");
		}
	};

	/**
     * The cancel is a static method of keyboard class, used to cancel/hide the user keyboard.
     *
     * @static
     * @function
     * @memberOf keyboard
     * @name cancel
     * @return
     *
     */
	kIns.cancel = function()
	{
		if(kIns.ob != undefined)
		{
			kIns.ob.cancel();
		}
		else
		{
		     alert("kIns Not Yet Created ");
		}
	};

	/**
     * The isHD is a static method of keyboard class, used to get the current resolution of the screen.
     *
     * @static
     * @function
     * @memberOf keyboard
     * @name isHD
     * @return {boolean} TRUE if it is HD resolution
						 FALSE if it is SD resolution
     *
     */
	kIns.isHD = function()
    {
        var resolution = false;
        if(kIns.ob != undefined)
        {
            resolution = kIns.ob.isHD();
        }
        else
        {
            alert("keyboard Object Not Yet Created ");
        }
        return resolution;
    };

	/**
     * The isPwd is a static method of keyboard class, used to get whether the input box is of type "password".
     *
     * @static
     * @function
     * @memberOf keyboard
     * @name isPwd
     * @return {boolean} TRUE  if input box type is password
						 FALSE if input box type is not password
     *
     */
	kIns.isPwd = function()
    {
        var pwd = false;
        if(kIns.ob != undefined)
        {
            pwd = kIns.ob.isPwd();
        }
        else
        {
            alert("keyboard Object Not Yet Created ");
        }
        return pwd;
    };

	/**
     * The getLang is a static method of keyboard class used to get the current box language
     * <br>
     * Current language will be returned as string in the format of ISO639 language code like 'eng' for English<br>
     * Application can only query the language but cannot modify the box language
     *
     * @static
     * @function
     * @memberOf keyboard
     * @name getLang
     * @return  {String} a string value representing current box language
     */
	kIns.getLang = function()
    {
        var lang = null;
        if(kIns.ob != undefined)
        {
            lang = kIns.ob.getLang();
        }
        else
        {
            alert("keyboard Object Not Yet Created ");
        }
        return lang;
    };

	kIns.onActive = null;

	/*default handler*/
	kIns.defaultonActive = function()
	{
    	if(kIns.onActive != null)
        {
			kIns.onActive();
        }
    };
	return kIns;
}());