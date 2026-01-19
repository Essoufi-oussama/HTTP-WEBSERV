#!/bin/bash

echo -e "Content-Type: text/html\r\n"
echo -e  "\r\n\r\n"

# Generate large HTML content
cat << 'EOF'
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Large Content Test - CGI</title>
    <style>
        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
        }
        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            background:  linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            padding: 20px;
            color: #333;
        }
        .container {
            max-width: 1200px;
            margin: 0 auto;
            background: white;
            border-radius: 15px;
            box-shadow:  0 20px 60px rgba(0,0,0,0.3);
            overflow: hidden;
        }
        . header {
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: white;
            padding: 40px;
            text-align: center;
        }
        .header h1 {
            font-size: 48px;
            margin-bottom: 10px;
            text-shadow: 2px 2px 4px rgba(0,0,0,0.2);
        }
        .content {
            padding: 40px;
        }
        .info-box {
            background: #e3f2fd;
            border-left: 5px solid #2196f3;
            padding:  20px;
            margin:  20px 0;
            border-radius: 5px;
        }
        . warning-box {
            background: #fff3e0;
            border-left:  5px solid #ff9800;
            padding: 20px;
            margin: 20px 0;
            border-radius: 5px;
        }
        .success-box {
            background: #e8f5e9;
            border-left: 5px solid #4caf50;
            padding:  20px;
            margin:  20px 0;
            border-radius: 5px;
        }
        table {
            width: 100%;
            border-collapse: collapse;
            margin: 30px 0;
            box-shadow: 0 2px 10px rgba(0,0,0,0.1);
        }
        th {
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: white;
            padding: 15px;
            text-align:  left;
            font-weight:  600;
        }
        td {
            padding: 12px 15px;
            border-bottom: 1px solid #ddd;
        }
        tr:hover {
            background: #f5f5f5;
        }
        tr:nth-child(even) {
            background: #f9f9f9;
        }
        . data-grid {
            display: grid;
            grid-template-columns: repeat(auto-fill, minmax(200px, 1fr));
            gap: 20px;
            margin: 30px 0;
        }
        .card {
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: white;
            padding: 30px;
            border-radius:  10px;
            box-shadow: 0 5px 15px rgba(0,0,0,0.2);
            text-align: center;
            transition: transform 0.3s;
        }
        .card:hover {
            transform: translateY(-5px);
        }
        .card h3 {
            font-size:  36px;
            margin-bottom:  10px;
        }
        .progress-bar {
            background: #e0e0e0;
            border-radius: 10px;
            overflow: hidden;
            margin: 10px 0;
            height: 30px;
        }
        . progress-fill {
            background: linear-gradient(90deg, #667eea 0%, #764ba2 100%);
            height: 100%;
            display: flex;
            align-items: center;
            justify-content: center;
            color: white;
            font-weight: bold;
            transition: width 0.3s;
        }
        .code-block {
            background: #263238;
            color: #aed581;
            padding: 20px;
            border-radius: 5px;
            overflow-x: auto;
            font-family: 'Courier New', monospace;
            margin: 20px 0;
        }
        h2 {
            color: #667eea;
            margin:  30px 0 15px 0;
            padding-bottom: 10px;
            border-bottom:  3px solid #764ba2;
        }
        .footer {
            background: #263238;
            color: white;
            padding: 30px;
            text-align:  center;
        }
        .byte-counter {
            position: fixed;
            top: 20px;
            right: 20px;
            background: #ff5722;
            color: white;
            padding: 15px 30px;
            border-radius: 50px;
            font-weight: bold;
            box-shadow: 0 5px 20px rgba(0,0,0,0.3);
            z-index: 1000;
            font-size: 18px;
        }
    </style>
</head>
<body>
    <div class="byte-counter">📊 Large Content Test</div>
    <div class="container">
        <div class="header">
            <h1>🚀 CGI Large Content Test</h1>
            <p>Testing buffer handling with content over 50KB</p>
        </div>
        
        <div class="content">
            <div class="success-box">
                <h3>✅ Test Status: Running</h3>
                <p>This page generates large HTML content to test your webserver's ability to handle CGI output exceeding 4096 bytes.</p>
            </div>
            
            <div class="info-box">
                <h3>📋 Environment Variables</h3>
                <p><strong>Query String:</strong> $QUERY_STRING</p>
                <p><strong>Request Method:</strong> $REQUEST_METHOD</p>
                <p><strong>Server Protocol:</strong> $SERVER_PROTOCOL</p>
                <p><strong>Script Name:</strong> $SCRIPT_NAME</p>
                <p><strong>Remote Addr:</strong> $REMOTE_ADDR</p>
            </div>
            
            <h2>📊 Large Data Table (500 Rows)</h2>
            <table>
                <thead>
                    <tr>
                        <th>ID</th>
                        <th>Name</th>
                        <th>Email</th>
                        <th>Status</th>
                        <th>Score</th>
                        <th>Department</th>
                    </tr>
                </thead>
                <tbody>
EOF

# Generate 500 rows of table data
for i in {1.. 500}; do
    status=("Active" "Inactive" "Pending" "Suspended")
    dept=("Engineering" "Marketing" "Sales" "HR" "Finance" "Operations")
    
    random_status=${status[$((i % 4))]}
    random_dept=${dept[$((i % 6))]}
    score=$((i * 17 % 100))
    
    echo "                    <tr>"
    echo "                        <td>$i</td>"
    echo "                        <td>User_$(printf '%04d' $i)</td>"
    echo "                        <td>user$i@example.com</td>"
    echo "                        <td>$random_status</td>"
    echo "                        <td>$score</td>"
    echo "                        <td>$random_dept</td>"
    echo "                    </tr>"
done

cat << 'EOF'
                </tbody>
            </table>
            
            <h2>📈 Performance Metrics</h2>
            <div class="data-grid">
EOF

# Generate metric cards
for i in {1..24}; do
    value=$((i * 42))
    echo "                <div class=\"card\">"
    echo "                    <h3>$value</h3>"
    echo "                    <p>Metric #$i</p>"
    echo "                    <small>Updated: $(date +%H:%M:%S)</small>"
    echo "                </div>"
done

cat << 'EOF'
            </div>
            
            <h2>📊 Progress Indicators</h2>
EOF

# Generate progress bars
for i in {1..20}; do
    percent=$((i * 5))
    echo "            <div style=\"margin: 20px 0;\">"
    echo "                <p><strong>Task $i Progress</strong></p>"
    echo "                <div class=\"progress-bar\">"
    echo "                    <div class=\"progress-fill\" style=\"width: ${percent}%;\">$percent%</div>"
    echo "                </div>"
    echo "            </div>"
done

cat << 'EOF'
            
            <h2>🔢 Number Sequences (Large Block)</h2>
            <div class="code-block">
EOF

# Generate large number block
for i in {1..1000}; do
    printf "%05d " $i
    if [ $((i % 20)) -eq 0 ]; then
        echo ""
    fi
done

cat << 'EOF'
            </div>
            
            <h2>📝 Lorem Ipsum Content Blocks</h2>
EOF

# Generate lorem ipsum blocks
for i in {1..50}; do
    echo "            <div class=\"info-box\">"
    echo "                <h4>Content Block #$i</h4>"
    echo "                <p>Lorem ipsum dolor sit amet, consectetur adipiscing elit. Sed do eiusmod tempor incididunt ut labore et dolore magna aliqua. Ut enim ad minim veniam, quis nostrud exercitation ullamco laboris nisi ut aliquip ex ea commodo consequat.  Duis aute irure dolor in reprehenderit in voluptate velit esse cillum dolore eu fugiat nulla pariatur.  Excepteur sint occaecat cupidatat non proident, sunt in culpa qui officia deserunt mollit anim id est laborum.</p>"
    echo "                <p>Sed ut perspiciatis unde omnis iste natus error sit voluptatem accusantium doloremque laudantium, totam rem aperiam, eaque ipsa quae ab illo inventore veritatis et quasi architecto beatae vitae dicta sunt explicabo. Nemo enim ipsam voluptatem quia voluptas sit aspernatur aut odit aut fugit. </p>"
    echo "            </div>"
done

cat << 'EOF'
            
            <h2>🎨 Color Palette Grid</h2>
            <div class="data-grid">
EOF

# Generate color blocks
colors=("FF6B6B" "4ECDC4" "45B7D1" "FFA07A" "98D8C8" "F7DC6F" "BB8FCE" "85C1E2" "F8B739" "52B788" "FF6B9D" "C9ADA7" "6A994E" "BC4749" "A7C957" "E63946" "F1FAEE" "A8DADC" "457B9D" "1D3557")

for i in {1..100}; do
    color_idx=$((i % 20))
    color=${colors[$color_idx]}
    echo "                <div style=\"background-color: #$color; padding: 30px; border-radius: 10px; text-align: center; color: white; font-weight: bold; box-shadow: 0 5px 15px rgba(0,0,0,0.2);\">"
    echo "                    <p style=\"margin: 0;\">#$color</p>"
    echo "                    <small>Color $i</small>"
    echo "                </div>"
done

cat << 'EOF'
            </div>
            
            <h2>📊 Statistics Summary</h2>
EOF

# Generate statistics
for i in {1..100}; do
    avg=$(awk "BEGIN {printf \"%. 2f\", $i * 3.14159}")
    peak=$((i * 89))
    min=$((i * 23))
    
    echo "            <div class=\"warning-box\">"
    echo "                <strong>Statistic Entry #$i: </strong>"
    echo "                <p>Average: $avg | Peak: $peak | Minimum: $min | Variance: $(awk "BEGIN {printf \"%.2f\", $i * 1.414}")</p>"
    echo "            </div>"
done

# Calculate approximate size
total_bytes=$((500 * 200 + 24 * 150 + 20 * 200 + 1000 * 6 + 50 * 600 + 100 * 200 + 100 * 150 + 10000))

cat << EOF
            
            <div class="success-box">
                <h3>✅ Test Complete! </h3>
                <p><strong>Estimated Content Size:  ~${total_bytes} bytes (~$((total_bytes / 1024)) KB)</strong></p>
                <p>If you can see this message, your webserver successfully handled large CGI output! </p>
                <ul>
                    <li>✅ 500 table rows generated</li>
                    <li>✅ 24 metric cards displayed</li>
                    <li>✅ 20 progress bars rendered</li>
                    <li>✅ 1000 numbers in sequence</li>
                    <li>✅ 50 lorem ipsum blocks</li>
                    <li>✅ 100 color palette items</li>
                    <li>✅ 100 statistics entries</li>
                </ul>
                <p><strong>Multiple buffer reads required (4096 byte chunks)</strong></p>
            </div>
        </div>
        
        <div class="footer">
            <h3>🎉 CGI Test Script</h3>
            <p>Generated on:  $(date)</p>
            <p>Webserver CGI Handler Test | Buffer Handling Verification</p>
        </div>
    </div>
</body>
</html>
EOF