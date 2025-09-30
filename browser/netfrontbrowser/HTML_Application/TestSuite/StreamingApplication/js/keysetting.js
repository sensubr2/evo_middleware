function registerKeys(){
	listofconsumedkeybyapp();
}

/** Key event handler **/
function keyHandler (e) {

//        alert("KEY Down ::: \n");
		try {
			var keyCode = e.keyCode;
			if (keyCode == 0) {
				if (e.which != undefined) keyCode = e.which;
				else if (e.charCode != undefined) keyCode = e.charCode;
			}
			switch (keyCode) {
			case VK_1 :
				return false;	
				break;
			case VK_2 :
				return false;	
				break;
			case VK_3 :
				return false;	
				break;
			case VK_4 :
				return false;	
				break;
			case VK_5 :
				return false;	
				break;
			case VK_6 :
				//LoadSite1();
				try{
					if (player) {
						var currentPos = player.playPosition;
						var jumpThirtySec = (currentPos + 30000);
						player.seek(jumpThirtySec); //in milli seconds
						if(player.playState != 1){
							player.play(1);
						}
					}   
				}catch (err){
					alert("The Player Error :" + err);
				}
				return false;
				break;
			case VK_7 :
				//closedisplay_popup();
				return false;
				break;
			case VK_8 :
				if (player.playState == 1 || player.playState == 2 ||  player.playState == 4)
				{
					document.getElementById("duration").innerHTML = "Duration : " + player.playTime;
					document.getElementById("duration").style.visibility = 'visible';
					setTimeout("closedurationpopup()",2000);
				}
				//LoadSite2();
				//var displayText = "The below key list are not consumed by the application, but will be handled by the EPG \n"+" <br> <br>" +listofnonconsumedkey() +" <br> <br>" +
				//"The below key list is configured in the nfcfg_project \n" +" <br> <br>" +listofnfcfgconfig()+" <br> <br>" +"Press Key 7 to close the popup";
				//display_popup(displayText);
				return false;
				break;
				
			case VK_0 :
				closepopup();
				return false;
				break;
			case VK_BLUE:
				//if(hanndleback_key != false )			
				//if(player.playState == 1 )
					showFSV();
				return false;	
				break;
			case VK_9 :
				showVersion();
				return false;
			break;
			case VK_BACK:
			case VK_BACK_ESCAPE:
			case VK_BACK_SPACE:
				if(bluetoggle == 1){
					return false;
				}
				return true;
				break;
			case VK_LEFT:
			case VK_RIGHT:
			return false;
			break;
			case VK_UP:
			if (bluetoggle == 1)
				return false;
				if(highlight > 0)
					highlight--;
					initializesmallListMenuOptions(highlight);
					return false;
				break;
			case VK_DOWN:
			if (bluetoggle == 1)
				return false;			
				if(highlight < 4)
					highlight++;

						initializesmallListMenuOptions(highlight);
					return false;
				break;
			case VK_ENTER:
				return false;
				}

			} catch (e) {
            alert(" Error KeyHandler " + e);
		}

		switch (keyCode) {
			case VK_PLAY:  // PLAY
    			closepopup();
    			//document.getElementById("pauseid").style.top = '622px';
				if(player.playState == 2) {
					player.play(1);
					document.getElementById("pause_img_id").style.visibilty = 'visible';
					
				}else if (player.playState == 1) {
					document.getElementById("pause_img_id").style.visibilty = 'hidden';
					player.play(0);
    			}else if(player){
					playFileurl();
				}
				return false;
			break;
    		case VK_PAUSE: // PAUSE
    			//document.getElementById("pauseid").style.top = '-200px';
    			document.getElementById("pause_img_id").style.visibilty = 'hidden';
    			if (player.playState == 1) {
    				player.play(0);
    			}
				return false;
    			break;
    		case VK_STOP: // STOP
    				stop();
				return false;					
    			break;
            case 417 : //KEY_EVENT_FASTFORWARD
                if(player){
                    player.play(2);
                }
                return false;
				break;
    		case 412: // REWIND
                if(player){
                    player.play(-2);
                }
				return false;
                break;
    		case 424: // TRACK_PREV
    			if (player) {
    				if (!player.seek(0)) {
    					alert("Seek failed");
    				}
    			}
				return false;
    			break;
    		default:
				alert("keyCode :"+keyCode);
    			return true;
        }
    }

	
	