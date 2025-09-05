#!/bin/bash

echo "==> vSTB Test Script Started"

# =========================================================
# Argument Parsing
# =========================================================
while [ $# -gt 0 ]; do
  case "$1" in
    --target) TARGET="$2"; shift 2;;
    --artifact-path) ARTIFACT_PATH="$2"; shift 2;;
    --host) HOST="$2"; shift 2;;
    --password) PASS="$2"; shift 2;;
    *) echo "Warning: Ignoring unknown parameter $1"; shift 1;;
  esac
done

if [ -z "$TARGET" ] || [ -z "$ARTIFACT_PATH" ] || [ -z "$HOST" ] || [ -z "$PASS" ]; then
    echo "::error::Required parameters missing"
    exit 1
fi

# =========================================================
# Setup
# =========================================================
BUILD_NUMBER=${GITHUB_RUN_ID}
SELECTED_PORT=""
LOCK_BASE="/tmp/vstb_locks"
START_PORT=11001
END_PORT=11016
MAX_WAIT=1200
SLEEP_INTERVAL=60
elapsed=0

echo "    Target: $TARGET"
echo "    Build Number: $BUILD_NUMBER"

# Jenkins target mapping - profile file names corrected
declare -A target_map
target_map=(
  [asphb1_v]="FOSP_Tsky_PACE_BCM97356_FOS28.1.1_P0.0.xml|TATAPLAY-VSTBZAP-01|mor_ST_AJS"
  [asptb2_v]="FOSP_Tsky_PACE_BCM97356_FOS28.1.1_P0.0.xml|TATAPLAY-VSTBZAP-01|mor_ST_AJS"
  [asptb3_v]="FOSP_Tsky_PACE_BCM97356_FOS28.1.1_P0.0.xml|TATAPLAY-VSTBZAP-01|mor_ST_AJS"
  [aszpb1_v]="FOSP_Tsky_PACE_BCM97356_FOS28.1.1_P0.0.xml|TATAPLAY-VSTBZAP-01|mor_ST_AJS"
  [asztb1_v]="FOSP_Tsky_PACE_BCM97356_FOS28.1.1_P0.0.xml|TATAPLAY-VSTBZAP-01|mor_ST_AJS"
  [tszhb1_v]="FOSP_Tsky_PACE_BCM97356_FOS28.1.1_P0.0.xml|TATAPLAY-VSTBZAP-01|mor_ST_TSkyHDZapper"
  [tszhub1_v]="FOSP_Tsky_PACE_BCM97356_FOS28.1.1_P0.0.xml|TATAPLAY-VSTBZAP-01|mor_ST_TSkyHDZapper"
  [tszhub2_v]="FOSP_Tsky_PACE_BCM97356_FOS28.1.1_P0.0.xml|TATAPLAY-VSTBZAP-01|mor_ST_TSkyHDZapper"
  [tszkb1_v]="FOSP_Tsky_PACE_BCM97356_FOS28.1.1_P0.0.xml|TATAPLAY-VSTBZAP-01|mor_droid_TSkyHDZapper"
  [tszskm1_v]="FOSP_Tsky_PACE_BCM97356_FOS28.1.1_P0.0.xml|TATAPLAY-VSTBZAP-01|mor_ST_TSkyHDZapper"
  [tszskm3_v]="FOSP_Tsky_PACE_BCM97356_FOS28.1.1_P0.0.xml|TATAPLAY-VSTBZAP-01|mor_ST_TSkyHDZapper"
  [tszskm4_v]="FOSP_Tsky_PACE_BCM97356_FOS28.1.1_P0.0.xml|TATAPLAY-VSTBZAP-01|mor_ST_TSkyHDZapper"
  [tszsz1_v]="FOSP_Tsky_PACE_BCM97356_FOS28.1.1_P0.0.xml|TATAPLAY-VSTBZAP-01|mor_droid_TSkyHDZapper"
  [tszthm1_v]="FOSP_Tsky_PACE_BCM97356_FOS28.1.1_P0.0.xml|TATAPLAY-VSTBZAP-01|mor_ST_TSkyHDZapper"
  [tszths1_v]="FOSP_Tsky_PACE_BCM97356_FOS28.1.1_P0.0.xml|TATAPLAY-VSTBZAP-01|mor_ST_TSkyHDZapper"
  [tszths3_v]="FOSP_Tsky_PACE_BCM97356_FOS28.1.1_P0.0.xml|TATAPLAY-VSTBZAP-01|mor_ST_TSkyHDZapper"
)

