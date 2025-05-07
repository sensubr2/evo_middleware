package main

import (
	"encoding/json"
	"fmt"
	"os"
)

type Emm struct {
	TTL                          int `json:"TimeToLive"`
	LoggingEnabled               int `json:"LoggingEnabled"`
	PeriodicLogPushEnabled       int `json:"PeriodicLogPushEnabled"`
	PeriodicLogPushInterval      int `json:"PeriodicLogPushInterval"`
	PersistenceEnabled           int `json:"PersistenceEnabled"`
	CrashReportEnabled           int `json:"CrashReportEnabled"`
	HangReportEnabled            int `json:"HangReportEnabled"`
	ScenarioReportEnabled        int `json:"ScenarioReportEnabled"`
	ScenarioFlags                int `json:"ScenarioFlags"`
	AutoFailureDetectionInterval int `json:"AutoFailureDetectionInterval"`
}

func main() {

	if len(os.Args) != 2 {
		fmt.Println("emmg version 0.1")
		fmt.Println("invalid args\nUsage: emmg FILE.json\n")
		os.Exit(1)
	}
	src := os.Args[1]

	filedata, err := os.ReadFile(src)
	if err != nil {
		fmt.Println("Error reading file", err)
		os.Exit(1)
	}

	emm := Emm{}

	if err = json.Unmarshal(filedata, &emm); err != nil {
		fmt.Println("Error parsing json", err)
		os.Exit(1)
	}

	// emm sample
	// ==========
	// D202409233EFFFFFFFFFFFFC01702FFFFFFFF010100000384010101010000000000000064

	// emm format
	// ==========
	// D20240923 constant
	// 3E length of remaning payload in nibbles
	// FFFFFFFFFFFF constant
	// C0 Action type
	// 17 length of payload in bytes
	// 02 emm type (01 => SendLog, 02 => LogControlConfig)
	// FFFFFFFF TTL sec
	// 01 LoggingEnabled
	// 01 PeriodicLogPushEnabled
	// 00000384 PeriodicLogPushInterval
	// 01 PersistenceEnabled
	// 01 CrashReportingEnabled
	// 01 HangReportingEnabled
	// 01 ScenarioFlags
	// 00000000 ScenarioFlags
	// 00000064 AutoFailureDetectionInterval

	cmd := "02" +
		fmt.Sprintf("%08X", emm.TTL) +
		fmt.Sprintf("%02X", emm.LoggingEnabled) +
		fmt.Sprintf("%02X", emm.PeriodicLogPushEnabled) +
		fmt.Sprintf("%08X", emm.PeriodicLogPushInterval) +
		fmt.Sprintf("%02X", emm.PersistenceEnabled) +
		fmt.Sprintf("%02X", emm.CrashReportEnabled) +
		fmt.Sprintf("%02X", emm.HangReportEnabled) +
		fmt.Sprintf("%02X", emm.ScenarioReportEnabled) +
		fmt.Sprintf("%08X", emm.ScenarioFlags) +
		fmt.Sprintf("%08X", emm.AutoFailureDetectionInterval)

	for len(cmd) > 2 && cmd[len(cmd)-2:] == "00" {
		cmd = cmd[:len(cmd)-2]
	}

	data := "FFFFFFFFFFFF" + "C0" + fmt.Sprintf("%02X", len(cmd)/2) + cmd

	data = "D20240923" + fmt.Sprintf("%02X", len(data)) + data

	fmt.Println(data)
}
