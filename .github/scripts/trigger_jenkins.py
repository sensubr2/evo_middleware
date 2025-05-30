# .github/scripts/trigger_jenkins.py
import os
import sys
import time
import jenkins
import requests

# --- Configuration from Environment Variables ---
JENKINS_URL = os.environ.get("JENKINS_URL")
JENKINS_USERNAME = os.environ.get("JENKINS_USERNAME")
JENKINS_API_TOKEN = os.environ.get("JENKINS_API_TOKEN")
JENKINS_JOB_NAME = os.environ.get("JENKINS_JOB_NAME")
GITHUB_TOKEN = os.environ.get("GITHUB_TOKEN")
COMMIT_SHA = os.environ.get("COMMIT_SHA")
REPO_FULL_NAME = os.environ.get("REPO_FULL_NAME") # e.g., "owner/repo"
BRANCH_NAME = os.environ.get("GITHUB_REF_NAME", "unknown_branch") # Get branch name

# --- Constants ---
MAX_QUEUE_WAIT_SECONDS = 300  # 5 minutes
MAX_BUILD_WAIT_SECONDS = 3600 # 1 hour
POLL_INTERVAL_SECONDS = 20

# --- Helper Function to Update GitHub Commit Status ---
def update_github_commit_status(state, description, target_url):
    """
    Updates the commit status on GitHub.
    States can be: "error", "failure", "pending", "success".
    """
    if not GITHUB_TOKEN:
        print("Warning: GITHUB_TOKEN not set. Cannot update commit status.")
        return

    api_url = f"https://api.github.com/repos/{REPO_FULL_NAME}/statuses/{COMMIT_SHA}"
    headers = {
        "Authorization": f"token {GITHUB_TOKEN}",
        "Accept": "application/vnd.github.v3+json",
    }
    payload = {
        "state": state,
        "target_url": target_url,
        "description": description[:140], # GitHub description limit
        "context": "Jenkins CI"
    }
    try:
        response = requests.post(api_url, json=payload, headers=headers)
        response.raise_for_status()
        print(f"Successfully updated GitHub commit status to '{state}': {description}")
    except requests.exceptions.RequestException as e:
        print(f"Error updating GitHub commit status: {e}")
        if hasattr(e, 'response') and e.response is not None:
            print(f"Response content: {e.response.text}")

