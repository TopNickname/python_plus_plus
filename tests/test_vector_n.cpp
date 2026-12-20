#include <gtest/gtest.h>
#include "my_lib/VectorN.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

using std_plus::VectorN;

namespace {

// Тип со счётчиком живых объектов для проверки вызовов деструкторов.
struct Tracked {
    static int alive;
    static int constructed;
    static int destroyed;

    int value;

    explicit Tracked(int v = 0) : value(v) { ++alive; ++constructed; }
    Tracked(const Tracked& o) : value(o.value) { ++alive; ++constructed; }
    Tracked(Tracked&& o) noexcept : value(o.value) { ++alive; ++constructed; }
    Tracked& operator=(const Tracked&) = default;
    Tracked& operator=(Tracked&&) noexcept = default;
    ~Tracked() { --alive; ++destroyed; }

    static void reset() { alive = constructed = destroyed = 0; }

    bool operator==(const Tracked& o) const { return value == o.value; }
    bool operator<(const Tracked& o) const { return value < o.value; }
};

int Tracked::alive = 0;
int Tracked::constructed = 0;
int Tracked::destroyed = 0;

// Тип без конструктора по умолчанию.
struct NoDefault {
    int value;

    explicit NoDefault(int v) : value(v) {}
    NoDefault(const NoDefault&) = default;
    NoDefault(NoDefault&&) noexcept = default;
    NoDefault& operator=(const NoDefault&) = default;
    NoDefault& operator=(NoDefault&&) noexcept = default;

    bool operator==(const NoDefault& o) const { return value == o.value; }
    bool operator<(const NoDefault& o) const { return value < o.value; }
};

// Тип, который можно только перемещать.
struct MoveOnly {
    int value;

    explicit MoveOnly(int v = 0) : value(v) {}
    MoveOnly(const MoveOnly&) = delete;
    MoveOnly& operator=(const MoveOnly&) = delete;
    MoveOnly(MoveOnly&& o) noexcept : value(o.value) { o.value = -1; }
    MoveOnly& operator=(MoveOnly&& o) noexcept {
        value = o.value;
        o.value = -1;
        return *this;
    }

    bool operator==(const MoveOnly& o) const { return value == o.value; }
    bool operator<(const MoveOnly& o) const { return value < o.value; }
};

// Тип, копирование/присваивание которого можно заставить бросить исключение.
struct ThrowingCopy {
    static int alive;
    static int throw_after; // -1 — не бросать, 0 — следующий, >0 — счётчик

    int value;

    explicit ThrowingCopy(int v = 0) : value(v) { ++alive; }
    ThrowingCopy(const ThrowingCopy& o) : value(o.value) {
        if (throw_after == 0) {
            throw std::runtime_error("ThrowingCopy: copy failed");
        }
        if (throw_after > 0) {
            --throw_after;
        }
        ++alive;
    }
    ThrowingCopy(ThrowingCopy&& o) : value(o.value) { ++alive; }
    ThrowingCopy& operator=(const ThrowingCopy& o) {
        if (throw_after == 0) {
            throw std::runtime_error("ThrowingCopy: assignment failed");
        }
        if (throw_after > 0) {
            --throw_after;
        }
        value = o.value;
        return *this;
    }
    ThrowingCopy& operator=(ThrowingCopy&&) noexcept = default;
    ~ThrowingCopy() { --alive; }

    bool operator==(const ThrowingCopy& o) const { return value == o.value; }
    bool operator<(const ThrowingCopy& o) const { return value < o.value; }
};

int ThrowingCopy::alive = 0;
int ThrowingCopy::throw_after = -1;

} // namespace

TEST(VectorNTest, BasicOperations) {
    VectorN<int> v;
    EXPECT_TRUE(v.empty());
    EXPECT_EQ(v.size(), 0u);
    EXPECT_EQ(v.capacity(), 0u);
    EXPECT_THROW(v.front(), std::out_of_range);
    EXPECT_THROW(v.back(), std::out_of_range);
    EXPECT_THROW(v.pop_back(), std::out_of_range);
    EXPECT_THROW(v[0], std::out_of_range);

    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    ASSERT_EQ(v.size(), 3u);
    EXPECT_EQ(v[0], 1);
    EXPECT_EQ(v.back(), 3);

    v.front() = 10;
    EXPECT_EQ(v[0], 10);
    EXPECT_EQ(v.pop_back(), 3);
    EXPECT_EQ(v.size(), 2u);
}

