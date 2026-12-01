# Style guide

Code style and formatting is largely taken care of by the clang-format settings. Some things cannot be handled by clang-format along. Here's the list.

- Always use the `.hpp` extensions for header file names.
- Always use `#pragma once` at the start of header files.
- Always use `this` explicitly.
- Never add a `_` at the end of class variables just their name from other variables. Explicit `this` already handles that. When possible, do not name method arguments the same as class variables.
- Always use an underscore to represent subscript in mathematical variable. For example, `t_0` is right, `t0` is not.
