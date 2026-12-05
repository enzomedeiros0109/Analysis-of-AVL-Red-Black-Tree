# AVL Tree and Red-Black Tree Analysis

This project compares AVL and Red-Black trees experimentally. Both guarantee O(log n) height, but the AVL tree keeps a stricter balance (lower trees) while the Red-Black tree accepts a looser balance in exchange for fewer restructurings. The C program builds each tree from the same keys, measures build, search, and removal times, and records the tree height and the number of rotations. Python scripts compute the statistics and generate tables and charts.

> **Status:** both trees (with removal), their benchmarks, and the Python analysis (tables, comparison charts, and regressions) are implemented.

## Experiment

- **Input sizes:** n ∈ {1,000, 2,000, 5,000, 10,000, 20,000, 50,000, 100,000, 200,000, 500,000, 1,000,000}.
- **Scenarios:**
  - ascending insertion: keys 1 to n in increasing order;
  - descending insertion: keys n to 1 in decreasing order;
  - random insertion: a random permutation of 1 to n (Fisher-Yates), different in every repetition and every run.
- **Repetitions:** 50 per combination of tree × scenario × n.
- **Same inputs for both trees:** in each repetition the key array, the search array, and the removal order are generated once and the same arrays are given to every tree.
- **Measurements per repetition** (timed in batch with `clock_gettime(CLOCK_MONOTONIC)`):

  | Measurement | Description |
  |---|---|
  | Build time | Total time to insert the n keys into an empty tree |
  | Search time | Total time for n searches of existing keys, drawn at random (with replacement) |
  | Height | Height of the tree after the build (counted in nodes: a single node has height 1) |
  | Rotations | Rotations during the build (a double rotation counts as 2) |
  | Removal time | Total time to remove all n keys in random order until the tree is empty |
  | Removal rotations | Rotations during the removals |

- **Correctness:** each tree has a validation function. AVL: BST property, stored heights, and balance factor in [-1, 1] on every node. Red-Black: BST property, parent pointers, and the five Red-Black properties (every node is red or black, the root is black, NIL leaves are black, a red node has black children, every path from a node to its NIL leaves has the same number of black nodes). It runs after the build, halfway through the removals, and at the end, always outside the timed regions. The program also checks that every search finds its key and every removal succeeds, and stops with an error if any check fails.

## Requirements

- GCC and GNU Make
- Python 3 (for the analysis)

## How to run

From the project root, compile and run the benchmark:

```bash
make        # compiles bin/benchmark
make run        # runs the full benchmark for both trees and writes the CSV files to data/
make run avl    # AVL tree only
make run rbt    # Red-Black tree only
```

A run overwrites the CSV files of the trees it runs and leaves the others untouched. When both trees run, each repetition gives the same keys, searches, and removal order to the AVL tree and then to the Red-Black tree. For a quick check, set `REPETITIONS` in `src/main.c` to a small value (for example 2) before running `make run`.

Other targets: `make clean` (removes compiled files), `make fclean` (removes `bin/`), `make re` (rebuilds from scratch).

Compiler flags: `-Wall -Wextra -std=c11 -O2 -D_POSIX_C_SOURCE=200809L`.

### Analysis (Python)

Prepare the Python environment once, from the project root:

```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r requirements.txt
```

On Ubuntu/Debian, if creating the environment fails because `ensurepip` is missing, install `python3-venv` with `sudo apt install python3-venv`.

Then run the three scripts from the project root, in this order (the chart scripts read the tables):

```bash
.venv/bin/python src/table.py                # statistics tables (CSV + PNG)
.venv/bin/python src/graphics.py             # AVL × Red-Black comparison charts
.venv/bin/python src/theoretical_graphics.py  # regressions against the theoretical models
```

- `table.py`: for each tree and scenario, the mean, sample standard deviation, 95% confidence interval (Student's t), minimum, and maximum of the build, search, and removal times (in milliseconds), and the mean height and mean rotations.
- `graphics.py`: one chart per scenario and metric comparing both trees (build, search, and removal time with 95% confidence interval error bars; mean height; mean build and removal rotations).
- `theoretical_graphics.py`: two regression charts per scenario, each with both trees, using least-squares fits on the means (the coefficients are shown in the legend and printed to the terminal):
  - **Build time:** the measured means, each tree's fit T(n) = c·n·log₂(n) + d, and the pure n·log₂(n) form scaled to the measurement at n = 1,000.
  - **Height:** the measured mean heights, each tree's fit h(n) = a·log₂(n) + b, and the theoretical limits 1.44·log₂(n) (AVL) and 2·log₂(n) (Red-Black).

## Output

One CSV file per tree and scenario, with one row per repetition:

```text
data/avl/avl_crescente.csv
data/avl/avl_decrescente.csv
data/avl/avl_aleatorio.csv
data/red-black/rb_crescente.csv
data/red-black/rb_decrescente.csv
data/red-black/rb_aleatorio.csv
```

Columns (Portuguese headers, times in seconds):

```text
n,repeticao,tempo_construcao_s,tempo_busca_s,altura,rotacoes,tempo_remocao_s,rotacoes_remocao
```

## Project structure

```text
.
├── src/
│   ├── main.c                        # Generates the inputs and runs the benchmarks
│   ├── benchmark/
│   │   └── benchmark.c / .h          # Shared code: input/result structs, timer, CSV, array generation
│   ├── avl/
│   │   ├── tree/avl-tree.c / .h      # AVL tree: insert, remove, search, height, rotations, validation
│   │   └── benchmark/avl-benchmark.c / .h  # AVL measurements for each scenario
│   ├── red-black/
│   │   ├── tree/red-black-tree.c / .h       # Red-Black tree: insert, remove, search, height, rotations, validation
│   │   └── benchmark/rb-benchmark.c / .h    # Red-Black measurements for each scenario
│   ├── table.py                      # Statistics tables
│   ├── graphics.py                   # AVL × Red-Black comparison charts
│   └── theoretical_graphics.py       # Regressions and theoretical models
├── data/
│   ├── avl/, red-black/              # Raw measurements (one CSV per scenario)
│   ├── tables/
│   │   └── {avl,red-black}/{crescente,decrescente,aleatorio}/
│   │       ├── tabela_{construcao,busca,remocao}.csv + table_{avl,rb}_{metric}_{scenario}.png
│   │       └── tabela_altura_rotacoes.csv + table_{avl,rb}_altura_rotacoes_{scenario}.png
│   └── graphics/
│       ├── {crescente,decrescente,aleatorio}/
│       │   └── graph_avl_rb_{construcao,busca,remocao,altura,rotacoes,rotacoes_remocao}_{scenario}.png
│       └── regressao/
│           └── graph_avl_rb_regressao_{construcao,altura}_{scenario}.png
├── docs/
│   └── reference_material.pdf        # Assignment specification
├── Makefile
├── requirements.txt                  # Python dependencies
└── README.md
```

## Benchmark environment

> **Note:** The machine used for this project reports a 13th Gen Intel Core i5-13420H (6 cores, 12 threads), Ubuntu 26.04.1 LTS running in WSL2, and about 11 GiB of RAM available to Linux, with GCC 15.2.0. CPU performance, available memory, the operating environment, compiler settings, and background activity directly affect the execution times in the benchmark data included in this repository. Running the benchmarks on another computer may produce different results.
