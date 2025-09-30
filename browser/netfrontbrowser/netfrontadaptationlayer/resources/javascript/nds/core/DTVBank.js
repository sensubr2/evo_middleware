/*
 *
 * Type        : USER SCRIPT
 * JSClass     : DTVBank
 * Discription : This is the static class that exposes secured DTVBank API's.
 *
 */
var DTVBank = (function(){

	var DTVBankIns = {};

	DTVBankIns.obj = document.getElementById('__$NDS$_DTVBank');
	try
	{
		if (DTVBankIns.obj == undefined)
        {
            DTVBankIns.obj    = document.createElement('object');
            DTVBankIns.obj.id = '__$NDS$_DTVBank';
            DTVBankIns.obj.setAttribute('type','application/NDS-JS-EXT-DTVBank');
			DTVBankIns.obj.setAttribute('width','0');
            DTVBankIns.obj.setAttribute('height','0');
			document.body.appendChild(DTVBankIns.obj);
        }
	}catch(ex)
	{
	   alert("DTVBank object Creation Exception : " + ex.message);
	}

	/**
     * The transact is a static method of DTVBank class, used to initiate the Banking transaction.
     *
     * @static
     * @function
     * @memberOf DTVBank
     * @name transact
     * @return {JSON String} Returns the JSON string.
     *
     */
	DTVBankIns.transact = function(targetIP, targetPORT, timeOut, accoutOut, accoutIn, transPassword,
								cardValidDate, dynamicPassword, randomNum, CVN2, xmlData)
	{
		if (DTVBankIns.obj != undefined)
		{
			try{
			var result;
			result = DTVBankIns.obj.transact(targetIP, targetPORT, timeOut, accoutOut, accoutIn, transPassword,
								cardValidDate, dynamicPassword, randomNum, CVN2, xmlData);
			return result;
			}
			catch(e){
				alert("transact Error: " + e.message);
			}
		}
		else
		{
			alert("DTVBankIns Not Yet Created ");
		}
	};
return DTVBankIns;

}());
