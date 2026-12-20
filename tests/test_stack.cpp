#include <gtest/gtest.h>
#include "my_lib/stack.h"

#include <stack>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

using std_plus::Stack;

TEST(StackTest, Empty) {
    Stack<int> s;
    EXPECT_TRUE(s.empty());
    EXPECT_EQ(s.size(), 0u);
    EXPECT_THROW(s.top(), std::out_of_range);
    EXPECT_THROW(s.pop(), std::out_of_range);
}

TEST(StackTest, LifoOrder) {
    Stack<int> s;
    s.push(1);
    s.push(2);
    s.push(3);

    EXPECT_FALSE(s.empty());
    EXPECT_EQ(s.size(), 3u);
    EXPECT_EQ(s.top(), 3);

    s.pop();
    EXPECT_EQ(s.top(), 2);
    EXPECT_EQ(s.size(), 2u);
    s.pop();
    s.pop();
    EXPECT_TRUE(s.empty());
}

TEST(StackTest, TopIsReference) {
    Stack<int> s;
    s.push(10);
    s.top() = 42;
    EXPECT_EQ(s.top(), 42);
    EXPECT_EQ(s.size(), 1u);
}

TEST(StackTest, CopyMoveSwap) {
    Stack<int> a;
    a.push(1);
    a.push(2);

    Stack<int> copy(a);
    copy.top() = 100;
    EXPECT_EQ(a.top(), 2);
    EXPECT_EQ(copy.top(), 100);

    Stack<int> moved(std::move(copy));
    EXPECT_EQ(moved.size(), 2u);
    EXPECT_EQ(moved.top(), 100);
    EXPECT_TRUE(copy.empty());

    Stack<int> b;
    b.push(9);
    a.swap(b);
    EXPECT_EQ(a.size(), 1u);
    EXPECT_EQ(a.top(), 9);
    EXPECT_EQ(b.size(), 2u);
    EXPECT_EQ(b.top(), 2);
}

TEST(StackTest, ComparisonsAndOutput) {
    Stack<int> a;
    Stack<int> b;
    Stack<int> c;
    a.push(1); a.push(2);
    b.push(1); b.push(2);
    c.push(1); c.push(3);

    EXPECT_TRUE(a == b);
    EXPECT_FALSE(a != b);
    EXPECT_TRUE(a != c);
    EXPECT_TRUE(a < c);
    EXPECT_TRUE(c > a);
    EXPECT_TRUE(a <= b);
    EXPECT_TRUE(a >= b);

    std::ostringstream os;
    os << a;
    EXPECT_EQ(os.str(), "[1, 2]");

    Stack<int> empty;
    EXPECT_TRUE(empty < a);
    EXPECT_TRUE(a > empty);
}

TEST(StackTest, NonTrivialType) {
    Stack<std::string> s;
    s.push("first");
    s.push("second");
    EXPECT_EQ(s.top(), "second");
    s.top() = "changed";
    EXPECT_EQ(s.top(), "changed");
    s.pop();
    EXPECT_EQ(s.top(), "first");
}

TEST(StackTest, RandomStressAgainstStdStack) {
    std::mt19937 rng(2025);
    Stack<int> s;
    std::stack<int> ref;

    for (int step = 0; step < 3000; ++step) {
        int op = static_cast<int>(rng() % 4);
        if (op == 0 || ref.empty()) {
            int value = static_cast<int>(rng() % 1000);
            s.push(value);
            ref.push(value);
        } else if (op == 1) {
            ASSERT_EQ(s.top(), ref.top());
            s.pop();
            ref.pop();
        } else if (op == 2) {
            ASSERT_EQ(s.top(), ref.top());
        } else {
            ASSERT_EQ(s.size(), ref.size());
            ASSERT_EQ(s.empty(), ref.empty());
        }
        ASSERT_EQ(s.size(), ref.size()) << "step " << step;
        ASSERT_EQ(s.empty(), ref.empty()) << "step " << step;
        if (!ref.empty()) {
            ASSERT_EQ(s.top(), ref.top()) << "step " << step;
        }
    }
}

TEST(StackTest, EmptyTopAfterDraining) {
    Stack<int> s;
    s.push(1);
    s.pop();
    ASSERT_TRUE(s.empty());

    EXPECT_THROW(s.top(), std::out_of_range);
    EXPECT_THROW(s.pop(), std::out_of_range);

    // После исключений стек остаётся пустым и пригодным к работе.
    EXPECT_TRUE(s.empty());
    s.push(42);
    EXPECT_EQ(s.top(), 42);
}

TEST(StackTest, ConstTopReturnsConstReference) {
    static_assert(std::is_same_v<decltype(std::declval<const Stack<int>&>().top()), const int&>);

    Stack<int> s;
    s.push(1);
    s.push(2);
    const Stack<int>& cs = s;
    EXPECT_EQ(cs.top(), 2);
}

TEST(StackTest, PushSelfReferenceAcrossGrowth) {
    Stack<std::string> s;
    s.push("alpha");
    s.push("beta");
    s.push(s.top());
    ASSERT_EQ(s.size(), 3u);
    EXPECT_EQ(s.top(), "beta");
    s.pop();
    EXPECT_EQ(s.top(), "beta");
    s.pop();
    EXPECT_EQ(s.top(), "alpha");
    s.pop();
    EXPECT_TRUE(s.empty());
}
