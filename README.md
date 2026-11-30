# Humble Scheme

`humble` is an interpreter that may be started in
interactive mode, or run a program from file.

The implementation in C++ is found under [src](src/)
without any dependencies for the interpreter itself:
Not even the C++ standard "algorithm" is used, and it
does not depend on exceptions; an alternative build already
provided for convenience toggles the Humble library to
not generate exceptions and instead exit on failure.
I do not use dynamic\_cast and compile with no RTTI.
I use the 2023 revision of C++ language.
Accomodation for systems that are not POSIX compliant
has not been provided.

The "curses" extension is added as an example and if
not wanted that DSO module target as well as `-fPIC`
may be dropped from the build-instructions.  But then there
is no game:  As an example I create the
*SNAKE* game, maintaining a persisted high-score,
[snake.scm](snake.scm).

The interpreter was implemented in Python3 initially
and side-by-side the C++ implementation.
All tests result equal between the implementations;
[Test.scm](Test.scm), [import\_test](import\_test/)
and [io\_test.scm](io\_test.scm).
The Python implementation is not suggested for other
usage than as a reference.  To run it
you only need Python3 and a very few modules
that come in a normal Python package.
Please see "Humble.py" for some comments on
the concepts of the interpreter and the language.
You will recognize it as Scheme.

The language is a subset of r7rs except that variables
are not "duplicated" implicitly when evaluated.
The usual "define" form however, *does*, and I have "ref"
as the counter-part without.  By "duplicated" I mean
value-semantics evaluation, namely a copy of the instance
(the term here is "variable", and it may be bound to
(referenced from) a "name" or a "constructor" such as
cons, lambda or nonlist)
taken (when more than one reference held to it).
What you will observe is that when passing paramenters,
set! will affect the variable used as argument.  This is
an effect of the non-duplicating evaluation mentioned.
In this interpreter, set! is not a special form.

The omission of the implicit duplication
permits benefit of an optimization regarding the memory
layout of lists:  Lists are stored in a contiguous
array until they cannot be, and they are converted to
"cons" chains as usual in Scheme or LISPS in general.
The reason a list can no longer be stored contigously
is that ownership of elements gets shared, and
one part of the list may now have a different set of
owners than another part:  A graph with incoming forks.
If a reference to a cons-cell is given out, i-e with
the "cdr" function, or that a reference to the very
list is given out, such as "duplicating" the variable,
then I convert the list to a cons-chain.

That was a mouthful.  But the idea is quite simple,
and is the main deviation from standard Scheme.

Now that the above is understood, please note that
this deviation is subtle in practice, because the
"constructor" functions such as "cons" or "list" does
as mentioned above for "define" and duplicates.
However, in this case it's done on a condition:
The type of the argument must not be of string or
list type.  See the function-index as referred below
that also specifies which have this behavior.
The result is the usual semantics except for
function-parameters and (ref).  The non-dup for
list-types is not observable and benefits by
preserving the contigous mode ("no cdr-usage" or
rather in this case "no multiple ownership";
the passed "variable" is the single owner).

Other differences are either parts in Scheme r7rs that
are absent, or that are added, such as the existence
of an at-operator that works separately as well as
together as the standard comma-at operator:
```
(let ((a `(1 2))) (+ @a))  ; => 3
```

Lastly, instead of full-fledged `syntax-rules`,
Humble Scheme has unhygienic macros, as of LISP.
Please also note that the only built-in numeric
type is the integer, which is the more solid kind
of numerical tower.
For an index of all language-macros, macros and
functions, see the [INDEX](INDEX.md).

# WISP

An indentation-based language front-end is provided
that reduces use of parenthesis.  Please refer to
"SRFI 119" for the original proposal.

The WISP frontend will insert square brackets based
on indentation only, starting at lines beginning
with anything but any parens/quote.
Independently of this it will enclose in parens
till end of line at a colon.  When a line starts
with a dot the rule of whether to start said
indentation block is inverted, and the dot absorbed.

The pre-processing does not count parens depth/kind
and only does the manipulation as described here.
The curly braces have no special meaning; it does
not trigger infix notation as proposed in full WISP.
"#!wisp" enables this mode, and "#!no-wisp" disables.
Alternatively "#!wisp-tabs" allow only tabs in indents,
while otherwise WISP allows no tabs in leading whitespace.

The dot inverting mode of leading parens is very
nice in
```
case 1
  . (1 2) (foo)
  . (3) (bar)
```
and the original WISP proposal does not give this.

# Compiling the Interpreter

Here is how you may work with this software.
Also see the CMakeLists.txt for some possible tuning.
The alternative no-exception program
`humble_noexc` is also built.  This one will exit on
error even in interactive mode.

## Build and run tests
```
bash all.sh
```
Unit-tests for the c++ implementation as well
as regression with the python implementation.


## C++ environment setup
```
sudo apt install build-essential cmake libgtest-dev \
                 ncurses-dev # for snake-game example
( cd /usr/src/googletest
  ; sudo cmake .
  ; sudo cmake --build . --target install
)
```
