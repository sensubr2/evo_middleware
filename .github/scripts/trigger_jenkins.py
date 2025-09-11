# .github/scripts/trigger_jenkins.py
import os
import sys
import time
import json
import jenkins
import requests

# --- Configuration from Environment Variables ---
JENKINS_URL = os.environ.get("JENKINS_URL")
JENKINS_USERNAME = os.environ.get("JENKINS_USERNAME")
JENKINS_API_TOKEN = os.environ.get("JENKINS_API_TOKEN")
JENKINS_JOB_NAME = os.environ.get("JENKINS_JOB_NAME")
GITHUB_TOKEN = os.environ.get("GITHUB_TOKEN")
COMMIT_SHA = os.environ.get("COMMIT_SHA")
GITHUB_REPOSITORY = os.environ.get("REPO_FULL_NAME") # e.g., "owner/repo"
BRANCH_NAME = os.environ.get("GITHUB_REF_NAME", "unknown_branch") # Get branch name
PR_NUMBER = os.environ.get("PR_NUMBER") # Get PR number
GITHUB_CHECK_NAME = os.environ.get("GITHUB_CHECK_NAME", f"Jenkins {JENKINS_JOB_NAME or 'Job'}") # e.g., "L1 - Build"

# --- Constants ---
MAX_QUEUE_WAIT_SECONDS = 1800  # 30 minutes (Considering the CI nodes added to the queue can take time)
MAX_BUILD_WAIT_SECONDS = 5400 # 1 hour 30 mins (to adapt EVo-c builds)
POLL_INTERVAL_SECONDS = 20
MAX_TRIGGER_ATTEMPTS = 3 # 1 initial trigger + 2 retries

# --- Globals for Check Run ---
CHECK_RUN_ID = None

# --- Helper Function to Format GitHub Check Output ---
def format_github_check_output(job_display_name, build_url, status_keyword, error_details=None, logs_snippet=None): # logs_snippet kept for signature consistency, but not used
    """
    Formats the summary for the GitHub Check Run.
    status_keyword: "success", "failure", "pending", "in_progress", "cancelled", "error", "timed_out"
    """
    summary_parts = []
    status_upper = status_keyword.upper()
    
    icon = ""
    if status_keyword == 'failure': icon = "🚨 "
    elif status_keyword == 'success': icon = "✅ "
    elif status_keyword in ['pending', 'in_progress']: icon = "⏳ "
    elif status_keyword in ['cancelled', 'error', 'timed_out']: icon = "⚠️ "

    title = f"## {icon}{job_display_name}: {status_upper}"
    summary_parts.append(title)

    if build_url:
        link_text = "View Jenkins Build"
        try:
            # Attempt to extract build number for a cleaner link text
            path_parts = [part for part in build_url.strip('/').split('/') if part]
            if len(path_parts) >= 1 and path_parts[-1].isdigit():
                link_text = f"Build #{path_parts[-1]}"
            elif len(path_parts) >= 1: # Fallback if last part is not a number
                link_text = f"Build Log ({path_parts[-1]})"
        except Exception:
            pass # Keep default "View Jenkins Build" if parsing fails
        summary_parts.append(f"**Jenkins Build URL:** [{link_text}]({build_url})")

    if status_keyword == 'failure':
        if error_details:
            summary_parts.append(f"\n### 💥 Failure Details:\n**{error_details}**")
        summary_parts.append("\n_Please review the full Jenkins logs for more information._")
    elif status_keyword == 'success':
        summary_parts.append("\nJob completed successfully.")
    elif status_keyword == 'cancelled':
        summary_parts.append("\nJob was cancelled.")
    elif status_keyword == 'error' or status_keyword == 'timed_out':
        summary_parts.append(f"\n**Error:** {error_details or 'An unexpected error occurred.'}")

    return "\n".join(summary_parts)

# --- Helper Function to Create/Update GitHub Check Run ---
def create_or_update_github_check_run(status, conclusion=None, output_title_override=None, output_summary=None, details_url=None):
    global CHECK_RUN_ID
    if not GITHUB_TOKEN or not GITHUB_REPOSITORY or not COMMIT_SHA:
        print("Warning: Missing GITHUB_TOKEN, GITHUB_REPOSITORY, or COMMIT_SHA. Cannot update GitHub Check Run.")
        return

    headers = {
        "Authorization": f"token {GITHUB_TOKEN}",
        "Accept": "application/vnd.github.v3+json",
    }
    payload = {
        "name": GITHUB_CHECK_NAME,
        "head_sha": COMMIT_SHA,
        "status": status, # "queued", "in_progress", or "completed"
    }
    if details_url: payload["details_url"] = details_url

    effective_title = output_title_override or f"{GITHUB_CHECK_NAME} - {status.capitalize()}"
    if status == "completed":
        payload["conclusion"] = conclusion or "failure" # Default to failure if not specified
        effective_title = output_title_override or f"{GITHUB_CHECK_NAME} - {(conclusion or 'failure').capitalize()}"

    if output_summary:
        payload["output"] = {"title": effective_title[:255], "summary": output_summary}

