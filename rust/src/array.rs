use std::alloc::{alloc, dealloc, Layout};
use std::fs::File;
use std::io::{self, BufRead, BufReader, Read, Write};
use std::ptr;

use crate::value::{read_bin_u32, read_text_count, write_bin_u32, Value};

pub struct Array {
    data: *mut Value,
    size: usize,
    capacity: usize,
}

impl Default for Array {
    fn default() -> Self {
        Self::new(4)
    }
}

impl Array {
    pub fn new(c: i32) -> Self {
        let cap = if c > 0 { c as usize } else { 1 };
        let layout = Layout::array::<Value>(cap).unwrap();
        let data = unsafe { alloc(layout) as *mut Value };
        Array {
            data,
            size: 0,
            capacity: cap,
        }
    }

    fn resize(&mut self, c: usize) {
        let new_layout = Layout::array::<Value>(c).unwrap();
        let new_data = unsafe { alloc(new_layout) as *mut Value };
        unsafe {
            for i in 0..self.size {
                let v = ptr::read(self.data.add(i));
                ptr::write(new_data.add(i), v);
            }
            let old_layout = Layout::array::<Value>(self.capacity).unwrap();
            dealloc(self.data as *mut u8, old_layout);
        }
        self.data = new_data;
        self.capacity = c;
    }

    pub fn push_back(&mut self, x: Value) {
        if self.size == self.capacity {
            self.resize(self.capacity * 2);
        }
        unsafe {
            ptr::write(self.data.add(self.size), x);
        }
        self.size += 1;
    }

    pub fn insert(&mut self, index: i32, x: Value) {
        if index < 0 || index > self.size as i32 {
            return;
        }
        let idx = index as usize;
        if self.size == self.capacity {
            self.resize(self.capacity * 2);
        }
        unsafe {
            let mut i = self.size;
            while i > idx {
                let v = ptr::read(self.data.add(i - 1));
                ptr::write(self.data.add(i), v);
                i -= 1;
            }
            ptr::write(self.data.add(idx), x);
        }
        self.size += 1;
    }

    pub fn get(&self, index: i32) -> Value {
        if index < 0 || index >= self.size as i32 {
            return Value::default();
        }
        unsafe { (*self.data.add(index as usize)).clone() }
    }

    pub fn set(&mut self, index: i32, x: Value) {
        if index >= 0 && index < self.size as i32 {
            unsafe {
                let p = self.data.add(index as usize);
                ptr::drop_in_place(p);
                ptr::write(p, x);
            }
        }
    }

    pub fn remove(&mut self, index: i32) {
        if index < 0 || index >= self.size as i32 {
            return;
        }
        let idx = index as usize;
        unsafe {
            ptr::drop_in_place(self.data.add(idx));
            ptr::copy(self.data.add(idx + 1), self.data.add(idx), self.size - idx - 1);
        }
        self.size -= 1;
    }

    pub fn length(&self) -> i32 {
        self.size as i32
    }

    pub fn print(&self) {
        for i in 0..self.size {
            print!("{} ", unsafe { &*self.data.add(i) });
        }
        println!();
    }

    pub fn clear(&mut self) {
        unsafe {
            for i in 0..self.size {
                ptr::drop_in_place(self.data.add(i));
            }
        }
        self.size = 0;
    }

    pub fn serialize_text<W: Write>(&self, out: &mut W) -> io::Result<()> {
        writeln!(out, "{}", self.size)?;
        for i in 0..self.size {
            let v = unsafe { &*self.data.add(i) };
            v.serialize_text(out)?;
        }
        Ok(())
    }

    pub fn deserialize_text<R: BufRead>(input: &mut R) -> io::Result<Self> {
        let count = read_text_count(input)?;
        let cap = if count > 0 { count as i32 } else { 4 };
        let mut arr = Array::new(cap);
        for _ in 0..count {
            let v = Value::deserialize_text(input)?;
            arr.push_back(v);
        }
        Ok(arr)
    }

    pub fn serialize_binary<W: Write>(&self, out: &mut W) -> io::Result<()> {
        write_bin_u32(out, self.size)?;
        for i in 0..self.size {
            let v = unsafe { &*self.data.add(i) };
            v.serialize_binary(out)?;
        }
        Ok(())
    }

    pub fn deserialize_binary<R: Read>(input: &mut R) -> io::Result<Self> {
        let count = read_bin_u32(input)?;
        let cap = if count > 0 { count as i32 } else { 4 };
        let mut arr = Array::new(cap);
        for _ in 0..count {
            let v = Value::deserialize_binary(input)?;
            arr.push_back(v);
        }
        Ok(arr)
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

impl Drop for Array {
    fn drop(&mut self) {
        self.clear();
        unsafe {
            let layout = Layout::array::<Value>(self.capacity).unwrap();
            dealloc(self.data as *mut u8, layout);
        }
    }
}