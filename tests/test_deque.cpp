#include <gtest/gtest.h>
#include "my_lib/deque.h"

#include <deque>
#include <memory>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

using std_plus::Deque;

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

    bool operator==(const Tracked& o) const { return value == o.value; }
    bool operator!=(const Tracked& o) const { return value != o.value; }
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

// Копирование бросает по счётчику; перемещение не noexcept,
// чтобы mem_resize выбирал копирование.
struct ThrowingCopy {
    static int alive;
    static int throw_after; // 0 — следующий copy бросает, -1 — не бросать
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
    ThrowingCopy& operator=(const ThrowingCopy&) = default;
    ThrowingCopy& operator=(ThrowingCopy&&) = default;
    ~ThrowingCopy() { --alive; }

    bool operator==(const ThrowingCopy& o) const { return value == o.value; }
    bool operator!=(const ThrowingCopy& o) const { return value != o.value; }
    bool operator<(const ThrowingCopy& o) const { return value < o.value; }
};

int ThrowingCopy::alive = 0;
int ThrowingCopy::throw_after = -1;

} // namespace

TEST(DequeTest, DefaultIsEmpty) {
    Deque<int> d;
    EXPECT_TRUE(d.empty());
    EXPECT_EQ(d.size(), 0u);
    EXPECT_EQ(d.capacity(), 0);
    EXPECT_THROW(d[0], std::out_of_range);
    EXPECT_THROW(d.front(), std::out_of_range);
    EXPECT_THROW(d.back(), std::out_of_range);
    EXPECT_THROW(d.pop_back(), std::out_of_range);
    EXPECT_THROW(d.pop_front(), std::out_of_range);
}

TEST(DequeTest, PushAndPopBothEnds) {
    Deque<int> d;
    d.push_back(2);
    d.push_back(3);
    d.push_front(1);
    d.push_front(0);

    EXPECT_EQ(d.size(), 4u);
    EXPECT_EQ(d.front(), 0);
    EXPECT_EQ(d.back(), 3);
    for (int i = 0; i < 4; ++i) EXPECT_EQ(d[i], i);

    EXPECT_EQ(d.pop_front(), 0);
    EXPECT_EQ(d.pop_back(), 3);
    EXPECT_EQ(d.size(), 2u);
    EXPECT_EQ(d[0], 1);
    EXPECT_EQ(d[1], 2);
}

TEST(DequeTest, WrapAroundAndGrowth) {
    Deque<int> d;
    // Создаём голову не в нуле и заставляем буфер несколько раз вырасти.
    d.push_front(0);
    for (int i = 1; i <= 100; ++i) {
        if (i % 2 == 0) d.push_back(i);
        else d.push_front(-i);
    }
    ASSERT_EQ(d.size(), 101u);

    std::deque<int> expected;
    expected.push_front(0);
    for (int i = 1; i <= 100; ++i) {
        if (i % 2 == 0) expected.push_back(i);
        else expected.push_front(-i);
    }
    for (size_t i = 0; i < expected.size(); ++i) {
        EXPECT_EQ(d[i], expected[i]) << "at index " << i;
    }

    while (!expected.empty()) {
        EXPECT_EQ(d.front(), expected.front());
        EXPECT_EQ(d.back(), expected.back());
        if (expected.size() % 2 == 0) {
            EXPECT_EQ(d.pop_front(), expected.front());
            expected.pop_front();
        } else {
            EXPECT_EQ(d.pop_back(), expected.back());
            expected.pop_back();
        }
    }
    EXPECT_TRUE(d.empty());
    EXPECT_EQ(d.size(), 0u);
}

