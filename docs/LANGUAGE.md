# Yarn Language Specification (MVP)

This document defines the MVP surface of the Yarn language. It is the source of truth for the lexer, parser, AST, and IR generator. Features not listed here are not part of the language yet.

## 1. Lexical Grammar

### Whitespace and comments
- Whitespace (space, tab, newline, carriage return) is insignificant and only separates tokens.
- `// ...` begins a line comment that extends to the end of the line.

### Keywords
```
func   return   if   else   while   true   false
```

### Type keywords
```
i32   f64   bool
```
`string` is accepted by the lexer but reserved for a future milestone; it is not part of the MVP grammar and must not appear in source programs.

### Identifiers
```
identifier = letter { letter | digit | "_" } ;
letter     = "A".."Z" | "a".."z" | "_" ;
digit      = "0".."9" ;
```
Identifiers may not collide with keywords or type keywords.

### Literals
```
int_literal   = digit { digit } ;
float_literal = digit { digit } "." digit { digit } ;
bool_literal  = "true" | "false" ;
```
String and char literals are lexed (for future use) but are not accepted by the parser in the MVP.

### Punctuation and operators
```
( )  { }  ;  :  ,
=
+  -  *  /
==  !=  <  <=  >  >=
```
Function return types are written in angle brackets (`<` `>`) **only** as part of the `func<T>` opener; `<` and `>` elsewhere are comparison operators. The lexer distinguishes these via the `func` keyword: immediately after `func`, the lexer reads a `<type>` bracketed return type; in any other context `<` and `>` are comparison operators.

## 2. Grammar (EBNF)

```
program        = { function_decl } ;

function_decl  = "func" "<" type ">" identifier "(" [ param_list ] ")" block ;
param_list     = param { "," param } ;
param          = identifier ":" type ;
type           = "i32" | "f64" | "bool" ;

block          = "{" { statement } "}" ;

statement      = var_decl
               | assignment
               | return_stmt
               | if_stmt
               | while_stmt
               | expr_stmt ;

var_decl       = identifier ":" type "=" expression ";" ;
assignment     = identifier "=" expression ";" ;
return_stmt    = "return" expression ";" ;
if_stmt        = "if" "(" expression ")" block [ "else" block ] ;
while_stmt     = "while" "(" expression ")" block ;
expr_stmt      = expression ";" ;

expression     = equality ;
equality       = comparison { ( "==" | "!=" ) comparison } ;
comparison     = term       { ( "<" | "<=" | ">" | ">=" ) term } ;
term           = factor     { ( "+" | "-" ) factor } ;
factor         = unary      { ( "*" | "/" ) unary } ;
unary          = [ "-" ] primary ;
primary        = int_literal
               | float_literal
               | bool_literal
               | identifier [ "(" [ arg_list ] ")" ]
               | "(" expression ")" ;
arg_list       = expression { "," expression } ;
```

Precedence (lowest → highest): equality → comparison → additive (`+ -`) → multiplicative (`* /`) → unary → primary. All binary operators are left-associative.

## 3. Semantics

### Types
- `i32` — 32-bit signed integer.
- `f64` — 64-bit IEEE floating point.
- `bool` — boolean, `true` or `false`.

### Type rules
- There are **no implicit conversions** in the MVP. `i32 + f64`, `i32 = f64`, etc. are errors.
- The two operands of a binary arithmetic operator must have the same type (`i32` or `f64`). The result has that same type.
- Comparison operators require both operands to be the same numeric type (`i32` or `f64`) and yield `bool`. Equality (`==`, `!=`) also accepts two `bool` operands.
- `if` and `while` conditions must be `bool`.
- A variable's declared type must match the type of its initializer expression. Assignment requires the RHS type to match the variable's declared type.
- A `return` expression's type must match the enclosing function's declared return type.
- A function call's argument types and count must match the callee's parameter list; the call's value has the callee's return type.

### Scoping
- Each `block` introduces a new scope.
- Variables are visible from their declaration to the end of the enclosing block.
- Inner scopes may shadow outer scopes. (Optional for the first irgen pass — the MVP may choose to reject shadowing and still be spec-conformant.)
- Function names share a single top-level (module) scope.

### Evaluation order
- Operands of binary operators are evaluated left-to-right.
- Function call arguments are evaluated left-to-right before the call is made.

### Program entry
- A program is a sequence of function declarations at the top level.
- A program must declare a function `main` that takes no parameters and returns `i32`. The process exit code is the value `main` returns.

## 4. Canonical example

```yarn
// Compute the n-th Fibonacci number iteratively.
func<i32> fib(n: i32) {
  a: i32 = 0;
  b: i32 = 1;
  i: i32 = 0;
  while (i < n) {
    t: i32 = a + b;
    a = b;
    b = t;
    i = i + 1;
  }
  return a;
}

func<i32> main() {
  return fib(10);
}
```
