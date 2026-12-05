#include <gtest/gtest.h>
#include <cstdio>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include "AVLTree.hpp"
#include "Array.hpp"
#include "ChainTable.hpp"
#include "CuckooTable.hpp"
#include "DoublyList.hpp"
#include "HashMapLike.hpp"
#include "Hashing.hpp"
#include "Queue.hpp"
#include "SinglyList.hpp"
#include "Stack.hpp"
#include "Value.hpp"

namespace {

class CoutCapture {
private:
    std::ostringstream oss;
    std::streambuf* oldBuf;

public:
    CoutCapture() : oldBuf(std::cout.rdbuf(oss.rdbuf())) {}
    ~CoutCapture() { std::cout.rdbuf(oldBuf); }
    std::string str() const { return oss.str(); }
};

} 

TEST(ValueTest, ConstructorsAndAccessors) {
    Value def;
    EXPECT_EQ(def.kind(), 0);
    EXPECT_EQ(def.asInt(), 0);
    EXPECT_EQ(def.asChar(), '\0');
    EXPECT_EQ(def.asStr(), "");

    Value vi(42);
    EXPECT_EQ(vi.kind(), 0);
    EXPECT_EQ(vi.asInt(), 42);
    EXPECT_EQ(vi.toString(), "42");

    Value vs(std::string("hello"));
    EXPECT_EQ(vs.kind(), 1);
    EXPECT_EQ(vs.asStr(), "hello");
    EXPECT_EQ(vs.asInt(), 0);
    EXPECT_EQ(vs.toString(), "hello");

    Value vcstr("world");
    EXPECT_EQ(vcstr, Value(std::string("world")));
    EXPECT_NE(vcstr, vs);

    Value vnull(static_cast<const char*>(nullptr));
    EXPECT_EQ(vnull.asStr(), "");

    Value vc('Z');
    EXPECT_EQ(vc.kind(), 2);
    EXPECT_EQ(vc.asChar(), 'Z');
    EXPECT_EQ(vc.toString(), "Z");
}

TEST(ValueTest, ParseAndToInt) {
    int out = 0;
    EXPECT_FALSE(Value::toInt("", out));
    EXPECT_FALSE(Value::toInt("12abc", out));
    EXPECT_FALSE(Value::toInt("999999999999999999999", out));
    EXPECT_TRUE(Value::toInt("-123", out));
    EXPECT_EQ(out, -123);

    EXPECT_EQ(Value::parse("i:77"), Value(77));
    EXPECT_EQ(Value::parse("i:bad"), Value(std::string("i:bad")));
    EXPECT_EQ(Value::parse("s:123"), Value(std::string("123")));
    EXPECT_EQ(Value::parse("c:a"), Value('a'));
    EXPECT_EQ(Value::parse("c:ab"), Value(std::string("c:ab")));
    EXPECT_EQ(Value::parse("x:1"), Value(std::string("x:1")));
    EXPECT_EQ(Value::parse("99"), Value(99));
    EXPECT_EQ(Value::parse("q"), Value('q'));
    EXPECT_EQ(Value::parse("word"), Value(std::string("word")));
}

