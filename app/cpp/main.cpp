// Local application benchmark. Same workload in the C++, Rust, and Goose programs:
// build an order book from one xorshift32 stream, then index it.
// 20000 customers, 5000 skus, 1..8 items per order.
// A customer name is 4..11 letters, a base-26 encoding of the customer id.
// A sku is 4..8 letters, 's' plus a base-26 encoding of the sku id.
// Both are unique for the ids this program draws.
// The timed section builds the book, aggregates it, checksums it, and frees it.

#include <windows.h>
#include <psapi.h>
#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#pragma comment(lib, "psapi.lib")

static uint32_t g_rng = 0x12345678u;

static uint32_t next_u32() {
    uint32_t x = g_rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g_rng = x;
    return x;
}

static std::string customer_name(uint32_t id) {
    int n = 4 + static_cast<int>(id % 8u);
    std::string s(static_cast<size_t>(n), 'a');
    uint32_t x = id;
    for (int k = 0; k < n; k++) {
        s[static_cast<size_t>(k)] = static_cast<char>('a' + (x % 26u));
        x /= 26u;
    }
    return s;
}

static std::string sku_name(uint32_t id) {
    int n = 4 + static_cast<int>(id % 5u);
    std::string s(static_cast<size_t>(n), 'a');
    s[0] = 's';
    uint32_t x = id;
    for (int k = 1; k < n; k++) {
        s[static_cast<size_t>(k)] = static_cast<char>('a' + (x % 26u));
        x /= 26u;
    }
    return s;
}

struct Item {
    std::string sku;
    int64_t qty;
    int64_t cents;
};

struct Order {
    int64_t id;
    std::string customer;
    std::vector<Item> items;
};

struct Tot {
    int64_t orders = 0;
    int64_t items = 0;
    int64_t cents = 0;
};

static uint64_t g_fnv = 14695981039346656037ull;

static void mix_byte(unsigned char b) {
    g_fnv ^= b;
    g_fnv *= 1099511628211ull;
}

static void mix_bytes(std::string_view s) {
    for (unsigned char b : s) mix_byte(b);
}

static void mix_i64(int64_t v) {
    uint64_t x = static_cast<uint64_t>(v);
    for (int i = 0; i < 8; i++) {
        mix_byte(static_cast<unsigned char>(x & 255u));
        x >>= 8;
    }
}

static long long peak_bytes() {
    PROCESS_MEMORY_COUNTERS c{};
    if (!GetProcessMemoryInfo(GetCurrentProcess(), &c, sizeof(c))) return 0;
    return static_cast<long long>(c.PeakWorkingSetSize);
}

static double now_ms() {
    static LARGE_INTEGER freq = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return f;
    }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) * 1000.0 / static_cast<double>(freq.QuadPart);
}

int main(int argc, char** argv) {
    int64_t n = 200000;
    if (argc > 1) n = std::stoll(argv[1]);
    if (n < 1) n = 1;

    double t0 = now_ms();
    int64_t item_count = 0;
    int64_t grand = 0;
    int64_t cust_n = 0;
    int64_t sku_n = 0;
    int64_t top_cents = -1;
    int64_t top_sku_cents = -1;
    std::string top_name;
    std::string top_sku;
    {
        std::vector<Order> book;
        book.reserve(static_cast<size_t>(n));
        g_rng = 0x12345678u;
        g_fnv = 14695981039346656037ull;
        for (int64_t i = 0; i < n; i++) {
            uint32_t cid = next_u32() % 20000u;
            int nitems = 1 + static_cast<int>(next_u32() % 8u);
            Order o;
            o.id = i + 1;
            o.customer = customer_name(cid);
            o.items.reserve(static_cast<size_t>(nitems));
            for (int j = 0; j < nitems; j++) {
                uint32_t sid = next_u32() % 5000u;
                int64_t qty = 1 + static_cast<int64_t>(next_u32() % 20u);
                int64_t cents = 50 + static_cast<int64_t>(next_u32() % 20000u);
                o.items.push_back(Item{sku_name(sid), qty, cents});
            }
            book.push_back(std::move(o));
        }

        std::unordered_map<std::string_view, Tot> by_customer;
        std::unordered_map<std::string_view, Tot> by_sku;
        by_customer.reserve(20000);
        by_sku.reserve(5000);
        for (const Order& o : book) {
            mix_i64(o.id);
            mix_bytes(o.customer);
            int64_t tot = 0;
            for (const Item& it : o.items) {
                mix_bytes(it.sku);
                mix_i64(it.qty);
                mix_i64(it.cents);
                tot += it.qty * it.cents;
                item_count++;
                Tot& s = by_sku[it.sku];
                if (s.orders == 0) sku_n++;
                s.orders += 1;
                s.items += it.qty;
                s.cents += it.qty * it.cents;
            }
            grand += tot;
            Tot& c = by_customer[o.customer];
            if (c.orders == 0) cust_n++;
            c.orders += 1;
            c.items += static_cast<int64_t>(o.items.size());
            c.cents += tot;
        }
        for (const auto& kv : by_customer) {
            if (kv.second.cents > top_cents ||
                (kv.second.cents == top_cents && kv.first < top_name)) {
                top_cents = kv.second.cents;
                top_name.assign(kv.first);
            }
        }
        for (const auto& kv : by_sku) {
            if (kv.second.cents > top_sku_cents ||
                (kv.second.cents == top_sku_cents && (top_sku.empty() || kv.first < top_sku))) {
                top_sku_cents = kv.second.cents;
                top_sku.assign(kv.first);
            }
        }
        std::cout << "CHECK orders=" << n
                  << " items=" << item_count
                  << " grand=" << grand
                  << " customers=" << cust_n
                  << " skus=" << sku_n
                  << " top_cents=" << top_cents
                  << " top_name=" << top_name
                  << " top_sku_cents=" << top_sku_cents
                  << " top_sku=" << top_sku
                  << " fnv=" << g_fnv
                  << "\n";
    }
    double ms = now_ms() - t0;
    std::cout.setf(std::ios::fixed);
    std::cout.precision(3);
    std::cout << "BENCH lang=cpp n=" << n
              << " work_ms=" << ms
              << " peak_bytes=" << peak_bytes()
              << "\n";
    return 0;
}
