
function makeReport(){
	try{
		var jsonRep = eval(report_json);
		
		/*fill test result summary*/
		var element = document.getElementById('numPassedTests');
		element.innerHTML = jsonRep.testSummary.passCount;

		element = document.getElementById('numFailedTests');
		element.innerHTML = jsonRep.testSummary.failCount;

		element = document.getElementById('testSummary');
		element.innerHTML = jsonRep.testSummary.status;
		
		/*fill test result details.*/
		var mainDiv = document.getElementById('main');
		for(var i=0; i<jsonRep.testDetails.length; i++){
			console.log('dir : '+jsonRep.testDetails[i].dir);
			var testCaseDes = document.createElement('label');
			testCaseDes.innerHTML = jsonRep.testDetails[i].dir;
			mainDiv.appendChild(testCaseDes);
			element = document.createElement('table');
			testCaseDes.appendChild(element);
			var caption = document.createElement('caption');
			caption.innerHTML = jsonRep.testDetails[i].file;
			element.appendChild(caption);
			console.log('file : '+jsonRep.testDetails[i].file);
			var row = document.createElement('tr');
			var cell = document.createElement('th');
			cell.innerHTML = 'Test';
			row.appendChild(cell);

			cell = document.createElement('th');
			cell.innerHTML = 'Status';
			row.appendChild(cell);
			
			cell = document.createElement('th');
			cell.innerHTML = 'Error Description';
			row.appendChild(cell);
			element.appendChild(row);
			
			for(var j=0; j<jsonRep.testDetails[i].results.length; j++){
				console.log('page : '+jsonRep.testDetails[i].results[j].page);
				console.log('status : '+jsonRep.testDetails[i].results[j].status);
				console.log('failureDesc : '+jsonRep.testDetails[i].results[j].failureDescription);
				row = document.createElement('tr');
				cell = document.createElement('td');
				cell.innerHTML = jsonRep.testDetails[i].results[j].page;
				row.appendChild(cell);

				cell = document.createElement('td');
				cell.innerHTML = jsonRep.testDetails[i].results[j].status;
				row.appendChild(cell);
				
				cell = document.createElement('td');
				var txtArea = document.createElement('textarea');
				txtArea.innerHTML = jsonRep.testDetails[i].results[j].failureDescription;
				cell.appendChild(txtArea);
				row.appendChild(cell);
				element.appendChild(row);
			}
		}
	}catch(e){
		var element = document.getElementById('numPassedTests');
		element.innerHTML = '0';

		element = document.getElementById('numFailedTests');
		element.innerHTML = '0';

		element = document.getElementById('testSummary');
		element.innerHTML = ' - ';
		document.getElementById('main').setAttribute('hidden',true);
	}

}

