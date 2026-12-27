# 0003: Custom AST-based expression parser

Status: Accepted

Date of creation: 27/12/2026

Date of last edit: 27/12/2026

(This was retroactively added when decision records were introduced.)

## Context

The CLI needs to be able to accept arbitrary mathematical formulas from the command arguments in order to work. This requires a parser that can turn a plain string like `2 * x - 3` into a runnable piece of code. This parser should support a considerable amount of mathematical syntax, while also being ergonomic.

## Decision

Convergence should build its own expression parser. The main reason is that none of the existing parsers quite do exactly what the project needs. Furthermore, because extensibility is one of the core principles of Convergence, vendor locking-in the project into an inextensible third-party dependency for a feature that could change so much into the future is questionable at best.

The CLI should have its own custom parser built on the PEGTL project. The PEGTL provides tooling to create custom Parsing Expression Grammars (PEGs) through C++ templates. You can hook the grammar rules into its built-in parse function and have it fire specific functions when the rules match. Using the PEGTL saves a lot of time in hand-rolling a parsing loop and allows focusing on the part that matters: arbitrary expression support. Because the grammar is custom, this allows Convergence to add support for new syntax as the project evolves. Moreover, it can support any kind of execution model for the parsed expression.

The parser should produce an abstract syntax tree (AST) containing nodes that hold references to values, functions or operations. Execution then simply descend the tree recursively from the root and evaluates all operations on the contained values. An AST is the usual choice for parsing expressions and evaluating one is fast enough to not be worrisome. Even if it ever becomes too slow, we can always move to a different execution model anyway, such as bytecode compilation.

The parser should be its own separate library `libexpr`, internal to the CLI, that it links against.

## Alternatives

- Existing libraries, namely `muParser`, `muParserX`, `exprTk` and others. They all either lacked desired features (like support for implicit multiplication) or had too many features that would go unused.
- Hand-rolling the parser instead of using the PEGTL. All of the desired parsing features are about the grammar itself, not how the grammar is parsed, so making a custom parsing loop would be pointless.

## Consequences

Good:

- Supports arbitrary syntax.
- Supports any execution model.
- Supports exactly the features needed by the project.

Bad:

- Very time-consuming to implement.
- Possibly time-consuming to maintain.
