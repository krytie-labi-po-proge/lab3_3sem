use std::fs::File;
use std::io::{self, BufRead, BufReader, Read, Write};

use crate::array::Array;
use crate::hash_map_like::HashMapLike;
use crate::hashing::hash_seeded;
use crate::value::{read_bin_u32, read_text_count, write_bin_u32, Value};

pub struct ChainTable {
    heads: Array,
    keys: Array,
    vals: Array,
    next: Array,
    buckets: i32,
    free_node: i32,
    size: usize,
    auto_resize: bool,
    probes: u64,
}

impl Default for ChainTable {
    fn default() -> Self {
        Self::new()
    }
}

impl ChainTable {
    pub fn new() -> Self {
        Self::with_capacity(16, true)
    }

    pub fn with_capacity(buckets_in: i32, auto_resize: bool) -> Self {
        let buckets = if buckets_in < 4 { 4 } else { buckets_in };
        let mut table = ChainTable {
            heads: Array::new(buckets),
            keys: Array::new(16),
            vals: Array::new(16),
            next: Array::new(16),
            buckets,
            free_node: -1,
            size: 0,
            auto_resize,
            probes: 0,
        };
        table.fill_heads(buckets);
        table
    }

    fn fill_heads(&mut self, n: i32) {
        self.heads.clear();
        for _ in 0..n {
            self.heads.push_back(Value::Int(-1));
        }
    }

    fn bucket(&self, k: &Value) -> i32 {
        (hash_seeded(k, 0) % (self.buckets as u64)) as i32
    }

    fn find_node(&mut self, k: &Value) -> i32 {
        let b = self.bucket(k);
        let mut idx = self.heads.get(b).as_int();
        while idx != -1 {
            self.probes += 1;
            if self.keys.get(idx) == *k {
                return idx;
            }
            idx = self.next.get(idx).as_int();
        }
        -1
    }

    fn alloc(&mut self, k: Value, v: Value) -> i32 {
        if self.free_node != -1 {
            let s = self.free_node;
            self.free_node = self.next.get(s).as_int();
            self.keys.set(s, k);
            self.vals.set(s, v);
            return s;
        }
        let s = self.keys.length();
        self.keys.push_back(k);
        self.vals.push_back(v);
        self.next.push_back(Value::Int(-1));
        s
    }

    fn grow(&mut self) {
        let mut nodes = Array::new(16);
        for b in 0..self.buckets {
            let mut idx = self.heads.get(b).as_int();
            while idx != -1 {
                nodes.push_back(Value::Int(idx));
                idx = self.next.get(idx).as_int();
            }
        }
        self.buckets *= 2;
        self.fill_heads(self.buckets);
        for i in 0..nodes.length() {
            let idx = nodes.get(i).as_int();
            let k = self.keys.get(idx);
            let b = self.bucket(&k);
            let prev_head = self.heads.get(b);
            self.next.set(idx, prev_head);
            self.heads.set(b, Value::Int(idx));
        }
    }

    pub fn contains(&mut self, k: &Value) -> bool {
        self.find_node(k) != -1
    }

    pub fn bucket_count(&self) -> i32 {
        self.buckets
    }

    pub fn probe_count(&self) -> u64 {
        self.probes
    }

    pub fn reset_probes(&mut self) {
        self.probes = 0;
    }

    pub fn clear(&mut self) {
        self.keys.clear();
        self.vals.clear();
        self.next.clear();
        self.free_node = -1;
        self.size = 0;
        self.probes = 0;
        self.fill_heads(self.buckets);
    }

    pub fn longest_chain(&self) -> i32 {
        let mut best = 0;
        for b in 0..self.buckets {
            let mut chain_len = 0;
            let mut idx = self.heads.get(b).as_int();
            while idx != -1 {
                chain_len += 1;
                idx = self.next.get(idx).as_int();
            }
            if chain_len > best {
                best = chain_len;
            }
        }
        best
    }

