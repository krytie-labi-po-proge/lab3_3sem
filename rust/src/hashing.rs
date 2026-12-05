use crate::value::Value;

pub fn fnv(v: &Value) -> u64 {
    let mut h: u64 = 0;
    let tag = u64::from(v.kind() + 1);
    h = h.wrapping_mul(31).wrapping_add(tag);

    match v {
        Value::Int(x) => {
            let u = *x as u32;
            h = h.wrapping_mul(31).wrapping_add(u64::from(u & 255));
            h = h.wrapping_mul(31).wrapping_add(u64::from((u >> 8) & 255));
            h = h.wrapping_mul(31).wrapping_add(u64::from((u >> 16) & 255));
            h = h.wrapping_mul(31).wrapping_add(u64::from((u >> 24) & 255));
        }
        Value::Str(s) => {
            for &b in s.as_bytes() {
                h = h.wrapping_mul(31).wrapping_add(u64::from(b));
            }
        }
        Value::Char(c) => {
            h = h.wrapping_mul(31).wrapping_add(u64::from(*c as u32));
        }
    }

    h
}

pub fn mix(mut x: u64) -> u64 {
    x ^= x >> 30;
    x = x.wrapping_mul(0xbf58_476d_1ce4_e5b9);
    x ^= x >> 27;
    x = x.wrapping_mul(0x94d0_49bb_1331_11eb);
    x ^= x >> 31;
    x
}

pub fn hash_seeded(v: &Value, seed: u64) -> u64 {
    mix(fnv(v) ^ seed)
}