TEST(VectorNTest, ResizeValueInitializesNewElements) {
    VectorN<int> v;
    v.push_back(1);
    v.resize(4);

    ASSERT_EQ(v.size(), 4u);
    EXPECT_EQ(v[0], 1);
    EXPECT_EQ(v[1], 0);
    EXPECT_EQ(v[2], 0);
    EXPECT_EQ(v[3], 0);

    v.resize(2);
    EXPECT_EQ(v.size(), 2u);
}

TEST(VectorNTest, ClearThenResizeDoesNotExposeOldValues) {
    VectorN<int> v = {1, 2, 3, 4};
    v.clear();
    EXPECT_TRUE(v.empty());

    v.resize(3);
    ASSERT_EQ(v.size(), 3u);
    EXPECT_EQ(v[0], 0);
    EXPECT_EQ(v[1], 0);
    EXPECT_EQ(v[2], 0);
}

TEST(VectorNTest, EraseThenResizeDoesNotExposeRemovedValues) {
    VectorN<int> v = {1, 2, 3, 4};
    v.erase(1, 2);

    ASSERT_EQ(v.size(), 2u);
    EXPECT_EQ(v[0], 1);
    EXPECT_EQ(v[1], 4);

    v.resize(4);
    ASSERT_EQ(v.size(), 4u);
    EXPECT_EQ(v[2], 0);
    EXPECT_EQ(v[3], 0);
}

TEST(VectorNTest, ResizeAfterPopReinitializes) {
    VectorN<int> v = {1, 2, 3, 4};
    v.pop_back();
    v.pop_back();
    v.pop_back();
    ASSERT_EQ(v.size(), 1u);

    v.resize(5);
    ASSERT_EQ(v.size(), 5u);
    EXPECT_EQ(v[0], 1);
    EXPECT_EQ(v[1], 0);
    EXPECT_EQ(v[2], 0);
    EXPECT_EQ(v[3], 0);
    EXPECT_EQ(v[4], 0);
}

TEST(VectorNTest, ShrinkToFitKeepsValuesAndReducesCapacity) {
    static_assert(!noexcept(std::declval<VectorN<int>&>().shrink_to_fit()),
        "shrink_to_fit may allocate and therefore must not be noexcept");

    VectorN<int> v = {1, 2, 3, 4};
    v.pop_back();
    v.pop_back();
    v.shrink_to_fit();

    EXPECT_EQ(v.size(), 2u);
    EXPECT_EQ(v.capacity(), 2u);
    EXPECT_EQ(v[0], 1);
    EXPECT_EQ(v[1], 2);

    VectorN<int> empty = {1};
    empty.pop_back();
    empty.shrink_to_fit();
    EXPECT_EQ(empty.capacity(), 0u);
}

TEST(VectorNTest, NormalizeCompilesAndWorks) {
    VectorN<double> v = {3.0, 4.0};
    v.normalize();
    EXPECT_NEAR(v[0], 0.6, 1e-12);
    EXPECT_NEAR(v[1], 0.8, 1e-12);
    EXPECT_NEAR(v.length(), 1.0, 1e-12);

    VectorN<double> zero = {0.0, 0.0};
    EXPECT_THROW(zero.normalize(), std::domain_error);
}

TEST(VectorNTest, ScalarAndVectorMath) {
    VectorN<double> a = {1.0, 2.0, 3.0};
    VectorN<double> b = {4.0, 5.0, 6.0};

    VectorN<double> sum = a + b;
    EXPECT_EQ(sum[0], 5.0);
    EXPECT_EQ(sum[1], 7.0);
    EXPECT_EQ(sum[2], 9.0);

    VectorN<double> diff = b - a;
    EXPECT_EQ(diff[0], 3.0);
    EXPECT_EQ(diff[1], 3.0);
    EXPECT_EQ(diff[2], 3.0);

    EXPECT_DOUBLE_EQ(a * b, 32.0);

    VectorN<double> scaled = a * 2.0;
    EXPECT_EQ(scaled[0], 2.0);
    EXPECT_EQ(scaled[1], 4.0);
    EXPECT_EQ(scaled[2], 6.0);

    a *= 3.0;
    EXPECT_EQ(a[0], 3.0);
    EXPECT_EQ(a[1], 6.0);
    EXPECT_EQ(a[2], 9.0);

    VectorN<double> signs = {-1.0, 2.0, -3.0};
    signs.abs();
    EXPECT_EQ(signs[0], 1.0);
    EXPECT_EQ(signs[1], 2.0);
    EXPECT_EQ(signs[2], 3.0);
}

