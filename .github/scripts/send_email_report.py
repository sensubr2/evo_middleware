#!/usr/bin/env python3
"""
Send HTML email report for Agent Release Tag workflow
Uses SMTP to send consolidated daily agent workflow summaries
"""

import os
import sys
import socket
import smtplib
import argparse
from email.mime.text import MIMEText
from email.mime.multipart import MIMEMultipart
from pathlib import Path


def send_email_report(
    html_file,
    subject,
    recipients,
    smtp_server,
    smtp_port,
    username=None,
    password=None,
    from_email=None
):
    """
    Send an HTML email report
    
    Args:
        html_file: Path to HTML file to send
        subject: Email subject line
        recipients: Comma-separated list of email addresses
        smtp_server: SMTP server address
        smtp_port: SMTP server port
        username: SMTP username for authentication (optional)
        password: SMTP password for authentication (optional)
        from_email: Sender email address (defaults to username or 'noreply@synamedia.com')
    
    Returns:
        bool: True if email sent successfully, False otherwise
    """
    
    # Parse recipients
    recipient_list = [r.strip() for r in recipients.split(',') if r.strip()]
    if not recipient_list:
        print("Error: No recipients specified", file=sys.stderr)
        return False
    
    # Set from email
    if not from_email:
        from_email = username if username else 'noreply@synamedia.com'
    
    # Read HTML content
    try:
        with open(html_file, 'r', encoding='utf-8') as f:
            html_content = f.read()
    except Exception as e:
        print(f"Error reading HTML file {html_file}: {e}", file=sys.stderr)
        return False
    
    # Create message
    msg = MIMEMultipart('alternative')
    msg['Subject'] = subject
    msg['From'] = from_email
    msg['To'] = ', '.join(recipient_list)
    
    # Attach HTML content
    html_part = MIMEText(html_content, 'html', 'utf-8')
    msg.attach(html_part)
    
    # Send email
    try:
        print(f"Connecting to SMTP server {smtp_server}:{smtp_port}...")
        
        # Check if authentication is required
        # Validate partial credentials - both or neither should be provided
        # Note: Empty strings or None values are treated as no authentication
        has_username = bool(username)
        has_password = bool(password)
        
        if has_username != has_password:
            print("⚠️ Warning: Partial SMTP credentials provided (only username or password)", file=sys.stderr)
            print("Both username and password are required for authentication", file=sys.stderr)
            print("Proceeding without authentication...", file=sys.stderr)
            use_auth = False
        else:
            use_auth = has_username and has_password
        
        # Use STARTTLS for port 587, SSL for port 465, plain for others
        if smtp_port == 465:
            # Use SSL
            with smtplib.SMTP_SSL(smtp_server, smtp_port, timeout=30) as server:
                if use_auth:
                    print("Logging in...")
                    server.login(username, password)
                else:
                    print("Sending without authentication...")
                print(f"Sending email to {', '.join(recipient_list)}...")
                server.send_message(msg)
        else:
            # Use STARTTLS or plain SMTP
            with smtplib.SMTP(smtp_server, smtp_port, timeout=30) as server:
                server.ehlo()
                if smtp_port == 587:
                    print("Starting TLS...")
                    server.starttls()
                    server.ehlo()
                if use_auth:
                    print("Logging in...")
                    server.login(username, password)
                else:
                    print("Sending without authentication...")
                print(f"Sending email to {', '.join(recipient_list)}...")
                server.send_message(msg)
        
        print("✅ Email sent successfully!")
        return True
        
    except smtplib.SMTPAuthenticationError as e:
        print(f"❌ SMTP Authentication failed: {e}", file=sys.stderr)
        print("Please check your username and password", file=sys.stderr)
        return False
    except smtplib.SMTPException as e:
        print(f"❌ SMTP error: {e}", file=sys.stderr)
        return False
    except ConnectionRefusedError as e:
        print(f"❌ Connection refused to {smtp_server}:{smtp_port}", file=sys.stderr)
        print("This SMTP server is not accepting connections.", file=sys.stderr)
        print("To fix: Configure MAIL_SERVER and MAIL_PORT secrets with the correct SMTP server.", file=sys.stderr)
        return False
    except socket.gaierror as e:
        print(f"❌ Cannot resolve hostname {smtp_server}: {e}", file=sys.stderr)
        print("The SMTP server hostname could not be found.", file=sys.stderr)
        print("To fix: Configure MAIL_SERVER secret with a valid SMTP server hostname.", file=sys.stderr)
        return False
    except socket.timeout as e:
        print(f"❌ Connection timeout to {smtp_server}:{smtp_port}", file=sys.stderr)
        print("The SMTP server is not responding.", file=sys.stderr)
        return False
    except Exception as e:
        print(f"❌ Error sending email: {e}", file=sys.stderr)
        print(f"SMTP Server: {smtp_server}:{smtp_port}", file=sys.stderr)
        return False


def main():
    parser = argparse.ArgumentParser(
        description='Send HTML email report for Agent Release Tag workflow'
    )
    parser.add_argument(
        '--html-file',
        required=True,
        help='Path to HTML file to send'
    )
    parser.add_argument(
        '--subject',
        required=True,
        help='Email subject line'
    )
    parser.add_argument(
        '--recipients',
        required=True,
        help='Comma-separated list of email addresses'
    )
    parser.add_argument(
        '--smtp-server',
        default='smtp.office365.com',
        help='SMTP server address (default: smtp.office365.com for Office 365)'
    )
    parser.add_argument(
        '--smtp-port',
        type=int,
        default=587,
        help='SMTP server port (default: 587 for Office 365 with STARTTLS)'
    )
    parser.add_argument(
        '--username',
        required=False,
        help='SMTP username for authentication (required for Office 365)'
    )
    parser.add_argument(
        '--password',
        required=False,
        help='SMTP password for authentication (required for Office 365)'
    )
    parser.add_argument(
        '--from-email',
        help='Sender email address (defaults to username or noreply@synamedia.com if no username provided)'
    )
    
    args = parser.parse_args()
    
    # Validate HTML file exists
    if not Path(args.html_file).exists():
        print(f"Error: HTML file not found: {args.html_file}", file=sys.stderr)
        sys.exit(1)
    
    # Send email
    success = send_email_report(
        html_file=args.html_file,
        subject=args.subject,
        recipients=args.recipients,
        smtp_server=args.smtp_server,
        smtp_port=args.smtp_port,
        username=args.username,
        password=args.password,
        from_email=args.from_email
    )
    
    sys.exit(0 if success else 1)


if __name__ == '__main__':
    main()
