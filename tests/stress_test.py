#!/bin/python3
import random
from locust import HttpUser, task, constant

class WebServerTestUser(HttpUser):
    host = "http://localhost:8080"
    # 引き続きノンストップ爆撃仕様
    wait_time = constant(0)
	
    # -------------------------------------------------------------------------
    # 1. ポート 8080: 通常の静的ファイル配信 (存在するもの/しないもの)
    # -------------------------------------------------------------------------
    @task(5)  # 重み(頻度):高
    def test_port_8080(self):
        # ターゲットにするURLのリスト
        urls = [
            "/",                          # index.html にいくはず
            "/index.html",
            "/postable.html",
        ]
        url = random.choice(urls)
        # 8080番ポートへリクエスト
        self.client.get(f"http://localhost:8080{url}", name="[8080] Static HTML")

    # -------------------------------------------------------------------------
    # 2. ポート 8081: インデックスなし (ルートにアクセスするとどうなるか)
    # -------------------------------------------------------------------------
    @task(2)
    def test_port_8081(self):
        urls = [
            "/",                          # indexがnullなので403か404かディレクトリリスティングか
            "/index.html"                 # 直接指定ならいけるはず
        ]
        url = random.choice(urls)
        self.client.get(f"http://localhost:8081{url}", name="[8081] No Index Config")

    # -------------------------------------------------------------------------
    # 3. ポート 8082: CGI 実行テスト
    # -------------------------------------------------------------------------
    @task(3)
    def test_port_8082(self):
        payload = {
            "message": "hello_webserv"
        }
        # 存在するCGIスクリプトをランダムに叩く
        self.client.get(
            "http://localhost:8082/post_hello.py", 
            name="[8082] POST to CGI (post_hello.py)"
        )

    # -------------------------------------------------------------------------
    # 4. ポート 8083: アップロード用ディレクトリ
    # -------------------------------------------------------------------------
    @task(2)
    def test_port_8083(self):
        # ルートからファイルをGETしてみる、あるいは存在しないものを叩く
        payload = {
            "message": "hello_webserv"
        }
        self.client.post(
            "http://localhost:8083/uploads", 
            data=payload, 
            name="[8083] POST to /uploads (Save File)"
        )

    # -------------------------------------------------------------------------
    # 5. ポート 8084: リダイレクトテスト (303 Redirect)
    # -------------------------------------------------------------------------
    @task(3)
    def test_port_8084(self):
        # "/" にアクセスすると /redirect_to へ 303 リダイレクトされる設定
        # Locustはデフォルトでリダイレクトを自動追跡(Follow)します
        self.client.get("http://localhost:8084/", name="[8084] 303 Redirect -> /redirect_to")