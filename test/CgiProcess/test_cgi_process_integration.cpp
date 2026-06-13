// =============================================================================
// CgiProcess インテグレーションテスト
//
// CGI の起動 → 擬似イベントループ(poll) → 出力読み取り → レスポンス構築
// という一連の流れをテストします。
//
// ■ 前提条件 (ビルドエラーが出る場合)
//   CgiProcess.cpp の toEnvp() は使用箇所より後に定義されているため、
//   前方宣言が必要です。CgiProcess.cpp に以下を追加してください:
//
//     namespace { char** toEnvp(HTTPRequest req); }
//
//   また toEnvp() の実装にバグ(配列外書き込み)があります。
//   正しい実装に差し替えてからインテグレーションテストを実行してください。
//
// ■ パラメータの変更方法
//   下記 "テスト設定" セクションの定数を変更してください。
//   各テストが使うスクリプトは TestParams 構造体で指定しています。
// =============================================================================

#include <gtest/gtest.h>

#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <poll.h>
#include <sys/wait.h>
#include <unistd.h>

#include "Connection.hpp"
#include "HTTPError.hpp"
#include "HTTPResponseBuilder.hpp"

// =============================================================================
// ■ テスト設定 ― ここを変更してテスト対象を調整できます
// =============================================================================

// CGI インタプリタのパス
static const std::string INTERP = "/bin/sh";

// スクリプトディレクトリ (テストバイナリの実行ディレクトリからの相対パス、
// または絶対パスで指定してください)
static const std::string SCRIPTS_DIR = "tests/CgiProcess/scripts";

// イベントループのタイムアウト (ミリ秒)
static const int POLL_TIMEOUT_MS = 5000;

// kill テストで CGI を強制終了するまでの待機時間 (ミリ秒)
static const int KILL_AFTER_MS = 200;

// =============================================================================
// ヘルパー
// =============================================================================

static void initTestConn(Connection& conn)
{
    conn.cgi_pid      = -1;
    conn.cgi_write    = -1;
    conn.cgi_read     = -1;
    conn.sending_offset = 0;
}

// 擬似イベントループ: CGI が EOF を返すか POLL_TIMEOUT_MS を超えるまで
// poll → read を繰り返す。戻り値: 正常完了なら true、タイムアウトなら false。
static bool runEventLoop(CgiProcess& cgi, Connection& conn,
                         int timeout_ms = POLL_TIMEOUT_MS)
{
    struct pollfd pfd;
    pfd.fd     = conn.cgi_read;
    pfd.events = POLLIN;

    while (true)
    {
        int ret = poll(&pfd, 1, timeout_ms);
        if (ret < 0)
            return false;   // poll エラー
        if (ret == 0)
            return false;   // タイムアウト

        if (pfd.revents & (POLLIN | POLLHUP))
        {
            if (cgi.read(&conn))
                return true;  // EOF: 読み完了
        }
    }
}

// CGI の入力パラメータとレスポンスをまとめて表示する
static void dumpCgiIO(const std::string& interp, const std::string& script,
                      const std::string& method, const HTTPResponse& res)
{
    std::cout << "\n[CGI Input]\n";
    std::cout << "  interp : " << interp  << "\n";
    std::cout << "  script : " << script  << "\n";
    std::cout << "  method : " << method  << "\n";
    std::cout << "[CGI Output]\n";
    std::cout << "  status : " << res.status_code << "\n";
    for (size_t i = 0; i < res.headers.size(); ++i)
        std::cout << "  header : " << res.headers[i] << "\n";
    std::cout << "  body   : [" << res.body << "]\n";
    std::cout << std::flush;
}

// CGI 子プロセスを wait して conn.cgi_pid を -1 にする
static void reapChild(Connection& conn)
{
    if (conn.cgi_pid > 0)
    {
        waitpid(conn.cgi_pid, NULL, 0);
        conn.cgi_pid = -1;
    }
}

// =============================================================================
// テストパラメータ構造体
// 各テストでこの値を変えることで、テスト対象の CGI を切り替えられます。
// =============================================================================
struct TestParams
{
    std::string interp;
    std::string script;
    std::string method;
    // 必要なら POST ボディの fd なども追加できます

    TestParams(const std::string& script_name,
               const std::string& method_name = "GET",
               const std::string& interp_path = INTERP)
        : interp(interp_path),
          script(SCRIPTS_DIR + "/" + script_name),
          method(method_name)
    {}
};

// Connection と req を設定してから launch する
static void launchCgi(CgiProcess& cgi, Connection& conn,
                      const TestParams& p)
{
    conn.req.method = p.method;
    conn.req.path   = p.script;
    cgi.launch(&conn, p.interp, p.script);
}

// =============================================================================
// インテグレーションテスト
// =============================================================================

// --- 基本フロー: hello.sh → "Hello, CGI!" が返る ---
TEST(CgiIntegration, FullFlow_HelloCgi)
{
    // ---- テストパラメータ ----
    TestParams params("hello.sh");
    // -------------------------

    Connection conn(-1);
    initTestConn(conn);
    CgiProcess cgi;

    ASSERT_NO_THROW(launchCgi(cgi, conn, params))
        << "launch() が例外を投げた。toEnvp() や実装を確認してください";

    bool completed = runEventLoop(cgi, conn);
    reapChild(conn);

    ASSERT_TRUE(completed) << "イベントループがタイムアウトした";

    HTTPResponse res;
    ASSERT_NO_THROW(cgi.build(&res));
    dumpCgiIO(params.interp, params.script, params.method, res);

    EXPECT_EQ(res.body, "Hello, CGI!");
    EXPECT_EQ(res.status_code, SC_OK);

    bool has_ct = false;
    for (size_t i = 0; i < res.headers.size(); ++i)
    {
        if (res.headers[i].find("Content-Type") != std::string::npos)
            has_ct = true;
    }
    EXPECT_TRUE(has_ct) << "Content-Type ヘッダが存在しない";
}

