/**
 * Provides a set of static interfaces to query the service group ID of the Set Top Box.
 * Application needs to use the API of this class before the validation (While connecting
 * to the VOD portal, the launcher shall check the STB for a valid service group id) of
 * service group of STB & session creation for VOD, as STB service group id may change without
 * any prior notification to application.
 * @class This is the static class to obtain the service group ID of the Set Top Box. 
 * @constructor
 * @name CableVOD
 */
var CableVOD = (function(){


var CableVODInstance = {};

    CableVODInstance.theObject = document.getElementById('CableVODInstance');
    try
    {
        if(CableVODInstance.theObject == undefined)
        {
            CableVODInstance.theObject    = document.createElement('object');
            CableVODInstance.theObject.id = '__$NDS$_CableVOD';//TODO - make it very unique
            CableVODInstance.theObject.setAttribute('type','application/NDS-JS-EXT-CableVOD');

            CableVODInstance.theObject.setAttribute('width','0');
            CableVODInstance.theObject.setAttribute('height','0');
            CableVODInstance.theObject.setAttribute('onGroupIdAcquire', 'CableVOD.onGroupIdAcquire();');
            document.body.appendChild(CableVODInstance.theObject);
        }
    }
    catch(ex)
    {
        alert("CableVODInstance Object Creation Failed: " + ex.message);
    }
    
    
    /**
     * The constant to acquire the service group id from barker transport stream.
     * @constant
     * @memberOf CableVOD
     * @name GROUP_ID_SOURCE_ACQ_VODBARKER_TS
     */
    CableVODInstance.GROUP_ID_SOURCE_ACQ_VODBARKER_TS = CableVODInstance.theObject.GROUP_ID_SOURCE_ACQ_VODBARKER_TS;
    
    /**
     * The getServiceGroupID is a static method of CableVOD class and used to get the service group id of STB.
     * 
     *
     * @static
     * @function
     * @memberOf CableVOD
     * @name getServiceGroupID
     * @param source_type {Integer} Supports only GROUP_ID_ACQUIRE_BARKER_TS.
     * @param forced_acquire {Bool} If true triggers service group discovery(for testing purpose only) else queries.
     *
     * @return  {Integer} A valid id if request is successful (> Zero)
     *                    In case of failure returns 0.
     *                    In case of acquisition in progress returns -1.
     */
    CableVODInstance.getServiceGroupID = function(source_type, forced_acquire){
        var groupID = 0;
        if(CableVOD.theObject != undefined)
        {
            if(source_type == undefined || (forced_acquire == undefined ))
            {
                alert("getServiceGroupID: Wrong Argument");
            }
            else
            {
                groupID = CableVODInstance.theObject.getServiceGroupID(source_type, forced_acquire);
            }
        }
        else
        {
            alert("CableVOD Object Not Yet Created ");
        }   
      return groupID;
    };
    
    CableVODInstance.onGroupIdAcquire = function()
    {
        if(CableVODInstance.theObject != undefined)
        {
            if(CableVODInstance.acquireListener != null)
            {
                var groupID = CableVOD.getServiceGroupID(CableVOD.GROUP_ID_SOURCE_ACQ_VODBARKER_TS, false);
                CableVODInstance.acquireListener(groupID);
            }
            else
            {
                alert("Listener Object undefined");
            }
        }
   };
    return CableVODInstance;

}());