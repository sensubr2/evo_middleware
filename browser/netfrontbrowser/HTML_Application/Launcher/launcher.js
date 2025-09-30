/**
 * @projectDescription embedded launcher for KBW VOD
 * @author  nageshm@nds.com
 * @version 1.9.10 patched
 * 
 */
/*jslint white: true, browser: true, evil: true, onevar: true, undef: true, nomen: true, eqeqeq: true, plusplus: true, bitwise: true, newcap: true, immed: true */
/*global LANG LOGGING DICTIONARIES window console*/

var error = 0;
var LAUNCHER = (function () {
    var that = {},
        local = DICTIONARIES[LANG],
        xlet = document.createElement('object'),
        httpParameters = {},
        currentTestedIP,
		portalpingId,
		srmpingId;
	var hdparam = null;		
		
	var message = "";		
    function getHttpParameters() {
        var text = document.location.search,
            pattern = /(?:^\?|&)([^\=]*)(?:\=)([^\=&]*)/gi,
            result;
        while ((result = pattern.exec(text)) !== null) {
            httpParameters[result[1]] = result[2];
           // DebugConsole.log(DebugConsole.ENABLE_INFO_LOG,'[INFO]: ' + result[1] + '=' + result[2]);
        }
    }

    function loadPromo() {

        var mylink = 'Launcher/servicepromo/index.html?context=' + window.location.search +"&message=" + error; 
   		var prefix = 'file:/STB_FFS/';
		switch (httpParameters.spromo) {
            case undefined:
				//DebugConsole.log(DebugConsole.ENABLE_INFO_LOG,'[INFO]: no local ');
				mylink = 'applications/servicepromo/index.html' + window.location.search +"&message=" + error;      
				prefix = 'file:/';
				break;
            case 'http':
			//	DebugConsole.log(DebugConsole.ENABLE_INFO_LOG,'[INFO]: use http app_spromo ');
				mylink =  decodeURIComponent(httpParameters.portal) + '/app_vod_evol/servicepromo/index.html?context=' + window.location.search +"&message=" + 					error;
				prefix = 'http://' ;
                break;
			}
		//	DebugConsole.log(DebugConsole.ENABLE_INFO_LOG,'[INFO]: loading '+prefix+mylink);
			window.location.replace(prefix + mylink);
		}


		function setKeyListforBarker() {
			var keyList = [];
	        keyList[0] = KeyEventConfigurator.KEY_EVENT_BLUE;
	        keyList[1] = KeyEventConfigurator.KEY_EVENT_YELLOW;
	        keyList[2] = KeyEventConfigurator.KEY_EVENT_RED;
	        keyList[3] = KeyEventConfigurator.KEY_EVENT_GREEN;
			KeyEventConfigurator.registerKeyEventList(keyList);			
		}  	
			
    	function initVOD() {
     //   DebugConsole.log(DebugConsole.ENABLE_INFO_LOG,'[INFO]: initVOD()');
        	function testsSequence() {
				var stb_ip ;
				var dhcp_ip;
				var dns_str; 			
				var IPNetworkStatus = IpConfig.getNetworkStatus();

				if (IPNetworkStatus === 0 
				|| IPNetworkStatus === 'STATUS_PROXY_KO'  ) {
					message +="Network Error : " +	IPNetworkStatus;	
					error = 3;
					return false;
				}
				dhcp_ip = IpConfig.isDHCPEnable();
				if( dhcp_ip === false) {
				//	DebugConsole.log(DebugConsole.ENABLE_INFO_LOG, "IpConfig.isDHCPEnable() :" + IpConfig.isDHCPEnable());
					message += "isDHCPEnable Card Error : " + IpConfig.isDHCPEnable() ;
					error = 7;
					return false;
				} 

				stb_ip = IpConfig.getSTBIPAddress();
				if (stb_ip == "" || stb_ip == null || stb_ip == undefined)
				{
				//	DebugConsole.log(DebugConsole.ENABLE_INFO_LOG, "IpConfig.getSTBIPAddress() :" + IpConfig.getSTBIPAddress());
					error = 7;		
					return false
				}
		
				dns_str = IpConfig.getDNSIPAddress();
				if(dns_str == "" || dns_str == null || dns_str == undefined) {
				//	DebugConsole.log(DebugConsole.ENABLE_INFO_LOG, "IpConfig.getDNSIPAddress() :" + IpConfig.getDNSIPAddress());
					error = 8;
					return false;
				}	
	
				CaInfo.onCardStatus = smartcardStatusCallback;
		    	if (CaInfo.getCardStatus() != 2){
				    message += "Smart Card Error : " + CaInfo.getCardStatus() ;
				//	DebugConsole.log(DebugConsole.ENABLE_INFO_LOG, "CaInfo.getCardStatus() :" + CaInfo.getCardStatus());
					error = 1;
	            	return false;
	            }
			
				if (CaInfo.getRegionBitStatus("176") != "1") {
					message += "VOD: Not Activated ";
				//	DebugConsole.log(DebugConsole.ENABLE_INFO_LOG, "CaInfo.getRegionBitStatus :" + CaInfo.getRegionBitStatus("176"));
					error = 2;
	                return false;
		        }			
			    if (CableVOD.getServiceGroupID(CableVOD.GROUP_ID_SOURCE_ACQ_VODBARKER_TS, false) < 1) {
					message += "Service Group : Failed ";
				//	DebugConsole.log(DebugConsole.ENABLE_INFO_LOG, "CableVOD.getServiceGroupID :" );
					error = 4;
	                return false;
		        }	
	    	     //   DebugConsole.log(DebugConsole.ENABLE_INFO_LOG,'[INFO]: testsSequence() === true');
	        	    return true;
		        }
	        	try {
	            	if (testsSequence() === true) {
	                	currentTestedIP = 'portalIP';
						IpConfig.onPingStatus = LAUNCHER.eventManager;
						portalpingId = IpConfig.ping(decodeURIComponent(httpParameters.portal), "3", "2");
						currentTestedIP = 'portalIP';				
		            } else {
		                loadPromo();
		            }
		        } catch (e) {
	           // DebugConsole.log(DebugConsole.ENABLE_INFO_LOG,'[ERROR]: problem with tests sequence');
	            loadPromo();
	        }
	    }

		that.eventManager = function (pingId, pingStatus) {
			switch (currentTestedIP) {
				case 'portalIP':
				//	DebugConsole.log(DebugConsole.ENABLE_INFO_LOG,'[INFO]: portal IP STATUS_CHECK_IP_OK');
					if(portalpingId == pingId) {
						if (pingStatus == "PING_STATUS_OK"){
							currentTestedIP = 'srmIP';
							srmpingId = IpConfig.ping(decodeURIComponent(httpParameters.srm), "3", "2");
						}
						if (pingStatus == "PING_STATUS_NOT_OK"){
							currentTestedIP = 'promo';
						}
					}
					error = 5;
					break;
				case 'srmIP':
					if(srmpingId == pingId) {
						if (pingStatus == "PING_STATUS_OK"){
						//	DebugConsole.log(DebugConsole.ENABLE_INFO_LOG,'[INFO]: srm IP STATUS_CHECK_IP_OK, loading portal URL');
	                        window.location.replace("http://" + decodeURIComponent(httpParameters.portal) + "/app_vod_evol/index.html" + window.location.search);
						}
						if (pingStatus == "PING_STATUS_NOT_OK"){
							currentTestedIP = 'promo';
						}
					}
					error = 6;
					break;
				default:
					break;
				}
				if (currentTestedIP =='promo')
				{
					loadPromo();
				}
			};
		
	   var smartcardStatusCallback = function(status) {
	        var value;
	        switch (status) {
	        case CaInfo.CARD_REMOVED:
	            value = "CARD_NOT_INSERTED";
				error = 1;
	            break;
	        case CaInfo.CARD_FAILURE:
	            value = "CARD_COM_ERROR";
				error = 1;
	            break;
	        case CaInfo.CARD_INVALID:
	            value = "CARD_INVALID";
				error = 1;
	            break;
	        case CaInfo.CARD_ERROR_UNKNOWN:
	            value = "CARD_ERROR_UNKNOWN";
	            break;
	        default:
	            break;
	
	        }
	
			if(error ===1)	{
				loadPromo();
			}		
	
	        if (value !== undefined) {
	            alert("SmartcardStatus", value);
	        }
	    };		
        var isinitVod = true;
	    function showBanner(context,hd,visibility) {
	      //  DebugConsole.log(DebugConsole.ENABLE_INFO_LOG,'[INFO]: showBanner()');

			var separator = document.createElement('div'),
			banner = document.createElement('p'),
			redButton = document.createElement('img'),
			container = document.createElement('div');
			container.id = 'container';
	        separator.id = 'separator';
	        container.appendChild(separator);
	        if (hd === "true")
	        {
	            banner.id = 'bannerHD';
	        }
	        else
	        {
	            banner.id = 'banner';
	        }
	        banner.appendChild(document.createTextNode(context));
	        redButton.src = 'kbw_red.png';
	        redButton.id = 'redButton';
			if (visibility ===true) {
				container.style.visibility = 'visible';
			}			
	        redButton.onload = function () {
	            container.style.visibility = 'visible';
	        };
	        banner.appendChild(redButton);
	        container.appendChild(banner);
	        document.addEventListener('keydown', function (e) {
	            if (e.keyCode === 403 ) { 
	                container.style.visibility = 'hidden';
					if(isinitVod === true)
					{
						//alert("========== BK after RED press===========");
						KeyEventConfigurator.registerKeyEventList(null);
						blockkeyevents();
						//alert("========== blockkeyevents press===========");
						LoadPopup("message");
						initVOD();
						isinitVod = false;						
					}	
	            }
	        }, false);
	        document.body.appendChild(container);
			
	        setTimeout(function () {
	            container.style.visibility = 'hidden';
	        }, 15000);
	    }
	

	    function main() {
			if (document.location.search.match(/^\?(?:[^\$&\+,\/\:;\?@\=]*=[^\$&\+,\/\:;\?@\=]*(&|$))*$/i) !== null) {
				getHttpParameters();				
				hdparam = httpParameters.hd;
				if (hdparam == undefined || hdparam == "" || hdparam == null){
					hdparam = "false";
				} else {
					hdparam = "true";
				}
				
	            switch (httpParameters.context) {
		            case undefined:
		                httpParameters.context = 'vod';
		                initVOD();
		                break;
		            case 'vod':
						initVOD();
		                break;
		            case 'barker':
						//alert("=============  barker =================");
						setKeyListforBarker();
		                showBanner(local.barker, hdparam ,false);
		                break;
		            case 'catchup':
						//alert("============= catchup =================");
						setKeyListforBarker();
		                showBanner(local.catchup, hdparam,false);
		                break;
		            default:
		              //  DebugConsole.log(DebugConsole.ENABLE_INFO_LOG,'[ERROR]: Context is wrong');
		                break;
	            	}
	        	} else {
	            	//DebugConsole.log(DebugConsole.ENABLE_INFO_LOG,'[ERROR]: Parameters are missing or malformed');
	        }
	    }

		alert("========= App manager ApplicationManager != null ========");
		if(ApplicationManager != null) {
			ApplicationManager.onApplicationStateChange = handleApplicationStateChange;
		}
		function handleApplicationStateChange(state) {
			if( state == ApplicationManager.APPLICATION_STATE_ACTIVE_FOCUSSED) {
			//alert("========= handleApplicationStateChange state===============" +state);
				//DebugConsole.log(DebugConsole.ENABLE_INFO_LOG,'APPLICATION_STATE_ACTIVE_FOCUSSED -' + state);
				if(httpParameters.context == 'barker') {
					//alert("============= handle app barker =================");
					setKeyListforBarker();
					showBanner(local.barker, hdparam, true);			
				} else if (httpParameters.context == 'catchup') {
					//alert("============= handle app catchup =================");
					setKeyListforBarker();
					showBanner(local.catchup, hdparam, true);
				}
			}
		}
		
	    that.start = function () {
	        if (!document.getElementById('container')) {
			//	DebugConsole.enableLevel(3);
	            main();
	        }
	    };
    document.body.appendChild(xlet);
    return that;
}());