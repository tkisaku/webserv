#include <gtest/gtest.h>

// 動作確認用のダミーテスト
TEST(SmokeTest, AlwaysPass) {
    EXPECT_EQ(1 + 1, 2);
}

TEST(SmokeTest, StringComparison) {
    std::string s = "GET";
    EXPECT_EQ(s, "GET");
}
