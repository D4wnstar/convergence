# 0004: Error Handling Policy

Status: Accepted

Date of creation: 30/12/2026

Date of last edit: 30/12/2026

## Context

From C++23 onwards, the standard library provides two distinct ways of handling errors: throwing and catching exceptions and returning `std::expected`. These methods have different pros and cons and can be mixed. For that reason, there should be project guidelines on which to use and when to use them in order to avoid very inconsistent (and hence confusing) error management.

## Decision

In general, there are two main kinds of errors: ones that are an inherent part of the program and bugs. Convergence should use `std::expected` for all normal errors.

An error is a normal part of the program when it is an expected part of runtime. Typically these occur when handling user input, which needs to be checked for validity before use, as well as operations that are possibly fallible such as parsing strings, validating data or doing any kind I/O. These kinds of operations should surface their errors by returning a instance of `std::expected` instead of throwing. If these operations use functions that throw, usually from the standard or third-party libraries, they should generally catch the errors and convert them into `std::expected` instead.

An error is _not_ a normal part of the program when, given a correct implementation, it should never occur. These are usually programmer errors that result in bugs and should therefore never happen. For example, a non-exhaustive `switch` statement that misses some cases or a broken invariant in a class. For bugs, the program should call the `conv::internal::panic(std::string, std::source_location)` function.

This function prints the error message with source information and a stack trace, flushes, then aborts the entire program with `std::abort()`. The idea is that bugs should fail loudly and irrecoverably so that they can be discovered quickly and, for users of the Convergence library, to realize that the library function they're using is bugged and shouldn't be used (and also reported in the Convergence repo). This function is private library API.

There is only one situation in which throwing exceptions is fine and that's for compatibility. If external library code is structured in a way where using `std::expected` is hard or impossible, then throwing exceptions is the second best alternative. An example of this is in in the CLI, where CLI11's subcommand callbacks are used to fire the subcommand's actual code. Since these callbacks must be void, they can only report errors through exceptions, so exceptions are used.

`std::expected` can be annoying at times, in particular when it is known at compile time that an error will not occur (typically because the function argument is hardcoded in the source code; happens a lot in test setups). In these cases, unwrapping the result is just a chore and may result in warnings from the compiler and the linter. To make these situations more ergonomic, fallible functions may implement the "try pattern". Say the fallible function is called `f()`. The try pattern means implementing two functions instead, `try_f()` and `f()`. The try version is the usual operation and returns `std::expected<T, E>` without throwing. The non-try version wraps `try_f()` and returns `T` if `try_f()` succeeds or calls `conv::internal::panic` if it fails. The idea is that `f()` can be used to bypass error control when it is known that errors won't happen. If errors do happen, that's a bug, hence `panic`. Here's a general form of this pattern:

```cpp
std::expected<double, Error> try_operation(int arg) {
    // code...
    if (/* bad thing */) { return std::unexpected{Error{"Bad thing happened"}}; }
    // more code ...
    return /* result */
}

double operation(int arg) {
    const auto result = try_operation(arg);
    if (!result) {
        conv::internal::panic(result.error().message(), std::source_location::current());
    }
    return result.value();
}

int main() {
    // Safe but verbose
    auto result = try_operation(1);
    if (!result) { /* handle error */ }
    double value = *result; // Extract value from result

    // Unsafe but terse
    double value = operation(1);

    return 0;
}
```

This pattern is quite common in the Rust language. Likewise, `conv::internal::panic()` is named after Rust's `panic!()`.

## Alternatives

- Using exceptions for everything. This is more traditional in C++ (since `std::expected` is quite recent), but nowadays treating errors as just a normal part of control flow is often considered to be make code easier to reason about, which I agree with.
- Using `std::expected` for everything. Unfortunately, with `std::expected` being quite recent, most libraries (including `std`) use exceptions exclusively, so unless Convergence goes no-std and no-dependencies, they're unavoidable. As for new code, `std::expected` should always be preferred, with exceptions only used for compatibility (e.g., void callbacks) or convenience (e.g. `f()`/`try_f()`).

- Throwing a special exception `conv::internal::IrrecoverableError` instead of using `std::abort()`. The paragraphs below describe it. This was the first implementation test while writing this decision and was ultimately discarded. This was mainly because it doesn't play well with the default termination handler: only subclasses of `std::exception` get their `.what()` message printed, so it aborted without explanation when uncaught. Since it was meant to never be caught, it effectively had no error message, which was confusing. Still, throwing an exception has the benefit of unwinding before aborting, which may be useful if running destructors before aborting becomes important.

### conv::internal::IrrecoverableError

This exception is intended to _never_ be caught, except at most at the top level (such as in `main`) and even then at most to format the error message and exit gracefully. As the name suggest, throwing this error should always result in terminating the program. This exception is also special in the sense that it is a custom implementation of an exception and does not inherit from `std::exception`. This means that it cannot be accidentally caught by a generic `catch (const std::exception& error)` statement. The only way it can be caught is through a universal `catch (...)`, which is heavily disencouraged, or explicitly with `catch (const conv::internal::IrrecoverableError& error)`.

Despite being in the `conv::internal` namespace, this exception is public API. The reason is to provide a user of the Convergence library with an emergency way to save a program from a Convergence bug. Catching this exception is still disencouraged and should be treated as meaning "this code is unstable, do not use it". Code using Convergence that throws `IrrecoverableError` should be removed instead of wrapped in `try/catch`.

Possible implementation:

```cpp
class IrrecoverableError {
  private:
    std::source_location loc_;
    std::string message_;

  public:
    IrrecoverableError(std::string_view message, std::source_location loc)
        : loc_{loc}, message_{
                         std::format(
                             "Irrecoverable error at line {}:{} of function '{}' in file '{}': {}",
                             this->loc_.line(),
                             this->loc_.column(),
                             this->loc_.function_name(),
                             this->loc_.file_name(),
                             message
                         ),
                     } {}

    [[nodiscard]] std::source_location loc() const noexcept {
        return this->loc_;
    }

    [[nodiscard]] std::string_view message() const noexcept {
        return this->message_;
    }
};
```

## Consequences

Good:

- `std::expected` forces the developer to handle both the happy path and the error path, which makes code considerably more robust.
- `std::expected` makes code easier to reason about by making errors explicit.
- `std::expected` makes code self-documenting. A function returning `std::expected<double, SolverError>` makes it obvious that it can fail. If it returned `double` and threw on error, it would look infallible until the programmer reads the documentation or the source code (and the compiler wouldn't help).

Bad:

- `std::expected` can be annoying. It makes it harder to chain methods since you have to check the result first. `f()`/`try_f()` solves this but introduces many new functions.
- `std::expected` is recent and mostly unused by other libraries. This may never be an issue, but it raises the possibility of compatibility problems.

Ugly:

- Aborting with an error message in library code is impolite, but it's less confusing than an unchecked bug.
