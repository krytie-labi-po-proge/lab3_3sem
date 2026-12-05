use lab3::chain_table::*;
use lab3::cuckoo_table::*;
use lab3::value::*;
use lab3::array::*;
use lab3::doubly::*;
use lab3::singly::*;
use lab3::hash_map_like::*;
use lab3::queue::*;
use lab3::stack::*;
use lab3::hashing::*;

#[cfg(test)]
mod tests {
    use super::*;
    use std::fs;
    use std::io::Cursor;

    #[test]
    fn array_operations_and_serialization() {
        let mut a = Array::new(0);
        assert_eq!(a.length(), 0);
        assert_eq!(a.get(-1), Value::default());
        assert_eq!(a.get(0), Value::default());

        for i in 0..10 {
            a.push_back(Value::Int(i));
        }
        assert_eq!(a.length(), 10);
        assert_eq!(a.get(9), Value::Int(9));

        a.insert(0, Value::Str("head".to_string()));
        a.insert(5, Value::Char('m'));
        a.insert(a.length(), Value::Str("tail".to_string()));
        a.insert(-1, Value::Int(1));
        a.insert(999, Value::Int(1));
        assert_eq!(a.get(0), Value::Str("head".to_string()));
        assert_eq!(a.get(5), Value::Char('m'));

        a.set(0, Value::Str("new_head".to_string()));
        a.set(-1, Value::Int(0));
        a.set(999, Value::Int(0));
        assert_eq!(a.get(0), Value::Str("new_head".to_string()));

        let len_before = a.length();
        a.remove(0);
        a.remove(-1);
        a.remove(999);
        assert_eq!(a.length(), len_before - 1);
        a.print();

        let txt_path = "rust_test_array.txt";
        let bin_path = "rust_test_array.bin";
        a.save_text(txt_path).unwrap();
        let from_txt = Array::load_text(txt_path).unwrap();
        assert_eq!(from_txt.length(), a.length());
        assert_eq!(from_txt.get(4), a.get(4));

        a.save_binary(bin_path).unwrap();
        let from_bin = Array::load_binary(bin_path).unwrap();
        assert_eq!(from_bin.length(), a.length());
        assert_eq!(from_bin.get(4), a.get(4));

        let _ = fs::remove_file(txt_path);
        let _ = fs::remove_file(bin_path);

        assert!(Array::deserialize_text(&mut Cursor::new(b"".as_slice())).is_err());
        assert!(Array::deserialize_binary(&mut Cursor::new(b"".as_slice())).is_err());

        a.clear();
        assert_eq!(a.length(), 0);
        let d = Array::default();
        assert_eq!(d.length(), 0);
    }

    #[test]
    fn doubly_operations_and_serialization() {
        let mut d = DoublyList::default();
        assert_eq!(d.length(), 0);
        assert_eq!(d.pop_front(), Value::default());
        assert_eq!(d.pop_back(), Value::default());
        assert_eq!(d.get(0), Value::default());
        assert!(!d.find(&Value::Int(1)));
        d.insert_before(&Value::Int(1), Value::Int(2));
        d.insert_after(&Value::Int(1), Value::Int(2));
        d.remove(&Value::Int(1));
        d.remove_before(&Value::Int(1));
        d.remove_after(&Value::Int(1));

        d.push_front(Value::Int(2));
        d.push_front(Value::Int(1));
        d.push_back(Value::Int(4));
        d.insert_before(&Value::Int(1), Value::Int(0));
        d.insert_before(&Value::Int(4), Value::Int(3));
        d.insert_after(&Value::Int(4), Value::Int(5));
        d.insert_after(&Value::Int(2), Value::Int(22));
        assert_eq!(d.length(), 7);
        assert!(d.find(&Value::Int(22)));
        assert_eq!(d.get(1), Value::Int(1));
        assert_eq!(d.get(5), Value::Int(4));
        assert_eq!(d.get(-1), Value::default());

        d.remove_before(&Value::Int(0));
        d.remove_before(&Value::Int(1));
        d.remove_before(&Value::Int(3));
        d.remove_after(&Value::Int(2));
        d.remove_after(&Value::Int(4));
        d.remove_after(&Value::Int(4));
        assert_eq!(d.length(), 3);

        let txt_path = "rust_test_doubly.txt";
        let bin_path = "rust_test_doubly.bin";
        d.save_text(txt_path).unwrap();
        let from_txt = DoublyList::load_text(txt_path).unwrap();
        assert_eq!(from_txt.length(), 3);
        assert_eq!(from_txt.get(1), Value::Int(2));

        d.save_binary(bin_path).unwrap();
        let from_bin = DoublyList::load_binary(bin_path).unwrap();
        assert_eq!(from_bin.length(), 3);
        assert_eq!(from_bin.get(2), Value::Int(4));

        let _ = fs::remove_file(txt_path);
        let _ = fs::remove_file(bin_path);

        d.print();
        d.print_reverse();
        d.remove(&Value::Int(2));
        d.remove(&Value::Int(1));
        d.remove(&Value::Int(4));
        assert_eq!(d.length(), 0);

        d.push_back(Value::Int(10));
        d.push_back(Value::Int(20));
        assert_eq!(d.pop_back(), Value::Int(20));
        assert_eq!(d.pop_back(), Value::Int(10));
    }

