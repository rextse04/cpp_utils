# Named Requirements: <i>TupleLike</i> {#TupleLike}
<i>TupleLike</i> types are those that implement a specified subset of the tuple protocol.
If a type implements a larger subset which is necessary for structural binding, it is also <i>StructuralTupleLike</i>.
Note that the definition of tuple-like types (in this document) differs from (and arguably more meaningful than)
that in the standard library, which is restricted to specific types in `std`.

## Requirements
A type `T` satisfies <i>TupleLike</i> if it fulfills the following requirements:
1. `std::tuple_size<T>::value`, denoted @f$V@f$, is a well-formed integral constant expression.
2. For @f$I\in\{0,...,V-1\}@f$, `typename std::tuple_element<I, T>::type` is well-formed.

Furthermore, `T` satisfies <i>StructuralTupleLike</i> if it also fulfills the following requirements:
3. Let `t` be an object of `T`, and `tr` be a reference (of any category) to `t`.
Denote the const-qualification and reference category of `tr` by `Q` and `R` respectively.
Then for @f$I\in\{0,...,V-1\}@f$, if `std::tuple_element<I, T>::type` is `U`,
`get<I>(tr)` returns a reference `r` of `Q U R` (after reference collapsing), where `get` is discovered through ADL.
Additionally, if `U` is an object type, `r` must refer to a subobject of `t`.

## Associated Concepts
The library provides `utils::meta::tuple_like<T>` and `utils::tuple_like<T>` as equivalent constraints
to <i>TupleLike</i> and <i>StructuralTupleLike</i>, respectively.