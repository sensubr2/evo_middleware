var express = require('express');
var router = express.Router();

var boxip = "";
var count = 0,
    intvhndlr = 0;

var GenieReportXMLPath = "/home/sujayb/NewCo/enphub1_ci/config/genieXMLTestResults.xml";
var SeleniumReportJSONPath = "/home/sujayb/NewCo/itv_test_automation/build/report.json";
var SeleniumJasmineXMLPath = "/home/sujayb/NewCo/itv_test_automation/report/JasmineJspaReport.xml";
var FinalXMLReportPath = "/home/sujayb/NewCo/itv_test_automation/report/FinalReport.xml";
var TestCaseMapperPath = "/home/sujayb/NewCo/enphub1_ci/config/TestCaseMapper.json";
var NumberOfLaunches = 0;

/* GET home page. */
router.get('/', function(req, res) {
    console.log("Server got / ");
    res.render('index', {
        title: 'Express'
    });
});


//http://ServerIP:4000/ping
router.get('/ping', function(req, res) {
    console.log("Ping received..Acknowledging.");
    res.send('Ping Acknowldegement');
});


//http://ServerIP:4000/customer?id=1&slug=suj
router.get('/customer', function(req, res) {
    console.log("Server got /customer ");
    //res.render('index', { title: 'customer' });
    res.send('customer' + req.query.id + 'slug is ' + req.query.slug);
    //res.send('customer');
});


// http://ServerIP:4000/bootupbox
router.get('/bootupbox', function(req, res) {
    console.log("Server got /bootupbox ");

    var sys = require('sys');
    var exec = require('child_process').exec;

    function puts(error, stdout, stderr) {
        sys.puts(stdout)
    }
    //exec("irsend --address="+"10.197.36.188"+":8765 SEND_ONCE BCM97346FF.conf "+req.query.KeyID, puts);
    res.send('bootupbox done');
    exec("bash /home/teamcmaf/CMAF/Ex1/restartall.sh");
    console.log("source /home/teamcmaf/CMAF/restartall");
});

router.get('/sendkey', function(req, res) {
    console.log("Server got /sendkey ");

    var sys = require('sys');
    var exec = require('child_process').exec;

    function puts(error, stdout, stderr) {
        sys.puts(stdout)
    }
    exec("irsend --address=" + "10.197.36.188" + ":8765 SEND_ONCE BCM97346FF.conf " + req.query.KeyID, puts);
    exec("irsend SEND_ONCE BCM97346FF.conf " + req.query.KeyID, puts);
    //	console.log("irsend --address="+"10.197.36.188"+":8765 SEND_ONCE BCM97346FF.conf "+req.query.KeyID);
    console.log("irsend SEND_ONCE BCM97346FF.conf " + req.query.KeyID);
    res.send('sendkey done');
});


// http://ServerIP:4000/trypost?foo=hi
router.post('/trypost', function(req, res) {
    console.log("Server got /trypost ");
    var param = req.param('foo');

    res.send('foo 	' + param);
    //res.send('customer');
});


//http://10.197.36.188:4000/launch?boxip=10.197.36.244
router.get('/launch', function(req, res) {
    console.log("Server got /launch ");

    NumberOfLaunches++;

    var sys = require('sys');
    var exec = require('child_process').exec;

    function puts(error, stdout, stderr) {
        sys.puts(stdout)
    }

    boxip = req.query.box_ip;
    var execcmd = "ant -f /home/sujayb/NewCo/itv_test_automation/build.xml -Dbox.ip=http://" + boxip + ":9517";
    console.log(" going to launch selenium : " + execcmd);
    console.log(" Selenium launched for : " + NumberOfLaunches + " times");
    exec(execcmd, puts);

    res.send('foo 	'); // to complete the request.
});


var loadXMLDoc = function(filePath) {
    var fs = require('fs');
    var xml2js = require('xml2js');
    var json;

    try {
        var fileData = fs.readFileSync(filePath, 'ascii');

        var parser = new xml2js.Parser();
        parser.parseString(fileData.substring(0, fileData.length), function(err, result) {
            json = JSON.stringify(result);
            //console.log(JSON.stringify(result));
        });

        console.log("File '" + filePath + "/ was successfully read.\n");
        return json;

    } catch (ex) {
        console.log(ex); /*res.send('foo 	'+ex);*/
    }
}


