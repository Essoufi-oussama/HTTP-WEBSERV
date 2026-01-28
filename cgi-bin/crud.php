<?php
/*
  CRUD UI for CGI testing with ONLY: GET, POST, DELETE

  Endpoints (same script):
  - GET    /cgi-bin/crud_ui.php
      HTML interface + also supports JSON mode: ?format=json

  - POST   /cgi-bin/crud_ui.php
      action=create title=...
      action=update id=... title=... done=0/1
      action=delete id=...               (delete via POST for browser forms)

  - DELETE /cgi-bin/crud_ui.php?id=...
      real DELETE for curl/testing

  Storage:
    data.json next to this script (must be writable by the CGI user)
*/

ini_set('display_errors', '1');
error_reporting(E_ALL);

$dataFile = __DIR__ . '/data.json';

function h($s) { return htmlspecialchars((string)$s, ENT_QUOTES, 'UTF-8'); }

function respond_json($code, $payload) {
    http_response_code($code);
    header('Content-Type: application/json; charset=utf-8');
    echo json_encode($payload);
    exit;
}

function load_db($file) {
    if (!file_exists($file)) return array();
    $raw = file_get_contents($file);
    if ($raw === false || $raw === '') return array();
    $db = json_decode($raw, true);
    return is_array($db) ? $db : array();
}

function save_db($file, $db) {
    $raw = json_encode($db);
    if ($raw === false) return false;

    $tmp = $file . '.tmp';
    if (file_put_contents($tmp, $raw) === false) return false;
    return rename($tmp, $file);
}

function gen_id() {
    return bin2hex(substr(md5(uniqid('', true)), 0, 8));
}

function parse_kv_body($raw) {
    $out = array();
    parse_str($raw, $out);
    return is_array($out) ? $out : array();
}

function input_params_for_post() {
    // Be tolerant: use $_POST if populated, otherwise parse php://input.
    if (!empty($_POST)) return $_POST;

    $raw = file_get_contents('php://input');
    if ($raw === false) $raw = '';

    $ct = isset($_SERVER['CONTENT_TYPE']) ? $_SERVER['CONTENT_TYPE'] : '';

    if (strpos($ct, 'application/json') !== false) {
        $j = json_decode($raw, true);
        return is_array($j) ? $j : array();
    }

    // Default for HTML forms is x-www-form-urlencoded
    return parse_kv_body($raw);
}

function query_params() {
    // For DELETE, PHP may not fill $_GET in some CGI setups; use QUERY_STRING.
    if (!empty($_GET)) return $_GET;
    $qs = isset($_SERVER['QUERY_STRING']) ? $_SERVER['QUERY_STRING'] : '';
    $out = array();
    parse_str($qs, $out);
    return is_array($out) ? $out : array();
}

function redirect_back() {
    // For browsers: after POST, go back to the page
    $self = isset($_SERVER['SCRIPT_NAME']) ? $_SERVER['SCRIPT_NAME'] : '';
    header('Location: ' . $self);
    echo "<html><body>Redirecting... <a href=\"" . h($self) . "\">continue</a></body></html>";
    exit;
}

$method = isset($_SERVER['REQUEST_METHOD']) ? $_SERVER['REQUEST_METHOD'] : 'GET';
$db = load_db($dataFile);

/* -------------------------
   DELETE (real delete)
--------------------------*/
if ($method === 'DELETE') {
    $q = query_params();
    $id = isset($q['id']) ? (string)$q['id'] : '';
    if ($id === '') respond_json(400, array('error' => 'missing id'));
    if (!isset($db[$id])) respond_json(404, array('error' => 'not found', 'id' => $id));

    $deleted = $db[$id];
    unset($db[$id]);

    if (!save_db($dataFile, $db)) respond_json(500, array('error' => 'failed to save'));
    respond_json(200, array('deleted' => $deleted));
}

/* -------------------------
   POST (create/update/delete)
--------------------------*/
if ($method === 'POST') {
    $p = input_params_for_post();
    $action = isset($p['action']) ? (string)$p['action'] : '';

    if ($action === 'create') {
        $title = isset($p['title']) ? trim((string)$p['title']) : '';
        if ($title === '') respond_json(400, array('error' => 'missing title'));

        $id = gen_id();
        $item = array(
            'id' => $id,
            'title' => $title,
            'done' => 0,
            'created_at' => time(),
            'updated_at' => time(),
        );
        $db[$id] = $item;

        if (!save_db($dataFile, $db)) respond_json(500, array('error' => 'failed to save'));

        // If coming from browser form, redirect. If client wants JSON, return JSON.
        $wantJson = (isset($_GET['format']) && $_GET['format'] === 'json');
        if ($wantJson) respond_json(201, array('created' => $item));
        redirect_back();
    }

    if ($action === 'update') {
        $id = isset($p['id']) ? (string)$p['id'] : '';
        if ($id === '') respond_json(400, array('error' => 'missing id'));
        if (!isset($db[$id])) respond_json(404, array('error' => 'not found', 'id' => $id));

        if (isset($p['title'])) {
            $title = trim((string)$p['title']);
            if ($title !== '') $db[$id]['title'] = $title;
        }
        $done = 0;
        if (isset($p['done'])) {
            $dv = (string)$p['done'];
            // accept done=1 or done=on (HTML checkbox)
            $done = ($dv === '1' || $dv === 'on') ? 1 : 0;
        }
        $db[$id]['done'] = $done;
        $db[$id]['updated_at'] = time();

        if (!save_db($dataFile, $db)) respond_json(500, array('error' => 'failed to save'));

        $wantJson = (isset($_GET['format']) && $_GET['format'] === 'json');
        if ($wantJson) respond_json(200, array('updated' => $db[$id]));
        redirect_back();
    }

    if ($action === 'delete') {
        $id = isset($p['id']) ? (string)$p['id'] : '';
        if ($id === '') respond_json(400, array('error' => 'missing id'));
        if (!isset($db[$id])) respond_json(404, array('error' => 'not found', 'id' => $id));

        $deleted = $db[$id];
        unset($db[$id]);

        if (!save_db($dataFile, $db)) respond_json(500, array('error' => 'failed to save'));

        $wantJson = (isset($_GET['format']) && $_GET['format'] === 'json');
        if ($wantJson) respond_json(200, array('deleted' => $deleted));
        redirect_back();
    }

    respond_json(400, array('error' => 'unknown action', 'action' => $action));
}

