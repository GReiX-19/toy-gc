#include <catch2/catch_test_macros.hpp>
#include <toygc/heap.hpp>
#include <toygc/object.hpp>
#include <toygc/visitor.hpp>
#include <toygc/types/pair.hpp>

namespace {

    class Node : public toygc::Object {
    public:
        toygc::Object* next = nullptr;

        void trace(toygc::Visitor& _visitor) const override {
            if (next != nullptr)
                _visitor.visit(next);
        }
    };

}

TEST_CASE("rooted object survives collection", "[gc][mark-seep]") {
    toygc::Heap heap;
    Node* a = heap.allocate<Node>();
    heap.addRoot(a);

    heap.collect();

    REQUIRE(heap.objectCount() == 1);
}

TEST_CASE("unrooted object is collected", "[gc][mark-sweep]") {
    toygc::Heap heap;
    heap.allocate<Node>();

    heap.collect();

    REQUIRE(heap.objectCount() == 0);
}

TEST_CASE("unreachable cycle is collected", "[gc][mark-sweep][cycle]") {
    toygc::Heap heap;
    Node* b = heap.allocate<Node>();
    Node* c = heap.allocate<Node>();
    b->next = c;
    c->next = b;

    heap.collect();

    REQUIRE(heap.objectCount() == 0);
}

TEST_CASE("reachable cycle through a root survives", "[gc][mark-sweep][cycle]") {
    toygc::Heap heap;
    toygc::Pair* p1 = heap.allocate<toygc::Pair>();
    toygc::Pair* p2 = heap.allocate<toygc::Pair>();
    p1->first = p2;
    p1->second = p1;
    heap.addRoot(p1);

    heap.collect();

    REQUIRE(heap.objectCount() == 2);
}

TEST_CASE("removing root allows cycle to be collected", "[gc][mark-sweep][cycle]") {
    toygc::Heap heap;
    toygc::Pair* p1 = heap.allocate<toygc::Pair>();
    toygc::Pair* p2 = heap.allocate<toygc::Pair>();
    p1->first = p2;
    p1->second = p1;
    heap.addRoot(p1);
    heap.collect();

    REQUIRE(heap.objectCount() == 2);

    heap.removeRoot(p1);
    heap.collect();

    REQUIRE(heap.objectCount() == 0);
}