    #[test]
    fn chain_table_operations_grow_and_serialization() {
        let mut ct = ChainTable::with_capacity(2, true);
        assert!(ct.is_empty());
        assert_eq!(ct.bucket_count(), 4);
        assert!(ct.get(&Value::Int(1)).is_none());
        assert!(!ct.contains(&Value::Int(1)));
        assert!(!ct.remove(&Value::Int(1)));

        for i in 0..50 {
            ct.put(Value::Int(i), Value::Int(i * 10));
        }
        assert_eq!(ct.len(), 50);
        assert!(ct.bucket_count() > 4);
        assert!(ct.longest_chain() > 0);

        ct.put(Value::Int(10), Value::Int(9999));
        assert_eq!(ct.get(&Value::Int(10)), Some(Value::Int(9999)));

        for i in 0..25 {
            assert!(ct.remove(&Value::Int(i)));
        }
        assert_eq!(ct.len(), 25);
        assert!(!ct.remove(&Value::Int(0)));

        for i in 0..10 {
            ct.put(Value::Int(1000 + i), Value::Str("reused".to_string()));
        }
        assert_eq!(ct.len(), 35);
        assert!(ct.contains(&Value::Int(1005)));

        ct.reset_probes();
        assert_eq!(ct.probe_count(), 0);
        assert!(ct.get(&Value::Int(1005)).is_some());
        assert!(ct.probe_count() > 0);
        ct.print();

        let txt_path = "rust_test_chain.txt";
        let bin_path = "rust_test_chain.bin";
        ct.save_text(txt_path).unwrap();
        let mut from_txt = ChainTable::load_text(txt_path).unwrap();
        assert_eq!(from_txt.len(), 35);
        assert_eq!(from_txt.get(&Value::Int(1005)), Some(Value::Str("reused".to_string())));

        ct.save_binary(bin_path).unwrap();
        let mut from_bin = ChainTable::load_binary(bin_path).unwrap();
        assert_eq!(from_bin.len(), 35);
        assert_eq!(from_bin.get(&Value::Int(40)), Some(Value::Int(400)));

        let _ = fs::remove_file(txt_path);
        let _ = fs::remove_file(bin_path);

        let mut dyn_map: Box<dyn HashMapLike> = Box::new(ChainTable::default());
        dyn_map.put(Value::Str("alpha".to_string()), Value::Int(1));
        assert_eq!(dyn_map.get(&Value::Str("alpha".to_string())), Some(Value::Int(1)));
        assert!(dyn_map.remove(&Value::Str("alpha".to_string())));

        ct.clear();
        assert!(ct.is_empty());
    }

