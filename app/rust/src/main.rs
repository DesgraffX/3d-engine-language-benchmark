// Local application benchmark. Same workload as the C++ and Goose programs.
use std::collections::HashMap;
use std::time::Instant;

#[link(name = "psapi")]
extern "system" {
    fn GetProcessMemoryInfo(process: isize, counters: *mut MemoryCounters, cb: u32) -> i32;
    fn GetCurrentProcess() -> isize;
}

#[repr(C)]
struct MemoryCounters {
    cb: u32,
    page_fault_count: u32,
    peak_working_set_size: usize,
    working_set_size: usize,
    quota_peak_paged_pool_usage: usize,
    quota_paged_pool_usage: usize,
    quota_peak_non_paged_pool_usage: usize,
    quota_non_paged_pool_usage: usize,
    pagefile_usage: usize,
    peak_pagefile_usage: usize,
}

fn peak_bytes() -> i64 {
    unsafe {
        let mut c = std::mem::zeroed::<MemoryCounters>();
        c.cb = std::mem::size_of::<MemoryCounters>() as u32;
        if GetProcessMemoryInfo(GetCurrentProcess(), &mut c, c.cb) == 0 {
            return 0;
        }
        c.peak_working_set_size as i64
    }
}

static mut RNG: u32 = 0x12345678;

fn next_u32() -> u32 {
    unsafe {
        let mut x = RNG;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        RNG = x;
        x
    }
}

fn customer_name(id: u32) -> String {
    let n = 4 + (id % 8) as usize;
    let mut s = vec![b'a'; n];
    let mut x = id;
    for k in 0..n {
        s[k] = b'a' + (x % 26) as u8;
        x /= 26;
    }
    String::from_utf8(s).unwrap()
}

fn sku_name(id: u32) -> String {
    let n = 4 + (id % 5) as usize;
    let mut s = vec![b'a'; n];
    s[0] = b's';
    let mut x = id;
    for k in 1..n {
        s[k] = b'a' + (x % 26) as u8;
        x /= 26;
    }
    String::from_utf8(s).unwrap()
}

struct Item {
    sku: String,
    qty: i64,
    cents: i64,
}

struct Order {
    id: i64,
    customer: String,
    items: Vec<Item>,
}

#[derive(Clone, Copy, Default)]
struct Tot {
    orders: i64,
    items: i64,
    cents: i64,
}

static mut FNV: u64 = 14695981039346656037;

fn mix_byte(b: u8) {
    unsafe {
        FNV ^= b as u64;
        FNV = FNV.wrapping_mul(1099511628211);
    }
}

fn mix_bytes(s: &str) {
    for b in s.as_bytes() {
        mix_byte(*b);
    }
}

fn mix_i64(v: i64) {
    let mut x = v as u64;
    for _ in 0..8 {
        mix_byte((x & 255) as u8);
        x >>= 8;
    }
}

fn main() {
    let mut args = std::env::args();
    let _exe = args.next();
    let n: i64 = args.next().and_then(|s| s.parse().ok()).unwrap_or(200_000).max(1);

    let t0 = Instant::now();
    let mut item_count = 0i64;
    let mut grand = 0i64;
    let mut cust_n = 0i64;
    let mut sku_n = 0i64;
    let mut top_cents = -1i64;
    let mut top_sku_cents = -1i64;
    let mut top_name = String::new();
    let mut top_sku = String::new();
    {
        unsafe {
            RNG = 0x12345678;
            FNV = 14695981039346656037;
        }
        let mut book = Vec::with_capacity(n as usize);
        for i in 0..n {
            let cid = next_u32() % 20000;
            let nitems = 1 + (next_u32() % 8) as usize;
            let mut items = Vec::with_capacity(nitems);
            for _ in 0..nitems {
                let sid = next_u32() % 5000;
                let qty = 1 + (next_u32() % 20) as i64;
                let cents = 50 + (next_u32() % 20000) as i64;
                items.push(Item { sku: sku_name(sid), qty, cents });
            }
            book.push(Order {
                id: i + 1,
                customer: customer_name(cid),
                items,
            });
        }

        let mut by_customer: HashMap<&str, Tot> = HashMap::with_capacity(20000);
        let mut by_sku: HashMap<&str, Tot> = HashMap::with_capacity(5000);
        for o in &book {
            mix_i64(o.id);
            mix_bytes(&o.customer);
            let mut tot = 0i64;
            for it in &o.items {
                mix_bytes(&it.sku);
                mix_i64(it.qty);
                mix_i64(it.cents);
                let line = it.qty * it.cents;
                tot += line;
                item_count += 1;
                let s = by_sku.entry(it.sku.as_str()).or_default();
                if s.orders == 0 {
                    sku_n += 1;
                }
                s.orders += 1;
                s.items += it.qty;
                s.cents += line;
            }
            grand += tot;
            let c = by_customer.entry(o.customer.as_str()).or_default();
            if c.orders == 0 {
                cust_n += 1;
            }
            c.orders += 1;
            c.items += o.items.len() as i64;
            c.cents += tot;
        }
        for (name, row) in &by_customer {
            if row.cents > top_cents || (row.cents == top_cents && (top_name.is_empty() || *name < top_name.as_str())) {
                top_cents = row.cents;
                top_name = (*name).to_string();
            }
        }
        for (name, row) in &by_sku {
            if row.cents > top_sku_cents || (row.cents == top_sku_cents && (top_sku.is_empty() || *name < top_sku.as_str())) {
                top_sku_cents = row.cents;
                top_sku = (*name).to_string();
            }
        }
        println!(
            "CHECK orders={n} items={item_count} grand={grand} customers={cust_n} skus={sku_n} top_cents={top_cents} top_name={top_name} top_sku_cents={top_sku_cents} top_sku={top_sku} fnv={}",
            unsafe { FNV }
        );
    }
    let ms = t0.elapsed().as_secs_f64() * 1000.0;
    println!("BENCH lang=rust n={n} work_ms={ms:.3} peak_bytes={}", peak_bytes());
}
