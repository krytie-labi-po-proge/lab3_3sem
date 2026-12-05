#pragma once
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include "Array.hpp"
#include "Hashing.hpp"
#include "HashMapLike.hpp"
#include "Value.hpp"

class ChainTable : public HashMapLike {
private:
    Array heads;
    Array keys;
    Array vals;
    Array next;
    int buckets;
    int freeNode;
    size_t size;
    bool autoResize;
    unsigned long long probes;

    void fillHeads(int n) {
        heads.clear();
        for (int i = 0; i < n; ++i) heads.pushBack(Value(-1));
    }

    int bucket(const Value& k) const {
        return static_cast<int>(hashSeeded(k, 0) % static_cast<uint64_t>(buckets));
    }

    int findNode(const Value& k) {
        int idx = heads.get(bucket(k)).asInt();
        while (idx != -1) {
            ++probes;
            if (keys.get(idx) == k) return idx;
            idx = next.get(idx).asInt();
        }
        return -1;
    }

    int alloc(const Value& k, const Value& v) {
        if (freeNode != -1) {
            int s = freeNode;
            freeNode = next.get(s).asInt();
            keys.set(s, k);
            vals.set(s, v);
            return s;
        }
        int s = keys.length();
        keys.pushBack(k);
        vals.pushBack(v);
        next.pushBack(Value(-1));
        return s;
    }

    void grow() {
        Array nodes(16);
        for (int b = 0; b < buckets; ++b) {
            int idx = heads.get(b).asInt();
            while (idx != -1) {
                nodes.pushBack(Value(idx));
                idx = next.get(idx).asInt();
            }
        }
        buckets *= 2;
        fillHeads(buckets);
        for (int i = 0; i < nodes.length(); ++i) {
            int idx = nodes.get(i).asInt();
            int b = bucket(keys.get(idx));
            next.set(idx, heads.get(b));
            heads.set(b, Value(idx));
        }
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
    explicit ChainTable(int buckets_ = 16, bool autoResize_ = true)
        : heads(buckets_ < 4 ? 4 : buckets_),
          keys(16),
          vals(16),
          next(16),
          buckets(buckets_ < 4 ? 4 : buckets_),
          freeNode(-1),
          size(0),
          autoResize(autoResize_),
          probes(0) {
        fillHeads(buckets);
    }

    ChainTable(const ChainTable&) = default;
    ChainTable& operator=(const ChainTable&) = default;
    ChainTable(ChainTable&&) noexcept = default;
    ChainTable& operator=(ChainTable&&) noexcept = default;
    ~ChainTable() override = default;

    void put(const Value& k, const Value& v) override {
        int idx = findNode(k);
        if (idx != -1) {
            vals.set(idx, v);
            return;
        }
        int b = bucket(k);
        int slot = alloc(k, v);
        next.set(slot, heads.get(b));
        heads.set(b, Value(slot));
        ++size;
        if (autoResize && size > static_cast<size_t>(buckets)) grow();
    }

    std::optional<Value> get(const Value& k) override {
        int idx = findNode(k);
        if (idx == -1) return std::nullopt;
        return vals.get(idx);
    }

    bool contains(const Value& k) { return findNode(k) != -1; }

    bool remove(const Value& k) override {
        int b = bucket(k);
        int prev = -1;
        int idx = heads.get(b).asInt();
        while (idx != -1) {
            ++probes;
            if (keys.get(idx) == k) {
                int nx = next.get(idx).asInt();
                if (prev == -1) heads.set(b, Value(nx));
                else next.set(prev, Value(nx));
                next.set(idx, Value(freeNode));
                freeNode = idx;
                keys.set(idx, Value());
                vals.set(idx, Value());
                --size;
                return true;
            }
            prev = idx;
            idx = next.get(idx).asInt();
        }
        return false;
    }

    size_t len() const override { return size; }
    bool empty() const { return size == 0; }
    int bucketCount() const { return buckets; }
    unsigned long long probeCount() const { return probes; }
    void resetProbes() { probes = 0; }

    void clear() {
        keys.clear();
        vals.clear();
        next.clear();
        freeNode = -1;
        size = 0;
        probes = 0;
        fillHeads(buckets);
    }

    int longestChain() const {
        int best = 0;
        for (int b = 0; b < buckets; ++b) {
            int chainLen = 0;
            int idx = heads.get(b).asInt();
            while (idx != -1) {
                ++chainLen;
                idx = next.get(idx).asInt();
            }
            if (chainLen > best) best = chainLen;
        }
        return best;
    }

    void print() const {
        for (int b = 0; b < buckets; ++b) {
            int idx = heads.get(b).asInt();
            while (idx != -1) {
                std::cout << keys.get(idx) << ':' << vals.get(idx) << ' ';
                idx = next.get(idx).asInt();
            }
        }
        std::cout << '\n';
    }

    bool serializeText(std::ostream& out) const {
        out << size << '\n';
        for (int b = 0; b < buckets; ++b) {
            int idx = heads.get(b).asInt();
            while (idx != -1) {
                if (!keys.get(idx).serializeText(out)) return false;
                if (!vals.get(idx).serializeText(out)) return false;
                idx = next.get(idx).asInt();
            }
        }
        return static_cast<bool>(out);
    }

    bool deserializeText(std::istream& in) {
        size_t count = 0;
        if (!(in >> count)) return false;
        ChainTable tmp(buckets, autoResize);
        for (size_t i = 0; i < count; ++i) {
            Value k, v;
            if (!Value::deserializeText(in, k)) return false;
            if (!Value::deserializeText(in, v)) return false;
            tmp.put(k, v);
        }
        *this = std::move(tmp);
        return true;
    }

    bool serializeBinary(std::ostream& out) const {
        writeU32(out, static_cast<uint32_t>(size));
        for (int b = 0; b < buckets; ++b) {
            int idx = heads.get(b).asInt();
            while (idx != -1) {
                if (!keys.get(idx).serializeBinary(out)) return false;
                if (!vals.get(idx).serializeBinary(out)) return false;
                idx = next.get(idx).asInt();
            }
        }
        return static_cast<bool>(out);
    }

    bool deserializeBinary(std::istream& in) {
        uint32_t count = 0;
        if (!readU32(in, count)) return false;
        ChainTable tmp(buckets, autoResize);
        for (uint32_t i = 0; i < count; ++i) {
            Value k, v;
            if (!Value::deserializeBinary(in, k)) return false;
            if (!Value::deserializeBinary(in, v)) return false;
            tmp.put(k, v);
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
