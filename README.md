# DNS Cache OOP

A C++ implementation of a DNS resolver with LRU cache using object-oriented design with two dedicated classes.

## Overview

This program refactors DNS caching logic into two classes: `DNSManager` handles file-based DNS lookups and updates, while `CacheManager` manages the in-memory LRU cache using a custom doubly linked list.

## Classes

### `DNSManager`
Handles all DNS file I/O:
- `getIPFromDNS(domain, filename)` — looks up a domain in the DNS file
- `updateIPInDNS(domain, newIP, filename)` — updates or appends a domain entry
- `printDNSFile(filename)` — prints the file contents
- `addOrUpdateDNS(domain, ip, filename)` — convenience wrapper for update

### `CacheManager`
Manages the LRU cache with a manual doubly linked list:
- `getIPAddress(domain)` — returns IP from cache or falls back to DNS, evicts LRU on overflow
- `printCache()` — prints all cached entries in MRU order
- `cleanUpCache(filename)` — removes stale entries and refreshes changed IPs against the DNS file
- `addUpdate(filename)` — prompts user input to add/update a domain in DNS and cache

## Data Structure

A custom doubly linked list of `Node` structs (each holding `domain`, `ip`, `prev`, `next`) with no additional hash map — node lookup is O(n).

## DNS File Format

```
www.example.com=93.184.216.34
www.google.com=8.8.8.8
```

## Build & Run

```bash
g++ -o dns_oop assignment2.cpp
./dns_oop
```

## Cache Capacity

The cache is initialized with a capacity of **5** in `main()`.