    #[test]
    fn cuckoo_table_operations_rebuild_and_serialization() {
        let mut ck = CuckooTable::with_capacity(2);
        assert!(ck.is_empty());
        assert_eq!(ck.capacity(), 8);
        assert!(ck.get(&Value::Int(1)).is_none());
        assert!(!ck.contains(&Value::Int(1)));
        assert!(!ck.remove(&Value::Int(1)));

        for i in 0..200 {
            ck.put(Value::Int(i), Value::Int(i * 3));
        }
        assert_eq!(ck.len(), 200);
        assert!(ck.rehash_count() > 0);
        assert!(ck.kick_count() > 0);

        for i in 0..200 {
            assert_eq!(ck.get(&Value::Int(i)), Some(Value::Int(i * 3)));
        }

        for i in 0..200 {
            ck.put(Value::Int(i), Value::Int(i * 5));
        }
        assert_eq!(ck.len(), 200);
        assert_eq!(ck.get(&Value::Int(42)), Some(Value::Int(210)));

        for i in 0..100 {
            assert!(ck.remove(&Value::Int(i)));
        }
        assert_eq!(ck.len(), 100);
        assert!(!ck.remove(&Value::Int(0)));
        assert!(ck.contains(&Value::Int(150)));

        ck.reset_probes();
        assert_eq!(ck.probe_count(), 0);
        assert!(ck.get(&Value::Int(999_999)).is_none());
        assert_eq!(ck.probe_count(), 2);
        ck.print();

        let txt_path = "rust_test_cuckoo.txt";
        let bin_path = "rust_test_cuckoo.bin";
        ck.save_text(txt_path).unwrap();
        let mut from_txt = CuckooTable::load_text(txt_path).unwrap();
        assert_eq!(from_txt.len(), 100);
        assert_eq!(from_txt.get(&Value::Int(150)), Some(Value::Int(750)));

        ck.save_binary(bin_path).unwrap();
        let mut from_bin = CuckooTable::load_binary(bin_path).unwrap();
        assert_eq!(from_bin.len(), 100);
        assert_eq!(from_bin.get(&Value::Int(199)), Some(Value::Int(995)));

        let _ = fs::remove_file(txt_path);
        let _ = fs::remove_file(bin_path);

        let mut tiny = CuckooTable::with_capacity(4);
        let mut hit_cycle = false;
        for i in 0..50 {
            if tiny.try_insert(Value::Int(i), Value::Int(i)).is_err() {
                hit_cycle = true;
                break;
            }
        }
        assert!(hit_cycle);

        let mut dyn_map: Box<dyn HashMapLike> = Box::new(CuckooTable::default());
        dyn_map.put(Value::Str("one".to_string()), Value::Int(1));
        assert_eq!(dyn_map.get(&Value::Str("one".to_string())), Some(Value::Int(1)));

        ck.clear();
        assert!(ck.is_empty());
    }

    #[test]
    fn hashing_deterministic_and_distinct() {
        let vi = Value::Int(100);
        let vs = Value::Str("100".to_string());
        let vc = Value::Char('d');
        assert_eq!(fnv(&vi), fnv(&Value::Int(100)));
        assert_ne!(fnv(&vi), fnv(&vs));
        assert_ne!(fnv(&vi), fnv(&vc));
        assert_ne!(hash_seeded(&vi, 1), hash_seeded(&vi, 2));
    }

    #[test]
    fn queue_operations_and_serialization() {
        let mut q = Queue::default();
        assert_eq!(q.length(), 0);
        assert_eq!(q.front(), Value::default());
        assert_eq!(q.pop(), Value::default());

        q.push(Value::Int(10));
        q.push(Value::Str("second".to_string()));
        q.push(Value::Char('3'));
        assert_eq!(q.length(), 3);
        assert_eq!(q.front(), Value::Int(10));
        q.print();

        let txt_path = "rust_test_queue.txt";
        let bin_path = "rust_test_queue.bin";
        q.save_text(txt_path).unwrap();
        let mut from_txt = Queue::load_text(txt_path).unwrap();
        assert_eq!(from_txt.pop(), Value::Int(10));
        assert_eq!(from_txt.pop(), Value::Str("second".to_string()));
        assert_eq!(from_txt.pop(), Value::Char('3'));

        q.save_binary(bin_path).unwrap();
        let mut from_bin = Queue::load_binary(bin_path).unwrap();
        assert_eq!(from_bin.pop(), Value::Int(10));
        assert_eq!(from_bin.pop(), Value::Str("second".to_string()));
        assert_eq!(from_bin.pop(), Value::Char('3'));

        let _ = fs::remove_file(txt_path);
        let _ = fs::remove_file(bin_path);

        q.clear();
        assert_eq!(q.length(), 0);
    }

