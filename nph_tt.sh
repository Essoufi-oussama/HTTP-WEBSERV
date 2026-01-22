#!/bin/sh
#
# NPH CGI example in pure POSIX sh
# Filename MUST start with: nph-
#

# ---- utility functions -------------------------------------------------

urldecode() {
    # Decode URL-encoded strings (very minimal)
    printf '%b' "$(echo "$1" | sed 's/+/ /g;s/%/\\x/g')"
}

parse_query() {
    OLDIFS="$IFS"
    IFS='&'
    for pair in $QUERY_STRING; do
        key=$(echo "$pair" | cut -d= -f1)
        val=$(echo "$pair" | cut -d= -f2-)
        val=$(urldecode "$val")
        eval "QS_$key=\"\$val\""
    done
    IFS="$OLDIFS"
}

log_access() {
    echo "$(date '+%Y-%m-%d %H:%M:%S') $REMOTE_ADDR $HTTP_USER_AGENT" >> /tmp/nph-example.log
}

# ---- main --------------------------------------------------------------

# Parse query string
parse_query

# Defaults
: "${QS_name:=anonymous}"
: "${QS_mode:=html}"

log_access

# ---- NPH HEADERS -------------------------------------------------------
# REQUIRED for NPH: full HTTP response line
echo "HTTP/1.1 200 OK"
echo "Date: $(LC_ALL=C date -u '+%a, %d %b %Y %H:%M:%S GMT')"
echo "Server: sh-nph/0.1"
echo "Connection: close"

if [ "$QS_mode" = "text" ]; then
    echo "Content-Type: text/plain; charset=utf-8"
else
    echo "Content-Type: text/html; charset=utf-8"
fi

# blank line separates headers from body
echo

# ---- BODY --------------------------------------------------------------

if [ "$QS_mode" = "text" ]; then
    echo "Hello $QS_name"
    echo
    echo "Environment snapshot:"
    echo "---------------------"
    env | sort
    exit 0
fi

cat <<EOF
<!DOCTYPE html>
<html>
<head>
  <title>NPH CGI in sh</title>
  <style>
    body { font-family: monospace; background:#111; color:#0f0; }
    .box { border:1px solid #0f0; padding:10px; margin:10px 0; }
  </style>
</head>
<body>

<h1>NPH CGI Script (Shell)</h1>

<div class="box">
<strong>Hello:</strong> $QS_name<br>
<strong>PID:</strong> $$<br>
<strong>Time:</strong> $(date)
</div>

<div class="box">
<strong>Request info</strong><br>
Method: $REQUEST_METHOD<br>
Script: $SCRIPT_NAME<br>
Remote IP: $REMOTE_ADDR
</div>

<div class="box">
<strong>Streaming demo:</strong><br>
EOF

# Simulated streaming output
i=1
while [ $i -le 5 ]; do
    echo "Chunk $i at $(date)<br>"
    sleep 1
    i=$((i + 1))
done

cat <<EOF
</div>

<div class="box">
<strong>Environment dump</strong><br>
<pre>
$(env | sort)
</pre>
</div>

</body>
</html>
EOF

exit 0