TEST(DequeTest, Constructors) {
    Deque<int> filled(4, 7);
    ASSERT_EQ(filled.size(), 4u);
    for (size_t i = 0; i < 4; ++i) EXPECT_EQ(filled[i], 7);

    Deque<int> zeroes(3);
    ASSERT_EQ(zeroes.size(), 3u);
    for (size_t i = 0; i < 3; ++i) EXPECT_EQ(zeroes[i], 0);

    Deque<int> list = { 1, 2, 3, 4 };
    ASSERT_EQ(list.size(), 4u);
    EXPECT_EQ(list[0], 1);
    EXPECT_EQ(list[3], 4);

    int arr[] = { 5, 6, 7 };
    Deque<int> from_arr(arr);
    ASSERT_EQ(from_arr.size(), 3u);
    EXPECT_EQ(from_arr[0], 5);
    EXPECT_EQ(from_arr[2], 7);

    Deque<int> copy(from_arr);
    EXPECT_EQ(copy, from_arr);
    copy[1] = 60;
    EXPECT_EQ(from_arr[1], 6);

    Deque<int> moved(std::move(copy));
    ASSERT_EQ(moved.size(), 3u);
    EXPECT_EQ(moved[1], 60);
    EXPECT_TRUE(copy.empty());

    Deque<int> assigned;
    assigned = moved;
    EXPECT_EQ(assigned, moved);
    assigned = std::move(moved);
    EXPECT_EQ(assigned.size(), 3u);
    EXPECT_TRUE(moved.empty());
}

TEST(DequeTest, WorksWithNonTrivialType) {
    Deque<std::string> d;
    d.push_back("beta");
    d.push_front("alpha");
    d.push_back("gamma");
    d.insert(1, "inserted");
    EXPECT_EQ(d[0], "alpha");
    EXPECT_EQ(d[1], "inserted");
    EXPECT_EQ(d[2], "beta");
    EXPECT_EQ(d[3], "gamma");

    Deque<std::string> copy = d;
    EXPECT_EQ(copy.pop_front(), "alpha");
    EXPECT_EQ(d.front(), "alpha");
    EXPECT_EQ(copy.size(), 3u);
}

TEST(DequeTest, Insert) {
    Deque<int> d = { 1, 2, 3 };
    d.insert(0, 0);
    d.insert(2, 15);
    d.insert(d.size(), 4);
    ASSERT_EQ(d.size(), 6u);
    int expected[] = { 0, 1, 15, 2, 3, 4 };
    for (size_t i = 0; i < 6; ++i) EXPECT_EQ(d[i], expected[i]);
    EXPECT_THROW(d.insert(7, 9), std::out_of_range);

    // Вставка при заполненном буфере и ненулевой голове.
    Deque<int> ring = { 2, 3 };
    ring.pop_front();
    ring.push_back(4);
    ring.push_back(5); // head мог сместиться, буфер вырастет
    ring.insert(1, 99);
    ASSERT_EQ(ring.size(), 4u);
    EXPECT_EQ(ring[0], 3);
    EXPECT_EQ(ring[1], 99);
    EXPECT_EQ(ring[2], 4);
    EXPECT_EQ(ring[3], 5);
}

TEST(DequeTest, Erase) {
    Deque<int> d = { 1, 2, 3, 4, 5 };
    d.erase(1);
    ASSERT_EQ(d.size(), 4u);
    int exp1[] = { 1, 3, 4, 5 };
    for (size_t i = 0; i < 4; ++i) EXPECT_EQ(d[i], exp1[i]);

    d.erase(1, 2);
    ASSERT_EQ(d.size(), 2u);
    EXPECT_EQ(d[0], 1);
    EXPECT_EQ(d[1], 5);

    d.erase(0, 2);
    EXPECT_TRUE(d.empty());
    EXPECT_EQ(d.capacity(), 5);

    Deque<int> e = { 1, 2 };
    EXPECT_THROW(e.erase(3), std::out_of_range);
    EXPECT_THROW(e.erase(1, 5), std::out_of_range);
}

TEST(DequeTest, ResizeClearShrink) {
    Deque<int> d = { 1, 2, 3, 4 };
    int old_cap = static_cast<int>(d.capacity());
    d.resize(2);
    EXPECT_EQ(d, (Deque<int>{ 1, 2 }));
    d.resize(5);
    EXPECT_EQ(d.size(), 5u);
    EXPECT_EQ(d[1], 2);
    EXPECT_EQ(d[2], 0);
    EXPECT_EQ(d[4], 0);
    EXPECT_GE(d.capacity(), 5);

    d.shrink_to_fit();
    EXPECT_EQ(d.capacity(), 5);
    EXPECT_EQ(d.size(), 5u);

    d.clear();
    EXPECT_TRUE(d.empty());
    EXPECT_EQ(d.size(), 0u);
    d.push_back(42);
    EXPECT_EQ(d.front(), 42);
    EXPECT_EQ(d.back(), 42);
    (void)old_cap;
}

