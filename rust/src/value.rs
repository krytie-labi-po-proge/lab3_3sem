use std::fmt;
use std::io::{self, BufRead, Read, Write};

#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Value {
    Int(i32),
    Str(String),
    Char(char),
}

impl fmt::Display for Value {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            Value::Int(i) => write!(f, "{i}"),
            Value::Str(s) => write!(f, "{s}"),
            Value::Char(c) => write!(f, "{c}"),
        }
    }
}

impl Default for Value {
    fn default() -> Self {
        Value::Int(0)
    }
}

impl Value {
    pub fn kind(&self) -> u8 {
        match self {
            Value::Int(_) => 0,
            Value::Str(_) => 1,
            Value::Char(_) => 2,
        }
    }

    pub fn as_int(&self) -> i32 {
        match self {
            Value::Int(x) => *x,
            _ => 0,
        }
    }

    pub fn as_char(&self) -> char {
        match self {
            Value::Char(c) => *c,
            _ => '\0',
        }
    }

    pub fn as_str(&self) -> &str {
        match self {
            Value::Str(s) => s.as_str(),
            _ => "",
        }
    }

    pub fn parse(token: &str) -> Value {
        let bytes = token.as_bytes();
        if bytes.len() >= 2 && bytes[1] == b':' {
            let rest = &token[2..];
            match bytes[0] {
                b'i' => {
                    if let Ok(x) = rest.parse::<i32>() {
                        return Value::Int(x);
                    }
                }
                b's' => return Value::Str(rest.to_string()),
                b'c' => {
                    let mut it = rest.chars();
                    if let (Some(c), None) = (it.next(), it.next()) {
                        return Value::Char(c);
                    }
                }
                _ => {}
            }
        }
        if let Ok(x) = token.parse::<i32>() {
            return Value::Int(x);
        }
        let mut it = token.chars();
        if let (Some(c), None) = (it.next(), it.next()) {
            return Value::Char(c);
        }
        Value::Str(token.to_string())
    }

    pub fn serialize_text<W: Write>(&self, out: &mut W) -> io::Result<()> {
        match self {
            Value::Int(x) => writeln!(out, "I {x}"),
            Value::Str(s) => {
                write!(out, "S {} ", s.len())?;
                out.write_all(s.as_bytes())?;
                writeln!(out)
            }
            Value::Char(c) => writeln!(out, "C {}", *c as u32),
        }
    }

    pub fn deserialize_text<R: BufRead>(input: &mut R) -> io::Result<Self> {
        let mut b = [0u8; 1];
        let tag = loop {
            let n = input.read(&mut b)?;
            if n == 0 {
                return Err(io::Error::new(io::ErrorKind::UnexpectedEof, "empty value"));
            }
            if !b[0].is_ascii_whitespace() {
                break b[0];
            }
        };

        match tag {
            b'I' => {
                let mut line = String::new();
                input.read_line(&mut line)?;
                let x = line
                    .trim()
                    .parse::<i32>()
                    .map_err(|_| io::Error::new(io::ErrorKind::InvalidData, "invalid int"))?;
                Ok(Value::Int(x))
            }
            b'C' => {
                let mut line = String::new();
                input.read_line(&mut line)?;
                let code = line
                    .trim()
                    .parse::<u32>()
                    .map_err(|_| io::Error::new(io::ErrorKind::InvalidData, "invalid char code"))?;
                let c = char::from_u32(code)
                    .ok_or_else(|| io::Error::new(io::ErrorKind::InvalidData, "invalid char"))?;
                Ok(Value::Char(c))
            }
            b'S' => {
                input.read_exact(&mut b)?;
                if b[0] != b' ' {
                    return Err(io::Error::new(io::ErrorKind::InvalidData, "expected space"));
                }
                let mut len_buf = Vec::new();
                loop {
                    input.read_exact(&mut b)?;
                    if b[0] == b' ' {
                        break;
                    }
                    len_buf.push(b[0]);
                }
                let len_str = std::str::from_utf8(&len_buf)
                    .map_err(|_| io::Error::new(io::ErrorKind::InvalidData, "invalid utf8 len"))?;
                let len = len_str
                    .parse::<usize>()
                    .map_err(|_| io::Error::new(io::ErrorKind::InvalidData, "invalid str len"))?;
                let mut raw = vec![0u8; len];
                if len > 0 {
                    input.read_exact(&mut raw)?;
                }
                let s = String::from_utf8(raw)
                    .map_err(|_| io::Error::new(io::ErrorKind::InvalidData, "invalid utf8"))?;
                Ok(Value::Str(s))
            }
            _ => Err(io::Error::new(io::ErrorKind::InvalidData, "unknown tag")),
        }
    }