TEST(ValueTest, SerializationTextAndBinary) {
    Value items[] = {
        Value(-123456),
        Value(0),
        Value(std::string("")),
        Value(std::string("hello world\nwith\ttabs")),
        Value('A'),
        Value('\n')
    };

    for (const Value& orig : items) {
        std::ostringstream tout;
        ASSERT_TRUE(orig.serializeText(tout));
        std::istringstream tin(tout.str());
        Value restored;
        ASSERT_TRUE(Value::deserializeText(tin, restored));
        EXPECT_EQ(restored, orig);

        std::ostringstream bout(std::ios::binary);
        ASSERT_TRUE(orig.serializeBinary(bout));
        std::istringstream bin(bout.str(), std::ios::binary);
        Value brestored;
        ASSERT_TRUE(Value::deserializeBinary(bin, brestored));
        EXPECT_EQ(brestored, orig);
    }

    Value v;
    std::istringstream bad1("");
    EXPECT_FALSE(Value::deserializeText(bad1, v));
    std::istringstream bad2("X 1");
    EXPECT_FALSE(Value::deserializeText(bad2, v));
    std::istringstream bad3("I abc");
    EXPECT_FALSE(Value::deserializeText(bad3, v));
    std::istringstream bad4("C 999");
    EXPECT_FALSE(Value::deserializeText(bad4, v));
    std::istringstream bad5("S 5 hi");
    EXPECT_FALSE(Value::deserializeText(bad5, v));
    std::istringstream bad6("S 3\nabc");
    EXPECT_FALSE(Value::deserializeText(bad6, v));

    std::istringstream bbad1("", std::ios::binary);
    EXPECT_FALSE(Value::deserializeBinary(bbad1, v));
    std::istringstream bbad2(std::string("\x09", 1), std::ios::binary);
    EXPECT_FALSE(Value::deserializeBinary(bbad2, v));
    std::istringstream bbad3(std::string("\x00\x01", 2), std::ios::binary);
    EXPECT_FALSE(Value::deserializeBinary(bbad3, v));
    std::istringstream bbad4(std::string("\x01\x05\x00\x00\x00hi", 7), std::ios::binary);
    EXPECT_FALSE(Value::deserializeBinary(bbad4, v));
    std::istringstream bbad5(std::string("\x02\x00\x01\x00\x00", 5), std::ios::binary);
    EXPECT_FALSE(Value::deserializeBinary(bbad5, v));
}

TEST(HashingTest, DeterministicAndDistinct) {
    Value vi(100), vs(std::string("100")), vc('d');
    EXPECT_EQ(fnv(vi), fnv(Value(100)));
    EXPECT_NE(fnv(vi), fnv(vs));
    EXPECT_NE(fnv(vi), fnv(vc));
    EXPECT_NE(hashSeeded(vi, 1), hashSeeded(vi, 2));
}

TEST(ArrayTest, BasicOperationsAndResize) {
    Array a(0);
    EXPECT_EQ(a.length(), 0);
    EXPECT_EQ(a.get(-1), Value());
    EXPECT_EQ(a.get(0), Value());

    for (int i = 0; i < 10; ++i) a.pushBack(Value(i));
    EXPECT_EQ(a.length(), 10);
    EXPECT_EQ(a.get(0), Value(0));
    EXPECT_EQ(a.get(9), Value(9));

    a.insert(0, Value("head"));
    a.insert(5, Value('m'));
    a.insert(a.length(), Value("tail"));
    a.insert(-1, Value(999));
    a.insert(999, Value(999));
    EXPECT_EQ(a.get(0), Value("head"));
    EXPECT_EQ(a.get(5), Value('m'));
    EXPECT_EQ(a.get(a.length() - 1), Value("tail"));

    a.set(0, Value("new_head"));
    a.set(-1, Value(1));
    a.set(999, Value(1));
    EXPECT_EQ(a.get(0), Value("new_head"));

    int oldLen = a.length();
    a.remove(0);
    a.remove(-1);
    a.remove(999);
    EXPECT_EQ(a.length(), oldLen - 1);

    {
        CoutCapture cap;
        a.print();
        EXPECT_FALSE(cap.str().empty());
    }

    a.clear();
    EXPECT_EQ(a.length(), 0);
}

