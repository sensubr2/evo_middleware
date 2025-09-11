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
# Setup (exactly matching Jenkins)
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

# Target mapping exactly like Jenkins
declare -A target_map
target_map=(
  [tszskm4_v]="TATAPLAY-VSTBZAP-01|mor_ST_TSkyHDZapper"
  [tszskm1_v]="TATAPLAY-VSTBZAP-01|mor_ST_TSkyHDZapper"
  [tszskm3_v]="TATAPLAY-VSTBZAP-01|mor_ST_TSkyHDZapper"
  [tszthm1_v]="TATAPLAY-VSTBZAP-01|mor_ST_TSkyHDZapper"
  [tszhub1_v]="TATAPLAY-VSTBZAP-01|mor_ST_TSkyHDZapper"
  [tszhub2_v]="TATAPLAY-VSTBZAP-01|mor_ST_TSkyHDZapper"
  [tszhb1_v]="TATAPLAY-VSTBZAP-01|mor_ST_TSkyHDZapper"
  [tszths1_v]="TATAPLAY-VSTBZAP-01|mor_ST_TSkyHDZapper"
  [tszths3_v]="TATAPLAY-VSTBZAP-01|mor_ST_TSkyHDZapper"
  [tszsz1_v]="TATAPLAY-VSTBZAP-01|mor_droid_TSkyHDZapper"
  [tszkb1_v]="TATAPLAY-VSTBZAP-01|mor_droid_TSkyHDZapper"
  [aszpb1_v]="TATAPLAY-VSTBZAP-01|mor_ST_AJS"
  [asztb1_v]="TATAPLAY-VSTBZAP-01|mor_ST_AJS"
  [asptb2_v]="TATAPLAY-VSTBZAP-01|mor_ST_AJS"
  [asptb3_v]="TATAPLAY-VSTBZAP-01|mor_ST_AJS"
  [asphb1_v]="TATAPLAY-VSTBZAP-01|mor_ST_AJS"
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
# Use JOB_BASE_NAME like Jenkins, fallback to generic name
JOB_DIR_NAME="${JOB_BASE_NAME:-L3Test_Evo_Bein_vSTB_ZapHD_Pace}"
build_path="../PIPELINE_JOBS/$JOB_DIR_NAME/$BUILD_NUMBER/"
mkdir -p "$build_path"
image_path="../PIPELINE_JOBS/$JOB_DIR_NAME/$BUILD_NUMBER/NDS"  
mkdir -p "$image_path"

echo "==> Step 3: Extracting artifact"
tar -xf "$ARTIFACT_PATH" -C "$image_path" ./bin ./config ./lib ./libs
echo "Extraction complete"

echo "==> Step 4: Processing target configuration"
# Extract project name from job name exactly like Jenkins
if [ -n "${JOB_BASE_NAME:-}" ]; then
    project_name=$(echo "$JOB_BASE_NAME" | cut -d'_' -f3)
else
    # Fallback: determine from target prefix
    if [[ "$TARGET" == tsz* ]]; then
        project_name="Tataplay"
    else
        project_name="Bein"  
    fi
fi
echo "Project: $project_name"

IFS='|' read -r profile_file bin_file <<< "${target_map[$TARGET]}"
echo "PROFILE File: $profile_file BIN: $bin_file"

echo "==> Step 5: Adding stream file configuration"
echo "STREAM_FILE=/media/streams/$TARGET/$BUILD_NUMBER/DroidStreamFile.xml" >> "$image_path/bin/DroidRunTimeConfig.ini"

echo "==> Step 6: Cleaning old builds on remote"
sshpass -p "$PASS" ssh -o StrictHostKeyChecking=no root@$HOST <<EOF
cd /data/streams/$TARGET || exit
ls -1d [0-9]* 2>/dev/null | sort -nr | tail -n +3 | xargs -r rm -rf
EOF

echo "==> Step 7: Copying files to remote"
sshpass -p "$PASS" ssh -o StrictHostKeyChecking=no root@$HOST "mkdir -p /data/streams/$TARGET/$BUILD_NUMBER/"
sshpass -p "$PASS" scp -r "$image_path" root@$HOST:/data/streams/$TARGET/$BUILD_NUMBER/
sshpass -p "$PASS" scp "$image_path/config/$profile_file" root@$HOST:/data/streams/$TARGET/$BUILD_NUMBER/VIASAT_PACE_HDZapper_B7358_P0.5.xml 2>/dev/null || echo "Profile copy warning (expected)"

echo "Files copied successfully"

echo "==> Step 8: Starting vSTB instance"
port_suffix="${SELECTED_PORT: -2}"
vstb_name="IN-VSTB-VS33-${port_suffix}"
echo "vSTB to use: $vstb_name"

echo "Powering on $vstb_name..."
sshpass -p "$PASS" ssh -o StrictHostKeyChecking=no root@$HOST "/opt/ci2/base/worker/bin/ci-vstb-kvm-service stop $vstb_name" 2>/dev/null || true
sshpass -p "$PASS" ssh -o StrictHostKeyChecking=no root@$HOST "nohup /opt/ci2/base/worker/bin/ci-vstb-kvm-service start $vstb_name > /tmp/${vstb_name}_start.log 2>&1 &" 2>/dev/null

sleep 10

echo "==> Step 9: Running tests via telnet (Jenkins exact pattern)"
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
            timeout { send_user "Timeout while mounting NFS share\n"; exit 1 }
        }
      
        send "export VSTB_CORE_DISABLE_AUDIO_OUTPUT=1\r"
        expect "#"

        send "export PROFILE=\"$profile_file\"\r"
        expect "#"

        if { \$project_name == "Bein" } {
            send "export STREAM_NETWORK=\"L3_EVO_STREAMS/Bein\"\r"
            expect "#"
        } elseif { \$project_name == "Tataplay" } {
            send "export STREAM_NETWORK=\"L3_EVO_STREAMS/Tataplay\"\r"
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

        send "cp -rf /media/streams/$TARGET/$BUILD_NUMBER/NDS/* /NDS/.\r"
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
    FILE_SIZE=$(sshpass -p "$PASS" ssh "root@$HOST" "stat -c%s /data/streams/$TARGET/$BUILD_NUMBER/DroidStreamFile.xml 2>/dev/null || echo 0")

    if [[ "$FILE_SIZE" -gt 0 ]]; then
        echo "Test outputs are getting written on file"
        if sshpass -p "$PASS" ssh "root@$HOST" "tail -n 50 /data/streams/$TARGET/$BUILD_NUMBER/DroidStreamFile.xml | grep -q '</TestSummary>'" 2>/dev/null; then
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
if sshpass -p "$PASS" scp "root@$HOST:/data/streams/$TARGET/$BUILD_NUMBER/DroidStreamFile.xml" test-results/ 2>/dev/null; then
    echo "Test results copied successfully"
else
    echo "::warning::Could not copy test results"
fi

echo "==> vSTB Test Script Completed Successfully"