    pub fn serialize_binary<W: Write>(&self, out: &mut W) -> io::Result<()> {
        match self {
            Value::Int(x) => {
                out.write_all(&[0u8])?;
                out.write_all(&x.to_le_bytes())
            }
            Value::Str(s) => {
                let len = u32::try_from(s.len())
                    .map_err(|_| io::Error::new(io::ErrorKind::InvalidData, "string too long"))?;
                out.write_all(&[1u8])?;
                out.write_all(&len.to_le_bytes())?;
                out.write_all(s.as_bytes())
            }
            Value::Char(c) => {
                out.write_all(&[2u8])?;
                out.write_all(&(*c as u32).to_le_bytes())
            }
        }
    }

    pub fn deserialize_binary<R: Read>(input: &mut R) -> io::Result<Self> {
        let mut tag = [0u8; 1];
        input.read_exact(&mut tag)?;
        match tag[0] {
            0 => {
                let mut buf = [0u8; 4];
                input.read_exact(&mut buf)?;
                Ok(Value::Int(i32::from_le_bytes(buf)))
            }
            1 => {
                let mut buf = [0u8; 4];
                input.read_exact(&mut buf)?;
                let len = u32::from_le_bytes(buf) as usize;
                let mut raw = vec![0u8; len];
                if len > 0 {
                    input.read_exact(&mut raw)?;
                }
                let s = String::from_utf8(raw)
                    .map_err(|_| io::Error::new(io::ErrorKind::InvalidData, "invalid utf8"))?;
                Ok(Value::Str(s))
            }
            2 => {
                let mut buf = [0u8; 4];
                input.read_exact(&mut buf)?;
                let code = u32::from_le_bytes(buf);
                let c = char::from_u32(code)
                    .ok_or_else(|| io::Error::new(io::ErrorKind::InvalidData, "invalid char"))?;
                Ok(Value::Char(c))
            }
            _ => Err(io::Error::new(io::ErrorKind::InvalidData, "unknown tag")),
        }
    }
}

pub(crate) fn read_text_count<R: BufRead>(input: &mut R) -> io::Result<usize> {
    let mut line = String::new();
    loop {
        line.clear();
        let n = input.read_line(&mut line)?;
        if n == 0 {
            return Err(io::Error::new(io::ErrorKind::UnexpectedEof, "missing count"));
        }
        let trimmed = line.trim();
        if !trimmed.is_empty() {
            return trimmed
                .parse::<usize>()
                .map_err(|_| io::Error::new(io::ErrorKind::InvalidData, "invalid count"));
        }
    }
}

pub(crate) fn write_bin_u32<W: Write>(out: &mut W, n: usize) -> io::Result<()> {
    let v = u32::try_from(n)
        .map_err(|_| io::Error::new(io::ErrorKind::InvalidData, "size overflow"))?;
    out.write_all(&v.to_le_bytes())
}

pub(crate) fn read_bin_u32<R: Read>(input: &mut R) -> io::Result<usize> {
    let mut buf = [0u8; 4];
    input.read_exact(&mut buf)?;
    Ok(u32::from_le_bytes(buf) as usize)
}  
