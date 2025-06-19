
/*global variables, these variables controle the execution sequence.*/

var testPages;
var nextRequestId = 0;
var currentPage = 0;
var currentSequence = 0;
var currentTest = 0;
var previousTestUpdateElementID = '';
var idFilters = getSearchParameters();

/*reusable functions*/
function CallbackListener(){
	var _reqID;
	var _expectation;
	var _elementID;
	this.essentials = setEssentials;
	this.installSuccess = installSuccessCB;
	this.failure = failureCB;
	this.listSuccessCB = listSuccessCB;
	this.unInstallSuccessCB = unInstallSuccessCB;

	function setEssentials(reqID, expectation, elementID){

		_reqID = reqID;
		_expectation = expectation;
		_elementID = elementID;
		console.log("set values to "+_reqID+", "+_expectation+", "+_elementID);
	}

	function installSuccessCB(obj){
		console.log("Install success callback.");
		//var app = JSON.parse(obj);
		
		console.log("reqId["+_reqID+"], exp sts["+_expectation.status+"], exp["+_expectation.app_handle+"], actual["+obj.appId+"]"+", element id["+_elementID+"]");
		appendLog(_elementID, "reqId:"+_reqID+" exp sts:"+_expectation.status+" handle:"+_expectation.app_handle+" actual:"+obj.appId);
		if(_expectation.status){
			//updateResult(_elementID,_expectation.app_handle == obj.appId);
			updateResult(_elementID, obj.appId != 0);
		}else{
			updateResult(_elementID,false);
		}
	}

	function unInstallSuccessCB(obj){
		console.log("uninstalling success callback");
		updateResult(_elementID,true == _expectation.status);
	}

	function listSuccessCB(obj){
		console.log("List Succesful Callback");
		var result = true;
		if(!_expectation.status){
			console.log("expected status : true, actual status : "+_expectation.status);
			appendLog(_elementID, "expected status : true, actual status : "+_expectation.status);
			result = false;
		}
		else if(new String(obj).length == 0){
			console.log("app list length : 0" + ", expected : "+_expectation.list.length);
			appendLog(_elementID, "app list length : 0" + ", expected : "+_expectation.list.length);
			result = (0==_expectation.list.length);
		} else {
			var count = 0;
			var currList = JSON.parse(obj);
			appendLog(_elementID, "match count ?"+_expectation.matchCount+", actual : " +currList.length+ ", expected : "+_expectation.list.length);
			console.log("match count ?"+_expectation.matchCount+", actual : " +currList.length+ ", expected : "+_expectation.list.length);
			if(_expectation.matchCount && _expectation.list.length != currList.length){
				console.log("1.list length mismatch");
				result = false;
			} else if(_expectation.list.length > currList.length){
				console.log("2.list length mismatch");
				result = false;
			}
			else{
				count = _expectation.list.length < currList.length ? _expectation.list.length : currList.length;
				console.log("loop count "+count);
				for (var i = 0; i<count; i++){
					appendLog(_elementID, i+":actual : "+currList[i].appId+","+currList[i].appState+","+currList[i].appName+","+currList[i].appVersion+","+currList[i].appIcon);
					appendLog(_elementID, i+":expected : "+_expectation.list[i].appId+","+_expectation.list[i].appState+","+_expectation.list[i].appName+","+_expectation.list[i].appVersion+","+_expectation.list[i].appIcon);
					console.log("actual : "+currList[i].appId+","+currList[i].appState+","+currList[i].appName+","+currList[i].appVersion+","+currList[i].appIcon);
					console.log("expected : "+_expectation.list[i].appId+","+_expectation.list[i].appState+","+_expectation.list[i].appName+","+_expectation.list[i].appVersion+","+_expectation.list[i].appIcon);
					if(_expectation.list[i].appId != currList[i].appId)
					{
						console.log("diff app handles.");
						result = false;
						break;
					}
					else if(_expectation.list[i].appState.localeCompare(currList[i].appState) != 0)
					{
						console.log("diff app states.");
						result = false;
						break;
					}
					else if(_expectation.list[i].appName.localeCompare(currList[i].appName) != 0)
					{
						console.log("diff app names.");
						result = false;
						break;
					}
					else if(_expectation.list[i].appVersion.localeCompare(currList[i].appVersion) != 0)
					{
						console.log("diff app versions.");
						result = false;
						break;
					}
					else if(_expectation.list[i].appIcon.localeCompare(currList[i].appIcon) != 0)
					{
						console.log("diff app icon url's.");
						result = false;
						break;
					}
				}
			}
		}
		
		updateResult(_elementID,result);

	}

	function failureCB(obj){
		console.log("failure callback.");
		
		console.log("reqId["+_reqID+"], expectation["+_expectation.status+"], "+", element id["+_elementID+"]");
		appendLog(_elementID, "reqId:"+_reqID+" expectation:"+_expectation.status);
		updateResult(_elementID,false == _expectation.status);
	}
	
}

