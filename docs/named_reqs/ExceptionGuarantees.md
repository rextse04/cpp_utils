# Exception Guarantees {#ExceptionGuarantees}
Exception guarantees describe the behavior a function promises when an exception escapes the function.

## Definitions
A <b>resource</b> is dynamically allocated storage or an object with dynamic storage duration.

A function <b>leaks</b> a resource if an exception prevents a function from releasing a resource following the function's normal semantics.
<b>Releasing</b> a resource refers to the deallocation or destruction of the resource, as appropriate.

After an exception is thrown, the program remains in a <b>valid state</b> if:
1. The invariants of all objects it operate on remain intact.
2. If it is possible to catch the exception, execution can continue afterward, and using or destroying the aforementioned objects
according to their usual semantics is defined.

In particular, it is not necessary for such objects to retain their previous values.

## Requirements
The following exception guarantees are defined in this library. They are listed in strictly increasing order of strength:

1. <i>Weak exception guarantee</i>: The program remains in a valid (but unspecified) state, but the function may leak resources.
2. <i>Basic exception guarantee</i>: The program remains in a valid (but unspecified) state. No resources are leaked.
3. <i>Strong exception guarantee</i>: The observable state of the program is rolled back to the state just before the function call.
No resources that existed before the call are released, and no resources acquired during the call are leaked.
4. <i>Nothrow exception guarantee</i>: No exceptions escape the function, or the program terminates immediately.

A function may additionally provide <i>exception-neutral guarantee</i>,
which offer the following promises when an exception escapes the function when it operates on an object (external to the function):

1. The function propagates the original exception, without swallowing or replacing it.
   (This does not prohibit the function from catching it temporarily to perform cleanup.)
2. The function preserves the exception guarantees provided by the object.

Such a function may still throw exceptions of its own, unrelated to the objects it operates on, of which the behavior is governed
by the exception guarantees specified above.

## Remarks
Unless otherwise specified, all functions in the library provide basic exception guarantee in default, and all templated functions provide exception-neutral guarantee.