# Lexical Analyzer in C

A C-based lexical analyzer that reads a source file and classifies its lexemes into token categories. The project is a learning implementation of the lexical-analysis stage of a compiler.

## Features

- Recognizes C keywords and identifiers.
- Classifies numeric and string/character constants.
- Recognizes operators and special characters.
- Handles preprocessor directives and comments.
- Tracks source line numbers.
- Reports selected lexical errors, including malformed literals, invalid characters and mismatched or unclosed brackets.

## Technologies and Concepts

- C and GCC
- Character-by-character file processing
- Standard C library character and string functions
- Tokenization, lexical analysis and basic error reporting

## Build

Compile the analyzer implementation files (do not compile the sample input file as a separate translation unit):

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic main.c lexical_analyzer.c keywords.c -o lexical_analyzer
```

## Run

```bash
./lexical_analyzer
```

When prompted, enter a source file path, for example:

```text
input.c
```

Run the program from the repository root if you want to use the included `input.c` sample.

## Project Structure

- `main.c` — accepts a filename, opens it and starts lexical analysis.
- `lexical_analyzer.c` — tokenization, token classification and error reporting.
- `lexical.h` — token types and analyzer declarations.
- `keywords.c`, `keywords.h` — keyword recognition.
- `input.c`, `sample.c` — sample source files to analyze.

## Limitations

This is an educational lexer, not a complete C language front end. It implements a selected set of token rules and does not replace a standards-compliant compiler. Validate behavior against the source examples before relying on its diagnostics.

## Author

Prajjwal Madhav Aware — [GitHub](https://github.com/PrajjwalAware)