    #[test]
    fn singly_operations_and_serialization() {
        let mut s = SinglyList::default();
        assert_eq!(s.length(), 0);
        assert_eq!(s.pop_front(), Value::default());
        assert_eq!(s.pop_back(), Value::default());
        assert_eq!(s.get(0), Value::default());
        assert!(!s.find(&Value::Int(1)));
        s.insert_before(&Value::Int(1), Value::Int(2));
        s.insert_after(&Value::Int(1), Value::Int(2));
        s.remove(&Value::Int(1));
        s.remove_before(&Value::Int(1));
        s.remove_after(&Value::Int(1));

        s.push_front(Value::Int(2));
        s.push_front(Value::Int(1));
        s.push_back(Value::Int(4));
        s.insert_before(&Value::Int(1), Value::Int(0));
        s.insert_before(&Value::Int(4), Value::Int(3));
        s.insert_before(&Value::Int(999), Value::Int(888));
        s.insert_after(&Value::Int(4), Value::Int(5));
        s.insert_after(&Value::Int(2), Value::Int(22));
        s.insert_after(&Value::Int(999), Value::Int(888));
        assert_eq!(s.length(), 7);
        assert!(s.find(&Value::Int(22)));
        assert_eq!(s.get(3), Value::Int(22));
        assert_eq!(s.get(-1), Value::default());

        s.remove_before(&Value::Int(0));
        s.remove_before(&Value::Int(1));
        s.remove_before(&Value::Int(3));
        s.remove_before(&Value::Int(999));
        s.remove_after(&Value::Int(2));
        s.remove_after(&Value::Int(4));
        s.remove_after(&Value::Int(4));
        s.remove_after(&Value::Int(999));
        assert_eq!(s.length(), 3);

        let txt_path = "rust_test_singly.txt";
        let bin_path = "rust_test_singly.bin";
        s.save_text(txt_path).unwrap();
        let from_txt = SinglyList::load_text(txt_path).unwrap();
        assert_eq!(from_txt.length(), 3);
        assert_eq!(from_txt.get(2), Value::Int(4));

        s.save_binary(bin_path).unwrap();
        let from_bin = SinglyList::load_binary(bin_path).unwrap();
        assert_eq!(from_bin.length(), 3);
        assert_eq!(from_bin.get(1), Value::Int(2));

        let _ = fs::remove_file(txt_path);
        let _ = fs::remove_file(bin_path);

        s.print();
        s.remove(&Value::Int(1));
        s.remove(&Value::Int(4));
        s.remove(&Value::Int(999));
        assert_eq!(s.pop_back(), Value::Int(2));
        assert_eq!(s.length(), 0);

        s.push_back(Value::Str("a".to_string()));
        s.push_back(Value::Str("b".to_string()));
        assert_eq!(s.pop_back(), Value::Str("b".to_string()));
        assert_eq!(s.pop_front(), Value::Str("a".to_string()));
    }

    #[test]
    fn stack_operations_and_serialization() {
        let mut s = Stack::default();
        assert_eq!(s.length(), 0);
        assert_eq!(s.top(), Value::default());
        assert_eq!(s.pop(), Value::default());

        s.push(Value::Int(1));
        s.push(Value::Str("mid".to_string()));
        s.push(Value::Char('t'));
        assert_eq!(s.length(), 3);
        assert_eq!(s.top(), Value::Char('t'));
        s.print();

        let txt_path = "rust_test_stack.txt";
        let bin_path = "rust_test_stack.bin";
        s.save_text(txt_path).unwrap();
        let mut from_txt = Stack::load_text(txt_path).unwrap();
        assert_eq!(from_txt.pop(), Value::Char('t'));
        assert_eq!(from_txt.pop(), Value::Str("mid".to_string()));
        assert_eq!(from_txt.pop(), Value::Int(1));

        s.save_binary(bin_path).unwrap();
        let mut from_bin = Stack::load_binary(bin_path).unwrap();
        assert_eq!(from_bin.pop(), Value::Char('t'));
        assert_eq!(from_bin.pop(), Value::Str("mid".to_string()));
        assert_eq!(from_bin.pop(), Value::Int(1));

        let _ = fs::remove_file(txt_path);
        let _ = fs::remove_file(bin_path);

        s.clear();
        assert_eq!(s.length(), 0);
    }

