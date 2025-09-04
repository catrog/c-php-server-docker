<?php
header('Content-Type: application/json');
echo json_encode([
    'timestamp' => time(),
    'datetime' => date('Y-m-d H:i:s'),
    'timezone' => date_default_timezone_get(),
    'server' => 'C PHP Server'
]);
?>
