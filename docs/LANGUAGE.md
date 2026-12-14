# MLU language reference (v0.2)

## Files
- Extension: `.mlu`
- Encoding: UTF-8 (a BOM is accepted)
- A program is a list of statements, one per line. Blank lines are ignored.

## Comments
`#` starts a comment that runs to the end of the line. It can be on its own line or after a statement.

```mlu
# a whole-line comment
എഴുതുക "hi"   # a comment after a statement
```

## Strings
Text between double quotes. Escapes:

| Escape | Meaning |
|---|---|
| `\n` | new line |
| `\t` | tab |
| `\"` | a double quote |
| `\\` | a backslash |

## Values and variables
A **value** is one of:
- a string: `"text"`
- a whole number: `25`, `-3` (from -9223372036854775807 to 9223372036854775807; leading zeros are allowed, `007` is 7)
- a variable name
- math on numbers: `2 + 3 * 4` (see [Math](#math))

A **variable** is created the first time you assign to it. Its type (text or number) is fixed by that first assignment. Names may use Malayalam or English letters, digits and `_`, and cannot start with a digit.

```mlu
പേര് = "Adnant"   # text
വയസ്സ് = 25        # number
വയസ്സ് = 26        # change it
കോപ്പി = പേര്       # copy another variable
```

## Math
`+` add, `-` subtract, `*` multiply, `/` divide, on whole numbers. Math can go anywhere a value goes.

```mlu
എഴുതുക 2 + 3 * 4      # 14: * and / come before + and -
എഴുതുക (2 + 3) * 4    # 20: brackets first
എഴുതുക 7 / 2          # 3: division keeps the whole part
എഴുതുക -7 / 2         # -3: rounded towards zero, like C (not -4)
വില = 25
ആകെ = വില * 4         # 100
എഴുതുക -ആകെ           # -100: a minus in front of any value
എഴുതുക 10 - 2 - 3     # 5: the same level goes left to right
```

- Math works on numbers only: `"hi" + 5` is an error.
- Spaces are optional: `x-3` is "x minus 3".
- A `+` in front is allowed and changes nothing: `+5` is 5.
- Write `*` to multiply: `2 * (3 + 4)`, not `2(3 + 4)`.
- Brackets can nest up to 200 deep.
- Dividing by zero stops the program with an error.
- An answer outside the number range (above 9223372036854775807 or below -9223372036854775807) stops the program with an error; it never prints a wrong number. Each step is checked, so `9223372036854775807 + 1 - 1` is an error at `+ 1`, even though `- 1` would bring it back.

## Statements

### `എഴുതുക` / `print` — print
```
എഴുതുക "text"
print 25
എഴുതുക പേര്
```
Prints a value followed by a new line. `print` is an English alias of `എഴുതുക`; both do exactly the same. Keywords are case-sensitive (`PRINT` is an error).

### `name = value` — variable
```
name = "text"
age = 25
```
Creates the variable, or changes it if it exists. A variable keeps its type: after `age = 25` you cannot write `age = "text"`.

## Grammar (EBNF)

```
program   = { line } ;
line      = [ statement ] [ comment ] newline ;
statement = print | assign ;
print     = ( "എഴുതുക" | "print" ) expression ;
assign    = name "=" expression ;
expression = term { ( "+" | "-" ) term } ;
term      = unary { ( "*" | "/" ) unary } ;
unary     = ( "-" | "+" ) unary | value ;
value     = string | number | name | "(" expression ")" ;
string    = '"' { character | escape } '"' ;
escape    = "\" ( "n" | "t" | '"' | "\" ) ;
number    = digit { digit } ;
name      = ( letter | "_" ) { letter | digit | "_" } ;
comment   = "#" { any character } ;
```

## Errors
Errors are printed in Malayalam with the line number, and the program exits with code 1. Most are found before the program runs; dividing by zero and an answer that is too big are found while it runs, so the lines before them have already printed.

| Problem | Message |
|---|---|
| Unknown word | `വരി 1: അറിയാത്ത വാക്ക് 'foo'` |
| No value after the keyword | `വരി 1: വില വേണം ("text", സംഖ്യ, അല്ലെങ്കിൽ വേരിയബിൾ)` |
| Unknown variable | `വരി 1: അറിയാത്ത വേരിയബിൾ 'y'` |
| Changing a variable's type | `വരി 2: 'a' ന്റെ തരം (സംഖ്യ / text) മാറ്റാൻ പറ്റില്ല` |
| More than 256 variables | `വരി N: വളരെയധികം വേരിയബിളുകൾ` |
| Number too big or too small | `വരി 1: സംഖ്യ വളരെ വലുതാണ് '99999999999999999999'` |
| Math on text | `വരി 1: + - * / സംഖ്യകൾക്ക് മാത്രം (text-ൽ പറ്റില്ല)` |
| Missing `)` | `വരി 1: ')' വേണം` |
| Brackets nested more than 200 deep | `വരി 1: വളരെയധികം ബ്രാക്കറ്റുകൾ` |
| Dividing by zero (while running) | `വരി 4: പൂജ്യം കൊണ്ട് ഹരിക്കാൻ പറ്റില്ല` |
| Answer too big or too small (while running) | `വരി 1: ഉത്തരം വളരെ വലുതാണ്` |
| Missing closing quote | `വരി 1: string അവസാനിപ്പിച്ചിട്ടില്ല` |
| Extra characters after the statement | `വരി 1: വരിയുടെ അവസാനം അപ്രതീക്ഷിത അക്ഷരങ്ങൾ` |

## A note on Malayalam text
The same Malayalam word can be typed with different Unicode sequences. For chillu letters (ൺ ൻ ർ ൽ ൾ), the older form (consonant + virama + ZWJ) is converted to the atomic chillu before matching, so keywords work no matter how they were typed.