TEST(DequeTest, FindRfindCount) {
    Deque<int> d = { 1, 2, 3, 2, 4, 2 };
    EXPECT_EQ(d.find(2), 1);
    EXPECT_EQ(d.rfind(2), 5);
    EXPECT_EQ(d.find(9), -1);
    EXPECT_EQ(d.rfind(9), -1);
    EXPECT_EQ(d.count(2), 3u);
    EXPECT_EQ(d.count(9), 0u);
    EXPECT_EQ(d.find(1), 0);
    EXPECT_EQ(d.find(4), 4);
}

TEST(DequeTest, ComparisonsAndOutput) {
    Deque<int> a = { 1, 2, 3 };
    Deque<int> b = { 1, 2, 4 };
    Deque<int> c = { 1, 2 };

    EXPECT_TRUE(a == a);
    EXPECT_TRUE(a != b);
    EXPECT_TRUE(a < b);
    EXPECT_TRUE(b > a);
    EXPECT_TRUE(a <= b);
    EXPECT_TRUE(b >= a);
    EXPECT_TRUE(c < a);
    EXPECT_TRUE(a > c);
    EXPECT_FALSE(a < c);

    std::ostringstream os;
    os << a;
    EXPECT_EQ(os.str(), "[1, 2, 3]");

    std::ostringstream empty_os;
    empty_os << Deque<int>();
    EXPECT_EQ(empty_os.str(), "[]");
}

TEST(DequeTest, Iterators) {
    Deque<int> d;
    d.push_front(2);
    d.push_front(1);
    d.push_back(3);

    int sum = 0;
    for (int x : d) sum += x;
    EXPECT_EQ(sum, 6);

    auto it = d.begin();
    EXPECT_EQ(*it, 1);
    ++it;
    EXPECT_EQ(*it, 2);
    it++;
    EXPECT_EQ(*it, 3);
    --it;
    EXPECT_EQ(*it, 2);
    it--;
    EXPECT_EQ(*it, 1);

    *it = 10;
    EXPECT_EQ(d[0], 10);

    EXPECT_EQ(d.begin(), d.begin());
    EXPECT_NE(d.begin(), d.end());
    EXPECT_EQ(d.end(), d.end());
    const Deque<int>& cd = d;
    EXPECT_EQ(cd.begin(), d.begin());
}

TEST(DequeTest, RandomStressAgainstStdDeque) {
    std::mt19937 rng(12345);
    Deque<int> d;
    std::deque<int> ref;

    for (int step = 0; step < 5000; ++step) {
        int op = static_cast<int>(rng() % 8);
        int value = static_cast<int>(rng() % 1000);
        if (op == 0) {
            d.push_back(value);
            ref.push_back(value);
        } else if (op == 1) {
            d.push_front(value);
            ref.push_front(value);
        } else if (op == 2 && !ref.empty()) {
            ASSERT_EQ(d.pop_back(), ref.back());
            ref.pop_back();
        } else if (op == 3 && !ref.empty()) {
            ASSERT_EQ(d.pop_front(), ref.front());
            ref.pop_front();
        } else if (op == 4) {
            size_t pos = ref.empty() ? 0 : rng() % (ref.size() + 1);
            d.insert(pos, value);
            ref.insert(ref.begin() + static_cast<std::ptrdiff_t>(pos), value);
        } else if (op == 5 && !ref.empty()) {
            size_t pos = rng() % ref.size();
            size_t cnt = 1 + rng() % (ref.size() - pos);
            if (rng() % 2 == 0) cnt = 1;
            d.erase(pos, cnt);
            ref.erase(ref.begin() + static_cast<std::ptrdiff_t>(pos),
                      ref.begin() + static_cast<std::ptrdiff_t>(pos + cnt));
        } else if (op == 6) {
            size_t new_size = rng() % 64;
            d.resize(new_size);
            ref.resize(new_size, 0);
        } else if (op == 7 && ref.empty()) {
            d.clear();
            ref.clear();
        }

        ASSERT_EQ(d.size(), ref.size()) << "step " << step;
        if (step % 25 == 0) {
            for (size_t i = 0; i < ref.size(); ++i) {
                ASSERT_EQ(d[i], ref[i]) << "step " << step << " index " << i;
            }
        }
    }

    ASSERT_EQ(d.size(), ref.size());
    for (size_t i = 0; i < ref.size(); ++i) {
        EXPECT_EQ(d[i], ref[i]);
    }
}

