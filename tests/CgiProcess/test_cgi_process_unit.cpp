// =============================================================================
// CgiProcess ユニットテスト
// =============================================================================

#include <gtest/gtest.h>

#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

#include "Connection.hpp"
#include "HTTPError.hpp"
#include "HTTPResponseBuilder.hpp"

// -----------------------------------------------------------------------------
// テスト用ヘルパー: Connection を安全に初期化する
// (Connection コンストラクタは cgi_pid 等を初期化しないため必須)
// -----------------------------------------------------------------------------
static void initTestConn(Connection& conn)
{
    conn.cgi_pid      = -1;
    conn.cgi_write    = -1;
    conn.cgi_read     = -1;
    conn.sending_offset = 0;
}

// -----------------------------------------------------------------------------
// テストフィクスチャ: パイプを使って launch() なしで read()+build() をテストする
//
// 使い方:
//   1. feed(data)   : パイプの書き込み端に CGI 出力を書く
//   2. closeWrite() : 書き込み端を閉じる (EOF を発生させる)
//   3. readAll()    : read() を EOF まで繰り返す
//   4. ASSERT/EXPECT で build() の結果を検証する
// -----------------------------------------------------------------------------
class CgiPipeTest : public ::testing::Test
{
protected:
    CgiProcess cgi_;
    Connection conn_;
    int        pipe_wr_;

    CgiPipeTest() : conn_(-1), pipe_wr_(-1) {}

    void SetUp() override
    {
        initTestConn(conn_);
        int fds[2];
        ASSERT_EQ(pipe(fds), 0);
        conn_.cgi_read = fds[0];
        pipe_wr_       = fds[1];
        // 読み込み端を非ブロッキングにする (CgiProcess::read() と同じ条件)
        fcntl(conn_.cgi_read, F_SETFL, O_NONBLOCK);
    }

    void TearDown() override
    {
        if (conn_.cgi_read >= 0)
        {
            close(conn_.cgi_read);
            conn_.cgi_read = -1;
        }
        if (pipe_wr_ >= 0)
        {
            close(pipe_wr_);
            pipe_wr_ = -1;
        }
    }

    // パイプに CGI 出力を書き込む
    void feed(const std::string& data)
    {
        if (!data.empty())
        {
            ssize_t n = write(pipe_wr_, data.data(), data.size());
            (void)n;
        }
    }

    // 書き込み端を閉じて EOF を発生させる
    void closeWrite()
    {
        if (pipe_wr_ >= 0)
        {
            close(pipe_wr_);
            pipe_wr_ = -1;
        }
    }

    // EOF になるまで read() を繰り返す。戻り値: 正常に完了したか
    bool readAll(int max_iter = 2000)
    {
        for (int i = 0; i < max_iter; ++i)
        {
            if (cgi_.read(&conn_))
                return true;
        }
        return false;
    }

    // CGI 出力をまとめて投入して readAll() まで行う便利メソッド
    bool feedAndReadAll(const std::string& data)
    {
        feed(data);
        closeWrite();
        return readAll();
    }
};

// =============================================================================
// build() のテスト群
// =============================================================================

// --- 基本: ヘッダ + 空行 + ボディ ---
TEST_F(CgiPipeTest, Build_BasicHeadersAndBody)
{
    ASSERT_TRUE(feedAndReadAll("Content-Type: text/plain\r\n\r\nHello, CGI!"));

    HTTPResponse res;
    cgi_.build(&res);

    EXPECT_EQ(res.body, "Hello, CGI!");
    EXPECT_EQ(res.status_code, SC_OK);

    bool has_ct = false, has_cl = false;
    for (size_t i = 0; i < res.headers.size(); ++i)
    {
        if (res.headers[i].find("Content-Type: text/plain") != std::string::npos)
            has_ct = true;
        if (res.headers[i].find("Content-Length: 11") != std::string::npos)
            has_cl = true;
    }
    EXPECT_TRUE(has_ct) << "Content-Type ヘッダが存在しない";
    EXPECT_TRUE(has_cl) << "Content-Length ヘッダが存在しない";
}

// --- Status: ヘッダでステータスコードが変わる ---
TEST_F(CgiPipeTest, Build_WithStatusHeader)
{
    ASSERT_TRUE(
        feedAndReadAll("Status: 404\r\nContent-Type: text/plain\r\n\r\nNot Found"));

    HTTPResponse res;
    cgi_.build(&res);

    EXPECT_EQ(res.status_code, SC_NOT_FOUND);
    EXPECT_EQ(res.body, "Not Found");
}

