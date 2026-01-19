#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import cgi
import cgitb
from urllib.parse import parse_qs
import os

# Enable debugging - this will display errors in the browser
cgitb.enable()

# Print HTTP header
print("Content-Type: text/html; charset=utf-8\n")

# Get query string parameters from GET request
query_string = os.environ.get('QUERY_STRING', '')
params = parse_qs(query_string)

# Extract specific parameters (with default values if not present)
name = params.get('name', ['Guest'])[0]
age = params.get('age', ['Unknown'])[0]

# Generate HTML response
print("""
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>CGI GET Request Example</title>
    <style>
        body {
            font-family: Arial, sans-serif;
            max-width: 600px;
            margin: 50px auto;
            padding: 20px;
            background-color: #f5f5f5;
        }
        .container {
            background-color: white;
            padding: 30px;
            border-radius: 8px;
            box-shadow:  0 2px 4px rgba(0,0,0,0.1);
        }
        . param {
            background-color: #e8f4f8;
            padding: 10px;
            margin: 10px 0;
            border-left: 4px solid #0066cc;
        }
    </style>
</head>
<body>
    <div class="container">
        <h1>CGI GET Request Example</h1>
        <h2>Received Parameters:</h2>
        <div class="param">
            <strong>Name:</strong> {name}
        </div>
        <div class="param">
            <strong>Age:</strong> {age}
        </div>
        <h3>Try it yourself:</h3>
        <p>Add parameters to the URL like this: </p>
        <code>? name=John&age=25</code>
        <hr>
        <p><small>Query String: {query_string}</small></p>
    </div>
</body>
</html>
""". format(name=name, age=age, query_string=query_string or 'None'))