var loadJSONDoc = function(filePath) {
    console.log("Reading File '" + filePath + " ...... \n");

    var fs = require('fs');
    try {
        return fs.readFileSync(filePath, 'ascii');
    } catch (ex) {
        console.log(ex); /*res.send('foo 	'+ex);*/
    }
}


var GetTCName = function(TestCaseName) {

    var TestCaseMapperJSON = loadJSONDoc(TestCaseMapperPath);
    var TestCaseMapperJSONContent;

    if (TestCaseMapperJSON == undefined) {
        console.log("TestCaseMapper JSON not available ! ");
        finaloutcome = "TestCaseMapper JSON not available ! ";

        buildFailureReport("TestCaseMapper Report File Missing");
        return;
    }

    console.log("JSON TestCaseMapper content " + TestCaseMapperJSON + '\n');
    TestCaseMapperJSONContent = JSON.parse(TestCaseMapperJSON);
    console.log("TestCaseMapperJSONContent.length " + TestCaseMapperJSONContent.AutomationTestingConfig.TestCaseDescription.length); //+GenieReportJSON.catalog.book[0].$.id);

    for (i = 0; i < TestCaseMapperJSONContent.AutomationTestingConfig.TestCaseDescription.length; i++) {
        // console.log("GetTCName - " + TestCaseMapperJSONContent[i].TestCaseID + " param = " + TestCaseName);
        if (TestCaseMapperJSONContent.AutomationTestingConfig.TestCaseDescription[i].TestCaseID === TestCaseName) {
            //console.log("GetTCName returning - " + TestCaseMapperJSONContent.AutomationTestingConfig.TestCaseDescription[i].TestCaseName);
            return TestCaseMapperJSONContent.AutomationTestingConfig.TestCaseDescription[i].TestCaseName;
        }
    }
}


var getJasimeReportResults = function() {

    var PassedTC = 0,
        FailedTC = 0;

    /***************** Parse Jasmine Results *****************/
    var rawJasmineJSON = loadXMLDoc(SeleniumJasmineXMLPath);
    var JasmineReportJSON;


    if (rawJasmineJSON == undefined) {
        console.log("Jasmine JSON not available ! ");

        buildFailureReport("Jasmine Report File Missing");
        return;
    }

    console.log("JSON Jasmine content " + rawJasmineJSON + '\n');
    JasmineReportJSON = JSON.parse(rawJasmineJSON);
    console.log("JasmineReportJSON.jspa.suite.spec.length " + JasmineReportJSON.jspa.suite[0].spec.length); //+GenieReportJSON.catalog.book[0].$.id);

    //Going ahead with only 1 suite right now.
    var TCs = new Array(JasmineReportJSON.jspa.suite[0].spec.length);
    for (var i = 0; i < JasmineReportJSON.jspa.suite[0].spec.length; i++) {

        if (JasmineReportJSON.jspa.suite[0].spec[i].$.status == "failed") {
            TCs[FailedTC] = JasmineReportJSON.jspa.suite[0].spec[i].$.name;
            console.log(JasmineReportJSON.jspa.suite[0].spec[i].$.name);
            FailedTC++;
        } else {
            PassedTC++;
        }
    }

    return {
        TCPassed: PassedTC,
        TCFailed: FailedTC
    };

}

var buildFailureReport = function(reason) {

    console.log('buildFailureReport called .. ');

    var builder = require('xmlbuilder');
    var finalresult = "fail"


    var xmlroot = builder.create('Test');
    xmlroot.att('Status', finalresult);
    xmlroot.att('Reason', ' ');
    xmlroot.att('LogFile', ' ');

    // Add Jasmine Test Result summary 
    {
        var results = getJasimeReportResults();
        var ressummary = "Total = " + (results.TCPassed + results.TCFailed) + " Pass = " + results.TCPassed + " Fail = " + results.TCFailed;
        console.log(ressummary + "\n");

        var xmlE1 = xmlroot.ele('Step');
        xmlE1.att('Name', "JasmineAppMgrTestSuite");
        xmlE1.att('Status', (results.TCFailed > 0) ? "fail" : "pass");
        xmlE1.att('Reason', ressummary);
    }

    {
        var xmlE1 = xmlroot.ele('Step');
        xmlE1.att('Name', "");
        xmlE1.att('Status', "fail");
        xmlE1.att('Reason', reason);
    }

    var xmlE3 = xmlroot.end({
        pretty: true
    });
    console.log(xmlE3);

    fs = require('fs');
    fs.writeFile(FinalXMLReportPath, xmlE3, function(err) {
        if (err) return console.log(err);
        console.log('FinalReport.xml ready !');
        finaloutcome = "FinalReport.xml ready !";
    });

}