TEST(ArrayTest, CopyMoveAndSerialization) {
    Array a(2);
    a.pushBack(Value(10));
    a.pushBack(Value("hello world"));
    a.pushBack(Value('x'));

    Array copy(a);
    EXPECT_EQ(copy.length(), 3);
    EXPECT_EQ(copy.get(1), Value("hello world"));

    Array assigned;
    assigned = a;
    assigned = assigned;
    EXPECT_EQ(assigned.get(2), Value('x'));

    Array moved(std::move(copy));
    EXPECT_EQ(moved.length(), 3);
    copy.pushBack(Value(55));
    EXPECT_EQ(copy.get(0), Value(55));

    Array moveAssigned;
    moveAssigned = std::move(moved);
    EXPECT_EQ(moveAssigned.length(), 3);
    moved.insert(0, Value(77));
    EXPECT_EQ(moved.get(0), Value(77));

    const std::string txtPath = "test_array_ser.txt";
    const std::string binPath = "test_array_ser.bin";
    ASSERT_TRUE(a.saveText(txtPath));
    Array fromTxt;
    ASSERT_TRUE(fromTxt.loadText(txtPath));
    EXPECT_EQ(fromTxt.length(), 3);
    EXPECT_EQ(fromTxt.get(0), Value(10));
    EXPECT_EQ(fromTxt.get(1), Value("hello world"));
    EXPECT_EQ(fromTxt.get(2), Value('x'));

    ASSERT_TRUE(a.saveBinary(binPath));
    Array fromBin;
    ASSERT_TRUE(fromBin.loadBinary(binPath));
    EXPECT_EQ(fromBin.length(), 3);
    EXPECT_EQ(fromBin.get(0), Value(10));
    EXPECT_EQ(fromBin.get(1), Value("hello world"));
    EXPECT_EQ(fromBin.get(2), Value('x'));

    std::remove(txtPath.c_str());
    std::remove(binPath.c_str());

    std::istringstream badTxt("-1\n");
    EXPECT_FALSE(fromTxt.deserializeText(badTxt));
    std::istringstream badBin("", std::ios::binary);
    EXPECT_FALSE(fromBin.deserializeBinary(badBin));
}

TEST(SinglyListTest, Operations) {
    SinglyList s;
    EXPECT_EQ(s.length(), 0);
    EXPECT_EQ(s.popFront(), Value());
    EXPECT_EQ(s.popBack(), Value());
    EXPECT_EQ(s.get(0), Value());
    EXPECT_FALSE(s.find(Value(1)));
    s.insertBefore(Value(1), Value(2));
    s.insertAfter(Value(1), Value(2));
    s.remove(Value(1));
    s.removeBefore(Value(1));
    s.removeAfter(Value(1));

    s.pushFront(Value(2));
    s.pushFront(Value(1));
    s.pushBack(Value(4));
    s.insertBefore(Value(1), Value(0));
    s.insertBefore(Value(4), Value(3));
    s.insertBefore(Value(999), Value(888));
    s.insertAfter(Value(4), Value(5));
    s.insertAfter(Value(2), Value(22));
    s.insertAfter(Value(999), Value(888));
    EXPECT_EQ(s.length(), 7);
    EXPECT_TRUE(s.find(Value(22)));
    EXPECT_EQ(s.get(3), Value(22));
    EXPECT_EQ(s.get(-1), Value());
    EXPECT_EQ(s.get(99), Value());

    s.removeBefore(Value(0));
    s.removeBefore(Value(1));
    s.removeBefore(Value(3));
    s.removeBefore(Value(999));
    s.removeAfter(Value(2));
    s.removeAfter(Value(4));
    s.removeAfter(Value(4));
    s.removeAfter(Value(999));

    EXPECT_EQ(s.length(), 3);
    EXPECT_EQ(s.get(0), Value(1));
    EXPECT_EQ(s.get(1), Value(2));
    EXPECT_EQ(s.get(2), Value(4));

    s.remove(Value(1));
    s.remove(Value(4));
    s.remove(Value(999));
    EXPECT_EQ(s.popBack(), Value(2));
    EXPECT_EQ(s.length(), 0);

    s.pushBack(Value("a"));
    s.pushBack(Value("b"));
    s.pushBack(Value("c"));
    EXPECT_EQ(s.popBack(), Value("c"));
    EXPECT_EQ(s.popFront(), Value("a"));

    {
        CoutCapture cap;
        s.print();
        EXPECT_EQ(cap.str(), "b \n");
    }
    s.clear();
    EXPECT_EQ(s.length(), 0);
}

