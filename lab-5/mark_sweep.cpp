#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <set>
#include <vector>

struct Object {
    int id;
    bool marked = false;
    std::vector<Object*> children;
};

std::vector<Object*> roots;
std::vector<Object*> heap;

Object* allocate(int id) {
    Object* object = new Object{id, false, {}};
    heap.push_back(object);
    return object;
}

void mark() {
    std::vector<Object*> pending;

    auto enqueue = [&](Object* object) {
        if (object != nullptr && !object->marked) {
            object->marked = true;
            pending.push_back(object);
        }
    };

    for (Object* root : roots) {
        enqueue(root);
    }

    while (!pending.empty()) {
        Object* object = pending.back();
        pending.pop_back();

        for (Object* child : object->children) {
            enqueue(child);
        }
    }
}

std::size_t sweep() {
    std::size_t freed = 0;
    auto it = heap.begin();

    while (it != heap.end()) {
        Object* object = *it;

        if (!object->marked) {
            delete object;
            it = heap.erase(it);
            ++freed;
        } else {
            object->marked = false;
            ++it;
        }
    }

    return freed;
}

std::size_t collect() {
    mark();
    return sweep();
}

void check(bool condition) {
    if (!condition) {
        std::cerr << "Test failed\n";
        std::exit(1);
    }
}

std::set<int> survivor_ids() {
    std::set<int> ids;
    for (Object* object : heap) {
        ids.insert(object->id);
    }
    return ids;
}

bool valid_references() {
    auto valid = [](Object* object) {
        return object == nullptr ||
               std::find(heap.begin(), heap.end(), object) != heap.end();
    };

    for (Object* root : roots) {
        if (!valid(root)) {
            return false;
        }
    }

    for (Object* object : heap) {
        for (Object* child : object->children) {
            if (!valid(child)) {
                return false;
            }
        }
    }

    return true;
}

bool marks_are_reset() {
    return std::all_of(heap.begin(), heap.end(), [](Object* object) {
        return !object->marked;
    });
}

int main() {
    Object* a = allocate(1);
    Object* b = allocate(2);
    Object* c = allocate(3);
    Object* d = allocate(4);
    Object* e = allocate(5);
    allocate(6);

    a->children = {b, nullptr};
    b->children = {c};
    c->children = {a};
    d->children = {e};
    e->children = {d};
    roots = {a, a, nullptr};

    std::size_t freed = collect();
    check(freed == 3);
    check(survivor_ids() == std::set<int>{1, 2, 3});
    check(valid_references() && marks_are_reset());
    std::cout << "Collection 1: freed=" << freed
              << ", remaining=" << heap.size() << '\n';

    freed = collect();
    check(freed == 0);
    check(survivor_ids() == std::set<int>{1, 2, 3});
    check(valid_references() && marks_are_reset());
    std::cout << "Collection 2: freed=" << freed
              << ", remaining=" << heap.size() << '\n';

    roots.clear();

    freed = collect();
    check(freed == 3 && heap.empty());
    check(valid_references());
    std::cout << "Collection 3: freed=" << freed
              << ", remaining=" << heap.size() << '\n';

    check(collect() == 0);
}