# Below code is disabled due to internal 401 issue with GitHub API.
    # api_url_base = f"https://api.github.com/repos/{GITHUB_REPOSITORY}/check-runs"
    # try:
    #     if CHECK_RUN_ID:
    #         response = requests.patch(f"{api_url_base}/{CHECK_RUN_ID}", json=payload, headers=headers)
    #     else:
    #         response = requests.post(api_url_base, json=payload, headers=headers)
    #         if response.ok: CHECK_RUN_ID = response.json().get("id")
    #     response.raise_for_status()
    #     action = "updated" if CHECK_RUN_ID and response.request.method == 'PATCH' else "created"
    #     print(f"Successfully {action} GitHub Check Run ID {CHECK_RUN_ID or '(new)'} to status '{status}', conclusion '{conclusion}'.")
    # except requests.exceptions.RequestException as e:
    #     print(f"Error {'updating' if CHECK_RUN_ID else 'creating'} GitHub Check Run: {e}")
    #     if hasattr(e, 'response') and e.response is not None:
    #         print(f"Response content: {e.response.text}")
    #         print(f"Request payload: {payload}")


# --- Main Jenkins Interaction Logic ---
def main():
    required_vars = {
        "JENKINS_URL": JENKINS_URL,
        "JENKINS_USERNAME": JENKINS_USERNAME,
        "JENKINS_API_TOKEN": JENKINS_API_TOKEN,
        "JENKINS_JOB_NAME": JENKINS_JOB_NAME,
        "COMMIT_SHA": COMMIT_SHA,
        "GITHUB_TOKEN": GITHUB_TOKEN,
        "GITHUB_REPOSITORY": GITHUB_REPOSITORY
    }
    missing_vars = [k for k, v in required_vars.items() if not v]
    if missing_vars:
        print(f"Error: Missing required environment variables: {', '.join(missing_vars)}")
        sys.stdout.flush()
        sys.exit(1)

    jenkins_build_url = JENKINS_URL # Default target URL
    
    # Initial Check Run status: queued
    initial_summary = format_github_check_output(GITHUB_CHECK_NAME, jenkins_build_url, "pending")
    print(f"\n{initial_summary}")
    sys.stdout.flush()
    create_or_update_github_check_run(
        status="queued", 
        output_summary=initial_summary,
        details_url=jenkins_build_url # Initial details_url can be the main Jenkins job page
    )
    try:
        print(f"Attempting to connect to Jenkins at {JENKINS_URL} as {JENKINS_USERNAME}")
        sys.stdout.flush()
        server = jenkins.Jenkins(JENKINS_URL, username=JENKINS_USERNAME, password=JENKINS_API_TOKEN, timeout=30)
        user = server.get_whoami()
        
        print(f"Successfully connected to Jenkins as {user.get('fullName', JENKINS_USERNAME)}")
        sys.stdout.flush()

        trigger_message = f"Triggering Jenkins job: {JENKINS_JOB_NAME} for commit: {COMMIT_SHA} on branch: {BRANCH_NAME}"
        if PR_NUMBER:
            trigger_message += f" (PR: #{PR_NUMBER})"
        print(trigger_message)
        sys.stdout.flush()

        build_params = {'GIT_COMMIT_SHA': COMMIT_SHA, 'BRANCH_NAME': BRANCH_NAME}
        if PR_NUMBER:
            build_params['PR_NUMBER'] = PR_NUMBER
        
        build_params['GITHUB_REPOSITORY'] = GITHUB_REPOSITORY
        
        build_number = None
        job_started = False
        for attempt in range(MAX_TRIGGER_ATTEMPTS):
            if job_started: break
            print(f"\n--- Attempt {attempt + 1} of {MAX_TRIGGER_ATTEMPTS} to trigger and start Jenkins job ---")
            sys.stdout.flush()

            print(f"Triggering job '{JENKINS_JOB_NAME}' with parameters: {build_params}")
            sys.stdout.flush()
            queue_item_number = server.build_job(JENKINS_JOB_NAME, parameters=build_params)

            # --- Immediately save the queue item number for cleanup ---
            sanitized_job_name = JENKINS_JOB_NAME.replace('/', '_').replace('\\', '_')
            queue_id_filename = f"queue_id_{sanitized_job_name}.txt"
            print(f"Saving queue item ID {queue_item_number} to file '{queue_id_filename}' for cleanup.")
            sys.stdout.flush()
            with open(queue_id_filename, "w") as f:
                f.write(str(queue_item_number))

            print("Waiting for the build to start...")
            sys.stdout.flush()
            queue_wait_start_time = time.time()
            while time.time() - queue_wait_start_time < MAX_QUEUE_WAIT_SECONDS:
                try:
                    queue_item_info = server.get_queue_item(queue_item_number)
                    if queue_item_info.get('executable') and queue_item_info['executable'].get('number'):
                        build_number = queue_item_info['executable']['number']

                        build_number_filename = f"build_num_{sanitized_job_name}.txt"
                        print(f"Saving build number {build_number} to file '{build_number_filename}' for cleanup step.")
                        sys.stdout.flush()
                        with open(build_number_filename, "w") as f:
                            f.write(str(build_number))

                        jenkins_build_url = queue_item_info['executable']['url']
                        print(f"Build started! Number: {build_number}, URL: {jenkins_build_url}")
                        sys.stdout.flush()
                        summary_in_progress = format_github_check_output(
                            GITHUB_CHECK_NAME, jenkins_build_url, "in_progress"
                        )
                        print(f"\n{summary_in_progress}")
                        sys.stdout.flush()
                        create_or_update_github_check_run(
                            status="in_progress",
                            output_title_override=f"{GITHUB_CHECK_NAME}: Build #{build_number} In Progress",
                            output_summary=summary_in_progress,
                            details_url=jenkins_build_url
                        )
                        job_started = True
                        break
                    elif queue_item_info.get('cancelled'):
                        print("Build was cancelled in the Jenkins queue.")
                        sys.stdout.flush()
                        summary_cancelled = format_github_check_output(
                            GITHUB_CHECK_NAME, jenkins_build_url, "cancelled", 
                            error_details="Build cancelled in Jenkins queue."
                        )
                        print(f"\n{summary_cancelled}")
                        sys.stdout.flush()
                        create_or_update_github_check_run(
                            status="completed", conclusion="cancelled",
                            output_summary=summary_cancelled, details_url=jenkins_build_url
                        )
                        sys.exit(1) # Exit immediately on cancellation
                except jenkins.JenkinsException as e:
                    print(f"Warning: Error checking queue item (will retry): {e}")
                    sys.stdout.flush()
                time.sleep(POLL_INTERVAL_SECONDS)
            
            if not job_started:
                timeout_message = f"Timeout: Build did not start within {MAX_QUEUE_WAIT_SECONDS} seconds."
                if attempt < MAX_TRIGGER_ATTEMPTS - 1:
                    print(f"{timeout_message} Retrying...")
                else:
                    # This is the final attempt
                    print(f"{timeout_message} All {MAX_TRIGGER_ATTEMPTS} attempts failed.")
                    sys.stdout.flush()
                    summary_timeout = format_github_check_output(
                        GITHUB_CHECK_NAME, jenkins_build_url, "timed_out",
                        error_details=f"Build did not start within {MAX_QUEUE_WAIT_SECONDS}s (queue timeout) after {MAX_TRIGGER_ATTEMPTS} attempts."
                    )
                    print(f"\n{summary_timeout}")
                    sys.stdout.flush()
                    create_or_update_github_check_run(
                        status="completed", conclusion="timed_out",
                        output_summary=summary_timeout, details_url=jenkins_build_url)
                    sys.exit(1)
        
        if not build_number:
            print("Error: Could not retrieve build number after job was queued.")
            sys.stdout.flush()
            err_msg = "Could not retrieve build number after job was queued."
            print(f"Error: {err_msg}")
            sys.stdout.flush()
            summary_error = format_github_check_output(GITHUB_CHECK_NAME, jenkins_build_url, "error", error_details=err_msg)
            print(f"\n{summary_error}")
            sys.stdout.flush()
            create_or_update_github_check_run(
                status="completed", conclusion="failure", 
                output_summary=summary_error, details_url=jenkins_build_url
            )
            sys.exit(1)
        
        print(f"Polling Jenkins build #{build_number} for completion...")
        sys.stdout.flush()
        build_completion_start_time = time.time()
        while time.time() - build_completion_start_time < MAX_BUILD_WAIT_SECONDS:
            try:
                build_info = server.get_build_info(JENKINS_JOB_NAME, build_number)
                if not build_info['building']:
                    result = build_info.get('result', 'UNKNOWN').upper()
                    jenkins_build_url = build_info.get('url', jenkins_build_url) # Update with final URL if available
                    print(f"Build #{build_number} completed with result: {result}")
                    sys.stdout.flush()
                    
                    error_message_detail = f"Jenkins build #{build_number} finished with status: **{result}**."

                    if result == "SUCCESS":
                        summary = format_github_check_output(
                            GITHUB_CHECK_NAME, jenkins_build_url, "success"
                        )
                        print(f"\n{summary}")
                        sys.stdout.flush()
                        create_or_update_github_check_run(
                            status="completed", conclusion="success",
                            output_summary=summary, details_url=jenkins_build_url
                        )
                        sys.exit(0)
                    else: # FAILURE, ABORTED, UNSTABLE, etc.
                        github_conclusion = "failure"
                        if result == "ABORTED": github_conclusion = "cancelled"
                        elif result == "UNSTABLE": github_conclusion = "neutral" # Or "failure" depending on policy
                        
                        summary = format_github_check_output(
                            GITHUB_CHECK_NAME, jenkins_build_url, "failure", # Use "failure" for formatting purposes
                            error_details=error_message_detail, 
                            logs_snippet=None # Explicitly pass None, no log snippets
                        )
                        print(f"\n{summary}")
                        sys.stdout.flush()
                        create_or_update_github_check_run(
                            status="completed", conclusion=github_conclusion,
                            output_summary=summary, details_url=jenkins_build_url
                        )
                        sys.exit(1)
            except jenkins.NotFoundException:
                err_msg = f"Build #{build_number} not found on Jenkins. It might have been deleted."
                print(f"Error: {err_msg}")
                sys.stdout.flush()
                summary_error = format_github_check_output(GITHUB_CHECK_NAME, jenkins_build_url, "error", error_details=err_msg)
                print(f"\n{summary_error}")
                sys.stdout.flush()
                create_or_update_github_check_run(
                    status="completed", conclusion="failure", # Or "neutral"
                    output_summary=summary_error, details_url=jenkins_build_url
                )
                sys.exit(1)
            except Exception as e:
                print(f"Warning: Error polling build status (will retry): {e}")
                sys.stdout.flush()
            time.sleep(POLL_INTERVAL_SECONDS)
        else:
            print(f"Timeout: Jenkins build #{build_number} did not complete within {MAX_BUILD_WAIT_SECONDS} seconds.")
            sys.stdout.flush()
            summary_timeout = format_github_check_output(
                GITHUB_CHECK_NAME, jenkins_build_url, "timed_out",
                error_details=f"Build #{build_number} did not complete within {MAX_BUILD_WAIT_SECONDS}s."
            )
            print(f"\n{summary_timeout}")
            sys.stdout.flush()
            create_or_update_github_check_run(
                status="completed", conclusion="timed_out",
                output_summary=summary_timeout, details_url=jenkins_build_url
            )
            sys.exit(1)

    except jenkins.JenkinsException as e:
        err_msg = f"Jenkins API Error: {str(e)[:150]}"
        summary_error = format_github_check_output(GITHUB_CHECK_NAME, jenkins_build_url, "error", error_details=err_msg)
        print(f"\n{summary_error}")
        sys.stdout.flush()
        create_or_update_github_check_run(status="completed", conclusion="failure", output_summary=summary_error, details_url=jenkins_build_url)
        sys.exit(1)
    except requests.exceptions.RequestException as e:
        # This might be a GitHub API error during check run update, or Jenkins connection error
        err_msg = f"Network/Request Error: {str(e)[:150]}"
        # Attempt to update check run if it's a Jenkins error, otherwise it might fail again.
        summary_error = format_github_check_output(GITHUB_CHECK_NAME, jenkins_build_url, "error", error_details=err_msg)
        print(f"\n{summary_error}")
        sys.stdout.flush()
        create_or_update_github_check_run(status="completed", conclusion="failure", output_summary=summary_error, details_url=jenkins_build_url)
        sys.exit(1)
    except Exception as e:
        err_msg = f"An unexpected script error occurred: {str(e)[:150]}"
        summary_error = format_github_check_output(GITHUB_CHECK_NAME, jenkins_build_url, "error", error_details=err_msg)
        print(f"\n{summary_error}")
        sys.stdout.flush()
        create_or_update_github_check_run(status="completed", conclusion="failure", output_summary=summary_error, details_url=jenkins_build_url)
        sys.exit(1)

if __name__ == "__main__":
    main()
