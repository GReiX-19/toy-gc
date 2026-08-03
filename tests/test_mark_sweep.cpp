#include <catch2/catch_test_macros.hpp>
#include <toygc/heap.hpp>
#include <toygc/object.hpp>
#include <toygc/visitor.hpp>
#include <toygc/types/pair.hpp>
#include <toygc/types/array.hpp>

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

    heap.fullCollect();

    REQUIRE(heap.objectCount() == 1);
}

TEST_CASE("unrooted object is collected", "[gc][mark-sweep]") {
    toygc::Heap heap;
    heap.allocate<Node>();

    heap.fullCollect();

    REQUIRE(heap.objectCount() == 0);
}

TEST_CASE("unreachable cycle is collected", "[gc][mark-sweep][cycle]") {
    toygc::Heap heap;
    Node* b = heap.allocate<Node>();
    Node* c = heap.allocate<Node>();
    b->next = c;
    c->next = b;

    heap.fullCollect();

    REQUIRE(heap.objectCount() == 0);
}

TEST_CASE("reachable cycle through a root survives", "[gc][mark-sweep][cycle]") {
    toygc::Heap heap;
    toygc::Pair* p1 = heap.allocate<toygc::Pair>();
    toygc::Pair* p2 = heap.allocate<toygc::Pair>();
    p1->first = p2;
    p1->second = p1;
    heap.addRoot(p1);

    heap.fullCollect();

    REQUIRE(heap.objectCount() == 2);
}

TEST_CASE("removing root allows cycle to be collected", "[gc][mark-sweep][cycle]") {
    toygc::Heap heap;
    toygc::Pair* p1 = heap.allocate<toygc::Pair>();
    toygc::Pair* p2 = heap.allocate<toygc::Pair>();
    p1->first = p2;
    p1->second = p1;
    heap.addRoot(p1);
    heap.fullCollect();

    REQUIRE(heap.objectCount() == 2);

    heap.removeRoot(p1);
    heap.fullCollect();

    REQUIRE(heap.objectCount() == 0);
}

TEST_CASE("array elements survive when array is rooted", "[gc][array]") {
    toygc::Heap heap;
    toygc::Array* arr = heap.allocate<toygc::Array>();
    Node* n1 = heap.allocate<Node>();
    Node* n2 = heap.allocate<Node>();

    arr->push(n1);
    arr->push(n2);

    heap.addRoot(arr);
    heap.fullCollect();

    REQUIRE(heap.objectCount() == 3);
}

TEST_CASE("element only reachable through array is collected once slot is cleared", "[gc][array]") {
    toygc::Heap heap;
    toygc::Array* arr = heap.allocate<toygc::Array>();
    Node* n1 = heap.allocate<Node>();

    arr->push(n1);
    heap.addRoot(arr);
    heap.fullCollect();

    REQUIRE(heap.objectCount() == 2);

    arr->at(0) = nullptr;
    heap.fullCollect();

    REQUIRE(heap.objectCount() == 1);
}

TEST_CASE("independently rooted element survives even after array slot is cleared", "[gc][array]") {
    toygc::Heap heap;
    toygc::Array* arr = heap.allocate<toygc::Array>();
    Node* n1 = heap.allocate<Node>();

    arr->push(n1);
    heap.addRoot(arr);
    heap.addRoot(n1);

    arr->at(0) = nullptr;
    heap.fullCollect();

    REQUIRE(heap.objectCount() == 2);
}