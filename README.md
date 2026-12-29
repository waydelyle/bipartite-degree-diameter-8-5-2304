# Bipartite Degree-Diameter (Delta = 8, D = 5) Record Graph on 2,304 Vertices

Explicit witness graphs, compact algebraic lift specification, and standalone C++20 verification suite for a **2,304-vertex, 8-regular bipartite graph of diameter 5 and girth 4**, together with **six verified arc-transitive coset graphs**.

![Diagnostic overview of the 2,304-vertex bipartite (8, 5) graph](figures/diagnostic.png)

## Flagship Bipartite (Delta = 8, D = 5) Result

| Metric | Value |
|---|---|
| Order (`n`) | **2,304** (`1,152` + `1,152` bipartition) |
| Undirected edges (`m`) | **9,216** (exact 8-regular, simple, connected) |
| Exact diameter (`D`) | **5** (verified across all `5,308,416` ordered vertex pairs) |
| Exact girth (`g`) | **4** |
| Distance histogram (ordered pairs) | `[2304, 18432, 119808, 718848, 2532096, 1916928]` |
| Bipartite Moore bound `M_b(8, 5)` | `5,602` (`41.13%` achieved) |
| Combinatorics Wiki bipartite table (rev. 649) | `1,710` (**+594** vertices) |
| Quantavane benchmark (11 Nov 2026) | `1,728` (**+576** vertices, `+33.3%`) |
| Bipartite double-cover ceiling `2 * N(8, 4)` | `2,200` (**+104** vertices) |
| Witness SHA-256 (`witnesses/binary_72.graph`) | `9c195f52143d3c1cc504521fba21758b4bcf633f0c107b1bfe94bdc1036c20dd` |

### Construction and 2026 Route-Chart Context

Recent Oct-Dec 2026 Zenodo deposits established and generalized affine and line-bundle route-chart lifts over finite vector spaces for the unrestricted degree-diameter problem `N(Delta, D)`:

- D. Yugeswardeenoo (27 Oct 2026), *Large graphs of given maximum degree and diameter (Degree-Diameter Problem): 34 constructions*, Zenodo, `10.5281/zenodo.23691325`
- K. Hashimoto (2 Dec 2026), *Generalized Route-Chart Lifts, Algebraic Universality Obstructions, and Infinite Families for the Degree-Diameter Problem*, Zenodo, `10.5281/zenodo.24732729`
- R. Rajiv (4 Dec 2026), *Affine route-chart lifts and edge-pruning constructions for the degree-diameter problem*, Zenodo, `10.5281/zenodo.24817972`

Positioned within this finite-field vector-space lift framework, the present construction targets the **bipartite** degree-diameter problem at `(Delta = 8, D = 5)`. Using a CaDiCaL SAT search over dependent-direction `F_2^4` quotient maps over the 72-element non-abelian base group `G = F_3^2 rtimes Z/8`, we obtain four invertible `F_2`-linear maps `T_0, T_1, T_2, T_3` with direction lists `L = (1, 2, 4, 5)` and `R = (1, 2, 3, 4)` satisfying `T_i(L_i) = R_i` (stored verbatim in [witnesses/dep_72.txt](witnesses/dep_72.txt)). The resulting lift yields `2 * 72 * 16 = 2,304` vertices and matches [witnesses/binary_72.graph](witnesses/binary_72.graph) across all `9,216` undirected edges. Because `2,304 > 2,200 = 2 * N(8, 4)`, the construction strictly surpasses every bipartite double cover of a known `(8, 4)` general graph.

## Six Verified Arc-Transitive Coset Graphs

