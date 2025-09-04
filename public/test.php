<?php
echo "<!DOCTYPE html><html><head><title>PHP Test</title></head><body>";
echo "<h1>PHP is Working!</h1>";
echo "<p>This PHP script was executed by our C server</p>";
echo "<p>PHP Version: " . phpversion() . "</p>";
echo "<p>Current Time: " . date('Y-m-d H:i:s') . "</p>";
echo "<p>Server Software: C PHP Server/1.0</p>";

// Test MySQL connection
$conn = new mysqli("localhost", "root", "your_password", "testdb");
if ($conn->connect_error) {
    echo "<p style='color: red;'>MySQL Connection Failed: " . 
$conn->connect_error . "</p>";
} else {
    echo "<p style='color: green;'>MySQL Connection Successful!</p>";
    $conn->close();
}

echo "<p><a href='/'>Back to Home</a></p>";
echo "</body></html>";
?>
