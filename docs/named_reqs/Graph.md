# <i>Graph</i> {#Graph}
Many containers are built on graph structures. For instance, `std::set` and `std::map` in the standard library are usually implemented as [red-black trees](https://en.wikipedia.org/wiki/Red%E2%80%93black_tree). Graph containers in this library provide additional utilities for traversing its nodes, allowing custom operations to be performed on a data structure beyond the ones provided by the library. They are summarized in this named requirement.

## Requirements
<i>Graph</i>s can be further classified into <i>FixedGraph</i>s and <i>DynamicGraph</i>s.
A class type `G` meets the named requirement if:
1. Its operations rely on an underlying [directed graph](https://en.wikipedia.org/wiki/Directed_graph) structure @f$G=(V,E)@f$
2. @f$G@f$ has a distinguished root @f$r\in V@f$.
3. For @f$v\in V@f$, there is a total ordering @f$\leq_v@f$ on the children of @f$v@f$.
4. `G` satisfies all requirements below.
### Definitions
| Term | Definition |
| - | - |
| Node/ Vertex | a member of @f$V@f$ |
| Edge | a member of @f$E@f$ |
| In-neighbor (of a node @f$v\in V@f$) | a node @f$w\in V@f$ such that @f$(w,v)\in E@f$ |
| Out-neighbor (of a node @f$v\in V@f$) | a node @f$w\in V@f$ such that @f$(v,w)\in E@f$ |
| Child (of a node @f$v\in V@f$) | a slot in the node structure designated to hold an out-neighbor |

Note that it is possible for a node to have a non-existent child.
### Notations
| Type | Definition |
| - | - |
| `TR` | a type which satisfies `utils::graph_traverser<TR, G>` |
| `S` | a type which satisfies `utils::graph_strategy<S, G>` |
| `SD` | `std::remove_cvref_t<S>` |
| `R` | `SD::result_type` |
| `SS` | `std::span<std::optional<R>>` |

| Value | Definition |
| - | -|
| `graph` | a const instance of `G` |
| `traverser` | an object of type `TR` |
| `strategy` | an object of type `S` |
### Supported Operations
<table>
<tr>
    <th>Expression</th>
    <th>Return Type</th>
    <th>Semantics</th>
</tr>
<tr>
    <td><code>G::node_info</code></td>
    <td>a type which satisfies <code>utils::can_point_to</code></td>
    <td>The type provides information to a traverse about the node it is visiting.</td>
</tr>
<tr>
    <td><code>G::traverse_direction_type</code></td>
    <td>a <i>CopyConstructible</i> object type</td>
    <td>The type represents the direction to the node(s) a traverser should visit next.</td>
</tr>
<tr>
    <td rowspan="2"><code>G::possible_degrees</code></td>
    <td>an <code>std::array</code> of <code>std::size_t</code> <span style="color:green">(for <i>FixedGraph</i>s)</span></td>
    <td>
        The possible numbers of children a node may have.
        The entries of the array must be unique and sorted in increasing order.
        This value must be usable in constant expressions.
    </td>
</tr>
<tr>
    <td><code>utils::dynamic_degree</code> <span style="color:green">(for <i>DynamicGraph</i>s)</span></td>
    <td>
        The number of children of a node is dynamic (i.e. can change in runtime). This value must be usable in constant expressions.
    </td>
</tr>
<tr>
    <td><code>graph.traverse(traverser, strategy)</code></td>
    <td><code>R</code></td>
    <td>
        <b>Effects</b><br>
        Define the procedure <code>P(node)</code> as follows:
        <ol>
            <li>
                Make a pointer <code>info</code> to a <code>const G::node_info</code> about <code>node</code>.
                If <code>node</code> does not exist, <code>info</code> is allowed to be a <code>nullptr</code>
                (of type <code>const G::node_info*</code>).
            </li>
            <li>
                <span style="color:green">(for <i>FixedGraph</i>s)</span>
                If <code>node</code> does not exist, return <code>strategy(graph, info, nullptr, n1, ..., nn)</code>,
                where <code>ni</code> is a literal <code>nullptr</code> for @f$i\in[n]@f$.
                The choice of @f$n@f$ is implementation-defined but must be taken from <code>G::possible_degrees</code>.
            </li>
            <li value="2">
                <span style="color:green">(for <i>DynamicGraph</i>s)</span>
                If <code>node</code> does not exist, return <code>strategy(graph, info, nullptr, SS())</code>.
            </li>
            <li>Otherwise, call <code>traverser(graph, *info)</code> and store the result in a const variable <code>dir</code>.</li>
            <li>
                Let @f$c_1,...,c_n@f$ be an enumeration of the children of <code>node</code> respecting @f$\leq_{\mathrm{node}}@f$.
                Determine the child(ren) of <code>node</code> the traverser should visit next based on <code>dir</code> and
                denote them by @f$c_{i_1},...,c_{i_k}@f$.
                Note that the sequence @f$i_1,...,i_k@f$ need not be sorted (with respect to @f$\leq_{\mathrm{node}}@f$).
            </li>
            <li>If @f$k\geq1@f$, call <code>strategy.prepare(graph, *info, dir)</code> if well-formed.</li>
            <li>
                <span style="color:green">(for <i>FixedGraph</i>s)</span>
                Execute <code>P(c_i_j)</code> and store the result in <code>r_i_j</code> in increasing order of @f$j\in[k]@f$,
                and let <code>p_i_j</code> be the expression <code>std::addressof(r_i_j)</code>.
                For @f$i\in[n]@f$ not in @f$c_{i_1},...,c_{i_k}@f$, define @f$p_i@f$ to be a literal <code>nullptr</code>.
            </li>
            <li value="6">
                <span style="color:green">(for <i>DynamicGraph</i>s)</span>
                Initialize a contiguous range <code>results</code> of @f$n@f$ <code>std::optional&ltR&gt</code>s.
                In increasing order of @f$j\in[k]@f$, execute <code>results[i_j - 1].emplace(P(c_i_j))</code>.
            </li>
            <li>
                <span style="color:green">(for <i>FixedGraph</i>s)</span>
                Return <code>strategy(graph, info, std::addressof(dir), p_1, ..., p_n)</code>.
            </li>
            <li value="7">
                <span style="color:green">(for <i>DynamicGraph</i>s)</span>
                Return <code>strategy(graph, info, std::addressof(dir), SS(results))</code>.
            </li>
        </ol>
        Then the expression is equivalent to calling <code>P(r)</code>.
    </td>
</tr>
</table>