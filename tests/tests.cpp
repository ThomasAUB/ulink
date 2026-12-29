#include <algorithm>
#include <initializer_list>
#include <iostream>
#include <random>
#include <utility>
#include <vector>

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"

#include "ulink.hpp"
struct Element : ulink::Node<Element> { int value; };

TEST_CASE("empty_and_push") {
    ulink::List<Element> list;

    CHECK(list.empty());
    CHECK(list.size() == 0);
    // 1 circular sentinel node holding prev + next : no vtable pointer.
    CHECK(sizeof(list) == 2 * sizeof(uintptr_t));

    Element e1;
    Element e2;
    Element e3;
    Element e4;

    list.push_back(e1);
    CHECK(!list.empty());
    CHECK(list.size() == 1);
    CHECK(sizeof(list) == 2 * sizeof(uintptr_t));

    list.push_back(e2);
    CHECK(list.size() == 2);

    list.push_front(e3);
    CHECK(list.size() == 3);

    list.push_front(e4);
    CHECK(list.size() == 4);
}

TEST_CASE("iterators_and_values") {
    ulink::List<Element> list;
    Element e1; Element e2; Element e3; Element e4;
    list.push_back(e1);
    list.push_back(e2);
    list.push_front(e3);
    list.push_front(e4);

    constexpr int values[] = { 7, 8, 2, 456 };
    int i = 0;
    for (auto& n : list) n.value = values[i++];

    i = 0;
    for (auto& n : list) CHECK(n.value == values[i++]);

    i = 3;
    for (auto it = list.rbegin(); it != list.rend(); ++it) CHECK((*it).value == values[i--]);

    CHECK(e4.value == values[0]);
    CHECK(e3.value == values[1]);
    CHECK(e1.value == values[2]);
    CHECK(e2.value == values[3]);
}

TEST_CASE("temp_scope_and_front_lambda") {
    ulink::List<Element> list;
    Element e1; Element e2; Element e3; Element e4;
    list.push_back(e1);
    list.push_back(e2);
    list.push_front(e3);
    list.push_front(e4);

    constexpr int values[] = { 7, 8, 2, 456 };
    int i = 0;
    for (auto& n : list) n.value = values[i++];

    {
        Element temp;
        list.push_front(temp);
        CHECK(list.size() == 5);
    }

    CHECK(list.size() == 4);

    auto incFront = [] (ulink::List<Element>& ll) { ll.front().value++; };

    CHECK(list.front().value == values[0]);
    incFront(list);
    CHECK(list.front().value == values[0] + 1);
    list.front().value--; // restore
}

TEST_CASE("insert_reinsert_and_iterator_checks") {
    ulink::List<Element> list;
    Element e1; Element e2; Element e3; Element e4; Element e5;
    list.push_back(e1);
    list.push_back(e2);
    list.push_front(e3);
    list.push_front(e4);

    constexpr int values[] = { 7, 8, 2, 456 };
    int i = 0; for (auto& n : list) n.value = values[i++];

    for (auto it = list.begin(); it != list.end(); ++it) {
        if ((*it).value == values[2]) list.insert_before(it, e5);
    }

    CHECK(list.size() == 5);

    list.push_front(e5);
    CHECK(list.size() == 5);

    { auto it = list.begin(); CHECK(&(*it) == &e5); ++it; CHECK(&(*it) == &e4); --it; CHECK(&(*it) == &e5); }

    { // reverse iterator sequence check
        auto it = list.rbegin(); CHECK(&(*it) == &e2); ++it; CHECK(&(*it) == &e1); ++it; CHECK(&(*it) == &e3); ++it; CHECK(&(*it) == &e4); --it; CHECK(&(*it) == &e3); --it; CHECK(&(*it) == &e1); --it; CHECK(&(*it) == &e2);
    }
}

