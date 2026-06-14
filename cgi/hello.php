<?php
$method  = $_SERVER['REQUEST_METHOD'] ?? 'GET';
$message = '(メッセージは空です。)';

if ($method === 'POST') {
    $body = file_get_contents('php://stdin');
    parse_str($body, $params);
    if (!empty($params['message'])) {
        $message = htmlspecialchars($params['message'], ENT_QUOTES, 'UTF-8');
    }
} elseif ($method === 'GET') {
    if (!empty($_SERVER['QUERY_STRING'])) {
        parse_str($_SERVER['QUERY_STRING'], $params);
        if (!empty($params['message'])) {
            $message = htmlspecialchars($params['message'], ENT_QUOTES, 'UTF-8');
        }
    }
}

$uri = $_SERVER['SCRIPT_NAME'] ?? '';

header('Content-Type: text/html; charset=utf-8');
?>
<!DOCTYPE html>
<html>
<head><title>PHP CGI Hello</title></head>
<body>
  <h1>Hello from PHP!</h1>
  <p>METHOD: <?= htmlspecialchars($method, ENT_QUOTES, 'UTF-8') ?></p>
  <p>POSTED_MESSAGE: <?= $message ?></p>
  <p>REQUEST_URI: <?= htmlspecialchars($uri, ENT_QUOTES, 'UTF-8') ?></p>
  <hr>
  <a href="/">[戻る]</a>
</body>
</html>