# --- Main Jenkins Interaction Logic ---
def main():
    required_vars = {
        "JENKINS_URL": JENKINS_URL,
        "JENKINS_USERNAME": JENKINS_USERNAME,
        "JENKINS_API_TOKEN": JENKINS_API_TOKEN,
        "JENKINS_JOB_NAME": JENKINS_JOB_NAME,
        "COMMIT_SHA": COMMIT_SHA,
        "REPO_FULL_NAME": REPO_FULL_NAME
    }
    missing_vars = [k for k, v in required_vars.items() if not v]
    if missing_vars:
        print(f"Error: Missing required environment variables: {', '.join(missing_vars)}")
        sys.exit(1)

    jenkins_build_url = JENKINS_URL # Default target URL

    try:
        print(f"Attempting to connect to Jenkins at {JENKINS_URL} as {JENKINS_USERNAME}")
        server = jenkins.Jenkins(JENKINS_URL, username=JENKINS_USERNAME, password=JENKINS_API_TOKEN, timeout=30)
        user = server.get_whoami()
        
        print(f"Successfully connected to Jenkins as {user.get('fullName', JENKINS_USERNAME)}")
        update_github_commit_status("pending", "Jenkins build triggered.", jenkins_build_url)

        print(f"Triggering Jenkins job: {JENKINS_JOB_NAME} for commit: {COMMIT_SHA} on branch: {BRANCH_NAME}")
        build_params = {'GIT_COMMIT_SHA': COMMIT_SHA, 'BRANCH_NAME': BRANCH_NAME}
        
        if JENKINS_JOB_NAME == "IVP_DTH_Client_SandBox":
            print(f"Triggering job '{JENKINS_JOB_NAME}' without specific parameters.")
            queue_item_number = server.build_job(JENKINS_JOB_NAME)
        else:
            print(f"Triggering job '{JENKINS_JOB_NAME}' with parameters: {build_params}")
            queue_item_number = server.build_job(JENKINS_JOB_NAME, parameters=build_params)

        build_number = None
        print("Waiting for the build to start...")
        queue_wait_start_time = time.time()
        while time.time() - queue_wait_start_time < MAX_QUEUE_WAIT_SECONDS:
            try:
                queue_item_info = server.get_queue_item(queue_item_number)
                if queue_item_info.get('executable') and queue_item_info['executable'].get('number'):
                    build_number = queue_item_info['executable']['number']
                    jenkins_build_url = queue_item_info['executable']['url']
                    print(f"Build started! Build Number: {build_number}, URL: {jenkins_build_url}")
                    break
                elif queue_item_info.get('cancelled'):
                    print("Build was cancelled in the Jenkins queue.")
                    update_github_commit_status("error", "Jenkins build cancelled in queue.", jenkins_build_url)
                    sys.exit(1)
            except jenkins.JenkinsException as e:
                print(f"Warning: Error checking queue item (will retry): {e}")
            time.sleep(POLL_INTERVAL_SECONDS)
        else:
            print(f"Timeout: Build did not start within {MAX_QUEUE_WAIT_SECONDS} seconds.")
            update_github_commit_status("error", "Jenkins build did not start (timeout).", jenkins_build_url)
            sys.exit(1)

        if not build_number:
            print("Error: Could not retrieve build number after job was queued.")
            update_github_commit_status("error", "Failed to get Jenkins build number.", jenkins_build_url)
            sys.exit(1)
        
        update_github_commit_status("pending", f"Jenkins build #{build_number} in progress.", jenkins_build_url)

        print(f"Polling Jenkins build #{build_number} for completion...")
        build_completion_start_time = time.time()
        while time.time() - build_completion_start_time < MAX_BUILD_WAIT_SECONDS:
            try:
                build_info = server.get_build_info(JENKINS_JOB_NAME, build_number)
                if not build_info['building']:
                    result = build_info.get('result', 'UNKNOWN').upper()
                    print(f"Build #{build_number} completed with result: {result}")
                    if result == "SUCCESS":
                        update_github_commit_status("success", f"Jenkins build #{build_number} succeeded.", jenkins_build_url)
                        sys.exit(0)
                    else: # FAILURE, ABORTED, UNSTABLE, etc.
                        update_github_commit_status("failure", f"Jenkins build #{build_number} {result.lower()}.", jenkins_build_url)
                        sys.exit(1)
            except jenkins.NotFoundException:
                print(f"Error: Build #{build_number} not found on Jenkins. It might have been deleted.")
                update_github_commit_status("error", f"Jenkins build #{build_number} not found.", jenkins_build_url)
                sys.exit(1)
            except Exception as e:
                print(f"Warning: Error polling build status (will retry): {e}")
            time.sleep(POLL_INTERVAL_SECONDS)
        else:
            print(f"Timeout: Jenkins build #{build_number} did not complete within {MAX_BUILD_WAIT_SECONDS} seconds.")
            update_github_commit_status("error", f"Jenkins build #{build_number} timed out.", jenkins_build_url)
            sys.exit(1)

    except jenkins.JenkinsException as e:
        print(f"Jenkins API Error: {e}")
        update_github_commit_status("error", f"Jenkins API error: {str(e)[:100]}...", jenkins_build_url)
        sys.exit(1)
    except requests.exceptions.RequestException as e:
        print(f"Network Error (Jenkins or GitHub): {e}")
        # Cannot reliably update GitHub status if network is down for GitHub API
        sys.exit(1)
    except Exception as e:
        print(f"An unexpected error occurred: {e}")
        update_github_commit_status("error", f"Script error: {str(e)[:100]}...", jenkins_build_url)
        sys.exit(1)

if __name__ == "__main__":
    main()
