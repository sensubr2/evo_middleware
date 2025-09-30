/**
 * Provides a set of interfaces that provides information about STB.
 * @class This is a static class (implicit object) that provides interface for retreiving STB information.
 * @constructor
 * @name StbInfo
 */
var StbInfo = (function(){

    var StbInfoInstance = {};
    StbInfoInstance.theObject = document.getElementById('__$NDS$_StbInfo');
    try
    {
        if(StbInfoInstance.theObject == undefined)
        {
            StbInfoInstance.theObject    = document.createElement('object');
            StbInfoInstance.theObject.id = '__$NDS$_StbInfo';
            StbInfoInstance.theObject.setAttribute('type', 'application/NDS-JS-EXT-StbInfo');

            StbInfoInstance.theObject.setAttribute('width', '0');
            StbInfoInstance.theObject.setAttribute('height','0');
            document.body.appendChild(StbInfoInstance.theObject);
        }
    }
    catch(ex)
    {
        //TODO: Needs atleast a Debug print reporting failure
    }

    /**
     * The isHdBox is a static method of StbInfo class used to get the mode (HD/SD).
     *
     * @static
     * @function
     * @memberOf StbInfo
     * @name isHdBox
     * @return  {Bool} a Bool value representing the curent resolution of the STB.
     * If resolution is 1280X720P or 1920X1080I returns true else false
     */
    StbInfoInstance.isHdBox = function(){
        var ret = false;
        var resolution = StbInfoInstance.theObject.isHdBox();
        if(resolution == 1)
        {
            ret = true;
        }
        return ret;
    };

    /**
     * The getActiveResolution is a static method of StbInfo class used to get the current resolution.
     *
     * @static
     * @function
     * @memberOf StbInfo
     * @name getActiveResolution
     * @return  {String} a string value representing the curent resolution of the STB.
     * 640X480P, 720X480I, 720X480P, 720X576I, 720X576, 1280X720P, 1920X1080I
     */
    StbInfoInstance.getActiveResolution = function(){
        var resolution = StbInfoInstance.theObject.getActiveResolution();
        return resolution;
    };

    /**
     * The getSTbIdentity is a static method of StbInfo class used to get the STB Identification number.
     *
     * @static
     * @function
     * @memberOf StbInfo
     * @name getStbIdentity
     * @return  {String} a string value representing the STB Identity
     */
    StbInfoInstance.getStbIdentity = function(){
        var StbIdentity = StbInfoInstance.theObject.getStbIdentity();
        return StbIdentity;
    };

    /**
     * The getStbLang is a static method of StbInfo class used to get the current box language
     * <br>
     * Current language will be returned as string in the format of ISO639 language code like 'eng' for English<br>
     * Application can only query the language but cannot modify the box language
     *
     * @static
     * @function
     * @memberOf StbInfo
     * @name getStbLang
     * @return  {String} a string value representing current box language
     */
    StbInfoInstance.getStbLang = function(){
        var stbLang;
        if (StbInfoInstance.theObject != undefined)
        {
            stbLang = StbInfoInstance.theObject.getStbLang();
        }
        return stbLang;
    };

    return StbInfoInstance;
}());
