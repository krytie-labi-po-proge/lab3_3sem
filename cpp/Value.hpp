#pragma once
#include <cstdint>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <variant>

class Value {
private:
    std::variant<int, std::string, char> v;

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
    Value() : v(0) {}
    Value(int x) : v(x) {}
    Value(const std::string& x) : v(x) {}
    Value(const char* x) : v(std::string(x ? x : "")) {}
    Value(char x) : v(x) {}

    bool operator==(const Value& o) const { return v == o.v; }
    bool operator!=(const Value& o) const { return !(*this == o); }

    friend std::ostream& operator<<(std::ostream& os, const Value& val) {
        std::visit([&os](const auto& x) { os << x; }, val.v);
        return os;
    }

    int kind() const { return static_cast<int>(v.index()); }
    int asInt() const { const int* p = std::get_if<int>(&v); return p ? *p : 0; }
    char asChar() const { const char* p = std::get_if<char>(&v); return p ? *p : '\0'; }
    const std::string& asStr() const {
        static const std::string empty;
        const std::string* p = std::get_if<std::string>(&v);
        return p ? *p : empty;
    }
    std::string toString() const { std::ostringstream o; o << *this; return o.str(); }

    static bool toInt(const std::string& s, int& out) {
        if (s.empty()) return false;
        try {
            size_t pos = 0;
            int x = std::stoi(s, &pos);
            if (pos != s.size()) return false;
            out = x;
            return true;
        } catch (...) {
            return false;
        }
    }

    static Value parse(const std::string& token) {
        int x = 0;
        if (token.size() >= 2 && token[1] == ':') {
            std::string rest = token.substr(2);
            switch (token[0]) {
                case 'i':
                    if (toInt(rest, x)) return Value(x);
                    break;
                case 's':
                    return Value(rest);
                case 'c':
                    if (rest.size() == 1) return Value(rest[0]);
                    break;
                default:
                    break;
            }
        }
        if (toInt(token, x)) return Value(x);
        if (token.size() == 1) return Value(token[0]);
        return Value(token);
    }

    bool serializeText(std::ostream& out) const {
        if (kind() == 0) {
            out << "I " << asInt() << '\n';
        } else if (kind() == 1) {
            const std::string& s = asStr();
            out << "S " << s.size() << ' ';
            out.write(s.data(), static_cast<std::streamsize>(s.size()));
            out << '\n';
        } else {
            out << "C " << static_cast<unsigned int>(static_cast<unsigned char>(asChar())) << '\n';
        }
        return static_cast<bool>(out);
    }

    static bool deserializeText(std::istream& in, Value& outVal) {
        char tag = '\0';
        if (!(in >> tag)) return false;
        if (tag == 'I') {
            int x = 0;
            if (!(in >> x)) return false;
            outVal = Value(x);
            return true;
        }
        if (tag == 'C') {
            unsigned int code = 0;
            if (!(in >> code) || code > 255U) return false;
            outVal = Value(static_cast<char>(static_cast<unsigned char>(code)));
            return true;
        }
        if (tag == 'S') {
            size_t len = 0;
            if (!(in >> len)) return false;
            char sep = '\0';
            if (!in.get(sep) || sep != ' ') return false;
            std::string s(len, '\0');
            if (len > 0 && !in.read(&s[0], static_cast<std::streamsize>(len))) return false;
            outVal = Value(s);
            return true;
        }
        return false;
    }

    bool serializeBinary(std::ostream& out) const {
        unsigned char tag = static_cast<unsigned char>(kind());
        out.write(reinterpret_cast<const char*>(&tag), 1);
        if (tag == 0) {
            writeU32(out, static_cast<uint32_t>(asInt()));
        } else if (tag == 1) {
            const std::string& s = asStr();
            if (s.size() > std::numeric_limits<uint32_t>::max()) return false;
            writeU32(out, static_cast<uint32_t>(s.size()));
            if (!s.empty()) {
                out.write(s.data(), static_cast<std::streamsize>(s.size()));
            }
        } else {
            writeU32(out, static_cast<uint32_t>(static_cast<unsigned char>(asChar())));
        }
        return static_cast<bool>(out);
    }

    static bool deserializeBinary(std::istream& in, Value& outVal) {
        unsigned char tag = 0;
        if (!in.read(reinterpret_cast<char*>(&tag), 1)) return false;
        if (tag == 0) {
            uint32_t raw = 0;
            if (!readU32(in, raw)) return false;
            outVal = Value(static_cast<int>(static_cast<int32_t>(raw)));
            return true;
        }
        if (tag == 1) {
            uint32_t len = 0;
            if (!readU32(in, len)) return false;
            std::string s(len, '\0');
            if (len > 0 && !in.read(&s[0], static_cast<std::streamsize>(len))) return false;
            outVal = Value(s);
            return true;
        }
        if (tag == 2) {
            uint32_t code = 0;
            if (!readU32(in, code) || code > 255U) return false;
            outVal = Value(static_cast<char>(static_cast<unsigned char>(code)));
            return true;
        }
        return false;
    }
};
