use std::fs::File;
use std::io::{self, BufRead, BufReader, Read, Write};

use crate::array::Array;
use crate::hash_map_like::HashMapLike;
use crate::hashing::{hash_seeded, mix};
use crate::value::{read_bin_u32, read_text_count, write_bin_u32, Value};

const MAX_KICKS: usize = 128;
const DEFAULT_SEED1: u64 = 0x9E37_79B9_7F4A_7C15;
const DEFAULT_SEED2: u64 = 0xC2B2_AE3D_27D4_EB4F;

pub struct CuckooTable {
    k1: Array,
    v1: Array,
    k2: Array,
    v2: Array,
    m: i32,
    empty_key: Value,
    seed1: u64,
    seed2: u64,
    size: usize,
    probes: u64,
    kicks: u64,
    rehashes: u32,
}

impl Default for CuckooTable {
    fn default() -> Self {
        Self::new()
    }
}

impl CuckooTable {
    pub fn new() -> Self {
        Self::with_seeds(16, DEFAULT_SEED1, DEFAULT_SEED2)
    }

    pub fn with_capacity(m_in: i32) -> Self {
        Self::with_seeds(m_in, DEFAULT_SEED1, DEFAULT_SEED2)
    }

    pub fn with_seeds(m_in: i32, s1: u64, s2: u64) -> Self {
        let m = if m_in < 4 { 4 } else { m_in };
        let empty_key = Value::Str("\0empty".to_string());
        let mut table = CuckooTable {
            k1: Array::new(m),
            v1: Array::new(m),
            k2: Array::new(m),
            v2: Array::new(m),
            m,
            empty_key,
            seed1: s1,
            seed2: s2,
            size: 0,
            probes: 0,
            kicks: 0,
            rehashes: 0,
        };
        table.reset();
        table
    }

    fn fill(a: &mut Array, n: i32, x: &Value) {
        a.clear();
        for _ in 0..n {
            a.push_back(x.clone());
        }
    }

    fn h1(&self, k: &Value) -> i32 {
        (hash_seeded(k, self.seed1) % (self.m as u64)) as i32
    }

    fn h2(&self, k: &Value) -> i32 {
        (hash_seeded(k, self.seed2) % (self.m as u64)) as i32
    }

    fn reset(&mut self) {
        let m = self.m;
        let empty = self.empty_key.clone();
        Self::fill(&mut self.k1, m, &empty);
        Self::fill(&mut self.k2, m, &empty);
        Self::fill(&mut self.v1, m, &Value::default());
        Self::fill(&mut self.v2, m, &Value::default());
        self.size = 0;
    }

    fn rebuild(&mut self, pk: Value, pv: Value) {
        let mut ks = Array::new(16);
        let mut vs = Array::new(16);
        for i in 0..self.m {
            let a = self.k1.get(i);
            if a != self.empty_key {
                ks.push_back(a);
                vs.push_back(self.v1.get(i));
            }
            let b = self.k2.get(i);
            if b != self.empty_key {
                ks.push_back(b);
                vs.push_back(self.v2.get(i));
            }
        }
        ks.push_back(pk);
        vs.push_back(pv);

        let total = ks.length() as usize;
        while total * 5 > (self.m as usize) * 4 {
            self.m *= 2;
        }

        let mut attempt = 0u32;
        loop {
            attempt += 1;
            self.rehashes += 1;
            if attempt % 3 == 0 {
                self.m *= 2;
            }
            self.seed1 = mix(self.seed1.wrapping_add(0x9E37_79B9_7F4A_7C15));
            self.seed2 = mix(self.seed2.wrapping_add(0xD1B5_4A32_D192_ED03));
            self.reset();
            let mut ok = true;
            for i in 0..ks.length() {
                if self.try_insert(ks.get(i), vs.get(i)).is_err() {
                    ok = false;
                    break;
                }
            }
            if ok {
                return;
            }
        }
    }

    pub fn contains(&mut self, k: &Value) -> bool {
        self.get(k).is_some()
    }

