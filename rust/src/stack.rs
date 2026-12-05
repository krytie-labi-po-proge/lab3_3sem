use std::fs::File;
use std::io::{self, BufRead, BufReader, Read, Write};
use std::ptr;

use crate::value::{read_bin_u32, read_text_count, write_bin_u32, Value};

struct Node {
    data: Value,
    next: *mut Node,
}

pub struct Stack {
    top_node: *mut Node,
    size: usize,
}

impl Default for Stack {
    fn default() -> Self {
        Self::new()
    }
}

impl Stack {
    pub fn new() -> Self {
        Stack {
            top_node: ptr::null_mut(),
            size: 0,
        }
    }

    pub fn push(&mut self, x: Value) {
        let n = Box::into_raw(Box::new(Node {
            data: x,
            next: self.top_node,
        }));
        self.top_node = n;
        self.size += 1;
    }

    pub fn pop(&mut self) -> Value {
        if self.top_node.is_null() {
            return Value::default();
        }
        unsafe {
            let p = self.top_node;
            let x = (*p).data.clone();
            self.top_node = (*p).next;
            drop(Box::from_raw(p));
            self.size -= 1;
            x
        }
    }

    pub fn top(&self) -> Value {
        if self.top_node.is_null() {
            Value::default()
        } else {
            unsafe { (*self.top_node).data.clone() }
        }
    }

    pub fn length(&self) -> i32 {
        self.size as i32
    }

    pub fn print(&self) {
        let mut p = self.top_node;
        while !p.is_null() {
            unsafe {
                print!("{} ", (*p).data);
                p = (*p).next;
            }
        }
        println!();
    }

    pub fn clear(&mut self) {
        while !self.top_node.is_null() {
            self.pop();
        }
    }

    fn collect_bottom_to_top(&self) -> Vec<Value> {
        let mut items = Vec::with_capacity(self.size);
        let mut p = self.top_node;
        while !p.is_null() {
            unsafe {
                items.push((*p).data.clone());
                p = (*p).next;
            }
        }
        items.reverse();
        items
    }

    pub fn serialize_text<W: Write>(&self, out: &mut W) -> io::Result<()> {
        writeln!(out, "{}", self.size)?;
        for v in self.collect_bottom_to_top() {
            v.serialize_text(out)?;
        }
        Ok(())
    }

    pub fn deserialize_text<R: BufRead>(input: &mut R) -> io::Result<Self> {
        let count = read_text_count(input)?;
        let mut s = Stack::new();
        for _ in 0..count {
            let v = Value::deserialize_text(input)?;
            s.push(v);
        }
        Ok(s)
    }

    pub fn serialize_binary<W: Write>(&self, out: &mut W) -> io::Result<()> {
        write_bin_u32(out, self.size)?;
        for v in self.collect_bottom_to_top() {
            v.serialize_binary(out)?;
        }
        Ok(())
    }

    pub fn deserialize_binary<R: Read>(input: &mut R) -> io::Result<Self> {
        let count = read_bin_u32(input)?;
        let mut s = Stack::new();
        for _ in 0..count {
            let v = Value::deserialize_binary(input)?;
            s.push(v);
        }
        Ok(s)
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

impl Drop for Stack {
    fn drop(&mut self) {
        self.clear();
    }
}