#include <array>
#include <iostream>
#include <stdexcept>
#include <vector>

struct Object {
    int id = 0;
    std::array<Object*, 2> children{};
    Object* forwarding = nullptr;
};

constexpr std::size_t CAPACITY = 8;

std::array<Object, CAPACITY> space_a;
std::array<Object, CAPACITY> space_b;

Object* from_space = space_a.data();
Object* to_space = space_b.data();

std::size_t used = 0;
std::size_t free_index = 0;
std::vector<Object*> roots;

Object* allocate(int id) {
    if (used == CAPACITY) {
        throw std::runtime_error("Allocation failed: heap is full");
    }

    Object* object = &from_space[used++];
    *object = Object{};
    object->id = id;
    return object;
}

Object* copy(Object* object) {
    if (object == nullptr) {
        return nullptr;
    }

    if (object->forwarding != nullptr) {
        return object->forwarding;
    }

    if (free_index == CAPACITY) {
        throw std::runtime_error("Allocation failed: to-space is full");
    }

    Object* moved = &to_space[free_index++];
    *moved = *object;
    moved->forwarding = nullptr;
    object->forwarding = moved;
    return moved;
}

std::size_t collect() {
    const std::size_t previous_used = used;
    free_index = 0;

    for (Object*& root : roots) {
        root = copy(root);
    }

    std::size_t scan = 0;
    while (scan < free_index) {
        for (Object*& child : to_space[scan].children) {
            child = copy(child);
        }
        ++scan;
    }

    std::swap(from_space, to_space);
    used = free_index;
    return previous_used - used;
}

void check(bool condition) {
    if (!condition) {
        throw std::runtime_error("Test failed");
    }
}

bool valid_references() {
    auto valid = [](Object* pointer) {
        if (pointer == nullptr) {
            return true;
        }

        for (std::size_t i = 0; i < used; ++i) {
            if (pointer == &from_space[i]) {
                return true;
            }
        }
        return false;
    };

    for (Object* root : roots) {
        if (!valid(root)) {
            return false;
        }
    }

    for (std::size_t i = 0; i < used; ++i) {
        if (from_space[i].forwarding != nullptr) {
            return false;
        }

        for (Object* child : from_space[i].children) {
            if (!valid(child)) {
                return false;
            }
        }
    }
    return true;
}

void check_graph() {
    check(used == 3 && roots.size() == 3);
    check(roots[0] == roots[1] && roots[2] == nullptr);

    Object* a = roots[0];
    Object* b = a->children[0];
    Object* c = a->children[1];

    check(a->id == 1 && b->id == 2 && c->id == 3);
    check(b->children[0] == c);
    check(c->children[0] == a);
    check(valid_references());
}

int main() {
    try {
        Object* a = allocate(1);
        Object* b = allocate(2);
        Object* c = allocate(3);
        Object* d = allocate(4);
        Object* e = allocate(5);
        allocate(6);

        a->children = {b, c};
        b->children = {c, nullptr};
        c->children = {a, nullptr};
        d->children = {e, nullptr};
        e->children = {d, nullptr};
        roots = {a, a, nullptr};

        Object* previous_space = from_space;
        std::size_t freed = collect();

        check(from_space != previous_space && freed == 3);
        check_graph();

        std::cout << "Collection 1: freed=" << freed
                  << ", remaining=" << used << '\n';

        previous_space = from_space;
        freed = collect();

        check(from_space != previous_space && freed == 0);
        check_graph();

        std::cout << "Collection 2: freed=" << freed
                  << ", remaining=" << used << '\n';

        Object* extra = allocate(7);
        check(extra == &from_space[3]);
        roots[0]->children[1]->children[1] = extra;

        freed = collect();

        check(freed == 0 && used == 4);
        check(roots[0]->children[1]->children[1]->id == 7);
        check(valid_references());

        std::cout << "Collection 3: freed=" << freed
                  << ", remaining=" << used << '\n';

        roots.clear();
        freed = collect();

        check(freed == 4 && used == 0 && valid_references());
        check(collect() == 0);

        std::cout << "Collection 4: freed=" << freed
                  << ", remaining=" << used << '\n';

        for (std::size_t i = 0; i < CAPACITY; ++i) {
            roots.push_back(allocate(static_cast<int>(i)));
        }

        check(collect() == 0 && used == CAPACITY);
        check(valid_references());

        bool allocation_failed = false;
        try {
            allocate(100);
        } catch (const std::runtime_error&) {
            allocation_failed = true;
        }
        check(allocation_failed);

        std::cout << "Capacity check: passed\n";

        roots.clear();
        check(collect() == CAPACITY);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
}