TEST(SinglyListTest, CopyMoveAndSerialization) {
    SinglyList s;
    s.pushBack(Value(1));
    s.pushBack(Value("two words"));
    s.pushBack(Value('c'));

    SinglyList copy(s);
    SinglyList assigned;
    assigned = s;
    assigned = assigned;
    SinglyList moved(std::move(copy));
    SinglyList moveAssigned;
    moveAssigned = std::move(moved);
    EXPECT_EQ(moveAssigned.length(), 3);
    EXPECT_EQ(moveAssigned.get(1), Value("two words"));

    const std::string txtPath = "test_singly_ser.txt";
    const std::string binPath = "test_singly_ser.bin";
    ASSERT_TRUE(s.saveText(txtPath));
    SinglyList fromTxt;
    ASSERT_TRUE(fromTxt.loadText(txtPath));
    EXPECT_EQ(fromTxt.length(), 3);
    EXPECT_EQ(fromTxt.get(2), Value('c'));

    ASSERT_TRUE(s.saveBinary(binPath));
    SinglyList fromBin;
    ASSERT_TRUE(fromBin.loadBinary(binPath));
    EXPECT_EQ(fromBin.length(), 3);
    EXPECT_EQ(fromBin.get(1), Value("two words"));

    std::remove(txtPath.c_str());
    std::remove(binPath.c_str());
}

TEST(DoublyListTest, Operations) {
    DoublyList d;
    EXPECT_EQ(d.length(), 0);
    EXPECT_EQ(d.popFront(), Value());
    EXPECT_EQ(d.popBack(), Value());
    EXPECT_EQ(d.get(0), Value());
    EXPECT_FALSE(d.find(Value(1)));
    d.insertBefore(Value(1), Value(2));
    d.insertAfter(Value(1), Value(2));
    d.remove(Value(1));
    d.removeBefore(Value(1));
    d.removeAfter(Value(1));

    d.pushFront(Value(2));
    d.pushFront(Value(1));
    d.pushBack(Value(4));
    d.insertBefore(Value(1), Value(0));
    d.insertBefore(Value(4), Value(3));
    d.insertAfter(Value(4), Value(5));
    d.insertAfter(Value(2), Value(22));
    EXPECT_EQ(d.length(), 7);
    EXPECT_TRUE(d.find(Value(22)));
    EXPECT_EQ(d.get(1), Value(1));
    EXPECT_EQ(d.get(5), Value(4));
    EXPECT_EQ(d.get(-1), Value());
    EXPECT_EQ(d.get(100), Value());

    d.removeBefore(Value(0));
    d.removeBefore(Value(1));
    d.removeBefore(Value(3));
    d.removeAfter(Value(2));
    d.removeAfter(Value(4));
    d.removeAfter(Value(4));
    EXPECT_EQ(d.length(), 3);

    {
        CoutCapture cap;
        d.print();
        EXPECT_EQ(cap.str(), "1 2 4 \n");
    }
    {
        CoutCapture cap;
        d.printReverse();
        EXPECT_EQ(cap.str(), "4 2 1 \n");
    }

    d.remove(Value(2));
    d.remove(Value(1));
    d.remove(Value(4));
    EXPECT_EQ(d.length(), 0);

    d.pushBack(Value(10));
    d.pushBack(Value(20));
    EXPECT_EQ(d.popBack(), Value(20));
    EXPECT_EQ(d.popBack(), Value(10));
    EXPECT_EQ(d.length(), 0);
}

