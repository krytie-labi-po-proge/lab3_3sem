use std::fs::File;
use std::io::{self, BufRead, BufReader, Read, Write};
use std::ptr;

use crate::value::{read_bin_u32, read_text_count, write_bin_u32, Value};

struct Node {
    data: Value,
    next: *mut Node,
}

pub struct Queue {
    first: *mut Node,
    last: *mut Node,
    size: usize,
}

impl Default for Queue {
    fn default() -> Self {
        Self::new()
    }
}

impl Queue {
    pub fn new() -> Self {
        Queue {
            first: ptr::null_mut(),
            last: ptr::null_mut(),
            size: 0,
        }
    }

    pub fn push(&mut self, x: Value) {
        let n = Box::into_raw(Box::new(Node {
            data: x,
            next: ptr::null_mut(),
        }));
        if self.last.is_null() {
            self.first = n;
            self.last = n;
        } else {
            unsafe {
                (*self.last).next = n;
                self.last = n;
            }
        }
        self.size += 1;
    }

    pub fn pop(&mut self) -> Value {
        if self.first.is_null() {
            return Value::default();
        }
        unsafe {
            let p = self.first;
            let x = (*p).data.clone();
            self.first = (*p).next;
            if self.first.is_null() {
                self.last = ptr::null_mut();
            }
            drop(Box::from_raw(p));
            self.size -= 1;
            x
        }
    }

    pub fn front(&self) -> Value {
        if self.first.is_null() {
            Value::default()
        } else {
            unsafe { (*self.first).data.clone() }
        }
    }

    pub fn length(&self) -> i32 {
        self.size as i32
    }

    pub fn print(&self) {
        let mut p = self.first;
        while !p.is_null() {
            unsafe {
                print!("{} ", (*p).data);
                p = (*p).next;
            }
        }
        println!();
    }

    pub fn clear(&mut self) {
        while !self.first.is_null() {
            self.pop();
        }
    }

    pub fn serialize_text<W: Write>(&self, out: &mut W) -> io::Result<()> {
        writeln!(out, "{}", self.size)?;
        let mut p = self.first;
        while !p.is_null() {
            unsafe {
                (*p).data.serialize_text(out)?;
                p = (*p).next;
            }
        }
        Ok(())
    }

    pub fn deserialize_text<R: BufRead>(input: &mut R) -> io::Result<Self> {
        let count = read_text_count(input)?;
        let mut q = Queue::new();
        for _ in 0..count {
            let v = Value::deserialize_text(input)?;
            q.push(v);
        }
        Ok(q)
    }

    pub fn serialize_binary<W: Write>(&self, out: &mut W) -> io::Result<()> {
        write_bin_u32(out, self.size)?;
        let mut p = self.first;
        while !p.is_null() {
            unsafe {
                (*p).data.serialize_binary(out)?;
                p = (*p).next;
            }
        }
        Ok(())
    }

    pub fn deserialize_binary<R: Read>(input: &mut R) -> io::Result<Self> {
        let count = read_bin_u32(input)?;
        let mut q = Queue::new();
        for _ in 0..count {
            let v = Value::deserialize_binary(input)?;
            q.push(v);
        }
        Ok(q)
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

impl Drop for Queue {
    fn drop(&mut self) {
        self.clear();
    }
}
