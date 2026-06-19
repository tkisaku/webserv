<?php
// CGI/1.1 (RFC 3875) に準拠した PHP CGI スクリプト
// - Content-Type ヘッダを最初に出力する
// - ヘッダと本文の間に空行を 1 行入れる
// - 標準出力がそのままレスポンスになる

// ── README.md の読み込み ──
$readme_path = realpath(__DIR__ . '/../../README.md');
if ($readme_path === false || !is_readable($readme_path)) {
    $raw_md = "# README が見つかりませんでした\n\n`README.md` を `vogsphere/README.md` に配置してください。";
} else {
    $raw_md = file_get_contents($readme_path);
    if ($raw_md === false) {
        $raw_md = "# 読み込みエラー\n\nREADME.md の読み込みに失敗しました。";
    }
}

// ── Markdown → HTML 変換 ──
function md_to_html($text)
{
    $text = str_replace(["\r\n", "\r"], "\n", $text);

    // コードブロック（```lang ... ```）を先に抽出してプレースホルダに置換
    $code_blocks = [];
    $cb_idx = 0;
    $text = preg_replace_callback(
        '/^```(\w*)\n(.*?)^```/ms',
        function ($m) use (&$code_blocks, &$cb_idx) {
            $lang  = $m[1] !== '' ? ' class="language-' . htmlspecialchars($m[1]) . '"' : '';
            $code  = htmlspecialchars($m[2]);
            $key   = "%%CODEBLOCK_{$cb_idx}%%";
            $code_blocks[$key] = "<pre><code{$lang}>{$code}</code></pre>";
            $cb_idx++;
            return "\n{$key}\n";
        },
        $text
    );

    $lines  = explode("\n", $text);
    $out    = [];
    $in_ul  = false;
    $in_ol  = false;

    $close_lists = function () use (&$in_ul, &$in_ol, &$out) {
        if ($in_ul) { $out[] = '</ul>'; $in_ul = false; }
        if ($in_ol) { $out[] = '</ol>'; $in_ol = false; }
    };

    foreach ($lines as $line) {
        // コードブロックプレースホルダ
        $trimmed = trim($line);
        if (isset($code_blocks[$trimmed])) {
            $close_lists();
            $out[] = $code_blocks[$trimmed];
            continue;
        }

        // 生 HTML タグ行はそのまま出力（div / details / summary / img など）
        if (preg_match('/^<\/?(?:div|details|summary|img|br|hr|table|thead|tbody|tr|td|th|a\b)/i', $trimmed)) {
            $out[] = $line;
            continue;
        }

        // 水平線
        if (preg_match('/^(?:\*{3,}|-{3,}|_{3,})$/', $trimmed)) {
            $close_lists();
            $out[] = '<hr>';
            continue;
        }

        // 見出し（先頭スペースを許容）
        if (preg_match('/^\s*(#{1,6})\s+(.+)$/', $line, $m)) {
            $close_lists();
            $level  = strlen($m[1]);
            $id     = preg_replace('/[^\w\-]/', '', str_replace(' ', '-', strtolower(strip_tags($m[2]))));
            $out[]  = "<h{$level} id=\"{$id}\">" . inline_md($m[2]) . "</h{$level}>";
            continue;
        }

        // 番号なしリスト
        if (preg_match('/^[-*]\s+(.+)$/', $line, $m)) {
            if ($in_ol) { $out[] = '</ol>'; $in_ol = false; }
            if (!$in_ul) { $out[] = '<ul>'; $in_ul = true; }
            $out[] = '<li>' . inline_md($m[1]) . '</li>';
            continue;
        }

        // 番号ありリスト
        if (preg_match('/^\d+\.\s+(.+)$/', $line, $m)) {
            if ($in_ul) { $out[] = '</ul>'; $in_ul = false; }
            if (!$in_ol) { $out[] = '<ol>'; $in_ol = true; }
            $out[] = '<li>' . inline_md($m[1]) . '</li>';
            continue;
        }

        // 空行
        if ($trimmed === '') {
            $close_lists();
            $out[] = '';
            continue;
        }

        // 段落
        $close_lists();
        $out[] = '<p>' . inline_md($line) . '</p>';
    }

    $close_lists();
    return implode("\n", $out);
}

