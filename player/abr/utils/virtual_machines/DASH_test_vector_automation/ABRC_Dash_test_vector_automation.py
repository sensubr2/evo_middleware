#!/usr/bin/env python
import os
import urllib
import subprocess, threading
import datetime
usingArgParse = False
try:
    from argparse import ArgumentParser as Parser
    usingArgParse = True
except ImportError:
    from optparse import OptionParser as Parser


# It is running a monitoring thread with timer and kill the NDSAbrPlayer process if it is running.
def run(timeout,test_vec_number, provider,url,iteration_num):
    def target():
            #print 'Thread started'
            process = subprocess.Popen(['./runDemo1.sh', url], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
            (stdout, staderr)= process.communicate()
            success_string =  'Element audioSink changed state from PAUSED to PLAYING'
            it_num = 'Iteration-' + iteration_num
            code_version = subprocess.check_output('git rev-parse HEAD',shell=True)
            if (url in stdout) and (success_string in stdout):
                result = '|' + str(datetime.date.today()) + '|' + it_num + '|' + code_version.strip() + '|' + '[' + test_vec_number + '|' + url + ']' + '|' + provider + '|' + '{color:#008000}{*}WORKING{*}{color}' + '||'
                write_output_to_file(result)
            else :
                result ='|' +str(datetime.date.today()) + '|' + it_num + '|' + code_version.strip() + '|' + '[' + test_vec_number + '|' + url + ']' + '|' + provider + '|' + 'NOT Working' + '||'
                write_output_to_file(result)
            #print 'Thread finished'

    thread = threading.Thread(target=target)
    thread.start()
    thread.join(timeout)
    if thread.is_alive():
        #print 'Terminating process'
        os.system('killall -9 NdsAbrPlayer')
        thread.join()

# Writing output to file
def write_output_to_file(test_result):
    with open(os.path.normpath('/Host/ABR/utils/virtual_machines/DASH_test_vector_automation/DASH_automation_output.txt'), "a") as f:
        f.write(str(test_result))
        f.write("\n")

if __name__ == '__main__':
    args = []
    if usingArgParse:
        parser = Parser(description= "This is ABR client DASH test vectors script. Readding test vecptrs from input file "
                                     "and producing wiki format output file. ")
        parser.add_argument('--iteration_number', '-i', help="ABR client iteration number", required=True)
        args=parser.parse_args()
    else:
        parser = Parser(description= "This is ABR client DASH test vectors script. Readding test vecptrs from input file "
                                     "and producing wiki format output file")
        parser.add_option('--iteration_number', '-i', help="ABR client iteration number ")
        (args,_)=parser.parse_args()

    iteration_num = args.iteration_number

    #Parsing input file and validating URL
    with open(os.path.normpath("/Host/ABR/utils/virtual_machines/DASH_test_vector_automation/DASH_Test_input.txt"), "r") as f:
    #with open(os.path.normpath("/Host/ABR/utils/virtual_machines/DASH_test_vector_automation/codenomicon_MPD_fuzz_test.txt"), "r") as f:
        output_file_header = '|| Date || Iteration Number || Code Version || Test vector || Provider || Result ||'
        write_output_to_file(output_file_header)
        test_vec_number = 'Test'
        provider = 'Test'
        for line in f:
            if '|' in line:
                input_line = line.split('|')
                test_vec_number = input_line[0].strip()
                url = input_line[1].strip()
                provider = input_line[2].strip()
                bash_command = "./runDemo1.sh " + url
                if (urllib.urlopen(url).getcode() == 200) :
                        os.chdir("/home/vagrant/code/ABR/")
                        run(10,test_vec_number, provider , url, iteration_num)
                else:
                    print url
                    print 'unable to access DASH test vector URL'
            else:
                write_output_to_file(line)