function testListener(reqID,test,elementID){
	var _test = test;
	var _reqID = reqID;
	var _elementID = elementID;
	this.handleOnChangeEvent = handleOnChangeEvent;
	
	function handleOnChangeEvent(){
		console.log("====================================================");
		console.log("handleOnChangeEvent invoked, _testID : "+_test.testId);
		console.log("====================================================");
		
		switch(_test.testId)
		{
			case '1':
				console.log("create.");
				installApp(_reqID,_test.parameters[0],_test.result,_elementID);
			break;
			case '2':
				console.log("remove.");
				//uninstallApp(_reqID, _test.parameters[0], _test.result, _elementID);
				updateResult(_elementID,false);
			break;
			case '3':
				console.log("list.");
				//listApp(_reqID,_test.result,_elementID);
				updateResult(_elementID,false);
			break;
			default:
				console.log("invalid test id "+_test.testId);
		}
	}
	
}

function sequenceListener(){
	console.log("====================================================");
	console.log("sequenceListener invoked ");
	console.log("====================================================");
	executeNextSequence();	
}

/* appmgr js calling functions. */

function installApp(reqID, url, expectedHandle, updateElementID) {
	var cbFunc;
	cbFunc = new CallbackListener();
	cbFunc.essentials(reqID,expectedHandle,updateElementID);
	
	window.cisco.appManager.install({
		requestId : reqID,
		appBundleURL : url,
		successCallback : cbFunc.installSuccess,
		failureCallback : cbFunc.failure
	});

}

function listApp(reqID, expectedHandle, updateElementID) {
	var cbFunc;
	cbFunc = new CallbackListener();
	cbFunc.essentials(reqID,expectedHandle,updateElementID);

	window.cisco.appManager.list({
		requestId : reqID,
		successCallback : cbFunc.listSuccessCB,
		failureCallback : cbFunc.failure
	});
}

function uninstallApp(reqID, appHandle, result, updateElementID) {
	var cbFunc;
	cbFunc = new CallbackListener();
	cbFunc.essentials(reqID,result,updateElementID);

	window.cisco.appManager.uninstall({
		requestId : reqID,
		appId : appHandle,
		successCallback : cbFunc.unInstallSuccessCB,
		failureCallback : cbFunc.failure
	});
}

/*initi and testcase execution.*/
function beginApiTesting()
{
    if (window.cisco.appManager === undefined) {
        console.log("appManager API not defined");
    } 
	else 
	{
		/*initialize variables.*/
		nextRequestId = 0;
		currentPage = 0;
		currentSequence = 0;
		currentTest = 0;

		/*prepare sequences for execution.*/
		testPages = eval(AllTestSequences);
		if(idFilters.prange != undefined)
		{
			var tmparr = idFilters.prange.split("-");
			if(tmparr.length == 2 && tmparr[0] >= 0 && tmparr[1] > tmparr[0] && tmparr[1] <= testPages.length){
				console.log("applying page filter.");
				testPages = testPages.slice(tmparr[0],tmparr[1]);
			}
		}		
		console.log("total number of test pages : "+testPages.length);
		
		/*begin with the first sequence*/
		if(testPages.length > 0)
		{
			/*filter by test id's*/
			
			prepareResultsTable();
			nextRequestId = 0;
			currentSequence = 0;
			currentPage = 0;
			currentTest = -1;
			executeNextTest();
		}
	}
}

