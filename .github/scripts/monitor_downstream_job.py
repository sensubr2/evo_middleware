import os
import sys
import time
import json
import jenkins
import requests

# --- Constants ---
# How long to wait for the upstream build to appear in Jenkins
UPSTREAM_SEARCH_TIMEOUT_SECONDS = 5 * 60
# How long to wait for the downstream build to be triggered
DOWNSTREAM_SEARCH_TIMEOUT_SECONDS = 30 * 60
# How often to poll Jenkins
POLL_INTERVAL_SECONDS = 20

# --- Environment Variables ---
J_URL = os.environ["JENKINS_URL"]
J_USER = os.environ["JENKINS_USERNAME"]
J_TOKEN = os.environ["JENKINS_API_TOKEN"]
UP_JOB = os.environ["UPSTREAM_JOB_NAME"]
DOWN_JOB = os.environ["DOWNSTREAM_JOB_NAME"]
GH_TOKEN = os.environ["GITHUB_TOKEN"]
COMMIT = os.environ["COMMIT_SHA"]
REPO = os.environ["REPO_FULL_NAME"]
CHECK_NAME = os.environ["GITHUB_CHECK_NAME"]


def update_github_status(state, description, target_url=""):
    """Posts a status update to the GitHub commit."""
    print(f"Updating GitHub status to: {state} - {description}", file=sys.stderr, flush=True)
    try:
        response = requests.post(
            f"https://api.github.com/repos/{REPO}/statuses/{COMMIT}",
            headers={
                "Authorization": f"token {GH_TOKEN}",
                "Accept": "application/vnd.github.v3+json",
                "X-GitHub-Api-Version": "2022-11-28",
            },
            json={
                "state": state,
                "description": description,
                "context": CHECK_NAME,
                "target_url": target_url,
            },
            timeout=10
        )
        response.raise_for_status()
    except requests.exceptions.RequestException as e:
        print(f"Error updating GitHub status: {e}", file=sys.stderr, flush=True)


def find_upstream_build(server, job_name, commit_sha):
    """Finds the latest build of a Jenkins job for a specific git commit and returns its number and timestamp."""
    print(f"Searching for upstream build of '{job_name}' for commit {commit_sha[:12]}", file=sys.stderr, flush=True)
    timeout = time.time() + UPSTREAM_SEARCH_TIMEOUT_SECONDS
    while time.time() < timeout:
        try:
            job_info = server.get_job_info(job_name, depth=1)
            # Search from newest to oldest
            for build in sorted(job_info.get("builds", []), key=lambda b: b['number'], reverse=True):
                build_number = build["number"]
                build_info = server.get_build_info(job_name, build_number)
                params_action = next((action for action in build_info.get("actions", []) if action.get("_class") == "hudson.model.ParametersAction"), None)
                if params_action and any(p.get("name") == "GIT_COMMIT_SHA" and p.get("value") == commit_sha for p in params_action.get("parameters", [])):
                    build_timestamp = build_info.get("timestamp")
                    if not build_timestamp:
                        print(f"Warning: Found matching upstream build #{build_number} but it has no timestamp. Skipping.", file=sys.stderr, flush=True)
                        continue
                    print(f"  - Found matching upstream build: #{build_number} (Timestamp: {build_timestamp})", file=sys.stderr, flush=True)
                    print("--- Full Upstream Build Info ---", file=sys.stderr, flush=True)
                    print(json.dumps(build_info, indent=2), file=sys.stderr, flush=True)
                    return {"number": build_number, "timestamp": build_timestamp}
        except jenkins.NotFoundException:
            print(f"Upstream job '{job_name}' not found yet, polling...", file=sys.stderr, flush=True)
        except Exception as e:
            print(f"An error occurred while searching for upstream build: {e}", file=sys.stderr, flush=True)

        time.sleep(POLL_INTERVAL_SECONDS)
    raise Exception(f"Timed out searching for upstream build for commit {commit_sha}")


