use std::hint::black_box;
use std::io::Cursor;
use std::time::Instant;

use lab3::array::Array;
use lab3::chain_table::ChainTable;
use lab3::cuckoo_table::CuckooTable;
use lab3::doubly::DoublyList;
use lab3::hash_map_like::HashMapLike;
use lab3::queue::Queue;
use lab3::singly::SinglyList;
use lab3::stack::Stack;
use lab3::value::Value;

fn bench_key(i: u64) -> Value {
    let x = i.wrapping_mul(2_654_435_761) as u32;
    Value::Int(x as i32)
}

fn per_op_ns(start: Instant, ops: u64) -> f64 {
    start.elapsed().as_nanos() as f64 / ops as f64
}

fn bench_array() {
    let n = 50_000i32;
    let mut a = Array::new(4);
    let st = Instant::now();
    for i in 0..n {
        a.push_back(Value::Int(i));
    }
    let t_push = per_op_ns(st, n as u64);

    let mut acc = 0i64;
    let st = Instant::now();
    for i in 0..n {
        acc += i64::from(a.get(i).as_int());
    }
    black_box(acc);
    let t_get = per_op_ns(st, n as u64);

    let m = 2_000i32;
    let mut b = Array::new(4);
    let st = Instant::now();
    for i in 0..m {
        b.insert(0, Value::Int(i));
    }
    let t_ins = per_op_ns(st, m as u64);

    println!(
        "{:<16} | push_back: {:7.1} ns | get: {:6.1} ns | insert(0): {:8.1} ns",
        "Array", t_push, t_get, t_ins
    );
}

fn bench_singly() {
    let n = 50_000i32;
    let mut list = SinglyList::new();
    let st = Instant::now();
    for i in 0..n {
        list.push_back(Value::Int(i));
    }
    let t_push = per_op_ns(st, n as u64);

    let mut acc = 0i64;
    let st = Instant::now();
    for _ in 0..n {
        acc += i64::from(list.pop_front().as_int());
    }
    black_box(acc);
    let t_pop = per_op_ns(st, n as u64);

    println!(
        "{:<16} | push_back: {:7.1} ns | pop_front: {:6.1} ns",
        "SinglyList", t_push, t_pop
    );
}

fn bench_doubly() {
    let n = 50_000i32;
    let mut list = DoublyList::new();
    let st = Instant::now();
    for i in 0..n {
        list.push_back(Value::Int(i));
    }
    let t_push = per_op_ns(st, n as u64);

    let mut acc = 0i64;
    let st = Instant::now();
    for _ in 0..n {
        acc += i64::from(list.pop_back().as_int());
    }
    black_box(acc);
    let t_pop = per_op_ns(st, n as u64);

    println!(
        "{:<16} | push_back: {:7.1} ns | pop_back: {:6.1} ns",
        "DoublyList", t_push, t_pop
    );
}

fn bench_stack() {
    let n = 50_000i32;
    let mut s = Stack::new();
    let st = Instant::now();
    for i in 0..n {
        s.push(Value::Int(i));
    }
    let t_push = per_op_ns(st, n as u64);

    let mut acc = 0i64;
    let st = Instant::now();
    for _ in 0..n {
        acc += i64::from(s.pop().as_int());
    }
    black_box(acc);
    let t_pop = per_op_ns(st, n as u64);

    println!(
        "{:<16} | push:      {:7.1} ns | pop:     {:6.1} ns",
        "Stack", t_push, t_pop
    );
}

fn bench_queue() {
    let n = 50_000i32;
    let mut q = Queue::new();
    let st = Instant::now();
    for i in 0..n {
        q.push(Value::Int(i));
    }
    let t_push = per_op_ns(st, n as u64);

    let mut acc = 0i64;
    let st = Instant::now();
    for _ in 0..n {
        acc += i64::from(q.pop().as_int());
    }
    black_box(acc);
    let t_pop = per_op_ns(st, n as u64);

    println!(
        "{:<16} | push:      {:7.1} ns | pop:     {:6.1} ns",
        "Queue", t_push, t_pop
    );
}

