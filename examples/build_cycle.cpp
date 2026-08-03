#include <toygc/heap.hpp>
#include <toygc/object.hpp>
#include <toygc/visitor.hpp>
#include <toygc/ref.hpp>
#include <toygc/types/pair.hpp>
#include <toygc/types/array.hpp>
#include <iostream>

class Node : public toygc::Object {
public:
    explicit Node(int32_t _number) : number(_number) {}

    void trace(toygc::Visitor& _visitor) const override {
        if (next != nullptr)
            _visitor.visit(next);
    }

    Object* next = nullptr;
    int32_t number;
};

int main() {
    toygc::Heap heap;

    toygc::Array* ar1 = heap.allocate<toygc::Array>();
    Node* n1 = heap.allocate<Node>(42);
    Node* n2 = heap.allocate<Node>(52);
    Node* n3 = heap.allocate<Node>(62);
    Node* n4 = heap.allocate<Node>(72);
    Node* n5 = heap.allocate<Node>(82);

    ar1->push(n1);
    ar1->push(n2);
    ar1->push(n3);
    ar1->push(n4);
    ar1->push(n5);

    Node* ptr1 = n1;
    Node* ptr2 = n2;

    heap.addRoot(ar1);

    std::cout << "Before collection: " << heap.objectCount() << " objects\n"; //6
    heap.fullCollect();
    std::cout << "After collection: " << heap.objectCount() << " objects\n"; //6

    ar1->at(0) = nullptr;
    ar1->at(1) = nullptr;
    ar1->at(2) = nullptr;
    std::cout << "----------------------\n";

    std::cout << "Before collection: " << heap.objectCount() << " objects\n"; //6
    heap.fullCollect();
    std::cout << "After collection: " << heap.objectCount() << " objects\n"; //5 (n3 is freed)

    const auto& stats = heap.getStats();
    std::cout << "\n---Heap stats---\n";
    std::cout << "Collections run: " << stats.collectionsRun << "\n";
    std::cout << "Objects freed (last collection): " << stats.objectsFreedLastCollection << "\n";
    std::cout << "Total objects freed: " << stats.totalObjectsFreed << "\n";
    std::cout << "Total objects ever allocated: " << stats.totalObjectsAllocated << "\n";
}