function executeTest(pageIndex, seqIndex, testIndex)
{
	var test = testPages[pageIndex].sequences[seqIndex].tests[testIndex];
	var dependsOnStr = 'yes';
	var idStr = makeIDString(testPages[pageIndex].pageId,testPages[pageIndex].sequences[seqIndex].sequenceId,testIndex);
	var cbFuncObj;
	nextRequestId++;
	console.log("executeTest "+pageIndex+":"+seqIndex+":"+testIndex+", test id:"+test.testId+", request id:"+nextRequestId);
	if(previousTestUpdateElementID.length > 0 && 0==dependsOnStr.localeCompare(test.dependsOnPrevious)){
		cbFuncObj = new testListener(nextRequestId,test,idStr);
		setCBListener(previousTestUpdateElementID,cbFuncObj.handleOnChangeEvent,'test');
	} else {
		switch(test.testId)
		{
			case '1':
				console.log("create.");
				installApp(nextRequestId,test.parameters[0],test.result,idStr);
			break;
			case '2':
				console.log("remove.");
				//uninstallApp(nextRequestId, test.parameters[0], test.result, idStr);
				updateResult(idStr,false);
			break;
			case '3':
				console.log("list.");
				//listApp(nextRequestId,test.result,idStr);
				updateResult(idStr,false);
			break;
			default:
				console.log("invalid test id "+test.testId);
		}
	}
	
	previousTestUpdateElementID = idStr;
	executeNextTest();
}

function executeNextTest()
{
	currentTest++;
	console.log("executeNextTest() start");
	if(currentTest < testPages[currentPage].sequences[currentSequence].tests.length)
	{
		console.log("currentTest "+currentTest);
		executeTest(currentPage,currentSequence,currentTest);
	}
	else
	{
		console.log("reached end of sequence ["+testPages[currentPage].sequences[currentSequence].sequenceId+"]");
		setCBListener(makeIDString(testPages[currentPage].pageId,testPages[currentPage].sequences[currentSequence].sequenceId,currentTest-1),sequenceListener,'seq');
	}
	console.log("executeNextTest() end");
}

function executeNextSequence()
{
	currentTest = -1;
	currentSequence++;
	if(currentSequence < testPages[currentPage].sequences.length)
	{
		console.log("Beginning sequence ["+currentSequence+"] : "+testPages[currentPage].sequences[currentSequence].sequence_desc);
		executeNextTest();
	}
	else
	{
		console.log("reached end of page ["+currentPage+"]");
		executeNextPage();
	}
}

function executeNextPage()
{
	currentTest = -1;
	currentSequence = 0;
	currentPage++;
	if(currentPage < testPages.length)
	{
		console.log("Beginning page ["+currentPage+"] : "+testPages[currentPage].page_desc);
		executeNextTest();
	}
	else
	{/*all test  sequences have been executed, test report can be generated here.*/
		console.log("Test sequence execution completed.");
		console.log("dumping page ==========");
		console.log(document.getElementById('testResults').outerHTML);
		console.log("==========");
	}
}

function updateResult(elementID, status)
{
	console.log("Element ID : "+elementID+", status : "+status);
	var col = document.getElementById(elementID);
	if(col != undefined)
	{
		if(status)
		{
			col.innerHTML = 'passed';
		}
		else
		{
			col.innerHTML = 'failed';
		}

		if(col.myTestCBFunc != undefined)
		{
			col.myTestCBFunc();
			col.myTestCBFunc = undefined;
		}
		if(col.mySeqCBFunc != undefined)
		{
			col.mySeqCBFunc();
			col.mySeqCBFunc = undefined;
		}
	}
	else
	{
		console.log("invalid element ID!");
	}
}

