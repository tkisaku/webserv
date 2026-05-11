# Server Module
Serverモジュールは以下のような依存関係を持つ
- Server
	- Poller
	- ConncectionManager
		- Connection
			- HttpRequestParser
			- HttpRequest
			- HttpResponseBuilder
			- HttpResponse
			- HttpStatusCode
	- Config
	- Logger


主となる処理はソケットの種類とConnectionの状態によって分岐する以下の5つ
- accept_new_connection
- process_recieving_request
- process_sending_response
- process_writing_cgi
- process_reading_cgi
- 
## テストース
異常発生時の対応は３つに分類。すべてstd::runtime_errorを投げる。
- Fatal(サーバーのリソースをすべて開放し、ループを止めプロセスを終了する)
- Disconnect(以上が発生したセッションのみクローズして復旧する)
- JustLog(ログだけ出す)
> HTTPプロトコル上のエラーはサーバーエラーとみなさずHTTPErrorクラスで対処

### Constructer
**正常系**
- Poller, ConncectionManager, Configを初期化し、Configファイルから取得したポートをソケットにつなぎ、bind, listenする。ついでに[socket_fd:port_number]の辞書を作成する。

**異常系**
- Pollerコンストラクタからthrowされる → Fatal Error
- socket, setsockopt, bind, listenシステムコールが失敗する 

### accept_new_connection
**正常系**
- 
**異常系**

### process_recieving_request
**正常系**

**異常系**

### process_sending_response
**正常系**

**異常系**

### process_writing_cgi
**正常系**

**異常系**

### process_reading_cgi
**正常系**

**異常系**



