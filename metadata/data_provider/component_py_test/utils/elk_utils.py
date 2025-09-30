
import json
from collections import OrderedDict
import time
import os
import datetime
import requests

def elk_http_post(json_file):
    global r
    current_time = time.localtime()
    current_time = time.strftime("%Y-%m-%d_%H-%M-%S", current_time)
    
    print "DEBUG: json file path: %s" % json_file 
    
    e_index = 'refapitest' 
    e_type = 'py_test'
    
    if os.getenv('ELASTICIP'):
        elastic_ip = os.getenv('ELASTICIP')
    else:
        print "DEBUG:Unable to send report to ELK. IP not defined"
        return
    
    if os.getenv('ELASTICPORT'):
        elastic_port = os.getenv('ELASTICPORT')
    else:
        print "DEBUG:Unable to send report to ELK. PORT not defined"
        return
    url = 'http://'+elastic_ip+':'+elastic_port+'/'+e_index+'/' +e_type #+'/'
    
    print "ELK URL: %s" % url

    test_data = json.loads(open(json_file).read())
    
    for tdata in test_data['report']:
        print "TDATA: %s" % tdata
        time_stamp = {}    
    #     time_stamp['@logtime']=time.strftime("%Y-%m-%dT%H:%M:%S", time.localtime())
        utc_datetime = datetime.datetime.utcnow()
        time_stamp['@logtime'] = utc_datetime.strftime("%Y-%m-%dT%H:%M:%S")
    
        test_report = {}
        test_report = time_stamp.copy()
        test_report['buildnumber'] = int(os.getenv('BUILD_NUMBER'))
        test_report['jenkins_jobname'] = os.getenv('JOB_NAME')
#         test_report.update(tdata)
        for rekey in tdata.keys():
            test_report[str(rekey)] = tdata[rekey]
        
        
        print "DEBUG: JSON data for ELK"
        print json.dumps(json.dumps(test_report,sort_keys=True, indent=4))
    
        print "DEBUG: sending JSON data to ELK"
        r=requests.post(url,data=json.dumps(test_report))
     
        if r.status_code >  299:
            raise Exception("elk post failures %s : %s" % (r.status_code,r.text) )
    else:
        print "+OK: elk %s injected with %s" % (url,r.status_code)
    return r

class EndpointReport(object):

    report_struct = {}

    def update_report(self, file_name, endpoint):
        
        if not self.report_struct.has_key(file_name):
            self.report_struct[file_name] = {}
        for k in endpoint.keys():
            self.report_struct[str(file_name)][k] = endpoint[k]

    def print_report(self):
        print json.dumps(self.report_struct, sort_keys=True, indent=4)

################################################
    def process_reports_files(self,pytest_report):
        jdata = json.loads(open(pytest_report).read())
        new_report = {}
        test_run = []
        id = 1  
           
        for x in jdata['report']['tests']:
            tsr = {}
            namestring = x['name'].split('::')
            k = namestring[0]
            if (self.report_struct.has_key(k)):
                tsr['name'] = namestring[-1]
                tsr['duration'] = x['duration']
                tsr['result'] = x['outcome']
                tsr['script'] = k
                tsr['endpoint'] = self.report_struct[k]['endpoint']
                tsr['method'] = self.report_struct[k]['method']
                if self.report_struct[k].has_key('queryParameters'): #['queryParameters']:
                    tsr['queryParameters'] = self.report_struct[k]['queryParameters']
                else:
                    tsr['queryParameters'] = ''
                test_run.append(tsr)

        new_report['report'] = test_run

        with open('elk_endpoint.json', 'w') as outfile:
            json.dump(new_report, outfile)

        return new_report