TEST(DoublyListTest, CopyMoveAndSerialization) {
    DoublyList d;
    d.pushBack(Value(5));
    d.pushBack(Value("abc def"));
    d.pushBack(Value('!'));

    DoublyList copy(d);
    DoublyList assigned;
    assigned = d;
    assigned = assigned;
    DoublyList moved(std::move(copy));
    DoublyList moveAssigned;
    moveAssigned = std::move(moved);
    EXPECT_EQ(moveAssigned.length(), 3);
    EXPECT_EQ(moveAssigned.get(2), Value('!'));

    const std::string txtPath = "test_doubly_ser.txt";
    const std::string binPath = "test_doubly_ser.bin";
    ASSERT_TRUE(d.saveText(txtPath));
    DoublyList fromTxt;
    ASSERT_TRUE(fromTxt.loadText(txtPath));
    EXPECT_EQ(fromTxt.length(), 3);
    EXPECT_EQ(fromTxt.get(1), Value("abc def"));

    ASSERT_TRUE(d.saveBinary(binPath));
    DoublyList fromBin;
    ASSERT_TRUE(fromBin.loadBinary(binPath));
    EXPECT_EQ(fromBin.length(), 3);
    EXPECT_EQ(fromBin.get(0), Value(5));

    std::remove(txtPath.c_str());
    std::remove(binPath.c_str());
}

TEST(StackTest, OperationsCopyMoveAndSerialization) {
    Stack s;
    EXPECT_EQ(s.length(), 0);
    EXPECT_EQ(s.top(), Value());
    EXPECT_EQ(s.pop(), Value());

    s.push(Value(1));
    s.push(Value("mid"));
    s.push(Value('t'));
    EXPECT_EQ(s.length(), 3);
    EXPECT_EQ(s.top(), Value('t'));

    {
        CoutCapture cap;
        s.print();
        EXPECT_EQ(cap.str(), "t mid 1 \n");
    }

    Stack copy(s);
    EXPECT_EQ(copy.pop(), Value('t'));
    EXPECT_EQ(copy.pop(), Value("mid"));
    EXPECT_EQ(copy.pop(), Value(1));

    Stack emptyCopy(copy);
    EXPECT_EQ(emptyCopy.length(), 0);

    Stack assigned;
    assigned = s;
    assigned = assigned;
    Stack moved(std::move(assigned));
    Stack moveAssigned;
    moveAssigned = std::move(moved);
    EXPECT_EQ(moveAssigned.top(), Value('t'));

    const std::string txtPath = "test_stack_ser.txt";
    const std::string binPath = "test_stack_ser.bin";
    ASSERT_TRUE(s.saveText(txtPath));
    Stack fromTxt;
    ASSERT_TRUE(fromTxt.loadText(txtPath));
    EXPECT_EQ(fromTxt.length(), 3);
    EXPECT_EQ(fromTxt.pop(), Value('t'));
    EXPECT_EQ(fromTxt.pop(), Value("mid"));
    EXPECT_EQ(fromTxt.pop(), Value(1));

    ASSERT_TRUE(s.saveBinary(binPath));
    Stack fromBin;
    ASSERT_TRUE(fromBin.loadBinary(binPath));
    EXPECT_EQ(fromBin.length(), 3);
    EXPECT_EQ(fromBin.pop(), Value('t'));
    EXPECT_EQ(fromBin.pop(), Value("mid"));
    EXPECT_EQ(fromBin.pop(), Value(1));

    Stack emptyS;
    ASSERT_TRUE(emptyS.saveText(txtPath));
    ASSERT_TRUE(fromTxt.loadText(txtPath));
    EXPECT_EQ(fromTxt.length(), 0);
    ASSERT_TRUE(emptyS.saveBinary(binPath));
    ASSERT_TRUE(fromBin.loadBinary(binPath));
    EXPECT_EQ(fromBin.length(), 0);

    std::remove(txtPath.c_str());
    std::remove(binPath.c_str());
}

