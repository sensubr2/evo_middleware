"""
mtrace ( malloc trace)
======================
    Tool developer over "mtrace" to additionally get stack information.

TODO
====
	* Print usage / help info
	* Error handling for failures in parsing
	* Get opt solution to configure a2l_tool tool
	* Solution for error return from mtrace, in absence of "== End]"
	* HTML reporting with filtering support
"""

__author__ 		= "Shrinivas Kamath, Chinnu Samy"
__copyright__ 	= "Copyright 2015, CVTIPL"
__license__ 	= "Proprietary"
__version__ 	= "0.1.0"
__maintainer__ 	= "shrkamat@cisco.com"
__status__ 		= "alpha"

import sys
import os
import subprocess
import re

"""
Execute a command on shell

@param 	string 		cmd	: command to be executed
@return string list 	: command out put as list
"""
def exe_cmd(cmd):
	proc = subprocess.Popen(cmd, shell=True, stdout=subprocess.PIPE)
	(out, err) = proc.communicate()
	if out is None:
		raise RuntimeError("%r failed, status code %s stdout %r stderr %r" % (
                       		cmd, proc.returncode, out, err))
	return out.splitlines()

# cfg : specific addr2line tool to be used (toolchain specifc).
#       Is there any way to read this from exe ??
a2l_tool = '/vobs/MOROS/BLD_CISCO_BCM_MIPS4K_LNUX_MEGACABLE_01/platform_cfg/linux/compiler/brcm_gcc_x86_linux_01/bin/mipsel-linux-uclibc-addr2line'
#a2l_tool = 'addr2line'

"""
Executes addr2line tool, parses and formats stack trace results

@param 	string 		exe 		: path to executable
@param 	string list	addr_list	: list of stack trace addresses in hex format
@return string list stack_trace	: formatted statck trace
"""
def a2l(exe, addr_list):
	stack_trace = []
	cmd = a2l_tool + " " + '-f -e ' + exe + " " + ' '.join(addr_list)
	a2l_res = exe_cmd(cmd)
	for i in range(0, len(a2l_res), 2):
		func = a2l_res[i]
		file_line = a2l_res[i + 1]
		# exclude library internal functions (libc, pthread etc...)
		if not re.match("(\?\?)", func):
			func = (func[:31] + '..') if len(func) > 33 else func
			stack_trace.append(func.rjust(33) + "() @ " + file_line)
	return stack_trace

# a2l - example usage, maintained only for debugging purpose
def demo_a2l():
	addr_list = ['0x4006f3', '0x366d41d9f4', '0x400559']
	exe = 'test_simple'

	# stack trace is retrieved as a list, so we cannot print directly
	stack_trace = a2l(exe, addr_list)

	print "\n".join(stack_trace)

"""
Execute mtrace utility, parse and return memory leak list

@param 	string 	exe 			: path to executable
@param 	string	log_file 		: path to mtrace log file
@return list	mem_leak_list	: memory leak list
"""
def exec_mtrace(exe, log_file):
	mem_leak_list = []
	mem_error_list = []
	res = exe_cmd("mtrace " + exe + " " + log_file)
	for s in res:
		if re.match("(^0x0)", s):
			addr = s.split()[0]
			leak = s.split()[1]
			mem = (hex(int(addr, 0)), leak)
			# note this is an array / list of tuple
			mem_leak_list.append(mem)
		elif re.match("(^- 0x0)", s):
			addr = s.split()[1]
			mem = (hex(int(addr, 0)), 0)
			mem_error_list.append(mem)
	return (mem_leak_list, mem_error_list)

"""
Build hash table / dictionary of all memory allocations

@param 	object 		log_obj 	: File handle of mtrace log file
@return dictionary	mem_dict	: Dictionary of memory allocations from log file
"""
def build_dict(log_obj):
	mem_dict = {}
	free_dict = {}
	for line in iter(log_obj.readline, ''):
		if (line[0] == '@') and (line.find('+') != -1):
			addr = line.split()[3]
			mem_dict[addr] = log_obj.tell()
		if (line[0] == '@') and (line.find('-') != -1):
			addr = line.split()[3]
			free_dict[addr] = log_obj.tell()
	return (mem_dict, free_dict)

"""
Look up memory address in dict, retrieve stack addresses

@param 	dictionary	mem_dict 	: Dictionary of memory allocations from log file
@param 	object 		log_obj 	: File handle of mtrace log file
@param 	addr		addr		: heap alloc address to be looked up
@return list		addr_list	: stack address list in hex
"""
def lookup(mem_dict, log_obj, addr):
	log_obj.seek(mem_dict[addr])
	addr_list = []
	for line in iter(log_obj.readline, ''):
		line = line.strip()
		if re.match("(^\[0x)", line):
			addr_list.append(line.strip("[]"))
		if "**]" in line:
			break
	return addr_list

"""
Trace all memory allocations that are not freed and report !!

@param 	string 		exe 		: path to executable
@param 	string		log_file 	: path to mtrace log file
"""
def malloc_trace(exe, log_file):
	try :
		log_obj = open(log_file)

		# build look up referance for all heap operations
		(mem_dict, free_dict) = build_dict(log_obj)

		# get memory leaks from mtrace tool
		(mem_leaks, mem_errors) = exec_mtrace(exe, log_file)

		# for each error report stack trace
		for mem in mem_errors:
			addr_list = lookup(free_dict, log_obj, mem[0])
			stack = a2l(exe, addr_list)
			print "heap " + mem[0] + " "
			print "\n".join(stack)
			print ""

		# for each memory leak report stack trace
		for mem in mem_leaks:
			addr_list = lookup(mem_dict, log_obj, mem[0])
			stack = a2l(exe, addr_list)
			print "heap " + mem[0] + " " + str(int(mem[1], 0)) + " bytes --"
			print "\n".join(stack)
			print ""

		log_obj.close()
	except:
		print log_file + " file open failed!"

def main(argv):
    malloc_trace(sys.argv[1], sys.argv[2])

if __name__ == '__main__':
    main(sys.argv[1])

