# toy-gc

A small, from-scratch garbage collector in C++23, built to understand real GC mechanics — not to be fast or production-ready. It implements **mark-and-sweep** with an explicit root set, a **generational** young/old split, and a **write barrier** backed by a remembered set.

This is a learning project: every mechanism here (roots, cycle collection, tracing, promotion, write barriers) was built and tested one deliberate step at a time, specifically to understand *why* each piece exists, not just to have a working collector.

## Why a toy object system, not "real" C++ objects

A general-purpose GC for arbitrary C++ objects is impractical — there's no reliable way to discover roots from the C++ stack or distinguish pointers from arbitrary integers in memory. Instead, `toy-gc` defines its own small managed-object world: every collectible object derives from `Object`, every allocation goes through `Heap::allocate<T>`, and every pointer between managed objects is either a raw `Object*` (used internally by the collector) or a `Ref<T>` (used by object types to hold references to other managed objects).

## Core concepts

### `Object`
The base class every collectible type derives from. Holds bookkeeping state used by the collector: a `marked` flag, generation membership (`isOld`), survival count, and a back-pointer to its owning `Heap`. Declares a pure virtual `trace(Visitor&)` that every concrete type must implement to report its own children.

### `Ref<T>`
A thin, type-safe wrapper around a pointer to a managed object, used as the field type inside object types (e.g. `Pair::first`, `Array`'s elements). `Ref` is the single chokepoint through which all mutation of the object graph happens — which is what makes the write barrier possible without touching every assignment site by hand. Each `Ref` knows its **owner** (the object it's a field of), wired in at construction time.

### `Visitor` / tracing
The collector never knows what a `Pair` or `Array` looks like internally. Instead, each object type implements `trace(Visitor&)`, calling `visitor.visit(child)` for each managed pointer it holds. This is the classic visitor pattern — it keeps type-specific layout knowledge inside each type, and lets the same traversal machinery (`MarkVisitor`) drive both minor and full collections.

### `Heap`
Owns all objects (split into `youngObjects` / `oldObjects`), the root set, and the remembered set. Allocation, root management, and both collection modes live here.

## Mark-and-sweep

- **Mark**: starting from the root set, walk the object graph via `trace()`, marking every reachable object. Uses an explicit worklist (not recursion) so traversal depth doesn't blow the C++ call stack on deep or wide object graphs, and marks objects *before* queueing them so reference cycles terminate correctly.
- **Sweep**: any object not marked after the mark phase is unreachable — and therefore garbage, even if it's part of a cycle referencing other garbage. It gets deleted; survivors have their mark bit reset for the next cycle.

This is the core proof-of-concept of the whole project: two objects can point at each other and still be correctly collected, because reachability is defined *from the roots outward*, not by local reference counts.

## Generational collection

Most objects die young — the **generational hypothesis**. `toy-gc` splits the heap into a young generation (all new allocations) and an old generation (objects that have survived several collections), so most collections only need to scan the smaller young generation.

- **Minor collection** (`Heap::minorCollect()`) scans only young objects reachable from young roots — plus anything reachable through the **remembered set** (see below). Old objects that survive the seeding step are never traced into.
- **Promotion**: an object that survives `PROMOTION_THRESHOLD` minor collections is moved into the old generation.
- **Full collection** (`Heap::fullCollect()`) scans everything, young and old — equivalent to a plain mark-and-sweep pass over the whole heap.

### The write barrier

Splitting the heap creates a correctness gap: an **old** object can still be mutated to point at a **young** one (`oldPair->first = newYoungNode`). Since minor collections don't re-scan old objects, that pointer would be invisible to them, and the young object could be wrongly collected even though it's still reachable.

`Ref::operator=` closes this gap. On every assignment, it checks: is the owner old, is the new target young? If so, the owner is added to the **remembered set** — a `std::unordered_set<Object*>` of old objects known to point into the young generation. Minor collections seed their mark phase from this set (in addition to young roots), so the young target is correctly found and kept alive.

**Known simplification:** the remembered set is cleared unconditionally after every minor collection, rather than re-checking whether each entry still points young and re-inserting it if so. In practice this means an old object's young reference stays protected as long as that `Ref` field keeps getting written to, or as long as the young object is also reachable some other way — but a young object reachable *only* through an old field that was set once and never written again could, in principle, be missed by a future minor collection. Fixing this properly (post-trace re-insertion) is a natural next step.

## Project structure

```
toy-gc/
├── CMakeLists.txt
├── include/toygc/
│   ├── object.hpp
│   ├── ref.hpp
│   ├── visitor.hpp
│   ├── markVisitor.hpp
│   ├── heap.hpp
│   └── types/
│       ├── pair.hpp
│       └── array.hpp
├── tests/
│   ├── CMakeLists.txt
│   └── test_mark_sweep.cpp
└── examples/
    ├── CMakeLists.txt
    └── build_cycle.cpp
```

Header-only: everything lives under `include/toygc/`, exposed as a CMake `INTERFACE` library (`toygc::toygc`).

## Building

```bash
cmake -B build
cmake --build build
```

Tests (Catch2, fetched automatically via `FetchContent` — no system install needed (dependencies are fetched via HTTPS archive download, no git required)):

```bash
ctest --test-dir build
```

Example program demonstrating roots, garbage collection, and cycle collection:

```bash
./build/examples/build_cycle
```

## What's proven so far (see `tests/`)

- A rooted object survives collection; an unrooted one is freed.
- A reference cycle with no path from any root is fully collected, even though the objects reference each other.
- A cycle reachable through a root survives; removing that root makes it collectible.
- `Array` (variable-arity children) traces correctly, same as `Pair` (fixed-arity) — proving the visitor pattern generalizes.
- An object promotes to the old generation after surviving enough minor collections.
- Minor collections free young garbage without touching the old generation.
- **The write barrier works**: an old object can be made to point at a freshly allocated young object, and a subsequent minor collection correctly keeps that young object alive via the remembered set — the central promise of generational GC.

## Roadmap / possible next steps

- Fix the remembered-set simplification (re-check and re-insert live old→young entries after each minor collection instead of clearing unconditionally).
- Compaction: move survivors together in memory and update `Ref`s to their new locations, instead of freeing in place.
- More object types (e.g. a `Map`) to further stress-test tracing.