router.get('/parsexml', function(req, res) {
    console.log("Server got /parsexml ");
    var finaloutcome = "Passed";


    var returnJSONResults = function(baseName, queryName) {

        /***************** Parse GENIE Results *****************/
        var rawJSON = loadXMLDoc(GenieReportXMLPath);
        var GenieReportJSON;

        if (rawJSON == undefined) {
            console.log("Genie JSON not available ! ");
            finaloutcome = "Genie JSON not available ! ";

            buildFailureReport("Genie Report File Missing");

            return;
        }

        console.log("JSON Genie content " + rawJSON + '\n');
        GenieReportJSON = JSON.parse(rawJSON);
        console.log("GenieReportJSON.SuiteSummary.TestSummary.length " + GenieReportJSON.SuiteSummary.TestSummary.length); //+GenieReportJSON.catalog.book[0].$.id);

        var TCGenie = new Array(GenieReportJSON.SuiteSummary.TestSummary.length);


        for (var i = 0; i < GenieReportJSON.SuiteSummary.TestSummary.length; i++) {
            var Obj = {
                testcasename: GenieReportJSON.SuiteSummary.TestSummary[i].$.test,
                testcaseresult: ((GenieReportJSON.SuiteSummary.TestSummary[i].$.failed) > 0) ? "fail" : "pass"
            }
            TCGenie[i] = Obj;
            console.log("TCGenie[" + i + "] = " + TCGenie[i].testcasename + " , " + TCGenie[i].testcaseresult);
        }




        /***************** Parse SELENIUM Results *****************/
        var rawJSON = loadJSONDoc(SeleniumReportJSONPath);
        var SeleniumReportJSON;

        if (rawJSON == undefined) {
            console.log("Selenium JSON not available ! ");
            finaloutcome = "Selenium JSON not available ! ";

            buildFailureReport("Selenium Report Missing");
            return;
        }

        var jsonRep = JSON.parse(rawJSON);

        console.log("JSON selenium content " + rawJSON + '\n');

        var TCSelenium = new Array(jsonRep.testDetails[0].results.length);


        for (var i = 0; i < jsonRep.testDetails.length; i++) {
            for (var j = 0; j < jsonRep.testDetails[i].results.length; j++) {
                console.log('page : ' + jsonRep.testDetails[i].results[j].page);
                console.log('testcasename : ' + jsonRep.testDetails[i].results[j].testcasename);

                var Obj = {
                    testcasename: jsonRep.testDetails[i].results[j].testcasename,
                    testcaseresult: ((jsonRep.testDetails[i].results[j].status) == "fail") ? "fail" : "pass",
                    testcasereason: jsonRep.testDetails[i].results[j].failureDescription
                }

                TCSelenium[j] = Obj;
                console.log("TCSelenium[" + j + "] = " + TCSelenium[j].testcasename + " , " +  TCSelenium[j].testcaseresult + " , " + TCSelenium[j].testcasereason);
            }
        }


        /***************** Merge GENIE &  SELENIUM Results *****************/
        console.log("Merging .... \n ");

        var TCGenieSelenium = new Array(TCGenie.length);

        for (var gIndx = 0; gIndx < TCGenie.length; gIndx++) {
            console.log("Trying to find  " + TCGenie[gIndx].testcasename);

            if (TCGenie[gIndx].testcaseresult == "fail") {
                console.log(" Genie has failed this TC ");
                var Obj = {
                    testcasename: TCGenie[gIndx].testcasename,
                    testcaseresult: TCGenie[gIndx].testcaseresult,
                    testcasereason: "Genie TestCase Failed"
                }
                TCGenieSelenium[gIndx] = Obj;
            } else {
                console.log(" Genie has passed this TC ");
                var found = 0;

                //search in selenium report for the same testcase name & get results.
                for (var i = 0; i < TCSelenium.length; i++) {
                    found = 0;
                    if (TCSelenium[i].testcasename == TCGenie[gIndx].testcasename) {
                        console.log(" Genie TC found in Selenium  ");
                        found = 1;
                        var Obj = {
                            testcasename: TCSelenium[i].testcasename,
                            testcaseresult: TCSelenium[i].testcaseresult,
                            testcasereason: TCSelenium[i].testcasereason
                        }
                        TCGenieSelenium[gIndx] = Obj;
                        break;
                    }
                }

                if (found == 0) {
                    console.log(" Genie TC NOT found in Selenium  ");

                    // testcase1 can b skipped
                    if(TCGenie[gIndx].testcasename == "testcase1")
                    {
                        var Obj = {
                            testcasename: TCGenie[gIndx].testcasename,
                            testcaseresult: "pass",
                            testcasereason: " Genie TestCase for Jasmine - to be skipped"
                        }
                    }
                    else
                    {
                        var Obj = {
                            testcasename: TCGenie[gIndx].testcasename,
                            testcaseresult: "fail",
                            testcasereason: " Genie TestCase not found in selenium report"
                        }
                    }
                    TCGenieSelenium[gIndx] = Obj;
                }

            }
        }

        for (var gIndx = 0; gIndx < TCGenieSelenium.length; gIndx++) {
            console.log("TCGenieSelenium[" + gIndx + "] = " + TCGenieSelenium[gIndx].testcasename + " , " + TCGenieSelenium[gIndx].testcaseresult + " , " + TCGenieSelenium[gIndx].testcasereason);
        }


        buildSuccessReport();


        function buildSuccessReport() {

            console.log('buildSuccessReport called .. ');

            var builder = require('xmlbuilder');
            var finalresult = "pass";

            for (i = 0; i < TCGenieSelenium.length; i++) {
                if (TCGenieSelenium[i].testcaseresult == "fail") {
                    finalresult = "fail";
                    break;
                }
            }

            var xmlroot = builder.create('Test');
            xmlroot.att('Status', finalresult);
            xmlroot.att('Reason', ' ');
            xmlroot.att('LogFile', ' ');


            // Add Jasmine Test Result summary 
            {
                var results = getJasimeReportResults();
                var ressummary = "Total = " + (results.TCPassed + results.TCFailed) + " Pass = " + results.TCPassed + " Fail = " + results.TCFailed;
                console.log(ressummary + "\n");

                var xmlE1 = xmlroot.ele('Step');
                xmlE1.att('Name', "JasmineAppMgrTestSuite");
                xmlE1.att('Status', (results.TCFailed > 0) ? "fail" : "pass");
                xmlE1.att('Reason', ressummary);
            }

            for (i = 0; i < TCGenieSelenium.length; i++) {

                if (TCGenieSelenium[i].testcasename != "testcase1") {
                    var xmlE1 = xmlroot.ele('Step');

                    var name = GetTCName(TCGenieSelenium[i].testcasename);
                    if (name == undefined) {
                        console.log('buildSuccessReport returning  .. ');
                        return; // Failure in getting mapper file or name not found. 
                    }

                    xmlE1.att('Name', name);
                    xmlE1.att('Status', TCGenieSelenium[i].testcaseresult);
                    xmlE1.att('Reason', TCGenieSelenium[i].testcasereason);
                }
            }

            var xmlE3 = xmlroot.end({
                pretty: true
            });
            console.log(xmlE3);

            fs = require('fs');
            fs.writeFile(FinalXMLReportPath, xmlE3, function(err) {
                if (err) return console.log(err);
                console.log('FinalReport.xml ready !');
                finaloutcome = "FinalReport.xml ready !";
            });
            console.log("buildSuccessReport done ");
        }


    }();

    res.send('foo   ' + finaloutcome); // to complete the request.

});

module.exports = router;