TEST(QueueTest, OperationsCopyMoveAndSerialization) {
    Queue q;
    EXPECT_EQ(q.length(), 0);
    EXPECT_EQ(q.front(), Value());
    EXPECT_EQ(q.pop(), Value());

    q.push(Value(10));
    q.push(Value("second"));
    q.push(Value('3'));
    EXPECT_EQ(q.length(), 3);
    EXPECT_EQ(q.front(), Value(10));

    {
        CoutCapture cap;
        q.print();
        EXPECT_EQ(cap.str(), "10 second 3 \n");
    }

    Queue copy(q);
    Queue assigned;
    assigned = q;
    assigned = assigned;
    Queue moved(std::move(copy));
    Queue moveAssigned;
    moveAssigned = std::move(moved);
    EXPECT_EQ(moveAssigned.pop(), Value(10));
    EXPECT_EQ(moveAssigned.pop(), Value("second"));
    EXPECT_EQ(moveAssigned.pop(), Value('3'));

    const std::string txtPath = "test_queue_ser.txt";
    const std::string binPath = "test_queue_ser.bin";
    ASSERT_TRUE(q.saveText(txtPath));
    Queue fromTxt;
    ASSERT_TRUE(fromTxt.loadText(txtPath));
    EXPECT_EQ(fromTxt.length(), 3);
    EXPECT_EQ(fromTxt.pop(), Value(10));
    EXPECT_EQ(fromTxt.pop(), Value("second"));
    EXPECT_EQ(fromTxt.pop(), Value('3'));

    ASSERT_TRUE(q.saveBinary(binPath));
    Queue fromBin;
    ASSERT_TRUE(fromBin.loadBinary(binPath));
    EXPECT_EQ(fromBin.length(), 3);
    EXPECT_EQ(fromBin.pop(), Value(10));
    EXPECT_EQ(fromBin.pop(), Value("second"));
    EXPECT_EQ(fromBin.pop(), Value('3'));

    std::remove(txtPath.c_str());
    std::remove(binPath.c_str());
}

TEST(AVLTreeTest, RotationsInsertFindRemove) {
    AVLTree t;
    EXPECT_EQ(t.length(), 0);
    EXPECT_FALSE(t.find(10));
    EXPECT_EQ(t.get(0), 0);
    t.remove(10);

    t.insert(30);
    t.insert(20);
    t.insert(10);
    t.insert(40);
    t.insert(50);
    t.insert(5);
    t.insert(8);
    t.insert(60);
    t.insert(55);
    t.insert(30);

    EXPECT_EQ(t.length(), 9);
    EXPECT_TRUE(t.find(5));
    EXPECT_TRUE(t.find(55));
    EXPECT_FALSE(t.find(999));

    int expected[] = {5, 8, 10, 20, 30, 40, 50, 55, 60};
    for (int i = 0; i < 9; ++i) EXPECT_EQ(t.get(i), expected[i]);
    EXPECT_EQ(t.get(-1), 0);
    EXPECT_EQ(t.get(9), 0);

    {
        CoutCapture cap;
        t.print();
        EXPECT_EQ(cap.str(), "5 8 10 20 30 40 50 55 60 \n");
    }
    {
        CoutCapture cap;
        t.printTree();
        EXPECT_NE(cap.str().find("(h:"), std::string::npos);
    }

    t.remove(5);
    t.remove(30);
    t.remove(55);
    t.remove(20);
    t.remove(999);
    EXPECT_EQ(t.length(), 5);
    EXPECT_FALSE(t.find(30));
    EXPECT_TRUE(t.find(40));

    t.remove(8);
    t.remove(10);
    t.remove(40);
    t.remove(50);
    t.remove(60);
    EXPECT_EQ(t.length(), 0);
}

TEST(AVLTreeTest, CopyMoveAndSerialization) {
    AVLTree t;
    for (int v : {50, 20, 70, 10, 30, 60, 80, -5}) t.insert(v);

    AVLTree copy(t);
    AVLTree assigned;
    assigned = t;
    assigned = assigned;
    AVLTree moved(std::move(copy));
    AVLTree moveAssigned;
    moveAssigned = std::move(moved);
    EXPECT_EQ(moveAssigned.length(), 8);
    EXPECT_EQ(moveAssigned.get(0), -5);

    const std::string txtPath = "test_avl_ser.txt";
    const std::string binPath = "test_avl_ser.bin";
    ASSERT_TRUE(t.saveText(txtPath));
    AVLTree fromTxt;
    ASSERT_TRUE(fromTxt.loadText(txtPath));
    EXPECT_EQ(fromTxt.length(), 8);
    for (int i = 0; i < 8; ++i) EXPECT_EQ(fromTxt.get(i), t.get(i));

    ASSERT_TRUE(t.saveBinary(binPath));
    AVLTree fromBin;
    ASSERT_TRUE(fromBin.loadBinary(binPath));
    EXPECT_EQ(fromBin.length(), 8);
	ASSERT_TRUE(fromBin.find(20));
    for (int i = 0; i < 8; ++i) EXPECT_EQ(fromBin.get(i), t.get(i));

    t.clear();
    EXPECT_EQ(t.length(), 0);

    std::remove(txtPath.c_str());
    std::remove(binPath.c_str());
}

