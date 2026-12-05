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

class CuckooTable : public HashMapLike {
private:
    static const int MAX_KICKS = 128;
    Array k1, v1, k2, v2;
    int m;
    Value emptyKey;
    uint64_t seed1, seed2;
    size_t size;
    unsigned long long probes;
    unsigned long long kicks;
    unsigned rehashes;

    static void fill(Array& a, int n, const Value& x) {
        a.clear();
        for (int i = 0; i < n; ++i) a.pushBack(x);
    }

    int h1(const Value& k) const {
        return static_cast<int>(hashSeeded(k, seed1) % static_cast<uint64_t>(m));
    }

    int h2(const Value& k) const {
        return static_cast<int>(hashSeeded(k, seed2) % static_cast<uint64_t>(m));
    }

    void reset() {
        fill(k1, m, emptyKey);
        fill(k2, m, emptyKey);
        fill(v1, m, Value());
        fill(v2, m, Value());
        size = 0;
    }

    void rebuild(const Value& pk, const Value& pv) {
        Array ks(16), vs(16);
        for (int i = 0; i < m; ++i) {
            Value a = k1.get(i);
            if (a != emptyKey) { ks.pushBack(a); vs.pushBack(v1.get(i)); }
            Value b = k2.get(i);
            if (b != emptyKey) { ks.pushBack(b); vs.pushBack(v2.get(i)); }
        }
        ks.pushBack(pk);
        vs.pushBack(pv);
        size_t total = static_cast<size_t>(ks.length());
        while (total * 5 > static_cast<size_t>(m) * 4) m *= 2;
        int attempt = 0;
        while (true) {
            ++attempt;
            ++rehashes;
            if (attempt % 3 == 0) m *= 2;
            seed1 = mix(seed1 + 0x9E3779B97F4A7C15ULL);
            seed2 = mix(seed2 + 0xD1B54A32D192ED03ULL);
            reset();
            bool ok = true;
            for (int i = 0; i < ks.length(); ++i) {
                if (!tryInsert(ks.get(i), vs.get(i))) { ok = false; break; }
            }
            if (ok) return;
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
    explicit CuckooTable(int m_ = 16,
                         uint64_t s1 = 0x9E3779B97F4A7C15ULL,
                         uint64_t s2 = 0xC2B2AE3D27D4EB4FULL)
        : k1(m_ < 4 ? 4 : m_),
          v1(m_ < 4 ? 4 : m_),
          k2(m_ < 4 ? 4 : m_),
          v2(m_ < 4 ? 4 : m_),
          m(m_ < 4 ? 4 : m_),
          emptyKey(std::string("\0empty", 6)),
          seed1(s1),
          seed2(s2),
          size(0),
          probes(0),
          kicks(0),
          rehashes(0) {
        reset();
    }

    CuckooTable(const CuckooTable&) = default;
    CuckooTable& operator=(const CuckooTable&) = default;
    CuckooTable(CuckooTable&&) noexcept = default;
    CuckooTable& operator=(CuckooTable&&) noexcept = default;
    ~CuckooTable() override = default;

    std::optional<Value> get(const Value& k) override {
        int i = h1(k);
        ++probes;
        if (k1.get(i) == k) return v1.get(i);
        int j = h2(k);
        ++probes;
        if (k2.get(j) == k) return v2.get(j);
        return std::nullopt;
    }

    bool contains(const Value& k) { return get(k).has_value(); }

    bool tryInsert(Value k, Value v, Value* pk = nullptr, Value* pv = nullptr) {
        int i = h1(k);
        if (k1.get(i) == k) { v1.set(i, v); return true; }
        int j = h2(k);
        if (k2.get(j) == k) { v2.set(j, v); return true; }
        bool first = true;
        for (int step = 0; step < MAX_KICKS; ++step) {
            if (first) {
                int p = h1(k);
                Value oldK = k1.get(p);
                Value oldV = v1.get(p);
                k1.set(p, k);
                v1.set(p, v);
                if (oldK == emptyKey) { ++size; return true; }
                k = oldK;
                v = oldV;
            } else {
                int p = h2(k);
                Value oldK = k2.get(p);
                Value oldV = v2.get(p);
                k2.set(p, k);
                v2.set(p, v);
                if (oldK == emptyKey) { ++size; return true; }
                k = oldK;
                v = oldV;
            }
            ++kicks;
            first = !first;
        }
        if (pk) *pk = k;
        if (pv) *pv = v;
        return false;
    }

    void put(const Value& k, const Value& v) override {
        Value pk, pv;
        if (!tryInsert(k, v, &pk, &pv)) rebuild(pk, pv);
    }

    bool remove(const Value& k) override {
        int i = h1(k);
        if (k1.get(i) == k) {
            k1.set(i, emptyKey);
            v1.set(i, Value());
            --size;
            return true;
        }
        int j = h2(k);
        if (k2.get(j) == k) {
            k2.set(j, emptyKey);
            v2.set(j, Value());
            --size;
            return true;
        }
        return false;
    }

    size_t len() const override { return size; }
    bool empty() const { return size == 0; }
    size_t capacity() const { return 2 * static_cast<size_t>(m); }
    unsigned long long probeCount() const { return probes; }
    void resetProbes() { probes = 0; }
    unsigned long long kickCount() const { return kicks; }
    unsigned rehashCount() const { return rehashes; }

    void clear() {
        reset();
        probes = 0;
        kicks = 0;
        rehashes = 0;
    }

    void print() const {
        for (int i = 0; i < m; ++i) {
            Value a = k1.get(i);
            if (a != emptyKey) std::cout << a << ':' << v1.get(i) << ' ';
            Value b = k2.get(i);
            if (b != emptyKey) std::cout << b << ':' << v2.get(i) << ' ';
        }
        std::cout << '\n';
    }

    bool serializeText(std::ostream& out) const {
        out << size << '\n';
        for (int i = 0; i < m; ++i) {
            Value a = k1.get(i);
            if (a != emptyKey) {
                if (!a.serializeText(out)) return false;
                if (!v1.get(i).serializeText(out)) return false;
            }
            Value b = k2.get(i);
            if (b != emptyKey) {
                if (!b.serializeText(out)) return false;
                if (!v2.get(i).serializeText(out)) return false;
            }
        }
        return static_cast<bool>(out);
    }

    bool deserializeText(std::istream& in) {
        size_t count = 0;
        if (!(in >> count)) return false;
        CuckooTable tmp(m, seed1, seed2);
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
        for (int i = 0; i < m; ++i) {
            Value a = k1.get(i);
            if (a != emptyKey) {
                if (!a.serializeBinary(out)) return false;
                if (!v1.get(i).serializeBinary(out)) return false;
            }
            Value b = k2.get(i);
            if (b != emptyKey) {
                if (!b.serializeBinary(out)) return false;
                if (!v2.get(i).serializeBinary(out)) return false;
            }
        }
        return static_cast<bool>(out);
    }

    bool deserializeBinary(std::istream& in) {
        uint32_t count = 0;
        if (!readU32(in, count)) return false;
        CuckooTable tmp(m, seed1, seed2);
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
