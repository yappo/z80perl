/* M3 projection of perly-mini.y; all z80 actions execute on the CPU. */
%token MY VAR INT STRING PRINT INC DEC
%start program
%%
program : sequence ;
sequence : completed tail ;
completed : /* empty */ | completed ';' | completed simple ';' ;
tail : /* empty */ | simple ;
simple : MY VAR initializer { /* z80: m3_action_my */ }
       | VAR '=' expression { /* z80: m3_action_assign */ }
       | INC VAR { /* z80: m3_action_preinc */ }
       | VAR INC { /* z80: m3_action_postinc */ }
       | DEC VAR { /* z80: m3_action_predec */ }
       | VAR DEC { /* z80: m3_action_postdec */ }
       | PRINT arguments { /* z80: m3_action_print */ }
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
