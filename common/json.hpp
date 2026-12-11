// Lector JSON mínimo (sin dependencias externas).
#pragma once
#include <cctype>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

struct Json {
    double num = 0;
    std::vector<Json> arr;
    std::map<std::string, Json> obj;
    bool has(const std::string& k) const { return obj.count(k) > 0; }
    const Json& at(const std::string& k) const {
        auto it = obj.find(k);
        if (it == obj.end()) throw std::runtime_error("JSON: falta la clave " + k);
        return it->second;
    }
};

class JsonParser {
    const std::string& s;
    size_t p = 0;
    char peek() {
        while (p < s.size() && std::isspace(static_cast<unsigned char>(s[p]))) ++p;
        if (p >= s.size()) throw std::runtime_error("JSON: fin inesperado");
        return s[p];
    }
    void expect(char c) {
        if (peek() != c) throw std::runtime_error(std::string("JSON: se esperaba ") + c);
        ++p;
    }
    std::string text() {
        expect('"');
        std::string out;
        while (p < s.size() && s[p] != '"') out += s[p++];
        expect('"');
        return out;
    }
public:
    explicit JsonParser(const std::string& src) : s(src) {}
    Json parse() {
        Json j;
        const char c = peek();
        if (c == '{') {
            ++p;
            while (peek() != '}') {
                std::string k = text();
                expect(':');
                j.obj[k] = parse();
                if (peek() == ',') ++p;
            }
            ++p;
        } else if (c == '[') {
            ++p;
            while (peek() != ']') {
                j.arr.push_back(parse());
                if (peek() == ',') ++p;
            }
            ++p;
        } else {
            size_t used = 0;
            j.num = std::stod(s.substr(p, 40), &used);
            p += used;
        }
        return j;
    }
};
