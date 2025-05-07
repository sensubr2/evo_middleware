#!/usr/bin/python
import gobject,inspect,time,os,sys
from optparse import OptionParser

MESSAGES_PATH = "/var/log/messages"
STRING_DL_IN_PROGRESS = "downloadInProgress"
STRING_DL_ERROR = "downloadError"
STRING_REBOOT_REQUIRED = """"state": "installComplete", "rebootNeeded": true"""

def flush_file(path):
    string = "echo \"\" > "+path
    os.system(string)

def dump_file(path):
    with open(path) as f:
        for line in f:
            print line

def search_string(path, string):
    with open(path) as f:
        for line in f:
            if string in line:
                print line
                return True
    return False

def restart_cmaf():
    print "Killing cmaf"
    os.system('killall launcher cmaf_app &')
    time.sleep(1)
    print "Launching cmaf"
    os.system('systemctl restart cmaf')
    time.sleep(10)
    flush_file(MESSAGES_PATH)


def test_bad_vscvt():
    os.system("""./vscvt_bad_url.sh""")
    time.sleep(20)
    result = search_string(MESSAGES_PATH,STRING_DL_IN_PROGRESS)
    if result:
        result = search_string(MESSAGES_PATH,STRING_DL_ERROR)
    return result

def test_correct_vscvt():
    os.system("""./vscvt_correct_url.sh""")
    flush_file(MESSAGES_PATH)
    time.sleep(20)
    result = search_string(MESSAGES_PATH,STRING_DL_IN_PROGRESS)
    passed = False
    if result:
        while not passed:
            time.sleep(1)
            result =  search_string(MESSAGES_PATH,STRING_REBOOT_REQUIRED)
            if result:
                print "######################### TEST PASSED #########################"
                return True
            else :
                result =  search_string(MESSAGES_PATH,STRING_DL_ERROR)
                if result : return False

    return result


TESTS = { "BAD_VSCVT":"test_bad_vscvt",
          "CORRECT_VSCVT":"test_correct_vscvt"
        }


if __name__ == '__main__':

    parser = OptionParser("usage=%prog [options] <test_name[=BAD_VSCVT,CORRECT_VSCVT]>",prog='fonctionnal_test')
    parser.add_option("-f", "--file", dest="filename",help="write report to FILE", metavar="FILE")
    parser.add_option("-n", "--nb_times",dest="nb_loops", default=1, help="Run the same test n times")
    (options, args) = parser.parse_args()

    if not len(args) :
        parser.print_help()
        sys.exit()

    nb_loops = int(options.nb_loops)
    current_loop = 0
    global_result = True

    for test in [ test for test in args if test not in TESTS.keys() ] :
        print "The test '%s' is not avalaible" % test
        sys.exit()
    if len(args) != 1 :
        print "You can launch only 1 test at a time"
        sys.exit()

    while current_loop < nb_loops:

        print '\n\n######################### TEST #%d/%s ##################################' % (current_loop+1,options.nb_loops)
        restart_cmaf()

        print 'Launching Test' + str(args)
        result = eval(TESTS[args[0]] + '()')
        if result: print "######################### TEST PASSED #%d/%s !!! ######################### " % (current_loop+1,options.nb_loops)
        else:
            global_result = False
            print "######################### TEST FAILED #%d/%s !!! #########################"  % (current_loop+1,options.nb_loops)

        time.sleep(5)
        print '\n\n'
        nb_loops -= 1
        current_loop += 1

    print "Exiting tests ... "
    if global_result == False:
        print ">>>> Tests are failed (at least one failed)"
    else : print ">>>> Tests are passed (100% success) "


