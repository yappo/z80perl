/* M2 projection of perly-mini.y: string literals, print, and statement lists.
 * z80 action markers select assembly routines; this file never parses source
 * on the host at runtime. Keep the M0 full-language grammar unchanged.
 */
%token PRINT STRING
%start program
%%
program : sequence ;
sequence : completed tail ;
completed : /* empty */ | completed ';' | completed simple ';' ;
tail : /* empty */ | simple ;
simple : PRINT arguments { /* z80: m2_action_print */ } ;
arguments : STRING { /* z80: m2_action_string */ }
          | arguments ',' expression { /* z80: m2_action_arguments */ }
          ;
expression : STRING { /* z80: m2_action_string */ }
           | '(' expression ')' { /* z80: m2_action_group */ }
           ;
%%
