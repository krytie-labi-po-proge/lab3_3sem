use std::env;
use std::fs::{File, OpenOptions};
use std::io::{BufRead, BufReader, Write};

use lab3::array::Array;
use lab3::chain_table::ChainTable;
use lab3::cuckoo_table::CuckooTable;
use lab3::doubly::DoublyList;
use lab3::hash_map_like::HashMapLike;
use lab3::queue::Queue;
use lab3::singly::SinglyList;
use lab3::stack::Stack;
use lab3::value::Value;

struct Table {
    name: String,
    type_: char,
    array: Option<Box<Array>>,
    singly: Option<Box<SinglyList>>,
    doubly: Option<Box<DoublyList>>,
    stack: Option<Box<Stack>>,
    queue: Option<Box<Queue>>,
    chain: Option<Box<ChainTable>>,
    cuckoo: Option<Box<CuckooTable>>,
    next: *mut Table,
}

impl Table {
    fn new(name: &str, type_: char) -> Self {
        let mut table = Table {
            name: name.to_string(),
            type_,
            array: None,
            singly: None,
            doubly: None,
            stack: None,
            queue: None,
            chain: None,
            cuckoo: None,
            next: std::ptr::null_mut(),
        };
        match type_ {
            'M' => table.array = Some(Box::new(Array::new(4))),
            'F' => table.singly = Some(Box::new(SinglyList::new())),
            'L' => table.doubly = Some(Box::new(DoublyList::new())),
            'S' => table.stack = Some(Box::new(Stack::new())),
            'Q' => table.queue = Some(Box::new(Queue::new())),
            'H' => table.chain = Some(Box::new(ChainTable::new())),
            'C' => table.cuckoo = Some(Box::new(CuckooTable::new())),
            _ => {}
        }
        table
    }
}

struct Manager {
    tables: *mut Table,
}

impl Manager {
    fn new() -> Self {
        Manager {
            tables: std::ptr::null_mut(),
        }
    }

    fn find_table(&self, name: &str) -> *mut Table {
        let mut cur = self.tables;
        while !cur.is_null() {
            unsafe {
                if (*cur).name == name {
                    return cur;
                }
                cur = (*cur).next;
            }
        }
        std::ptr::null_mut()
    }

    fn create_table(&mut self, name: &str, type_: char) -> *mut Table {
        let table = Box::into_raw(Box::new(Table::new(name, type_)));
        unsafe {
            (*table).next = self.tables;
        }
        self.tables = table;
        table
    }

    fn get_table(&mut self, name: &str, type_: char) -> *mut Table {
        let t = self.find_table(name);
        if t.is_null() {
            return self.create_table(name, type_);
        }
        unsafe {
            if (*t).type_ == type_ {
                t
            } else {
                std::ptr::null_mut()
            }
        }
    }

    fn find_typed(&self, name: &str, type_: char) -> *mut Table {
        let t = self.find_table(name);
        if t.is_null() {
            return t;
        }
        unsafe {
            if (*t).type_ == type_ {
                t
            } else {
                std::ptr::null_mut()
            }
        }
    }

    fn destroy(&mut self) {
        let mut cur = self.tables;
        while !cur.is_null() {
            unsafe {
                let next = (*cur).next;
                drop(Box::from_raw(cur));
                cur = next;
            }
        }
        self.tables = std::ptr::null_mut();
    }
}

impl Drop for Manager {
    fn drop(&mut self) {
        self.destroy();
    }
}

fn arity(command: &str) -> i32 {
    match command {
        "MPUSH" | "MGET" | "MDEL" | "FPUSH" | "FPUSHFRONT" | "FDEL" | "FDELBEFORE"
        | "FDELAFTER" | "FFIND" | "FGET" | "LPUSH" | "LPUSHFRONT" | "LDEL" | "LDELBEFORE"
        | "LDELAFTER" | "LFIND" | "LGET" | "SPUSH" | "QPUSH" | "HGET" | "HDEL" | "CGET"
        | "CDEL" | "SAVETEXT" | "SAVEBIN" => 2,
        "MINSERT" | "MSET" | "FBEFORE" | "FAFTER" | "LBEFORE" | "LAFTER" | "HPUT" | "CPUT"
        | "LOADTEXT" | "LOADBIN" => 3,
        "MLEN" | "FPOP" | "FPOPBACK" | "FLEN" | "LPOP" | "LPOPBACK" | "LLEN" | "LPRINTREV"
        | "SPOP" | "STOP" | "SLEN" | "QPOP" | "QFRONT" | "QLEN" | "HLEN" | "CLEN" | "PRINT" => 1,
        _ => -1,
    }
}

