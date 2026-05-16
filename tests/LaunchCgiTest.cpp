#include <gtest/gtest.h>
#include <sys/wait.h>
#include <unistd.h>

#include "Connection.hpp"
#include "ResponseBuilder.hpp"

// ----------------------------------------------------------------
// スタブ: 宣言のみで実装がないメソッドを空実装で埋める
// ----------------------------------------------------------------

// Connection.cpp はソケット bind が走るため unsigned short 版はスタブ化
Connection::Connection(unsigned short)
{
    state      = LISTENING_CLINENT;
    sock_fd_   = -1;
    pid_       = -1;
    cgi_write_ = -1;
    cgi_read_  = -1;
}
Connection::Connection(int fd, Connection::State s)
{
    sock_fd_   = fd;
    state      = s;
    pid_       = -1;
    cgi_write_ = -1;
    cgi_read_  = -1;
}

// HTTP.hpp で宣言された to_str() の実装
std::string HTTPResponse::to_str() { return ""; }

// ResponseBuilder.hpp で宣言されているが ResponseBuilder.cpp にない定義
ResponseBuilder::~ResponseBuilder() {}
const char* ResponseBuilder::CgiLaunchException::what() const throw()
{
    return "CgiLaunchException";
}
const char* ResponseBuilder::CgiWriteException::what() const throw()
{
    return "CgiWriteException";
}

// ResponseBuilder.cpp を直接 include して launch_cgi の実装を取り込む。
// toEnvp() が return 文のない非 void 関数のため -Wreturn-type を一時抑制する。
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#include "../src/ResponseBuilder.cpp"
#pragma GCC diagnostic pop

// ----------------------------------------------------------------
// Tests
// ----------------------------------------------------------------

// pipe() と fork() が成功し、cgi_read_ に有効な fd が格納されることを確認する。
// interp_ と file_path_ が空なので子プロセスは execve 失敗で即終了するが、
// パイプの生成自体は検証できる。
TEST(LaunchCgiTest, PipesAreOpened)
{
    ResponseBuilder builder;
    Connection conn(42, Connection::RECIEVING_REQUEST);

    ASSERT_NO_THROW(builder.launch_cgi(&conn));

    // CGI stdout 読み取り端が設定されているか
    EXPECT_GE(conn.cgi_read_, 0);
    // method_ が空文字列 (≠ "GET") なので書き込み端も設定されている
    EXPECT_GE(conn.cgi_write_, 0);

    if (conn.cgi_write_ >= 0) close(conn.cgi_write_);
    if (conn.cgi_read_ >= 0) close(conn.cgi_read_);
    if (conn.pid_ > 0) { int status; waitpid(conn.pid_, &status, 0); }
}

// GET リクエストでは書き込み端 (stdin) が即クローズされ -1 になることを確認する。
TEST(LaunchCgiTest, WriteEndClosedForGet)
{
    ResponseBuilder builder;
    Connection conn(42, Connection::RECIEVING_REQUEST);
    conn.req_.method_ = "GET";

    ASSERT_NO_THROW(builder.launch_cgi(&conn));

    EXPECT_GE(conn.cgi_read_, 0);
    EXPECT_EQ(conn.cgi_write_, -1);  // GET では stdin 不要なので閉じられる

    if (conn.cgi_read_ >= 0) close(conn.cgi_read_);
    if (conn.pid_ > 0) { int status; waitpid(conn.pid_, &status, 0); }
}
