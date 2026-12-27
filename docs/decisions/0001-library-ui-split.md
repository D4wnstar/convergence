# 0001: Splitting the library from the user interface

Status: Accepted

Date of creation: 27/12/2026

Date of last edit: 27/12/2026

(This was retroactively added when decision records were introduced.)

## Context

Convergence implements numerical solver algorithms. Users should be able to access these either through code, using Convergence as a library, or through a proper user interface that just lets you play with the algorithms without touching any code. These are different use cases for different users, so they should be distributable separately.

## Decision

The core of the project is a standalone library called `libconvergence`. This contains the actual numerics side of the project, as well as supporting components like I/O. Any user interface that is created for Convergence, like the CLI or a possible future GUI, is a separate target that depends on `libconvergence`. An end user that only cares about using Convergence in code depends only on `libconvergence`, whereas somebody who only wants to use a UI refers only to that target, without having to tinker with `libconvergence` directly.

## Alternatives

- Making the CLI a part of the main project, but that would've required shipping the entire CLI (and any other future UI) to any user, including those who only care about the library code.

## Consequences

Good:

- Makes the project's code much easier to organize.
- Enforces that UIs must only use the public library interface, since they are regular `libconvergence` consumers.
- Helps reduce the burden of third-party dependencies, since a user who only cares about `libconvergence` doesn't need to worry about UI-specific ones.
- Makes it easier to distribute the right part of the project to the right user.

Bad:

- One more target to support in the build system.
