#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <utility>
#include <vector>

constexpr std::size_t YOUNG_CAPACITY = 8;
constexpr std::size_t OLD_CAPACITY = 4;
constexpr unsigned PROMOTION_AGE = 2;

struct Object {
    int id = 0;
    unsigned age = 0;
    bool old = false;
    bool marked = false;
    Object* forwarding = nullptr;
    std::array<Object*, 2> children{};
};

std::array<Object, YOUNG_CAPACITY> space_a;
std::array<Object, YOUNG_CAPACITY> space_b;
Object* nursery = space_a.data();
Object* destination = space_b.data();

std::size_t used = 0;
std::size_t free_index = 0;
std::vector<Object*> roots;
std::vector<Object*> old_heap;
std::vector<Object*> remembered;
std::vector<Object*> promoted;

void check(bool condition) {
    if (!condition) {
        throw std::runtime_error("Test failed");
    }
}

bool has_young_children(Object* object) {
    for (Object* child : object->children) {
        if (child != nullptr && !child->old) {
            return true;
        }
    }
    return false;
}

void rebuild_remembered() {
    remembered.clear();
    for (Object* object : old_heap) {
        if (has_young_children(object)) {
            remembered.push_back(object);
        }
    }
}

void write_reference(Object* owner, std::size_t slot, Object* target) {
    owner->children.at(slot) = target;

    if (owner->old && target != nullptr && !target->old &&
        std::find(remembered.begin(), remembered.end(), owner) ==
            remembered.end()) {
        remembered.push_back(owner);
    }
}

std::size_t major_gc() {
    std::vector<Object*> pending;

    auto enqueue = [&](Object* object) {
        if (object != nullptr && object->old && !object->marked) {
            object->marked = true;
            pending.push_back(object);
        }
    };

    for (Object* root : roots) {
        enqueue(root);
    }

    for (std::size_t i = 0; i < used; ++i) {
        for (Object* child : nursery[i].children) {
            enqueue(child);
        }
    }

    while (!pending.empty()) {
        Object* object = pending.back();
        pending.pop_back();

        for (Object* child : object->children) {
            enqueue(child);
        }
    }

    std::size_t freed = 0;
    auto it = old_heap.begin();

    while (it != old_heap.end()) {
        if (!(*it)->marked) {
            delete *it;
            it = old_heap.erase(it);
            ++freed;
        } else {
            (*it)->marked = false;
            ++it;
        }
    }

    rebuild_remembered();
    return freed;
}

Object* copy(Object* object) {
    if (object == nullptr || object->old) {
        return object;
    }

    if (object->forwarding != nullptr) {
        return object->forwarding;
    }

    Object* moved;

    if (object->age + 1 >= PROMOTION_AGE) {
        if (old_heap.size() == OLD_CAPACITY) {
            throw std::runtime_error("Allocation failed: old generation is full");
        }

        moved = new Object(*object);
        moved->old = true;
        old_heap.push_back(moved);
        promoted.push_back(moved);
    } else {
        if (free_index == YOUNG_CAPACITY) {
            throw std::runtime_error("Allocation failed: nursery is full");
        }

        moved = &destination[free_index++];
        *moved = *object;
    }

    ++moved->age;
    moved->forwarding = nullptr;
    moved->marked = false;
    object->forwarding = moved;
    return moved;
}

void minor_gc() {
    std::size_t possible_promotions = 0;

    for (std::size_t i = 0; i < used; ++i) {
        if (nursery[i].age + 1 >= PROMOTION_AGE) {
            ++possible_promotions;
        }
    }

    if (old_heap.size() + possible_promotions > OLD_CAPACITY) {
        major_gc();
    }

    free_index = 0;
    promoted.clear();

    for (Object*& root : roots) {
        root = copy(root);
    }

    for (Object* object : remembered) {
        for (Object*& child : object->children) {
            child = copy(child);
        }
    }

    std::size_t scan = 0;
    std::size_t promoted_scan = 0;

    while (scan < free_index || promoted_scan < promoted.size()) {
        Object* object;

        if (scan < free_index) {
            object = &destination[scan++];
        } else {
            object = promoted[promoted_scan++];
        }

        for (Object*& child : object->children) {
            child = copy(child);
        }
    }

    std::swap(nursery, destination);
    used = free_index;
    promoted.clear();
    rebuild_remembered();
}