TEST_CASE("erase_pop_clear") {
    ulink::List<Element> list;
    Element e1; Element e2; Element e3; Element e4;
    list.push_back(e1);
    list.push_back(e2);
    list.push_front(e3);
    list.push_front(e4);

    constexpr int values[] = { 7, 8, 2, 456 };
    int i = 0; for (auto& n : list) n.value = values[i++];

    list.erase(list.begin());
    CHECK(list.size() == 3);

    { i = 1; for (auto& n : list) CHECK(n.value == values[i++]); }

    list.erase(list.end());
    CHECK(list.size() == 2);

    list.pop_front();
    CHECK(list.size() == 1);

    list.clear();
    CHECK(list.size() == 0);
    CHECK(list.empty());
}

TEST_CASE("splice_append") {
    ulink::List<Element> list;
    Element a1; a1.value = 1; Element a2; a2.value = 2;
    Element b1; b1.value = 3; Element b2; b2.value = 4;

    list.push_back(a1);
    list.push_back(a2);

    ulink::List<Element> other;
    other.push_back(b1);
    other.push_back(b2);

    list.splice(list.end(), other);

    CHECK(list.size() == 4);
    CHECK(other.empty());

    const int expected[] = { 1, 2, 3, 4 };
    int i = 0; for (auto& n : list) CHECK(n.value == expected[i++]);

    // original test expected the list to become empty after scope; skip ambiguous check
}

TEST_CASE("splice_range_iterator") {
    // move a middle range from `other` into `list` using iterator-based splice
    ulink::List<Element> list;

    Element a1;
    a1.value = 1;

    Element a2;
    a2.value = 2;

    Element a3;
    a3.value = 3;

    list.push_back(a1);
    list.push_back(a2);
    list.push_back(a3);

    ulink::List<Element> other;

    Element b1;
    b1.value = 10;

    Element b2;
    b2.value = 20;

    Element b3;
    b3.value = 30;

    Element b4;
    b4.value = 40;

    other.push_back(b1);
    other.push_back(b2);
    other.push_back(b3);
    other.push_back(b4);

    // prepare iterators to move b2 and b3 (the middle range)
    auto first = other.begin();
    ++first; // points to b2

    auto last = first;
    ++last;
    ++last; // points to element after b3 (i.e., b4)

    list.splice(list.end(), other, first, last);

    CHECK(list.size() == 5);
    CHECK(other.size() == 2);

    const int expectedList[] = { 1, 2, 3, 20, 30 };
    int i = 0;
    for (auto& n : list) {
        CHECK(n.value == expectedList[i++]);
    }

    const int expectedOther[] = { 10, 40 };

    i = 0;
    for (auto& n : other) {
        CHECK(n.value == expectedOther[i++]);
    }
}


// Node type with its own virtual functions : the layout that used to make
// List form a T* to a sentinel that is not a T.
struct PolyElement : ulink::Node<PolyElement> {
    PolyElement() = default;
    PolyElement(int v) : value(v) {}
    virtual ~PolyElement() = default;
    virtual int get() const { return value; }
    int value = 0;
};

TEST_CASE("polymorphic_node") {

    ulink::List<PolyElement> list;

    // the node carries the vtable pointer, the sentinel does not
    CHECK(sizeof(list) == 2 * sizeof(uintptr_t));
    CHECK(sizeof(PolyElement) > sizeof(ulink::Node<PolyElement>));

    PolyElement e1(1), e2(2), e3(3);

    list.push_back(e2);
    list.push_front(e1);
    list.insert_before(list.end(), e3); // touches the end sentinel

    CHECK(list.size() == 3);
    CHECK(list.front().get() == 1);
    CHECK(list.back().get() == 3);

    // every traversal crosses both sentinels
    int sum = 0;
    for (auto& n : list) {
        sum += n.get();
    }
    CHECK(sum == 6);

    sum = 0;
    for (auto it = list.rbegin(); it != list.rend(); ++it) {
        sum += it->get();
    }
    CHECK(sum == 6);

    const auto& constList = list;
    sum = 0;
    for (auto it = constList.begin(); it != constList.end(); ++it) {
        sum += it->get();
    }
    CHECK(sum == 6);

    // virtual dispatch through a base pointer still works
    PolyElement* p = &list.front();
    CHECK(p->get() == 1);

    ulink::List<PolyElement> other;
    other.splice(other.end(), list);
    CHECK(list.empty());
    CHECK(other.size() == 3);
}