TEST(VectorNTest, ConstCorrectness) {
    using V = VectorN<int>;

    static_assert(std::is_same_v<decltype(std::declval<V&>().begin()), V::iterator>);
    static_assert(std::is_same_v<decltype(std::declval<const V&>().begin()), V::const_iterator>);
    static_assert(std::is_same_v<decltype(std::declval<V&>().data()), int*>);
    static_assert(std::is_same_v<decltype(std::declval<const V&>().data()), const int*>);
    static_assert(std::is_same_v<decltype(std::declval<V&>().front()), int&>);
    static_assert(std::is_same_v<decltype(std::declval<const V&>().front()), const int&>);
    static_assert(std::is_same_v<decltype(std::declval<const V&>().capacity()), size_t>);

    V v = {1, 2, 3};
    const V& cv = v;
    static_assert(std::is_same_v<decltype(*cv.begin()), const int&>);

    EXPECT_EQ(*cv.begin(), 1);
    EXPECT_EQ(cv.end() - cv.begin(), 3);
    EXPECT_EQ(cv.begin()[1], 2);
}

TEST(VectorNTest, IteratorIsRandomAccess) {
    VectorN<int> v = {4, 1, 3, 2};
    std::sort(v.begin(), v.end());

    EXPECT_EQ(v[0], 1);
    EXPECT_EQ(v[1], 2);
    EXPECT_EQ(v[2], 3);
    EXPECT_EQ(v[3], 4);
    EXPECT_EQ(std::distance(v.begin(), v.end()), 4);
    EXPECT_EQ(*(v.begin() + 2), 3);
}

TEST(VectorNTest, InsertHandlesAliasing) {
    VectorN<int> v = {1, 2, 3};
    v.push_back(4);
    v.pop_back(); // capacity > size, чтобы не было реаллокации

    v.insert(0, v[2]);
    ASSERT_EQ(v.size(), 4u);
    EXPECT_EQ(v[0], 3);
    EXPECT_EQ(v[1], 1);
    EXPECT_EQ(v[2], 2);
    EXPECT_EQ(v[3], 3);
}

TEST(VectorNTest, PushBackHandlesSelfReference) {
    VectorN<int> v = {1, 2, 3};
    v.push_back(v[0]);

    ASSERT_EQ(v.size(), 4u);
    EXPECT_EQ(v[0], 1);
    EXPECT_EQ(v[3], 1);
}

TEST(VectorNTest, BoundsChecks) {
    VectorN<int> v = {1, 2, 3};

    EXPECT_THROW(v.erase(4, 1), std::out_of_range);
    EXPECT_THROW(v.erase(2, 2), std::out_of_range);
    EXPECT_THROW(v.insert(4, 9), std::out_of_range);
    EXPECT_THROW(v[3], std::out_of_range);

    v.erase(1, 0);
    EXPECT_EQ(v.size(), 3u);
    EXPECT_EQ(v[0], 1);
    EXPECT_EQ(v[1], 2);
    EXPECT_EQ(v[2], 3);
}

TEST(VectorNTest, DestroysElements) {
    Tracked::reset();
    {
        VectorN<Tracked> v;
        v.push_back(Tracked(1));
        v.push_back(Tracked(2));
        EXPECT_EQ(Tracked::alive, 2);

        v.clear();
        EXPECT_EQ(Tracked::alive, 0);

        v.push_back(Tracked(3));
        EXPECT_EQ(Tracked::alive, 1);
        v.pop_back();
        EXPECT_EQ(Tracked::alive, 0);

        v.push_back(Tracked(4));
        v.push_back(Tracked(5));
        EXPECT_EQ(Tracked::alive, 2);
        v.erase(0, 1);
        EXPECT_EQ(Tracked::alive, 1);

        v.resize(0);
        EXPECT_EQ(Tracked::alive, 0);
    }
    EXPECT_EQ(Tracked::alive, 0);
}

TEST(VectorNTest, FillConstructorCleansUpOnThrow) {
    ThrowingCopy::alive = 0;
    ThrowingCopy::throw_after = 1;

    EXPECT_THROW((VectorN<ThrowingCopy>(3, ThrowingCopy(7))), std::runtime_error);
    EXPECT_EQ(ThrowingCopy::alive, 0);

    ThrowingCopy::throw_after = -1;
}