Object* allocate(int id) {
    if (used == YOUNG_CAPACITY) {
        minor_gc();
    }

    if (used == YOUNG_CAPACITY) {
        throw std::runtime_error("Allocation failed: nursery is full");
    }

    Object* object = &nursery[used++];
    *object = Object{};
    object->id = id;
    return object;
}

bool valid_references() {
    auto valid = [](Object* pointer) {
        if (pointer == nullptr) {
            return true;
        }

        for (std::size_t i = 0; i < used; ++i) {
            if (pointer == &nursery[i]) {
                return true;
            }
        }

        return std::find(old_heap.begin(), old_heap.end(), pointer) !=
               old_heap.end();
    };

    for (Object* root : roots) {
        if (!valid(root)) {
            return false;
        }
    }

    for (std::size_t i = 0; i < used; ++i) {
        for (Object* child : nursery[i].children) {
            if (!valid(child)) {
                return false;
            }
        }
    }

    for (Object* object : old_heap) {
        for (Object* child : object->children) {
            if (!valid(child)) {
                return false;
            }
        }

        if (has_young_children(object) &&
            std::find(remembered.begin(), remembered.end(), object) ==
                remembered.end()) {
            return false;
        }
    }

    for (Object* object : remembered) {
        if (std::find(old_heap.begin(), old_heap.end(), object) ==
            old_heap.end()) {
            return false;
        }
    }

    return true;
}

void clear_heap() {
    roots.clear();
    minor_gc();
    major_gc();
    minor_gc();
    major_gc();
    check(used == 0 && old_heap.empty() && remembered.empty());
}

int main() {
    try {
        roots = {allocate(1)};
        minor_gc();
        check(roots[0]->age == 1 && !roots[0]->old);

        write_reference(roots[0], 0, allocate(2));
        minor_gc();

        check(roots[0]->old);
        check(!roots[0]->children[0]->old);
        check(remembered.size() == 1);
        check(valid_references());

        minor_gc();

        check(roots[0]->children[0]->old);
        check(old_heap.size() == 2 && remembered.empty());
        check(valid_references());

        std::cout << "Promotion: passed\n";

        write_reference(roots[0], 1, allocate(3));
        check(remembered.size() == 1);

        minor_gc();
        check(roots[0]->children[1]->id == 3);
        check(!roots[0]->children[1]->old);
        check(valid_references());

        write_reference(roots[0], 1, nullptr);
        minor_gc();

        check(used == 0 && remembered.empty());
        check(valid_references());

        std::cout << "Write barrier and remembered set: passed\n";

        Object* young = allocate(4);
        write_reference(young, 0, roots[0]);
        roots = {young};

        Object* previous_nursery = nursery;
        check(major_gc() == 0);
        check(nursery == previous_nursery && used == 1);
        check(old_heap.size() == 2 && valid_references());

        write_reference(roots[0], 0, nullptr);
        check(major_gc() == 2);
        check(used == 1 && old_heap.empty());
        check(valid_references());

        std::cout << "Major GC: passed\n";

        clear_heap();

        for (int i = 0; i < 4; ++i) {
            roots.push_back(allocate(10 + i));
        }

        minor_gc();
        minor_gc();
        check(old_heap.size() == OLD_CAPACITY);

        roots.clear();
        roots.push_back(allocate(20));
        minor_gc();
        minor_gc();

        check(old_heap.size() == 1 && roots[0]->id == 20);
        check(roots[0]->old && valid_references());

        std::cout << "Old generation capacity: passed\n";

        clear_heap();

        roots.push_back(allocate(30));
        for (int i = 0; i < 100; ++i) {
            allocate(100 + i);
        }

        check(roots[0]->old && roots[0]->id == 30);
        check(valid_references());

        clear_heap();
        std::cout << "Short-lived objects and cleanup: passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';

        for (Object* object : old_heap) {
            delete object;
        }

        return EXIT_FAILURE;
    }
}