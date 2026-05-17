### 前提事項:エラーの種類の定義
異常発生時の対応は３つに分類。すべてstd::runtime_errorを投げる。
- System(サーバーのリソースをすべて開放し、ループを止めプロセスを終了する)
- Connection(以上が発生したセッションのみクローズして復旧する)
- JustLog(ログだけ出す)
> HTTPプロトコル上のエラーはサーバーエラーとみなさずHTTPErrorクラスで対処

# Poller
Pollerは依存関係を持たない  

主となる処理は大きく分けると以下の2つ  
- add, remove, modify
- poll

## テストース
### Constructer

**正常系**
- epoll_fdを生成する

**異常系**
- epoll_create1が失敗->System

## add, remove, modify

**正常系**
- fdと監視イベントが正しく登録(または除外)される

**異常系**
- epoll_ctlがメモリ不足で失敗(errno == ENOMEM)->System

### poll

**正常系**
- イベントが発火したfdがvector<int>で返される

**異常系**
- epoll_waitがシグナルで止められる（errno == EINTR）->System
	> もしかするとこれは投げられないかもしれない（SIGINTとかだったらデフォルトでプロセス止まるので。）

# Server Module
Serverモジュールは以下のような依存関係を持つ
- Server
	- Poller
	- ConncectionManager
		- Connection
			- HTTPRequestParser
			- HTTPRequest
			- HTTPResponseBuilder
			- HTTPResponse
			- HTTPStatusCode
	- Config
	- Logger

- 依存先から例外が投げられる可能性もあるが、それらは「前提事項:エラーの種類の定義」に則っているという認識なので特には気にしなくて良い。

主となる処理はソケットの種類とConnectionの状態によって分岐する以下の5つ
- accept_new_connection
- process_recieving_request
- process_sending_response
- process_writing_cgi
- process_reading_cgi


## テストース

### Constructer
**正常系**
- Poller, ConncectionManager, Configを初期化し、Configファイルから取得したポートをソケットにつなぎ、bind, listenする。ついでに[socket_fd:port_number]の辞書を作成する。

**異常系**
- socket, setsockopt, bind, listenシステムコールが失敗する → System(それまでに確保したlisten_fdをloseする)

以下の処理はIOイベント発生後に発火したfd(またはConnection)を特定してから呼ばれる

### accept_new_connection
> READイベント

**正常系**
- 発火したfdをacceptし、新しいfdを生成。fcntlでノンブロッキングをセットし、Connectionオブジェクトをnew。Pollerにaddする

**異常系**
- acceptが失敗->JustLog
- fcntlが失敗->Connection
- newが失敗->System

### process_recieving_request
> READイベント
**正常系**
- recv → parse_request → throw HTTPError → build_error_response → modify(WRITE)
- recv → parse_request → build_response → throw HTTPError → build_error_response → modify(WRITE)
- recv → parse_request → build_response → (is_cgi == false) → modify(WRITE)
- recv → parse_request → build_response → (is_cgi == true) → builder.launch_cgi -> =add

**異常系**
- recvが失敗

### process_sending_response
> WRITEイベント
**正常系**

**異常系**
- writeが失敗

### process_writing_cgi
> WRITEイベント
**正常系**


**異常系**
- readが失敗

### process_reading_cgi
> READイベント
**正常系**

**異常系**
- sendが失敗







