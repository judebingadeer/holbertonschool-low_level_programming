# AI Memory Visualizer — Memory Maps and Critical Review

## 1. Objective

This analysis examines three C programs from the official Holberton
AI Memory Visualizer + Valgrind Tracer programs bundle:

- `stack_example.c` — mandatory
- `aliasing_example.c` — mandatory
- `heap_example.c` — optional additional analysis

The purpose is to identify stack frames, heap allocations, pointer
relationships, object lifetimes, and memory errors.

The analysis is based on the actual C source code. The programs are
compiled using the provided Makefile and run without Valgrind for this task.

Memory addresses shown during execution are process-specific.
Actual addresses may change between runs because of address space
layout randomization (ASLR).

The diagrams below use symbolic locations rather than fabricated
numeric addresses.

---

## 2. Stack and Heap Fundamentals

### Stack

The stack is used for automatic local variables, function parameters,
and function activation records.

Each recursive function call has a separate activation record.

Automatic local variables stop existing when execution leaves their
scope or their function activation finishes.

A pointer to an expired automatic object must not be dereferenced.

### Heap

Heap allocations are created dynamically by functions such as malloc().

A successful allocation remains allocated until it is released by
free(), or until the process terminates.

The end of the function that called malloc() does not automatically
release the allocated heap block.

A local pointer variable and the heap object it points to have
different lifetimes.

### Ownership and Aliasing

Aliasing occurs when two or more pointers refer to the same object.

Assigning one pointer to another copies the address, not the data
stored at that address.

Calling free() releases a heap allocation, not the pointer variables
that happen to contain its address.

Any remaining aliases to the freed object become dangling pointers.

A dangling pointer must not be dereferenced.

---

# 3. Program One: stack_example.c

## 3.1 Relevant Source Behavior

The program defines:

- `dump_frame(const char *label, int depth)`
- `walk_stack(int depth, int max_depth)`
- `main(void)`

The call in main is:

    walk_stack(0, 3);

Inside walk_stack:

    int marker = depth * 10;

    dump_frame("enter", depth);

    if (depth < max_depth)
        walk_stack(depth + 1, max_depth);

    dump_frame("exit", depth);

Inside dump_frame:

    int local_int = 100 + depth;
    char local_buf[16];
    int *p_local = &local_int;

Only the first two elements of local_buf are explicitly assigned:

    local_buf[0] = 'A' + (char)depth;
    local_buf[1] = '\0';

The other elements are not initialized.

## 3.2 Memory State: Entry into main

Conceptual stack:

    STACK
    +---------------------------+
    | main() activation         |
    +---------------------------+

    HEAP
    No explicit allocation

main calls walk_stack(0, 3).

## 3.3 Memory State: First Recursive Call

At depth = 0:

    STACK
    +--------------------------------+
    | walk_stack(depth=0)            |
    | max_depth = 3                  |
    | marker = 0                     |
    +--------------------------------+
    | main()                         |
    +--------------------------------+

The marker variable belongs to the depth-0 invocation.

Its lifetime extends until that invocation returns.

walk_stack invokes dump_frame("enter", 0).

While dump_frame executes:

    STACK
    +--------------------------------+
    | dump_frame("enter", 0)         |
    | local_int = 100                |
    | local_buf[0] = 'A'             |
    | local_buf[1] = '\0'            |
    | p_local = &local_int           |
    +--------------------------------+
    | walk_stack(depth=0)            |
    | marker = 0                     |
    +--------------------------------+
    | main()                         |
    +--------------------------------+

The pointer p_local aliases local_int through its address.

Both p_local and local_int are automatic local variables
of the SAME dump_frame invocation.

No heap allocation is involved.

When dump_frame returns, its activation ends and these
local objects cease to exist.

The containing walk_stack activation remains active.

## 3.4 Memory State: Recursive Calls

The recursive sequence is:

    main
      |
      +-- walk_stack(0, 3)
            marker = 0
            |
            +-- walk_stack(1, 3)
                  marker = 10
                  |
                  +-- walk_stack(2, 3)
                        marker = 20
                        |
                        +-- walk_stack(3, 3)
                              marker = 30

At the deepest point:

    STACK — CONCEPTUAL VIEW

    +------------------------------+
    | walk_stack depth 3           |
    | marker = 30                  |
    +------------------------------+
    | walk_stack depth 2           |
    | marker = 20                  |
    +------------------------------+
    | walk_stack depth 1           |
    | marker = 10                  |
    +------------------------------+
    | walk_stack depth 0           |
    | marker = 0                   |
    +------------------------------+
    | main                         |
    +------------------------------+

Every marker is a different automatic object.

The identical variable name does not mean that recursion
shares one marker variable.

No single dump_frame activation remains active across all
recursive calls: each call to dump_frame returns before
walk_stack recurses further.

