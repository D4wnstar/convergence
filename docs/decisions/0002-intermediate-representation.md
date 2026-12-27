# 0002: Intermediate representation

Status: Accepted

Date of creation: 27/12/2026

Date of last edit: 27/12/2026

(This was retroactively added when decision records were introduced.)

## Context

Saving data to disk is a fairly obvious part of the project, since the computed results must be persisted somewhere after the program ends. While serializing numbers and strings isn't inherently hard, doing so in a way that supports the myriad of file formats out there without turning the codebase into tangled mess of spaghetti is. Convergence shouldn't favor certain file formats over others and instead should try to be as widely-supportive as possible. This means supporting outputs like CSV, JSON, SQLite, old Fortran-style plain text tables and so on.

Specifically, all of these formats should be accessible by all algorithms; there's no particular reason why an ODE solver should be able to write to CSV, but an interpolation method shouldn't. Without taking appropriate precautions, this can easily create a combinatorial explosion of class and function dependencies, code duplication and excessive coupling.

## Decision

To support arbitrary solver-and-format mixing, Convergence should have a concept of "intermediate representation," or "IR" for short. The basic intuition is that file formats are really not as distinct as they may appear. CSV, SQLite and Fortran-style tables are, at the end of the day, all just tables. The differences are in the details, not in the basic storage idea. Thus, if Convergence implements a type for a generic "table", all of the previous formats simply end up becoming different ways to write down the same table to disk, saving a huge amount of time. This "table" object would stay in the middle between the solvers' output and the saving process, such that the two don't need to know about each other. Then, solvers only convert to a table and I/O helpers only know about the table. It represents any tabular data format has a halfway step between raw solver output and specific format choices; an intermediate representation, so to say.

In practice, IR types like `Table` are intended as type-erased data structures that can contain a wide variety of data and generically support several specific file formats. These types exist in the `conv::ir` namespace, which should not have any outgoing dependency.

## Alternatives

- Each solver result type could contain its own save function, but then every solver would need to separately support all formats. That would be both a lot of work and a lot of code duplication.
- I/O functions could be free functions that, through heavy overloading, support every solver result type. This would reduce the public API size (one function works for any input for that format), but it doesn't reduce the code duplication. Also, heavy overloading can be confusing.

## Consequences

Good:

- I/O is decoupled from logic, with IR being the only bridge. The two can be developed independently.
- Greatly reduces the amount of code needed to support a large number of file formats.
- Focuses on the relevant parts of data structures, keeping implementation details in file-format-specific functions.

Bad:

- Good IR types require type erasure and/or heavy templating, which require more advanced language constructs and make the code harder to develop and reason about.
- Changes to existing IR types may have cascading changes to many functions and classes.
