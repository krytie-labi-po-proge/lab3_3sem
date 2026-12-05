#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include "AVLTree.hpp"
#include "Array.hpp"
#include "ChainTable.hpp"
#include "CuckooTable.hpp"
#include "DoublyList.hpp"
#include "Queue.hpp"
#include "SinglyList.hpp"
#include "Stack.hpp"
#include "Value.hpp"

class Table {
public:
    std::string name;
    char type;

    Array* array;
    SinglyList* singly;
    DoublyList* doubly;
    Stack* stack;
    Queue* queue;
    AVLTree* tree;
    ChainTable* chain;
    CuckooTable* cuckoo;

    Table* next;

    Table(const std::string& n, char t)
        : name(n),
          type(t),
          array(nullptr),
          singly(nullptr),
          doubly(nullptr),
          stack(nullptr),
          queue(nullptr),
          tree(nullptr),
          chain(nullptr),
          cuckoo(nullptr),
          next(nullptr) {
        if (type == 'M') array = new Array();
        else if (type == 'F') singly = new SinglyList();
        else if (type == 'L') doubly = new DoublyList();
        else if (type == 'S') stack = new Stack();
        else if (type == 'Q') queue = new Queue();
        else if (type == 'T') tree = new AVLTree();
        else if (type == 'H') chain = new ChainTable();
        else if (type == 'C') cuckoo = new CuckooTable();
    }

    Table(const Table&) = delete;
    Table& operator=(const Table&) = delete;

    ~Table() {
        delete array;
        delete singly;
        delete doubly;
        delete stack;
        delete queue;
        delete tree;
        delete chain;
        delete cuckoo;
    }
};

class Storage {
private:
    Table* tables;

public:
    Storage() : tables(nullptr) {}
    Storage(const Storage&) = delete;
    Storage& operator=(const Storage&) = delete;

    ~Storage() {
        while (tables) {
            Table* t = tables;
            tables = tables->next;
            delete t;
        }
    }

    Table* findTable(const std::string& name) const {
        Table* current = tables;
        while (current) {
            if (current->name == name) return current;
            current = current->next;
        }
        return nullptr;
    }

    Table* createTable(const std::string& name, char type) {
        Table* table = new Table(name, type);
        table->next = tables;
        tables = table;
        return table;
    }

    Table* getTable(const std::string& name, char type) {
        Table* table = findTable(name);
        if (!table) return createTable(name, type);
        return table->type == type ? table : nullptr;
    }

    Table* findTyped(const std::string& name, char type) const {
        Table* table = findTable(name);
        return (table && table->type == type) ? table : nullptr;
    }
};

struct Command {
    const char* name;
    int args;
};

const Command COMMANDS[] = {
    {"MPUSH", 2}, {"MINSERT", 3}, {"MGET", 2}, {"MSET", 3}, {"MDEL", 2}, {"MLEN", 1},
    {"FPUSH", 2}, {"FPUSHFRONT", 2}, {"FBEFORE", 3}, {"FAFTER", 3},
    {"FPOP", 1}, {"FPOPBACK", 1}, {"FDEL", 2}, {"FDELBEFORE", 2}, {"FDELAFTER", 2},
    {"FFIND", 2}, {"FGET", 2}, {"FLEN", 1},
    {"LPUSH", 2}, {"LPUSHFRONT", 2}, {"LBEFORE", 3}, {"LAFTER", 3},
    {"LPOP", 1}, {"LPOPBACK", 1}, {"LDEL", 2}, {"LDELBEFORE", 2}, {"LDELAFTER", 2},
    {"LFIND", 2}, {"LGET", 2}, {"LLEN", 1}, {"LPRINTREV", 1},
    {"SPUSH", 2}, {"SPOP", 1}, {"STOP", 1}, {"SLEN", 1},
    {"QPUSH", 2}, {"QPOP", 1}, {"QFRONT", 1}, {"QLEN", 1},
    {"TINSERT", 2}, {"TDEL", 2}, {"ISMEMBER", 2}, {"TGET", 2}, {"TPRINT", 1},
    {"HPUT", 3}, {"HGET", 2}, {"HDEL", 2}, {"HLEN", 1},
    {"CPUT", 3}, {"CGET", 2}, {"CDEL", 2}, {"CLEN", 1},
    {"SAVETEXT", 2}, {"LOADTEXT", 3}, {"SAVEBIN", 2}, {"LOADBIN", 3},
    {"PRINT", 1}
};

