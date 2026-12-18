// Local application benchmark. Same workload as the C++ and Rust programs.
import std;
import dictionary;
import os;

extern fn app_peak_bytes() -> i64;

struct Item { sku: u8[varint], qty: i64, cents: i64 }
struct Order { id: i64, customer: u8[varint], items: Item[varint] }
struct Tot { orders: i64, items: i64, cents: i64 }

var rng: i64 = 305419896;
var fnv: u64 = 14695981039346656037;

fn next_u32() -> i64 {
    var x = rng & 4294967295;
    x = (x ^ ((x << 13) & 4294967295)) & 4294967295;
    x = (x ^ (x >> 17)) & 4294967295;
    x = (x ^ ((x << 5) & 4294967295)) & 4294967295;
    rng = x;
    return x;
}

fn customer_name(id: i64) -> u8[>..] {
    var s: u8[>..] = [];
    let n = 4 + id % 8;
    var x = id;
    for k in n {
        s.push((97 + x % 26) as! u8);
        x = x / 26;
    }
    return s;
}

fn sku_name(id: i64) -> u8[>..] {
    var s: u8[>..] = [];
    let n = 4 + id % 5;
    s.push(115);
    var x = id;
    for k in 1..n {
        s.push((97 + x % 26) as! u8);
        x = x / 26;
    }
    return s;
}

fn mix_byte(b: u8) {
    fnv = (fnv ^ b) * 1099511628211;
}

fn mix_bytes(s: u8[:]) {
    for b in s { mix_byte(b); }
}

fn mix_i64(v: i64) {
    var x = v;
    for i in 8 {
        mix_byte((x & 255) as! u8);
        x = x >> 8;
    }
}

fn make_items(nitems: i64) -> Item[>..] {
    var items: Item[>..] = [];
    for j in nitems {
        let sid = next_u32() % 5000;
        let qty = 1 + next_u32() % 20;
        let cents = 50 + next_u32() % 20000;
        items.push(Item { sku: sku_name(sid), qty: qty, cents: cents });
    }
    return items;
}

fn work(n: i64) {
    rng = 305419896;
    fnv = 14695981039346656037;
    var book: Order[>..] = [];
    for i in n {
        let cid = next_u32() % 20000;
        let nitems = 1 + next_u32() % 8;
        book.push(Order { id: i + 1, customer: customer_name(cid), items: make_items(nitems) });
    }

    var item_count = 0;
    var grand = 0;
    var cust_n = 0;
    var sku_n = 0;
    var by_customer = dictionary<u8[:], Tot> {};
    var by_sku = dictionary<u8[:], Tot> {};
    by_customer.reserve(20000);
    by_sku.reserve(5000);
    for o in book {
        mix_i64(o.id);
        mix_bytes(o.customer[..]);
        var tot = 0;
        for item in o.items {
            mix_bytes(item.sku[..]);
            mix_i64(item.qty);
            mix_i64(item.cents);
            let line = item.qty * item.cents;
            tot += line;
            item_count += 1;
            let fresh = !by_sku.contains(item.sku[..]);
            if fresh { sku_n += 1; }
            by_sku.update(item.sku[..], Tot { 0, 0, 0 }) {
                it.orders += 1;
                it.items += item.qty;
                it.cents += line;
            };
        }
        grand += tot;
        let fresh_c = !by_customer.contains(o.customer[..]);
        if fresh_c { cust_n += 1; }
        by_customer.update(o.customer[..], Tot { 0, 0, 0 }) {
            it.orders += 1;
            it.items += o.items.len;
            it.cents += tot;
        };
    }

    var top_cents = -1;
    var top_name: u8[..16] = [];
    by_customer.each() { name, row =>
        if row.cents > top_cents || (row.cents == top_cents && (top_name.len == 0 || compare(name, top_name) < 0)) {
            top_cents = row.cents;
            top_name.clear();
            top_name.append(name);
        }
    };
    var top_sku_cents = -1;
    var top_sku: u8[..16] = [];
    by_sku.each() { name, row =>
        if row.cents > top_sku_cents || (row.cents == top_sku_cents && (top_sku.len == 0 || compare(name, top_sku) < 0)) {
            top_sku_cents = row.cents;
            top_sku.clear();
            top_sku.append(name);
        }
    };
    print("CHECK orders=", n,
          " items=", item_count,
          " grand=", grand,
          " customers=", cust_n,
          " skus=", sku_n,
          " top_cents=", top_cents,
          " top_name=", top_name,
          " top_sku_cents=", top_sku_cents,
          " top_sku=", top_sku,
          " fnv=", fnv);
}

fn main() {
    var n = 200000;
    if arg_count() > 1 {
        var text: u8[>..] = [];
        arg(1, text);
        let v, ok = parse_int(text);
        if ok && v >= 1 { n = v; }
    }
    let t0 = clock_ns();
    work(n);
    let t1 = clock_ns();
    let ms = (t1 - t0) as f64 / 1000000.0;
    print("BENCH lang=goose n=", n, " work_ms=", ms, " peak_bytes=", app_peak_bytes());
}