TEST(VectorNTest, ReallocationCleansUpOnThrow) {
    ThrowingCopy::alive = 0;
    ThrowingCopy::throw_after = -1;

    {
        VectorN<ThrowingCopy> v;
        v.push_back(ThrowingCopy(1));
        v.push_back(ThrowingCopy(2));
        ASSERT_EQ(v.size(), 2u);
        ASSERT_EQ(ThrowingCopy::alive, 2);

        ThrowingCopy::throw_after = 0;
        EXPECT_THROW(v.push_back(ThrowingCopy(3)), std::runtime_error);
        EXPECT_EQ(v.size(), 2u);
        EXPECT_EQ(v[0].value, 1);
        EXPECT_EQ(v[1].value, 2);
        EXPECT_EQ(ThrowingCopy::alive, 2);

        ThrowingCopy::throw_after = -1;
        v.push_back(ThrowingCopy(3));
        ASSERT_EQ(v.size(), 3u);
        EXPECT_EQ(v[2].value, 3);
    }

    EXPECT_EQ(ThrowingCopy::alive, 0);
    ThrowingCopy::throw_after = -1;
}

TEST(VectorNTest, SupportsNonDefaultConstructibleType) {
    VectorN<NoDefault> v;
    v.push_back(NoDefault(1));
    v.push_back(NoDefault(2));
    ASSERT_EQ(v.size(), 2u);
    EXPECT_EQ(v[0].value, 1);
    EXPECT_EQ(v[1].value, 2);

    VectorN<NoDefault> copy(v);
    EXPECT_EQ(copy[1].value, 2);

    v.insert(0, NoDefault(0));
    EXPECT_EQ(v[0].value, 0);
    v.erase(0, 1);
    EXPECT_EQ(v[0].value, 1);

    v.resize(4, NoDefault(7));
    ASSERT_EQ(v.size(), 4u);
    EXPECT_EQ(v[2].value, 7);
    EXPECT_EQ(v[3].value, 7);
}

TEST(VectorNTest, SupportsMoveOnlyType) {
    VectorN<MoveOnly> v;
    v.push_back(MoveOnly(1));
    v.push_back(MoveOnly(2));
    v.push_back(MoveOnly(3));
    ASSERT_EQ(v.size(), 3u);
    EXPECT_EQ(v[0].value, 1);

    MoveOnly last = v.pop_back();
    EXPECT_EQ(last.value, 3);
    EXPECT_EQ(v.size(), 2u);

    v.insert(0, MoveOnly(0));
    ASSERT_EQ(v.size(), 3u);
    EXPECT_EQ(v[0].value, 0);
    EXPECT_EQ(v[1].value, 1);
    EXPECT_EQ(v[2].value, 2);
}

TEST(VectorNTest, CopyMoveSwapAndComparisons) {
    VectorN<int> a = {1, 2, 3};
    VectorN<int> b(a);
    b[0] = 10;
    EXPECT_EQ(a[0], 1);
    EXPECT_EQ(b[0], 10);

    VectorN<int> c(std::move(b));
    EXPECT_TRUE(b.empty());
    EXPECT_EQ(c[0], 10);

    a.swap(c);
    EXPECT_EQ(a[0], 10);
    EXPECT_EQ(c[0], 1);

    VectorN<int> d = {1, 2, 3};
    VectorN<int> e = {1, 2, 4};
    EXPECT_TRUE(d == c);
    EXPECT_TRUE(d != e);
    EXPECT_TRUE(d < e);
    EXPECT_TRUE(e > d);
    EXPECT_TRUE(d <= c);
    EXPECT_TRUE(d >= c);

    std::ostringstream os;
    os << d;
    EXPECT_EQ(os.str(), "[1, 2, 3]");
}

TEST(VectorNTest, FindRfindCountAndStrings) {
    VectorN<int> v = { 1, 2, 3, 2, 4, 2 };
    EXPECT_EQ(v.find(2), 1);
    EXPECT_EQ(v.rfind(2), 5);
    EXPECT_EQ(v.find(9), -1);
    EXPECT_EQ(v.rfind(9), -1);
    EXPECT_EQ(v.count(2), 3u);
    EXPECT_EQ(v.count(9), 0u);
    EXPECT_EQ(v.find(1), 0);
    EXPECT_EQ(v.rfind(1), 0);

    VectorN<std::string> words = { "a", "b", "a" };
    EXPECT_EQ(words.find("a"), 0);
    EXPECT_EQ(words.rfind("a"), 2);
    EXPECT_EQ(words.count("a"), 2u);
    EXPECT_EQ(words.find("z"), -1);
}