function inline_md($text)
{
    // インラインコードを先に退避
    $inlines = [];
    $ii = 0;
    $text = preg_replace_callback('/`([^`]+)`/', function ($m) use (&$inlines, &$ii) {
        $key = "%%IC{$ii}%%";
        $inlines[$key] = '<code>' . htmlspecialchars($m[1]) . '</code>';
        $ii++;
        return $key;
    }, $text);

    // 画像（リンクより前）
    $text = preg_replace_callback(
        '/!\[([^\]]*)\]\(([^\)\s]+)(?:\s+"[^"]*")?\)/',
        function ($m) {
            $alt = htmlspecialchars($m[1]);
            $src = htmlspecialchars($m[2]);
            return "<img src=\"{$src}\" alt=\"{$alt}\" style=\"max-width:100%;vertical-align:middle;\">";
        },
        $text
    );

    // リンク
    $text = preg_replace_callback(
        '/\[([^\]]+)\]\(([^\)\s]+)(?:\s+"[^"]*")?\)/',
        function ($m) {
            $href   = htmlspecialchars($m[2]);
            $ext    = strpos($m[2], 'http') === 0 ? ' target="_blank" rel="noopener"' : '';
            return "<a href=\"{$href}\"{$ext}>{$m[1]}</a>";
        },
        $text
    );

    // 太字 + 斜体
    $text = preg_replace('/\*\*\*([^*]+)\*\*\*/', '<strong><em>$1</em></strong>', $text);
    // 太字
    $text = preg_replace('/\*\*([^*]+)\*\*/', '<strong>$1</strong>', $text);
    $text = preg_replace('/__([^_]+)__/', '<strong>$1</strong>', $text);
    // 斜体
    $text = preg_replace('/\*([^*\n]+)\*/', '<em>$1</em>', $text);

    // 退避したインラインコードを戻す
    foreach ($inlines as $key => $val) {
        $text = str_replace($key, $val, $text);
    }

    return $text;
}

$body_html = md_to_html($raw_md);

// ── CGI レスポンスヘッダ（RFC 3875 §6.2.1 必須: Content-Type） ──
echo "Content-Type: text/html; charset=utf-8\r\n\r\n";
?>
<!DOCTYPE html>
<html lang="ja">
<head>
  <meta charset="UTF-8">
  <meta http-equiv="X-UA-Compatible" content="IE=edge">
  <title>README — Protocoholl.com</title>
  <base href="/">
  <link rel="icon" href="/favicon.png" type="image/png">
  <link rel="stylesheet" href="/style.css">
  <style>
    /* README コンテンツ専用スタイル */
    #readme-content {
      position: relative;
      z-index: 1;
      background: rgba(0,0,51,0.85);
      border: 3px double #00ffff;
      margin: 8px;
      padding: 24px 32px;
      line-height: 1.8;
    }
    #readme-content h1,
    #readme-content h2,
    #readme-content h3,
    #readme-content h4 {
      color: #ffff00;
      text-shadow: 0 0 8px #ffff00;
      margin: 1.4em 0 0.4em;
      border-bottom: 1px solid #333399;
      padding-bottom: 4px;
    }
    #readme-content h1 { font-size: 28px; }
    #readme-content h2 { font-size: 22px; color: #00ffff; text-shadow: 0 0 8px #00ffff; }
    #readme-content h3 { font-size: 17px; color: #ff99ff; border-bottom: none; }
    #readme-content h4 { font-size: 14px; color: #aaaaff; border-bottom: none; }
    #readme-content p  { margin: 0.6em 0; color: #ddddff; }
    #readme-content a  { color: #00ffff; text-decoration: underline; }
    #readme-content a:hover { color: #ffff00; }
    #readme-content strong { color: #ffff99; }
    #readme-content em { color: #ffccff; font-style: italic; }
    #readme-content code {
      background: #000033;
      border: 1px solid #333399;
      padding: 1px 5px;
      font-family: 'MS Gothic', monospace;
      font-size: 0.88em;
      color: #00ff99;
    }
    #readme-content pre {
      background: #000022;
      border: 1px solid #003366;
      border-left: 4px solid #00ffff;
      padding: 14px;
      overflow-x: auto;
      margin: 1em 0;
    }
    #readme-content pre code {
      background: none;
      border: none;
      padding: 0;
      font-size: 0.85em;
      color: #88ffcc;
    }
    #readme-content ul, #readme-content ol {
      margin: 0.5em 0 0.5em 1.8em;
      color: #ddddff;
    }
    #readme-content li { margin: 0.2em 0; }
    #readme-content hr {
      border: none;
      border-top: 2px solid #333399;
      margin: 1.5em 0;
    }
    #readme-content img { max-width: 100%; vertical-align: middle; }
    #readme-content details {
      background: rgba(0,0,60,0.6);
      border: 1px solid #336699;
      padding: 8px 14px;
      margin: 0.8em 0;
    }
    #readme-content summary {
      cursor: pointer;
      color: #ffff00;
      font-weight: bold;
    }
    #readme-content div[align="center"] { text-align: center; }

    /* ヘッダのホームリンク */
    #home-link {
      display: inline-block;
      margin-top: 8px;
      padding: 4px 14px;
      background: #000033;
      border: 2px solid #00ffff;
      color: #00ffff;
      text-decoration: none;
      font-size: 13px;
      font-weight: bold;
      letter-spacing: 2px;
      transition: all 0.1s;
    }
    #home-link:hover {
      background: #000066;
      border-color: #ffff00;
      color: #ffff00;
      box-shadow: 0 0 10px #ffff00;
    }
  </style>