    pub fn try_insert(&mut self, mut k: Value, mut v: Value) -> Result<(), (Value, Value)> {
        let i = self.h1(&k);
        if self.k1.get(i) == k {
            self.v1.set(i, v);
            return Ok(());
        }
        let j = self.h2(&k);
        if self.k2.get(j) == k {
            self.v2.set(j, v);
            return Ok(());
        }
        let mut first = true;
        for _ in 0..MAX_KICKS {
            if first {
                let p = self.h1(&k);
                let old_k = self.k1.get(p);
                let old_v = self.v1.get(p);
                self.k1.set(p, k);
                self.v1.set(p, v);
                if old_k == self.empty_key {
                    self.size += 1;
                    return Ok(());
                }
                k = old_k;
                v = old_v;
            } else {
                let p = self.h2(&k);
                let old_k = self.k2.get(p);
                let old_v = self.v2.get(p);
                self.k2.set(p, k);
                self.v2.set(p, v);
                if old_k == self.empty_key {
                    self.size += 1;
                    return Ok(());
                }
                k = old_k;
                v = old_v;
            }
            self.kicks += 1;
            first = !first;
        }
        Err((k, v))
    }

    pub fn capacity(&self) -> usize {
        2 * (self.m as usize)
    }

    pub fn probe_count(&self) -> u64 {
        self.probes
    }

    pub fn reset_probes(&mut self) {
        self.probes = 0;
    }

    pub fn kick_count(&self) -> u64 {
        self.kicks
    }

    pub fn rehash_count(&self) -> u32 {
        self.rehashes
    }

    pub fn clear(&mut self) {
        self.reset();
        self.probes = 0;
        self.kicks = 0;
        self.rehashes = 0;
    }

    pub fn print(&self) {
        for i in 0..self.m {
            let a = self.k1.get(i);
            if a != self.empty_key {
                print!("{}:{} ", a, self.v1.get(i));
            }
            let b = self.k2.get(i);
            if b != self.empty_key {
                print!("{}:{} ", b, self.v2.get(i));
            }
        }
        println!();
    }

    pub fn serialize_text<W: Write>(&self, out: &mut W) -> io::Result<()> {
        writeln!(out, "{}", self.size)?;
        for i in 0..self.m {
            let a = self.k1.get(i);
            if a != self.empty_key {
                a.serialize_text(out)?;
                self.v1.get(i).serialize_text(out)?;
            }
            let b = self.k2.get(i);
            if b != self.empty_key {
                b.serialize_text(out)?;
                self.v2.get(i).serialize_text(out)?;
            }
        }
        Ok(())
    }

    pub fn deserialize_text<R: BufRead>(input: &mut R) -> io::Result<Self> {
        let count = read_text_count(input)?;
        let mut table = CuckooTable::new();
        for _ in 0..count {
            let k = Value::deserialize_text(input)?;
            let v = Value::deserialize_text(input)?;
            table.put(k, v);
        }
        Ok(table)
    }

    pub fn serialize_binary<W: Write>(&self, out: &mut W) -> io::Result<()> {
        write_bin_u32(out, self.size)?;
        for i in 0..self.m {
            let a = self.k1.get(i);
            if a != self.empty_key {
                a.serialize_binary(out)?;
                self.v1.get(i).serialize_binary(out)?;
            }
            let b = self.k2.get(i);
            if b != self.empty_key {
                b.serialize_binary(out)?;
                self.v2.get(i).serialize_binary(out)?;
            }
        }
        Ok(())
    }

    pub fn deserialize_binary<R: Read>(input: &mut R) -> io::Result<Self> {
        let count = read_bin_u32(input)?;
        let mut table = CuckooTable::new();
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

impl HashMapLike for CuckooTable {
    fn put(&mut self, k: Value, v: Value) {
        if let Err((pk, pv)) = self.try_insert(k, v) {
            self.rebuild(pk, pv);
        }
    }

    fn get(&mut self, k: &Value) -> Option<Value> {
        let i = self.h1(k);
        self.probes += 1;
        if self.k1.get(i) == *k {
            return Some(self.v1.get(i));
        }
        let j = self.h2(k);
        self.probes += 1;
        if self.k2.get(j) == *k {
            return Some(self.v2.get(j));
        }
        None
    }

    fn remove(&mut self, k: &Value) -> bool {
        let i = self.h1(k);
        if self.k1.get(i) == *k {
            self.k1.set(i, self.empty_key.clone());
            self.v1.set(i, Value::default());
            self.size -= 1;
            return true;
        }
        let j = self.h2(k);
        if self.k2.get(j) == *k {
            self.k2.set(j, self.empty_key.clone());
            self.v2.set(j, Value::default());
            self.size -= 1;
            return true;
        }
        false
    }

    fn len(&self) -> usize {
        self.size
    }
}