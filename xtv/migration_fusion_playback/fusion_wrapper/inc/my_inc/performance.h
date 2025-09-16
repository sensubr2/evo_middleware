/*****************************************************************************\
  Copyright (C) 2009  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Performance macros for PLOG API

  ===========================================================================

  \*****************************************************************************/

#ifndef _PERFORMANCE_H_
#define _PERFORMANCE_H_

/*****************************************************************************\
  \Include files
  \*****************************************************************************/
/* system include files */
#include <stdarg.h>

/* project include files */
#include "plog.h" 
/***************************************/

/*yon - MISSING : Data from the  XCATALOG to give the context of the test */


#define PERFORMANCE_DOWNLOAD_INFO(progId, is_encrypted, url) \
        PLOG_SCENARIO_2("download", "dwnld-info", (progId),"is_encrypted=,%d,url=,%s", (is_encrypted), (url))


/* Start Session call*/	
#define PERFORMANCE_IMPORT_SESSION_START(progId)\
        PLOG_MARK("download", "import-session-start", (progId))


/* Start of metadata download phase (as opposed to content download) */
#define PERFORMANCE_DWNLD_MD_START(progId) \
        PLOG_MARK("download", "dwnld-md-start", (progId))


/* start transfer of TOC */
#define PERFORMANCE_DWNLD_TOC_START(progId) \
        PLOG_MARK("download", "dwnld-toc-start", (progId))


/*  end transfer of TOC */		
#define PERFORMANCE_DWNLD_TOC_END(progId) \
        PLOG_MARK("download", "dwnld-toc-end", (progId))


/* Start Download of matadata object (write to index file) */		
#define PERFORMANCE_DWNLD_MDOBJ_START(progId) \
        PLOG_MARK("download", "dwnld-mdobj-start", (progId))


/* end Download of matadata object (write to index file)*/		
#define PERFORMANCE_DWNLD_MDOBJ_END(progId, xfer_bytes)  \
        PLOG_MARK_1("download", "dwnld-mdobj-end", (progId), "xferbyte=,%ld", (xfer_bytes))


 /* Start of metadata download phase (as opposed to content download) */
#define PERFORMANCE_DWNLD_MD_END(progId) \
        PLOG_MARK("download", "dwnld-md-end", (progId))


#define PERFORMANCE_DWNLD_ECM_START(progId) \
        PLOG_MARK("download", "dwnld-ecm-start", (progId))

#define PERFORMANCE_DWNLD_ECM_END(progId)\
        PLOG_MARK("download", "dwnld-ecm-end", (progId))


#define PERFORMANCE_IMPORT_PARSE_START(progId) \
        PLOG_MARK("download", "import-parse-start", (progId))

#define PERFORMANCE_IMPORT_PARSE_ECM(progId) \
        PLOG_TRACE("download", "import-parse-ecm", (progId))


#define PERFORMANCE_IMPORT_PARSE_ECM_DONE(progId) \
        PLOG_TRACE("download", "import-parse-ecm-done", (progId))


#define PERFORMANCE_IMPORT_PARSE_VFRAME(progId) \
		PLOG_TRACE("download", "import-parse-vrame", (progId))

#define PERFORMANCE_IMPORT_PARSE_POLARITY(progId) \
        PLOG_TRACE("download", "import-parse-polarity", (progId))


#define PERFORMANCE_IMPORT_PARSE_PCR(progId)\
        PLOG_TRACE("download", "import-parse-pcr", (progId))


#define PERFORMANCE_IMPORT_PARSE_PMT(progId)\
        PLOG_TRACE("download", "import-parse-pmt", (progId))

#define PERFORMANCE_IMPORT_PARSE_END(progId)\
        PLOG_MARK("download", "import-parse-end", (progId))


#define PERFORMANCE_REPORT_POST_INFO1(progId, object_KB, num_objects) \
        PLOG_REPORT_2("download", "post-info1", (progId), "metaobj_KB=,%ld,meta_num_obj=,%ld", (object_KB), (num_objects))