TEST(ChainTableTest, OperationsGrowAndFreeList) {
    ChainTable ct(4, true);
    EXPECT_TRUE(ct.empty());
    EXPECT_EQ(ct.bucketCount(), 4);
    EXPECT_FALSE(ct.get(Value(1)).has_value());
    EXPECT_FALSE(ct.contains(Value(1)));
    EXPECT_FALSE(ct.remove(Value(1)));

    for (int i = 0; i < 50; ++i) ct.put(Value(i), Value(i * 10));
    EXPECT_EQ(ct.len(), 50U);
    EXPECT_GT(ct.bucketCount(), 4);
    EXPECT_GT(ct.longestChain(), 0);

    ct.put(Value(10), Value(9999));
    ASSERT_TRUE(ct.get(Value(10)).has_value());
    EXPECT_EQ(*ct.get(Value(10)), Value(9999));

    for (int i = 0; i < 25; ++i) EXPECT_TRUE(ct.remove(Value(i)));
    EXPECT_EQ(ct.len(), 25U);
    EXPECT_FALSE(ct.remove(Value(0)));

    for (int i = 0; i < 10; ++i) ct.put(Value(1000 + i), Value("reused"));
    EXPECT_EQ(ct.len(), 35U);
    EXPECT_TRUE(ct.contains(Value(1005)));

    ct.resetProbes();
    EXPECT_EQ(ct.probeCount(), 0ULL);
    EXPECT_TRUE(ct.get(Value(1005)).has_value());
    EXPECT_GT(ct.probeCount(), 0ULL);

    {
        CoutCapture cap;
        ct.print();
        EXPECT_FALSE(cap.str().empty());
    }

    ct.clear();
    EXPECT_TRUE(ct.empty());
}

TEST(ChainTableTest, PolymorphismAndSerialization) {
    std::unique_ptr<HashMapLike> map = std::make_unique<ChainTable>(8, true);
    map->put(Value("alpha"), Value(1));
    map->put(Value("beta"), Value("two"));
    map->put(Value('g'), Value(3));
    EXPECT_EQ(map->len(), 3U);
    EXPECT_EQ(*map->get(Value("beta")), Value("two"));
    EXPECT_TRUE(map->remove(Value('g')));

    ChainTable ct(8, true);
    ct.put(Value("k1"), Value(100));
    ct.put(Value(2), Value("val two"));
    ct.put(Value('c'), Value('z'));

    const std::string txtPath = "test_chain_ser.txt";
    const std::string binPath = "test_chain_ser.bin";
    ASSERT_TRUE(ct.saveText(txtPath));
    ChainTable fromTxt;
    ASSERT_TRUE(fromTxt.loadText(txtPath));
    EXPECT_EQ(fromTxt.len(), 3U);
    EXPECT_EQ(*fromTxt.get(Value("k1")), Value(100));
    EXPECT_EQ(*fromTxt.get(Value(2)), Value("val two"));
    EXPECT_EQ(*fromTxt.get(Value('c')), Value('z'));

    ASSERT_TRUE(ct.saveBinary(binPath));
    ChainTable fromBin;
    ASSERT_TRUE(fromBin.loadBinary(binPath));
    EXPECT_EQ(fromBin.len(), 3U);
    EXPECT_EQ(*fromBin.get(Value("k1")), Value(100));
    EXPECT_EQ(*fromBin.get(Value(2)), Value("val two"));
    EXPECT_EQ(*fromBin.get(Value('c')), Value('z'));

    std::remove(txtPath.c_str());
    std::remove(binPath.c_str());
}

