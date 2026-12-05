#pragma once
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include "Value.hpp"

class Array {
private:
    Value* data;
    int size;
    int capacity;

    void resize(int c) {
        Value* p = new Value[static_cast<size_t>(c)];
        for (int i = 0; i < size; ++i)
            p[i] = data[i];
        delete[] data;
        data = p;
        capacity = c;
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
    explicit Array(int c = 4)
        : data(new Value[static_cast<size_t>(c > 0 ? c : 1)]),
          size(0),
          capacity(c > 0 ? c : 1) {}

    Array(const Array& other)
        : data(new Value[static_cast<size_t>(other.capacity > 0 ? other.capacity : 1)]),
          size(other.size),
          capacity(other.capacity > 0 ? other.capacity : 1) {
        for (int i = 0; i < size; ++i)
            data[i] = other.data[i];
    }

    Array& operator=(const Array& other) {
        if (this == &other) return *this;
        int cap = other.capacity > 0 ? other.capacity : 1;
        Value* p = new Value[static_cast<size_t>(cap)];
        for (int i = 0; i < other.size; ++i)
            p[i] = other.data[i];
        delete[] data;
        data = p;
        size = other.size;
        capacity = cap;
        return *this;
    }

    Array(Array&& other) noexcept
        : data(other.data), size(other.size), capacity(other.capacity) {
        other.data = nullptr;
        other.size = 0;
        other.capacity = 0;
    }

    Array& operator=(Array&& other) noexcept {
        if (this == &other) return *this;
        delete[] data;
        data = other.data;
        size = other.size;
        capacity = other.capacity;
        other.data = nullptr;
        other.size = 0;
        other.capacity = 0;
        return *this;
    }

    ~Array() { delete[] data; }

    void pushBack(const Value& x) {
        if (capacity == 0) resize(4);
        else if (size == capacity) resize(capacity * 2);
        data[size++] = x;
    }

    void insert(int index, const Value& x) {
        if (index < 0 || index > size) return;
        if (capacity == 0) resize(4);
        else if (size == capacity) resize(capacity * 2);
        for (int i = size; i > index; --i)
            data[i] = data[i - 1];
        data[index] = x;
        ++size;
    }

    Value get(int index) const {
        if (index < 0 || index >= size) return Value();
        return data[index];
    }

    void set(int index, const Value& x) {
        if (index >= 0 && index < size) data[index] = x;
    }

    void remove(int index) {
        if (index < 0 || index >= size) return;
        for (int i = index; i < size - 1; ++i)
            data[i] = data[i + 1];
        --size;
    }

    int length() const { return size; }

    void print() const {
        for (int i = 0; i < size; ++i)
            std::cout << data[i] << ' ';
        std::cout << '\n';
    }

    void clear() { size = 0; }

    bool serializeText(std::ostream& out) const {
        out << size << '\n';
        for (int i = 0; i < size; ++i) {
            if (!data[i].serializeText(out)) return false;
        }
        return static_cast<bool>(out);
    }

    bool deserializeText(std::istream& in) {
        int count = 0;
        if (!(in >> count) || count < 0) return false;
        Array tmp(count > 0 ? count : 4);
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
        for (int i = 0; i < size; ++i) {
            if (!data[i].serializeBinary(out)) return false;
        }
        return static_cast<bool>(out);
    }

    bool deserializeBinary(std::istream& in) {
        uint32_t count = 0;
        if (!readU32(in, count)) return false;
        Array tmp(count > 0 ? static_cast<int>(count) : 4);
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
