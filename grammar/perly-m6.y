/* M6 projection of perly-mini.y; all z80 actions execute on the CPU. */
%token MY VAR INT STRING PRINT INC DEC IF ELSIF ELSE EQ NE LT LE GT GE WHILE WARN DIE
%start program
%%
program : sequence { /* z80: m4_action_program */ } ;
sequence : completed tail { /* z80: m4_action_sequence */ } ;
completed : /* empty */
          | completed ';' { /* z80: m3_action_first */ }
          | completed simple ';' { /* z80: m4_action_sequence */ }
          | completed compound { /* z80: m4_action_sequence */ } ;
tail : /* empty */ | simple { /* z80: m3_action_first */ } ;
compound : IF '(' condition ')' block alternative { /* z80: m4_action_if */ }
         | WHILE '(' condition ')' block { /* z80: m5_action_while */ } ;
alternative : /* empty */
            | ELSE block { /* z80: m3_action_second */ }
            | ELSIF '(' condition ')' block alternative { /* z80: m4_action_if */ } ;
block : '{' scope_enter sequence '}' { /* z80: m4_action_block */ } ;
scope_enter : /* empty */ { /* z80: m4_action_scope_enter */ } ;
condition : VAR { /* z80: m3_action_variable */ }
          | STRING { /* z80: m3_action_const */ }
          | signed_integer { /* z80: m3_action_first */ }
          | variable comparison signed_integer { /* z80: m4_action_compare */ } ;
variable : VAR { /* z80: m3_action_variable */ } ;
comparison : EQ { /* z80: m4_action_eq */ } | NE { /* z80: m4_action_ne */ }
           | LT { /* z80: m4_action_lt */ } | LE { /* z80: m4_action_le */ }
           | GT { /* z80: m4_action_gt */ } | GE { /* z80: m4_action_ge */ } ;
signed_integer : INT { /* z80: m3_action_const */ }
               | '+' INT { /* z80: m4_action_signed_plus */ }
               | '-' INT { /* z80: m4_action_signed_minus */ } ;
simple : MY VAR initializer { /* z80: m3_action_my */ }
       | VAR '=' expression { /* z80: m3_action_assign */ }
       | INC VAR { /* z80: m3_action_preinc */ }
       | VAR INC { /* z80: m3_action_postinc */ }
       | DEC VAR { /* z80: m3_action_predec */ }
       | VAR DEC { /* z80: m3_action_postdec */ }
       | PRINT arguments { /* z80: m3_action_print */ }
       | WARN arguments { /* z80: m6_action_warn */ }
       | DIE arguments { /* z80: m6_action_die */ }
       ;
initializer : /* empty */ | '=' expression { /* z80: m3_action_second */ } ;
arguments : output_expression { /* z80: m3_action_first */ }
          | arguments ',' expression { /* z80: m3_action_arguments */ } ;
output_expression : output_product { /* z80: m3_action_first */ }
                  | output_expression '+' product { /* z80: m3_action_add */ }
                  | output_expression '-' product { /* z80: m3_action_subtract */ } ;
output_product : output_unary { /* z80: m3_action_first */ }
               | output_product '*' unary { /* z80: m3_action_multiply */ }
               | output_product '/' unary { /* z80: m3_action_divide */ } ;
output_unary : INT { /* z80: m3_action_const */ }
             | STRING { /* z80: m3_action_const */ }
             | VAR { /* z80: m3_action_variable */ }
             | '+' unary { /* z80: m3_action_positive */ }
             | '-' unary { /* z80: m3_action_negate */ } ;
expression : product { /* z80: m3_action_first */ }
           | expression '+' product { /* z80: m3_action_add */ }
           | expression '-' product { /* z80: m3_action_subtract */ } ;
product : unary { /* z80: m3_action_first */ }
        | product '*' unary { /* z80: m3_action_multiply */ }
        | product '/' unary { /* z80: m3_action_divide */ } ;
unary : atom { /* z80: m3_action_first */ }
      | '+' unary { /* z80: m3_action_positive */ }
      | '-' unary { /* z80: m3_action_negate */ } ;
atom : INT { /* z80: m3_action_const */ }
     | STRING { /* z80: m3_action_const */ }
     | VAR { /* z80: m3_action_variable */ }
     | '(' expression ')' { /* z80: m3_action_second */ } ;
%%