fn bench_hash_tables() {
    let n = 32_768u64;
    let mut chain = ChainTable::with_capacity(65_536, false);
    let st = Instant::now();
    for i in 0..n {
        chain.put(bench_key(i), Value::Int(i as i32));
    }
    let c_ins = per_op_ns(st, n);

    chain.reset_probes();
    let mut hits = 0u64;
    let st = Instant::now();
    for i in 0..n {
        if chain.get(&bench_key(i)).is_some() {
            hits += 1;
        }
    }
    black_box(hits);
    let c_hit = per_op_ns(st, n);
    let c_probes_hit = chain.probe_count() as f64 / n as f64;

    chain.reset_probes();
    let mut misses = 0u64;
    let st = Instant::now();
    for i in n..(2 * n) {
        if chain.get(&bench_key(i)).is_some() {
            misses += 1;
        }
    }
    black_box(misses);
    let c_miss = per_op_ns(st, n);
    let c_probes_miss = chain.probe_count() as f64 / n as f64;

    println!(
        "{:<16} | put:       {:7.1} ns | hit:     {:6.1} ns ({:.2} pr) | miss: {:6.1} ns ({:.2} pr)",
        "ChainTable", c_ins, c_hit, c_probes_hit, c_miss, c_probes_miss
    );

    let cn = 20_000u64;
    let mut cuckoo = CuckooTable::with_capacity(32_768);
    let st = Instant::now();
    for i in 0..cn {
        cuckoo.put(bench_key(i), Value::Int(i as i32));
    }
    let k_ins = per_op_ns(st, cn);

    cuckoo.reset_probes();
    let mut khits = 0u64;
    let st = Instant::now();
    for i in 0..cn {
        if cuckoo.get(&bench_key(i)).is_some() {
            khits += 1;
        }
    }
    black_box(khits);
    let k_hit = per_op_ns(st, cn);
    let k_probes_hit = cuckoo.probe_count() as f64 / cn as f64;

    cuckoo.reset_probes();
    let mut kmisses = 0u64;
    let st = Instant::now();
    for i in cn..(2 * cn) {
        if cuckoo.get(&bench_key(i)).is_some() {
            kmisses += 1;
        }
    }
    black_box(kmisses);
    let k_miss = per_op_ns(st, cn);
    let k_probes_miss = cuckoo.probe_count() as f64 / cn as f64;

    println!(
        "{:<16} | put:       {:7.1} ns | hit:     {:6.1} ns ({:.2} pr) | miss: {:6.1} ns ({:.2} pr)",
        "CuckooTable", k_ins, k_hit, k_probes_hit, k_miss, k_probes_miss
    );
}

fn bench_serialization() {
    let n = 10_000i32;
    let mut a = Array::new(n);
    for i in 0..n {
        a.push_back(Value::Int(i));
    }

    let mut txt = Vec::new();
    let st = Instant::now();
    a.serialize_text(&mut txt).unwrap();
    let t_ser_txt = per_op_ns(st, n as u64);

    let st = Instant::now();
    let a_txt = Array::deserialize_text(&mut Cursor::new(&txt)).unwrap();
    black_box(a_txt.length());
    let t_des_txt = per_op_ns(st, n as u64);

    let mut bin = Vec::new();
    let st = Instant::now();
    a.serialize_binary(&mut bin).unwrap();
    let t_ser_bin = per_op_ns(st, n as u64);

    let st = Instant::now();
    let a_bin = Array::deserialize_binary(&mut Cursor::new(&bin)).unwrap();
    black_box(a_bin.length());
    let t_des_bin = per_op_ns(st, n as u64);

    println!(
        "{:<16} | ser:       {:7.1} ns | des:     {:6.1} ns | bytes: {}",
        "Text (Array)", t_ser_txt, t_des_txt, txt.len()
    );
    println!(
        "{:<16} | ser:       {:7.1} ns | des:     {:6.1} ns | bytes: {}",
        "Binary (Array)", t_ser_bin, t_des_bin, bin.len()
    );
}

fn main() {
    bench_array();
    bench_singly();
    bench_doubly();
    bench_stack();
    bench_queue();
    bench_hash_tables();
    bench_serialization();
}
