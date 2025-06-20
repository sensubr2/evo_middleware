var TARGET = "http://127.0.0.1:8081/";
var house_hold_id = 123;
var contentId;
var bookmark_req_path;
var ccs_main_uri = "ccs/devices/"+house_hold_id+"/control/playout/main";
var snapshot_req_path = "ccs/devices/"+house_hold_id+"/control/playout/main/snapshot";
var ccs_position_req_path = "ccs/devices/456/control/playout/main/position";

describe(" [RCE] Snapshot APIS",function(){
	beforeEach(function(){
	   
	});
	
	afterEach(function(done){
		done();
	});
	
	it("dummy case", function(done) {
	
		/* This is added due to driver restriction,blitter operation fails fro first time on boot up ,hence no expectations */
		var CreateSnapshotCallback = function(status, uri){
			done();
		};
		
		var payload = {"width" : 100,"height" : 150,"format" : "bmp"};
		payload = JSON.stringify(payload);
		CreateSnapshotAndGetSnapshotUri(TARGET+snapshot_req_path, payload, CreateSnapshotCallback);
	});
	
	it("create snapshot success case", function(done) {
		var CreateSnapshotCallback = function(status, uri) {
			expect(status).toBe(201);
			/*cleaning up*/
			httpDELETERequest(TARGET+uri, dummyCallbackForCleanUp, dummyCallbackForCleanUp); 
		    done();
		};
				
		var payload = {"width" : 100,"height" : 150,"format" : "bmp"};
		payload = JSON.stringify(payload);
		CreateSnapshotAndGetSnapshotUri(TARGET+snapshot_req_path, payload, CreateSnapshotCallback);
	});
	
	it("create snapshot with mandatory param 'height' missing", function(done) {
		var CreateSnapshotCallback = function(status, uri){
			expect(status).toBe(400);
		    done();
		};
		
		/* payload with out mandatory param 'height' */
		var payload = {"width" : 100,"format" : "bmp"};
		payload = JSON.stringify(payload);
		CreateSnapshotAndGetSnapshotUri(TARGET+snapshot_req_path, payload, CreateSnapshotCallback);
	});

	it("create snapshot with mandatory param 'width' missing", function(done) {
		var CreateSnapshotCallback = function(status, uri){
			expect(status).toBe(400);
		    done();
		};
		
		/* payload with out mandatory param 'width' */
		var payload = {"height" : 150,"format" : "bmp"};
		payload = JSON.stringify(payload);
		CreateSnapshotAndGetSnapshotUri(TARGET+snapshot_req_path, payload, CreateSnapshotCallback);
	});
	
	it("create snapshot with mandatory param 'format' missing", function(done) {
		var CreateSnapshotCallback = function(status, uri){
			expect(status).toBe(400);
		    done();
		};
		
		/* payload with out mandatory param 'format' */
		var payload = {"height" : 150,"width" : 100};
		payload = JSON.stringify(payload);
		CreateSnapshotAndGetSnapshotUri(TARGET+snapshot_req_path, payload, CreateSnapshotCallback);
	});
	
	it("create snapshot with mandatory param 'width' as null", function(done) {
		var CreateSnapshotCallback = function(status, uri){
			expect(status).toBe(400);
		    done();
		};
		
		/* payload with out mandatory param 'width' set to null */
		var payload = {"width":null,"height":150,"format":"bmp"};
		payload = JSON.stringify(payload);
		CreateSnapshotAndGetSnapshotUri(TARGET+snapshot_req_path, payload, CreateSnapshotCallback);
	});
	
	it("create snapshot with mandatory param 'height' as null", function(done) {
		var CreateSnapshotCallback = function(status, uri){
			expect(status).toBe(400);
		    done();
		};
		
		/* payload with out mandatory param 'height' set to null */
		var payload = {"width":100,"height":null,"format":"bmp"};
		payload = JSON.stringify(payload);
		CreateSnapshotAndGetSnapshotUri(TARGET+snapshot_req_path, payload, CreateSnapshotCallback);
	});
	
	it("create snapshot with mandatory param 'format' as null", function(done) {
		var CreateSnapshotCallback = function(status, uri){
			expect(status).toBe(400);
		    done();
		};
		
		/* payload with out mandatory param 'format' set to null */
		var payload = {"width":100,"height":150,"format":null};
		payload = JSON.stringify(payload);
		CreateSnapshotAndGetSnapshotUri(TARGET+snapshot_req_path, payload, CreateSnapshotCallback);
	});
	
	it("create snapshot with unsupported format", function(done) {
		var CreateSnapshotCallback = function(status, uri){
			expect(status).toBe(400);
		    done();
		};
		
		/* payload with unsupported format(only bmp is supported as of now) */
		var payload = {"width":100,"height":150,"format":"jpg"};
		payload = JSON.stringify(payload);
		CreateSnapshotAndGetSnapshotUri(TARGET+snapshot_req_path, payload, CreateSnapshotCallback);
	});
	
	it("Delete snapshot with invalid uri", function(done) {
		var DeleteSnapshotCallback = function(response) {
			expect(response.status).toBe(404);
		    done();
		};
		
		/* snap_id0.bmp is invalid */
		httpDELETERequest(TARGET+"RCE/snapshot/bfscolslbcoslslsnap_id0.bmp", DeleteSnapshotCallback, DeleteSnapshotCallback);
	});
	
	it("Delete snapshot success case", function(done) {
		
		var snapshot_uri;
		var DeleteSnapshotCallback = function (response){
				expect(response.status).toBe(200);
				done();
		};
		
		var CreateSnapshotCallback = function(status, uri) {
			httpDELETERequest(TARGET+uri, DeleteSnapshotCallback, DeleteSnapshotCallback); 
		};
		
		/* snapshot success case with correct payload */
		var payload = {"width" : 100,"height" : 150,"format" : "bmp"};
		payload = JSON.stringify(payload);
		CreateSnapshotAndGetSnapshotUri(TARGET+snapshot_req_path, payload, CreateSnapshotCallback);
	});
	
	it("Get Image Success Case", function(done) {
		var snapshot_uri;
		
		var GetSnapshotImgCallback = function(response) {
			expect(response.status).toBe(200);
			/*cleaning up*/
			httpDELETERequest(TARGET+snapshot_uri, dummyCallbackForCleanUp, dummyCallbackForCleanUp); 
		    done();
		};
		
		var CreateSnapshotCallback = function(status, uri) {
			expect(status).toBe(201);
			snapshot_uri = uri;
			httpGETRequest(TARGET+snapshot_uri, GetSnapshotImgCallback, GetSnapshotImgCallback);
		};
		
		/* snapshot success case with correct payload */
		var payload = {"width" : 100,"height" : 150,"format" : "bmp"};
		payload = JSON.stringify(payload);
		CreateSnapshotAndGetSnapshotUri(TARGET+snapshot_req_path, payload, CreateSnapshotCallback);
	});
	
	it("Get Image Invalid Uri", function(done){
	
		var GetSnapshotImgCallback = function(response) {
			expect(response.status).toBe(404);
		    done();
		};
		
		var snapshot_uri = "/RCE/snapshot/bfscolonslslskfps.bmp";
		httpGETRequest(TARGET+snapshot_uri, GetSnapshotImgCallback, GetSnapshotImgCallback);	
	});
	
	it("Post image",function(done){
		var snapshot_uri;
		
		var PostSnapshotImgCallback = function(xhr) {
			expect(xhr.status).toBe(400);
		    done();
		};
		
		var CreateSnapshotCallback = function(status, uri) {
			expect(status).toBe(201);
			snapshot_uri = uri;
			httpPOSTRequest(TARGET+snapshot_uri,null,PostSnapshotImgCallback, PostSnapshotImgCallback); 
			
			/*cleaning up*/
			httpDELETERequest(TARGET+snapshot_uri, null, dummyCallbackForCleanUp, dummyCallbackForCleanUp); 
		};
		
		/* snapshot success case with correct payload */
		var payload = {"width" : 100,"height" : 150,"format" : "bmp"};
		payload = JSON.stringify(payload);
		CreateSnapshotAndGetSnapshotUri(TARGET+snapshot_req_path, payload, CreateSnapshotCallback);
	
	});
		
});
 