## 3.5 Memory State: Returning from Recursion

At depth 3, depth < max_depth is false.

The function calls:

    dump_frame("exit", 3);

That is a NEW dump_frame invocation.

It creates NEW automatic local objects.

The program then returns from walk_stack depth 3.

The remaining calls resume in this order:

    walk_stack depth 2
    walk_stack depth 1
    walk_stack depth 0
    main

Each level invokes dump_frame("exit", depth) before returning.

The exit dump_frame calls do not revive the local variables
from the earlier enter dump_frame calls.

Stack storage may be reused, but reuse of a numeric address
does not make two separate object lifetimes the same object.

## 3.6 Stack Addresses and Interpretation

The program prints addresses using %p.

The addresses of markers for simultaneously active recursion
levels may differ.

The exact numeric addresses and ordering are implementation-
and execution-dependent.

The program does not guarantee that the stack grows toward
lower addresses on every C implementation.

The address of local_int may appear identical across multiple
sequential dump_frame invocations because their lifetimes
do not overlap and stack storage can be reused.

That does NOT establish shared ownership or a shared object.

## 3.7 Ownership and Lifetime Summary

Object: marker

    Storage: automatic
    Owner/lifetime: one walk_stack invocation
    Lifetime ends: when that invocation returns

Object: local_int

    Storage: automatic
    Owner/lifetime: one dump_frame invocation
    Lifetime ends: when dump_frame returns

Object: local_buf

    Storage: automatic
    Length: 16 chars
    Initialized contents: first character and NUL terminator
    Lifetime ends: when dump_frame returns

Object: p_local

    Storage: automatic pointer variable
    Points to: local_int in the same dump_frame call
    Lifetime ends: when dump_frame returns

There are no explicit heap allocations in this program.

---

# 4. Program Two: aliasing_example.c

## 4.1 Relevant Source Behavior

The function make_numbers(int n) allocates an integer array:

    arr = (int *)malloc((size_t)n * sizeof(int));

For n = 5, it initializes the elements with:

    arr[i] = i * 11;

The five values are:

    index:  0   1   2   3   4
    value:  0  11  22  33  44

make_numbers returns the allocation's address.

In main:

    a = make_numbers(n);
    b = a;

Later:

    free(a);

The program then accesses:

    b[2]
    b[3] = 1234

Both accesses occur AFTER the allocation has been freed.

## 4.2 Memory State: Before Allocation

    STACK — main()

    +---------------------+
    | a = NULL            |
    | b = NULL            |
    | n = 5               |
    +---------------------+

    HEAP

    No allocation yet

## 4.3 Memory State: During make_numbers

make_numbers contains automatic local variables:

    int i = 0;
    int *arr = NULL;

After successful malloc:

    STACK
    +--------------------------------+
    | make_numbers                   |
    | n = 5                          |
    | i = iteration index            |
    | arr = H1                       |
    +--------------------------------+
    | main                           |
    | a = NULL                       |
    | b = NULL                       |
    | n = 5                          |
    +--------------------------------+

    HEAP

    H1:
    +----+----+----+----+----+
    |  0 | 11 | 22 | 33 | 44 |
    +----+----+----+----+----+
       0    1    2    3    4

H1 represents one dynamically allocated array.

The allocation size is 5 * sizeof(int).

The exact number of bytes depends on sizeof(int)
for the target platform.

## 4.4 Memory State: After make_numbers Returns

make_numbers returns a pointer to H1.

Its own local variables arr and i cease to exist.

However, the allocated heap block remains alive.

    STACK — main()

    +---------------------+
    | a = H1              |
    | b = NULL            |
    | n = 5               |
    +---------------------+

    HEAP — H1

    +----+----+----+----+----+
    |  0 | 11 | 22 | 33 | 44 |
    +----+----+----+----+----+

This is a correct use of dynamically allocated memory.

Returning the pointer does not destroy the heap allocation.

## 4.5 Memory State: Pointer Aliasing

The statement:

    b = a;

copies the address in a into b.

It does not allocate new memory and does not copy the array.

    STACK — main()

      a -----+
             |
             v
            H1
             ^
             |
      b -----+

    HEAP — H1

    +----+----+----+----+----+
    |  0 | 11 | 22 | 33 | 44 |
    +----+----+----+----+----+

Both a[2] and b[2] refer to the same integer.

Before free:

    a[2] == 22
    b[2] == 22

These reads are valid while H1 remains allocated.

There is ONE heap allocation, not two.

## 4.6 Memory State: After free(a)

The statement:

    free(a);

ends the lifetime of the heap allocation H1.

It does not automatically modify the values stored
in the local pointer variables a and b.

    STACK — main()

    a = old H1 address (dangling)
    b = old H1 address (dangling)

    HEAP — H1

    +---------------------------+
    | FREED — NO LIVE OBJECT    |
    +---------------------------+

