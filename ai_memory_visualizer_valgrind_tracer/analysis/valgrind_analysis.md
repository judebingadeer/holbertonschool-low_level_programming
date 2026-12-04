# Valgrind & AI Memory Tracer

## Method
The original C programs were compiled using their Makefile and analyzed with Valgrind Memcheck. Actual diagnostics are included below.

## 1. heap_example.c — Memory Leak
The program allocates a Person structure and a separate name buffer using malloc. The main function correctly frees both allocations for Bob. However, person_free_partial(alice) frees only the Person structure, leaving Alice name buffer allocated.
This is a memory leak caused by lost ownership. Freeing a structure does not automatically release allocations referenced by its pointer fields. The proper cleanup order is free(p->name), followed by free(p).

## 2. aliasing_example.c — Invalid Memory Access
make_numbers allocates one heap array and initializes its elements. The assignment b = a copies the pointer value, so a and b refer to the same allocation. It does not create a new array.
Calling free(a) ends the lifetime of the shared allocation. The pointers remain local variables, but using either to access the freed array is invalid.
The subsequent b[2] access is an invalid read, b[3] = 1234 is an invalid write, and reading b[3] again is another invalid read. All three are use-after-free errors, not double-free.

## 3. Memory Map
Before free: STACK a and b -> same live HEAP integer array.
After free: STACK a and b -> former allocation address; HEAP allocation lifetime ended.
A pointer variable can remain in scope even after the object to which it referred has been deallocated.

## 4. Uninitialized Memory
The integer array is initialized before its valid accesses. Use-after-free must not be confused with an uninitialized-value error. The actual Valgrind logs below must be examined for any additional warnings.

## 5. AI Critical Review
Earlier AI assistance provided predicted diagnostics and line numbers before observing an actual Valgrind run. That evidence was incomplete: predicted output is not the same as a captured diagnostic.
Correction: this report records the actual diagnostic logs from the compiled programs. Findings must be checked against the reported source lines and object lifetimes.
Another misleading explanation is that b = a makes two arrays. This is false because the assignment copies an address, not an allocation.
Another misleading explanation is that use-after-free always causes a segmentation fault. This is false because undefined behavior does not guarantee a crash.

## 6. Actual Valgrind Results

### heap_example.c
```text
==574== Memcheck, a memory error detector
==574== Copyright (C) 2002-2017, and GNU GPL'd, by Julian Seward et al.
==574== Using Valgrind-3.18.1 and LibVEX; rerun with -h for copyright info
==574== Command: /tmp/holberton_memory_lab/programs/heap_example
==574== 
heap_example: allocations and a deliberate leak
  alice=0x4a8d080 name=0x4a8d0d0 age=30
  bob=0x4a8d120 name=0x4a8d170 age=41
==574== 
==574== HEAP SUMMARY:
==574==     in use at exit: 6 bytes in 1 blocks
==574==   total heap usage: 5 allocs, 4 frees, 4,138 bytes allocated
==574== 
==574== 6 bytes in 1 blocks are definitely lost in loss record 1 of 1
==574==    at 0x4848899: malloc (in /usr/libexec/valgrind/vgpreload_memcheck-amd64-linux.so)
==574==    by 0x109211: person_new (heap_example.c:21)
==574==    by 0x1092FA: main (heap_example.c:51)
==574== 
==574== LEAK SUMMARY:
==574==    definitely lost: 6 bytes in 1 blocks
==574==    indirectly lost: 0 bytes in 0 blocks
==574==      possibly lost: 0 bytes in 0 blocks
==574==    still reachable: 0 bytes in 0 blocks
==574==         suppressed: 0 bytes in 0 blocks
==574== 
==574== For lists of detected and suppressed errors, rerun with: -s
==574== ERROR SUMMARY: 1 errors from 1 contexts (suppressed: 0 from 0)
```

### aliasing_example.c
```text
==575== Memcheck, a memory error detector
==575== Copyright (C) 2002-2017, and GNU GPL'd, by Julian Seward et al.
==575== Using Valgrind-3.18.1 and LibVEX; rerun with -h for copyright info
==575== Command: /tmp/holberton_memory_lab/programs/aliasing_example
==575== 
==575== Invalid read of size 4
==575==    at 0x1092F5: main (aliasing_example.c:42)
==575==  Address 0x4a8d088 is 8 bytes inside a block of size 20 free'd
==575==    at 0x484B27F: free (in /usr/libexec/valgrind/vgpreload_memcheck-amd64-linux.so)
==575==    by 0x1092D1: main (aliasing_example.c:38)
==575==  Block was alloc'd at
==575==    at 0x4848899: malloc (in /usr/libexec/valgrind/vgpreload_memcheck-amd64-linux.so)
==575==    by 0x1091E4: make_numbers (aliasing_example.c:12)
==575==    by 0x109272: main (aliasing_example.c:30)
==575== 
==575== Invalid write of size 4
==575==    at 0x109315: main (aliasing_example.c:44)
==575==  Address 0x4a8d08c is 12 bytes inside a block of size 20 free'd
==575==    at 0x484B27F: free (in /usr/libexec/valgrind/vgpreload_memcheck-amd64-linux.so)
==575==    by 0x1092D1: main (aliasing_example.c:38)
==575==  Block was alloc'd at
==575==    at 0x4848899: malloc (in /usr/libexec/valgrind/vgpreload_memcheck-amd64-linux.so)
==575==    by 0x1091E4: make_numbers (aliasing_example.c:12)
==575==    by 0x109272: main (aliasing_example.c:30)
==575== 
==575== Invalid read of size 4
==575==    at 0x109323: main (aliasing_example.c:45)
==575==  Address 0x4a8d08c is 12 bytes inside a block of size 20 free'd
==575==    at 0x484B27F: free (in /usr/libexec/valgrind/vgpreload_memcheck-amd64-linux.so)
==575==    by 0x1092D1: main (aliasing_example.c:38)
==575==  Block was alloc'd at
==575==    at 0x4848899: malloc (in /usr/libexec/valgrind/vgpreload_memcheck-amd64-linux.so)
==575==    by 0x1091E4: make_numbers (aliasing_example.c:12)
==575==    by 0x109272: main (aliasing_example.c:30)
==575== 
aliasing_example: aliasing and use-after-free (Valgrind should report it)
  a=0x4a8d080 b=0x4a8d080 a[2]=22 b[2]=22
  after free(a): b=0x4a8d080 (dangling)
  reading b[2]=22
  wrote b[3]=1234
==575== 
==575== HEAP SUMMARY:
==575==     in use at exit: 0 bytes in 0 blocks
==575==   total heap usage: 2 allocs, 2 frees, 4,116 bytes allocated
==575== 
==575== All heap blocks were freed -- no leaks are possible
==575== 
==575== For lists of detected and suppressed errors, rerun with: -s
==575== ERROR SUMMARY: 3 errors from 3 contexts (suppressed: 0 from 0)
```

## 7. Conclusion
The leak results from incomplete cleanup of a separately allocated object. The invalid accesses result from using aliases after the lifetime of their shared heap allocation ends. These diagnoses follow from concrete memory ownership and lifetime rules.

## References
https://valgrind.org/docs/manual/manual.html
https://wiki.sei.cmu.edu/confluence/display/c/MEM30-C.+Do+not+access+freed+memory
https://github.com/hbtn-edu/ai_memory_visualizer_valgrind_tracer