TEST(DequeTest, FrontBackReturnReferences) {
    static_assert(std::is_same_v<decltype(std::declval<Deque<int>&>().front()), int&>);
    static_assert(std::is_same_v<decltype(std::declval<const Deque<int>&>().front()), const int&>);
    static_assert(std::is_same_v<decltype(std::declval<Deque<int>&>().back()), int&>);
    static_assert(std::is_same_v<decltype(std::declval<const Deque<int>&>().back()), const int&>);

    Deque<int> d = { 1, 2, 3 };
    d.front() = 10;
    d.back() = 30;
    EXPECT_EQ(d[0], 10);
    EXPECT_EQ(d[2], 30);

    const Deque<int>& cd = d;
    EXPECT_EQ(cd.front(), 10);
    EXPECT_EQ(cd.back(), 30);

    Deque<std::string> s = { "alpha", "beta" };
    s.front() += "!";
    s.back() = "B";
    EXPECT_EQ(s[0], "alpha!");
    EXPECT_EQ(s[1], "B");
}

TEST(DequeTest, FrontBackReturnReferencesAndHandleSelfAliasing) {
    Deque<int> d = { 1, 2, 3 };
    // Аргумент — ссылка на элемент этого же контейнера; рост буфера
    // не должен инвалидировать его до копирования.
    d.push_back(d.front());
    // К этому моменту back() == 1 (только что добавленный элемент).
    d.push_front(d.back());
    EXPECT_EQ(d.size(), 5u);
    EXPECT_EQ(d[0], 1);
    EXPECT_EQ(d[1], 1);
    EXPECT_EQ(d[2], 2);
    EXPECT_EQ(d[3], 3);
    EXPECT_EQ(d[4], 1);
}

TEST(DequeTest, ConstIteratorsAreReallyConst) {
    Deque<int> d = { 1, 2, 3 };
    const Deque<int>& cd = d;

    static_assert(std::is_same_v<decltype(cd.begin()), Deque<int>::const_iterator>);
    static_assert(std::is_same_v<decltype(cd.end()), Deque<int>::const_iterator>);
    static_assert(std::is_same_v<decltype(*cd.begin()), const int&>);
    static_assert(std::is_same_v<decltype(*d.begin()), int&>);

    Deque<int>::const_iterator ci = d.begin(); // iterator -> const_iterator
    EXPECT_EQ(*ci, 1);
    EXPECT_EQ(std::distance(cd.begin(), cd.end()), 3);
    EXPECT_EQ(cd.cbegin(), cd.begin());
    EXPECT_EQ(cd.cend(), cd.end());

    *d.begin() = 42;
    EXPECT_EQ(cd.front(), 42);
}

TEST(DequeTest, CapacityHasSizeTypeAndShrinkIsNotNoexcept) {
    static_assert(std::is_same_v<decltype(std::declval<const Deque<int>&>().capacity()), size_t>);
    static_assert(!std::is_nothrow_invocable_v<decltype(&Deque<int>::shrink_to_fit), Deque<int>&>);

    Deque<int> d = { 1, 2, 3, 4 };
    d.shrink_to_fit();
    EXPECT_EQ(d.capacity(), d.size());
    EXPECT_EQ(d, (Deque<int>{ 1, 2, 3, 4 }));
}