    #[test]
    fn value_parse_and_accessors() {
        assert_eq!(Value::default(), Value::Int(0));
        assert_eq!(Value::Int(42).kind(), 0);
        assert_eq!(Value::Int(42).as_int(), 42);
        assert_eq!(Value::Int(42).as_char(), '\0');
        assert_eq!(Value::Int(42).as_str(), "");
        assert_eq!(format!("{}", Value::Int(42)), "42");

        let s = Value::Str("hello".to_string());
        assert_eq!(s.kind(), 1);
        assert_eq!(s.as_str(), "hello");
        assert_eq!(s.as_int(), 0);
        assert_eq!(format!("{s}"), "hello");

        let c = Value::Char('Z');
        assert_eq!(c.kind(), 2);
        assert_eq!(c.as_char(), 'Z');
        assert_eq!(format!("{c}"), "Z");

        assert_eq!(Value::parse("i:77"), Value::Int(77));
        assert_eq!(Value::parse("i:bad"), Value::Str("i:bad".to_string()));
        assert_eq!(Value::parse("s:123"), Value::Str("123".to_string()));
        assert_eq!(Value::parse("c:a"), Value::Char('a'));
        assert_eq!(Value::parse("c:ab"), Value::Str("c:ab".to_string()));
        assert_eq!(Value::parse("x:1"), Value::Str("x:1".to_string()));
        assert_eq!(Value::parse("-5"), Value::Int(-5));
        assert_eq!(Value::parse("q"), Value::Char('q'));
        assert_eq!(Value::parse("word"), Value::Str("word".to_string()));
    }

    #[test]
    fn value_serialization_roundtrip_and_errors() {
        let items = [
            Value::Int(-12345),
            Value::Int(0),
            Value::Str(String::new()),
            Value::Str("hello world\nwith\ttabs".to_string()),
            Value::Char('A'),
            Value::Char('\n'),
        ];

        for orig in &items {
            let mut txt = Vec::new();
            orig.serialize_text(&mut txt).unwrap();
            let mut cur = Cursor::new(txt);
            let back = Value::deserialize_text(&mut cur).unwrap();
            assert_eq!(&back, orig);

            let mut bin = Vec::new();
            orig.serialize_binary(&mut bin).unwrap();
            let mut bcur = Cursor::new(bin);
            let bback = Value::deserialize_binary(&mut bcur).unwrap();
            assert_eq!(&bback, orig);
        }

        assert!(Value::deserialize_text(&mut Cursor::new(b"".as_slice())).is_err());
        assert!(Value::deserialize_text(&mut Cursor::new(b"X 1\n".as_slice())).is_err());
        assert!(Value::deserialize_text(&mut Cursor::new(b"I abc\n".as_slice())).is_err());
        assert!(Value::deserialize_text(&mut Cursor::new(b"C 99999999\n".as_slice())).is_err());
        assert!(Value::deserialize_text(&mut Cursor::new(b"S\n3 abc\n".as_slice())).is_err());
        assert!(Value::deserialize_text(&mut Cursor::new(b"S 5 hi".as_slice())).is_err());

        assert!(Value::deserialize_binary(&mut Cursor::new(b"".as_slice())).is_err());
        assert!(Value::deserialize_binary(&mut Cursor::new(b"\x09".as_slice())).is_err());
        assert!(Value::deserialize_binary(&mut Cursor::new(b"\x00\x01".as_slice())).is_err());
        assert!(Value::deserialize_binary(&mut Cursor::new(b"\x01\x05\x00\x00\x00hi".as_slice())).is_err());
        assert!(Value::deserialize_binary(&mut Cursor::new(b"\x02\xFF\xFF\xFF\xFF".as_slice())).is_err());
    }
}
