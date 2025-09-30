/**
 * Provides a set of interfaces for accesing the IVG related Information.
 * Through IVG, application can get data about user profile like Card id, Personal bits,
 * Stb Id, Subscriber ID, Subscriber Name etc.
 * @class This is a static class (implicit object) that provides interface for IVG related information.
 * @name IVG
 * @return {object} 		IVG Object.
 */
var IVG = (function(){
    var iVGInstance = {};
	var userProfileInstance = null;
	
    iVGInstance.theObject = document.getElementById('__$NDS$_IVG');
    try
    {
        if(iVGInstance.theObject == null)
        {
            iVGInstance.theObject    = document.createElement('object');
            iVGInstance.theObject.id = '__$NDS$_IVG';
            iVGInstance.theObject.setAttribute('type', 'application/NDS-JS-EXT-IVG');

            iVGInstance.theObject.setAttribute('width', '0');
            iVGInstance.theObject.setAttribute('height','0');
            document.body.appendChild(iVGInstance.theObject);
        }
    }
    catch(ex)
    {
        
    }
	
    /**
	 * The iVG.UserProfile object enables applications to query the subscriber's 
	 * profile in the STB and retrieve information such as their smart card ID, 
	 * zip code, etc. The application can get access to the User Profile instance 
	 * through the IVG.getUserProfile().
	 * @see IVG#getUserProfile
	 * @name UserProfile
	 * @class This is a class that represents the UserProfile
	 * 
	 *      <p><u>Sample Code:</u></p>
	 *      <pre>
	 *           var userProfile = undefined;
	 *           function getUserProfileObj()
	 *           {
	 *               userProfile = IVG.getUserProfile();
	 *               if(userProfile != undefined)
	 *               {
	 *                   // get Personal bits
	 *                   var PRBits = userProfile.getPRBits(startBit, numberOfBits);
	 *                   // getting the state of master applicaion
	 *                   var SubscriberName =  userProfile.getSubscriberName();
	 *                   // check if entered pin is matching or not	
	 *                   var checkpin = userProfile.theObject.checkPIN("0000");
	 *               }
	 *           }
	 *           
	 *      </pre>
	 */
     
	 iVGInstance.getUserProfile = function(){
	 
			if(userProfileInstance == null)
			{
				userProfileInstance = iVGInstance.theObject.getUserProfile();
			}
			
			return userProfileInstance;
		};
		
	return iVGInstance;
}());
	
