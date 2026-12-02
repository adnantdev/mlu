# MLU language reference (v0.1)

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

## Statements

### `എഴുതുക` — print
```
എഴുതുക "text"
```
Prints the text followed by a new line.

## Grammar (EBNF)

```
program   = { line } ;
line      = [ statement ] [ comment ] newline ;
statement = "എഴുതുക" string ;
string    = '"' { character | escape } '"' ;
escape    = "\" ( "n" | "t" | '"' | "\" ) ;
comment   = "#" { any character } ;
```

## Errors
Errors are printed in Malayalam with the line number, and the program exits with code 1.

| Problem | Message |
|---|---|
| Unknown word | `വരി 1: അറിയാത്ത വാക്ക് 'foo'` |
| No text after the keyword | `വരി 1: എഴുതുക ന് ശേഷം "text" വേണം` |
| Missing closing quote | `വരി 1: string അവസാനിപ്പിച്ചിട്ടില്ല` |
| Extra characters after the string | `വരി 1: വരിയുടെ അവസാനം അപ്രതീക്ഷിത അക്ഷരങ്ങൾ` |

## A note on Malayalam text
The same Malayalam word can be typed with different Unicode sequences. For chillu letters (ൺ ൻ ർ ൽ ൾ), the older form (consonant + virama + ZWJ) is converted to the atomic chillu before matching, so keywords work no matter how they were typed.
