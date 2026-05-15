# Compiler Construction - Assignment 3
## Bottom-Up Parser: SLR(1) and LR(1) Implementation

### Team Members
- Student 1: 22i-1226 - Muhammad Waseem
- Student 2: 22i-0889 - Naveed Ahmed

### Programming Language
C++ (C++17 standard)

### Compilation Instructions

**Using Makefile (Linux/macOS/MinGW):**
```bash
make
```

**Manual compilation (Windows MSVC):**
```powershell
g++ -std=c++17 -Wall -O2 -o parser.exe src/main.cpp src/grammar.cpp src/items.cpp src/parsing_table.cpp src/slr_parser.cpp src/lr1_parser.cpp src/stack.cpp src/tree.cpp
```

### Execution Instructions

**Interactive Menu Mode:**
```bash
./parser          # Linux/macOS
parser.exe        # Windows
```
Then select option 2 to run all test grammars automatically.

**Command Line Mode:**
```bash
# Parse a grammar with input file
./parser input/grammar2.txt input/input_valid.txt

# Parse a grammar only (no input strings)
./parser input/grammar3.txt
```

### Input File Format

**Grammar File:**
- One production per line
- Format: `NonTerminal -> production1 | production2 | ...`
- `->` as arrow symbol
- `|` to separate alternatives (with spaces around it)
- Non-terminals: Multi-character names starting with uppercase (e.g., `Expr`, `Term`, `Factor`)
- Terminals: lowercase letters, operators, keywords
- Epsilon: use `epsilon` or `@`
- Comments: lines starting with `#`

Example:
```
Expr -> Expr + Term | Term
Term -> Term * Factor | Factor
Factor -> ( Expr ) | id
```

**Input File:**
- One input string per line
- Tokens separated by spaces
- Comments: lines starting with `#`

Example:
```
id + id * id
( id + id ) * id
```

### Test Grammars

| File | Description |
|------|-------------|
| `input/grammar1.txt` | Simple expression (addition only) |
| `input/grammar2.txt` | Expression with multiplication and parentheses |
| `input/grammar3.txt` | Classic SLR(1) conflict example (L = R) - LR(1) but not SLR(1) |
| `input/grammar_with_conflict.txt` | Dangling else (ambiguous grammar) |

### Output Files

All output files are generated in the `output/` directory:

| File | Contents |
|------|----------|
| `augmented_grammar.txt` | Augmented grammars with FIRST/FOLLOW sets |
| `slr_items.txt` | Canonical collection of LR(0) items |
| `slr_parsing_table.txt` | SLR(1) parsing tables |
| `slr_trace.txt` | SLR(1) parsing traces |
| `lr1_items.txt` | Canonical collection of LR(1) items |
| `lr1_parsing_table.txt` | LR(1) parsing tables |
| `lr1_trace.txt` | LR(1) parsing traces |
| `comparison.txt` | SLR(1) vs LR(1) comparison |
| `parse_trees.txt` | Parse trees for accepted strings |

### Key Features
- Both SLR(1) and LR(1) parsers fully implemented
- Automatic conflict detection and reporting
- Parse tree generation for accepted strings
- Step-by-step parsing trace display
- Performance comparison (states, table size, construction time)
- Grammar 3 demonstrates LR(1) superiority over SLR(1)

### Known Limitations
- LALR(1) parser is not implemented (only full LR(1))
- Very large grammars may produce many LR(1) states due to state explosion