# Cleanup function
cleanup() {
  echo "==> Cleanup function called"
  if [ -n "$SELECTED_PORT" ]; then
    port_suffix="${SELECTED_PORT: -2}"
    vstb_name="IN-VSTB-VS33-${port_suffix}"
    echo "Power OFF vSTB and release vSTB lock"
    sshpass -p "$PASS" ssh -o StrictHostKeyChecking=no root@$HOST "/opt/ci2/base/worker/bin/ci-vstb-kvm-service stop $vstb_name" 2>/dev/null || true
    sshpass -p "$PASS" ssh -o StrictHostKeyChecking=no root@$HOST "rm -f $LOCK_BASE/vstb_${SELECTED_PORT}.lock" 2>/dev/null || true
  fi
}
trap cleanup EXIT INT TERM

echo "==> Step 1: Finding available port"
sshpass -p "$PASS" ssh -o StrictHostKeyChecking=no root@$HOST "mkdir -p $LOCK_BASE"

for PORT in $(seq $START_PORT $END_PORT); do
  LOCK_FILE="$LOCK_BASE/vstb_${PORT}.lock"

  if sshpass -p "$PASS" ssh -o StrictHostKeyChecking=no root@$HOST "if [ ! -f $LOCK_FILE ]; then echo \$\$ > $LOCK_FILE && exit 0; else exit 1; fi" 2>/dev/null; then
    if ! sshpass -p "$PASS" ssh -o StrictHostKeyChecking=no root@$HOST "sudo lsof -iTCP:$PORT -sTCP:ESTABLISHED -nP" >/dev/null 2>&1; then
      echo "Port $PORT is free and locked"
      SELECTED_PORT=$PORT
      break
    else
      sshpass -p "$PASS" ssh -o StrictHostKeyChecking=no root@$HOST "rm -f $LOCK_FILE" 2>/dev/null || true
    fi
  fi
done

if [ -z "$SELECTED_PORT" ]; then
  echo "::error::No free port found"
  exit 1
fi

echo "Selected port: $SELECTED_PORT"

echo "==> Step 2: Setting up directories"
build_path="../PIPELINE_JOBS/L3Test_Evo_Bein_vSTB_ZapHD_Pace/$BUILD_NUMBER/"
mkdir -p "$build_path"
image_path="../PIPELINE_JOBS/L3Test_Evo_Bein_vSTB_ZapHD_Pace/$BUILD_NUMBER/NDS"  
mkdir -p "$image_path"

echo "==> Step 3: Extracting artifact"
tar -xf "$ARTIFACT_PATH" -C "$image_path" ./bin ./config ./lib ./libs
echo "Extraction complete"

echo "==> Step 4: Processing target configuration"
project_name=$(echo "L3Test_Evo_Bein_vSTB_ZapHD_Pace" | cut -d'_' -f3)
echo "Project: $project_name"
target=$TARGET

# Updated to handle 3-part mapping: config_file|profile_name|binary
IFS='|' read -r config_file profile_name bin_file <<< "${target_map[$target]}"
echo "Config file: $config_file, Profile: $profile_name, Binary: $bin_file"

echo "==> Step 5: Adding stream file configuration"
echo "STREAM_FILE=/media/streams/$target/$BUILD_NUMBER/DroidStreamFile.xml" >> "$image_path/bin/DroidRunTimeConfig.ini"

echo "==> Step 6: Cleaning old builds on remote"
sshpass -p "$PASS" ssh -o StrictHostKeyChecking=no root@$HOST <<EOF
cd /data/streams/$target || exit
ls -1d [0-9]* 2>/dev/null | sort -nr | tail -n +3 | xargs -r rm -rf
EOF

echo "==> Step 7: Copying files to remote"
sshpass -p "$PASS" ssh -o StrictHostKeyChecking=no root@$HOST "mkdir -p /data/streams/$target/$BUILD_NUMBER/"
sshpass -p "$PASS" scp -r "$image_path" root@$HOST:/data/streams/$target/$BUILD_NUMBER/
sshpass -p "$PASS" scp "$image_path/config/$config_file" root@$HOST:/data/streams/$target/$BUILD_NUMBER/VIASAT_PACE_HDZapper_B7358_P0.5.xml 2>/dev/null || echo "Profile copy warning (expected)"