/* -------------------------
   GET (HTML UI + JSON)
--------------------------*/
if ($method === 'GET') {
    $q = query_params();
    $format = isset($q['format']) ? (string)$q['format'] : '';

    // JSON mode: useful for curl
    if ($format === 'json') {
        $items = array();
        foreach ($db as $id => $it) $items[] = $it;
        respond_json(200, array(
            'items' => $items,
            'count' => count($items),
        ));
    }

    // HTML UI
    $items = array();
    foreach ($db as $id => $it) $items[] = $it;

    usort($items, function($a, $b) {
        $au = isset($a['updated_at']) ? (int)$a['updated_at'] : 0;
        $bu = isset($b['updated_at']) ? (int)$b['updated_at'] : 0;
        if ($au == $bu) return 0;
        return ($au > $bu) ? -1 : 1;
    });

    header('Content-Type: text/html; charset=utf-8');
    ?>
<!doctype html>
<html>
<head>
  <meta charset="utf-8">
  <title>CGI CRUD Test (GET/POST/DELETE)</title>
  <style>
    body { font-family: Arial, sans-serif; margin: 24px; }
    .box { border: 1px solid #ccc; padding: 12px; border-radius: 8px; margin-bottom: 16px; }
    table { border-collapse: collapse; width: 100%; }
    th, td { border-bottom: 1px solid #eee; padding: 8px; vertical-align: top; }
    input[type="text"] { width: 100%; box-sizing: border-box; }
    .muted { color: #666; font-size: 12px; }
    .btn { padding: 6px 10px; }
    code { font-size: 12px; }
  </style>
</head>
<body>
  <h1>CGI CRUD Test</h1>
  <div class="muted">
    Only uses GET/POST/DELETE. UI delete uses POST (forms can’t send DELETE easily).
    JSON view: <a href="?format=json">?format=json</a>
  </div>

  <div class="box">
    <h2>Create (POST)</h2>
    <form method="post">
      <input type="hidden" name="action" value="create">
      <label>Title</label><br>
      <input type="text" name="title" placeholder="e.g. test CGI" required>
      <br><br>
      <button class="btn" type="submit">Create</button>
    </form>
  </div>

  <div class="box">
    <h2>Items (<?php echo (int)count($items); ?>)</h2>

    <?php if (count($items) == 0): ?>
      <div class="muted">No items yet. Create one above.</div>
    <?php else: ?>
      <table>
        <thead>
          <tr>
            <th style="width:18%">ID</th>
            <th>Title</th>
            <th style="width:10%">Done</th>
            <th style="width:34%">Actions</th>
          </tr>
        </thead>
        <tbody>
          <?php foreach ($items as $it): ?>
            <tr>
              <td><code><?php echo h($it['id']); ?></code></td>

              <td>
                <form method="post" style="margin:0;">
                  <input type="hidden" name="action" value="update">
                  <input type="hidden" name="id" value="<?php echo h($it['id']); ?>">
                  <input type="text" name="title" value="<?php echo h($it['title']); ?>">
              </td>

              <td style="text-align:center;">
                  <!-- HTML checkbox sends "on" when checked -->
                  <input type="checkbox" name="done" <?php echo !empty($it['done']) ? 'checked' : ''; ?>>
              </td>

              <td>
                  <button class="btn" type="submit">Update (POST)</button>
                </form>

                <form method="post" style="display:inline; margin:0;">
                  <input type="hidden" name="action" value="delete">
                  <input type="hidden" name="id" value="<?php echo h($it['id']); ?>">
                  <button class="btn" type="submit" onclick="return confirm('Delete this item?')">Delete (POST)</button>
                </form>

                <div class="muted">
                  Real DELETE test:
                  <code>curl -i -X DELETE "http://HOST/cgi-bin/crud_ui.php?id=<?php echo h($it['id']); ?>"</code>
                </div>
              </td>
            </tr>
          <?php endforeach; ?>
        </tbody>
      </table>
    <?php endif; ?>
  </div>

  <div class="box">
    <h2>Debug (CGI env)</h2>
    <pre><?php
      $keys = array(
        'REQUEST_METHOD','SCRIPT_NAME','SCRIPT_FILENAME','QUERY_STRING',
        'CONTENT_TYPE','CONTENT_LENGTH',
        'SERVER_PROTOCOL','SERVER_NAME','SERVER_PORT',
        'REMOTE_ADDR','GATEWAY_INTERFACE'
      );
      foreach ($keys as $k) {
          $v = isset($_SERVER[$k]) ? $_SERVER[$k] : '';
          echo $k . '=' . $v . "\n";
      }
    ?></pre>
    <div class="muted">
      If Create doesn’t work: ensure CONTENT_LENGTH > 0 and your server writes the POST body to CGI stdin.
      Also ensure the script directory is writable for data.json.
    </div>
  </div>
</body>
</html>
<?php
    exit;
}

respond_json(405, array('error' => 'method not allowed', 'method' => $method));
?>