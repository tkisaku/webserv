# WebservのConfigの外部設計詳細

## 文法

基本的にJSON(RFC
8259)で記述されます。ただしエスケープ文字は対応していません。また文字コードはASCIIのみです。

## ディレクティブ一覧

以下のフォーマットで記述されること

| ディレクティブ名       | 許容する型                 | コンテンツ  | キーグループ | nullable | 備考                                                                                                                      |
| ---------------------- | -------------------------- | ----------- | ------------ | -------- | ------------------------------------------------------------------------------------------------------------------------- |
| root                   | Object                     |             | 0            |          |                                                                                                                           |
| "servers"              | Array(Object)              | root        | 1            |          |                                                                                                                           |
| "server_name"| String | "servers"| 2 || 今回は、一つのサーバーに対し複数のホスト名は設定できない|
| "listens"              | Array(Number)              | "servers"   | 2            |          | 値はポート番号を表す。重複は許容しない。異なるサーバー間での競合も許容しない                                              |
| "error_pages"          | Object(status_code:String) | "servers"   | 2            |          | error_status_code:Stringのvalueはエラーページのファイルパス。指定のないコードに対してはサーバー側で用意したページを投げる |
| "locations"            | Array(Object)              | "servers"   | 2            |          |                                                                                                                           |
| "path"                 | String                     | "locations" | 3, 4         |          |                                                                                                                           |
| "methods"              | Array(String)              | "locations" | 3            |          |                                                                                                                           |
| "root"                 | String                     | "locations"  | 3            |          |                                                                                                                           |
| "index"                | String                     | "locations"  | 3            | O        | nullならばディレクトリ一覧が見れる                                                                                        |
| "client_max_body_size" | Number                     | "locations"   | 3            |          |                                                                                                                           |
| "upload_store"         | String                     | "locations" | 3            | O        | nullならPOSTできない                                                                                                      |
| "cgi"                  | Object(extention:String)   | "locations" | 3            | O        | デフォルトはCGIを受け付けない                                                                                             |
| "redirect"             | Object                     | "locatins"  | 4            | 0        |                                                                                                                           |
| "code"                 | Number                     | "redirect"  | 5            |          |                                                                                                                           |
| "url"                  | String                     | "redirect"  | 5            |          |                                                                                                                           |
|                        |                            |             |              |          |                                                                                                                           |

## 各ディレクティブごとの仕様詳しく

### 共通

- JSONの仕様に則り、同一オブジェクト内のキーの重複は認められません。
- ディレクティブの順番も仕様できていされている順番でないとエラーにします。
- ディレクティブを省略することもできません。
- 配列の各要素はすべて同じ種類のJSONValueである必要があります。

### root

- ルートにおくことができるのはJSONObjectのみとします。
- またそのキーは"servers"のみが許容されます。

### "servers"

- 各ホストの情報を表すObjectの配列で記述されます。
- 要素0は認められません。
- 各Object要素の中で許容されるキーは以下の４つのみです。それ以外は許容されません。
  - "server_name"
  - "listens"
  - "error_pages"
  - "locations"

### server_name
- ホスト名を表す文字列
- 空文字は認めない。

### "listens"

- 「network interface:port」の形でリッスン先を表す文字列の配列です。
<!--- データの重複は認められません。また他のホストとの重複も認められません。-->
- 要素0は認められません。
- ネットワークインターフェースは以下のIPアドレスのフォーマットに則っている必要があります
	- 必ずピリオドで区切られた4つの数字のブロックであること
	- 各ブロックの数値は、8ビットで表現できる 0 〜 255 の間であること
	- 半角数字（0-9）とピリオド（.）のみで構成されていること(半角スペースやアルファベット、全角文字は不可。)
	- 無駄なゼロの禁止（注意！）: 192.168.01.001 のように、数字の頭に余計な 0 をつけてはいけません
- ポート番号は1024<=port<=65535の範囲の整数(今回は特権ポートや0は使わない)。

### "error_pages"

- 各メンバが「ステータスコード：ファイルパス」を表すObject型。キーはステータスコードを表す文字列。ファイルパスも文字列。
- ステータスコードは400<=std::atoi(status_code)<= 599
- 指定がないコードが発生した場合とエラーページのファイルが存在しないときは、サーバーに組み込まれたデフォルトのHTMLを返す。

### "locations"

- リクエストURLのパスごとに対応したサーバーの振る舞いを規定するObjectの配列で規定する
- 要素0は認められません。
- 各要素の中で指定できるキーは以下のみ。
  - "path"
  - "methods"
  - "root" nullabe
  - "index" nullabe
  - "client_max_body_size"
  - "upload_store" nullabe
  - "cgi" nullabe
  - "redirect" nullabe
- nullableと記載のあるディレクティブは文字列の代わりにnullを指定できる。
- 裏仕様:空文字("cgi"の場合は空のオブジェクト)でもnullを表現できる。
- "root"と"redirect"は必ずどちらか片方のみが設定されていなければならない。

### "path"

- URLのパス部分を表す文字列

### "methods"

- 文字列の配列。
- 許容されるHTTPリクエストメソッド
- "GET", "POST",
  "DELETE"の中で複数も可。指定なし(全メソッド不可)や重複指定は不可。

### "root"

- そのロケーションのURLのルートディレクトリに対応するサーバー側のディレクトリパス

### "index"

- ディレクトリのみが指定された時、デフォルトで返すファイル。
- nullable。nullならばディレクトリ一覧を見れる。

### "client_max_body_size"

- 許容できるContent-Lengthの最大値。正の整数で、単位はbyte。
- MAX_CLIENT_MAX_BODY_SIZE(現状は10<<20)を上限とし、オーバーしたら弾く。

### "upload_store"

- POSTメソッドで送られたデータの保存先のディレクトリパス
- nullable。nullならばPOSTされてもデータを保存しない(その場合のレスポンスコードは未定)

### "cgi"

- extention:execute_pathで拡張子を表すキーとその実行パスを表す文字列のObject(ex.
  ".cgi":"/usr/bin/cgi-php")
- nullableでnullならCGIリクエストがきてもなにもしない。(その場合のレスポンスコードは未定)

### "redirect"

- 以下のキーを許容するObject
  - "code"
  - "url"

### "code"

- リダイレクト時のステータスコード。301,302,303,307,308のみ

### "url"

- リダイレクト先のパス
