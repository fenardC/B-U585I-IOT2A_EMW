# Python Style Guide

Follow these conventions for Python code in this directory.

## Indentation and line length

- Use 4 spaces per indentation level. Do not use tabs.
- Keep lines to a maximum of 110 characters. Wrap longer expressions and calls across multiple lines.

## Type annotations

- Add type annotations to function parameters and return values.
- Put the function's first parameter on the signature line. For methods, put `self`
  on the signature line, then put each remaining parameter on its own line. Keep the
  return type on the line with the last parameter:

  ```python
  class Example:
      def method_name(self,
                      first: FirstType,
                      second: SecondType) -> ReturnType:
          ...
  ```
- Format function and method calls the same way: put the first argument on the call
  line, then put each remaining argument on its own line. Keep the closing parenthesis
  on the line with the last argument:

  ```python
  example.method_name(first_argument,
                      second_argument)
  ```
- Annotate variables when the type is not clear from the assignment or when an explicit
  type improves clarity.
- Prefer precise types, including `None` for optional values, and use existing
  project types where applicable.

## General conventions

- Use `snake_case` for functions and variables, and `PascalCase` for classes.
- Use docstrings for modules, classes, and functions.
- Keep imports at the top of the file, grouped as standard library, third-party packages, then local modules.
- Prefer small, focused functions and clear names over unnecessary comments or
  abstractions.
