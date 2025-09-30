/*
 *
 * Type        : USER SCRIPT
 * JSClass     : IME
 * Discription : This is the static class that provides Chinese IME
 *		 information and interfaces to get pinyin and Chinese strings.
 *
 */

var Ime = (function()
{
	var imeIns = {};

	imeIns.ob = document.getElementById('__$NDS$_IME');
	try
	{
		if(imeIns.ob == undefined)
		{
			imeIns.ob    = document.createElement('object');
			imeIns.ob.id = '__$NDS$_IME';
			imeIns.ob.setAttribute('type', 'application/NDS-JS-EXT-Ime');
			imeIns.ob.setAttribute('height', '0');
			imeIns.ob.setAttribute('width', '0');
			document.body.appendChild(imeIns.ob);
		}
	}
	catch(ex)
	{
		alert("IME Object Creation Exception : " + ex.message);
	}

	/**
     * Method used to get the possible number of pinyin strings for the numeric input values.
     *
     * @static
     * @function
     * @memberOf Ime
     * @name getChinesePinyinStrings
     * @param input {String} Numeric inputs (0 - 9).
     * @return  string{} returns an array of pinyin strings.
				Empty String Array{} is returned if no possible pinyin combinations are available for given numeric inputs.
				undefined is returned if any error occurs.
     */
	imeIns.getChinesePinyinStrings = function(input)
    {
        var ret;
		var str;
        if (imeIns.ob != undefined)
        {
			ret = imeIns.ob.getChinesePinyinStrings(input);
			if (ret != undefined)
			{
				if (ret.length === 0)
				{
					str = new Array(); // Sending empty array
				}
				else
				{
					str = ret.split(",");
				}
			}
		}
        else
        {
            alert("IME Object Not Yet Created ");
        }
        return str;
    };

	/**
     * Method used to get the possible number of Chinese strings for the selected pinyin strings.
     *
     * @static
     * @function
     * @memberOf Ime
     * @name getChineseChars
     * @param pinyin {String} Pinyin strings obtained by getChinesePinyinStrings() method.
     * @return - string{} returns an array of Chinese strings.
			   - Empty String array{} is returned if no possible Chinese combinations are available for given pinyin strings.
			   - undefined is returned if any error occurs.
     */
	imeIns.getChineseChars = function(pinyin)
    {
        var ret;
		var str;
		if(imeIns.ob != undefined)
        {
			ret = imeIns.ob.getChineseChars(pinyin);
			if (ret != undefined)
			{
				if (ret.length === 0)
				{
					str = new Array(); //Sending empty array
				}
				else
				{
					str = ret.split(""); //Splitting the UTF-8 encoded in to array of Chinese Characters
				}
			}
		}
        else
        {
            alert("IME Object Not Yet Created ");
        }
        return str;
    };
return imeIns;
}());