#define PERFORMANC_REPORT_POST_INFO2(progId, last_kb, last_time_sec)\
        PLOG_REPORT_2("download", "post-info2", 0, "meta_last_KB=,%ld,meta_last_time_sec=,%ld", (last_kb), (last_time_sec))


#define PERFORMANCE_REPORT_POST_INFO3(progId, Num_PCRS, NUM_ECMs, NUM_POL, NUM_FRM) \
        PLOG_REPORT_4("download",   "post-info3",   (progId), "PCRs=, %ld, ECMs=, %ld, Pol=, %ld, Frames=, %ld", (Num_PCRS), (NUM_ECMs), (NUM_POL), (NUM_FRM));

#define PERFORMANCE_CONTENT_START(progId)\
        PLOG_MARK("download", "cont-start", (progId))
		

#define PERFORMANCE_DOWNLOAD_CONTENT_INFO(progId, content_download ) \
        PLOG_REPORT_1("download", "cont-info", (progId), "content=,%ld", (content_download))


#define PERFORMANCE_CONTENT_END(progId)\
        PLOG_MARK("download", "cont-end", (progId))	


#define PERFORMANCE_IMPORT_SESSION_END(progId) \
        PLOG_MARK("download", "import-session-end", (progId))


#define PERFORMANCE_PPC_MONITOR_INFO(progId, T0, Tr, Tf)\
        PLOG_MARK_3("playback", "ppc-mon-set-info", (progId), "T0_ms=,%ld,Tr_ms=,%ld,Tf_ms=,%ld", (T0), (Tr), (Tf))

/*YON Don't need if it appears with monitor info*/

#define PERFORMANCE_PPC_MONITOR_SET(progId)\
        PLOG_MARK("playback","ppc-mon-set", (progId))

#define PERFORMANCE_PPC_MONITOR_NOTIFY(progId)\
        PLOG_MARK("playback", "ppc-start-ntfy", progId)


#define PERFORANCE_PLAY_START_INFO(xconn,progId) \
        PLOG_SCENARIO_1("playback", "play-start-info", xconn, \
            "play_progId=,%ld", (progId))


#define PERFORMANCE_PLAY_START_NOTIFY(xconn) \
		PLOG_MARK("playback", "play-start-ntfy", xconn)


#define PERFORMANCE_PLAY_EOF(xconn)\
        PLOG_MARK("playback", "play-EOF", xconn)


#define PERFORMANCE_PLAY_SPEED_NOTIFY(xconn, speed) \
		PLOG_MARK_1("playback", "play-speed-notify", xconn, "speed=%ld", speed)


#define PERFORMANCE_PLAY_END_NOTIFY(xconn) \
		PLOG_MARK("playback", "play-end-notify", xconn)


#define PERFORANCE_RECORD_START_INFO(xconn, progId) \
        PLOG_SCENARIO_1("record", "record-start", xconn, "record_progId=,%ld", (progId))


#define PERFORANCE_PLAYBACK_START_INFO(xconn, progId) \
        PLOG_SCENARIO_1("playback", "playback-start", xconn, "playback_progId=,%ld", (progId))

#define PERFORMANCE_RECORD_START_NOTIFY(xconn) \
		PLOG_MARK("record", "record-start-ntfy", xconn)

	
#define PERFORMANCE_RECORD_END_NOTIFY(xconn) \
		PLOG_MARK("record", "record-end-notify", xconn)


#define PERFORMANCE_CPUMON_TRACE(idle_time) \
        PLOG_TRACE_1("cpumon",  "cpumon-trc", 0, "cpumon_idle=,%d", idle_time);


#define PERFORMANCE_XTVFSMON_OPEN(fd, filename, mode ) \
        PLOG_TRACE_2("diskmon",  "file-open", (fd), "fname=,%s, mode=, %ld", (filename),	(mode));