// --- Status: 200 (境界値) ---
TEST_F(CgiPipeTest, Build_StatusCode200IsValid)
{
    ASSERT_TRUE(feedAndReadAll("Status: 200\r\n\r\nOK"));

    HTTPResponse res;
    cgi_.build(&res);

    EXPECT_EQ(res.status_code, SC_OK);
}

// --- Status: 99 (範囲外下限) → HTTPError を投げる ---
TEST_F(CgiPipeTest, Build_InvalidStatusLow_Throws)
{
    ASSERT_TRUE(feedAndReadAll("Status: 99\r\n\r\nbad"));

    HTTPResponse res;
    EXPECT_THROW(cgi_.build(&res), HTTPError);
}

// --- Status: 600 (範囲外上限) → HTTPError を投げる ---
TEST_F(CgiPipeTest, Build_InvalidStatusHigh_Throws)
{
    ASSERT_TRUE(feedAndReadAll("Status: 600\r\n\r\nbad"));

    HTTPResponse res;
    EXPECT_THROW(cgi_.build(&res), HTTPError);
}

// --- 空行なし → 出力全体がそのままボディになる ---
TEST_F(CgiPipeTest, Build_NoSeparator_EntireOutputIsBody)
{
    const std::string raw = "no headers here, just body text";
    ASSERT_TRUE(feedAndReadAll(raw));

    HTTPResponse res;
    cgi_.build(&res);

    EXPECT_EQ(res.body, raw);
}

// --- 空のボディ (ヘッダ + 空行のみ) ---
TEST_F(CgiPipeTest, Build_EmptyBody)
{
    ASSERT_TRUE(feedAndReadAll("Content-Type: text/plain\r\n\r\n"));

    HTTPResponse res;
    cgi_.build(&res);

    EXPECT_EQ(res.body, "");

    bool has_cl0 = false;
    for (size_t i = 0; i < res.headers.size(); ++i)
    {
        if (res.headers[i].find("Content-Length: 0") != std::string::npos)
            has_cl0 = true;
    }
    EXPECT_TRUE(has_cl0) << "Content-Length: 0 が設定されていない";
}

// --- Content-Type がない場合は text/html がデフォルトになる ---
TEST_F(CgiPipeTest, Build_DefaultContentType_IsHtml)
{
    ASSERT_TRUE(feedAndReadAll("\r\nBody without Content-Type"));

    HTTPResponse res;
    cgi_.build(&res);

    bool has_html = false;
    for (size_t i = 0; i < res.headers.size(); ++i)
    {
        if (res.headers[i].find("Content-Type: text/html") != std::string::npos)
            has_html = true;
    }
    EXPECT_TRUE(has_html) << "デフォルト Content-Type: text/html が設定されていない";
}

// --- Content-Length はボディサイズから自動計算される ---
TEST_F(CgiPipeTest, Build_ContentLengthMatchesBodySize)
{
    ASSERT_TRUE(feedAndReadAll("Content-Type: text/plain\r\n\r\nABCDE"));

    HTTPResponse res;
    cgi_.build(&res);

    EXPECT_EQ(res.body.size(), static_cast<size_t>(5));

    bool has_cl5 = false;
    for (size_t i = 0; i < res.headers.size(); ++i)
    {
        if (res.headers[i].find("Content-Length: 5") != std::string::npos)
            has_cl5 = true;
    }
    EXPECT_TRUE(has_cl5);
}

// --- LF のみの改行 (CRLF なし) でも正しくパースされる ---
TEST_F(CgiPipeTest, Build_LFOnlyLineEndings)
{
    ASSERT_TRUE(feedAndReadAll("Content-Type: text/plain\n\nLF only body"));

    HTTPResponse res;
    cgi_.build(&res);

    EXPECT_EQ(res.body, "LF only body");

    bool has_ct = false;
    for (size_t i = 0; i < res.headers.size(); ++i)
    {
        if (res.headers[i].find("Content-Type: text/plain") != std::string::npos)
            has_ct = true;
    }
    EXPECT_TRUE(has_ct);
}

// --- 複数のカスタムヘッダが出力に含まれる ---
TEST_F(CgiPipeTest, Build_MultipleCustomHeaders)
{
    ASSERT_TRUE(feedAndReadAll(
        "Content-Type: application/json\r\nX-Custom: value\r\n\r\n{\"ok\":true}"));

    HTTPResponse res;
    cgi_.build(&res);

    EXPECT_EQ(res.body, "{\"ok\":true}");

    bool has_custom = false;
    for (size_t i = 0; i < res.headers.size(); ++i)
    {
        if (res.headers[i].find("X-Custom: value") != std::string::npos)
            has_custom = true;
    }
    EXPECT_TRUE(has_custom) << "X-Custom ヘッダが見つからない";
}