TEST(DequeTest, DestroysElementsOnClearErasePopResize) {
    Tracked::alive = 0;
    Tracked::constructed = 0;
    Tracked::destroyed = 0;

    {
        Deque<Tracked> d = { Tracked(1), Tracked(2), Tracked(3), Tracked(4) };
        EXPECT_EQ(d.size(), 4u);
        EXPECT_EQ(Tracked::alive, 4);

        d.erase(1, 2);
        EXPECT_EQ(d.size(), 2u);
        EXPECT_EQ(Tracked::alive, 2);

        d.pop_front();
        EXPECT_EQ(d.size(), 1u);
        EXPECT_EQ(Tracked::alive, 1);

        d.resize(5, Tracked(9));
        EXPECT_EQ(d.size(), 5u);
        EXPECT_EQ(Tracked::alive, 5);

        d.resize(2);
        EXPECT_EQ(d.size(), 2u);
        EXPECT_EQ(Tracked::alive, 2);

        d.shrink_to_fit();
        EXPECT_EQ(Tracked::alive, 2);

        d.clear();
        EXPECT_EQ(Tracked::alive, 0);

        d.push_back(Tracked(7));
        EXPECT_EQ(Tracked::alive, 1);
    }

    EXPECT_EQ(Tracked::alive, 0);
    EXPECT_EQ(Tracked::constructed, Tracked::destroyed);
}

TEST(DequeTest, SupportsNonDefaultConstructibleType) {
    Deque<NoDefault> d = { NoDefault(1), NoDefault(2), NoDefault(3) };
    d.push_back(NoDefault(4));
    d.push_front(NoDefault(0));
    d.insert(2, NoDefault(99));

    ASSERT_EQ(d.size(), 6u);
    EXPECT_EQ(d[0].value, 0);
    EXPECT_EQ(d[1].value, 1);
    EXPECT_EQ(d[2].value, 99);
    EXPECT_EQ(d[5].value, 4);

    d.shrink_to_fit();
    EXPECT_EQ(d.size(), 6u);

    Deque<NoDefault> copy = d;
    EXPECT_EQ(copy.size(), d.size());
    EXPECT_EQ(copy[2].value, 99);

    Deque<NoDefault> moved(std::move(copy));
    EXPECT_TRUE(copy.empty());
    EXPECT_EQ(moved.size(), 6u);
    EXPECT_EQ(moved[5].value, 4);
}

TEST(DequeTest, SupportsMoveOnlyType) {
    Deque<std::unique_ptr<int>> d;
    d.push_back(std::make_unique<int>(1));
    d.push_front(std::make_unique<int>(0));
    d.push_back(std::make_unique<int>(2));

    ASSERT_EQ(d.size(), 3u);
    EXPECT_EQ(*d[0], 0);
    EXPECT_EQ(*d[2], 2);

    auto popped = d.pop_back();
    EXPECT_EQ(*popped, 2);
    d.push_back(std::move(popped));
    d.shrink_to_fit();

    Deque<std::unique_ptr<int>> moved(std::move(d));
    ASSERT_EQ(moved.size(), 3u);
    EXPECT_TRUE(d.empty());
    EXPECT_EQ(*moved[2], 2);
}