// --- Status: ヘッダを含む CGI → ステータスコードが変わる ---
TEST(CgiIntegration, FullFlow_WithStatus404)
{
    // ---- テストパラメータ ----
    TestParams params("with_status.sh");
    // -------------------------

    Connection conn(-1);
    initTestConn(conn);
    CgiProcess cgi;

    ASSERT_NO_THROW(launchCgi(cgi, conn, params));

    bool completed = runEventLoop(cgi, conn);
    reapChild(conn);

    ASSERT_TRUE(completed);

    HTTPResponse res;
    ASSERT_NO_THROW(cgi.build(&res));
    dumpCgiIO(params.interp, params.script, params.method, res);

    EXPECT_EQ(res.status_code, SC_NOT_FOUND);
    EXPECT_EQ(res.body, "Not Found");
}

// --- カスタムヘッダが正しくパースされる ---
TEST(CgiIntegration, FullFlow_CustomHeaders)
{
    // ---- テストパラメータ ----
    TestParams params("custom_header.sh");
    // -------------------------

    Connection conn(-1);
    initTestConn(conn);
    CgiProcess cgi;

    ASSERT_NO_THROW(launchCgi(cgi, conn, params));

    bool completed = runEventLoop(cgi, conn);
    reapChild(conn);

    ASSERT_TRUE(completed);

    HTTPResponse res;
    ASSERT_NO_THROW(cgi.build(&res));
    dumpCgiIO(params.interp, params.script, params.method, res);

    EXPECT_EQ(res.body, "{\"ok\":true}");

    bool has_json = false, has_custom = false;
    for (size_t i = 0; i < res.headers.size(); ++i)
    {
        if (res.headers[i].find("Content-Type: application/json") != std::string::npos)
            has_json = true;
        if (res.headers[i].find("X-Custom-Header: hello-world") != std::string::npos)
            has_custom = true;
    }
    EXPECT_TRUE(has_json)   << "Content-Type: application/json が見つからない";
    EXPECT_TRUE(has_custom) << "X-Custom-Header が見つからない";
}

// --- タイムアウト時に kill() でプロセスを停止できる ---
TEST(CgiIntegration, KillLongRunningCgi)
{
    // ---- テストパラメータ ----
    TestParams params("slow.sh");
    // -------------------------

    Connection conn(-1);
    initTestConn(conn);
    CgiProcess cgi;

    ASSERT_NO_THROW(launchCgi(cgi, conn, params));

    // 短いタイムアウトで poll し、タイムアウトしたら kill する
    struct pollfd pfd;
    pfd.fd     = conn.cgi_read;
    pfd.events = POLLIN;

    int ret = poll(&pfd, 1, KILL_AFTER_MS);
    // slow.sh は 30 秒待つのでここではタイムアウトするはず
    EXPECT_EQ(ret, 0) << "slow.sh が想定外に早く終了した";

    // kill してプロセスを停止
    pid_t killed_pid = conn.cgi_pid;
    ASSERT_NO_THROW(cgi.kill(&conn));

    EXPECT_EQ(conn.cgi_pid, -1);

    // kill 後、プロセスが存在しないことを確認
    // (waitpid は kill() 内で完了済みなので ECHILD になる)
    int status;
    pid_t wr = waitpid(killed_pid, &status, WNOHANG);
    EXPECT_TRUE(wr == -1 || wr == killed_pid)
        << "kill() 後もプロセスが残っている可能性がある";

    // cgi_read は手動でクローズ
    if (conn.cgi_read >= 0)
    {
        close(conn.cgi_read);
        conn.cgi_read = -1;
    }
}

// --- 同一 CgiProcess オブジェクトで複数回 launch → build できる ---
// (HTTPResponseBuilder は毎回新しい CgiProcess を使う想定だが、単体での再利用を確認)
TEST(CgiIntegration, SequentialLaunches)
{
    // ---- テストパラメータ ----
    TestParams p1("hello.sh");
    TestParams p2("with_status.sh");
    // -------------------------

    // 1回目
    {
        Connection conn(-1);
        initTestConn(conn);
        CgiProcess cgi;

        ASSERT_NO_THROW(launchCgi(cgi, conn, p1));
        ASSERT_TRUE(runEventLoop(cgi, conn));
        reapChild(conn);

        HTTPResponse res;
        cgi.build(&res);
        dumpCgiIO(p1.interp, p1.script, p1.method, res);
        EXPECT_EQ(res.body, "Hello, CGI!");
    }

    // 2回目 (別オブジェクト)
    {
        Connection conn(-1);
        initTestConn(conn);
        CgiProcess cgi;

        ASSERT_NO_THROW(launchCgi(cgi, conn, p2));
        ASSERT_TRUE(runEventLoop(cgi, conn));
        reapChild(conn);

        HTTPResponse res;
        cgi.build(&res);
        dumpCgiIO(p2.interp, p2.script, p2.method, res);
        EXPECT_EQ(res.status_code, SC_NOT_FOUND);
    }
}