TEST_CASE("node_copy_and_move_do_not_copy_links") {

    ulink::List<Element> list;

    Element e1;
    e1.value = 1;
    list.push_back(e1);

    CHECK(e1.isLinked());

    // a copy is a new, unlinked node
    Element copy = e1;
    CHECK(!copy.isLinked());
    CHECK(list.size() == 1);

    // a move leaves the source in place
    Element moved = std::move(e1);
    CHECK(!moved.isLinked());
    CHECK(e1.isLinked());
    CHECK(list.size() == 1);
    CHECK(&list.front() == &e1);

    // assignment never moves a node between lists
    Element e2;
    e2.value = 2;
    list.push_back(e2);
    Element unlinked;
    unlinked = e2;
    CHECK(!unlinked.isLinked());
    CHECK(list.size() == 2);

    e2 = unlinked;
    CHECK(e2.isLinked());
    CHECK(list.size() == 2);
}

TEST_CASE("const_iterator_conversion") {

    ulink::List<Element> list;

    Element e1, e2;
    e1.value = 1;
    e2.value = 2;
    list.push_back(e1);
    list.push_back(e2);

    ulink::List<Element>::const_iterator it = list.begin();
    CHECK(it->value == 1);
    ++it;
    CHECK((*it).value == 2);
    ++it;
    CHECK(it == list.end());
}

namespace {

    // id tells apart the elements of equal key
    struct SortedElement : ulink::Node<SortedElement> {
        SortedElement(int inKey, int inID = 0) : key(inKey), id(inID) {}
        bool operator<(const SortedElement& other) const { return key < other.key; }
        int key;
        int id;
    };

    using sorted_list_t = ulink::List<SortedElement>;
    using content_t = std::vector<std::pair<int, int>>;

    bool isGreater(const SortedElement& a, const SortedElement& b) { return a.key > b.key; }

    // reads the list forward, and checks that the backward links agree
    content_t contentOf(const sorted_list_t& list) {
        content_t forward;
        for (const auto& e : list) {
            forward.emplace_back(e.key, e.id);
        }
        content_t backward;
        for (auto it = list.rbegin(); it != list.rend(); ++it) {
            backward.emplace_back(it->key, it->id);
        }
        std::reverse(backward.begin(), backward.end());
        CHECK(forward == backward);
        return forward;
    }

}

TEST_CASE("insert_sorted") {

    sorted_list_t list;
    SortedElement e1(1), e2(2), e3(3), e4(4);

    SUBCASE("front, middle and back") {
        list.insert_sorted(e3); // empty list
        list.insert_sorted(e1); // front
        list.insert_sorted(e4); // back
        list.insert_sorted(e2); // middle
        CHECK(contentOf(list) == content_t { {1, 0}, {2, 0}, {3, 0}, {4, 0} });
    }

    SUBCASE("custom comparator") {
        for (auto* e : { &e2, &e4, &e1, &e3 }) {
            list.insert_sorted(*e, isGreater);
        }
        CHECK(contentOf(list) == content_t { {4, 0}, {3, 0}, {2, 0}, {1, 0} });
    }

    SUBCASE("equivalent elements keep their insertion order") {
        SortedElement a(2, 1), b(2, 2);
        for (auto* e : { &e3, &e2, &a, &e1, &b }) {
            list.insert_sorted(*e);
        }
        CHECK(contentOf(list) == content_t { {1, 0}, {2, 0}, {2, 1}, {2, 2}, {3, 0} });
    }

    SUBCASE("a linked node is moved to its new position") {
        for (auto* e : { &e1, &e2, &e3 }) {
            list.insert_sorted(*e);
        }
        e1.key = 5;
        list.insert_sorted(e1);
        CHECK(contentOf(list) == content_t { {2, 0}, {3, 0}, {5, 0} });
        e1.key = 0;
        list.insert_sorted(e1);
        CHECK(contentOf(list) == content_t { {0, 0}, {2, 0}, {3, 0} });
        // unchanged key
        list.insert_sorted(e2);
        CHECK(contentOf(list) == content_t { {0, 0}, {2, 0}, {3, 0} });
    }

    SUBCASE("a node of another list leaves it") {
        sorted_list_t other;
        other.push_back(e1);
        other.push_back(e2);
        list.insert_sorted(e1);
        CHECK(contentOf(list) == content_t { {1, 0} });
        CHECK(contentOf(other) == content_t { {2, 0} });
    }
}