echo "Files copied successfully"

echo "==> Step 8: Starting vSTB instance"
port_suffix="${SELECTED_PORT: -2}"
vstb_name="IN-VSTB-VS33-${port_suffix}"
echo "vSTB to use: $vstb_name"

echo "Powering on $vstb_name..."
sshpass -p "$PASS" ssh -o StrictHostKeyChecking=no root@$HOST "/opt/ci2/base/worker/bin/ci-vstb-kvm-service stop $vstb_name" 2>/dev/null || true
sshpass -p "$PASS" ssh -o StrictHostKeyChecking=no root@$HOST "nohup /opt/ci2/base/worker/bin/ci-vstb-kvm-service start $vstb_name > /tmp/${vstb_name}_start.log 2>&1 &" 2>/dev/null

sleep 10

echo "==> Step 9: Running tests via telnet"
expect <<EOF
set timeout 1200
set project_name "$project_name"
log_user 1

spawn telnet $HOST $SELECTED_PORT
sleep 5
send "root\r"

expect {
    "#" {
        puts "Logged in to VSTB via telnet. Sending commands..."
        
        send "mount dc-euk-ucs33.cibgl.synamedialabs.com:/data/streams /media/streams\r"
        expect {
            "#" { send_user "Mount successful\n" }
            timeout { send_user "Mount timeout\n"; exit 1 }
        }
      
        send "export VSTB_CORE_DISABLE_AUDIO_OUTPUT=1\r"
        expect "#"

        send "export PROFILE=\"$profile_name\"\r"
        expect "#"

        if { "$project_name" eq "Bein" } {
            send "export STREAM_NETWORK=\"L3_EVO_STREAMS/Bein\"\r"
            expect "#"
        } else {
            send "export STREAM_NETWORK=\"L3_EVO_STREAMS\"\r"
            expect "#"
        }

        send "/etc/init.d/S90vstbdrivers restart\r"
        expect "#"
        send "mkdir -p /fifo\r"
        expect "#"
        send "chmod 777 /fifo\r"
        expect "#"
        send "ulimit -c unlimited\r"
        expect "#"
        send "cp -rf /media/streams/$target/$BUILD_NUMBER/NDS/* /NDS/.\r"
        send "sync\r"
        send "sleep 10\r"
        expect "#"
        send "chmod -R 777 /NDS/\r"
        expect "#"
        send "cd /NDS/bin\r"
        expect "#"
        send "export PATH=\\\$PATH:/NDS/bin\r"
        expect "#"
        send "sh -c 'nohup /NDS/bin/$bin_file > /tmp/file.out 2>&1 &' \r"
        expect "#"
        send "sleep 120\r"
        expect "#"
        send "quit\r"
    }
    timeout {
        send "\035"
        expect "telnet>"
        send "quit\r"
        exit 1
    }
}
EOF

echo "==> Step 10: Waiting for test results"
while true; do
    FILE_SIZE=$(sshpass -p "$PASS" ssh "root@$HOST" "stat -c%s /data/streams/$target/$BUILD_NUMBER/DroidStreamFile.xml 2>/dev/null || echo 0")

    if [[ "$FILE_SIZE" -gt 0 ]]; then
        echo "Test outputs are getting written on file"
        if sshpass -p "$PASS" ssh "root@$HOST" "tail -n 50 /data/streams/$target/$BUILD_NUMBER/DroidStreamFile.xml | grep -q '</TestSummary>'" 2>/dev/null; then
           echo "File appears to be complete"
           break
        fi
    else
        echo "Waiting for file to appear or have size > 0..."
    fi

    if [ "$elapsed" -ge "$MAX_WAIT" ]; then
        echo "::warning::Timeout waiting for test results"
        break
    fi

    sleep $SLEEP_INTERVAL
    elapsed=$((elapsed + SLEEP_INTERVAL))
done

echo "==> Step 11: Copying results"
mkdir -p test-results
if sshpass -p "$PASS" scp "root@$HOST:/data/streams/$target/$BUILD_NUMBER/DroidStreamFile.xml" test-results/ 2>/dev/null; then
    echo "Test results copied successfully"
else
    echo "::warning::Could not copy test results"
fi

echo "==> vSTB Test Script Completed Successfully"
