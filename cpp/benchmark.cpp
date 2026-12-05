#include <chrono>
#include <cstdint>
#include <cstdio>
#include <sstream>
#include "AVLTree.hpp"
#include "Array.hpp"
#include "ChainTable.hpp"
#include "CuckooTable.hpp"
#include "DoublyList.hpp"
#include "Queue.hpp"
#include "SinglyList.hpp"
#include "Stack.hpp"
#include "Value.hpp"

namespace {

using Clock = std::chrono::steady_clock;

volatile long long sink = 0;

Value benchKey(uint64_t i) {
    return Value(static_cast<int>(static_cast<uint32_t>((i * 2654435761ULL) & 0xFFFFFFFFULL)));
}

double perOpNs(Clock::time_point start, uint64_t ops) {
    return std::chrono::duration<double, std::nano>(Clock::now() - start).count()
         / static_cast<double>(ops);
}

void benchArray() {
    const int n = 50000;
    Array a;
    auto st = Clock::now();
    for (int i = 0; i < n; ++i) a.pushBack(Value(i));
    double tPush = perOpNs(st, static_cast<uint64_t>(n));

    st = Clock::now();
    for (int i = 0; i < n; ++i) sink += a.get(i).asInt();
    double tGet = perOpNs(st, static_cast<uint64_t>(n));

    const int m = 2000;
    Array b;
    st = Clock::now();
    for (int i = 0; i < m; ++i) b.insert(0, Value(i));
    double tInsFront = perOpNs(st, static_cast<uint64_t>(m));

    std::printf("%-16s | pushBack: %7.1f ns | get: %6.1f ns | insert(0): %8.1f ns\n",
                "Array", tPush, tGet, tInsFront);
}

void benchSinglyList() {
    const int n = 50000;
    SinglyList list;
    auto st = Clock::now();
    for (int i = 0; i < n; ++i) list.pushBack(Value(i));
    double tPush = perOpNs(st, static_cast<uint64_t>(n));

    st = Clock::now();
    for (int i = 0; i < n; ++i) sink += list.popFront().asInt();
    double tPop = perOpNs(st, static_cast<uint64_t>(n));

    std::printf("%-16s | pushBack: %7.1f ns | popFront: %6.1f ns\n",
                "SinglyList", tPush, tPop);
}

void benchDoublyList() {
    const int n = 50000;
    DoublyList list;
    auto st = Clock::now();
    for (int i = 0; i < n; ++i) list.pushBack(Value(i));
    double tPush = perOpNs(st, static_cast<uint64_t>(n));

    st = Clock::now();
    for (int i = 0; i < n; ++i) sink += list.popBack().asInt();
    double tPop = perOpNs(st, static_cast<uint64_t>(n));

    std::printf("%-16s | pushBack: %7.1f ns | popBack: %6.1f ns\n",
                "DoublyList", tPush, tPop);
}

void benchStack() {
    const int n = 50000;
    Stack s;
    auto st = Clock::now();
    for (int i = 0; i < n; ++i) s.push(Value(i));
    double tPush = perOpNs(st, static_cast<uint64_t>(n));

    st = Clock::now();
    for (int i = 0; i < n; ++i) sink += s.pop().asInt();
    double tPop = perOpNs(st, static_cast<uint64_t>(n));

    std::printf("%-16s | push:     %7.1f ns | pop:     %6.1f ns\n",
                "Stack", tPush, tPop);
}

void benchQueue() {
    const int n = 50000;
    Queue q;
    auto st = Clock::now();
    for (int i = 0; i < n; ++i) q.push(Value(i));
    double tPush = perOpNs(st, static_cast<uint64_t>(n));

    st = Clock::now();
    for (int i = 0; i < n; ++i) sink += q.pop().asInt();
    double tPop = perOpNs(st, static_cast<uint64_t>(n));

    std::printf("%-16s | push:     %7.1f ns | pop:     %6.1f ns\n",
                "Queue", tPush, tPop);
}

void benchAVLTree() {
    const int n = 50000;
    AVLTree tree;
    auto st = Clock::now();
    for (int i = 0; i < n; ++i) tree.insert(benchKey(static_cast<uint64_t>(i)).asInt());
    double tIns = perOpNs(st, static_cast<uint64_t>(n));

    st = Clock::now();
    for (int i = 0; i < n; ++i) sink += tree.find(benchKey(static_cast<uint64_t>(i)).asInt()) ? 1 : 0;
    double tFind = perOpNs(st, static_cast<uint64_t>(n));

    st = Clock::now();
    for (int i = 0; i < n; ++i) tree.remove(benchKey(static_cast<uint64_t>(i)).asInt());
    double tRem = perOpNs(st, static_cast<uint64_t>(n));

    std::printf("%-16s | insert:   %7.1f ns | find:    %6.1f ns | remove:    %8.1f ns\n",
                "AVLTree", tIns, tFind, tRem);
}

void benchHashTables() {
    const uint64_t n = 32768;

    ChainTable chain(65536, false);
    auto st = Clock::now();
    for (uint64_t i = 0; i < n; ++i) chain.put(benchKey(i), Value(static_cast<int>(i)));
    double cIns = perOpNs(st, n);

    chain.resetProbes();
    st = Clock::now();
    for (uint64_t i = 0; i < n; ++i) sink += chain.get(benchKey(i)).has_value() ? 1 : 0;
    double cHit = perOpNs(st, n);
    double cProbesHit = static_cast<double>(chain.probeCount()) / static_cast<double>(n);

    chain.resetProbes();
    st = Clock::now();
    for (uint64_t i = n; i < 2 * n; ++i) sink += chain.get(benchKey(i)).has_value() ? 1 : 0;
    double cMiss = perOpNs(st, n);
    double cProbesMiss = static_cast<double>(chain.probeCount()) / static_cast<double>(n);

    std::printf("%-16s | put:      %7.1f ns | hit:     %6.1f ns (%.2f pr) | miss: %6.1f ns (%.2f pr)\n",
                "ChainTable", cIns, cHit, cProbesHit, cMiss, cProbesMiss);

    const uint64_t cn = 20000;
    CuckooTable cuckoo(32768);
    st = Clock::now();
    for (uint64_t i = 0; i < cn; ++i) cuckoo.put(benchKey(i), Value(static_cast<int>(i)));
    double kIns = perOpNs(st, cn);

    cuckoo.resetProbes();
    st = Clock::now();
    for (uint64_t i = 0; i < cn; ++i) sink += cuckoo.get(benchKey(i)).has_value() ? 1 : 0;
    double kHit = perOpNs(st, cn);
    double kProbesHit = static_cast<double>(cuckoo.probeCount()) / static_cast<double>(cn);

    cuckoo.resetProbes();
    st = Clock::now();
    for (uint64_t i = cn; i < 2 * cn; ++i) sink += cuckoo.get(benchKey(i)).has_value() ? 1 : 0;
    double kMiss = perOpNs(st, cn);
    double kProbesMiss = static_cast<double>(cuckoo.probeCount()) / static_cast<double>(cn);

    std::printf("%-16s | put:      %7.1f ns | hit:     %6.1f ns (%.2f pr) | miss: %6.1f ns (%.2f pr)\n",
                "CuckooTable", kIns, kHit, kProbesHit, kMiss, kProbesMiss);
}

void benchSerialization() {
    const int n = 10000;
    Array a;
    for (int i = 0; i < n; ++i) a.pushBack(Value(i));

    std::ostringstream txtOut;
    auto st = Clock::now();
    a.serializeText(txtOut);
    double tSerTxt = perOpNs(st, static_cast<uint64_t>(n));
    std::string txtData = txtOut.str();

    std::istringstream txtIn(txtData);
    Array aTxt;
    st = Clock::now();
    aTxt.deserializeText(txtIn);
    double tDesTxt = perOpNs(st, static_cast<uint64_t>(n));

    std::ostringstream binOut(std::ios::binary);
    st = Clock::now();
    a.serializeBinary(binOut);
    double tSerBin = perOpNs(st, static_cast<uint64_t>(n));
    std::string binData = binOut.str();

    std::istringstream binIn(binData, std::ios::binary);
    Array aBin;
    st = Clock::now();
    aBin.deserializeBinary(binIn);
    double tDesBin = perOpNs(st, static_cast<uint64_t>(n));

    std::printf("%-16s | ser:      %7.1f ns | des:     %6.1f ns | bytes: %zu\n",
                "Text (Array)", tSerTxt, tDesTxt, txtData.size());
    std::printf("%-16s | ser:      %7.1f ns | des:     %6.1f ns | bytes: %zu\n",
                "Binary (Array)", tSerBin, tDesBin, binData.size());
}

}

int main() {
    benchArray();
    benchSinglyList();
    benchDoublyList();
    benchStack();
    benchQueue();
    benchAVLTree();
    benchHashTables();
    benchSerialization();
    return 0;
}