Both a and b are now dangling pointers.

The pointer variable b still exists on the stack,
but the heap object that it previously referenced
has been deallocated.

The program must not access elements through either pointer.

Assigning NULL to a after free would not make b valid.

## 4.7 Invalid Read

The program executes:

    printf("  reading b[2]=%d\n", b[2]);

Evaluating b[2] attempts to read an int from H1
after the allocation's lifetime ended.

This is a use-after-free and an invalid memory read.

The C language does not guarantee which number appears.

Even if the output happens to show 22, the read is invalid.

A normal run can seem successful despite undefined behavior.

## 4.8 Invalid Write

The program also executes:

    b[3] = 1234;

This writes through a dangling pointer.

It is a use-after-free and invalid memory write.

The assignment does not revive the freed object.

The later read of b[3] is also invalid.

Consequences are not deterministic:

- The program might print seemingly correct values.
- It might crash.
- It might produce unexpected values.
- The allocator or memory-checking tools might detect the misuse.

The source establishes the invalid operations,
not a guaranteed crash or guaranteed output.

## 4.9 Ownership Correction

The intended ownership relationship is:

    One heap allocation
          |
          +-- a: alias
          |
          +-- b: alias

Neither pointer is independently entitled to free
a separate allocation, because there is only one block.

A sound policy is to designate one pointer or scope
as the owner and ensure the allocation is freed exactly once
after all required accesses have finished.

A corrected high-level sequence would be:

    allocate
    initialize
    create alias
    read or modify while allocated
    stop using aliases
    free exactly once
    do not dereference either old pointer

The original program intentionally violates this sequence.

---

# 5. Program Three: heap_example.c

## 5.1 Relevant Source Behavior

The example declares:

    typedef struct Person
    {
        char *name;
        int age;
    } Person;

The function person_new() allocates two separate blocks:

    Person *p = (Person *)malloc(sizeof(Person));

and:

    p->name = (char *)malloc(len + 1);

It copies the name into the second block.

In main:

    alice = person_new("Alice", 30);
    bob = person_new("Bob", 41);

This creates four heap allocations if both calls succeed.

## 5.2 Memory Map After Both Allocations

    STACK — main()

    +------------------------------+
    | alice = H1                   |
    | bob   = H3                   |
    +------------------------------+

    HEAP

    H1: Person for Alice
    +------------------------------+
    | name = H2                    |
    | age  = 30                    |
    +------------------------------+
               |
               v
    H2: name buffer
    +------------------------------+
    | A l i c e \0                 |
    +------------------------------+

    H3: Person for Bob
    +------------------------------+
    | name = H4                    |
    | age  = 41                    |
    +------------------------------+
               |
               v
    H4: name buffer
    +------------------------------+
    | B o b \0                     |
    +------------------------------+

Each Person object and its name buffer are separate allocations.

H2 contains six characters including the terminator.

H4 contains four characters including the terminator.

The string literals supplied to person_new are not
the heap name buffers created by malloc.

person_new copies the character contents into new buffers.

## 5.3 Stack Frames During Allocation

While person_new executes, its local pointer p,
index i, and length len are automatic variables.

The Person object and its name buffer are heap allocations.

When person_new returns, its local variables cease to exist,
but both successful heap allocations remain allocated.

The returned pointer is stored in alice or bob.

The caller is responsible for eventually releasing
each allocation.

## 5.4 Bob Is Freed Correctly

The program executes:

    free(bob->name);
    free(bob);

This releases H4 first and H3 second.

Afterward, bob is a dangling pointer value,
but the program does not dereference it again.

Both allocations belonging to Bob are released.

## 5.5 Alice Is Freed Incompletely

The helper person_free_partial contains:

    free(p);

It does NOT execute:

    free(p->name);

When called with alice, it releases H1.

But H2, the separately allocated name buffer,
remains allocated.

    STACK — main()

    alice = old H1 address (dangling)
    bob   = old H3 address (dangling)

    HEAP

    H1: FREED
    H2: ALLOCATED, no remaining accessible owner
    H3: FREED
    H4: FREED

This is a memory leak.

The source provides no remaining live pointer
through which H2 can be freed after H1 is released.

H2 is not automatically freed because its address
was stored inside the Person structure.

Calling free() on a structure does not recursively free
heap allocations referenced by the structure's fields.

## 5.6 Allocation Failure Path

If allocation of p->name fails inside person_new,
the function frees p and returns NULL.

That specific failure path cleans up the successful
Person allocation.

However, if main has already created an Alice Person
and then a later allocation fails, the cleanup performed
by person_free_partial can still leak Alice's name buffer.

Ownership must be handled correctly in success paths
and failure paths.

## 5.7 Correct Deallocation Principle

A complete Person cleanup function should release
the name buffer before releasing the Person object.