The [Combinatorics Wiki arc-transitive table](http://combinatoricswiki.org/wiki/The_Degree_Diameter_Problem_for_Arc_Transitive_Graphs) is explicitly unfinished (last edited in 2019), and [Quantavane](https://quantavane.com/achievements/degree-diameter/) provides additional Nov 2026 reference entries. Accordingly, the six arc-transitive coset graphs in [witnesses/arc_transitive/](witnesses/arc_transitive/) are presented strictly as verified comparisons against that unfinished Wiki table and Quantavane Nov 2026, rather than priority claims over classical regular maps or group catalogs.

| Degree | Diameter | Wiki (unfinished) | Quantavane (Nov 2026) | Verified order | Girth | Directed arc orbit (`2m`) | Witness |
|---:|---:|---:|---:|---:|---:|---:|---|
| 4 | 10 | 4,374 | - | **8,610** | 10 | 34,440 / 34,440 | [arc_4_10.graph](witnesses/arc_transitive/arc_4_10.graph) |
| 5 | 7 | 1,500 | - | **2,976** | 8 | 14,880 / 14,880 | [arc_5_7.graph](witnesses/arc_transitive/arc_5_7.graph) |
| 5 | 8 | blank | 3,420 | **6,888** | 9 | 34,440 / 34,440 | [arc_5_8.graph](witnesses/arc_transitive/arc_5_8.graph) |
| 6 | 6 | 162 | 1,092 | **1,820** | 8 | 10,920 / 10,920 | [arc_6_6.graph](witnesses/arc_transitive/arc_6_6.graph) |
| 6 | 7 | blank | 3,420 | **5,700** | 6 | 34,200 / 34,200 | [arc_6_7.graph](witnesses/arc_transitive/arc_6_7.graph) |
| 7 | 6 | 406 | - | **5,676** | 7 | 39,732 / 39,732 | [arc_7_6.graph](witnesses/arc_transitive/arc_7_6.graph) |

Each arc-transitive witness file embeds two explicit vertex permutations generating an automorphism subgroup whose orbit on directed arcs has size exactly `2m`, certifying at least 1-arc-transitivity without relying on external group-theory libraries.

## Reproducible Verification

The standalone verifier [verification/verify.cpp](verification/verify.cpp) requires only a C++20 compiler (zero third-party dependencies). From the repository root:

```sh
# 1. Verify cryptographic digests of all repository files
shasum -a 256 -c SHA256SUMS

# 2. Compile and run the full verification suite
clang++ -std=c++20 -O3 -Wall -Wextra verification/verify.cpp -o verify
./verify witnesses
rm -f verify
```

Running `./verify witnesses` executes four independent verification stages in ~5 seconds:
1. **Flagship graph (`witnesses/binary_72.graph`)**: checks simplicity, exact 8-regularity, connectivity, bipartiteness `(1152, 1152)` with `0` odd edges, exact girth `4`, and exhaustive all-pairs BFS across all `5,308,416` ordered pairs confirming diameter `5` and distance histogram `[2304, 18432, 119808, 718848, 2532096, 1916928]`.
2. **Algebraic reconstruction (`witnesses/dep_72.txt`)**: validates `F_2`-linearity, bijectivity, and `T_i(L_i) = R_i` for all four maps, constructs the semidirect product lift over `G = F_3^2 rtimes Z/8`, and confirms exact edge-for-edge identity across all `9,216` edges.
3. **Six arc-transitive coset graphs**: checks simplicity, regularity, connectivity, exhaustive all-pairs BFS diameter and girth, permutation bijectivity and edge preservation, full vertex orbit, and single directed-arc orbit (`2m / 2m`).
4. **Six hostile negative controls**: synthesizes six targeted mutations (single-edge deletion, degree- and bipartition-preserving 2-edge switch pushing 512 pairs to distance 6, intra-part odd edge addition, degree-preserving odd-cycle switch, duplicate edge insertion, and corrupted automorphism permutation on `arc_4_10.graph`) and verifies that `6 / 6` are strictly rejected.

You can also inspect any single `.graph` file directly via `./verify <path/to/file.graph>`.

## Repository Structure

```text
.
├── LICENSE
├── README.md
├── SHA256SUMS
├── .zenodo.json
├── figures/
│   ├── diagnostic.png
│   └── make_diagnostic.py
├── paper/
│   └── summary.md
├── verification/
│   └── verify.cpp
└── witnesses/
    ├── binary_72.graph
    ├── dep_72.txt
    └── arc_transitive/
        ├── arc_4_10.graph
        ├── arc_5_7.graph
        ├── arc_5_8.graph
        ├── arc_6_6.graph
        ├── arc_6_7.graph
        └── arc_7_6.graph
```

See [paper/summary.md](paper/summary.md) for full mathematical details, algebraic specification, search methodology, negative controls, and literature audit.

## License

Released under the [MIT License](LICENSE).
