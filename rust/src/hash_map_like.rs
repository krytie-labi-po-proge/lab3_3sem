use crate::value::Value;

pub trait HashMapLike {
    fn put(&mut self, k: Value, v: Value);
    fn get(&mut self, k: &Value) -> Option<Value>;
    fn remove(&mut self, k: &Value) -> bool;
    fn len(&self) -> usize;

    fn is_empty(&self) -> bool {
        self.len() == 0
    }
}
