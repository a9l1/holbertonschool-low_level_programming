
# AI Memory Visualizer — Memory Maps

## Objective

Analyze the memory behavior of four C programs by examining their source code and execution results.

This report distinguishes stack and heap memory, tracks variable lifetimes, documents pointer aliasing, and identifies incorrect or misleading memory explanations.

All four programs were compiled using the provided Makefile and executed normally without Valgrind.

---

## 1. stack_example.c

### Execution overview

The program calls:

```c
walk_stack(0, 3);
```

The function recursively calls itself until depth 3.

Each call to `walk_stack` creates its own stack frame containing the local variable `marker`.

Each call to `dump_frame` creates temporary local variables:

- `local_int`
- `local_buf[16]`
- `p_local`

### Observed memory addresses

| Depth | local_int | Address | marker | Address |
|---|---|---|---|---|
| 0 | 100 | 0x16d2ded68 | 0 | 0x16d2dedc4 |
| 1 | 101 | 0x16d2ded28 | 10 | 0x16d2ded84 |
| 2 | 102 | 0x16d2dece8 | 20 | 0x16d2ded44 |
| 3 | 103 | 0x16d2deca8 | 30 | 0x16d2ded04 |

These addresses were observed during one execution and may change between runs.

### Stack memory map

At maximum recursion depth:

```text
STACK

+-----------------------------+
| walk_stack(depth=0)         |
| marker = 0                  |
+-----------------------------+
| walk_stack(depth=1)         |
| marker = 10                 |
+-----------------------------+
| walk_stack(depth=2)         |
| marker = 20                 |
+-----------------------------+
| walk_stack(depth=3)         |
| marker = 30                 |
+-----------------------------+

HEAP

No dynamic allocations.
```

While `dump_frame` is executing, an additional temporary stack frame exists.

For example, at depth 3:

```text
STACK — dump_frame

local_int = 103
p_local ---------> local_int
local_buf[0] = 'D'
local_buf[1] = '\0'
```

### Variable lifetimes

Each recursive call creates a separate instance of `marker`.

A `walk_stack` frame remains active while deeper recursive calls execute.

The variables inside `dump_frame` exist only during that specific function invocation.

When `dump_frame` returns, its local variables cease to exist.

The entry and exit calls to `dump_frame` are separate invocations. They can reuse the same stack addresses without representing the same variable lifetime.

### Pointer relationships

```c
int *p_local = &local_int;
```

The pointer `p_local` stores the address of `local_int`.

Both belong to the same invocation of `dump_frame`.

The pointer does not escape the function.

No invalid pointer access was observed.

---

## 2. heap_example.c

### Execution overview

The program creates two `Person` objects:

```c
alice = person_new("Alice", 30);
bob = person_new("Bob", 41);
```

Each successful call allocates two heap blocks:

1. Memory for the `Person` structure.
2. Memory for the copied name string.

Four heap allocations are created.

### Observed addresses

```text
alice = 0x101195280
alice->name = 0x101195290
alice->age = 30

bob = 0x1011952a0
bob->name = 0x1011952b0
bob->age = 41
```

### Memory map before deallocation

```text
STACK — main()

alice ----------------+
                      |
bob ----------------+ |
                    | |
                    | v
HEAP                |
                    |
+--------------------------+
| Person: Alice            |
| age = 30                 |
| name ----------------+   |
+----------------------|---+
                       |
                       v
              +----------------+
              | "Alice\0"      |
              | 6 bytes        |
              +----------------+

                    |
                    v
+--------------------------+
| Person: Bob              |
| age = 41                 |
| name ----------------+   |
+----------------------|---+
                       |
                       v
              +----------------+
              | "Bob\0"        |
              | 4 bytes        |
              +----------------+
```

Both `alice` and `bob` are stack pointer variables. Their referenced objects and copied names are allocated on the heap.

### Deallocation sequence

The program executes:

```c
free(bob->name);
free(bob);
person_free_partial(alice);
```

The function `person_free_partial` contains:

```c
free(p);
```

It frees only the structure, not the separate allocation referenced by `p->name`.

### Memory map after deallocation

```text
STACK

alice ---> former Person allocation
bob   ---> former Person allocation

HEAP

Alice structure: FREED
Alice name:      STILL ALLOCATED

Bob structure:   FREED
Bob name:        FREED
```

### Variable lifetimes

The local variables `alice` and `bob` exist until `main` returns.

The local pointer `p` in `person_new` exists only while that function executes.

The heap allocations remain alive after `person_new` returns.

Freeing a `Person` structure does not automatically free memory referenced by its pointer members.

### Identified memory error

**Memory leak**

The allocation containing `"Alice"` remains allocated after its owning structure is freed.

The normal execution path leaks six bytes.

---

## 3. aliasing_example.c

### Execution overview

The program allocates an array of five integers:

```c
a = make_numbers(5);
```

Its contents are:

```text
[0, 11, 22, 33, 44]
```

The program then executes:

```c
b = a;
```

Both pointers now refer to the same allocated array.

### Observed addresses

```text
a = 0x102959280
b = 0x102959280

a[2] = 22
b[2] = 22
```

### Memory map before free

```text
STACK — main()

a = 0x102959280 -----+
                     |
b = 0x102959280 -----+
                     |
                     v
HEAP

Address: 0x102959280

+------+------+------+------+------+
|  0   |  11  |  22  |  33  |  44  |
+------+------+------+------+------+
  [0]    [1]    [2]    [3]    [4]

Allocation: 5 * sizeof(int)
Observed platform: 20 bytes
```

### Pointer aliasing

The statement:

```c
b = a;
```

copies the address stored in `a`.

It does not create a new array.

Both pointers refer to the same allocation.

### Deallocation

The program executes:

