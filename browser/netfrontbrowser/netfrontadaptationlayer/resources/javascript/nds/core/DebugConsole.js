/**
 * Provides a set of interfaces to enable the logs based on the severity and to support logging.
 * @class This is a static class (implicit object) that provides interface to support logging.
 * @constructor
 * @name DebugConsole
 */

var DebugConsole =  (function(){
	var DebugConsoleInstance = {};
	DebugConsoleInstance.theObject = document.getElementById('DebugConsoleInstance');
	try{
		if(DebugConsoleInstance.theObject == undefined)
		{
            DebugConsoleInstance.theObject    = document.createElement('object');
            DebugConsoleInstance.theObject.id = '__$NDS$_DebugConsole';
            DebugConsoleInstance.theObject.setAttribute('type', 'application/NDS-JS-EXT-DebugConsole');

            DebugConsoleInstance.theObject.setAttribute('width', '0');
            DebugConsoleInstance.theObject.setAttribute('height','0');
            document.body.appendChild(DebugConsoleInstance.theObject);
        }
    }
    catch(ex)
    {

    }

	/**
    * A constant which has to be used with functions enableLevel and log 
    * for the fatal error logs.
    * @static
    * @constant
    * @memberOf DebugConsole
    * @name ENABLE_FATAL_ERROR_LOG 
    * @value 1
    */
	DebugConsoleInstance.ENABLE_FATAL_ERROR_LOG = 1;

	/**
    * A constant which has to be used with functions enableLevel and log
    * for the error logs.
    * @static
    * @constant
    * @memberOf DebugConsole
    * @name ENABLE_ERROR_LOG 
    * @value 2
    */		
	DebugConsoleInstance.ENABLE_ERROR_LOG = 2;	

	/**
    * A constant which has to be used with functions enableLevel and log
    * for the the debug logs.
    * @static
    * @constant
    * @memberOf DebugConsole
    * @name ENABLE_INFO_LOG 
    * @value 3
    */	
	DebugConsoleInstance.ENABLE_INFO_LOG = 3;

	/**
    * A constant which has to be used with functions enableLevel and log 
    * for the exit logs of a function.
    * @static
    * @constant
    * @memberOf DebugConsole
    * @name ENABLE_EXIT_LOG 
    * @value 4
    */		
	DebugConsoleInstance.ENABLE_EXIT_LOG = 4;	

	/**
    * A constant which has to be used with functions enableLevel and log
    * for the entry logs of a function.
    * @static
    * @constant
    * @memberOf DebugConsole
    * @name ENABLE_ENTRY_LOG 
    * @value 5
    */		
	DebugConsoleInstance.ENABLE_ENTRY_LOG = 5;

	/**
    * Method to enable the log based on the the given severity. 
    * 
    * @static
    * @function
    * @memberOf DebugConsole
    * @name enableLevel
	*
	* @param {UBYTE} 		level:
	*							It can be from ENABLE_ENTRY_LOG - ENABLE_FATAL_ERROR_LOG.
	*
    * @return {Boolean} 		true - If it eables a log succesfully.
    *							false - else.
    */
	DebugConsoleInstance.enableLevel = function(level){
		return DebugConsoleInstance.theObject.enableLevel(level);
	}

	/**
    * Method to add a log. 
    * 
    * @static
    * @function
    * @memberOf DebugConsole
    * @name log
	*
	* @param {UBYTE} 		level:
	*							This level should be equal to or less than the level 
	*							which was used to enable.
	*						message:
	*							The body of the log.
	*
    * @return {Boolean} 		true - If the parameter(level) is valid.
    *							false - else.
    */
	DebugConsoleInstance.log = function(level, message){
		return DebugConsoleInstance.theObject.log(level, message);
	}
	
	return DebugConsoleInstance;
}());
