import json2html as json2html

import os
import json
import urllib
import subprocess
import csv
from conftest import opts as config
from json2html import *
import collections
import time

global POST_RESULT_FILE_NAME_PREFIX

POST_RESULT_FILE_NAME_PREFIX = "post_success_response"

def __process_results(title, throughput,num_of_users):
    ret = collections.OrderedDict({
        "End Point" : title,
        "Concurrent requests per trial" : num_of_users,
        "Number of trials" : 0,
        "Avg" : 0,
        "Max" : 0,
        "Min" : 0,
        "Err": 100
        })
    logfile = open("jmeter.log", "r")
    def get_result_value(parsed_list,title,results):
        idx = parsed_list.index(title+":")
        results[title] = int(parsed_list[idx+1])
        return idx

    for line in reversed(logfile.readlines()):
        if "summary =" in line:
            parsed_line = line.split()
            get_result_value(parsed_line,"Err",ret)
            get_result_value(parsed_line,"Max",ret)
            get_result_value(parsed_line,"Min",ret)
            avgIdx = get_result_value(parsed_line,"Avg",ret)
            #ret["Thr"] =  float(parsed_line[avgIdx-1][:-2])
            ret["Number of trials"] = float(parsed_line[avgIdx-5])

            break
    logfile.close()

    return ret

def run_jmeter_test(path, title,loop_count,method,payload_file=None, rampup_period_sec=0, num_of_users=5, throughput=1, req_gap=0, Jhost=config['stb']['ip'],Jport=config['stb']['port']):
    if "?" in path:
        index = path.index("?") +1
        encoded_path = path[:index] + urllib.quote(path[index:])
        print encoded_path
    else:
        encoded_path = path

    time.sleep(1)
    param_payload_file=""
    if payload_file is not None:
        param_payload_file = " -Jpayload_data_file="+payload_file


    if method == "GET":
        jmeter_command = "jmeter -n -t .\/jmeter_tests\/jmeter_localhost_ctt_get.jmx -Jpath="+encoded_path + \
                     " -Jport="+str(Jport) + " -Jhost="+str(Jhost) + \
                     " -Jusers="+str(num_of_users) + " -Jperiod="+str(rampup_period_sec) + \
                     " -Jloop_count="+str(loop_count)
    if method == "POST BOOKING":
        jmeter_command = "jmeter -n -t .\/jmeter_tests\/jmeter_localhost_ctt_post.jmx -Jpath="+encoded_path + \
                     " -Jport="+str(Jport) + " -Jhost="+str(Jhost) + \
                     " -Jusers="+str(num_of_users) + " -Jrampup_period_sec="+str(rampup_period_sec) + \
                     " -Jloop_count="+str(loop_count) + param_payload_file+" -Jresponse_data_file="+POST_RESULT_FILE_NAME_PREFIX
    if method == "DELETE BOOKING":
        jmeter_command = "jmeter -n -t .\/jmeter_tests\/jmeter_localhost_ctt_delete.jmx -Jpath="+encoded_path + \
                     " -Jport="+str(Jport) + " -Jhost="+str(Jhost) + \
                     " -Jusers="+str(num_of_users) + " -Jrampup_period_sec="+str(rampup_period_sec) + \
                     " -Jloop_count="+str(loop_count) + param_payload_file
    if req_gap > 0:
       jmeter_command += " -Jc_timer=" + str(req_gap)

    print jmeter_command
    os.system(jmeter_command)

    return __process_results(title, throughput,num_of_users)

def process_json(jFile="jmeter_res.txt", hFile="JmeterResults.html"):
    jF = open(jFile, "r")
    hF = open(hFile, 'w')
    print jFile

    jReport = json.load(jF)

    jReports = {
        'REF API Performance Results' : jReport
    }

    hF.write(json2html.convert(json=jReports))
    hF.close()
    jF.close()
    os.remove(jFile)


def save_results_to_file(results,filename="jmeter_res.txt",append=True):
   
    resultList = []
    if (append) and os.path.exists(filename):
        fo = open(filename, "r")
             
        resultList = json.load(fo)
        
        fo.close

    resultList.append(results)

    fo = open(filename, "w")
    json.dump(resultList, fo)
    fo.close()
    
    

def write_input_file(input, filename):
    fieldnames=['cmdcRegion','identity','url','method']
    csvfile = open("jmeter_tests/"+filename,'wb')
    writer = csv.DictWriter(csvfile,fieldnames)
    for result_row in input:
        writer.writerow(result_row)
    csvfile.close() 


def process_post_success_response_file(request_loop_count,write_filename,read_filename_prefix=str(POST_RESULT_FILE_NAME_PREFIX),read_file_extension=".json",key="id"):
    resultList = []
    idList = []
    idListToFile = ""
    index = 1
    while index <= request_loop_count:
        filename = read_filename_prefix+str(index)+str(read_file_extension)
        print "\nreading ",filename
        if os.path.exists(filename):
            try:
                fo = open(filename, "r")
                resultList = json.load(fo)
                value = resultList[key]
                print "id ",value
                idList.append(value)
                if index < request_loop_count:
                    value = value +"\n"
                idListToFile+=value
                fo.close
                os.remove(filename)
            except IOError as e:
                print "1. io error\n",e
            except KeyError as e:
                print "2. keyerror\n",e
                os.remove(filename)
        index = index+1
    print "writing (",str(len(idListToFile)),") \n",idListToFile,"\n to file ",write_filename
    if len(idListToFile) > 0:
        try:
            fo = open(write_filename,"w")
            fo.write(str(idListToFile))
            fo.close()
        except IOError as e:
            print "\nproblem in saving ",write_filename,"\n",e

    return idList
