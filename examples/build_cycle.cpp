#include <toygc/heap.hpp>
#include <toygc/object.hpp>
#include <toygc/visitor.hpp>
#include <toygc/types/pair.hpp>
#include <iostream>

class Node : public toygc::Object {
public:
    explicit Node(const char* _name) : name(_name) {}

    void trace(toygc::Visitor& _visitor) const override {
        if (next != nullptr)
            _visitor.visit(next);
    }

    Object* next = nullptr;
    const char* name;
};

int main() {
    toygc::Heap heap;

    Node* a = heap.allocate<Node>("A");
    heap.addRoot(a);

    std::cout << "Before collect: " << heap.objectCount() << " objects\n";
    heap.collect();
    std::cout << "After collect: " << heap.objectCount() << " objects (A should survive)\n";

    Node* garbage = heap.allocate<Node>("Garbage");
    (void)garbage;

    std::cout << "Before collect: " << heap.objectCount() << " objects\n";
    heap.collect();
    std::cout << "After collect: " << heap.objectCount() << " objects (Garbage should be gone)\n";

    Node* b = heap.allocate<Node>("B");
    Node* c = heap.allocate<Node>("C");
    b->next = c;
    c->next = b;

    std::cout << "Before collect: " << heap.objectCount() << " objects\n";
    heap.collect();
    std::cout << "After collect:  " << heap.objectCount()
        << " objects (B and C should BOTH be gone, despite pointing at each other)\n";

    toygc::Pair* p1 = heap.allocate<toygc::Pair>();
    toygc::Pair* p2 = heap.allocate<toygc::Pair>();
    p1->first = p2;
    p2->second = p1;

    heap.addRoot(p1);
    std::cout << "Before collect: " << heap.objectCount() << " objects\n"; // 3 objects
    heap.collect();
    std::cout << "After collect:  " << heap.objectCount()
        << " objects (p1 and p2 should survive, since p1 is rooted and reaches p2\n"; // 3 objects

    heap.removeRoot(p1);
    heap.collect();
    std::cout << "After collect:  " << heap.objectCount() << std::endl; //lasts one object (a) because we no longer can't reach p1 and therefore p2 too  
}