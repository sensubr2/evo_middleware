# help run_stb
define run_stb
	
	run_stb_params 10.63.24.87 /users/ifruchte/fusion/build/UPC5/upc/UPCH_SAMVGW_INTELGRV_LNUX_01/LittleEndian/debug/UPCH_SAMVGW_INTELGRV_LNUX_01/LittleEndian/unstripped_processes/ /users/ifruchte
	#run_stb_params $arg0 /extra/views/rfriedma/UPC_fs/UPCH_SAMVGW_INTELGRV_LNUX_01/LittleEndian/unstripped_processes/ /extra/views/rfriedma/UPC_fs/RootFS 
end

define run_stb_ip
	run_stb_params $arg0 /extra/views/rfriedma/output/DMS_Player_Tuning_Suite/UPCH_SAMVGW_INTELGRV_LNUX_01/LittleEndian/unstripped_processes /extra/views/rfriedma/output/RootFS
	#run_stb_params $arg0 /extra/views/rfriedma/UPC_fs/UPCH_SAMVGW_INTELGRV_LNUX_01/LittleEndian/unstripped_processes/ /extra/views/rfriedma/UPC_fs/RootFS
end

define run_stb_params
	handle SIG32 nostop 
	#noprint pass
	set solib-absolute-prefix /junk
	set solib-search-path $arg2/lib:$arg2/lib/modules:$arg2/usr/lib 
	set print thread-events on
	set follow-fork-mode parent
	set schedule-multiple on		
	target extended-remote $arg0:50000
	monitor exit
	    	
	echo ============================================================================================\n
	echo Loading Fusion Processes\n
	echo STB IP Address:      $arg0\n
	echo Path to processes:   $arg1\n
	echo Path to shared libs: $arg2\n
	echo ============================================================================================\n

	echo ===========================\n
	echo Launching SCD Process\n
	echo ===========================\n
	file $arg1/SCD_Process 
	set remote exec-file /NDS/bin/SCD_Process
	set args SCD_Process
	break posix_spawn
	run
	
	echo ===========================\n
	echo Launching MW_Process\n
	echo ===========================\n
	add-infer
	infer 2
	file $arg1/MW_Process
	set remote exec-file /NDS/bin/gdb/MW_Process
	set args MW_Process
	run
	
	echo ===========================\n
	echo Launching APP_CA_Process\n
	echo ===========================\n
	clear posix_spawn
	add-infer 
	infer 3
	file $arg1/APP_CA_Process
	set remote exec-file /NDS/bin/gdb/APP_CA_Process
	set args APP_Process
	
	echo ===========================\n
	echo Launching CA_Process\n
	echo ===========================\n
	clear posix_spawn
	add-infer 
	infer 4
	file $arg1/CA_Process
	set remote exec-file /NDS/bin/gdb/CA_Process
	set args CA_Process
	
	start
	
	
end

document run_stb_ip
run_stb_ip <IP> 
	IP - The STB IP
end

document run_stb_params
run_stb_params <IP> <path_to_unstripped_processes> <path_to_solibs>: Run STB application with given params
	IP - The STB IP
	path_to_unstripped_processes - the path to the unstripped_processes directory
	path_to_solibs - Path to the solibs (preferably with debug symbols)
end

document run_stb
	run_stb : Run STB application
end
