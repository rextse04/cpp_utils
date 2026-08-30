# <i>FunctorAdaptor</i> {#FunctorAdaptor}
A <i>FunctorAdaptor</i> is a class or alias template that transforms one or more functors into another functor.
Optionally, if a <i>FunctorAdaptor</i> only depends on and does not modify its input functors, it is a <i>PureFunctorAdaptor</i>.

## Requirements
A class or alias template `T` meets the named requirement if it satisfies all requirements below.
For convenience, here, a call to a functor `f` means a call to its function call operator (`operator()`).
### Notations
| Notation(s)       | Definition                                                                   |
|-------------------|------------------------------------------------------------------------------|
| `G`               | Any instance of `T`                                                          |
| `g`               | An expression of type (possibly cv-qualified)`G` and any value category      |
| `f_1`, ..., `f_N` | Functors and references thereto stored within `g` which it <i>depends on</i> |
| `F1`, ..., `FN`   | Respective types of `f_1`, ..., `f_N`                                        |
Here, `g` depends on a functor `f` if a call to `g` potentially uses `f`.
### List of Requirements
1. `G` public inherits from `utils::fp::tuple<F1, ..., FN>`.
2. Every call to `g` is either well-formed, or fails in a SFINAE-friendly manner.
   (Or equivalently, `requires { g(...); }` is either `true` or `false`.)
3. <span style="color:green">(for <i>PureFunctorAdaptor</i>)</span>
   1. `G` is an aggregate type.
   2. Suppose `f_I` is equivalent to `F1(a_I1, ..., a_IMI)`, where `a_1`, ..., `a_IMI` are arbitrary expressions, for @f$I\in[N]@f$.
      Then `g` is equivalent to `G({a_1, ..., a_1M1}, ..., {a_I, a_NMN})`.
   3. `T(std::declval<utils::fp::tuple<F1, ..., FN>>)` deduces to `G`.
   4. For any combination of expressions `g_1`, ..., `g_N`, and `a_1`, ..., `a_M` for some @f$M\in\mathbb{N}@f$,
      if the expression `G(g_1, ..., g_N)(a_1, ..., a_M)` is well-formed, it is equality-preserving
      (with `g_1`, ..., `g_N`, `a_1`, ..., `a_M` as the inputs).