TEST(DequeTest, ExceptionSafetyOnCopyingOperations) {
    ThrowingCopy::alive = 0;
    ThrowingCopy::throw_after = -1;

    {
        Deque<ThrowingCopy> d;
        d.push_back(ThrowingCopy(1));
        d.push_back(ThrowingCopy(2));
        d.push_back(ThrowingCopy(3));
        d.push_back(ThrowingCopy(4));
        ASSERT_EQ(d.size(), 4u);
        ASSERT_EQ(ThrowingCopy::alive, 4);
        ASSERT_EQ(d.capacity(), 4u);

        // Рост буфера копирует элементы; копирование бросает.
        ThrowingCopy::throw_after = 0;
        EXPECT_THROW(d.push_back(ThrowingCopy(5)), std::runtime_error);
        EXPECT_EQ(d.size(), 4u);
        EXPECT_EQ(ThrowingCopy::alive, 4);
        for (int i = 0; i < 4; ++i) {
            EXPECT_EQ(d[i].value, i + 1);
        }

        ThrowingCopy value(99);
        ThrowingCopy::throw_after = 0;
        EXPECT_THROW(d.push_back(value), std::runtime_error);
        EXPECT_EQ(d.size(), 4u);
        EXPECT_EQ(ThrowingCopy::alive, 5);

        EXPECT_THROW(d.insert(1, value), std::runtime_error);
        EXPECT_EQ(d.size(), 4u);
        EXPECT_EQ(ThrowingCopy::alive, 5);
        EXPECT_EQ(d[0].value, 1);
        EXPECT_EQ(d[1].value, 2);

        ThrowingCopy::throw_after = -1;
        d.push_back(value);
        EXPECT_EQ(d.size(), 5u);
        EXPECT_EQ(ThrowingCopy::alive, 6);
        d.shrink_to_fit();
        EXPECT_EQ(ThrowingCopy::alive, 6);
        EXPECT_EQ(d.back().value, 99);
    }

    EXPECT_EQ(ThrowingCopy::alive, 0);
}

TEST(DequeTest, InsertAtEndPreservesStrings) {
    Deque<std::string> basic;
    basic.push_back("alpha");
    basic.push_back("beta");
    basic.insert(basic.size(), "gamma");
    ASSERT_EQ(basic.size(), 3u);
    EXPECT_EQ(basic[0], "alpha");
    EXPECT_EQ(basic[1], "beta");
    EXPECT_EQ(basic[2], "gamma");

    Deque<std::string> full = { "one", "two" };
    ASSERT_EQ(full.size(), full.capacity());
    full.insert(full.size(), "three");
    ASSERT_EQ(full.size(), 3u);
    EXPECT_EQ(full[0], "one");
    EXPECT_EQ(full[1], "two");
    EXPECT_EQ(full[2], "three");

    Deque<std::string> shifted = { "a", "b", "c" };
    shifted.pop_front();
    ASSERT_GT(shifted.capacity(), shifted.size());
    shifted.insert(shifted.size(), "d");
    ASSERT_EQ(shifted.size(), 3u);
    EXPECT_EQ(shifted[0], "b");
    EXPECT_EQ(shifted[1], "c");
    EXPECT_EQ(shifted[2], "d");
}

TEST(DequeTest, InsertAtEndWithMoveOnlyType) {
    Deque<std::unique_ptr<int>> d;
    for (int i = 1; i <= 4; ++i) {
        d.push_back(std::make_unique<int>(i));
    }
    ASSERT_EQ(d.size(), d.capacity());
    d.insert(d.size(), std::make_unique<int>(5));
    ASSERT_EQ(d.size(), 5u);
    for (int i = 0; i < 5; ++i) {
        ASSERT_NE(d[static_cast<size_t>(i)], nullptr);
        EXPECT_EQ(*d[static_cast<size_t>(i)], i + 1);
    }
}

TEST(DequeTest, ResizeWithSelfAliasedValue) {
    Deque<std::string> growing = { "a", "b" };
    growing.resize(5, growing[0]);
    ASSERT_EQ(growing.size(), 5u);
    EXPECT_EQ(growing[0], "a");
    EXPECT_EQ(growing[1], "b");
    EXPECT_EQ(growing[2], "a");
    EXPECT_EQ(growing[3], "a");
    EXPECT_EQ(growing[4], "a");

    Deque<std::string> spare = { "x", "y", "z", "w" };
    spare.pop_back();
    spare.resize(4, spare[1]);
    ASSERT_EQ(spare.size(), 4u);
    EXPECT_EQ(spare[0], "x");
    EXPECT_EQ(spare[1], "y");
    EXPECT_EQ(spare[2], "z");
    EXPECT_EQ(spare[3], "y");
}