#define PERFORMANCE_XTVFSMON_WRITE_TRACE(fd, wait_time, access_time, bytes) \
        PLOG_TRACE_3("diskmon", "write-trc", (fd), "dskwrite_wait=,%lf,dskwrite_access=,%lf,writebytes_lo=,%ld", wait_time, access_time, bytes)

#define PERFORMANCE_XTVFSMON_CLOSE(fd) \
        PLOG_TRACE("diskmon",  "file-close", (fd))


#define PERFORMANCE_XTVFSMON_READ_TRACE(fd, wait_time, access_time, bytes) \
        PLOG_TRACE_3("diskmon", "read-trc", (fd), "dskread_wait=,%lf,dskread_access=,%lf,readbytes_lo=,%ld", wait_time, access_time, bytes)

#define PERFORMANCE_RECORD_END_INFO(xconn, size, duration) \
					  PLOG_SCENARIO_2("record", "record-end-info", (xconn), "size(KB)=, %ld, duration(sec)=, %ld", (size), (duration))
		   
#define PERFORMANCE_STREAMING_WATCHDOG(instance,  time_diff, timeout) \
					  PLOG_TRACE_2("exception", "streaming-watchdog", (instance), "time_diff=, %u, timeout=, %u", (time_diff), (timeout))


// As soon as possible after boot
#define PERFORMANCE_INITSHUT_BOOT(hardware, version) \
        PLOG_SCENARIO_2("initshut",  "version", 0, "hardware=%s, sw_version=,%s", (hardware), (version));

// when time is available
#define PERFORMANCE_TIME_AVAILABLE(UTC) \
        PLOG_SCENARIO_2("initshut",  "UTC", 0, "UTC=%d, sw_version=,%s", UTC);

// When Live viewing is possible
#define PERFORMANCE_INITSHUT_LIVE_READY( ) \
        PLOG_MARK("initshut",  "live-ready", 0);


// When PVR is ready 

#define PERFORMANCE_INITSHUT_PVR_READY( ) \
        PLOG_MARK("initshut",  "pvr-ready", 0);

// When PVR is fully shutdown
#define PERFORMANCE_INITSHUT_PVR_SHUT_DONE( ) \
        PLOG_MARK("initshut",  "pvr-shut", 0);


// When device disconnected
#define PERFORMANCE_INITSHUT_DEVICE_DISCONNECT(device) \
        PLOG_MARK_1("initshut",  "dev-disconnect", 0, "device=,%s",	(device));


// When device connected
#define PERFORMANCE_INITSHUT_DEVICE_CONNECT(device_name, vendor_id, product_id) \
        PLOG_MARK_3("initshut",  "dev-connect", 0, "device=,%s,vendor=,%d,product=,%d",(device), (vendor_id), (product_id));


//cpumon
#define PERFORMANCE_CPUMON_TRACE3(Sample_Number, user_pcnt, iowait_pcnt, system_pcnt, idle_pcnt)\
		PLOG_TRACE_4("cpumon", "cputrc3", Sample_Number, \
			"User=,%d,IO=,%d,System=,%d,Idle=,%d", \
			((int)user_pcnt)), ((int) iowait_pcnt), ((int) system_pcnt), ((int) idle_pcnt));

//cpumon
#define PERFORMANCE_CPUMON_TRACE4(Sample_Number, nice_pcnt, irq_pcnt, softirq_pcnt, time_elapsed) \
		PLOG_TRACE_4("cpumon", "cputrc4", Sample_Number, \
		   "nice=,%d,irq=,%d,swirq=,%d,elaps_time,%d", \
		    ((int) nice_pcnt), ((int) irq_pcnt), ((int) softirq_pcnt), ((int) (time_elapsed));
		    

//as close as possible to the plac where the key is detected
#define PERFORMANCE_KEY_PRESS(key) \
	PLOG_MARK("io",  "key-press", (key))

#endif /* _PERFORMANCE_H_ */
