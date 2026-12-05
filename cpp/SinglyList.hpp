#pragma once
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include "Value.hpp"

class SinglyList {
private:
    struct Node {
        Value data;
        Node* next;
        explicit Node(const Value& x) : data(x), next(nullptr) {}
    };

    Node* head;
    Node* tail;
    int size;

    static void writeU32(std::ostream& out, uint32_t x) {
        unsigned char b[4] = {
            static_cast<unsigned char>(x & 0xFFU),
            static_cast<unsigned char>((x >> 8) & 0xFFU),
            static_cast<unsigned char>((x >> 16) & 0xFFU),
            static_cast<unsigned char>((x >> 24) & 0xFFU)
        };
        out.write(reinterpret_cast<const char*>(b), 4);
    }

    static bool readU32(std::istream& in, uint32_t& out) {
        unsigned char b[4] = {0, 0, 0, 0};
        if (!in.read(reinterpret_cast<char*>(b), 4)) return false;
        out = static_cast<uint32_t>(b[0])
            | (static_cast<uint32_t>(b[1]) << 8)
            | (static_cast<uint32_t>(b[2]) << 16)
            | (static_cast<uint32_t>(b[3]) << 24);
        return true;
    }

public:
    SinglyList() : head(nullptr), tail(nullptr), size(0) {}

    SinglyList(const SinglyList& other) : head(nullptr), tail(nullptr), size(0) {
        for (Node* p = other.head; p != nullptr; p = p->next)
            pushBack(p->data);
    }

    SinglyList& operator=(const SinglyList& other) {
        if (this == &other) return *this;
        SinglyList tmp(other);
        *this = std::move(tmp);
        return *this;
    }

    SinglyList(SinglyList&& other) noexcept
        : head(other.head), tail(other.tail), size(other.size) {
        other.head = nullptr;
        other.tail = nullptr;
        other.size = 0;
    }

    SinglyList& operator=(SinglyList&& other) noexcept {
        if (this == &other) return *this;
        clear();
        head = other.head;
        tail = other.tail;
        size = other.size;
        other.head = nullptr;
        other.tail = nullptr;
        other.size = 0;
        return *this;
    }

    ~SinglyList() { clear(); }

    void pushFront(const Value& x) {
        Node* n = new Node(x);
        n->next = head;
        head = n;
        if (!tail) tail = n;
        ++size;
    }

    void pushBack(const Value& x) {
        Node* n = new Node(x);
        if (!tail) head = tail = n;
        else { tail->next = n; tail = n; }
        ++size;
    }

    void insertBefore(const Value& value, const Value& x) {
        if (!head) return;
        if (head->data == value) { pushFront(x); return; }
        Node* p = head;
        while (p->next && p->next->data != value) p = p->next;
        if (!p->next) return;
        Node* n = new Node(x);
        n->next = p->next;
        p->next = n;
        ++size;
    }

    void insertAfter(const Value& value, const Value& x) {
        Node* p = head;
        while (p && p->data != value) p = p->next;
        if (!p) return;
        Node* n = new Node(x);
        n->next = p->next;
        p->next = n;
        if (p == tail) tail = n;
        ++size;
    }

    Value popFront() {
        if (!head) return Value();
        Node* p = head;
        Value ret = p->data;
        head = head->next;
        delete p;
        --size;
        if (!head) tail = nullptr;
        return ret;
    }

    Value popBack() {
        if (!head) return Value();
        if (head == tail) {
            Value ret = head->data;
            delete head;
            head = tail = nullptr;
            size = 0;
            return ret;
        }
        Node* p = head;
        Value ret = tail->data;
        while (p->next != tail) p = p->next;
        delete tail;
        tail = p;
        tail->next = nullptr;
        --size;
        return ret;
    }

    bool find(const Value& x) const {
        Node* p = head;
        while (p) {
            if (p->data == x) return true;
            p = p->next;
        }
        return false;
    }

    void remove(const Value& x) {
        if (!head) return;
        if (head->data == x) { popFront(); return; }
        Node* p = head;
        while (p->next && p->next->data != x) p = p->next;
        if (!p->next) return;
        Node* q = p->next;
        p->next = q->next;
        if (q == tail) tail = p;
        delete q;
        --size;
    }

    void removeBefore(const Value& value) {
        if (!head || !head->next || head->data == value) return;
        if (head->next->data == value) { popFront(); return; }
        Node* p = head;
        while (p->next->next && p->next->next->data != value) p = p->next;
        if (!p->next->next) return;
        Node* q = p->next;
        p->next = q->next;
        delete q;
        --size;
    }

    void removeAfter(const Value& value) {
        Node* p = head;
        while (p && p->data != value) p = p->next;
        if (!p || !p->next) return;
        Node* q = p->next;
        p->next = q->next;
        if (q == tail) tail = p;
        delete q;
        --size;
    }

    Value get(int index) const {
        if (index < 0 || index >= size) return Value();
        Node* p = head;
        for (int i = 0; i < index; ++i) p = p->next;
        return p->data;
    }

    int length() const { return size; }

    void print() const {
        Node* p = head;
        while (p) {
            std::cout << p->data << ' ';
            p = p->next;
        }
        std::cout << '\n';
    }

    void clear() { while (head) popFront(); }

    bool serializeText(std::ostream& out) const {
        out << size << '\n';
        for (Node* p = head; p != nullptr; p = p->next) {
            if (!p->data.serializeText(out)) return false;
        }
        return static_cast<bool>(out);
    }

    bool deserializeText(std::istream& in) {
        int count = 0;
        if (!(in >> count) || count < 0) return false;
        SinglyList tmp;
        for (int i = 0; i < count; ++i) {
            Value v;
            if (!Value::deserializeText(in, v)) return false;
            tmp.pushBack(v);
        }
        *this = std::move(tmp);
        return true;
    }

    bool serializeBinary(std::ostream& out) const {
        writeU32(out, static_cast<uint32_t>(size));
        for (Node* p = head; p != nullptr; p = p->next) {
            if (!p->data.serializeBinary(out)) return false;
        }
        return static_cast<bool>(out);
    }

    bool deserializeBinary(std::istream& in) {
        uint32_t count = 0;
        if (!readU32(in, count)) return false;
        SinglyList tmp;
        for (uint32_t i = 0; i < count; ++i) {
            Value v;
            if (!Value::deserializeBinary(in, v)) return false;
            tmp.pushBack(v);
        }
        *this = std::move(tmp);
        return true;
    }

    bool saveText(const std::string& filename) const {
        std::ofstream out(filename);
        return out.is_open() && serializeText(out);
    }

    bool loadText(const std::string& filename) {
        std::ifstream in(filename);
        return in.is_open() && deserializeText(in);
    }

    bool saveBinary(const std::string& filename) const {
        std::ofstream out(filename, std::ios::binary);
        return out.is_open() && serializeBinary(out);
    }

    bool loadBinary(const std::string& filename) {
        std::ifstream in(filename, std::ios::binary);
        return in.is_open() && deserializeBinary(in);
    }
};
