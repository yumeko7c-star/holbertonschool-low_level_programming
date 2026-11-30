# Memory Maps and Runtime Analysis (`Task 0: AI Memory Visualizer`)

This document provides step-by-step memory maps for the mandatory C programs (`stack_example.c` and `aliasing_example.c`), contrasting stack and heap allocations, variable lifetimes, pointer aliasing, and documenting corrections made to initial AI-generated assumptions.

---

## 1. Program 1: `stack_example.c`

### Overview
`stack_example.c` demonstrates automatic (stack) memory allocation across recursive function calls (`walk_stack`) and short-lived helper function frames (`dump_frame`). No heap memory (`malloc`/`free`) is allocated in this program.

### Key Execution Points & Memory Map

#### A. Entry into `main()` and `walk_stack(depth=0, max_depth=3)`
* **Memory Region:** Stack only (grows downward from higher to lower virtual addresses).
* **Stack Frame (`main`):** Invokes `walk_stack(0, 3)`.
* **Stack Frame (`walk_stack` — depth 0):**
  * `depth` (`int`): `0` (lifetime: until `walk_stack(0, 3)` returns).
  * `max_depth` (`int`): `3` (lifetime: until `walk_stack(0, 3)` returns).
  * `marker` (`int`): `0`, stored at `&marker = 0x7ffca80cd894` (lifetime: frame-scoped).

#### B. Recursive Descent (`depth = 0` to `depth = 3`)
Each recursive call pushes a new stack frame at a lower memory address (offset by `0x30` / 48 bytes per frame on x86_64):

| Recursion Depth | `walk_stack` `&marker` | `marker` Value | `dump_frame` `&local_int` | `dump_frame` `local_buf` | `local_buf[0]` |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `depth = 0` | `0x7ffca80cd894` | `0` | `0x7ffca80cd844` | `0x7ffca80cd850` | `'A'` |
| `depth = 1` | `0x7ffca80cd864` | `10` | `0x7ffca80cd814` | `0x7ffca80cd820` | `'B'` |
| `depth = 2` | `0x7ffca80cd834` | `20` | `0x7ffca80cd7e4` | `0x7ffca80cd7f0` | `'C'` |
| `depth = 3` | `0x7ffca80cd804` | `30` | `0x7ffca80cd7b4` | `0x7ffca80cd7c0` | `'D'` |

* **Inside `dump_frame(label, depth)`:**
  * `local_int` (`int`): `100 + depth` (Stack).
  * `local_buf` (`char[16]`): 16-byte local array on the Stack.
  * `p_local` (`int *`): Pointer stored on the Stack holding the address `&local_int`.
  * **Lifetime Rule:** `local_int`, `local_buf`, and `p_local` exist **only** while `dump_frame` is executing. Upon reaching the closing brace `}`, the frame is popped and `p_local`'s target address ceases to be valid.

#### C. Stack Unwinding (`[exit]` from `depth = 3` back to `depth = 0`)
* At `depth = 3`, the condition `depth < max_depth` (`3 < 3`) evaluates to false.
* `dump_frame("exit", 3)` is called, followed by `dump_frame("exit", 2)`, `dump_frame("exit", 1)`, and finally `dump_frame("exit", 0)`.
* Notice that `dump_frame("exit", 0)` reuses the exact same stack addresses (`&local_int = 0x7ffca80cd844`, `local_buf = 0x7ffca80cd850`) previously occupied by `dump_frame("enter", 0)` because that earlier frame was already destroyed upon return.

---

## 2. Program 2: `aliasing_example.c`

### Overview
`aliasing_example.c` demonstrates dynamic (heap) allocation, pointer aliasing (`b = a`), and a deliberate **Use-After-Free (UAF)** bug after `free(a)` is called.

### Key Execution Points & Memory Map

#### Point 1: Inside `make_numbers(n = 5)` (Lines 4–20)
* **Stack (`make_numbers` frame):**
  * `n` (`int`): `5`
  * `i` (`int`): `0` to `5`
  * `arr` (`int *`): Initially `NULL`, then assigned the heap block address returned by `malloc` (e.g., `0x55a1b2c012a0`).
* **Heap Allocation (Line 12):**
  * `malloc((size_t)5 * sizeof(int))` allocates **20 bytes** (`5 * 4 bytes`) on the Heap.
  * Initialized contents: `[0, 11, 22, 33, 44]`.