describe(" [RCE] Bookmark APIS",function(){
	var originalTimeout;
	var image_uri_arr = new Array();
	var bookmark_uri_arr = new Array();
	
	GetContentId(TARGET+ccs_main_uri,function(status, content_Id){
		if(status == 200){
			contentId = content_Id;
			bookmark_req_path = FormPpsBookmarkRelativePath(house_hold_id, contentId);
			
		}
	});
		
	beforeEach(function(){
	   originalTimeout = jasmine.DEFAULT_TIMEOUT_INTERVAL;
       jasmine.DEFAULT_TIMEOUT_INTERVAL = 20000;
	});
	
	afterEach(function(done){
		
		 setTimeout(function() {
			done();
			jasmine.DEFAULT_TIMEOUT_INTERVAL = originalTimeout;
		  }, 9000);
	});
	
	it("Add Bookmark without position field in payload",function(done){
		
		var AddBookmarkCallback = function(status, uri){
			expect(status).toBe(500);
			
			done();
		};
		
		var payload = {"annotation" : "annotate an image","uri" : "/RCE/snapshot/bfscolonslslbcolonslslsnap_id2.bmp"};
		payload = JSON.stringify(payload);
		AddBookmarkAndGetBookmarkUri(TARGET+bookmark_req_path, payload, AddBookmarkCallback);
	});
	
	it("Add Bookmark without 'annotation and uri' fields in payload (success case)",function(done){
		var AddBookmarkCallback = function(status, uri){
			expect(status).toBe(201);
			/* cleaning up*/
			httpDELETERequest(TARGET+uri, dummyCallbackForCleanUp, dummyCallbackForCleanUp);
			done();
		};
		
		var GetPoistionCallback = function(status, position){
			var payload = {"position":position};
			payload = JSON.stringify(payload);
			AddBookmarkAndGetBookmarkUri(TARGET+bookmark_req_path, payload, AddBookmarkCallback);
		};
		
		GetPosition(TARGET+ccs_position_req_path, GetPoistionCallback);
	});
	
	it("Add Bookmark without uri field (success case)",function(done){
		var AddBookmarkCallback = function(status, uri){
			expect(status).toBe(201);
			/* cleaning up*/
			httpDELETERequest(TARGET+uri, dummyCallbackForCleanUp, dummyCallbackForCleanUp);
			done();
		};
		
		var GetPoistionCallback = function(status, position){
			expect(status).toBe(200);
			var payload = {"position":position,"annotation":"my favourite scene"};
			payload = JSON.stringify(payload);
			AddBookmarkAndGetBookmarkUri(TARGET+bookmark_req_path, payload, AddBookmarkCallback);
		};
				
		GetPosition(TARGET+ccs_position_req_path, GetPoistionCallback);
	});
	
	it("Add Bookmark without annotation field(success case)",function(done){
		var snapshot_uri = null;
		
		var AddBookmarkCallback = function(status, uri){
			expect(status).toBe(201);
			/*cleaning up*/
			httpDELETERequest(TARGET+snapshot_uri, dummyCallbackForCleanUp, dummyCallbackForCleanUp);
			httpDELETERequest(TARGET+uri, dummyCallbackForCleanUp, dummyCallbackForCleanUp);
			done();
		};
		
		var GetPoistionCallback = function(status, position){
			expect(status).toBe(200);
			var payload = {"position":position,"uri":snapshot_uri};
			payload = JSON.stringify(payload);
			AddBookmarkAndGetBookmarkUri(TARGET+bookmark_req_path, payload, AddBookmarkCallback);
		};
		
		var CreateSnapshotCallback = function(status, uri) {
			expect(status).toBe(201);
			snapshot_uri = uri;
			GetPosition(TARGET+ccs_position_req_path, GetPoistionCallback);
		};
		
		var payload = {"width" : 100,"height" : 150,"format" : "bmp"};
		payload = JSON.stringify(payload);
		CreateSnapshotAndGetSnapshotUri(TARGET+snapshot_req_path, payload, CreateSnapshotCallback);
		
	});
	
	it("Add Bookmark with uri value as null",function(done){
		
		var AddBookmarkCallback = function(status, uri){
			expect(status).toBe(201);
			/* cleaning up*/
			httpDELETERequest(TARGET+uri, dummyCallbackForCleanUp, dummyCallbackForCleanUp);
			done();
		};
		
		var GetPoistionCallback = function(status, position){
			expect(status).toBe(200);
			var payload = {"position":position,"uri":null,"annotation":"my fav scene"};
			payload = JSON.stringify(payload);
			AddBookmarkAndGetBookmarkUri(TARGET+bookmark_req_path, payload, AddBookmarkCallback);
		};
			
	    GetPosition(TARGET+ccs_position_req_path, GetPoistionCallback);
	});
	
	it("Add Bookmark with invalid uri",function(done){
		
		var AddBookmarkCallback = function(status, uri){
			expect(status).toBe(500);
			done();
		};
		
		var GetPoistionCallback = function(status, position){
			expect(status).toBe(200);
			var payload = {"position":position,"uri":"/RCE/snapshot/hfkshfkshk","annotation":"my fav scene"};
			payload = JSON.stringify(payload);
			AddBookmarkAndGetBookmarkUri(TARGET+bookmark_req_path, payload, AddBookmarkCallback);
		};
		
	    GetPosition(TARGET+ccs_position_req_path, GetPoistionCallback);
	});
	
	it("Add Bookmark with invalid position",function(done){
		
		var AddBookmarkCallback = function(status, uri){
			expect(status).toBe(500);
			done();
		};
		
		var GetPoistionCallback = function(status, position){
			expect(status).toBe(200);
			var payload = {"position":-1,"annotation":"my fav scene"};
			payload = JSON.stringify(payload);
			AddBookmarkAndGetBookmarkUri(TARGET+bookmark_req_path, payload, AddBookmarkCallback);
		};
		
	   GetPosition(TARGET+ccs_position_req_path, GetPoistionCallback);
	
	});
	
	it("Add Bookmark with annotation value as null",function(done){
		var snapshot_uri = null;
		
		var AddBookmarkCallback = function(status, uri){
			expect(status).toBe(201);
			/*cleaning up*/
			httpDELETERequest(TARGET+snapshot_uri, dummyCallbackForCleanUp, dummyCallbackForCleanUp);
		
			httpDELETERequest(TARGET+uri, dummyCallbackForCleanUp, dummyCallbackForCleanUp);
			done();
		};
		
		var GetPoistionCallback = function(status, position){
			expect(status).toBe(200);
			var payload = {"position":position,"uri":snapshot_uri,"annotation":null};
			payload = JSON.stringify(payload);
			AddBookmarkAndGetBookmarkUri(TARGET+bookmark_req_path, payload, AddBookmarkCallback);
		};
		
		var CreateSnapshotCallback = function(status, uri) {
			expect(status).toBe(201);
			snapshot_uri = uri;
			GetPosition(TARGET+ccs_position_req_path, GetPoistionCallback);
		};
				
		var payload = {"width" : 100,"height" : 150,"format" : "bmp"};
		payload = JSON.stringify(payload);
		CreateSnapshotAndGetSnapshotUri(TARGET+snapshot_req_path, payload, CreateSnapshotCallback);

	});
	
	it("Add Bookmark with invalid content Id",function(done){
		
		var AddBookmarkCallback = function(status, uri){
			expect(status).toBe(500);
			done();
		};
		
		var payload = {"position":0,"annotation":"add bookmark with correct payload"};
		payload = JSON.stringify(payload);
		var bookmark_request_invalid_path = "pps/households/"+house_hold_id+"/PEL:PVR://"+232343242+"/bookmarks";
		AddBookmarkAndGetBookmarkUri(TARGET+bookmark_request_invalid_path, payload, AddBookmarkCallback);
	});
	
	it("Add Bookmark with correct payload",function(done){
		var snapshot_uri = null;
		
		var AddBookmarkCallback = function(status, uri){
			expect(status).toBe(201);
			/*cleaning up*/
			httpDELETERequest(TARGET+snapshot_uri, dummyCallbackForCleanUp, dummyCallbackForCleanUp); 
			
			httpDELETERequest(TARGET+uri, dummyCallbackForCleanUp, dummyCallbackForCleanUp);
			done();
		};
		
		var GetPoistionCallback = function(status, position){
			expect(status).toBe(200);
			var payload = {"position":position,"uri":snapshot_uri,"annotation":"My fav scene"};
			payload = JSON.stringify(payload);
			AddBookmarkAndGetBookmarkUri(TARGET+bookmark_req_path, payload, AddBookmarkCallback);
		};
		
		var CreateSnapshotCallback = function(status, uri) {
			expect(status).toBe(201);
			snapshot_uri = uri;
			GetPosition(TARGET+ccs_position_req_path, GetPoistionCallback);
		};
				
		var payload = {"width" : 100,"height" : 150,"format" : "bmp"};
		payload = JSON.stringify(payload);
		CreateSnapshotAndGetSnapshotUri(TARGET+snapshot_req_path, payload, CreateSnapshotCallback);
	});
	
	it("Remove Bookmark with invalid Uri",function(done){
		
		var RemoveBookmarkCallback = function(response){
			expect(response.status).toBe(500);
			done();
	    };
		
		var url = TARGET+bookmark_req_path+"/0";
		httpDELETERequest(url, RemoveBookmarkCallback, RemoveBookmarkCallback);
	});
	
	it("Remove Bookmark success case",function(done){
	
		var RemoveBookmarkCallback = function(response){
			expect(response.status).toBe(200);
			done();
	    };
		
		var AddBookmarkCallback = function(status,uri){
		 	expect(status).toBe(201);	
			httpDELETERequest(TARGET+uri, RemoveBookmarkCallback, RemoveBookmarkCallback);
		};
		
		var GetPoistionCallback = function(status,position){
			expect(status).toBe(200);
			var payload = {"position":position};
			payload = JSON.stringify(payload);
			AddBookmarkAndGetBookmarkUri(TARGET+bookmark_req_path, payload, AddBookmarkCallback);
		};

		GetPosition(TARGET+ccs_position_req_path, GetPoistionCallback);
	});
	
	it("Get Bookmark Image Invalid uri",function(done){
	
		var GetBookmarkImgCallback = function(response) {
			expect(response.status).toBe(404);
		    done();
		};
		
		var bookmark_uri = "/RCE/bookmark/hddcolonslsllafjalj19.bmp";
		httpGETRequest(TARGET+bookmark_uri, GetBookmarkImgCallback, GetBookmarkImgCallback);	
	
	});
	
	it("Get Bookmark Image Success case",function(done){
	
		var snapshot_uri = null;
		var g_bookmark_uri = null;
				
		var GetBookmarkImgCallback = function(response) {
			expect(response.status).toBe(200);
			/*cleaning up*/
			httpDELETERequest(g_bookmark_uri, dummyCallbackForCleanUp, dummyCallbackForCleanUp);
			done();
		};
		
		var GetBookmarkImgUriCallback = function(image_uri,bookmark_uri){
			httpGETRequest(TARGET+image_uri, GetBookmarkImgCallback, GetBookmarkImgCallback);	
			g_bookmark_uri = bookmark_uri;
			
		};
		
		var AddBookmarkCallback = function(status, uri){
			expect(status).toBe(201);
			GetBookmarkImageUri(TARGET+uri, GetBookmarkImgUriCallback);
		};
		
		var GetPoistionCallback = function(status, position){
			expect(status).toBe(200);
			var payload = {"position":position,"uri":snapshot_uri,"annotation":"My fav scene"};
			payload = JSON.stringify(payload);
			AddBookmarkAndGetBookmarkUri(TARGET+bookmark_req_path, payload, AddBookmarkCallback);
		};
		
		var CreateSnapshotCallback = function(status, uri) {
			expect(status).toBe(201);
			snapshot_uri = uri;
			GetPosition(TARGET+ccs_position_req_path, GetPoistionCallback);
		};
				
		var payload = {"width" : 100,"height" : 150,"format" : "bmp"};
		payload = JSON.stringify(payload);
		CreateSnapshotAndGetSnapshotUri(TARGET+snapshot_req_path, payload, CreateSnapshotCallback);
	
	});
	
	it("Delete Bookmark Image",function(done){
		var snapshot_uri = null;
		var g_bookmark_uri = null;
		
		var DeleteBookmarkImgCallback = function(response) {
			expect(response.status).toBe(404);
			/*cleaning up*/
			httpDELETERequest(g_bookmark_uri, dummyCallbackForCleanUp, dummyCallbackForCleanUp);
			
			done();
		};
		
		var GetBookmarkImgUriCallback = function(image_uri,bookmark_uri){
			httpDELETERequest(TARGET+image_uri, DeleteBookmarkImgCallback, DeleteBookmarkImgCallback);	
			g_bookmark_uri = bookmark_uri;
		};
		
		var AddBookmarkCallback = function(status, uri){
			expect(status).toBe(201);
			GetBookmarkImageUri(TARGET+uri, GetBookmarkImgUriCallback);
		};
		
		var GetPoistionCallback = function(status, position){
			expect(status).toBe(200);
			var payload = {"position":position,"uri":snapshot_uri,"annotation":"My fav scene"};
			payload = JSON.stringify(payload);
			AddBookmarkAndGetBookmarkUri(TARGET+bookmark_req_path, payload, AddBookmarkCallback);
		};
		
		var CreateSnapshotCallback = function(status, uri) {
			expect(status).toBe(201);
			snapshot_uri = uri;
			GetPosition(TARGET+ccs_position_req_path, GetPoistionCallback);
		};
				
		var payload = {"width" : 100,"height" : 150,"format" : "bmp"};
		payload = JSON.stringify(payload);
		CreateSnapshotAndGetSnapshotUri(TARGET+snapshot_req_path, payload, CreateSnapshotCallback);
	});
	
	/*check details of CQ for scenario*/
   it(" CQ 2368809(Media File Name of User Bookmark repeats for Same PVR content)",function(done){
		
		var Clean_up = function(uri_arr){
			var index = 0;
			
			for(index = 0; index < uri_arr.length; index++){
				httpDELETERequest(uri_arr[index], null, dummyCallbackForCleanUp, dummyCallbackForCleanUp);
			}
			bookmark_uri_arr = [];
			done();
		};
		
		var GetBookmarkImgUriCallback = function(image_uri,bookmark_uri){
			bookmark_uri_arr.push(bookmark_uri);
			console.log("bookmark_uri : "+bookmark_uri);
			if(image_uri != null){
				if(image_uri_arr.length == 0){
					
					console.log("image_uri: "+image_uri);
					image_uri_arr.push(image_uri);
					addBookmarkUriWithOutSnapshot();
			}
			else if(image_uri_arr.length == 1){
					image_uri_arr.push(image_uri);
					console.log("image_uri_arr[0]: "+image_uri_arr[0]+ "| image_uri_arr[1] : "+image_uri_arr[1]);
					expect(image_uri_arr[0]).not.toBe(image_uri_arr[1]);
					image_uri_arr = [];
					Clean_up(bookmark_uri_arr);
			}
			else{
				console.log("error");
			}
		}
		else{
			addBookmarkUriWithSnapshot();
			}
		};

		var addBookmarkUriWithSnapshot = function(){

			var AddBookmarkCallback = function(status, uri){
				expect(status).toBe(201);
				GetBookmarkImageUri(TARGET+uri, GetBookmarkImgUriCallback);
			};

			var GetPoistionCallback = function(status, position){
				expect(status).toBe(200);
				var payload = {"position":position,"uri":snapshot_uri,"annotation":"My fav scene"};
				payload = JSON.stringify(payload);
				AddBookmarkAndGetBookmarkUri(TARGET+bookmark_req_path, payload, AddBookmarkCallback);
			};

			var CreateSnapshotCallback = function(status, uri) {
				expect(status).toBe(201);
				snapshot_uri = uri;
				GetPosition(TARGET+ccs_position_req_path, GetPoistionCallback);
			};

			var payload = {"width" : 100,"height" : 150,"format" : "bmp"};
			payload = JSON.stringify(payload);
			CreateSnapshotAndGetSnapshotUri(TARGET+snapshot_req_path, payload, CreateSnapshotCallback);
		};

		var addBookmarkUriWithOutSnapshot = function(){

			var AddBookmarkCallback = function(status, uri){
				expect(status).toBe(201);
				GetBookmarkImgUriCallback(null,TARGET+uri);
			};

			var GetPoistionCallback = function(status, position){
				expect(status).toBe(200);
				var payload = {"position":position,"annotation":"My fav scene"};
				payload = JSON.stringify(payload);
				AddBookmarkAndGetBookmarkUri(TARGET+bookmark_req_path, payload, AddBookmarkCallback);
			};

			GetPosition(TARGET+ccs_position_req_path, GetPoistionCallback);
		};

		addBookmarkUriWithSnapshot();
	});
	
	/* this test case,must be run for new recorded content only,check details of CQ for scenario*/
	xit("CQ 2374619 (Bookmark Addition failure for new recorded content)",function(done){
	
			var addBookmarkUriWithSnapshot = function(){

			var AddBookmarkCallback = function(status, uri){
				expect(status).toBe(201);
				httpDELETERequest(TARGET+uri, null, dummyCallbackForCleanUp, dummyCallbackForCleanUp);
				done();
			};

			var GetPoistionCallback = function(status, position){
				expect(status).toBe(200);
				var payload = {"position":position,"uri":snapshot_uri,"annotation":"My fav scene"};
				payload = JSON.stringify(payload);
				AddBookmarkAndGetBookmarkUri(TARGET+bookmark_req_path, payload, AddBookmarkCallback);
			};

			var CreateSnapshotCallback = function(status, uri) {
				expect(status).toBe(201);
				snapshot_uri = uri;
				GetPosition(TARGET+ccs_position_req_path, GetPoistionCallback);
			};

			var payload = {"width" : 100,"height" : 150,"format" : "bmp"};
			payload = JSON.stringify(payload);
			CreateSnapshotAndGetSnapshotUri(TARGET+snapshot_req_path, payload, CreateSnapshotCallback);
		};
	
		var addBookmarkUriWithOutSnapshot = function(){

			var AddBookmarkCallback = function(status, uri){
				expect(status).toBe(201);
				httpDELETERequest(TARGET+uri, null, dummyCallbackForCleanUp, dummyCallbackForCleanUp);
				addBookmarkUriWithSnapshot();
			};

			var GetPoistionCallback = function(status, position){
				expect(status).toBe(200);
				var payload = {"position":position,"annotation":"My fav scene"};
				payload = JSON.stringify(payload);
				AddBookmarkAndGetBookmarkUri(TARGET+bookmark_req_path, payload, AddBookmarkCallback);
			};

			GetPosition(TARGET+ccs_position_req_path, GetPoistionCallback);
		};
		
		addBookmarkUriWithSnapshot();
	});
			
});