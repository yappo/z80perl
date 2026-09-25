/* M11 scalar expressions, quote pieces and Perl list-operator print subset. */
%token MY VAR INT STRING PRINT PRINTP INC DEC IF ELSIF ELSE EQ NE LT LE GT GE WHILE WARN DIE Q QQ QSTART QEND SUB IDENT RETURN ARROW
%nonassoc EMPTY_PRINT
%right PRINT
%left ','
%left '.'
%left '+' '-'
%left '*' '/'
%right UMINUS
%left ARROW
%start program
%%
program : sequence { /* z80: m4_action_program */ } ;
sequence : completed tail { /* z80: m4_action_sequence */ } ;
completed : /* empty */
          | completed ';' { /* z80: m3_action_first */ }
          | completed simple ';' { /* z80: m4_action_sequence */ }
          | completed compound { /* z80: m4_action_sequence */ } ;
tail : /* empty */ | simple { /* z80: m3_action_first */ } ;
compound : block { /* z80: m3_action_first */ }
         | sub_definition { /* z80: m3_action_first */ }
         | IF '(' condition ')' block alternative { /* z80: m4_action_if */ }
         | WHILE '(' condition ')' block { /* z80: m5_action_while */ } ;
alternative : /* empty */
            | ELSE block { /* z80: m3_action_second */ }
            | ELSIF '(' condition ')' block alternative { /* z80: m4_action_if */ } ;
block : '{' scope_enter sequence '}' { /* z80: m4_action_block */ } ;
scope_enter : /* empty */ { /* z80: m4_action_scope_enter */ } ;
condition : expression { /* z80: m3_action_first */ }
          | expression comparison expression { /* z80: m10_action_compare */ } ;
comparison : EQ { /* z80: m4_action_eq */ } | NE { /* z80: m4_action_ne */ }
           | LT { /* z80: m4_action_lt */ } | LE { /* z80: m4_action_le */ }
           | GT { /* z80: m4_action_gt */ } | GE { /* z80: m4_action_ge */ } ;
sub_definition : SUB IDENT sub_begin block { /* z80: m11_action_sub */ } ;
anon_definition : SUB anon_begin block { /* z80: m12_action_anon */ } ;
anon_begin : /* empty */ { /* z80: m12_action_anon_begin */ } ;
sub_begin : /* empty */ { /* z80: m11_action_sub_begin */ } ;
simple : RETURN { /* z80: m11_action_return_empty */ }
       | RETURN expression { /* z80: m11_action_return */ }
       | RETURN '(' ')' { /* z80: m11_action_return_empty */ }
       | MY VAR initializer { /* z80: m3_action_my */ }
       | VAR '=' expression { /* z80: m3_action_assign */ }
       | INC VAR { /* z80: m3_action_preinc */ }
       | VAR INC { /* z80: m3_action_postinc */ }
       | DEC VAR { /* z80: m3_action_predec */ }
       | VAR DEC { /* z80: m3_action_postdec */ }
       | expression { /* z80: m11_action_discard */ }
       | WARN arguments { /* z80: m6_action_warn */ }
       | DIE arguments { /* z80: m6_action_die */ } ;
initializer : /* empty */ | '=' expression { /* z80: m3_action_second */ } ;
arguments : output_expression { /* z80: m3_action_first */ }
          | arguments ',' expression { /* z80: m3_action_arguments */ } ;
output_expression : output_sum { /* z80: m3_action_first */ }
                  | output_expression '.' sum { /* z80: m10_action_concat */ } ;
output_sum : output_product { /* z80: m3_action_first */ }
           | output_sum '+' product { /* z80: m3_action_add */ }
           | output_sum '-' product { /* z80: m3_action_subtract */ } ;
output_product : output_unary { /* z80: m3_action_first */ }
               | output_product '*' unary { /* z80: m3_action_multiply */ }
               | output_product '/' unary { /* z80: m3_action_divide */ } ;
output_unary : atom_call { /* z80: m3_action_first */ }
             | sub_call { /* z80: m3_action_first */ }
             | INT { /* z80: m3_action_const */ }
             | STRING { /* z80: m3_action_const */ }
             | VAR { /* z80: m3_action_variable */ }
             | quoted { /* z80: m3_action_first */ }
             | print_call { /* z80: m3_action_first */ }
             | '+' unary { /* z80: m3_action_positive */ }
             | '-' unary { /* z80: m3_action_negate */ } ;
/* These three aliases restrict only the first warn/die argument's leading '('. */
sum : sum '+' product { /* z80: m3_action_add */ }
    | sum '-' product { /* z80: m3_action_subtract */ }
    | product { /* z80: m3_action_first */ } ;
product : product '*' unary { /* z80: m3_action_multiply */ }
        | product '/' unary { /* z80: m3_action_divide */ }
        | unary { /* z80: m3_action_first */ } ;
unary : atom { /* z80: m3_action_first */ }
      | '+' unary { /* z80: m3_action_positive */ }
      | '-' unary { /* z80: m3_action_negate */ } ;
expression : atom { /* z80: m3_action_first */ }
           | expression '.' expression { /* z80: m10_action_concat */ }
           | expression '+' expression { /* z80: m3_action_add */ }
           | expression '-' expression { /* z80: m3_action_subtract */ }
           | expression '*' expression { /* z80: m3_action_multiply */ }
           | expression '/' expression { /* z80: m3_action_divide */ }
           | '+' expression %prec UMINUS { /* z80: m3_action_positive */ }
           | '-' expression %prec UMINUS { /* z80: m3_action_negate */ }
           | PRINT %prec EMPTY_PRINT { /* z80: m10_action_print_empty */ }
           | PRINT print_args %prec PRINT { /* z80: m10_action_print */ } ;
print_args : expression %prec PRINT { /* z80: m3_action_first */ }
           | print_args ',' expression %prec PRINT { /* z80: m3_action_arguments */ } ;
print_optional : /* empty */ | print_args { /* z80: m3_action_first */ } ;
print_call : PRINTP '(' print_optional ')' { /* z80: m10_action_print_call */ } ;
sub_call : IDENT '(' ')' { /* z80: m11_action_call */ } ;
atom_call : atom ARROW '(' ')' { /* z80: m12_action_refcall */ }
          | IDENT ARROW '(' ')' { /* z80: m12_action_callback */ } ;
atom : atom_call { /* z80: m3_action_first */ }
     | anon_definition { /* z80: m3_action_first */ }
     | sub_call { /* z80: m3_action_first */ }
     | INT { /* z80: m3_action_const */ }
     | STRING { /* z80: m3_action_const */ }
     | VAR { /* z80: m3_action_variable */ }
     | quoted { /* z80: m3_action_first */ }
     | print_call { /* z80: m3_action_first */ }
     | '(' expression ')' { /* z80: m3_action_second */ } ;
quoted : QSTART quote_parts QEND { /* z80: m10_action_quoted */ } ;
quote_parts : /* empty */
            | quote_parts quote_piece { /* z80: m10_action_quote_parts */ } ;
quote_piece : STRING { /* z80: m3_action_const */ }
            | VAR { /* z80: m3_action_variable */ } ;
%%