TEST(DequeTest, PushAliasingAcrossGrowthWithNonTrivialTypes) {
    Deque<std::string> d = { "alpha", "beta" };
    ASSERT_EQ(d.size(), d.capacity());
    d.push_back(d.front());
    ASSERT_EQ(d.size(), 3u);
    EXPECT_EQ(d[0], "alpha");
    EXPECT_EQ(d[1], "beta");
    EXPECT_EQ(d[2], "alpha");

    d.push_front(d.back());
    ASSERT_EQ(d.size(), 4u);
    EXPECT_EQ(d[0], "alpha");
    EXPECT_EQ(d[1], "alpha");
    EXPECT_EQ(d[2], "beta");
    EXPECT_EQ(d[3], "alpha");

    Deque<std::unique_ptr<int>> moved;
    moved.push_back(std::make_unique<int>(1));
    moved.push_back(std::make_unique<int>(2));
    ASSERT_EQ(moved.size(), moved.capacity());
    moved.push_back(std::move(moved.front()));
    ASSERT_EQ(moved.size(), 3u);
    EXPECT_EQ(moved[0], nullptr);
    ASSERT_NE(moved[1], nullptr);
    EXPECT_EQ(*moved[1], 2);
    ASSERT_NE(moved[2], nullptr);
    EXPECT_EQ(*moved[2], 1);

    Deque<std::unique_ptr<int>> front_moved;
    front_moved.push_back(std::make_unique<int>(10));
    front_moved.push_back(std::make_unique<int>(20));
    ASSERT_EQ(front_moved.size(), front_moved.capacity());
    front_moved.push_front(std::move(front_moved.back()));
    ASSERT_EQ(front_moved.size(), 3u);
    ASSERT_NE(front_moved[0], nullptr);
    EXPECT_EQ(*front_moved[0], 20);
    ASSERT_NE(front_moved[1], nullptr);
    EXPECT_EQ(*front_moved[1], 10);
    EXPECT_EQ(front_moved[2], nullptr);
}

TEST(DequeTest, RandomStressWithStringsAndAliasing) {
    std::mt19937 rng(9876);
    Deque<std::string> d;
    std::deque<std::string> ref;

    for (int step = 0; step < 1500; ++step) {
        int op = static_cast<int>(rng() % 9);
        std::string value = "v" + std::to_string(rng() % 50);
        if (op == 0) {
            d.push_back(value);
            ref.push_back(value);
        } else if (op == 1) {
            d.push_front(value);
            ref.push_front(value);
        } else if (op == 2 && !ref.empty()) {
            ASSERT_EQ(d.pop_back(), ref.back());
            ref.pop_back();
        } else if (op == 3 && !ref.empty()) {
            ASSERT_EQ(d.pop_front(), ref.front());
            ref.pop_front();
        } else if (op == 4) {
            size_t pos = ref.empty() ? 0 : rng() % (ref.size() + 1);
            d.insert(pos, value);
            ref.insert(ref.begin() + static_cast<std::ptrdiff_t>(pos), value);
        } else if (op == 5 && !ref.empty()) {
            size_t pos = rng() % ref.size();
            size_t cnt = 1 + rng() % (ref.size() - pos);
            if (rng() % 2 == 0) cnt = 1;
            d.erase(pos, cnt);
            ref.erase(ref.begin() + static_cast<std::ptrdiff_t>(pos),
                      ref.begin() + static_cast<std::ptrdiff_t>(pos + cnt));
        } else if (op == 6) {
            size_t new_size = rng() % 48;
            d.resize(new_size);
            ref.resize(new_size);
        } else if (op == 7 && !ref.empty()) {
            size_t new_size = ref.size() + (rng() % 5);
            if (new_size > 60) new_size = 60;
            size_t idx = rng() % ref.size();
            std::string fill = ref[idx];
            d.resize(new_size, d[idx]);
            ref.resize(new_size, fill);
        } else if (op == 8) {
            d.shrink_to_fit();
            EXPECT_EQ(d.capacity(), d.size());
        }

        ASSERT_EQ(d.size(), ref.size()) << "step " << step;
        if (step % 20 == 0) {
            for (size_t i = 0; i < ref.size(); ++i) {
                ASSERT_EQ(d[i], ref[i]) << "step " << step << " index " << i;
            }
        }
    }

    ASSERT_EQ(d.size(), ref.size());
    for (size_t i = 0; i < ref.size(); ++i) {
        EXPECT_EQ(d[i], ref[i]);
    }
}
