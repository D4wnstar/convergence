# Style guide

Code style and formatting is largely taken care of by the clang-format settings. Some things cannot be handled by clang-format along. Here's the list.

- Always use the `.hpp` extensions for header file names.
- Always use `#pragma once` at the start of header files.
- Never declare anything in the root namespace. Everything in the library must be declared under the `conv` namespace or, more likely, in one of its sub-namespace, like `conv::ode` or `conv::io`.
- Each header file must only declare things in _one_ namespace. In other words, there must be one and only one `namespace` statement in each header, that wraps everything in the header.
- Always use `this` explicitly.
- Never add a `_` at the end of class variables just to distinguish their name from other variables. Explicit `this` already handles that. When possible, do not name method arguments the same as class variables. Conversely, constructor arguments should be named the same as class variables if they are intended to be assigned to them, especially in an initializer list.
- Always use an underscore to represent subscript in mathematical variable. For example, `t_0` is right, `t0` is not.