TEST(CuckooTableTest, OperationsRebuildAndRemove) {
    CuckooTable ck(4);
    EXPECT_TRUE(ck.empty());
    EXPECT_EQ(ck.capacity(), 8U);
    EXPECT_FALSE(ck.get(Value(1)).has_value());
    EXPECT_FALSE(ck.contains(Value(1)));
    EXPECT_FALSE(ck.remove(Value(1)));

    for (int i = 0; i < 200; ++i) ck.put(Value(i), Value(i * 3));
    EXPECT_EQ(ck.len(), 200U);
    EXPECT_GT(ck.rehashCount(), 0U);
    EXPECT_GT(ck.kickCount(), 0ULL);

    for (int i = 0; i < 200; ++i) {
        auto v = ck.get(Value(i));
        ASSERT_TRUE(v.has_value());
        EXPECT_EQ(*v, Value(i * 3));
    }

    for (int i = 0; i < 200; ++i) ck.put(Value(i), Value(i * 5));
    EXPECT_EQ(ck.len(), 200U);
    EXPECT_EQ(*ck.get(Value(42)), Value(210));

    for (int i = 0; i < 100; ++i) EXPECT_TRUE(ck.remove(Value(i)));
    EXPECT_EQ(ck.len(), 100U);
    EXPECT_FALSE(ck.remove(Value(0)));
    EXPECT_TRUE(ck.contains(Value(150)));

    ck.resetProbes();
    EXPECT_EQ(ck.probeCount(), 0ULL);
    EXPECT_FALSE(ck.get(Value(999999)).has_value());
    EXPECT_EQ(ck.probeCount(), 2ULL);

    {
        CoutCapture cap;
        ck.print();
        EXPECT_FALSE(cap.str().empty());
    }

    ck.clear();
    EXPECT_TRUE(ck.empty());
}

TEST(CuckooTableTest, TryInsertFailureAndSerialization) {
    CuckooTable tiny(4);
    Value pk, pv;
    bool hitCycle = false;
    for (int i = 0; i < 50; ++i) {
        if (!tiny.tryInsert(Value(i), Value(i), &pk, &pv)) {
            hitCycle = true;
            break;
        }
    }
    EXPECT_TRUE(hitCycle);

    std::unique_ptr<HashMapLike> map = std::make_unique<CuckooTable>(8);
    map->put(Value("one"), Value(1));
    map->put(Value("two"), Value(2));
    EXPECT_EQ(map->len(), 2U);
    EXPECT_EQ(*map->get(Value("one")), Value(1));

    CuckooTable ck(8);
    ck.put(Value("key A"), Value(111));
    ck.put(Value(42), Value("answer"));
    ck.put(Value('q'), Value('w'));

    const std::string txtPath = "test_cuckoo_ser.txt";
    const std::string binPath = "test_cuckoo_ser.bin";
    ASSERT_TRUE(ck.saveText(txtPath));
    CuckooTable fromTxt;
    ASSERT_TRUE(fromTxt.loadText(txtPath));
    EXPECT_EQ(fromTxt.len(), 3U);
    EXPECT_EQ(*fromTxt.get(Value("key A")), Value(111));
    EXPECT_EQ(*fromTxt.get(Value(42)), Value("answer"));
    EXPECT_EQ(*fromTxt.get(Value('q')), Value('w'));

    ASSERT_TRUE(ck.saveBinary(binPath));
    CuckooTable fromBin;
    ASSERT_TRUE(fromBin.loadBinary(binPath));
    EXPECT_EQ(fromBin.len(), 3U);
    EXPECT_EQ(*fromBin.get(Value("key A")), Value(111));
    EXPECT_EQ(*fromBin.get(Value(42)), Value("answer"));
    EXPECT_EQ(*fromBin.get(Value('q')), Value('w'));

    std::remove(txtPath.c_str());
    std::remove(binPath.c_str());
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