def find_downstream_build(server, downstream_job_name, upstream_job_name, upstream_build_info, commit_sha):
    """
    Finds a downstream build using a hybrid approach:
    1. Tries to match using the direct 'UpstreamCause' link from Jenkins.
    2. Falls back to correlating by commit SHA and start time.
    """
    upstream_build_number = upstream_build_info['number']
    upstream_start_time = upstream_build_info['timestamp']
    print(f"Waiting for downstream build of '{downstream_job_name}'...", file=sys.stderr, flush=True)
    print(f"  - Method 1: Looking for a direct trigger from '{upstream_job_name} #{upstream_build_number}'.", file=sys.stderr, flush=True)
    print(f"  - Method 2 (Fallback): Correlating by commit {commit_sha[:12]} started after timestamp {upstream_start_time}.", file=sys.stderr, flush=True)
    timeout = time.time() + DOWNSTREAM_SEARCH_TIMEOUT_SECONDS

    checked_builds = set() # To avoid re-logging the same builds

    try:
        upstream_job_path = server.get_job_info(upstream_job_name).get('fullName', upstream_job_name)
    except jenkins.NotFoundException:
        print(f"Error: Upstream job '{upstream_job_name}' not found on Jenkins.", file=sys.stderr, flush=True)
        raise

    while time.time() < timeout:
        try:
            job_info = server.get_job_info(downstream_job_name, depth=1)
            # Search from newest to oldest
            for build in sorted(job_info.get("builds", []), key=lambda b: b['number'], reverse=True):
                build_number = build["number"]
                if build_number in checked_builds:
                    continue # Don't re-process builds we've already seen

                build_info = server.get_build_info(downstream_job_name, build_number)
                checked_builds.add(build_number) # Mark as checked

                downstream_start_time = build_info.get("timestamp")

                print(f"\nInspecting downstream build #{build_number}...", file=sys.stderr, flush=True)

                # --- Method 1: Check for UpstreamCause (most reliable) ---
                cause_action = next((action for action in build_info.get("actions", []) if action.get("_class") == "hudson.model.CauseAction"), None)
                if cause_action:
                    for cause in cause_action.get("causes", []):
                        if (cause.get("_class") == "hudson.model.Cause$UpstreamCause" and
                            cause.get("upstreamProject") == upstream_job_path and
                            cause.get("upstreamBuild") == upstream_build_number):
                            print(f"✅ Found downstream build #{build_number} via direct UpstreamCause link.", file=sys.stderr, flush=True)
                            print("--- Full Downstream Build Info (at time of discovery) ---", file=sys.stderr, flush=True)
                            print(json.dumps(build_info, indent=2), file=sys.stderr, flush=True)
                            return build_number

                # --- Method 2: Fallback to timestamp and commit SHA correlation ---
                if not downstream_start_time:
                    print(f"  - Skipping build #{build_number}: No timestamp found for correlation.", file=sys.stderr, flush=True)
                    continue

                if downstream_start_time < upstream_start_time:
                    print(f"  - Skipping build #{build_number}: Started too early ({downstream_start_time}) for correlation.", file=sys.stderr, flush=True)
                    break # Stop checking older builds for this poll cycle

                params_action = next((action for action in build_info.get("actions", []) if action.get("_class") == "hudson.model.ParametersAction"), None)
                if not params_action:
                    print(f"  - Skipping build #{build_number}: No parameters found for correlation.", file=sys.stderr, flush=True)
                    continue

                build_commit_sha = next((p.get("value") for p in params_action.get("parameters", []) if p.get("name") == "GIT_COMMIT_SHA"), None)
                if not build_commit_sha:
                    print(f"  - Skipping build #{build_number}: Parameter 'GIT_COMMIT_SHA' not found for correlation.", file=sys.stderr, flush=True)
                    continue

                if build_commit_sha == commit_sha:
                    print(f"✅ Found downstream build #{build_number} by correlating commit SHA and timestamp.", file=sys.stderr, flush=True)
                    print("--- Full Downstream Build Info (at time of discovery) ---", file=sys.stderr, flush=True)
                    print(json.dumps(build_info, indent=2), file=sys.stderr, flush=True)
                    return build_number
                else:
                    print(f"  - Skipping build #{build_number}: Commit SHA does not match for correlation. Expected '{commit_sha[:12]}', found '{str(build_commit_sha)[:12]}'.", file=sys.stderr, flush=True)
        except jenkins.NotFoundException:
            print(f"Downstream job '{downstream_job_name}' not found yet, polling...", file=sys.stderr, flush=True)
        except Exception as e:
            print(f"An error occurred while searching for downstream build: {e}", file=sys.stderr, flush=True)

        time.sleep(POLL_INTERVAL_SECONDS)

    raise Exception(f"Timed out waiting for downstream build for commit {commit_sha}")


def main():
    """Main execution logic."""
    try:
        update_github_status("pending", "Connecting to Jenkins...")
        server = jenkins.Jenkins(J_URL, username=J_USER, password=J_TOKEN, timeout=30)
        
        # 1. Find upstream build info (number and timestamp)
        upstream_build_info = find_upstream_build(server, UP_JOB, COMMIT)
        # 2. Find downstream build using the new correlation method
        downstream_build_number = find_downstream_build(server, DOWN_JOB, UP_JOB, upstream_build_info, COMMIT)

        build_url = server.get_build_info(DOWN_JOB, downstream_build_number)["url"]
        update_github_status("pending", f"Downstream job #{downstream_build_number} is running...", build_url)

        while server.get_build_info(DOWN_JOB, downstream_build_number)["building"]:
            print(f"Downstream build #{downstream_build_number} is still running...", file=sys.stderr, flush=True)
            time.sleep(30)

        final_build_info = server.get_build_info(DOWN_JOB, downstream_build_number)
        print("--- Final Downstream Build Info ---", file=sys.stderr, flush=True)
        print(json.dumps(final_build_info, indent=2), file=sys.stderr, flush=True)
        final_result = final_build_info.get("result", "UNKNOWN")
        print(f"Downstream build finished with result: {final_result}", file=sys.stderr, flush=True)

        # Determine GitHub status, but allow UNSTABLE to proceed
        if final_result == "SUCCESS":
            final_state = "success"
        else:  # UNSTABLE, FAILURE, ABORTED, etc.
            final_state = "failure"

        update_github_status(final_state, f"Downstream job finished: {final_result}", build_url)

        # Exit with error only for hard failures, not for UNSTABLE
        if final_result not in ["SUCCESS", "UNSTABLE"]:
            sys.exit(1)

        # On SUCCESS or UNSTABLE, print the build number and result to stdout for the workflow to capture.
        print(f"BUILD_NUMBER={downstream_build_number}")
        print(f"BUILD_RESULT={final_result}")

    except Exception as e:
        print(f"\nAn error occurred in the main execution block: {e}", file=sys.stderr, flush=True)
        update_github_status("error", str(e)[:140])
        sys.exit(1)


if __name__ == "__main__":

    main()
