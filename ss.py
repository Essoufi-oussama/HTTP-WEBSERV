#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import cgitb
import os

# Enable debugging
cgitb.enable()

# Print HTTP header
print("Content-Type: text/html; charset=utf-8")
print("X-Custom-Header: This is a test")
print("Cache-Control: no-cache")
print("")  # Blank line separating headers from body

# Get query parameters
query_string = os.environ.get('QUERY_STRING', '')

# Generate a large HTML page (well over 4096 bytes)
print("""<! DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Large CGI Output Test</title>
    <style>
        body {
            font-family: Arial, sans-serif;
            max-width: 1200px;
            margin: 0 auto;
            padding:  20px;
            background:  linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            color: white;
        }
        .container {
            background-color: rgba(255, 255, 255, 0.9);
            padding: 30px;
            border-radius: 10px;
            color: #333;
            box-shadow: 0 10px 40px rgba(0,0,0,0.3);
        }
        h1 {
            color: #667eea;
            border-bottom: 3px solid #764ba2;
            padding-bottom: 10px;
        }
        . info-box {
            background-color:  #f0f0f0;
            padding: 15px;
            margin: 15px 0;
            border-left: 5px solid #667eea;
            border-radius: 5px;
        }
        .data-row {
            padding: 10px;
            margin: 5px 0;
            background-color: #e8f4f8;
            border-radius: 3px;
        }
        table {
            width: 100%;
            border-collapse: collapse;
            margin: 20px 0;
        }
        th, td {
            padding: 12px;
            text-align:  left;
            border-bottom:  1px solid #ddd;
        }
        th {
            background-color: #667eea;
            color: white;
        }
        tr:hover {
            background-color: #f5f5f5;
        }
        .byte-counter {
            position: fixed;
            top: 20px;
            right: 20px;
            background-color: #ff6b6b;
            color: white;
            padding: 15px 25px;
            border-radius:  50px;
            font-weight: bold;
            box-shadow: 0 5px 15px rgba(0,0,0,0.3);
        }
    </style>
</head>
<body>
    <div class="byte-counter">Testing Large Output</div>
    <div class="container">
        <h1>🚀 Large CGI Output Test - Over 4096 Bytes</h1>
        
        <div class="info-box">
            <strong>Query String:</strong> {query_string}
        </div>
        
        <div class="info-box">
            <strong>Purpose:</strong> This page generates content larger than 4096 bytes to test 
            your webserver's buffer handling and ability to read CGI output in chunks.
        </div>
        
        <h2>📊 Test Data Table</h2>
        <table>
            <thead>
                <tr>
                    <th>ID</th>
                    <th>Name</th>
                    <th>Description</th>
                    <th>Value</th>
                    <th>Status</th>
                </tr>
            </thead>
            <tbody>
""". format(query_string=query_string if query_string else "None"))

# Generate 100 rows of data to ensure we exceed 4096 bytes
for i in range(1, 101):
    status = "Active" if i % 2 == 0 else "Inactive"
    print(f"""                <tr>
                    <td>{i}</td>
                    <td>Item {i: 03d}</td>
                    <td>This is a detailed description for item number {i}.  It contains enough text to make the output significantly larger.  Lorem ipsum dolor sit amet, consectetur adipiscing elit. </td>
                    <td>${i * 100}. 00</td>
                    <td>{status}</td>
                </tr>""")

print("""            </tbody>
        </table>
        
        <h2>📝 Additional Lorem Ipsum Content</h2>
        <p>
            Lorem ipsum dolor sit amet, consectetur adipiscing elit. Sed do eiusmod tempor incididunt ut labore et dolore magna aliqua. 
            Ut enim ad minim veniam, quis nostrud exercitation ullamco laboris nisi ut aliquip ex ea commodo consequat.  
            Duis aute irure dolor in reprehenderit in voluptate velit esse cillum dolore eu fugiat nulla pariatur.  
            Excepteur sint occaecat cupidatat non proident, sunt in culpa qui officia deserunt mollit anim id est laborum.
        </p>
        
        <h2>🔢 Number Sequence Test</h2>
        <div style="font-family: monospace; line-height: 1.8;">
""")

# Add more content with numbers
for i in range(1, 201):
    print(f"            <span class='data-row' style='display: inline-block; margin: 5px;'>{i: 04d}</span>")
    if i % 10 == 0:
        print("<br>")

print("""        </div>
        
        <h2>🎨 Color Palette Test</h2>
        <div style="display: grid; grid-template-columns: repeat(auto-fill, minmax(150px, 1fr)); gap: 10px; margin: 20px 0;">
""")

# Generate color blocks
colors = [
    "#FF6B6B", "#4ECDC4", "#45B7D1", "#FFA07A", "#98D8C8",
    "#F7DC6F", "#BB8FCE", "#85C1E2", "#F8B739", "#52B788",
    "#FF6B9D", "#C9ADA7", "#6A994E", "#BC4749", "#A7C957"
]

for i, color in enumerate(colors * 5):  # Repeat to add more content
    print(f"""            <div style="background-color: {color}; padding: 20px; border-radius: 8px; text-align: center; color: white; font-weight: bold;">
                Color {i+1}<br>{color}
            </div>""")

print("""        </div>
        
        <h2>📈 Statistics Summary</h2>
""")

# Add statistics
for i in range(1, 31):
    print(f"""        <div class="data-row">
            <strong>Metric {i}:</strong> {i * 123} units | 
            <strong>Average:</strong> {i * 45.67:. 2f} | 
            <strong>Peak:</strong> {i * 234} | 
            <strong>Minimum:</strong> {i * 12}
        </div>""")

print("""        
        <h2>✅ Test Complete</h2>
        <div class="info-box">
            <p><strong>If you can see this, your webserver successfully handled CGI output larger than 4096 bytes!</strong></p>
            <p>This page contains: </p>
            <ul>
                <li>100 table rows with detailed descriptions</li>
                <li>200 numbered items</li>
                <li>75 color blocks</li>
                <li>30 statistics entries</li>
                <li>Multiple headers and styling</li>
            </ul>
            <p><strong>Estimated total size:  ~15,000+ bytes</strong></p>
        </div>
        
        <footer style="margin-top: 40px; padding-top: 20px; border-top: 2px solid #ddd; text-align: center; color: #666;">
            <p>CGI Test Script | Generated dynamically | Testing buffer handling</p>
        </footer>
    </div>
</body>
</html>""")