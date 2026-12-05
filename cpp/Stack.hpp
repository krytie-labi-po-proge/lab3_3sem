#pragma once
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include "Value.hpp"

class Stack {
private:
    struct Node {
        Value data;
        Node* next;
        explicit Node(const Value& x) : data(x), next(nullptr) {}
    };

    Node* topNode;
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
    Stack() : topNode(nullptr), size(0) {}

    Stack(const Stack& other) : topNode(nullptr), size(0) {
        if (other.size == 0) return;
        Value* buf = new Value[static_cast<size_t>(other.size)];
        int idx = 0;
        for (Node* p = other.topNode; p != nullptr; p = p->next)
            buf[idx++] = p->data;
        for (int i = idx - 1; i >= 0; --i)
            push(buf[i]);
        delete[] buf;
    }

    Stack& operator=(const Stack& other) {
        if (this == &other) return *this;
        Stack tmp(other);
        *this = std::move(tmp);
        return *this;
    }

    Stack(Stack&& other) noexcept : topNode(other.topNode), size(other.size) {
        other.topNode = nullptr;
        other.size = 0;
    }

    Stack& operator=(Stack&& other) noexcept {
        if (this == &other) return *this;
        clear();
        topNode = other.topNode;
        size = other.size;
        other.topNode = nullptr;
        other.size = 0;
        return *this;
    }

    ~Stack() { clear(); }

    void push(const Value& x) {
        Node* n = new Node(x);
        n->next = topNode;
        topNode = n;
        ++size;
    }

    Value pop() {
        if (!topNode) return Value();
        Node* p = topNode;
        Value x = p->data;
        topNode = p->next;
        delete p;
        --size;
        return x;
    }

    Value top() const {
        return topNode ? topNode->data : Value();
    }

    int length() const { return size; }

    void print() const {
        Node* p = topNode;
        while (p) {
            std::cout << p->data << ' ';
            p = p->next;
        }
        std::cout << '\n';
    }

    void clear() { while (topNode) pop(); }

    bool serializeText(std::ostream& out) const {
        out << size << '\n';
        if (size == 0) return static_cast<bool>(out);
        Value* buf = new Value[static_cast<size_t>(size)];
        int idx = 0;
        for (Node* p = topNode; p != nullptr; p = p->next)
            buf[idx++] = p->data;
        bool ok = true;
        for (int i = idx - 1; i >= 0; --i) {
            if (!buf[i].serializeText(out)) { ok = false; break; }
        }
        delete[] buf;
        return ok && static_cast<bool>(out);
    }

    bool deserializeText(std::istream& in) {
        int count = 0;
        if (!(in >> count) || count < 0) return false;
        Stack tmp;
        for (int i = 0; i < count; ++i) {
            Value v;
            if (!Value::deserializeText(in, v)) return false;
            tmp.push(v);
        }
        *this = std::move(tmp);
        return true;
    }

    bool serializeBinary(std::ostream& out) const {
        writeU32(out, static_cast<uint32_t>(size));
        if (size == 0) return static_cast<bool>(out);
        Value* buf = new Value[static_cast<size_t>(size)];
        int idx = 0;
        for (Node* p = topNode; p != nullptr; p = p->next)
            buf[idx++] = p->data;
        bool ok = true;
        for (int i = idx - 1; i >= 0; --i) {
            if (!buf[i].serializeBinary(out)) { ok = false; break; }
        }
        delete[] buf;
        return ok && static_cast<bool>(out);
    }

    bool deserializeBinary(std::istream& in) {
        uint32_t count = 0;
        if (!readU32(in, count)) return false;
        Stack tmp;
        for (uint32_t i = 0; i < count; ++i) {
            Value v;
            if (!Value::deserializeBinary(in, v)) return false;
            tmp.push(v);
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