</head>
<body>

<!-- ===== 星パーティクル canvas ===== -->
<canvas id="starCanvas" style="position:fixed;top:0;left:0;width:100%;height:100%;pointer-events:none;z-index:0;"></canvas>

<!-- ===== ヘッダー ===== -->
<div id="header">
  <div id="header-inner">
    <div id="title-main">プロトコル飲酒.com</div>
    <div id="subtitle">〜 インターネットの果てへようこそ 〜</div>
    <a id="home-link" href="/">★ ホームへ戻る ★</a>
  </div>
</div>

<!-- ===== 流れるテキスト ===== -->
<div id="marquee-wrap">
  <span class="marquee-text">
    ★ README — webserv について ★
    &nbsp;&nbsp;&nbsp;&nbsp;
    ☆ HTTP/1.0 Server written in C++98 ☆
    &nbsp;&nbsp;&nbsp;&nbsp;
    ★ 42 Tokyo — プロトコル飲酒.com チーム ★
    &nbsp;&nbsp;&nbsp;&nbsp;
    ☆ RFC 3875 CGI/1.1 準拠 ☆
    &nbsp;&nbsp;&nbsp;&nbsp;
  </span>
</div>

<!-- ===== README コンテンツ ===== -->
<div id="readme-content">
<?php echo $body_html; ?>
</div>

<!-- ===== フッター ===== -->
<div id="footer">
  <div>Copyright &copy; 2001-2026 Protocoholl.com All Rights Reserved.</div>
  <div style="margin-top:4px;">
    <a href="/">★ ホームへ戻る ★</a>
    &nbsp;&nbsp;|&nbsp;&nbsp;
    当サイトへのリンクはフリーです。相互リンク大歓迎！
  </div>
</div>