int arity(const std::string& command) {
    for (const Command& c : COMMANDS)
        if (command == c.name) return c.args;
    return -1;
}

bool fail(bool loading, const std::string& message) {
    if (!loading) std::cerr << "ERROR: " << message << '\n';
    return false;
}

bool parseIndex(const std::string& s, int limit, int& index) {
    return Value::toInt(s, index) && index >= 0 && index < limit;
}

bool execute(Storage& storage, const std::string& query, bool loading) {
    std::stringstream ss(query);
    std::string command, name, a1, a2, extra;
    ss >> command >> name >> a1 >> a2 >> extra;

    if (command.empty()) return false;

    int argc = 0;
    if (!name.empty()) ++argc;
    if (!a1.empty()) ++argc;
    if (!a2.empty()) ++argc;
    if (!extra.empty()) ++argc;

    int need = arity(command);
    if (need < 0) return fail(loading, "unknown command " + command);
    if (argc != need) return fail(loading, "wrong number of arguments for " + command);

    int index = 0;
    int ivalue = 0;
    Table* t = nullptr;

    if (command == "MPUSH") {
        t = storage.getTable(name, 'M');
        if (!t) return fail(loading, name + " is not an array");
        t->array->pushBack(Value::parse(a1));
        return true;
    }
    if (command == "MINSERT") {
        t = storage.getTable(name, 'M');
        if (!t) return fail(loading, name + " is not an array");
        if (!parseIndex(a1, t->array->length() + 1, index)) return fail(loading, "index out of range");
        t->array->insert(index, Value::parse(a2));
        return true;
    }
    if (command == "MGET") {
        t = storage.findTyped(name, 'M');
        if (!t) return fail(loading, "no array " + name);
        if (!parseIndex(a1, t->array->length(), index)) return fail(loading, "index out of range");
        std::cout << t->array->get(index) << '\n';
        return false;
    }
    if (command == "MSET") {
        t = storage.findTyped(name, 'M');
        if (!t) return fail(loading, "no array " + name);
        if (!parseIndex(a1, t->array->length(), index)) return fail(loading, "index out of range");
        t->array->set(index, Value::parse(a2));
        return true;
    }
    if (command == "MDEL") {
        t = storage.findTyped(name, 'M');
        if (!t) return fail(loading, "no array " + name);
        if (!parseIndex(a1, t->array->length(), index)) return fail(loading, "index out of range");
        t->array->remove(index);
        return true;
    }
    if (command == "MLEN") {
        t = storage.findTyped(name, 'M');
        if (!t) return fail(loading, "no array " + name);
        std::cout << t->array->length() << '\n';
        return false;
    }

    if (command == "FPUSH") {
        t = storage.getTable(name, 'F');
        if (!t) return fail(loading, name + " is not a singly list");
        t->singly->pushBack(Value::parse(a1));
        return true;
    }
    if (command == "FPUSHFRONT") {
        t = storage.getTable(name, 'F');
        if (!t) return fail(loading, name + " is not a singly list");
        t->singly->pushFront(Value::parse(a1));
        return true;
    }
    if (command == "FBEFORE") {
        t = storage.findTyped(name, 'F');
        if (!t) return fail(loading, "no singly list " + name);
        t->singly->insertBefore(Value::parse(a1), Value::parse(a2));
        return true;
    }
    if (command == "FAFTER") {
        t = storage.findTyped(name, 'F');
        if (!t) return fail(loading, "no singly list " + name);
        t->singly->insertAfter(Value::parse(a1), Value::parse(a2));
        return true;
    }
    if (command == "FPOP") {
        t = storage.findTyped(name, 'F');
        if (!t) return fail(loading, "no singly list " + name);
        if (t->singly->length() == 0) return fail(loading, "list is empty");
        Value v = t->singly->popFront();
        if (!loading) std::cout << v << '\n';
        return true;
    }
    if (command == "FPOPBACK") {
        t = storage.findTyped(name, 'F');
        if (!t) return fail(loading, "no singly list " + name);
        if (t->singly->length() == 0) return fail(loading, "list is empty");
        Value v = t->singly->popBack();
        if (!loading) std::cout << v << '\n';
        return true;
    }
    if (command == "FDEL") {
        t = storage.findTyped(name, 'F');
        if (!t) return fail(loading, "no singly list " + name);
        t->singly->remove(Value::parse(a1));
        return true;
    }
    if (command == "FDELBEFORE") {
        t = storage.findTyped(name, 'F');
        if (!t) return fail(loading, "no singly list " + name);
        t->singly->removeBefore(Value::parse(a1));
        return true;
    }
    if (command == "FDELAFTER") {
        t = storage.findTyped(name, 'F');
        if (!t) return fail(loading, "no singly list " + name);
        t->singly->removeAfter(Value::parse(a1));
        return true;
    }
    if (command == "FFIND") {
        t = storage.findTyped(name, 'F');
        if (!t) return fail(loading, "no singly list " + name);
        std::cout << (t->singly->find(Value::parse(a1)) ? "TRUE" : "FALSE") << '\n';
        return false;
    }
    if (command == "FGET") {
        t = storage.findTyped(name, 'F');
        if (!t) return fail(loading, "no singly list " + name);
        if (!parseIndex(a1, t->singly->length(), index)) return fail(loading, "index out of range");
        std::cout << t->singly->get(index) << '\n';
        return false;
    }
    if (command == "FLEN") {
        t = storage.findTyped(name, 'F');
        if (!t) return fail(loading, "no singly list " + name);
        std::cout << t->singly->length() << '\n';
        return false;
    }

    if (command == "LPUSH") {
        t = storage.getTable(name, 'L');
        if (!t) return fail(loading, name + " is not a doubly list");
        t->doubly->pushBack(Value::parse(a1));
        return true;
    }
    if (command == "LPUSHFRONT") {
        t = storage.getTable(name, 'L');
        if (!t) return fail(loading, name + " is not a doubly list");
        t->doubly->pushFront(Value::parse(a1));
        return true;
    }
    if (command == "LBEFORE") {
        t = storage.findTyped(name, 'L');
        if (!t) return fail(loading, "no doubly list " + name);
        t->doubly->insertBefore(Value::parse(a1), Value::parse(a2));
        return true;
    }
    if (command == "LAFTER") {
        t = storage.findTyped(name, 'L');
        if (!t) return fail(loading, "no doubly list " + name);
        t->doubly->insertAfter(Value::parse(a1), Value::parse(a2));
        return true;
    }
    if (command == "LPOP") {
        t = storage.findTyped(name, 'L');
        if (!t) return fail(loading, "no doubly list " + name);
        if (t->doubly->length() == 0) return fail(loading, "list is empty");
        Value v = t->doubly->popFront();
        if (!loading) std::cout << v << '\n';
        return true;
    }
    if (command == "LPOPBACK") {
        t = storage.findTyped(name, 'L');
        if (!t) return fail(loading, "no doubly list " + name);
        if (t->doubly->length() == 0) return fail(loading, "list is empty");
        Value v = t->doubly->popBack();
        if (!loading) std::cout << v << '\n';
        return true;
    }
    if (command == "LDEL") {
        t = storage.findTyped(name, 'L');
        if (!t) return fail(loading, "no doubly list " + name);
        t->doubly->remove(Value::parse(a1));
        return true;
    }
    if (command == "LDELBEFORE") {
        t = storage.findTyped(name, 'L');
        if (!t) return fail(loading, "no doubly list " + name);
        t->doubly->removeBefore(Value::parse(a1));
        return true;
    }
    if (command == "LDELAFTER") {
        t = storage.findTyped(name, 'L');
        if (!t) return fail(loading, "no doubly list " + name);
        t->doubly->removeAfter(Value::parse(a1));
        return true;
    }
    if (command == "LFIND") {
        t = storage.findTyped(name, 'L');
        if (!t) return fail(loading, "no doubly list " + name);
        std::cout << (t->doubly->find(Value::parse(a1)) ? "TRUE" : "FALSE") << '\n';
        return false;
    }
    if (command == "LGET") {
        t = storage.findTyped(name, 'L');
        if (!t) return fail(loading, "no doubly list " + name);
        if (!parseIndex(a1, t->doubly->length(), index)) return fail(loading, "index out of range");
        std::cout << t->doubly->get(index) << '\n';
        return false;
    }
    if (command == "LLEN") {
        t = storage.findTyped(name, 'L');
        if (!t) return fail(loading, "no doubly list " + name);
        std::cout << t->doubly->length() << '\n';
        return false;
    }
    if (command == "LPRINTREV") {
        t = storage.findTyped(name, 'L');
        if (!t) return fail(loading, "no doubly list " + name);
        t->doubly->printReverse();
        return false;
    }

    if (command == "SPUSH") {
        t = storage.getTable(name, 'S');
        if (!t) return fail(loading, name + " is not a stack");
        t->stack->push(Value::parse(a1));
        return true;
    }
    if (command == "SPOP") {
        t = storage.findTyped(name, 'S');
        if (!t) return fail(loading, "no stack " + name);
        if (t->stack->length() == 0) return fail(loading, "stack is empty");
        Value v = t->stack->pop();
        if (!loading) std::cout << v << '\n';
        return true;
    }
    if (command == "STOP") {
        t = storage.findTyped(name, 'S');
        if (!t) return fail(loading, "no stack " + name);
        if (t->stack->length() == 0) return fail(loading, "stack is empty");
        std::cout << t->stack->top() << '\n';
        return false;
    }
    if (command == "SLEN") {
        t = storage.findTyped(name, 'S');
        if (!t) return fail(loading, "no stack " + name);
        std::cout << t->stack->length() << '\n';
        return false;
    }

    if (command == "QPUSH") {
        t = storage.getTable(name, 'Q');
        if (!t) return fail(loading, name + " is not a queue");
        t->queue->push(Value::parse(a1));
        return true;
    }
    if (command == "QPOP") {
        t = storage.findTyped(name, 'Q');
        if (!t) return fail(loading, "no queue " + name);
        if (t->queue->length() == 0) return fail(loading, "queue is empty");
        Value v = t->queue->pop();
        if (!loading) std::cout << v << '\n';
        return true;
    }
    if (command == "QFRONT") {
        t = storage.findTyped(name, 'Q');
        if (!t) return fail(loading, "no queue " + name);
        if (t->queue->length() == 0) return fail(loading, "queue is empty");
        std::cout << t->queue->front() << '\n';
        return false;
    }
    if (command == "QLEN") {
        t = storage.findTyped(name, 'Q');
        if (!t) return fail(loading, "no queue " + name);
        std::cout << t->queue->length() << '\n';
        return false;
    }

    if (command == "TINSERT") {
        if (!Value::toInt(a1, ivalue)) return fail(loading, "tree stores integers only");
        t = storage.getTable(name, 'T');
        if (!t) return fail(loading, name + " is not a tree");
        t->tree->insert(ivalue);
        return true;
    }
    if (command == "TDEL") {
        if (!Value::toInt(a1, ivalue)) return fail(loading, "tree stores integers only");
        t = storage.findTyped(name, 'T');
        if (!t) return fail(loading, "no tree " + name);
        t->tree->remove(ivalue);
        return true;
    }
    if (command == "ISMEMBER") {
        if (!Value::toInt(a1, ivalue)) return fail(loading, "tree stores integers only");
        t = storage.findTyped(name, 'T');
        if (!t) return fail(loading, "no tree " + name);
        std::cout << (t->tree->find(ivalue) ? "TRUE" : "FALSE") << '\n';
        return false;
    }
    if (command == "TGET") {
        t = storage.findTyped(name, 'T');
        if (!t) return fail(loading, "no tree " + name);
        if (!parseIndex(a1, t->tree->length(), index)) return fail(loading, "index out of range");
        std::cout << t->tree->get(index) << '\n';
        return false;
    }
    if (command == "TPRINT") {
        t = storage.findTyped(name, 'T');
        if (!t) return fail(loading, "no tree " + name);
        t->tree->printTree();
        return false;
    }

    if (command == "HPUT") {
        t = storage.getTable(name, 'H');
        if (!t) return fail(loading, name + " is not a chain hash table");
        t->chain->put(Value::parse(a1), Value::parse(a2));
        return true;
    }
    if (command == "HGET") {
        t = storage.findTyped(name, 'H');
        if (!t) return fail(loading, "no chain hash table " + name);
        auto res = t->chain->get(Value::parse(a1));
        if (res) std::cout << *res << '\n';
        else std::cout << "NOT_FOUND\n";
        return false;
    }
    if (command == "HDEL") {
        t = storage.findTyped(name, 'H');
        if (!t) return fail(loading, "no chain hash table " + name);
        t->chain->remove(Value::parse(a1));
        return true;
    }
    if (command == "HLEN") {
        t = storage.findTyped(name, 'H');
        if (!t) return fail(loading, "no chain hash table " + name);
        std::cout << t->chain->len() << '\n';
        return false;
    }

    if (command == "CPUT") {
        t = storage.getTable(name, 'C');
        if (!t) return fail(loading, name + " is not a cuckoo hash table");
        t->cuckoo->put(Value::parse(a1), Value::parse(a2));
        return true;
    }
    if (command == "CGET") {
        t = storage.findTyped(name, 'C');
        if (!t) return fail(loading, "no cuckoo hash table " + name);
        auto res = t->cuckoo->get(Value::parse(a1));
        if (res) std::cout << *res << '\n';
        else std::cout << "NOT_FOUND\n";
        return false;
    }
    if (command == "CDEL") {
        t = storage.findTyped(name, 'C');
        if (!t) return fail(loading, "no cuckoo hash table " + name);
        t->cuckoo->remove(Value::parse(a1));
        return true;
    }
    if (command == "CLEN") {
        t = storage.findTyped(name, 'C');
        if (!t) return fail(loading, "no cuckoo hash table " + name);
        std::cout << t->cuckoo->len() << '\n';
        return false;
    }

    if (command == "SAVETEXT" || command == "SAVEBIN") {
        t = storage.findTable(name);
        if (!t) return fail(loading, "no structure " + name);
        bool binary = (command == "SAVEBIN");
        bool ok = false;
        if (t->array) ok = binary ? t->array->saveBinary(a1) : t->array->saveText(a1);
        else if (t->singly) ok = binary ? t->singly->saveBinary(a1) : t->singly->saveText(a1);
        else if (t->doubly) ok = binary ? t->doubly->saveBinary(a1) : t->doubly->saveText(a1);
        else if (t->stack) ok = binary ? t->stack->saveBinary(a1) : t->stack->saveText(a1);
        else if (t->queue) ok = binary ? t->queue->saveBinary(a1) : t->queue->saveText(a1);
        else if (t->tree) ok = binary ? t->tree->saveBinary(a1) : t->tree->saveText(a1);
        else if (t->chain) ok = binary ? t->chain->saveBinary(a1) : t->chain->saveText(a1);
        else if (t->cuckoo) ok = binary ? t->cuckoo->saveBinary(a1) : t->cuckoo->saveText(a1);
        if (!ok) return fail(loading, "failed to save " + a1);
        return false;
    }

    if (command == "LOADTEXT" || command == "LOADBIN") {
        if (a1.size() != 1) return fail(loading, "invalid type code");
        char typeCode = a1[0];
        t = storage.getTable(name, typeCode);
        if (!t) return fail(loading, "type mismatch for " + name);
        bool binary = (command == "LOADBIN");
        bool ok = false;
        if (t->array) ok = binary ? t->array->loadBinary(a2) : t->array->loadText(a2);
        else if (t->singly) ok = binary ? t->singly->loadBinary(a2) : t->singly->loadText(a2);
        else if (t->doubly) ok = binary ? t->doubly->loadBinary(a2) : t->doubly->loadText(a2);
        else if (t->stack) ok = binary ? t->stack->loadBinary(a2) : t->stack->loadText(a2);
        else if (t->queue) ok = binary ? t->queue->loadBinary(a2) : t->queue->loadText(a2);
        else if (t->tree) ok = binary ? t->tree->loadBinary(a2) : t->tree->loadText(a2);
        else if (t->chain) ok = binary ? t->chain->loadBinary(a2) : t->chain->loadText(a2);
        else if (t->cuckoo) ok = binary ? t->cuckoo->loadBinary(a2) : t->cuckoo->loadText(a2);
        if (!ok) return fail(loading, "failed to load " + a2);
        return true;
    }

    if (command == "PRINT") {
        t = storage.findTable(name);
        if (!t) return fail(loading, "no structure " + name);
        if (t->array) t->array->print();
        else if (t->singly) t->singly->print();
        else if (t->doubly) t->doubly->print();
        else if (t->stack) t->stack->print();
        else if (t->queue) t->queue->print();
        else if (t->tree) t->tree->print();
        else if (t->chain) t->chain->print();
        else if (t->cuckoo) t->cuckoo->print();
        return false;
    }

    return false;
}

void loadFile(Storage& storage, const std::string& filename) {
    std::ifstream file(filename);
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty()) execute(storage, line, true);
    }
}

void appendQuery(const std::string& filename, const std::string& query) {
    std::ofstream file(filename, std::ios::app);
    file << query << '\n';
}

int main(int argc, char** argv) {
    std::string filename = "file.data";
    std::string query;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--file" && i + 1 < argc) filename = argv[++i];
        else if (arg == "--query" && i + 1 < argc) query = argv[++i];
    }

    Storage storage;
    loadFile(storage, filename);

    if (!query.empty()) {
        bool changed = execute(storage, query, false);
        if (changed) appendQuery(filename, query);
    }

    return 0;
}
