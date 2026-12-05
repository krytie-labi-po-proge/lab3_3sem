#pragma once
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>

class AVLTree {
private:
    struct Node {
        int data;
        int height;
        Node* left;
        Node* right;

        explicit Node(int x)
            : data(x), height(1), left(nullptr), right(nullptr) {}
    };

    Node* root;
    int size;

    static int height(Node* p) { return p ? p->height : 0; }
    static int balanceFactor(Node* p) { return p ? height(p->left) - height(p->right) : 0; }

    static void updateHeight(Node* p) {
        if (!p) return;
        int l = height(p->left);
        int r = height(p->right);
        p->height = (l > r ? l : r) + 1;
    }

    static Node* rotateRight(Node* y) {
        Node* x = y->left;
        Node* T2 = x->right;
        x->right = y;
        y->left = T2;
        updateHeight(y);
        updateHeight(x);
        return x;
    }

    static Node* rotateLeft(Node* x) {
        Node* y = x->right;
        Node* T2 = y->left;
        y->left = x;
        x->right = T2;
        updateHeight(x);
        updateHeight(y);
        return y;
    }

    static Node* balance(Node* p) {
        if (!p) return p;
        updateHeight(p);
        int bf = balanceFactor(p);

        if (bf > 1 && balanceFactor(p->left) >= 0)
            return rotateRight(p);
        if (bf < -1 && balanceFactor(p->right) <= 0)
            return rotateLeft(p);
        if (bf > 1 && balanceFactor(p->left) < 0) {
            p->left = rotateLeft(p->left);
            return rotateRight(p);
        }
        if (bf < -1 && balanceFactor(p->right) > 0) {
            p->right = rotateRight(p->right);
            return rotateLeft(p);
        }
        return p;
    }

    Node* insertNode(Node* p, int x) {
        if (!p) return new Node(x);
        if (x < p->data) p->left = insertNode(p->left, x);
        else if (x > p->data) p->right = insertNode(p->right, x);
        else return p;
        return balance(p);
    }

    static Node* minimum(Node* p) {
        return p->left ? minimum(p->left) : p;
    }

    Node* removeNode(Node* p, int x) {
        if (!p) return nullptr;
        if (x < p->data) p->left = removeNode(p->left, x);
        else if (x > p->data) p->right = removeNode(p->right, x);
        else {
            if (!p->left) {
                Node* t = p->right;
                delete p;
                return t;
            }
            if (!p->right) {
                Node* t = p->left;
                delete p;
                return t;
            }
            Node* m = minimum(p->right);
            p->data = m->data;
            p->right = removeNode(p->right, m->data);
        }
        return balance(p);
    }

    int getInorder(Node* node, int& index) const {
        if (!node) return 0;
        int result = getInorder(node->left, index);
        if (index == -1) return result;
        if (index == 0) {
            index = -1;
            return node->data;
        }
        --index;
        return getInorder(node->right, index);
    }

    bool findNode(Node* p, int x) const {
        if (!p) return false;
        if (x == p->data) return true;
        if (x < p->data) return findNode(p->left, x);
        return findNode(p->right, x);
    }

    void printInorder(Node* p) const {
        if (!p) return;
        printInorder(p->left);
        std::cout << p->data << ' ';
        printInorder(p->right);
    }

    void printTreeNode(Node* p, int depth) const {
        if (!p) return;
        printTreeNode(p->right, depth + 1);
        for (int i = 0; i < depth; ++i) std::cout << "    ";
        std::cout << p->data << "(h:" << p->height << ")\n";
        printTreeNode(p->left, depth + 1);
    }

    static Node* cloneTree(Node* p) {
        if (!p) return nullptr;
        Node* n = new Node(p->data);
        n->height = p->height;
        n->left = cloneTree(p->left);
        n->right = cloneTree(p->right);
        return n;
    }

    static void destroy(Node* p) {
        if (!p) return;
        destroy(p->left);
        destroy(p->right);
        delete p;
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

    static bool serializePreorderText(Node* p, std::ostream& out) {
        if (!p) return true;
        out << p->data << '\n';
        if (!out) return false;
        return serializePreorderText(p->left, out) && serializePreorderText(p->right, out);
    }

    static bool serializePreorderBinary(Node* p, std::ostream& out) {
        if (!p) return true;
        writeU32(out, static_cast<uint32_t>(p->data));
        if (!out) return false;
        return serializePreorderBinary(p->left, out) && serializePreorderBinary(p->right, out);
    }

public:
    AVLTree() : root(nullptr), size(0) {}
    AVLTree(const AVLTree& other) : root(cloneTree(other.root)), size(other.size) {}

    AVLTree& operator=(const AVLTree& other) {
        if (this == &other) return *this;
        AVLTree tmp(other);
        *this = std::move(tmp);
        return *this;
    }

    AVLTree(AVLTree&& other) noexcept : root(other.root), size(other.size) {
        other.root = nullptr;
        other.size = 0;
    }

    AVLTree& operator=(AVLTree&& other) noexcept {
        if (this == &other) return *this;
        clear();
        root = other.root;
        size = other.size;
        other.root = nullptr;
        other.size = 0;
        return *this;
    }

    ~AVLTree() { destroy(root); }

    int get(int index) const {
        if (index < 0 || index >= size) return 0;
        return getInorder(root, index);
    }

    void insert(int x) {
        if (findNode(root, x)) return;
        root = insertNode(root, x);
        ++size;
    }

    void remove(int x) {
        if (!findNode(root, x)) return;
        root = removeNode(root, x);
        --size;
    }

    bool find(int x) const { return findNode(root, x); }
    int length() const { return size; }

    void clear() {
        destroy(root);
        root = nullptr;
        size = 0;
    }

    void print() const {
        printInorder(root);
        std::cout << '\n';
    }

    void printTree() const { printTreeNode(root, 0); }

    bool serializeText(std::ostream& out) const {
        out << size << '\n';
        if (!out) return false;
        return serializePreorderText(root, out) && static_cast<bool>(out);
    }

    bool deserializeText(std::istream& in) {
        int count = 0;
        if (!(in >> count) || count < 0) return false;
        AVLTree tmp;
        for (int i = 0; i < count; ++i) {
            int x = 0;
            if (!(in >> x)) return false;
            tmp.insert(x);
        }
        *this = std::move(tmp);
        return true;
    }

    bool serializeBinary(std::ostream& out) const {
        writeU32(out, static_cast<uint32_t>(size));
        if (!out) return false;
        return serializePreorderBinary(root, out) && static_cast<bool>(out);
    }

    bool deserializeBinary(std::istream& in) {
        uint32_t count = 0;
        if (!readU32(in, count)) return false;
        AVLTree tmp;
        for (uint32_t i = 0; i < count; ++i) {
            uint32_t raw = 0;
            if (!readU32(in, raw)) return false;
            tmp.insert(static_cast<int>(static_cast<int32_t>(raw)));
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
