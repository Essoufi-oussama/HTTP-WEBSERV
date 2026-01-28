import os
import sys

def main():
    # CGI response headers (required)
    sys.stdout.write("Status: 200 OK\r\n")
    sys.stdout.write("Content-Type: text/plain; charset=utf-8\r\n")
    sys.stdout.write("\r\n")

    sys.stdout.write("Python CGI OK\n\n")

    sys.stdout.write("=== Environment ===\n")
    keys = sorted(os.environ.keys())
    for k in keys:
        sys.stdout.write("%s=%s\n" % (k, os.environ.get(k, "")))

    sys.stdout.write("\n=== Body ===\n")
    # For POST/PUT, webserver should pass body on stdin and set CONTENT_LENGTH
    cl = os.environ.get("CONTENT_LENGTH", "")
    try:
        n = int(cl) if cl else 0
    except:
        n = 0

    if n > 0:
        data = sys.stdin.read(n)
        sys.stdout.write(data)
        sys.stdout.write("\n")
    else:
        # If no length, read whatever is available (may block if server doesn't close stdin)
        # So only do this if you know your server closes CGI stdin properly.
        sys.stdout.write("(no body / no CONTENT_LENGTH)\n")

if __name__ == "__main__":
    main()