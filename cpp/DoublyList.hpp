#pragma once
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include "Value.hpp"

class DoublyList {
private:
    struct Node {
        Value data;
        Node* prev;
        Node* next;
        explicit Node(const Value& x) : data(x), prev(nullptr), next(nullptr) {}
    };

    Node* head;
    Node* tail;
    int size;

    Node* findNode(const Value& x) const {
        Node* p = head;
        while (p) {
            if (p->data == x) return p;
            p = p->next;
        }
        return nullptr;
    }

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
    DoublyList() : head(nullptr), tail(nullptr), size(0) {}

    DoublyList(const DoublyList& other) : head(nullptr), tail(nullptr), size(0) {
        for (Node* p = other.head; p != nullptr; p = p->next)
            pushBack(p->data);
    }

    DoublyList& operator=(const DoublyList& other) {
        if (this == &other) return *this;
        DoublyList tmp(other);
        *this = std::move(tmp);
        return *this;
    }

    DoublyList(DoublyList&& other) noexcept
        : head(other.head), tail(other.tail), size(other.size) {
        other.head = nullptr;
        other.tail = nullptr;
        other.size = 0;
    }

    DoublyList& operator=(DoublyList&& other) noexcept {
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

    ~DoublyList() { clear(); }

    void pushFront(const Value& x) {
        Node* n = new Node(x);
        n->next = head;
        if (head) head->prev = n; else tail = n;
        head = n;
        ++size;
    }

    void pushBack(const Value& x) {
        Node* n = new Node(x);
        n->prev = tail;
        if (tail) tail->next = n; else head = n;
        tail = n;
        ++size;
    }

    void insertBefore(const Value& value, const Value& x) {
        Node* p = findNode(value);
        if (!p) return;
        if (p == head) { pushFront(x); return; }
        Node* n = new Node(x);
        n->prev = p->prev;
        n->next = p;
        p->prev->next = n;
        p->prev = n;
        ++size;
    }

    void insertAfter(const Value& value, const Value& x) {
        Node* p = findNode(value);
        if (!p) return;
        if (p == tail) { pushBack(x); return; }
        Node* n = new Node(x);
        n->prev = p;
        n->next = p->next;
        p->next->prev = n;
        p->next = n;
        ++size;
    }

    Value popFront() {
        if (!head) return Value();
        Node* p = head;
        Value ret = p->data;
        head = head->next;
        if (head) head->prev = nullptr; else tail = nullptr;
        delete p;
        --size;
        return ret;
    }

    Value popBack() {
        if (!tail) return Value();
        Node* p = tail;
        Value ret = p->data;
        tail = tail->prev;
        if (tail) tail->next = nullptr; else head = nullptr;
        delete p;
        --size;
        return ret;
    }

    void remove(const Value& x) {
        Node* p = findNode(x);
        if (!p) return;
        if (p == head) { popFront(); return; }
        if (p == tail) { popBack(); return; }
        p->prev->next = p->next;
        p->next->prev = p->prev;
        delete p;
        --size;
    }

    void removeBefore(const Value& value) {
        Node* p = findNode(value);
        if (!p || !p->prev) return;
        Node* q = p->prev;
        if (q == head) { popFront(); return; }
        q->prev->next = p;
        p->prev = q->prev;
        delete q;
        --size;
    }

    void removeAfter(const Value& value) {
        Node* p = findNode(value);
        if (!p || !p->next) return;
        Node* q = p->next;
        if (q == tail) { popBack(); return; }
        p->next = q->next;
        q->next->prev = p;
        delete q;
        --size;
    }

    bool find(const Value& x) const { return findNode(x) != nullptr; }

    Value get(int index) const {
        if (index < 0 || index >= size) return Value();
        if (index < size / 2) {
            Node* p = head;
            for (int i = 0; i < index; ++i) p = p->next;
            return p->data;
        }
        Node* p = tail;
        for (int i = size - 1; i > index; --i) p = p->prev;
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

    void printReverse() const {
        Node* p = tail;
        while (p) {
            std::cout << p->data << ' ';
            p = p->prev;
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
        DoublyList tmp;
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
        DoublyList tmp;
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