function appendLog(elementID, log)
{
	var testItemElement,testListElement;
	console.log("Element ID : "+elementID+"_log");
	testListElement = document.getElementById(elementID+'_log');
	if(testListElement != undefined)
	{
		testItemElement = document.createElement('li');
		testItemElement.innerHTML = '['+log+']';
		testListElement.appendChild(testItemElement);
	}
	else
	{
		console.log("invalid element ID!");
	}
}

function prepareResultsTable()
{
	for(var i=0; i < testPages.length; i++){
		prepareTable(document.getElementById('testResults'),testPages[i].sequences,testPages[i].page_desc,testPages[i].pageId);
	}

}

function prepareTable(resultsTable, sequences, pageDesc, pageId)
{
	var pageElement, seqElement, testParaElement, testListElement,testItemElement, resultID;
	
	pageElement = document.createElement('p');
	pageElement.setAttribute('class','page');
	pageElement.innerHTML = pageDesc;
	resultsTable.appendChild(pageElement);
	resultsTable.appendChild(document.createElement('hr'));
	
	for(var i=0;i<sequences.length;i++)
	{
		seqElement = document.createElement('p');
		seqElement.setAttribute('class','sequence');
		seqElement.innerHTML = sequences[i].sequence_desc;
		resultsTable.appendChild(seqElement);
		
		for(var j=0;j<sequences[i].tests.length;j++)
		{
			testParaElement = document.createElement('p');
			testListElement = document.createElement('ul');
			testItemElement = document.createElement('li');
			testItemElement.innerHTML = sequences[i].tests[j].testId;
			testListElement.appendChild(testItemElement);

			testItemElement = document.createElement('li');
			resultID = makeIDString(pageId,sequences[i].sequenceId,j);
			testItemElement.id = resultID;
			testListElement.appendChild(testItemElement);

			testParaElement.appendChild(testListElement);

			testListElement = document.createElement('ul');
			testListElement.id = resultID+'_log';
			testListElement.setAttribute('class','log');
			testParaElement.appendChild(testListElement);
			
			resultsTable.appendChild(testParaElement);
			
			console.log("prepareTable : "+testItemElement.id);
		}
	}
	resultsTable.appendChild(document.createElement('hr'));
}

function makeIDString(pageNo, seqNo, testNo){
	return 'col'+pageNo+seqNo+testNo+'status';
}

function setCBListener(elementID, listener, type)
{
	console.log("adding call back listener to Element ID : "+elementID);
	var colStr;
	var col = document.getElementById(elementID);
	if(col != undefined)
	{
		colStr = new String(col.innerHTML);
		if(0 == colStr.trim().length){
			if('test'.localeCompare(type) == 0){
				col.myTestCBFunc = listener;
			} else {
				col.mySeqCBFunc = listener;
			}
		} else {
			console.log("element already updated, calling listener.");
			listener();
		}
	}
	else
	{
		console.log("invalid element ID!");
	}
}

function getSearchParameters() {
      var prmstr = window.location.search.substr(1);
	  console.log("getSearchParameters prmstr ["+prmstr+"]");
      return prmstr != null && prmstr != "" ? transformToAssocArray(prmstr) : {};
}

function transformToAssocArray( prmstr ) {
    var params = {};
    var prmarr = prmstr.split("&");
    for ( var i = 0, j=0; i < prmarr.length; i++) {
		console.log("transformToAssocArray prmarr["+i+"] ["+prmarr[i]+"]");
        var tmparr = prmarr[i].split("=");
		if("prange".localeCompare(tmparr[0].toLowerCase()) == 0)
		{
			params["prange"] = tmparr[1];
			console.log("adding prmstr ["+tmparr[1]+"]");
			j++;
		}
    }
    return params;
}
