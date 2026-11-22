/* M0 grammar prototype. No Z80 runtime or OP-building actions yet.
 * Original rules for this subset, informed by Perl v5.44.0 perly.y.
 * https://github.com/Perl/perl5/blob/v5.44.0/perly.y
 * Host execution accepts TOKEN NUMBERS ONLY for grammar experiments.
 * Language scope is recorded in docs/language-spec.md.
 */
%{
#include <stdlib.h>
static int input_count, input_pos;
static char **input_tokens;
int yylex(void);
void yyerror(const char *message);
%}
%token MY VAR INT STRING PRINT WARN DIE IF ELSIF ELSE WHILE
%token INC DEC EQ NE LT LE GT GE
%start program
%%
program : sequence ;
sequence : completed tail ;
completed : /* empty */
          | completed ';'
          | completed simple ';'
          | completed compound
          ;
tail : /* empty */ | simple ;
simple : MY VAR initializer
       | VAR '=' expression
       | INC VAR | VAR INC | DEC VAR | VAR DEC
       | PRINT arguments | WARN arguments | DIE arguments
       ;
initializer : /* empty */ | '=' expression ;
/* On statement completion, publish pending my bindings. An initializer
 * resolves names against the bindings preceding that declaration.
 */
compound : IF '(' condition ')' block elsif_parts else_part
         | WHILE '(' condition ')' block
         ;
elsif_parts : /* empty */ | elsif_parts ELSIF '(' condition ')' block ;
else_part : /* empty */ | ELSE block ;
block : '{' scope_enter sequence '}' ;
scope_enter : /* empty */ ;
/* scope_enter opens the compile-time lexical scope; block reduction closes
 * it. OP construction will separately emit runtime entry/exit operations.
 */
condition : VAR | signed_integer | STRING
          | VAR comparison signed_integer
          ;
comparison : EQ | NE | LT | LE | GT | GE ;
signed_integer : INT | '+' INT | '-' INT ;
/* Perl interprets '(' immediately after a list operator as call syntax.
 * Parenthesized calls are excluded: do not reinterpret them as grouping.
 * A leading unary '+' allows an explicitly grouped expression: print +(1+2).
 */
arguments : output_expression | arguments ',' expression ;
output_expression : output_product
                  | output_expression '+' product
                  | output_expression '-' product
                  ;
output_product : output_unary
               | output_product '*' unary
               | output_product '/' unary
               ;
output_unary : INT | STRING | VAR | '+' unary | '-' unary ;
expression : product | expression '+' product | expression '-' product ;
product : unary | product '*' unary | product '/' unary ;
unary : atom | '+' unary | '-' unary ;
atom : INT | STRING | VAR | '(' expression ')' ;
/* Additional subset checks (not implemented in this syntax probe):
 * - allow repeated references to the same resolved variable, but reject
 *   arithmetic expressions referencing two different variables;
 * - reject numeric operations on string values, at runtime where needed.
 * The token probe does not implement a lexer, bindings, types or OPs.
 */
%%
int yylex(void) {
    return input_pos < input_count ? atoi(input_tokens[input_pos++]) : 0;
}
void yyerror(const char *message) { (void)message; }
int main(int argc, char **argv) {
    input_count = argc - 1;
    input_tokens = argv + 1;
    return yyparse();
}
