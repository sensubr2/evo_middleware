#!/usr/bin/env python3
"""
Send HTML email report for Agent Release Tag workflow
Uses SMTP to send consolidated daily agent workflow summaries
"""

import os
import sys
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
    username,
    password,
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
        username: SMTP username for authentication
        password: SMTP password for authentication
        from_email: Sender email address (defaults to username)
    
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
        from_email = username
    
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
        
        # Use STARTTLS for port 587, SSL for port 465, plain for others
        if smtp_port == 465:
            # Use SSL
            with smtplib.SMTP_SSL(smtp_server, smtp_port, timeout=30) as server:
                print("Logging in...")
                server.login(username, password)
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
                print("Logging in...")
                server.login(username, password)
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
    except Exception as e:
        print(f"❌ Error sending email: {e}", file=sys.stderr)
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
        default='smtp.gmail.com',
        help='SMTP server address (default: smtp.gmail.com)'
    )
    parser.add_argument(
        '--smtp-port',
        type=int,
        default=587,
        help='SMTP server port (default: 587)'
    )
    parser.add_argument(
        '--username',
        required=True,
        help='SMTP username for authentication'
    )
    parser.add_argument(
        '--password',
        required=True,
        help='SMTP password for authentication'
    )
    parser.add_argument(
        '--from-email',
        help='Sender email address (defaults to username)'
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
