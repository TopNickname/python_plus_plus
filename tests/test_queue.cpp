#include <gtest/gtest.h>
#include "my_lib/queue.h"

#include <queue>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

using std_plus::Queue;

TEST(QueueTest, Empty) {
    Queue<int> q;
    EXPECT_TRUE(q.empty());
    EXPECT_EQ(q.size(), 0u);
    EXPECT_THROW(q.front(), std::out_of_range);
    EXPECT_THROW(q.back(), std::out_of_range);
    EXPECT_THROW(q.pop(), std::out_of_range);
}

TEST(QueueTest, FifoOrder) {
    Queue<int> q;
    q.push(1);
    q.push(2);
    q.push(3);

    EXPECT_FALSE(q.empty());
    EXPECT_EQ(q.size(), 3u);
    EXPECT_EQ(q.front(), 1);
    EXPECT_EQ(q.back(), 3);

    q.pop();
    EXPECT_EQ(q.front(), 2);
    EXPECT_EQ(q.size(), 2u);
    q.pop();
    q.pop();
    EXPECT_TRUE(q.empty());
}

TEST(QueueTest, FrontBackAreReferences) {
    Queue<int> q;
    q.push(10);
    q.front() = 20;
    q.back() = 30;
    EXPECT_EQ(q.front(), 30);
    EXPECT_EQ(q.back(), 30);
}

TEST(QueueTest, CopyMoveSwap) {
    Queue<int> a;
    a.push(1);
    a.push(2);

    Queue<int> copy(a);
    copy.front() = 100;
    EXPECT_EQ(a.front(), 1);
    EXPECT_EQ(copy.front(), 100);

    Queue<int> moved(std::move(copy));
    EXPECT_EQ(moved.size(), 2u);
    EXPECT_TRUE(copy.empty());

    Queue<int> b;
    b.push(9);
    a.swap(b);
    EXPECT_EQ(a.size(), 1u);
    EXPECT_EQ(a.front(), 9);
    EXPECT_EQ(b.size(), 2u);
    EXPECT_EQ(b.front(), 1);
}

TEST(QueueTest, ComparisonsAndOutput) {
    Queue<int> a;
    Queue<int> b;
    Queue<int> c;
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

    Queue<int> empty;
    EXPECT_TRUE(empty < a);
    EXPECT_TRUE(a > empty);
}

TEST(QueueTest, NonTrivialType) {
    Queue<std::string> q;
    q.push("first");
    q.push("second");
    std::string copy = q.front();
    q.front() = "changed";
    EXPECT_EQ(copy, "first");
    EXPECT_EQ(q.front(), "changed");
    EXPECT_EQ(q.back(), "second");
    q.pop();
    EXPECT_EQ(q.front(), "second");
}

TEST(QueueTest, RandomStressAgainstStdQueue) {
    std::mt19937 rng(2024);
    Queue<int> q;
    std::queue<int> ref;

    for (int step = 0; step < 3000; ++step) {
        int op = static_cast<int>(rng() % 4);
        if (op == 0 || ref.empty()) {
            int value = static_cast<int>(rng() % 1000);
            q.push(value);
            ref.push(value);
        } else if (op == 1) {
            ASSERT_EQ(q.front(), ref.front());
            ASSERT_EQ(q.back(), ref.back());
            q.pop();
            ref.pop();
        } else if (op == 2) {
            ASSERT_EQ(q.front(), ref.front());
            ASSERT_EQ(q.back(), ref.back());
        } else {
            ASSERT_EQ(q.size(), ref.size());
            ASSERT_EQ(q.empty(), ref.empty());
        }
        ASSERT_EQ(q.size(), ref.size()) << "step " << step;
        ASSERT_EQ(q.empty(), ref.empty()) << "step " << step;
        if (!ref.empty()) {
            ASSERT_EQ(q.front(), ref.front()) << "step " << step;
            ASSERT_EQ(q.back(), ref.back()) << "step " << step;
        }
    }
}

TEST(QueueTest, EmptyBackAndFrontAfterDraining) {
    Queue<int> q;
    q.push(1);
    q.pop();
    ASSERT_TRUE(q.empty());

    EXPECT_THROW(q.front(), std::out_of_range);
    EXPECT_THROW(q.back(), std::out_of_range);
    EXPECT_THROW(q.pop(), std::out_of_range);

    // После исключений очередь остаётся пустой и пригодной к работе.
    EXPECT_TRUE(q.empty());
    q.push(42);
    EXPECT_EQ(q.front(), 42);
    EXPECT_EQ(q.back(), 42);
}

TEST(QueueTest, ConstFrontBackReturnConstReferences) {
    static_assert(std::is_same_v<decltype(std::declval<const Queue<int>&>().front()), const int&>);
    static_assert(std::is_same_v<decltype(std::declval<const Queue<int>&>().back()), const int&>);

    Queue<int> q;
    q.push(1);
    q.push(2);
    const Queue<int>& cq = q;
    EXPECT_EQ(cq.front(), 1);
    EXPECT_EQ(cq.back(), 2);
}

TEST(QueueTest, PushSelfReferenceAcrossGrowth) {
    Queue<std::string> q;
    q.push("alpha");
    q.push("beta");
    q.push(q.front());
    q.push(q.back());
    ASSERT_EQ(q.size(), 4u);
    EXPECT_EQ(q.front(), "alpha");
    EXPECT_EQ(q.back(), "alpha");

    q.pop();
    EXPECT_EQ(q.front(), "beta");
    q.pop();
    EXPECT_EQ(q.front(), "alpha");
    q.pop();
    EXPECT_EQ(q.front(), "alpha");
    q.pop();
    EXPECT_TRUE(q.empty());
}
