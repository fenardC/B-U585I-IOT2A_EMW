# C and C++ Style Constraints

## Scope

Apply these rules to project-owned C and C++ files under `B-U585I-IOT2A/`,
`drivers/emw`, `applications/`, and `compiler/`. Class rules apply only to C++.
Leave vendored STM32 HAL and CMSIS files unchanged.

## Acronyms

| Acronym | Meaning |
| --- | --- |
| API | Application Programming Interface |
| DMA | Direct Memory Access |
| EMW | Embedded Wi-Fi module driver/project name |
| FIFO | First In, First Out |
| HCI | Host Controller Interface |
| IPC | Inter-Process Communication |
| LWIP | Lightweight IP |
| MTU | Maximum Transmission Unit |
| PBUF | Packet buffer |
| RTAL | Real-Time Abstraction Layer |
| RTOS | Real-Time Operating System |
| RX | Receive |
| SLIP | Serial Line Internet Protocol |
| SPI | Serial Peripheral Interface |
| TX | Transmit |
| UART | Universal Asynchronous Receiver/Transmitter |

## Rules for C and C++

- Begin each project-owned source and header file with the project copyright
  and license comment, before any code.
- Limit lines to 110 characters. Use 2 spaces per indentation level; do not use
  tabs.
- In implementation files, put the matching header first and alphabetize the
  remaining includes. If `emw_conf.hpp` is included, put it first, the matching
  header second, then alphabetize the rest.
- Use `snake_case` for local variables. Prefer `const` for unchanged values.
  Declare each variable immediately before its first use, in the smallest scope
  containing all its uses.
- In driver and application code, use `command` and `response`,
  including related size identifiers.
- Match every printf-style format specifier to its argument type. Use the
  `PRI` macros for fixed-width integer types; format warnings are errors in the
  project C and C++ builds.
- Keep interrupt handlers short and bounded: do not block, allocate, or defer
  processing there. An interrupt above the FreeRTOS maximum syscall priority
  must not call any FreeRTOS API, including `...FromISR()` APIs. Defer work to a
  helper thread using appropriately synchronized flags or buffers.

### Real-Time Abstraction Layer

Use `EmwRtalInterface` for real-time operating system and runtime services:
thread, mutex, semaphore, message queue, delay, dynamic memory, lock, and
assert operations. Project code must not call FreeRTOS or other RTOS APIs
directly outside `EmwRtalFreeRTOSImplementation.cpp` and the RTAL interface.

Use `EMW_RTAL_TIMEOUT_FOREVER` for a blocking RTAL operation without a finite
timeout. Use `EmwRtalScopedLock` for a mutex that is held across an entire
lexical scope. RTAL implementations must preserve the same status and ownership
semantics for every supported build mode.

### Function argument layout

Put the first argument on the signature or call line. Indent continuations by
2 spaces per level.

```cpp
std::int32_t connect(const EmwAddress::SockAddr_t &address,
                     std::int32_t addressLength,
                     std::int32_t timeoutMs) noexcept;

const std::int32_t status =
  this->socket.connect(address, addressLength, timeoutMs);
```

Do not put the first argument on a line by itself:

```cpp
// Incorrect.
std::int32_t connect(
  const EmwAddress::SockAddr_t &address,
  std::int32_t addressLength,
  std::int32_t timeoutMs) noexcept;
```

### Local variables

Use `snake_case`, prefer `const` for unchanged values, and declare each variable
immediately before its first use in the smallest scope containing all its uses.

```cpp
{
  const std::int32_t timeout_ms = 10000;
  std::int32_t socket_status =
    lwip_setsockopt(socket_fd, SOL_SOCKET, SO_RCVTIMEO,
                    &timeout_ms, sizeof(timeout_ms));
}
```

### Compile-time constants

In C++, use `constexpr` for values that are known at compile time and do not
need runtime construction or mutation. Use `const` for values that are immutable
at runtime and are not compile-time constants. Static constexpr data members
must use `QualifiedClassName::member` when accessed, and `constexpr` constructors
must contain only operations valid in constant evaluation.

### Function declarations and definitions

Every declaration and definition of a function must have the exact same
function name, namespace/class qualification, return type, parameter types,
parameter count, reference/value category, `const`/`noexcept` qualifiers,
default arguments, and linkage. For every C++ member function, repeat the exact
same signature in the class declaration and out-of-class definition. Keep local
forward declarations consistent with the corresponding function definition.

C++ compilers reject conflicting declarations and definitions. GCC warning
options such as `-Wredundant-decls` and `-Wmissing-declarations` can help audit
declarations, but they are not a replacement for exact signature matching.

### EMW network buffers

The maximum network payload size is `EmwNetworkStack::NETWORK_BUFFER_SIZE`.
Allocators and transport implementations must return and use one owned network
buffer for each packet; adjust its payload length in place with
`SetBufferPayloadSize()` rather than copying it to a differently sized buffer.

The SPI transport may use the network payload directly. The UART transport
using SLIP must reserve at least two bytes in the network payload for the SLIP
start and end delimiters. Escaped SLIP data may require additional capacity;
the transfer must stop or reject a frame that does not fit within the allocated
network buffer and must not silently resize or copy the payload.

## C rules

In C files, add a trailing block comment to each `#endif` that repeats the
matching `#if`, `#ifdef`, or `#ifndef` condition, preserving its directive form.
For example, `#if defined(FOO)` matches `#endif /* defined(FOO) */`.

## C++ rules

- Function entry/exit trace logs must use the exact function name from its
  definition, qualified by its enclosing namespace and class where applicable.
  Use matching `QualifiedFunction()>` and `QualifiedFunction()<` labels;
  `()` is a trace marker, not a parameter list.
- Order class sections `public`, `protected`, `private`; put an access label
  immediately before every member declaration.
- Qualify non-static member access with `this->member`. Qualify static members
  with `QualifiedClassName::member`, including namespaces and nested classes.
  For an explicitly qualified base-class member, use
  `this->::QualifiedBaseClass::member`.
- Use lower camelCase for non-static methods and UpperCamelCase for all static
  class members, including static methods and non-constant static data members.
  Fully qualify out-of-class member definitions.
- Use lower camelCase for non-constant non-static data members.
- Use UpperCamelCase for non-constant static data members.
- Within each access section, list constructors and destructors first, with the
  constructor before the destructor. Alphabetize the remaining functions.
- Keep private data members after private functions. Keep declarations and
  implementations aligned to the same class and namespace scope.
- Apply these rules to every C++ class. Keep scope sections compact and add new
  functions in the correct alphabetical position.

```cpp
class Example
{
  public:
    Example(void);
  public:
    ~Example(void);
  public:
    static void Create(void);
  public:
    void alpha(void);
  public:
    void beta(void);

  protected:
    void gamma(void);

  private:
    int delta(void);
  private:
    int epsilon(void);
  private:
    int deltaValue;
  private:
    int value;
};
```
