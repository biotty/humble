#include "top.hpp"
#include "eval.hpp"
#include "compx.hpp"
#include "functions.hpp"
#include "except.hpp"
#include <fstream>

using namespace std;

namespace humble {

Opener::Opener(string src_dir) : src_dir(src_dir) { }

string Opener::operator()(string name)
{
    if (not name.contains('/'))
        name = src_dir + "/" + name;
    return operator()(name, noresolve);
}

string Opener::operator()(string name, noresolve_t)
{
    ifstream f(name, std::ios_base::binary);
    if (not f.is_open()) {
        throwCoreError("Failed to open source-file by name"
                " '" + name + "'");
    }
    filename = name;
    return string{(istreambuf_iterator<char>(f)), 
        istreambuf_iterator<char>()};
}

void top_included(Names & names, Macros & macros, vector<LexEnv *> & local_envs)
{
    string s = R"(
(ref (caar x) (car (car x)))
(ref (cadr x) (list-ref x 1))
(ref (cdar x) (cdr (car x)))
(ref (cddr x) (cdr (list-ref x 1)))
(ref (caaar x) (car (car (car x))))
(ref (caadr x) (car (list-ref x 1)))
(ref (cadar x) (list-ref (car x) 1))
(ref (caddr x) (list-ref x 2))
(ref (cdaar x) (cdr (car (car x))))
(ref (cdadr x) (cdr (list-ref x 1)))
(ref (cddar x) (cdr (cdr (car x))))
(ref (cdddr x) (cdr (cdr (cdr x))))  ; left-out: 4th level
(macro case-lambda args
`(lambda =>
   (apply (case (length =>)
       ,@(map (lambda (=>) `((,(length (car =>)))
                               (lambda ,@=>)))
         args)) =>)))
(macro ref@ args
  (ref n (length args))
  (ref n_1 (- n 1))
  (unless (positive? n_1) (error "ref@ argc"))
  (ref syms (take n_1 args))
  (ref s (list-ref args n_1))
  (ref ls (gensym))
  (ref defs (let loop ((i 0) (r '()))
     (if (equal? i n_1) r
       (loop (+ 1 i)
         (cons `(ref ,(list-ref syms i) (list-ref ,ls ,i)) r))
     )))
  `(begin (ref ,ls ,s) ,@defs)
)
(macro define-record-type (name constructor pred . accessors)
  (ref (getter x i)
    `(ref (,(cadr x) v) (record-get v ,i)))
  (ref getter-defs
    (let loop ((d accessors) (r '()) (i 0))
      (if (null? d) r
        (loop (cdr d) (cons (getter (car d) i) r) (+ i 1))
    )))
  (ref (setter x i)
    (if (eq? (length x) 2) #f
      `(ref (,(caddr x) v y) (record-set! v ,i y))))
  (ref setter-defs
    (let loop ((d accessors) (r '()) (i 0))
      (if (null? d) r
        (let ((e (setter (car d) i)))
          (loop (cdr d) (if e (cons e r) r) (+ i 1))
    ))))
  (ref c-args (cdr constructor))
  `(begin
    (ref ,constructor (make-record ',name @`,(list ,@c-args)))
    (ref (,pred v) (record? v ',name))
    ,@getter-defs
    ,@setter-defs
))
(ref (make-prng i) (ref s (make-prng-state i))
  (lambda (a b) (+ a (/ (* (- b a) (prng-get s))
    4294967296))))
(macro class procs
  (ref (gen-case proc)
    `((',proc) ,proc))
  `(lambda (cmd . args)
     (apply
       (case cmd
         ,@(map gen-case procs)
         (else => error))
       args)))
(macro local args
  `(ref@ ,@args (list ,@args)))
)";
    auto & env = GlobalEnv::initial();
    static auto t = compx(parse(s, names, macros), names, env.keys(), local_envs);
    // ^ keep lex tree for fun-ops refs
    for (auto & a : t.v) run(a, env, nullptr);
}

} // ns

