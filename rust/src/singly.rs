use std::fs::File;
use std::io::{self, BufRead, BufReader, Read, Write};
use std::ptr;

use crate::value::{read_bin_u32, read_text_count, write_bin_u32, Value};

struct Node {
    data: Value,
    next: *mut Node,
}

pub struct SinglyList {
    head: *mut Node,
    tail: *mut Node,
    size: usize,
}

impl Default for SinglyList {
    fn default() -> Self {
        Self::new()
    }
}

impl SinglyList {
    pub fn new() -> Self {
        SinglyList {
            head: ptr::null_mut(),
            tail: ptr::null_mut(),
            size: 0,
        }
    }

    fn new_node(x: Value) -> *mut Node {
        Box::into_raw(Box::new(Node {
            data: x,
            next: ptr::null_mut(),
        }))
    }

    pub fn push_front(&mut self, x: Value) {
        let n = Self::new_node(x);
        unsafe {
            (*n).next = self.head;
            self.head = n;
            if self.tail.is_null() {
                self.tail = n;
            }
        }
        self.size += 1;
    }

    pub fn push_back(&mut self, x: Value) {
        let n = Self::new_node(x);
        if self.tail.is_null() {
            self.head = n;
            self.tail = n;
        } else {
            unsafe {
                (*self.tail).next = n;
                self.tail = n;
            }
        }
        self.size += 1;
    }

    pub fn insert_before(&mut self, value: &Value, x: Value) {
        if self.head.is_null() {
            return;
        }
        unsafe {
            if (*self.head).data == *value {
                self.push_front(x);
                return;
            }
            let mut p = self.head;
            while !(*p).next.is_null() && (*(*p).next).data != *value {
                p = (*p).next;
            }
            if (*p).next.is_null() {
                return;
            }
            let n = Self::new_node(x);
            (*n).next = (*p).next;
            (*p).next = n;
            self.size += 1;
        }
    }

    pub fn insert_after(&mut self, value: &Value, x: Value) {
        unsafe {
            let mut p = self.head;
            while !p.is_null() && (*p).data != *value {
                p = (*p).next;
            }
            if p.is_null() {
                return;
            }
            let n = Self::new_node(x);
            (*n).next = (*p).next;
            (*p).next = n;
            if p == self.tail {
                self.tail = n;
            }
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
            drop(Box::from_raw(p));
            self.size -= 1;
            if self.head.is_null() {
                self.tail = ptr::null_mut();
            }
            ret
        }
    }

    pub fn pop_back(&mut self) -> Value {
        if self.head.is_null() {
            return Value::default();
        }
        unsafe {
            if self.head == self.tail {
                let ret = (*self.head).data.clone();
                drop(Box::from_raw(self.head));
                self.head = ptr::null_mut();
                self.tail = ptr::null_mut();
                self.size = 0;
                return ret;
            }
            let mut p = self.head;
            let ret = (*self.tail).data.clone();
            while (*p).next != self.tail {
                p = (*p).next;
            }
            drop(Box::from_raw(self.tail));
            self.tail = p;
            (*self.tail).next = ptr::null_mut();
            self.size -= 1;
            ret
        }
    }

    pub fn remove_before(&mut self, value: &Value) {
        unsafe {
            if self.head.is_null() || (*self.head).next.is_null() || (*self.head).data == *value {
                return;
            }
            if (*(*self.head).next).data == *value {
                self.pop_front();
                return;
            }
            let mut p = self.head;
            while !(*(*p).next).next.is_null() && (*(*(*p).next).next).data != *value {
                p = (*p).next;
            }
            if (*(*p).next).next.is_null() {
                return;
            }
            let q = (*p).next;
            (*p).next = (*q).next;
            drop(Box::from_raw(q));
            self.size -= 1;
        }
    }

    pub fn remove_after(&mut self, value: &Value) {
        unsafe {
            let mut p = self.head;
            while !p.is_null() && (*p).data != *value {
                p = (*p).next;
            }
            if p.is_null() || (*p).next.is_null() {
                return;
            }
            let q = (*p).next;
            (*p).next = (*q).next;
            if q == self.tail {
                self.tail = p;
            }
            drop(Box::from_raw(q));
            self.size -= 1;
        }
    }

    pub fn find(&self, x: &Value) -> bool {
        let mut p = self.head;
        while !p.is_null() {
            unsafe {
                if (*p).data == *x {
                    return true;
                }
                p = (*p).next;
            }
        }
        false
    }

    pub fn remove(&mut self, x: &Value) {
        if self.head.is_null() {
            return;
        }
        unsafe {
            if (*self.head).data == *x {
                self.pop_front();
                return;
            }
            let mut p = self.head;
            while !(*p).next.is_null() && (*(*p).next).data != *x {
                p = (*p).next;
            }
            if (*p).next.is_null() {
                return;
            }
            let q = (*p).next;
            (*p).next = (*q).next;
            if q == self.tail {
                self.tail = p;
            }
            drop(Box::from_raw(q));
            self.size -= 1;
        }
    }

    pub fn get(&self, index: i32) -> Value {
        if index < 0 || index >= self.size as i32 {
            return Value::default();
        }
        let mut p = self.head;
        for _ in 0..index {
            unsafe {
                p = (*p).next;
            }
        }
        unsafe { (*p).data.clone() }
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
        let mut list = SinglyList::new();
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
        let mut list = SinglyList::new();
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

impl Drop for SinglyList {
    fn drop(&mut self) {
        self.clear();
    }
}