TEST(VectorNTest, ConstructorsAndCapacity) {
    VectorN<int> sized(4);
    ASSERT_EQ(sized.size(), 4u);
    for (size_t i = 0; i < 4; ++i) {
        EXPECT_EQ(sized[i], 0);
    }

    VectorN<int> filled(3, 7);
    ASSERT_EQ(filled.size(), 3u);
    for (size_t i = 0; i < 3; ++i) {
        EXPECT_EQ(filled[i], 7);
    }

    int raw[] = { 9, 8, 7 };
    VectorN<int> from_array(raw);
    ASSERT_EQ(from_array.size(), 3u);
    EXPECT_EQ(from_array[0], 9);
    EXPECT_EQ(from_array[2], 7);

    VectorN<int> empty;
    EXPECT_EQ(empty.data(), nullptr);
    EXPECT_EQ(empty.capacity(), 0u);
    empty.clear();
    EXPECT_TRUE(empty.empty());

    VectorN<int> v = { 1, 2, 3 };
    v.clear();
    EXPECT_TRUE(v.empty());
    EXPECT_GE(v.capacity(), 3u);
    v.push_back(10);
    EXPECT_EQ(v.size(), 1u);
    EXPECT_EQ(v[0], 10);
}

TEST(VectorNTest, InsertRvalueHandlesSelfAliasing) {
    VectorN<std::unique_ptr<int>> v;
    v.push_back(std::make_unique<int>(1));
    v.push_back(std::make_unique<int>(2));
    v.push_back(std::make_unique<int>(3));
    ASSERT_GT(v.capacity(), v.size());

    v.insert(1, std::move(v[2]));
    ASSERT_EQ(v.size(), 4u);
    ASSERT_NE(v[0], nullptr);
    ASSERT_NE(v[1], nullptr);
    ASSERT_NE(v[2], nullptr);
    EXPECT_EQ(*v[0], 1);
    EXPECT_EQ(*v[1], 3);
    EXPECT_EQ(*v[2], 2);
    EXPECT_EQ(v[3], nullptr);

    VectorN<std::unique_ptr<int>> full;
    full.push_back(std::make_unique<int>(10));
    full.push_back(std::make_unique<int>(20));
    ASSERT_EQ(full.size(), full.capacity());

    full.insert(1, std::move(full[1]));
    ASSERT_EQ(full.size(), 3u);
    ASSERT_NE(full[0], nullptr);
    ASSERT_NE(full[1], nullptr);
    EXPECT_EQ(*full[0], 10);
    EXPECT_EQ(*full[1], 20);
    EXPECT_EQ(full[2], nullptr);
}

TEST(VectorNTest, ResizeWithSelfAliasedValue) {
    VectorN<std::string> v = { "a", "b" };
    v.resize(5, v[0]);
    ASSERT_EQ(v.size(), 5u);
    EXPECT_EQ(v[0], "a");
    EXPECT_EQ(v[1], "b");
    EXPECT_EQ(v[2], "a");
    EXPECT_EQ(v[3], "a");
    EXPECT_EQ(v[4], "a");

    VectorN<std::string> spare = { "x", "y", "z", "w" };
    spare.pop_back();
    spare.resize(4, spare[1]);
    ASSERT_EQ(spare.size(), 4u);
    EXPECT_EQ(spare[0], "x");
    EXPECT_EQ(spare[1], "y");
    EXPECT_EQ(spare[2], "z");
    EXPECT_EQ(spare[3], "y");
}

TEST(VectorNTest, PushBackAliasingWithNonTrivialTypes) {
    VectorN<std::string> v = { "alpha", "beta" };
    ASSERT_EQ(v.size(), v.capacity());
    v.push_back(v[0]);
    ASSERT_EQ(v.size(), 3u);
    EXPECT_EQ(v[0], "alpha");
    EXPECT_EQ(v[1], "beta");
    EXPECT_EQ(v[2], "alpha");

    VectorN<std::unique_ptr<int>> moved;
    moved.push_back(std::make_unique<int>(1));
    moved.push_back(std::make_unique<int>(2));
    ASSERT_EQ(moved.size(), moved.capacity());

    moved.push_back(std::move(moved.back()));
    ASSERT_EQ(moved.size(), 3u);
    ASSERT_NE(moved[0], nullptr);
    EXPECT_EQ(*moved[0], 1);
    EXPECT_EQ(moved[1], nullptr);
    ASSERT_NE(moved[2], nullptr);
    EXPECT_EQ(*moved[2], 2);
}