fn fail(loading: bool, message: &str) -> bool {
    if !loading {
        eprintln!("ERROR: {message}");
    }
    false
}

fn parse_index(s: &str, limit: i32) -> Option<i32> {
    match s.parse::<i32>() {
        Ok(i) if (0..limit).contains(&i) => Some(i),
        _ => None,
    }
}

fn execute(manager: &mut Manager, query: &str, loading: bool) -> bool {
    let mut parts = query.split_whitespace();
    let command = parts.next().unwrap_or("");
    let name = parts.next().unwrap_or("");
    let a1 = parts.next().unwrap_or("");
    let a2 = parts.next().unwrap_or("");
    let extra = parts.next().unwrap_or("");

    if command.is_empty() {
        return false;
    }

    let mut argc = 0;
    if !name.is_empty() {
        argc += 1;
    }
    if !a1.is_empty() {
        argc += 1;
    }
    if !a2.is_empty() {
        argc += 1;
    }
    if !extra.is_empty() {
        argc += 1;
    }

    if matches!(command, "TINSERT" | "TDEL" | "ISMEMBER" | "TGET" | "TPRINT") {
        return fail(loading, "trees are implemented in the C++ version only");
    }
    let need = arity(command);
    if need < 0 {
        return fail(loading, &format!("unknown command {command}"));
    }
    if argc != need {
        return fail(loading, &format!("wrong number of arguments for {command}"));
    }

    match command {
        "MPUSH" => {
            let t = manager.get_table(name, 'M');
            if t.is_null() {
                return fail(loading, "not an array");
            }
            unsafe {
                (*t).array.as_mut().unwrap().push_back(Value::parse(a1));
            }
            true
        }
        "MINSERT" => {
            let t = manager.get_table(name, 'M');
            if t.is_null() {
                return fail(loading, "not an array");
            }
            unsafe {
                let a = (*t).array.as_mut().unwrap();
                match parse_index(a1, a.length() + 1) {
                    Some(index) => {
                        a.insert(index, Value::parse(a2));
                        true
                    }
                    None => fail(loading, "index out of range"),
                }
            }
        }
        "MGET" => {
            let t = manager.find_typed(name, 'M');
            if t.is_null() {
                return fail(loading, "no such array");
            }
            unsafe {
                let a = (*t).array.as_ref().unwrap();
                match parse_index(a1, a.length()) {
                    Some(index) => println!("{}", a.get(index)),
                    None => {
                        fail(loading, "index out of range");
                    }
                }
            }
            false
        }
        "MSET" => {
            let t = manager.find_typed(name, 'M');
            if t.is_null() {
                return fail(loading, "no such array");
            }
            unsafe {
                let a = (*t).array.as_mut().unwrap();
                match parse_index(a1, a.length()) {
                    Some(index) => {
                        a.set(index, Value::parse(a2));
                        true
                    }
                    None => fail(loading, "index out of range"),
                }
            }
        }
        "MDEL" => {
            let t = manager.find_typed(name, 'M');
            if t.is_null() {
                return fail(loading, "no such array");
            }
            unsafe {
                let a = (*t).array.as_mut().unwrap();
                match parse_index(a1, a.length()) {
                    Some(index) => {
                        a.remove(index);
                        true
                    }
                    None => fail(loading, "index out of range"),
                }
            }
        }
        "MLEN" => {
            let t = manager.find_typed(name, 'M');
            if t.is_null() {
                return fail(loading, "no such array");
            }
            unsafe {
                println!("{}", (*t).array.as_ref().unwrap().length());
            }
            false
        }

        "FPUSH" => {
            let t = manager.get_table(name, 'F');
            if t.is_null() {
                return fail(loading, "not a singly list");
            }
            unsafe {
                (*t).singly.as_mut().unwrap().push_back(Value::parse(a1));
            }
            true
        }
        "FPUSHFRONT" => {
            let t = manager.get_table(name, 'F');
            if t.is_null() {
                return fail(loading, "not a singly list");
            }
            unsafe {
                (*t).singly.as_mut().unwrap().push_front(Value::parse(a1));
            }
            true
        }
        "FBEFORE" => {
            let t = manager.find_typed(name, 'F');
            if t.is_null() {
                return fail(loading, "no such singly list");
            }
            unsafe {
                (*t).singly
                    .as_mut()
                    .unwrap()
                    .insert_before(&Value::parse(a1), Value::parse(a2));
            }
            true
        }
        "FAFTER" => {
            let t = manager.find_typed(name, 'F');
            if t.is_null() {
                return fail(loading, "no such singly list");
            }
            unsafe {
                (*t).singly
                    .as_mut()
                    .unwrap()
                    .insert_after(&Value::parse(a1), Value::parse(a2));
            }
            true
        }
        "FPOP" => {
            let t = manager.find_typed(name, 'F');
            if t.is_null() {
                return fail(loading, "no such singly list");
            }
            unsafe {
                let s = (*t).singly.as_mut().unwrap();
                if s.length() == 0 {
                    return fail(loading, "list is empty");
                }
                let v = s.pop_front();
                if !loading {
                    println!("{v}");
                }
            }
            true
        }
        "FPOPBACK" => {
            let t = manager.find_typed(name, 'F');
            if t.is_null() {
                return fail(loading, "no such singly list");
            }
            unsafe {
                let s = (*t).singly.as_mut().unwrap();
                if s.length() == 0 {
                    return fail(loading, "list is empty");
                }
                let v = s.pop_back();
                if !loading {
                    println!("{v}");
                }
            }
            true
        }
        "FDEL" => {
            let t = manager.find_typed(name, 'F');
            if t.is_null() {
                return fail(loading, "no such singly list");
            }
            unsafe {
                (*t).singly.as_mut().unwrap().remove(&Value::parse(a1));
            }
            true
        }
        "FDELBEFORE" => {
            let t = manager.find_typed(name, 'F');
            if t.is_null() {
                return fail(loading, "no such singly list");
            }
            unsafe {
                (*t).singly.as_mut().unwrap().remove_before(&Value::parse(a1));
            }
            true
        }
        "FDELAFTER" => {
            let t = manager.find_typed(name, 'F');
            if t.is_null() {
                return fail(loading, "no such singly list");
            }
            unsafe {
                (*t).singly.as_mut().unwrap().remove_after(&Value::parse(a1));
            }
            true
        }
        "FFIND" => {
            let t = manager.find_typed(name, 'F');
            if t.is_null() {
                return fail(loading, "no such singly list");
            }
            unsafe {
                let found = (*t).singly.as_ref().unwrap().find(&Value::parse(a1));
                println!("{}", if found { "TRUE" } else { "FALSE" });
            }
            false
        }
        "FGET" => {
            let t = manager.find_typed(name, 'F');
            if t.is_null() {
                return fail(loading, "no such singly list");
            }
            unsafe {
                let s = (*t).singly.as_ref().unwrap();
                match parse_index(a1, s.length()) {
                    Some(index) => println!("{}", s.get(index)),
                    None => {
                        fail(loading, "index out of range");
                    }
                }
            }
            false
        }
        "FLEN" => {
            let t = manager.find_typed(name, 'F');
            if t.is_null() {
                return fail(loading, "no such singly list");
            }
            unsafe {
                println!("{}", (*t).singly.as_ref().unwrap().length());
            }
            false
        }

        "LPUSH" => {
            let t = manager.get_table(name, 'L');
            if t.is_null() {
                return fail(loading, "not a doubly list");
            }
            unsafe {
                (*t).doubly.as_mut().unwrap().push_back(Value::parse(a1));
            }
            true
        }
        "LPUSHFRONT" => {
            let t = manager.get_table(name, 'L');
            if t.is_null() {
                return fail(loading, "not a doubly list");
            }
            unsafe {
                (*t).doubly.as_mut().unwrap().push_front(Value::parse(a1));
            }
            true
        }
        "LBEFORE" => {
            let t = manager.find_typed(name, 'L');
            if t.is_null() {
                return fail(loading, "no such doubly list");
            }
            unsafe {
                (*t).doubly
                    .as_mut()
                    .unwrap()
                    .insert_before(&Value::parse(a1), Value::parse(a2));
            }
            true
        }
        "LAFTER" => {
            let t = manager.find_typed(name, 'L');
            if t.is_null() {
                return fail(loading, "no such doubly list");
            }
            unsafe {
                (*t).doubly
                    .as_mut()
                    .unwrap()
                    .insert_after(&Value::parse(a1), Value::parse(a2));
            }
            true
        }
        "LPOP" => {
            let t = manager.find_typed(name, 'L');
            if t.is_null() {
                return fail(loading, "no such doubly list");
            }
            unsafe {
                let d = (*t).doubly.as_mut().unwrap();
                if d.length() == 0 {
                    return fail(loading, "list is empty");
                }
                let v = d.pop_front();
                if !loading {
                    println!("{v}");
                }
            }
            true
        }
        "LPOPBACK" => {
            let t = manager.find_typed(name, 'L');
            if t.is_null() {
                return fail(loading, "no such doubly list");
            }
            unsafe {
                let d = (*t).doubly.as_mut().unwrap();
                if d.length() == 0 {
                    return fail(loading, "list is empty");
                }
                let v = d.pop_back();
                if !loading {
                    println!("{v}");
                }
            }
            true
        }
        "LDEL" => {
            let t = manager.find_typed(name, 'L');
            if t.is_null() {
                return fail(loading, "no such doubly list");
            }
            unsafe {
                (*t).doubly.as_mut().unwrap().remove(&Value::parse(a1));
            }
            true
        }
        "LDELBEFORE" => {
            let t = manager.find_typed(name, 'L');
            if t.is_null() {
                return fail(loading, "no such doubly list");
            }
            unsafe {
                (*t).doubly.as_mut().unwrap().remove_before(&Value::parse(a1));
            }
            true
        }
        "LDELAFTER" => {
            let t = manager.find_typed(name, 'L');
            if t.is_null() {
                return fail(loading, "no such doubly list");
            }
            unsafe {
                (*t).doubly.as_mut().unwrap().remove_after(&Value::parse(a1));
            }
            true
        }
        "LFIND" => {
            let t = manager.find_typed(name, 'L');
            if t.is_null() {
                return fail(loading, "no such doubly list");
            }
            unsafe {
                let found = (*t).doubly.as_ref().unwrap().find(&Value::parse(a1));
                println!("{}", if found { "TRUE" } else { "FALSE" });
            }
            false
        }
        "LGET" => {
            let t = manager.find_typed(name, 'L');
            if t.is_null() {
                return fail(loading, "no such doubly list");
            }
            unsafe {
                let d = (*t).doubly.as_ref().unwrap();
                match parse_index(a1, d.length()) {
                    Some(index) => println!("{}", d.get(index)),
                    None => {
                        fail(loading, "index out of range");
                    }
                }
            }
            false
        }
        "LLEN" => {
            let t = manager.find_typed(name, 'L');
            if t.is_null() {
                return fail(loading, "no such doubly list");
            }
            unsafe {
                println!("{}", (*t).doubly.as_ref().unwrap().length());
            }
            false
        }
        "LPRINTREV" => {
            let t = manager.find_typed(name, 'L');
            if t.is_null() {
                return fail(loading, "no such doubly list");
            }
            unsafe {
                (*t).doubly.as_ref().unwrap().print_reverse();
            }
            false
        }

        "SPUSH" => {
            let t = manager.get_table(name, 'S');
            if t.is_null() {
                return fail(loading, "not a stack");
            }
            unsafe {
                (*t).stack.as_mut().unwrap().push(Value::parse(a1));
            }
            true
        }
        "SPOP" => {
            let t = manager.find_typed(name, 'S');
            if t.is_null() {
                return fail(loading, "no such stack");
            }
            unsafe {
                let s = (*t).stack.as_mut().unwrap();
                if s.length() == 0 {
                    return fail(loading, "stack is empty");
                }
                let v = s.pop();
                if !loading {
                    println!("{v}");
                }
            }
            true
        }
        "STOP" => {
            let t = manager.find_typed(name, 'S');
            if t.is_null() {
                return fail(loading, "no such stack");
            }
            unsafe {
                let s = (*t).stack.as_ref().unwrap();
                if s.length() == 0 {
                    return fail(loading, "stack is empty");
                }
                println!("{}", s.top());
            }
            false
        }
        "SLEN" => {
            let t = manager.find_typed(name, 'S');
            if t.is_null() {
                return fail(loading, "no such stack");
            }
            unsafe {
                println!("{}", (*t).stack.as_ref().unwrap().length());
            }
            false
        }

        "QPUSH" => {
            let t = manager.get_table(name, 'Q');
            if t.is_null() {
                return fail(loading, "not a queue");
            }
            unsafe {
                (*t).queue.as_mut().unwrap().push(Value::parse(a1));
            }
            true
        }
        "QPOP" => {
            let t = manager.find_typed(name, 'Q');
            if t.is_null() {
                return fail(loading, "no such queue");
            }
            unsafe {
                let q = (*t).queue.as_mut().unwrap();
                if q.length() == 0 {
                    return fail(loading, "queue is empty");
                }
                let v = q.pop();
                if !loading {
                    println!("{v}");
                }
            }
            true
        }
        "QFRONT" => {
            let t = manager.find_typed(name, 'Q');
            if t.is_null() {
                return fail(loading, "no such queue");
            }
            unsafe {
                let q = (*t).queue.as_ref().unwrap();
                if q.length() == 0 {
                    return fail(loading, "queue is empty");
                }
                println!("{}", q.front());
            }
            false
        }
        "QLEN" => {
            let t = manager.find_typed(name, 'Q');
            if t.is_null() {
                return fail(loading, "no such queue");
            }
            unsafe {
                println!("{}", (*t).queue.as_ref().unwrap().length());
            }
            false
        }

        "HPUT" => {
            let t = manager.get_table(name, 'H');
            if t.is_null() {
                return fail(loading, "not a chain hash table");
            }
            unsafe {
                (*t).chain
                    .as_mut()
                    .unwrap()
                    .put(Value::parse(a1), Value::parse(a2));
            }
            true
        }
        "HGET" => {
            let t = manager.find_typed(name, 'H');
            if t.is_null() {
                return fail(loading, "no such chain hash table");
            }
            unsafe {
                match (*t).chain.as_mut().unwrap().get(&Value::parse(a1)) {
                    Some(v) => println!("{v}"),
                    None => println!("NOT_FOUND"),
                }
            }
            false
        }
        "HDEL" => {
            let t = manager.find_typed(name, 'H');
            if t.is_null() {
                return fail(loading, "no such chain hash table");
            }
            unsafe {
                (*t).chain.as_mut().unwrap().remove(&Value::parse(a1));
            }
            true
        }
        "HLEN" => {
            let t = manager.find_typed(name, 'H');
            if t.is_null() {
                return fail(loading, "no such chain hash table");
            }
            unsafe {
                println!("{}", (*t).chain.as_ref().unwrap().len());
            }
            false
        }

        "CPUT" => {
            let t = manager.get_table(name, 'C');
            if t.is_null() {
                return fail(loading, "not a cuckoo hash table");
            }
            unsafe {
                (*t).cuckoo
                    .as_mut()
                    .unwrap()
                    .put(Value::parse(a1), Value::parse(a2));
            }
            true
        }
        "CGET" => {
            let t = manager.find_typed(name, 'C');
            if t.is_null() {
                return fail(loading, "no such cuckoo hash table");
            }
            unsafe {
                match (*t).cuckoo.as_mut().unwrap().get(&Value::parse(a1)) {
                    Some(v) => println!("{v}"),
                    None => println!("NOT_FOUND"),
                }
            }
            false
        }
        "CDEL" => {
            let t = manager.find_typed(name, 'C');
            if t.is_null() {
                return fail(loading, "no such cuckoo hash table");
            }
            unsafe {
                (*t).cuckoo.as_mut().unwrap().remove(&Value::parse(a1));
            }
            true
        }
        "CLEN" => {
            let t = manager.find_typed(name, 'C');
            if t.is_null() {
                return fail(loading, "no such cuckoo hash table");
            }
            unsafe {
                println!("{}", (*t).cuckoo.as_ref().unwrap().len());
            }
            false
        }

        "SAVETEXT" | "SAVEBIN" => {
            let t = manager.find_table(name);
            if t.is_null() {
                return fail(loading, "no such structure");
            }
            let binary = command == "SAVEBIN";
            let res = unsafe {
                if let Some(ref a) = (*t).array {
                    if binary { a.save_binary(a1) } else { a.save_text(a1) }
                } else if let Some(ref s) = (*t).singly {
                    if binary { s.save_binary(a1) } else { s.save_text(a1) }
                } else if let Some(ref d) = (*t).doubly {
                    if binary { d.save_binary(a1) } else { d.save_text(a1) }
                } else if let Some(ref s) = (*t).stack {
                    if binary { s.save_binary(a1) } else { s.save_text(a1) }
                } else if let Some(ref q) = (*t).queue {
                    if binary { q.save_binary(a1) } else { q.save_text(a1) }
                } else if let Some(ref h) = (*t).chain {
                    if binary { h.save_binary(a1) } else { h.save_text(a1) }
                } else if let Some(ref c) = (*t).cuckoo {
                    if binary { c.save_binary(a1) } else { c.save_text(a1) }
                } else {
                    Ok(())
                }
            };
            if res.is_err() {
                return fail(loading, &format!("failed to save {a1}"));
            }
            false
        }

        "LOADTEXT" | "LOADBIN" => {
            let mut chars = a1.chars();
            let type_code = match (chars.next(), chars.next()) {
                (Some(c), None) if matches!(c, 'M' | 'F' | 'L' | 'S' | 'Q' | 'H' | 'C') => c,
                _ => return fail(loading, "invalid type code"),
            };
            let t = manager.get_table(name, type_code);
            if t.is_null() {
                return fail(loading, "type mismatch");
            }
            let binary = command == "LOADBIN";
            let ok = unsafe {
                match type_code {
                    'M' => {
                        let r = if binary { Array::load_binary(a2) } else { Array::load_text(a2) };
                        if let Ok(v) = r { (*t).array = Some(Box::new(v)); true } else { false }
                    }
                    'F' => {
                        let r = if binary { SinglyList::load_binary(a2) } else { SinglyList::load_text(a2) };
                        if let Ok(v) = r { (*t).singly = Some(Box::new(v)); true } else { false }
                    }
                    'L' => {
                        let r = if binary { DoublyList::load_binary(a2) } else { DoublyList::load_text(a2) };
                        if let Ok(v) = r { (*t).doubly = Some(Box::new(v)); true } else { false }
                    }
                    'S' => {
                        let r = if binary { Stack::load_binary(a2) } else { Stack::load_text(a2) };
                        if let Ok(v) = r { (*t).stack = Some(Box::new(v)); true } else { false }
                    }
                    'Q' => {
                        let r = if binary { Queue::load_binary(a2) } else { Queue::load_text(a2) };
                        if let Ok(v) = r { (*t).queue = Some(Box::new(v)); true } else { false }
                    }
                    'H' => {
                        let r = if binary { ChainTable::load_binary(a2) } else { ChainTable::load_text(a2) };
                        if let Ok(v) = r { (*t).chain = Some(Box::new(v)); true } else { false }
                    }
                    'C' => {
                        let r = if binary { CuckooTable::load_binary(a2) } else { CuckooTable::load_text(a2) };
                        if let Ok(v) = r { (*t).cuckoo = Some(Box::new(v)); true } else { false }
                    }
                    _ => false,
                }
            };
            if !ok {
                return fail(loading, &format!("failed to load {a2}"));
            }
            true
        }

        "PRINT" => {
            let t = manager.find_table(name);
            if t.is_null() {
                return fail(loading, "no such structure");
            }
            unsafe {
                if let Some(ref a) = (*t).array {
                    a.print();
                } else if let Some(ref s) = (*t).singly {
                    s.print();
                } else if let Some(ref d) = (*t).doubly {
                    d.print();
                } else if let Some(ref s) = (*t).stack {
                    s.print();
                } else if let Some(ref q) = (*t).queue {
                    q.print();
                } else if let Some(ref h) = (*t).chain {
                    h.print();
                } else if let Some(ref c) = (*t).cuckoo {
                    c.print();
                }
            }
            false
        }
        _ => false,
    }
}

fn load_file(manager: &mut Manager, filename: &str) {
    let file = match File::open(filename) {
        Ok(f) => f,
        Err(_) => return,
    };
    let reader = BufReader::new(file);
    for line in reader.lines() {
        let line = match line {
            Ok(l) => l,
            Err(_) => break,
        };
        if !line.trim().is_empty() {
            execute(manager, &line, true);
        }
    }
}

fn append_query(filename: &str, query: &str) {
    if let Ok(mut file) = OpenOptions::new().append(true).create(true).open(filename) {
        let _ = writeln!(file, "{query}");
    }
}

fn main() {
    let mut filename = String::from("file.data");
    let mut query = String::new();

    let mut args = env::args();
    args.next();
    while let Some(arg) = args.next() {
        if arg == "--file" {
            if let Some(v) = args.next() {
                filename = v;
            }
        } else if arg == "--query" {
            if let Some(v) = args.next() {
                query = v;
            }
        }
    }

    let mut manager = Manager::new();
    load_file(&mut manager, &filename);

    if !query.is_empty() {
        let changed = execute(&mut manager, &query, false);
        if changed {
            append_query(&filename, &query);
        }
    }
}

#[cfg(test)]
mod tests {
    
}
