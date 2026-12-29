# Bipartite Degree-Diameter (Delta = 8, D = 5) on 2,304 Vertices and Six Arc-Transitive Coset Graphs

29 December 2026 | Wayde Lyle

**Verified lower bound of 2,304 vertices.** The graph in [witnesses/binary_72.graph](../witnesses/binary_72.graph) is simple, connected, undirected, bipartite, and 8-regular, with exact diameter 5 and exact girth 4. Its order exceeds 1,710 in the [Combinatorics Wiki bipartite table (revision 649)](http://combinatoricswiki.org/wiki/The_Degree_Diameter_Problem_for_Bipartite_Graphs) by 594 vertices, exceeds [Quantavane's 1,728](https://quantavane.com/achievements/degree-diameter/bip-8-5/) (11 Nov 2026) by 576 vertices (+33.3%), and exceeds the `2 * N(8, 4) = 2,200` bipartite double-cover ceiling by 104 vertices. The bipartite Moore bound from an edge-rooted tree is `2 * (1 + 7 + 49 + 343 + 2401) = 5,602`, so 2,304 vertices attains 41.13% of the bipartite Moore bound. Neither optimality nor universal publication priority is claimed prior to external curator review.

The [unrestricted degree-diameter table](https://web.mat.upc.edu/francesc.comellas/delta-d/table_degree_diameter.html) already gives 5,445 at `(8, 5)`. No unrestricted, Cayley, or cage record is claimed here.

## Context: 2026 Route-Chart Lifts

Between October and December 2026, three Zenodo deposits developed and generalized affine and line-bundle route-chart lifts over finite vector spaces for the unrestricted degree-diameter problem `N(Delta, D)`:

- D. Yugeswardeenoo (27 Oct 2026), *Large graphs of given maximum degree and diameter (Degree-Diameter Problem): 34 constructions*, Zenodo, `10.5281/zenodo.23691325`
- K. Hashimoto (2 Dec 2026), *Generalized Route-Chart Lifts, Algebraic Universality Obstructions, and Infinite Families for the Degree-Diameter Problem*, Zenodo, `10.5281/zenodo.24732729`
- R. Rajiv (4 Dec 2026), *Affine route-chart lifts and edge-pruning constructions for the degree-diameter problem*, Zenodo, `10.5281/zenodo.24817972`

Those deposits established vector-space lifts and algebraic universality criteria primarily for general (non-bipartite) graphs. In the present work, we adapt finite-field vector-space lifts specifically to the **bipartite** degree-diameter problem at `(Delta = 8, D = 5)`, using a CaDiCaL SAT search over dependent-direction `F_2^4` quotient maps over the 72-element non-abelian base group `G = F_3^2 rtimes Z/8`. This positions the 2,304-vertex witness directly within the 2026 route-chart lift literature while establishing a new verified bipartite lower bound above the double-cover barrier `2 * N(8, 4) = 2,200`.

## Exact Witness and Algebraic Specification

The explicit graph is [witnesses/binary_72.graph](../witnesses/binary_72.graph). Its SHA-256 digest is `9c195f52143d3c1cc504521fba21758b4bcf633f0c107b1bfe94bdc1036c20dd`. The compact certificate [witnesses/dep_72.txt](../witnesses/dep_72.txt) specifies the base semidirect product and four binary linear maps.

Let `G` be the set of triples `(a, b, t)` in `F_3^2 x Z/8`, with group law `(u, t)(v, s) = (u + J^t v, t + s)`, where `J(a, b) = (-b, a)`. Because `J` has order 4, this semidirect product `G = F_3^2 rtimes Z/8` of order 72 is well-defined. Index triples by `a + 3b + 9t`, and take the four right multipliers `S_0, S_1, S_2, S_3` numbered `0, 9, 19, 29`, corresponding to `(0, 0, 0)`, `(0, 0, 1)`, `(1, 0, 2)`, and `(2, 0, 3)`.

Each bipartition class is `G x F_2^4` of size `72 * 16 = 1,152`. Represent each vector in `F_2^4` by an integer `x` in `{0, ..., 15}` with vector addition given by bitwise XOR. The two direction lists `L` and `R` are `(1, 2, 4, 5)` and `(1, 2, 3, 4)`. Each of the last four rows of [witnesses/dep_72.txt](../witnesses/dep_72.txt) gives the complete 16-entry image table of an invertible `F_2`-linear map `T_i` satisfying `T_i(L_i) = R_i`:

- `T_0`: `0 1 13 12 7 6 10 11 15 14 2 3 8 9 5 4`
- `T_1`: `0 11 2 9 15 4 13 6 14 5 12 7 1 10 3 8`
- `T_2`: `0 11 10 1 3 8 9 2 15 4 5 14 12 7 6 13`
- `T_3`: `0 14 6 8 10 4 12 2 5 11 3 13 15 1 9 7`

For every left vertex `(g, x)` and symbol `i` in `{0, 1, 2, 3}`, add the two undirected edges to right vertices `(g S_i, T_i(x) XOR b R_i)` for `b` in `{0, 1}`. Vertex indices within a part are `16 * (9t + 3b + a) + x`, with right vertices shifted by `+1,152`. Distinct right multipliers and nonzero `R_i` guarantee eight distinct neighbors on the left; bijectivity of each `T_i` gives exact degree 8 on the right as well. Each symbol contributes copies of `K_{2,2}`, fixing the girth at 4.

Enumerating all `4^4 = 256` alternating 4-symbol words per side shows that from the identity element `e` in `G` and every starting fiber vector `x` in `F_2^4`, the union of 4-step image fibers covers all 16 vectors in every one of the 72 target group elements (`1,152` same-side targets). Left multiplication invariance extends this to every `g` in `G`, so every same-side vertex pair is connected by a walk of length 4, and every opposite-side pair is within distance 5 via a neighbor of the target. At most `8 + 8 * 7^2 = 400 < 1,152` opposite-side vertices can lie within distance 3, proving diameter exactly 5.

## Independent Verification and Hostile Negative Controls

The standalone C++20 verifier [verification/verify.cpp](../verification/verify.cpp) reads only explicit edge lists and optional permutations, with zero external dependencies. Each `.graph` file starts with header `n m p` (vertex count, undirected edge count, permutation count), followed by `m` endpoint pairs and `p` permutations on `{0, ..., n - 1}`. The verifier checks header validity, endpoint bounds, absence of loops, duplicate edges, and trailing tokens, exact degree ranges, connectivity, bipartiteness via BFS 2-coloring across all components, exhaustive all-pairs BFS for exact diameter, radius, girth, and ordered distance histogram, and exact algebraic edge-for-edge reconstruction from [witnesses/dep_72.txt](../witnesses/dep_72.txt).

Exact verification output on `witnesses/binary_72.graph`:

```text
file=witnesses/binary_72.graph n=2304 m=9216 simple=1 (oob=0,loops=0,dups=0,trailing=0) deg=[8,8] connected=1 components=1 bipartite=1 parts=(1152,1152) odd_edges=0 radius=5 diameter=5 girth=4 ordered_pairs_reached=5308416/5308416 dist_hist=[2304,18432,119808,718848,2532096,1916928]
PASS: dep_72.txt algebraic reconstruction matches binary_72.graph edge-for-edge (9216/9216 undirected edges, 4 invertible F_2-linear maps)
```

The distance histogram sums to `5,308,416 = 2,304^2`, with even-distance shells summing to `1 + 52 + 1,099 = 1,152` per root and odd-distance shells summing to `8 + 312 + 832 = 1,152` per root (see [figures/diagnostic.png](../figures/diagnostic.png)).

To verify verifier sensitivity, six hostile negative controls are synthesized and tested inside `verification/verify.cpp`:

1. `ctrl1_remove_1_edge`: deleting `(0, 1152)` breaks regularity (`deg = [7, 8]`) and pushes diameter to 6 (rejected).
2. `ctrl2_bip_switch`: exchanging right endpoints of `(0, 1152)` and `(2, 1165)` preserves simplicity, 8-regularity, bipartiteness, and girth 4, but pushes 512 ordered pairs to distance 6 (rejected).
3. `ctrl3a_add_odd_edge`: adding intra-part edge `(0, 1)` breaks bipartiteness and regularity (rejected).
4. `ctrl3b_deg_preserving_odd_cycle`: replacing `(0, 1152), (1, 1153)` with `(0, 1), (1152, 1153)` preserves simplicity and exact 8-regularity while breaking bipartiteness (rejected).
5. `ctrl4_dup_edge`: duplicating `(0, 1152)` breaks simplicity (`dups = 1`, rejected).
6. `ctrl5_corrupt_arc_perm`: swapping two entries in the first permutation of `arc_4_10.graph` breaks automorphism preservation (`perms_valid = 0`, rejected).

All `6 / 6` hostile negative controls are strictly rejected.

## Search Summary and Excluded Double-Cover Controls

Base-group enumeration covered semidirect products of cyclic groups and extensions of two-dimensional vector groups by cyclic groups with 4-element connection sets containing the identity, filtering for 4-step alternating coverage in both orientations. Allowing dependent directions in `F_2^4` and using CaDiCaL to select one of 168 quotient maps per symbol yielded both a 2,048-vertex lift over a 64-element controller and the flagship 2,304-vertex lift over the 72-element controller `G = F_3^2 rtimes Z/8`. Testing a 76-vertex controller across 36 direction pairs returned UNSAT for the encoded sufficient clauses (which does not rule out solutions outside the sufficient encoding).

For higher degrees, a ternary lift gave an 11,664-vertex degree-12 bipartite graph of diameter 5, exceeding the Wiki entry of 8,200; however, the ordinary bipartite double of Bhakar's published 6,156-vertex graph from the [UPC degree-diameter archive](https://web.mat.upc.edu/francesc.comellas/delta-d/desc_g/desc_g4.html) already yields 12,312 vertices at degree 12 and diameter 5 (and at degree 13 when adding the cross-part identity matching). Those higher-degree lifts were therefore excluded as controls rather than claimed as records. For degree 8, every bipartite double cover of a known `(8, 4)` graph has order at most `2 * N(8, 4) = 2,200`, and nine published 1,100-vertex degree-8 examples also exhibited a same-side obstruction at diameter 5.

## Additional Arc-Transitive Table Comparisons

The [Combinatorics Wiki arc-transitive table](http://combinatoricswiki.org/wiki/The_Degree_Diameter_Problem_for_Arc_Transitive_Graphs) is explicitly unfinished (last edited in 2019), and [Quantavane](https://quantavane.com/achievements/degree-diameter/) (Nov 2026) supplies additional comparison entries. Blank cells are not numerical improvements, and earlier regular maps, group catalogs, or unpublished constructions may already realize these orders. The six coset graphs in [witnesses/arc_transitive/](../witnesses/arc_transitive/) are documented strictly as verified table comparisons against the unfinished Wiki table and Quantavane Nov 2026.

| Degree | Diameter | Wiki (unfinished) | Quantavane (Nov 2026) | Verified order | Girth | Directed edge orbit |
|---:|---:|---:|---:|---:|---:|---:|
| 4 | 10 | 4,374 | - | [8,610](../witnesses/arc_transitive/arc_4_10.graph) | 10 | 34,440 |
| 5 | 7 | 1,500 | - | [2,976](../witnesses/arc_transitive/arc_5_7.graph) | 8 | 14,880 |
| 5 | 8 | blank | 3,420 | [6,888](../witnesses/arc_transitive/arc_5_8.graph) | 9 | 34,440 |
| 6 | 6 | 162 | 1,092 | [1,820](../witnesses/arc_transitive/arc_6_6.graph) | 8 | 10,920 |
| 6 | 7 | blank | 3,420 | [5,700](../witnesses/arc_transitive/arc_6_7.graph) | 6 | 34,200 |
| 7 | 6 | 406 | - | [5,676](../witnesses/arc_transitive/arc_7_6.graph) | 7 | 39,732 |

Each coset graph is constructed from a projective matrix `h` of order `k` and an involution `t` (sometimes paired with affine maps modulo `m`), with vertices `gH` for `H = <h>` and neighbors `g h^i t H`. Left multiplication by `h` and `t` yields two explicit permutations serialized into each `.graph` file. The C++20 verifier checks bijectivity, edge preservation, full vertex transitivity, and a single orbit over all `2m = n * k` directed arcs without relying on the assumed group presentation. This proves at least 1-arc-transitivity; higher `s`-arc-transitivity is not claimed.

## Literature Audit and Reproducibility

Cross-checks covered the [Combinatorics Wiki general](http://combinatoricswiki.org/wiki/The_Degree_Diameter_Problem_for_General_Graphs), [bipartite](http://combinatoricswiki.org/wiki/The_Degree_Diameter_Problem_for_Bipartite_Graphs), [Cayley](http://combinatoricswiki.org/wiki/The_Degree_Diameter_Problem_for_Cayley_Graphs), and [arc-transitive](http://combinatoricswiki.org/wiki/The_Degree_Diameter_Problem_for_Arc_Transitive_Graphs) tables, [Quantavane](https://quantavane.com/achievements/degree-diameter/), the [Exoo and Jajcay survey (2013)](https://www.combinatorics.org/ojs/index.php/eljc/article/view/DS16), [Leaps degree-diameter](https://leapsinbounds.org/families/degree-diameter/), [OEIS A000066](https://oeis.org/A000066), [Comellas (2024)](https://arxiv.org/abs/2406.18994), [2026 Cayley examples](https://arxiv.org/abs/2606.10954), [2026 lower bounds](https://arxiv.org/abs/2606.15860), [asymptotic bounds](https://arxiv.org/abs/2608.03965), and the Oct-Dec 2026 Zenodo route-chart lift deposits (`10.5281/zenodo.23691325`, `10.5281/zenodo.24732729`, `10.5281/zenodo.24817972`). No competing bipartite `(8, 5)` construction of order `>= 2,304` was located in these sources as of 29 December 2026.

To reproduce all verification checks from the repository root:

```sh
shasum -a 256 -c SHA256SUMS
clang++ -std=c++20 -O3 -Wall -Wextra verification/verify.cpp -o verify
./verify witnesses
rm -f verify
```

To regenerate the diagnostic figure (requires Python 3 with `matplotlib` and `pillow`):

```sh
python3 figures/make_diagnostic.py
```
