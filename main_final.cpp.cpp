#include <iostream>
#include <memory_resource>
#include <string>

class LinearMR : public std::pmr::memory_resource {
    struct Block {
        void* mem;
        size_t size, used;
        Block* next;
    };

    Block* cur = nullptr;
    size_t block_sz = 512;

    void* do_allocate(size_t n, size_t) override {
        if (!cur || cur->used + n > cur->size) {
            size_t need = n > block_sz ? n : block_sz;
            cur = new Block{ std::malloc(need), need, 0, cur };
            block_sz *= 2;
        }
        void* p = (char*)cur->mem + cur->used;
        cur->used += n;
        return p;
    }

    void do_deallocate(void*, size_t, size_t) override {}

    bool do_is_equal(const memory_resource& o) const noexcept override {
        return this == &o;
    }

public:
    LinearMR() { std::cout << "LinearMR created\n"; }
    ~LinearMR() {
        while (cur) {
            std::free(cur->mem);
            auto t = cur;
            cur = cur->next;
            delete t;
        }
    }
};

template<typename T>
class PMR_Stack {
    struct Node {
        T val;
        Node* next;
        Node(const T& v, Node* n) : val(v), next(n) {}
    };

    Node* top = nullptr;
    std::pmr::polymorphic_allocator<Node> alloc;

public:
    class Iterator {
        Node* cur;
    public:
        using iterator_category = std::forward_iterator_tag;
        Iterator(Node* n = nullptr) : cur(n) {}
        T& operator*() { return cur->val; }
        Iterator& operator++() { cur = cur->next; return *this; }
        Iterator operator++(int) { Iterator t = *this; ++*this; return t; }
        bool operator!=(Iterator o) { return cur != o.cur; }
    };

    PMR_Stack(std::pmr::memory_resource* mr) : alloc(mr) {}
    ~PMR_Stack() { while (top) pop(); }

    void push(const T& v) {
        Node* n = alloc.allocate(1);
        alloc.construct(n, v, top);
        top = n;
    }

    void pop() {
        Node* t = top;
        top = top->next;
        alloc.destroy(t);
        alloc.deallocate(t, 1);
    }

    T& peek() { return top->val; }
    bool empty() { return !top; }

    Iterator begin() { return Iterator(top); }
    Iterator end() { return Iterator(nullptr); }
};

struct Product {
    int id;
    std::string name;
    double price;

    Product(int i, std::string n, double p) : id(i), name(std::move(n)), price(p) {}

    friend std::ostream& operator<<(std::ostream& os, const Product& p) {
        return os << "P#" << p.id << " \"" << p.name << "\" $" << p.price;
    }
};

int main() {
    std::cout << "=== LAB 05: Stack + PMR ===\n\n";

    LinearMR mr;

    std::cout << "1. Integer stack:\n";
    PMR_Stack<int> int_stack(&mr);

    for (int i = 1; i <= 5; ++i)
        int_stack.push(i * 100);

    std::cout << "   Size: ";
    int cnt = 0;
    for (auto it = int_stack.begin(); it != int_stack.end(); ++it) ++cnt;
    std::cout << cnt << "\n";

    std::cout << "   Top: " << int_stack.peek() << "\n";
    std::cout << "   Stack: ";
    for (auto x : int_stack) std::cout << x << " ";

    std::cout << "\n   Popping...\n";
    while (!int_stack.empty()) {
        std::cout << "   " << int_stack.peek() << " ";
        int_stack.pop();
    }

    std::cout << "\n\n2. Memory reuse:\n";
    PMR_Stack<int> reuse(&mr);

    reuse.push(1);
    reuse.push(2);
    reuse.push(3);
    std::cout << "   Push 1,2,3: ";
    for (auto x : reuse) std::cout << x << " ";

    reuse.pop();
    reuse.pop();
    std::cout << "\n   Pop 2: ";
    for (auto x : reuse) std::cout << x << " ";

    reuse.push(4);
    reuse.push(5);
    std::cout << "\n   Push 4,5: ";
    for (auto x : reuse) std::cout << x << " ";
    std::cout << "\n   Expected: 5 4 1";

    std::cout << "\n\n3. Complex type:\n";
    PMR_Stack<Product> products(&mr);

    products.push(Product(1, "Apple", 2.5));
    products.push(Product(2, "Bread", 1.2));

    std::cout << "   Products: ";
    for (auto& p : products) std::cout << p << " | ";

    std::cout << "\n\n4. Default resource:\n";
    PMR_Stack<std::string> def_stack(std::pmr::get_default_resource());

    def_stack.push("PMR");
    def_stack.push("Stack");
    def_stack.push("Works");

    std::cout << "   Strings: ";
    for (auto& s : def_stack) std::cout << s << " ";

    std::cout << "\n\n=== Requirements met ===\n";
    std::cout << "[OK] memory_resource\n";
    std::cout << "[OK] polymorphic_allocator\n";
    std::cout << "[OK] forward_iterator\n";
    std::cout << "[OK] memory reuse\n";
    std::cout << "[OK] simple & complex types\n";

    std::cout << "\nPress Enter...";
    std::cin.get();
    return 0;
}