TEST(VectorNTest, ScalarOperationsHandleAliasingAndMismatch) {
    VectorN<double> v = { 2.0, 3.0, 4.0 };
    v *= v[0];
    EXPECT_EQ(v[0], 4.0);
    EXPECT_EQ(v[1], 6.0);
    EXPECT_EQ(v[2], 8.0);

    VectorN<double> scaled = v * v[0];
    EXPECT_EQ(scaled[0], 16.0);
    EXPECT_EQ(scaled[1], 24.0);
    EXPECT_EQ(scaled[2], 32.0);
    EXPECT_EQ(v[0], 4.0);
    EXPECT_EQ(v[1], 6.0);
    EXPECT_EQ(v[2], 8.0);

    VectorN<double> other = { 1.0, 1.0 };
    EXPECT_THROW(v + other, std::length_error);
    EXPECT_THROW(v - other, std::length_error);
    EXPECT_THROW(v * other, std::length_error);
    EXPECT_THROW(v += other, std::length_error);
    EXPECT_THROW(v -= other, std::length_error);
    EXPECT_EQ(v[0], 4.0);
    EXPECT_EQ(v[1], 6.0);
    EXPECT_EQ(v[2], 8.0);
}

TEST(VectorNTest, RandomStressAgainstStdVector) {
    std::mt19937 rng(424242);
    VectorN<int> v;
    std::vector<int> ref;

    for (int step = 0; step < 5000; ++step) {
        int op = static_cast<int>(rng() % 10);
        int value = static_cast<int>(rng() % 1000);
        if (op == 0) {
            v.push_back(value);
            ref.push_back(value);
        } else if (op == 1 && !ref.empty()) {
            ASSERT_EQ(v.pop_back(), ref.back());
            ref.pop_back();
        } else if (op == 2) {
            size_t pos = ref.empty() ? 0 : rng() % (ref.size() + 1);
            v.insert(pos, value);
            ref.insert(ref.begin() + static_cast<std::ptrdiff_t>(pos), value);
        } else if (op == 3 && !ref.empty()) {
            size_t pos = rng() % ref.size();
            size_t cnt = 1 + rng() % (ref.size() - pos);
            if (rng() % 2 == 0) cnt = 1;
            v.erase(pos, cnt);
            ref.erase(ref.begin() + static_cast<std::ptrdiff_t>(pos),
                      ref.begin() + static_cast<std::ptrdiff_t>(pos + cnt));
        } else if (op == 4) {
            size_t new_size = rng() % 48;
            v.resize(new_size);
            ref.resize(new_size, 0);
        } else if (op == 5) {
            size_t new_size = ref.size() + (rng() % 5);
            if (new_size > 60) new_size = 60;
            if (!ref.empty()) {
                size_t idx = rng() % ref.size();
                int fill = ref[idx];
                v.resize(new_size, v[idx]);
                ref.resize(new_size, fill);
            }
        } else if (op == 6) {
            v.shrink_to_fit();
            EXPECT_EQ(v.capacity(), v.size());
        } else if (op == 7) {
            v.clear();
            ref.clear();
        } else if (op == 8 && !ref.empty()) {
            size_t idx = rng() % ref.size();
            int fill = ref[idx];
            v.push_back(v[idx]);
            ref.push_back(fill);
        } else if (op == 9 && !ref.empty()) {
            size_t idx = rng() % ref.size();
            size_t pos = rng() % (ref.size() + 1);
            int fill = ref[idx];
            v.insert(pos, v[idx]);
            ref.insert(ref.begin() + static_cast<std::ptrdiff_t>(pos), fill);
        }

        ASSERT_EQ(v.size(), ref.size()) << "step " << step;
        ASSERT_GE(v.capacity(), v.size());
        if (step % 25 == 0) {
            for (size_t i = 0; i < ref.size(); ++i) {
                ASSERT_EQ(v[i], ref[i]) << "step " << step << " index " << i;
            }
        }
    }

    ASSERT_EQ(v.size(), ref.size());
    for (size_t i = 0; i < ref.size(); ++i) {
        EXPECT_EQ(v[i], ref[i]);
    }
}
