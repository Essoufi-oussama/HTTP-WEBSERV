#!/usr/bin/php-cgi
<?php
// Increase PHP limits
ini_set('memory_limit', '512M');
ini_set('max_execution_time', '300');

header("Content-Type: text/html; charset=UTF-8");

$rows = isset($_GET['rows']) ? (int)$_GET['rows'] : 100000;
$rows = min($rows, 1000000); // Allow up to 1M rows
?>
<!DOCTYPE html>
<html>
<head>
    <title>Large Data Test - <?php echo number_format($rows); ?> rows</title>
    <style>
        body { font-family: Arial, sans-serif; margin: 20px; }
        table { border-collapse: collapse; width: 100%; font-size: 12px; }
        th, td { border: 1px solid #ddd; padding: 4px; text-align: left; }
        th { background-color: #4CAF50; color: white; position: sticky; top: 0; }
        tr:nth-child(even) { background-color: #f2f2f2; }
        .info { background: #e7f3fe; padding: 15px; margin: 10px 0; border-left: 6px solid #2196F3; }
    </style>
</head>
<body>
    <h1>Large Data Stress Test</h1>
    
    <div class="info">
        <strong>Test Parameters:</strong><br>
        Rows: <?php echo number_format($rows); ?><br>
        Generated at: <?php echo date('Y-m-d H:i:s'); ?><br>
        Estimated size: <?php echo number_format($rows * 350 / 1024 / 1024, 2); ?> MB
    </div>
    
    <table>
        <thead>
            <tr>
                <th>ID</th>
                <th>UUID</th>
                <th>Name</th>
                <th>Email</th>
                <th>Phone</th>
                <th>Address</th>
                <th>City</th>
                <th>State</th>
                <th>Zip</th>
                <th>Random Data (64 bytes)</th>
                <th>Description</th>
                <th>Timestamp</th>
            </tr>
        </thead>
        <tbody>
<?php
// Pre-generate some data to make it faster
$cities = ["New York", "Los Angeles", "Chicago", "Houston", "Phoenix", "Philadelphia", "San Antonio", "San Diego", "Dallas", "San Jose"];
$states = ["NY", "CA", "IL", "TX", "AZ", "PA", "TX", "CA", "TX", "CA"];
$streets = ["Main St", "Oak Ave", "Pine Rd", "Elm St", "Maple Dr", "Cedar Ln", "Park Ave", "Washington Blvd", "Lake St", "River Rd"];

for ($i = 1; $i <= $rows; $i++) {
    $cityIdx = $i % 10;
    $streetIdx = $i % 10;
    
    $uuid = sprintf('%08x-%04x-%04x-%04x-%012x', 
        $i, 
        ($i >> 16) & 0xFFFF,
        ($i >> 8) & 0xFFFF,
        $i & 0xFFFF,
        $i * 12345
    );
    
    $name = "User_" . str_pad($i, 7, '0', STR_PAD_LEFT);
    $email = "user" . $i . "@example-domain-" . ($i % 100) . ".com";
    $phone = sprintf("(%03d) %03d-%04d", 
        200 + ($i % 800), 
        100 + ($i % 900), 
        1000 + ($i % 9000)
    );
    $address = (1000 + ($i % 9000)) . " " . $streets[$streetIdx];
    $city = $cities[$cityIdx];
    $state = $states[$cityIdx];
    $zip = str_pad(10000 + ($i % 90000), 5, '0', STR_PAD_LEFT);
    
    // 64 bytes of random hex data
    $random = bin2hex(random_bytes(32));
    
    // Longer description field
    $description = "Description for user $i: Lorem ipsum dolor sit amet, consectetur adipiscing elit. Sed do eiusmod tempor incididunt ut labore et dolore magna aliqua. Record " . $i;
    
    $timestamp = date('Y-m-d H:i:s', time() - ($i % 31536000));
    
    echo "<tr>";
    echo "<td>$i</td>";
    echo "<td>$uuid</td>";
    echo "<td>$name</td>";
    echo "<td>$email</td>";
    echo "<td>$phone</td>";
    echo "<td>$address</td>";
    echo "<td>$city</td>";
    echo "<td>$state</td>";
    echo "<td>$zip</td>";
    echo "<td>$random</td>";
    echo "<td>$description</td>";
    echo "<td>$timestamp</td>";
    echo "</tr>\n";
    
    // Flush output every 1000 rows to prevent memory buildup
    if ($i % 1000 == 0) {
        flush();
        if ($i % 10000 == 0) {
            echo "<!-- Progress: " . number_format($i) . " / " . number_format($rows) . " -->\n";
        }
    }
}
?>
        </tbody>
    </table>
    
    <div class="info">
        <strong>Test Complete!</strong><br>
        Total rows generated: <?php echo number_format($rows); ?><br>
        Completion time: <?php echo date('Y-m-d H:i:s'); ?><br>
        <br>
        <a href="?rows=20000">20k rows (~7 MB)</a> |
        <a href="?rows=50000">50k rows (~17 MB)</a> |
        <a href="?rows=100000">100k rows (~35 MB)</a> |
        <a href="?rows=200000">200k rows (~70 MB)</a> |
        <a href="?rows=500000">500k rows (~175 MB)</a>
    </div>
</body>
</html>