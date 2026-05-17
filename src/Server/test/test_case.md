# イベントループのテストを目的としたクライアントリクエスト及びクライアントの振る舞いののテストケース

## 正常系
- 接続後、即座に正しいHTTPリクエストを送信。レスポンスを全受信して閉じる。
- 静的ページ
	- GET
	- POST
	- DELETE
- CGI
	- GET
	- POST

## 異常系・準正常系
- 低速なリクエスト送信（タイムアウトにならない範囲）
- リクエスト送信のタイムアウト
- リクエスト送信中のクライアント側のshutdown(sock_fd, SHUT_WR)やclose(sock_fd)やプロセス終了(サーバーではrecv()でEOFを受け取る)
- 低速なレスポンス受信（受信バッファをわざと満杯にして読み込みを止める）
- レスポンス受信中のタイムアウト
- レスポンス受信中のクライアント側のshutdown(sock_fd, SHUT_WR)やclose(sock_fd)やプロセス終了(サーバーではrecv()でEOFを受け取る)
- 空接続(接続（connect()）だけを成立させ、何も送らず維持)
- 巨大リクエスト(無限に続く、あるいは何GBもあるリクエストを送りつける)
- 1つのコネクションで、最初のレスポンスを待たずにリクエストを連続で50個など大量に送りつける。
- CGIの実行完了（レスポンス）を待たずにクライアントが close()
- CGIが無限にデータを返し続ける

## 負荷テスト
- 大量クライアント(システム上限異常のFD数)
- C10K問題（大量同時接続）
- コネクションの超高速な使い捨て([接続 ➔ 1行送信 ➔ 即切断] を猛烈なスピードで繰り返す。)

```
./test/
	positive_test/
		static_file/
			GET/
				static_get.py
			POST/
				static_post.py
			DELETE/
				static_delete.py
		CGI/
			GET/
				cgi_get.py
			POST/
				cgi_post.py
	negative_test/
		recieving_request/
			slow_request_transmission.py
			timeout_request_transmission.py
			halfway_request_transmission.py
			idle_connection.py
			huge_request.py
			endless_request.py
		io_cgi/
			close_connection_while_cgi.py
			endless_body_cgi.py
			timeout_cgi.py
		sending_response/
			slow_response_reception.py
			timeout_response_reception.py
			halfway_response_reception.py
	stress_test/
		large_number_clients.py
		over_limit_number_clients.py
		high_churn_clients.py
```
