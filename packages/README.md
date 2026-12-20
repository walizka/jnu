# yadwOS packages

Every `.jsh` file here is an app you can install on yadwOS:

```
pkg install <name>
```

This folder is the default package repository: devices with Wi-Fi download straight from it on GitHub.
Without Wi-Fi, `jnu-term` serves the same files over the USB cable.

## Writing a package

1. Create `packages/<name>.jsh` (lowercase letters, digits, `-` and `_`; up to 15 characters).
2. Put a description on a `# desc:` line. `pkg list` shows it.
3. Run `tools/jnu-term --mkindex` to refresh `index.txt`, and push it to GitHub.
4. On the device: `pkg install <name>`, then type `<name>` to run it.

You can also test a script without packaging it: `write` it into a file and `run <file>`.

## JNU Script

One command per line. `$name` is replaced by the variable's value everywhere.
`$args` holds whatever was typed after the app's name. Ctrl+C stops a running app.

| command | what it does |
|---|---|
| `# text` | comment |
| `name:` | a label to jump to |
| `print text` | print a line (spaces after the first one are kept) |
| `printn text` | print without a newline |
| `set var some text` | store text |
| `let var = expression` | integer math: `+ - * / %` and `( )`; bare names are variables |
| `input var prompt` | read a line from the user |
| `key var` | wait for a single key press |
| `if a == b then command` | run one command if true. Operators: `== != < > <= >=` |
| `if a == b goto label` | jump if true |
| `goto label` | jump |
| `gosub label` / `return` | call and return (8 levels deep) |
| `rand var min max` | random integer |
| `len var text` | length of a text |
| `sleep ms` | wait |
| `cls` | clear the screen |
| `color n` / `color` | text color 0-7 (black, red, green, yellow, blue, magenta, cyan, white) / reset |
| `run command` | run a shell command, e.g. `run ls` |
| `http var url` | download a web page into a variable (first line, plain text, up to 95 characters). `$error` is empty on success, otherwise `no network`, `not found` or `download failed` |
| `end` | stop the app |

Comparisons are numeric when both sides are numbers, and text otherwise
(text only supports `==` and `!=`). An empty side means empty text, so
`if $args == then ...` checks for "no arguments".

### Example: the internet

```
# desc: the weather right now (needs Wi-Fi). try: weather Krakow
set city $args
if $city == then set city Warsaw
http w https://wttr.in/$city?format=%l:+%C+%t+(feels+%f),+wind+%w
if $error != then print weather: $error
if $error != then end
print $w
```

### Example: a game

```
# desc: guess the number from 1 to 100
rand n 1 100
let tries = 0
print I picked a number from 1 to 100. (q quits)
loop:
input g Your guess:
if $g == q then end
let tries = tries + 1
if $g < $n then print Higher!
if $g > $n then print Lower!
if $g != $n goto loop
color 2
print You got it in $tries tries!
color
```

## Limits

- An app can be up to 8 KB, 256 lines, and 32 variables (values up to 95 characters).
- Storage: 32 KB on ESP32 (saved to flash, survives reboots), 64 KB on x86 (RAM only).
- An app can't start another app.
