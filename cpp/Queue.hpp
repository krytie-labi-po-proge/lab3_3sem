#pragma once
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include "Value.hpp"

class Queue {
private:
    struct Node {
        Value data;
        Node* next;
        explicit Node(const Value& x) : data(x), next(nullptr) {}
    };

    Node* first;
    Node* last;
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
    Queue() : first(nullptr), last(nullptr), size(0) {}

    Queue(const Queue& other) : first(nullptr), last(nullptr), size(0) {
        for (Node* p = other.first; p != nullptr; p = p->next)
            push(p->data);
    }

    Queue& operator=(const Queue& other) {
        if (this == &other) return *this;
        Queue tmp(other);
        *this = std::move(tmp);
        return *this;
    }

    Queue(Queue&& other) noexcept
        : first(other.first), last(other.last), size(other.size) {
        other.first = nullptr;
        other.last = nullptr;
        other.size = 0;
    }

    Queue& operator=(Queue&& other) noexcept {
        if (this == &other) return *this;
        clear();
        first = other.first;
        last = other.last;
        size = other.size;
        other.first = nullptr;
        other.last = nullptr;
        other.size = 0;
        return *this;
    }

    ~Queue() { clear(); }

    void push(const Value& x) {
        Node* n = new Node(x);
        if (!last) first = last = n;
        else { last->next = n; last = n; }
        ++size;
    }

    Value pop() {
        if (!first) return Value();
        Node* p = first;
        Value x = p->data;
        first = first->next;
        if (!first) last = nullptr;
        delete p;
        --size;
        return x;
    }

    Value front() const {
        return first ? first->data : Value();
    }

    int length() const { return size; }

    void print() const {
        Node* p = first;
        while (p) {
            std::cout << p->data << ' ';
            p = p->next;
        }
        std::cout << '\n';
    }

    void clear() { while (first) pop(); }

    bool serializeText(std::ostream& out) const {
        out << size << '\n';
        for (Node* p = first; p != nullptr; p = p->next) {
            if (!p->data.serializeText(out)) return false;
        }
        return static_cast<bool>(out);
    }

    bool deserializeText(std::istream& in) {
        int count = 0;
        if (!(in >> count) || count < 0) return false;
        Queue tmp;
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
        for (Node* p = first; p != nullptr; p = p->next) {
            if (!p->data.serializeBinary(out)) return false;
        }
        return static_cast<bool>(out);
    }

    bool deserializeBinary(std::istream& in) {
        uint32_t count = 0;
        if (!readU32(in, count)) return false;
        Queue tmp;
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