* **Function Exit (Line 19):**
  * `make_numbers` returns the heap address (`0x55a1b2c012a0`).
  * Stack variables `n`, `i`, and `arr` are destroyed, **but the 20-byte heap block remains alive** until explicitly freed.

#### Point 2: Ownership Assignment & Aliasing in `main()` (Lines 30–36)
* **Stack (`main` frame):**
  * `n` (`int`): `5`
  * `a` (`int *`): `0x55a1b2c012a0` (Primary owner of the 20-byte heap block).
  * `b` (`int *`): `0x55a1b2c012a0` (Created at line 34 via `b = a;`).
* **Aliasing State:** Both `a` and `b` reside in `main`'s stack frame as distinct pointer variables, yet both store the exact same heap address (`0x55a1b2c012a0`). Reading `a[2]` and `b[2]` accesses the same memory offset (`base + 2 * sizeof(int)`), yielding `22` for both.

#### Point 3: Deallocation via `free(a)` (Line 38)
* **Heap State:** `free(a)` deallocates the 20-byte block at `0x55a1b2c012a0` and returns it to the allocator. The lifetime of the heap object ends immediately at line 38.
* **Stack State (`a` and `b`):** `free(a)` does **not** modify the pointer variables themselves. Both `a` and `b` still hold `0x55a1b2c012a0`, turning both into **dangling pointers**.

#### Point 4: Use-After-Free via Alias `b` (Lines 42–45)
* **Line 42 (`b[2]`):** Performs an **invalid 4-byte read** from deallocated heap memory (`0x55a1b2c012a0 + 8`).
* **Line 44 (`b[3] = 1234`):** Performs an **invalid 4-byte write** into deallocated heap memory (`0x55a1b2c012a0 + 12`), corrupting freed heap metadata/memory and triggering Undefined Behavior (UB).

---

## 3. Critical Review & Correction of AI-Generated Explanations

During analysis, an AI assistant was prompted to trace the memory behavior of both programs. Below are specific inaccuracies identified in the AI's initial output and how they were corrected:

### AI Mistake 1: Misinterpreting `dump_frame` Stack Frame Persistence (`stack_example.c`)
* **What the AI claimed:** The AI initially described `dump_frame("enter", 0)` and `dump_frame("exit", 0)` as allocating two separate stack frames at different offsets below `walk_stack(0, 3)`, suggesting both frames existed in the call stack trace simultaneously.
* **Why it was wrong:** `dump_frame` is not recursive; it executes synchronously and returns **before** `walk_stack` recurses (`walk_stack(depth + 1, max_depth)`). Once `dump_frame("enter", 0)` returns, its stack frame is popped immediately. When `dump_frame("exit", 0)` is called later during unwinding, the stack pointer (`RSP`) is at the exact same position, so the new frame reuses the exact same memory addresses (`&local_int = 0x7ffca80cd844`, `local_buf = 0x7ffca80cd850`), as verified by the program's runtime output.
* **Correction applied:** Explicitly documented that `dump_frame`'s lifetime ends before each recursive call and proved address reuse by matching the `[enter]` and `[exit]` addresses at identical recursion depths.

### AI Mistake 2: Confusing Pointer Variable Lifetime with Heap Object Lifetime (`aliasing_example.c`)
* **What the AI claimed:** The AI stated that *"after `free(a)` on line 38, pointer `b` is destroyed and points to `NULL` or an unmapped address, causing an immediate crash on line 42."*
* **Why it was wrong:**
  1. `b` is a local variable on `main`'s **stack**, so its lifetime does not end until `main()` returns at line 47.
  2. Calling `free(a)` only ends the lifetime of the **heap allocation**; it never zeroes out `a` or its alias `b`. `b` retains the exact old heap address (`0x...2a0`) as a **dangling pointer**.
  3. Reading `b[2]` and writing `b[3] = 1234` does not necessarily trigger an immediate segmentation fault if the allocator has not yet unmapped the page; instead, it causes silent memory corruption (Undefined Behavior) that requires Valgrind (`Memcheck`) to detect deterministically.
* **Correction applied:** Separated the stack lifetime of pointer variables `a` and `b` from the heap lifetime of the 20-byte array, clarified that `b` retains the stale heap address as a dangling pointer, and accurately classified lines 42 and 44 as Use-After-Free (`Invalid read`/`Invalid write`) rather than a guaranteed crash.
