<?php
// Ensure errors are displayed if something goes wrong
ini_set('display_errors', 1);
ini_set('display_startup_errors', 1);
error_reporting(E_ALL);

echo "<!DOCTYPE html>\n<html>\n<head><title>Webserv CGI Test</title></head>\n<body>\n";
echo "<h1>🚀 CGI is working perfectly!</h1>\n";
echo "<hr>\n";

// 1. Test Request Basics
echo "<h2>1. Request Information</h2>\n";
echo "<ul>\n";
echo "<li><strong>Method:</strong> " . htmlspecialchars($_SERVER['REQUEST_METHOD'] ?? 'NOT SET') . "</li>\n";
echo "<li><strong>Query String:</strong> " . htmlspecialchars($_SERVER['QUERY_STRING'] ?? 'NOT SET') . "</li>\n";
echo "<li><strong>Content Length:</strong> " . htmlspecialchars($_SERVER['CONTENT_LENGTH'] ?? 'NOT SET') . "</li>\n";
echo "</ul>\n";

// 2. Test GET Data
echo "<h2>2. GET Data (\$_GET)</h2>\n";
echo "<pre style='background:#f4f4f4; padding:10px; border-radius:5px;'>\n";
if (empty($_GET)) {
    echo "No GET data received.\n";
} else {
    print_r($_GET);
}
echo "</pre>\n";

// 3. Test POST Data (Form Data)
echo "<h2>3. POST Data (\$_POST)</h2>\n";
echo "<pre style='background:#f4f4f4; padding:10px; border-radius:5px;'>\n";
if (empty($_POST)) {
    echo "No POST form data received.\n";
} else {
    print_r($_POST);
}
echo "</pre>\n";

// 4. Test Raw Body (Crucial for testing how your server pipes the body via stdin)
$raw_body = file_get_contents('php://input');
echo "<h2>4. Raw POST Body (stdin)</h2>\n";
echo "<pre style='background:#f4f4f4; padding:10px; border-radius:5px;'>\n";
if (empty($raw_body)) {
    echo "No raw body data received.\n";
} else {
    echo htmlspecialchars($raw_body) . "\n";
}
echo "</pre>\n";

// 5. Test CGI Environment Variables
echo "<h2>5. Passed Environment Variables</h2>\n";
echo "<p>Checking if your `execve` environment is set up correctly according to RFC 3875:</p>\n";
echo "<pre style='background:#333; color:#fff; padding:10px; border-radius:5px;'>\n";
$cgi_envs = [
    'SERVER_PROTOCOL', 'SERVER_PORT', 'REQUEST_METHOD', 'PATH_INFO', 
    'PATH_TRANSLATED', 'SCRIPT_NAME', 'QUERY_STRING', 'REMOTE_ADDR', 
    'CONTENT_TYPE', 'CONTENT_LENGTH', 'GATEWAY_INTERFACE'
];

foreach ($_SERVER as $key => $value) {
    // Print standard CGI variables and any HTTP_ headers sent by the client
    if (in_array($key, $cgi_envs) || strpos($key, 'HTTP_') === 0) {
        echo str_pad($key, 20) . " : " . htmlspecialchars($value) . "\n";
    }
}
echo "</pre>\n";

echo "</body>\n</html>\n";
?>