<!-- ===== JavaScript ===== -->
<script>
// ────── 星パーティクル ──────
(function() {
  var canvas = document.getElementById('starCanvas');
  var ctx = canvas.getContext('2d');
  function resize() { canvas.width = window.innerWidth; canvas.height = window.innerHeight; }
  resize();
  window.addEventListener('resize', resize);
  var colors = ['#ff0000','#ff7700','#ffff00','#00ff00','#00ffff','#0000ff','#ff00ff','#ffffff'];
  var stars = [];
  for (var i = 0; i < 120; i++) {
    stars.push({
      x: Math.random() * window.innerWidth,
      y: Math.random() * window.innerHeight,
      r: Math.random() * 2 + 0.5,
      vx: (Math.random() - 0.5) * 0.6,
      vy: (Math.random() - 0.5) * 0.6,
      color: colors[Math.floor(Math.random() * colors.length)],
      alpha: Math.random() * 0.7 + 0.3,
      phase: Math.random() * Math.PI * 2
    });
  }
  var t = 0;
  function draw() {
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    t += 0.02;
    for (var i = 0; i < stars.length; i++) {
      var s = stars[i];
      s.x += s.vx; s.y += s.vy;
      if (s.x < 0) s.x = canvas.width;
      if (s.x > canvas.width) s.x = 0;
      if (s.y < 0) s.y = canvas.height;
      if (s.y > canvas.height) s.y = 0;
      var a = s.alpha * (0.5 + 0.5 * Math.sin(t + s.phase));
      ctx.save();
      ctx.globalAlpha = a;
      ctx.fillStyle = s.color;
      ctx.shadowColor = s.color;
      ctx.shadowBlur = 6;
      ctx.beginPath();
      ctx.arc(s.x, s.y, s.r, 0, Math.PI * 2);
      ctx.fill();
      ctx.restore();
    }
    requestAnimationFrame(draw);
  }
  draw();
})();

// ────── マウスカーソルに★が追従する ──────
(function() {
  var TRAIL_LEN = 12;
  var trail = [];
  var colors = ['#ff0000','#ff7700','#ffff00','#00ff00','#00ffff','#ff00ff'];
  for (var i = 0; i < TRAIL_LEN; i++) {
    var el = document.createElement('div');
    el.style.cssText = [
      'position:fixed','pointer-events:none','z-index:9999',
      'width:10px','height:10px','font-size:12px','line-height:10px',
      'text-align:center','user-select:none','transition:opacity 0.3s',
      'color:' + colors[i % colors.length]
    ].join(';');
    el.textContent = '★';
    document.body.appendChild(el);
    trail.push({ el: el, x: -100, y: -100 });
  }
  var mouseX = -100, mouseY = -100;
  document.addEventListener('mousemove', function(e) { mouseX = e.clientX; mouseY = e.clientY; });
  function updateTrail() {
    trail[0].x = mouseX; trail[0].y = mouseY;
    for (var i = 1; i < TRAIL_LEN; i++) {
      trail[i].x += (trail[i-1].x - trail[i].x) * 0.4;
      trail[i].y += (trail[i-1].y - trail[i].y) * 0.4;
    }
    for (var j = 0; j < TRAIL_LEN; j++) {
      trail[j].el.style.left  = (trail[j].x - 5) + 'px';
      trail[j].el.style.top   = (trail[j].y - 5) + 'px';
      trail[j].el.style.opacity = 1 - j / TRAIL_LEN;
    }
    requestAnimationFrame(updateTrail);
  }
  updateTrail();
})();

// ────── ランダムに画面上を動く★ ──────
(function() {
  var emojis = ['★','☆','♪','♡','◆','●'];
  function spawnStar() {
    var el = document.createElement('div');
    el.className = 'float-star';
    el.textContent = emojis[Math.floor(Math.random() * emojis.length)];
    el.style.left = (Math.random() * 100) + 'vw';
    el.style.color = ['#ff0000','#ffff00','#00ff00','#00ffff','#ff00ff'][Math.floor(Math.random() * 5)];
    var dur = 4 + Math.random() * 6;
    el.style.animationDuration = dur + 's';
    el.style.animationDelay = (Math.random() * dur) + 's';
    el.style.fontSize = (12 + Math.random() * 16) + 'px';
    document.body.appendChild(el);
    setTimeout(function() { if (el.parentNode) el.parentNode.removeChild(el); }, (dur + 2) * 1000);
  }
  setInterval(spawnStar, 600);
})();
</script>

</body>
</html>