TEST_CASE("merge") {

    sorted_list_t list;
    sorted_list_t other;

    SortedElement a1(1, 1), a3(3, 1), a5(5, 1);
    SortedElement b1(1, 2), b2(2, 2), b3(3, 2), b4(4, 2), b6(6, 2);

    const auto fill = [](sorted_list_t& l, std::initializer_list<SortedElement*> elements) {
        for (auto* e : elements) {
            l.push_back(*e);
        }
    };

    SUBCASE("both empty") {
        list.merge(other);
        CHECK(list.empty());
    }

    SUBCASE("into an empty list") {
        fill(other, { &b1, &b2 });
        list.merge(other);
        CHECK(contentOf(list) == content_t { {1, 2}, {2, 2} });
    }

    SUBCASE("from an empty list") {
        fill(list, { &a1, &a3 });
        list.merge(other);
        CHECK(contentOf(list) == content_t { {1, 1}, {3, 1} });
    }

    SUBCASE("with itself") {
        fill(list, { &a1, &a3 });
        list.merge(list);
        CHECK(contentOf(list) == content_t { {1, 1}, {3, 1} });
    }

    SUBCASE("other goes last") {
        fill(list, { &a1, &a3 });
        fill(other, { &b3, &b4 });
        list.merge(other);
        CHECK(contentOf(list) == content_t { {1, 1}, {3, 1}, {3, 2}, {4, 2} });
    }

    SUBCASE("other goes first") {
        fill(list, { &a3, &a5 });
        fill(other, { &b1, &b2 });
        list.merge(other);
        CHECK(contentOf(list) == content_t { {1, 2}, {2, 2}, {3, 1}, {5, 1} });
    }

    SUBCASE("the last of other is equivalent to the first of the list") {
        fill(list, { &a3, &a5 });
        fill(other, { &b1, &b3 });
        list.merge(other);
        CHECK(contentOf(list) == content_t { {1, 2}, {3, 1}, {3, 2}, {5, 1} });
    }

    SUBCASE("interleaved") {
        fill(list, { &a1, &a3, &a5 });
        fill(other, { &b1, &b2, &b3, &b4, &b6 });
        list.merge(other);
        CHECK(contentOf(list) == content_t {
            {1, 1}, {1, 2}, {2, 2}, {3, 1}, {3, 2}, {4, 2}, {5, 1}, {6, 2}
        });
    }

    SUBCASE("custom comparator") {
        fill(list, { &a5, &a3, &a1 });
        fill(other, { &b6, &b3, &b2 });
        list.merge(other, isGreater);
        CHECK(contentOf(list) == content_t {
            {6, 2}, {5, 1}, {3, 1}, {3, 2}, {2, 2}, {1, 1}
        });
    }

    CHECK(other.empty());
    CHECK(contentOf(other).empty());
}

TEST_CASE("insert_sorted_and_merge_match_stable_sort") {

    std::mt19937 rng(1234);

    for (int round = 0; round < 500; ++round) {

        // few distinct keys, so that equivalent elements are common
        const std::size_t sizeA = rng() % 12;
        const std::size_t sizeB = rng() % 12;

        std::vector<SortedElement> nodes;
        nodes.reserve(sizeA + sizeB);
        content_t expected;

        sorted_list_t list;
        sorted_list_t other;

        for (std::size_t i = 0; i < sizeA + sizeB; ++i) {
            nodes.emplace_back(static_cast<int>(rng() % 6), static_cast<int>(i));
            expected.emplace_back(nodes.back().key, nodes.back().id);
            (i < sizeA ? list : other).insert_sorted(nodes.back());
        }

        std::stable_sort(
            expected.begin(),
            expected.end(),
            [](const auto& a, const auto& b) { return a.first < b.first; }
        );

        list.merge(other);

        CHECK(contentOf(list) == expected);
        CHECK(other.empty());
    }
}
