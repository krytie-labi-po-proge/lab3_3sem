use std::fs::File;
use std::io::{self, BufRead, BufReader, Read, Write};
use std::ptr;

use crate::value::{read_bin_u32, read_text_count, write_bin_u32, Value};

struct Node {
    data: Value,
    prev: *mut Node,
    next: *mut Node,
}

pub struct DoublyList {
    head: *mut Node,
    tail: *mut Node,
    size: usize,
}

impl Default for DoublyList {
    fn default() -> Self {
        Self::new()
    }
}

impl DoublyList {
    pub fn new() -> Self {
        DoublyList {
            head: ptr::null_mut(),
            tail: ptr::null_mut(),
            size: 0,
        }
    }

    fn new_node(x: Value) -> *mut Node {
        Box::into_raw(Box::new(Node {
            data: x,
            prev: ptr::null_mut(),
            next: ptr::null_mut(),
        }))
    }

    pub fn push_front(&mut self, x: Value) {
        let n = Self::new_node(x);
        unsafe {
            (*n).next = self.head;
            if !self.head.is_null() {
                (*self.head).prev = n;
            } else {
                self.tail = n;
            }
            self.head = n;
        }
        self.size += 1;
    }

    pub fn push_back(&mut self, x: Value) {
        let n = Self::new_node(x);
        unsafe {
            (*n).prev = self.tail;
            if !self.tail.is_null() {
                (*self.tail).next = n;
            } else {
                self.head = n;
            }
            self.tail = n;
        }
        self.size += 1;
    }

    fn find_node(&self, x: &Value) -> *mut Node {
        let mut p = self.head;
        while !p.is_null() {
            unsafe {
                if (*p).data == *x {
                    return p;
                }
                p = (*p).next;
            }
        }
        ptr::null_mut()
    }

    pub fn insert_before(&mut self, value: &Value, x: Value) {
        let p = self.find_node(value);
        if p.is_null() {
            return;
        }
        unsafe {
            if p == self.head {
                self.push_front(x);
                return;
            }
            let n = Self::new_node(x);
            (*n).prev = (*p).prev;
            (*n).next = p;
            (*(*p).prev).next = n;
            (*p).prev = n;
            self.size += 1;
        }
    }

    pub fn insert_after(&mut self, value: &Value, x: Value) {
        let p = self.find_node(value);
        if p.is_null() {
            return;
        }
        unsafe {
            if p == self.tail {
                self.push_back(x);
                return;
            }
            let n = Self::new_node(x);
            (*n).prev = p;
            (*n).next = (*p).next;
            (*(*p).next).prev = n;
            (*p).next = n;
            self.size += 1;
        }
    }

    pub fn pop_front(&mut self) -> Value {
        if self.head.is_null() {
            return Value::default();
        }
        unsafe {
            let p = self.head;
            let ret = (*p).data.clone();
            self.head = (*p).next;
            if !self.head.is_null() {
                (*self.head).prev = ptr::null_mut();
            } else {
                self.tail = ptr::null_mut();
            }
            drop(Box::from_raw(p));
            self.size -= 1;
            ret
        }
    }

    pub fn pop_back(&mut self) -> Value {
        if self.tail.is_null() {
            return Value::default();
        }
        unsafe {
            let p = self.tail;
            let ret = (*p).data.clone();
            self.tail = (*p).prev;
            if !self.tail.is_null() {
                (*self.tail).next = ptr::null_mut();
            } else {
                self.head = ptr::null_mut();
            }
            drop(Box::from_raw(p));
            self.size -= 1;
            ret
        }
    }

    pub fn remove(&mut self, x: &Value) {
        let p = self.find_node(x);
        if p.is_null() {
            return;
        }
        unsafe {
            if p == self.head {
                self.pop_front();
                return;
            }
            if p == self.tail {
                self.pop_back();
                return;
            }
            (*(*p).prev).next = (*p).next;
            (*(*p).next).prev = (*p).prev;
            drop(Box::from_raw(p));
            self.size -= 1;
        }
    }

    pub fn remove_before(&mut self, value: &Value) {
        let p = self.find_node(value);
        if p.is_null() {
            return;
        }
        unsafe {
            let q = (*p).prev;
            if q.is_null() {
                return;
            }
            if q == self.head {
                self.pop_front();
                return;
            }
            (*(*q).prev).next = p;
            (*p).prev = (*q).prev;
            drop(Box::from_raw(q));
            self.size -= 1;
        }
    }

    pub fn remove_after(&mut self, value: &Value) {
        let p = self.find_node(value);
        if p.is_null() {
            return;
        }
        unsafe {
            let q = (*p).next;
            if q.is_null() {
                return;
            }
            if q == self.tail {
                self.pop_back();
                return;
            }
            (*p).next = (*q).next;
            (*(*q).next).prev = p;
            drop(Box::from_raw(q));
            self.size -= 1;
        }
    }

    pub fn find(&self, x: &Value) -> bool {
        !self.find_node(x).is_null()
    }

    pub fn get(&self, index: i32) -> Value {
        if index < 0 || index >= self.size as i32 {
            return Value::default();
        }
        let idx = index as usize;
        if idx < self.size / 2 {
            let mut p = self.head;
            for _ in 0..idx {
                unsafe {
                    p = (*p).next;
                }
            }
            unsafe { (*p).data.clone() }
        } else {
            let mut p = self.tail;
            for _ in (idx + 1)..self.size {
                unsafe {
                    p = (*p).prev;
                }
            }
            unsafe { (*p).data.clone() }
        }
    }

    pub fn length(&self) -> i32 {
        self.size as i32
    }

    pub fn print(&self) {
        let mut p = self.head;
        while !p.is_null() {
            unsafe {
                print!("{} ", (*p).data);
                p = (*p).next;
            }
        }
        println!();
    }

    pub fn print_reverse(&self) {
        let mut p = self.tail;
        while !p.is_null() {
            unsafe {
                print!("{} ", (*p).data);
                p = (*p).prev;
            }
        }
        println!();
    }

    pub fn clear(&mut self) {
        while !self.head.is_null() {
            self.pop_front();
        }
    }

    pub fn serialize_text<W: Write>(&self, out: &mut W) -> io::Result<()> {
        writeln!(out, "{}", self.size)?;
        let mut p = self.head;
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
        let mut list = DoublyList::new();
        for _ in 0..count {
            let v = Value::deserialize_text(input)?;
            list.push_back(v);
        }
        Ok(list)
    }

    pub fn serialize_binary<W: Write>(&self, out: &mut W) -> io::Result<()> {
        write_bin_u32(out, self.size)?;
        let mut p = self.head;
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
        let mut list = DoublyList::new();
        for _ in 0..count {
            let v = Value::deserialize_binary(input)?;
            list.push_back(v);
        }
        Ok(list)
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

impl Drop for DoublyList {
    fn drop(&mut self) {
        self.clear();
    }
}
