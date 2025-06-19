function FormPpsBookmarkRelativePath(house_hold_id,contentId){
	return "pps/households/"+house_hold_id+"/"+contentId+"/bookmarks";
}

function GetContentId(uri,callback){

    var contentId = null;
	
	var successCallback = function(response){
		var obj = JSON.parse(response.responseText);
		contentId = obj.instance;
		callback(response.status,contentId);
	};
	
	var failureCallback = function(response){
	    callback(response.status,contentId);
	};
	
	httpGETRequest(uri, successCallback, failureCallback);
}

function GetPosition(uri,callback){

	var position = -1;
	
	var successCallback = function(response){
		var obj = JSON.parse(response.responseText);
		position = obj.playerState.position;
		callback(response.status,position);
	};
	
	var failureCallback = function(response){
	    callback(response.status,position);
	};

	httpGETRequest(uri, successCallback, failureCallback);
}

function CreateSnapshotAndGetSnapshotUri(uri,payload,callback){
	var snapshot_uri = null;
	
	var successCallback = function(response){
		snapshot_uri = response.getResponseHeader('Location');
		callback(response.status,snapshot_uri);
	};
	
	var failureCallback = function(response){
	    callback(response.status,snapshot_uri);
	};
	
	httpPOSTRequest(uri, payload, successCallback, failureCallback);
}

function AddBookmarkAndGetBookmarkUri(uri,payload,callback){
	var bookmark_uri = null;
	
	var successCallback = function(response){
		bookmark_uri = response.getResponseHeader('Location');
		bookmark_uri = bookmark_uri.slice(1, bookmark_uri.length);
		callback(response.status,bookmark_uri);
	};
	
	var failureCallback = function(response){
	    callback(response.status,bookmark_uri);
	};
	
	httpPOSTRequest(uri, payload, successCallback, failureCallback);
}

function GetBookmarkImageUri(uri,callback){
	var image_uri;
	
	var SuccessCallback = function(response){
		var obj = JSON.parse(response.responseText);
		image_uri = obj.body[0].media.uri;
		image_uri = image_uri.slice(1, image_uri.length);
		callback(image_uri,uri);
	}
	
	var failureCallback = function(response){
	    callback(image_uri,uri);
	};
	
	httpGETRequest(uri, SuccessCallback, failureCallback);
}

function dummyCallbackForCleanUp(response){
	/* Do Nothing */
}