// --- ヘッダ名・値の前後の空白が除去される ---
TEST_F(CgiPipeTest, Build_HeaderValueTrimmed)
{
    // "X-Trimmed :  trimmed-value  " → name="X-Trimmed", value="trimmed-value"
    ASSERT_TRUE(
        feedAndReadAll("Content-Type:  text/plain  \r\n\r\nTrimmed"));

    HTTPResponse res;
    cgi_.build(&res);

    // Content-Type の値が "text/plain" にトリムされているか確認
    bool trimmed = false;
    for (size_t i = 0; i < res.headers.size(); ++i)
    {
        if (res.headers[i] == "Content-Type: text/plain")
            trimmed = true;
    }
    EXPECT_TRUE(trimmed) << "ヘッダ値の空白がトリムされていない";
}

// --- ボディに改行が含まれる場合も正しく取得できる ---
TEST_F(CgiPipeTest, Build_MultilineBody)
{
    ASSERT_TRUE(
        feedAndReadAll("Content-Type: text/plain\r\n\r\nLine1\nLine2\nLine3"));

    HTTPResponse res;
    cgi_.build(&res);

    EXPECT_EQ(res.body, "Line1\nLine2\nLine3");
}

// =============================================================================
// read() のテスト群
// =============================================================================

// --- EOF (書き込み端クローズ) で true を返す ---
TEST_F(CgiPipeTest, Read_ReturnsTrueOnEOF)
{
    feed("some data");
    closeWrite();

    bool done = false;
    for (int i = 0; i < 2000 && !done; ++i)
        done = cgi_.read(&conn_);

    EXPECT_TRUE(done);
}

// --- データなし・パイプ未クローズで false を返す (EAGAIN) ---
TEST_F(CgiPipeTest, Read_ReturnsFalseOnEAGAIN)
{
    // 書き込み端は開いたまま・データなし → EAGAIN → false
    EXPECT_FALSE(cgi_.read(&conn_));
}

// --- 複数チャンクに分けて書いても最終的にすべて読み込まれる ---
TEST_F(CgiPipeTest, Read_AccumulatesMultipleChunks)
{
    // チャンク1: ヘッダ部
    feed("Content-Type: text/plain\r\n\r\n");
    // チャンク2: ボディ部
    feed("chunk1-");
    feed("chunk2-");
    feed("chunk3");
    closeWrite();

    ASSERT_TRUE(readAll());

    HTTPResponse res;
    cgi_.build(&res);

    EXPECT_EQ(res.body, "chunk1-chunk2-chunk3");
}

// =============================================================================
// kill() のテスト群
// =============================================================================

// --- 実行中プロセスを正常に kill できる ---
TEST(CgiProcessKill, KillsRunningProcess)
{
    pid_t pid = fork();
    ASSERT_GE(pid, 0);
    if (pid == 0)
    {
        sleep(30);  // 子プロセスは 30 秒スリープ
        _exit(0);
    }

    Connection conn(-1);
    initTestConn(conn);
    conn.cgi_pid   = pid;
    conn.cgi_read  = -1;

    CgiProcess cgi;
    cgi.kill(&conn);

    // kill() 後は cgi_pid が -1 にリセットされる
    EXPECT_EQ(conn.cgi_pid, -1);

    // プロセスが本当に消えているか (WNOHANG で即座に確認)
    int status;
    pid_t result = waitpid(pid, &status, WNOHANG);
    // 既に kill() 内で wait 済みなので ECHILD になるはず
    EXPECT_TRUE(result == -1 || result == pid);
}

// --- 既に終了しているプロセスに対して kill() してもデッドロックしない ---
TEST(CgiProcessKill, HandlesAlreadyExitedProcess)
{
    pid_t pid = fork();
    ASSERT_GE(pid, 0);
    if (pid == 0)
    {
        _exit(0);  // 即座に終了
    }

    // 子が終了するまで少し待つ
    usleep(50000);

    Connection conn(-1);
    initTestConn(conn);
    conn.cgi_pid  = pid;
    conn.cgi_read = -1;

    CgiProcess cgi;
    // デッドロックせずに返ってくることを確認
    cgi.kill(&conn);

    EXPECT_EQ(conn.cgi_pid, -1);
}