    pub fn print(&self) {
        for b in 0..self.buckets {
            let mut idx = self.heads.get(b).as_int();
            while idx != -1 {
                print!("{}:{} ", self.keys.get(idx), self.vals.get(idx));
                idx = self.next.get(idx).as_int();
            }
        }
        println!();
    }

    pub fn serialize_text<W: Write>(&self, out: &mut W) -> io::Result<()> {
        writeln!(out, "{}", self.size)?;
        for b in 0..self.buckets {
            let mut idx = self.heads.get(b).as_int();
            while idx != -1 {
                self.keys.get(idx).serialize_text(out)?;
                self.vals.get(idx).serialize_text(out)?;
                idx = self.next.get(idx).as_int();
            }
        }
        Ok(())
    }

    pub fn deserialize_text<R: BufRead>(input: &mut R) -> io::Result<Self> {
        let count = read_text_count(input)?;
        let mut table = ChainTable::with_capacity(16, true);
        for _ in 0..count {
            let k = Value::deserialize_text(input)?;
            let v = Value::deserialize_text(input)?;
            table.put(k, v);
        }
        Ok(table)
    }

    pub fn serialize_binary<W: Write>(&self, out: &mut W) -> io::Result<()> {
        write_bin_u32(out, self.size)?;
        for b in 0..self.buckets {
            let mut idx = self.heads.get(b).as_int();
            while idx != -1 {
                self.keys.get(idx).serialize_binary(out)?;
                self.vals.get(idx).serialize_binary(out)?;
                idx = self.next.get(idx).as_int();
            }
        }
        Ok(())
    }

    pub fn deserialize_binary<R: Read>(input: &mut R) -> io::Result<Self> {
        let count = read_bin_u32(input)?;
        let mut table = ChainTable::with_capacity(16, true);
        for _ in 0..count {
            let k = Value::deserialize_binary(input)?;
            let v = Value::deserialize_binary(input)?;
            table.put(k, v);
        }
        Ok(table)
    }

    pub fn save_text(&self, filename: &str) -> io::Result<()> {
        let mut file = File::create(filename)?;
        self.serialize_text(&mut file)
    }

    pub fn load_text(filename: &str) -> io::Result<Self> {
        let file = File::open(filename)?;
        let mut reader = BufReader::new(file);
        Self::deserialize_text(&mut reader)
    }

    pub fn save_binary(&self, filename: &str) -> io::Result<()> {
        let mut file = File::create(filename)?;
        self.serialize_binary(&mut file)
    }

    pub fn load_binary(filename: &str) -> io::Result<Self> {
        let mut file = File::open(filename)?;
        Self::deserialize_binary(&mut file)
    }
}

impl HashMapLike for ChainTable {
    fn put(&mut self, k: Value, v: Value) {
        let idx = self.find_node(&k);
        if idx != -1 {
            self.vals.set(idx, v);
            return;
        }
        let b = self.bucket(&k);
        let slot = self.alloc(k, v);
        let head = self.heads.get(b);
        self.next.set(slot, head);
        self.heads.set(b, Value::Int(slot));
        self.size += 1;
        if self.auto_resize && self.size > self.buckets as usize {
            self.grow();
        }
    }

    fn get(&mut self, k: &Value) -> Option<Value> {
        let idx = self.find_node(k);
        if idx == -1 {
            None
        } else {
            Some(self.vals.get(idx))
        }
    }

    fn remove(&mut self, k: &Value) -> bool {
        let b = self.bucket(k);
        let mut prev = -1;
        let mut idx = self.heads.get(b).as_int();
        while idx != -1 {
            self.probes += 1;
            if self.keys.get(idx) == *k {
                let nx = self.next.get(idx).as_int();
                if prev == -1 {
                    self.heads.set(b, Value::Int(nx));
                } else {
                    self.next.set(prev, Value::Int(nx));
                }
                self.next.set(idx, Value::Int(self.free_node));
                self.free_node = idx;
                self.keys.set(idx, Value::default());
                self.vals.set(idx, Value::default());
                self.size -= 1;
                return true;
            }
            prev = idx;
            idx = self.next.get(idx).as_int();
        }
        false
    }

    fn len(&self) -> usize {
        self.size
    }
}