Conceptual corrected order:

    free(p->name);
    free(p);

The original program is intentionally written with
partial cleanup so that the leak can be studied.

---

# 6. AI Explanation Review and Corrections

## 6.1 Review Method

AI-generated memory descriptions were treated as hypotheses.

The explanations were checked against:

- The actual source statements.
- The creation and termination of each object lifetime.
- The distinction between pointer variables and pointees.
- The order of recursive calls, malloc(), and free().
- The limits of what a normal program run can prove.

The following are specific incomplete or misleading
AI-style interpretations and their corrections.

## 6.2 Incorrect Claim: Returning Destroys Heap Memory

Incomplete AI explanation:

"When make_numbers returns, its local arr pointer disappears,
so the allocated array disappears too."

Why this is wrong:

The pointer variable arr has automatic lifetime,
but the dynamically allocated array does not.

The call to malloc creates a separate heap object
whose lifetime is not tied to the function activation.

Correction:

The returned pointer is assigned to a in main.
The array remains allocated and valid until free(a).

## 6.3 Incorrect Claim: Two Pointers Mean Two Allocations

Misleading AI explanation:

"After b = a, there are two integer arrays:
one owned by a and one owned by b."

Why this is wrong:

The assignment only copies a pointer value.

No malloc occurs in the statement b = a.

Correction:

Both pointers refer to the same array H1.
Changes through either alias would affect the same object
while the allocation is alive.

After free(a), both pointers refer to memory that is
no longer a live allocated object.

## 6.4 Incorrect Claim: Freed Memory Is Always Zeroed

Misleading AI explanation:

"After free(a), b[2] becomes zero because free clears memory."

Why this is wrong:

The C language does not require free() to zero memory.

More importantly, accessing b[2] after free(a)
is undefined behavior.

Correction:

The value of b[2] after the free must not be relied on.
The correct conclusion is an invalid read from freed memory,
not a specific integer result.

## 6.5 Incorrect Claim: Recursive Calls Share One Local

Incomplete AI explanation:

"walk_stack has one marker variable that keeps changing
from 0 to 10 to 20 to 30."

Why this is wrong:

Each recursive call is a separate invocation with
its own automatic marker object.

Correction:

At maximum recursion depth, four walk_stack invocations
are simultaneously active, with four distinct marker objects.

The values are 0, 10, 20, and 30.

## 6.6 Incorrect Claim: Freeing a Structure Frees Its Fields

Misleading AI explanation:

"free(alice) releases the Person and Alice's name."

Why this is wrong:

Alice's name was allocated by a separate malloc call.

The Person only stores a pointer to the name buffer.

Correction:

The name buffer must be freed separately before the Person.

The original partial cleanup leaks that allocation.

---

# 7. Final Comparison

| Program | Stack Behavior | Heap Behavior | Main Finding |
|---|---|---|---|
| stack_example.c | Recursive frames and temporary dump_frame locals | No explicit allocation | Independent lifetimes and stack storage reuse |
| aliasing_example.c | Two local pointers alias one allocation | One array allocated and freed | Invalid read and write after free |
| heap_example.c | Local pointers to Person allocations | Separate Person and name buffers | Leaked name allocation from incomplete cleanup |

---

# 8. Conclusions

The examples demonstrate that understanding memory requires
tracking objects rather than only tracking variable names.

In stack_example.c, each recursive invocation has
its own activation record and automatic local objects.

In aliasing_example.c, assigning one pointer to another
does not duplicate an allocation. The use-after-free occurs
because the allocated object's lifetime has ended while
aliases to its former address remain.

In heap_example.c, a structure and the heap data referenced
by its fields have independent allocations and must be
released separately.

The key distinction is between the lifetime of a pointer
variable and the lifetime of the object to which it refers.

A printed address or apparently successful execution does
not prove that memory access was valid.

All conclusions about invalid accesses are based on
the C source and object lifetimes, not on assuming
a specific outcome from undefined behavior.

---

# 9. References

1. Holberton programs bundle:
   https://github.com/hbtn-edu/ai_memory_visualizer_valgrind_tracer

2. Valgrind User Manual:
   https://valgrind.org/docs/manual/manual.html

3. SEI CERT C — MEM30-C:
   https://wiki.sei.cmu.edu/confluence/display/c/MEM30-C.+Do+not+access+freed+memory

4. Source files examined:
   - programs/stack_example.c
   - programs/aliasing_example.c
   - programs/heap_example.c

## AI Usage Disclosure

An AI assistant was used to help structure and explain
the memory states and draft conceptual diagrams.

The analysis distinguishes source-established behavior
from execution-dependent observations.

The correction examples document inaccuracies that can
occur in AI-generated explanations. They are examples of
claims to challenge, not evidence of a separate archived
AI response.

The student should personally verify the analysis
against source code and program execution before
submitting it for manual peer review.