```c
free(a);
```

The allocation's lifetime ends.

However, the pointer variable `b` still contains the previous address.

### Memory map after free

```text
STACK

a --------+
          |
b --------+
          |
          v

HEAP

Former array allocation:

FREED
No valid array object remains.
```

### Invalid memory accesses

The program executes:

```c
printf("reading b[2]=%d\n", b[2]);
```

Observed output:

```text
reading b[2]=4
```

This is a **use-after-free read**.

The value `4` is not a reliable result because accessing freed memory causes undefined behavior.

The program also executes:

```c
b[3] = 1234;
```

This is a **use-after-free write**.

Writing to freed storage does not restore the allocation's lifetime.

### Variable lifetimes

The variables `a`, `b`, and `n` belong to `main`.

The pointer `arr` belongs to `make_numbers`.

When `make_numbers` returns, `arr` ceases to exist, but its allocated array remains alive.

When `free(a)` executes, the array's lifetime ends.

Neither `a` nor `b` can safely access the former allocation afterward.

### Identified memory errors

- Use-after-free read.
- Use-after-free write.
- Dangling pointer alias.

---

## 4. crash_example.c

### Execution overview

The program initializes:

```c
int *nums = NULL;
int n = 0;
```

It calls:

```c
nums = allocate_numbers(n);
```

Inside `allocate_numbers`, the following condition is evaluated:

```c
if (n <= 0)
    return NULL;
```

Because `n` equals zero, the function returns `NULL`.

No heap allocation occurs.

### Memory map before the crash

```text
STACK — main()

+------------------------+
| n = 0                  |
| nums = NULL            |
+------------------------+

HEAP

No allocated array exists.
```

### Invalid access

The program executes:

```c
nums[0] = 42;
```

Because `nums` is `NULL`, this attempts to write through a null pointer.

### Observed execution

```text
crash_example: deterministic NULL dereference (segmentation fault)
  requesting n=0
zsh: segmentation fault ./crash_example
```

The program terminates before executing the following statements:

```c
printf("  nums[0]=%d\n", nums[0]);
free(nums);
```

### Variable lifetimes

The variables `nums` and `n` belong to `main`.

The variables `arr` and `i` belong to `allocate_numbers`.

The local variables inside `allocate_numbers` cease to exist when that function returns.

No heap allocation is created when `n == 0`.

### Identified memory error

**NULL pointer dereference**

The crash occurs because the caller accesses `nums[0]` without checking whether `allocate_numbers` returned `NULL`.

This is not a use-after-free error because no allocation was freed.

---

## 5. AI Explanation Review

The following examples are illustrative AI-style interpretations reviewed against the actual source code. They are not claimed to be transcripts of an earlier independent AI session.

### Example 1: Stack lifetime

**Incorrect explanation:**

"The local variables printed at entry and exit have the same addresses, so they remain alive during the entire recursive execution."

**Why this is incorrect:**

The calls to `dump_frame` at entry and exit are separate function invocations.

Each creates its own local variables.

The same stack addresses can be reused after earlier temporary variables cease to exist.

**Corrected explanation:**

Each `dump_frame` invocation owns independent automatic variables. The repeated addresses indicate stack storage reuse, not continuous variable lifetime.

### Example 2: Heap memory

**Incorrect explanation:**

"Calling `free(p)` on a structure automatically releases all dynamically allocated memory referenced by its members."

**Why this is incorrect:**

The `Person` structure and the copied name are separate allocations.

The actual `person_free_partial` function only calls `free(p)`.

**Corrected explanation:**

Freeing the structure does not free the separately allocated `name` buffer. Alice's name remains allocated and becomes leaked.

### Example 3: Pointer aliasing

**Incorrect explanation:**

"Since `b[2]` produces an output after `free(a)`, pointer `b` still references a valid array."

**Why this is incorrect:**

The assignment `b = a` copies the pointer value.

It does not duplicate the allocated array.

The call to `free(a)` ends the lifetime of the single shared allocation.

**Corrected explanation:**

The pointer `b` is dangling after `free(a)`. Reading `b[2]` or writing `b[3]` is undefined behavior, regardless of whether the program prints a value or continues execution.

### Example 4: NULL pointer crash

**Incorrect explanation:**

"The program crashes because `malloc` allocated an array that is too small."

**Why this is incorrect:**

The function returns `NULL` immediately when `n <= 0`.

The `malloc` call is never reached.

**Corrected explanation:**

No array is allocated. The crash results from dereferencing `nums` when it is `NULL`.

---

## 6. Final Comparison

| Program | Stack memory | Heap memory | Error |
|---|---|---|---|
| stack_example | Recursive call frames and temporary local variables | None | No invalid access observed |
| heap_example | Local pointers to objects | Four allocations | Memory leak |
| aliasing_example | Two pointers sharing one address | One integer array | Use-after-free |
| crash_example | NULL pointer and integer variable | No allocation | NULL dereference |

## Conclusion

The analysis demonstrates the following memory invariants:

1. Automatic variables exist only during their corresponding function invocations.
2. Heap allocations remain alive until they are explicitly deallocated.
3. Copying a pointer does not copy the referenced allocation.
4. Freeing an allocation invalidates access through all pointers referring to that allocation.
5. Freeing a structure does not automatically free separately allocated memory referenced by its members.
6. A function returning `NULL` must be handled before dereferencing the returned pointer.
7. Output produced after undefined behavior is not reliable evidence of correct memory access.

## Validation

The four programs were compiled successfully using the provided Makefile.

The programs were executed normally without Valgrind.

The observed outputs and the original C source code were used to verify pointer relationships, variable lifetimes, allocation behavior, and invalid memory accesses.

The AI-style explanations were explicitly identified as illustrative examples and corrected using source-code evidence.
