%token READLINE READLINEP SELECTIO SELECTIOP ANGLEOPEN SAFEDIAMOND
%token PRINTVAR FHNAME FHOPEN
%token CHOMP CHOMPP TIME SLEEP SLEEPP UC UCP REVERSE REVERSEP EXIT EXITP ALARM ALARMP LC LCP
%token FILENO FILENOP
%token TIE TIEP TIED TIEDP UNTIE UNTIEP
%token LABEL
%token FEXISTS FREGULAR FDIRECTORY FSIZE
%token OPEN OPENP CLOSE CLOSEP READ READP SEEK SEEKP TELL TELLP EOF EOFP BINMODE BINMODEP
%token BLOCKCALL UBLOCKCALL
%token PROTOSCALAR SCALARCALL PROTOTEXT
%token RINDEX RINDEXP
%token NUMBER
%token RCODE RCEND
%token SSTART TSTART RSEP
%token SPLIT SPLITP
%token POS POSP
%token BINDMATCH NOTMATCH MSTART QRSTART REND
%token AMP GOTO GLOBSTAR
%token BITAND BITOR BITXOR BITNOT SHL SHR ABITAND ABITOR ABITXOR ASHL ASHR
%token ORD ORDP CHR CHRP VEC VECP SPRINTF SPRINTFP PACK PACKP UNPACK UNPACKP
%token RANGE RANGE3
%token REPEAT AREPEAT
%token DO
%token ASLICE HSLICE
%token BARECALL AAND AOR ADOR
%token EVAL
%token VERSION MODVERSION VSTRING
%token USE NO REQUIRE BEGIN UNITCHECK CHECK INIT END
%token BLESS BLESSP CALLER CALLERP
%token LOCAL
%token PACKAGE OUR
%token CONSTSUB
%token MAP MAPP GREP GREPP SORT
%token LENGTH LENGTHP INDEX INDEXP SUBSTR SUBSTRP JOIN JOINP
%token REF REFP REFGEN CODEREF DOLLAR ATD HASHD ANONHASH
/* M28: block eval, die expressions and the M26 module grammar.
   M41 adds the lexical scope of compound-statement conditions. */
%token HVAR HELEMVAR HOPEN KEYS VALUES EXISTS EXISTSP DELETE DELETEP
%token FOR UNLESS UNTIL LAST NEXT REDO
%token WANTARRAY
%token RAND RANDP SRAND SRANDP
%token AVAR ELEMVAR LASTVAR LASTD SCALAR SCALARP PUSH PUSHP POP SHIFT UNSHIFT UNSHIFTP QW
%token MY VAR INT STRING PRINT PRINTP INC DEC IF ELSIF ELSE EQ NE LT LE GT GE WHILE DIAGNOSTIC DIAGNOSTICP UNDEFP QQ QSTART QEND SUB IDENT RETURN ARROW
%token AND OR DOR WAND WOR WNOT DEFINED DEFINEDP UNDEF NCMP SEQ SNE SLT SLE SGT SGE SCMP AADD ASUB AMUL ADIV ACAT
%nonassoc EMPTY_PRINT
%left WOR
%left WAND
%right WNOT
%right PRINT RETURN
%left ','
%right '=' AADD ASUB AMUL ADIV ACAT AAND AOR ADOR AREPEAT ABITAND ABITOR ABITXOR ASHL ASHR
%right '?' ':'
%nonassoc RANGE RANGE3
%left OR DOR
%left AND
%left BITOR BITXOR
%left BITAND
%nonassoc EQ NE NCMP SEQ SNE SCMP
%nonassoc LT LE GT GE SLT SLE SGT SGE
%nonassoc DEFINED SCALAR EXISTS DELETE REF LENGTH REQUIRE ORD CHR EVAL FEXISTS FREGULAR FDIRECTORY FSIZE
%left SHL SHR
%left '.' '+' '-'
%left '*' '/' REPEAT
%left BINDMATCH NOTMATCH
%right UMINUS '!' REFGEN BITNOT
%nonassoc INC DEC
%left ARROW '[' '(' HOPEN
%start program
%%
program : sequence { /* z80: m4_action_program */ } ;
sequence : completed tail { /* z80: m4_action_sequence */ } ;
completed : /* empty */
          | completed ';' { /* z80: m3_action_first */ }
          | completed use_statement ';' { /* z80: m3_action_first */ }
          | completed simple ';' { /* z80: m4_action_sequence */ }
          | completed package_statement ';' { /* z80: m3_action_first */ }
          | completed compound { /* z80: m4_action_sequence */ } ;
tail : /* empty */ | use_statement { /* z80: m2_action_none */ } | simple { /* z80: m3_action_first */ }
     | package_statement { /* z80: m2_action_none */ } ;
use_statement : USE VERSION { /* z80: m39_use_version */ }
              | NO VERSION { /* z80: m39_no_version */ }
              | USE IDENT MODVERSION print_optional { /* z80: m26_use */ }
              | NO IDENT MODVERSION print_optional { /* z80: m29_no */ }
              | USE IDENT print_optional { /* z80: m26_use */ }
              | NO IDENT print_optional { /* z80: m29_no */ } ;
package_statement : PACKAGE IDENT { /* z80: m23_package_statement */ }
                  | PACKAGE IDENT package_version { /* z80: m51_package_version */ } ;
package_version : NUMBER { /* z80: m3_action_first */ }
                | VSTRING { /* z80: m3_action_first */ }
                | INT { /* z80: m51_package_integer */ } ;
package_block : PACKAGE IDENT '{' package_enter sequence '}' { /* z80: m23_package_block */ } ;
package_enter : /* empty */ { /* z80: m23_package_enter */ } ;
phase_name : BEGIN { /* z80: m3_action_first */ } | UNITCHECK { /* z80: m3_action_first */ }
           | CHECK { /* z80: m3_action_first */ } | INIT { /* z80: m3_action_first */ } | END { /* z80: m3_action_first */ } ;
phase_definition : phase_name anon_begin block { /* z80: m29_phase */ }
                 | SUB phase_name anon_begin block { /* z80: m29_phase */ } ;
compound : LABEL compound { /* z80: m59_label */ }
         | LABEL simple ';' { /* z80: m59_label */ }
         | phase_definition { /* z80: m3_action_first */ }
         | package_block { /* z80: m16_action_bare */ }
         | block { /* z80: m16_action_bare */ }
         | sub_definition { /* z80: m3_action_first */ }
         | IF condition_open condition ')' block alternative { /* z80: m41_scoped_if */ }
         | WHILE condition_open condition ')' block { /* z80: m41_scoped_while */ }
         | UNTIL condition_open condition ')' block { /* z80: m41_scoped_until */ }
         | UNLESS condition_open condition ')' block alternative { /* z80: m41_scoped_unless */ }
         | for_header block { /* z80: m16_action_for */ }
         | for_open cfor_init ';' cfor_condition ';' cfor_update ')' block { /* z80: m31_cfor */ } ;
for_open : FOR '(' scope_enter { /* z80: m31_for_open */ } ;
cfor_init : /* empty */ | expression { /* z80: m31_cfor_init */ } ;
cfor_condition : /* empty */ { /* z80: m31_condition_true */ }
               | condition { /* z80: m3_action_first */ } ;
cfor_update : /* empty */ | expression { /* z80: m11_action_discard */ } ;
for_header : FOR OUR VAR '(' expression ')' { /* z80: m23_header_our */ }
           | FOR MY VAR '(' expression ')' { /* z80: m16_header_my */ }
           | FOR VAR '(' expression ')' { /* z80: m16_header_var */ }
           | for_open expression ')' { /* z80: m31_header_default */ } ;
alternative : /* empty */
            | ELSE block { /* z80: m3_action_second */ }
            | ELSIF '(' condition ')' block alternative { /* z80: m4_action_if */ } ;
block : '{' scope_enter sequence '}' { /* z80: m4_action_block */ } ;
scope_enter : /* empty */ { /* z80: m4_action_scope_enter */ } ;
condition_open : scope_enter '(' { /* z80: m3_action_first */ } ;
condition : expression { /* z80: m13_action_condition */ } ;
sub_definition : SUB IDENT sub_begin block { /* z80: m11_action_sub */ }
               | SUB IDENT sub_begin empty_prototype block { /* z80: fold_action_sub */ } ;
empty_prototype : PROTOTEXT { /* z80: m51_prototype */ }
                | '(' ')' { /* z80: fold_prototype */ }
                | '(' PROTOSCALAR ')' { /* z80: m42_scalar_prototype */ } ;
anon_definition : SUB anon_begin block { /* z80: m12_action_anon */ }
                | SUB anon_begin empty_prototype block { /* z80: m33_anon_prototype */ } ;
anon_begin : /* empty */ { /* z80: m12_action_anon_begin */ } ;
sub_begin : /* empty */ { /* z80: m11_action_sub_begin */ } ;
simple : modified { /* z80: m13_action_simple_done */ } ;
modified : simple_body { /* z80: m3_action_first */ }
         | simple_body IF expression { /* z80: m16_post_if */ }
         | simple_body UNLESS expression { /* z80: m16_post_unless */ }
         | simple_body WHILE expression { /* z80: m16_post_while */ }
         | simple_body UNTIL expression { /* z80: m16_post_until */ }
         | simple_body FOR expression { /* z80: m16_post_for */ } ;
simple_body : expression { /* z80: m11_action_discard */ }
            | SUB IDENT sub_begin { /* z80: m59_declare_sub */ }
            | SUB IDENT sub_begin empty_prototype { /* z80: m59_declare_sub */ } ;
paren_expression : '(' expression ')' { /* z80: m31_parenthesized */ } ;
initializer : /* empty */ %prec '=' | '=' expression %prec '=' { /* z80: m3_action_second */ } ;
replacement_code : RCODE scope_enter sequence RCEND { /* z80: m38_replacement_code */ } ;
expression : FEXISTS expression %prec FEXISTS { /* z80: m59_fexists */ }
           | FREGULAR expression %prec FREGULAR { /* z80: m59_fregular */ }
           | FDIRECTORY expression %prec FDIRECTORY { /* z80: m59_fdirectory */ }
           | FSIZE expression %prec FSIZE { /* z80: m59_fsize */ }
           | TSTART quote_parts RSEP quote_parts REND { /* z80: m37_translate */ }
           | SSTART quote_parts replacement_code { /* z80: m38_substitute_code */ }
           | SSTART quote_parts RSEP quote_parts REND { /* z80: m37_substitute */ }
           | MSTART quote_parts REND { /* z80: m36_match_literal */ }
           | QRSTART quote_parts REND { /* z80: m36_qr */ }
           | expression BINDMATCH expression { /* z80: m36_bind */ }
           | expression NOTMATCH expression { /* z80: m36_notbind */ }
           | GOTO goto_code %prec PRINT { /* z80: m33_goto */ }
           | DO block { /* z80: m31_do */ }
           | SCALARCALL expression %prec REQUIRE { /* z80: m31_bare_arguments */ }
           | SCALARCALL %prec EMPTY_PRINT { /* z80: fold_bare_call */ }
           | UBLOCKCALL block_code %prec REQUIRE { /* z80: m31_bare_arguments */ }
           | UBLOCKCALL expression %prec REQUIRE { /* z80: m31_bare_arguments */ }
           | UBLOCKCALL %prec EMPTY_PRINT { /* z80: fold_bare_call */ }
           | BLOCKCALL expression %prec PRINT { /* z80: m31_bare_arguments */ }
           | BLOCKCALL %prec EMPTY_PRINT { /* z80: fold_bare_call */ }
           | BLOCKCALL block_args %prec PRINT { /* z80: m31_bare_arguments */ }
           | BARECALL expression %prec PRINT { /* z80: m31_bare_arguments */ }
           | BARECALL %prec EMPTY_PRINT { /* z80: fold_bare_call */ }
           | DIAGNOSTIC expression %prec PRINT { /* z80: m60_diagnostic */ }
           | ALARM expression %prec REQUIRE { /* z80: m59_alarm */ }
           | ALARM %prec EMPTY_PRINT { /* z80: m59_alarm_empty */ }
           | EXIT expression %prec REQUIRE { /* z80: m59_exit */ }
           | EXIT %prec EMPTY_PRINT { /* z80: m59_exit_empty */ }
           | REVERSE expression %prec PRINT { /* z80: m59_reverse */ }
           | REVERSE %prec EMPTY_PRINT { /* z80: m59_reverse_empty */ }
           | LC expression %prec REQUIRE { /* z80: m59_lc */ }
           | LC %prec EMPTY_PRINT { /* z80: m59_lc_default */ }
           | UC expression %prec REQUIRE { /* z80: m59_uc */ }
           | UC %prec EMPTY_PRINT { /* z80: m59_uc_default */ }
           | SLEEP expression %prec REQUIRE { /* z80: m59_sleep */ }
           | SLEEP %prec EMPTY_PRINT { /* z80: m59_sleep_empty */ }
           | TIME { /* z80: m59_time */ }
           | TIME '(' ')' { /* z80: m59_time */ }
           | CHOMP expression %prec REQUIRE { /* z80: m59_chomp */ }
           | CHOMP %prec EMPTY_PRINT { /* z80: m59_chomp_default */ }
           | DIAGNOSTIC %prec EMPTY_PRINT { /* z80: m60_diagnostic_empty */ }
           | EVAL block { /* z80: m28_eval */ }
           | EVAL expression %prec EVAL { /* z80: m38_eval_string */ }
           | EVAL %prec EMPTY_PRINT { /* z80: m38_eval_default */ }
           | REQUIRE expression %prec REQUIRE { /* z80: m26_require */ }
           | REQUIRE IDENT %prec REQUIRE { /* z80: m26_require_name */ }
           | BLESS bless_args %prec PRINT { /* z80: m25_bless */ }
           | READLINE io_arg %prec PRINT { /* z80: m47_readline */ }
           | READLINE %prec EMPTY_PRINT { /* z80: m48_readline_empty */ }
           | SELECTIO io_arg %prec PRINT { /* z80: m47_select */ }
           | SELECTIO %prec EMPTY_PRINT { /* z80: m47_select_empty */ }
           | OPEN io_args %prec PRINT { /* z80: m46_open */ }
           | CLOSE io_args %prec PRINT { /* z80: m46_close */ }
           | CLOSE %prec EMPTY_PRINT { /* z80: m47_close_empty */ }
           | READ io_args %prec PRINT { /* z80: m46_read */ }
           | SEEK io_args %prec PRINT { /* z80: m46_seek */ }
           | tie_head expression %prec PRINT { /* z80: m59_tie */ }
           | TIED expression %prec REF { /* z80: m59_tied */ }
           | UNTIE hash_target %prec REF { /* z80: m59_untie */ }
           | FILENO io_arg %prec REF { /* z80: m58_fileno */ }
           | TELL io_args %prec PRINT { /* z80: m46_tell */ }
           | TELL %prec EMPTY_PRINT { /* z80: m47_tell_empty */ }
           | EOF io_args %prec PRINT { /* z80: m46_eof */ }
           | EOF %prec EMPTY_PRINT { /* z80: m47_eof_empty */ }
           | BINMODE io_args %prec PRINT { /* z80: m46_binmode */ }
           | RAND %prec EMPTY_PRINT { /* z80: m42_rand_empty */ }
           | RAND expression %prec REF { /* z80: m42_rand */ }
           | SRAND %prec EMPTY_PRINT { /* z80: m42_srand_empty */ }
           | SRAND expression %prec REF { /* z80: m42_srand */ }
           | CALLER %prec EMPTY_PRINT { /* z80: m25_caller_empty */ }
           | CALLER expression %prec REF { /* z80: m25_caller */ }
           | MAP block expression %prec PRINT { /* z80: m20_action_map */ }
           | GREP block expression %prec PRINT { /* z80: m20_action_grep */ }
           | MAP list_expression ',' expression %prec PRINT { /* z80: m36_map_expression */ }
           | GREP list_expression ',' expression %prec PRINT { /* z80: m36_grep_expression */ }
           | SORT block expression %prec PRINT { /* z80: m20_action_sort_block */ }
           | SORT expression %prec PRINT { /* z80: m20_action_sort */ }
           | SPLIT split_args %prec PRINT { /* z80: m37_split */ }
           | SPLIT %prec EMPTY_PRINT { /* z80: m37_split_default */ }
           | POS expression %prec LENGTH { /* z80: m37_pos */ }
           | POS %prec EMPTY_PRINT { /* z80: m37_pos_default */ }
           | LENGTH expression { /* z80: m19_action_length */ }
           | LENGTH %prec EMPTY_PRINT { /* z80: m19_action_length_default */ }
           | RINDEX string_args %prec PRINT { /* z80: m51_rindex */ }
           | INDEX string_args %prec PRINT { /* z80: m19_action_index */ }
           | SUBSTR string_args %prec PRINT { /* z80: m19_action_substr */ }
           | JOIN join_args %prec PRINT { /* z80: m19_action_join */ }
           | REF expression { /* z80: m18_action_ref */ }
           | REF %prec EMPTY_PRINT { /* z80: m59_ref_default */ }
           | REFGEN expression %prec UMINUS { /* z80: m18_action_refgen */ }
           | LAST IDENT %prec EMPTY_PRINT { /* z80: m59_last */ }
           | NEXT IDENT %prec EMPTY_PRINT { /* z80: m59_next */ }
           | REDO IDENT %prec EMPTY_PRINT { /* z80: m59_redo */ }
           | GOTO IDENT %prec PRINT { /* z80: m59_goto_label */ }
           | LAST %prec EMPTY_PRINT { /* z80: m16_last */ }
           | NEXT %prec EMPTY_PRINT { /* z80: m16_next */ }
           | REDO %prec EMPTY_PRINT { /* z80: m16_redo */ }
           | atom { /* z80: m3_action_first */ }
           | RETURN %prec EMPTY_PRINT { /* z80: m11_action_return_empty */ }
           | RETURN expression %prec PRINT { /* z80: m11_action_return */ }
           | MY VAR initializer %prec '=' { /* z80: m13_action_my */ }
           | MY AVAR initializer %prec '=' { /* z80: m14_action_my_array */ }
           | MY HVAR initializer %prec '=' { /* z80: m17_action_my_hash */ }
           | EXISTS expression { /* z80: m17_action_exists */ }
           | DELETE expression { /* z80: m17_action_delete */ }
           | paren_expression '=' expression %prec '=' { /* z80: m14_action_parent_assign */ }
           | local_declaration %prec EMPTY_PRINT { /* z80: m3_action_first */ }
           | our_declaration %prec EMPTY_PRINT { /* z80: m3_action_first */ }
           | my_list %prec EMPTY_PRINT { /* z80: m3_action_first */ }
           | expression ',' expression { /* z80: m14_action_comma */ }
           | expression ',' { /* z80: m3_action_first */ }
           | SCALAR expression { /* z80: m14_action_scalar */ }
           | PUSH array_target ',' expression %prec PRINT { /* z80: m14_action_push */ }
           | PUSH array_target %prec PRINT { /* z80: m14_action_push_empty */ }
           | UNSHIFT array_target ',' expression %prec PRINT { /* z80: m14_action_unshift */ }
           | UNSHIFT array_target %prec PRINT { /* z80: m14_action_push_empty */ }
           | expression '=' expression { /* z80: m14_action_assign */ }
           | expression AAND expression { /* z80: m31_aand */ }
           | expression AOR expression { /* z80: m31_aor */ }
           | expression ADOR expression { /* z80: m31_ador */ }
           | expression AADD expression { /* z80: m14_action_aadd */ }
           | expression ASUB expression { /* z80: m14_action_asub */ }
           | expression AMUL expression { /* z80: m14_action_amul */ }
           | expression ADIV expression { /* z80: m14_action_adiv */ }
           | expression RANGE expression { /* z80: m31_range */ }
           | expression RANGE3 expression { /* z80: m31_range3 */ }
           | expression REPEAT expression { /* z80: m31_repeat */ }
           | expression AREPEAT expression { /* z80: m31_arepeat */ }
           | expression ACAT expression { /* z80: m14_action_acat */ }
           | INC expression { /* z80: m14_action_preinc */ }
           | DEC expression { /* z80: m14_action_predec */ }
           | expression INC { /* z80: m14_action_postinc */ }
           | expression DEC { /* z80: m14_action_postdec */ }
           | expression '.' expression { /* z80: m10_action_concat */ }
           | expression BITAND expression { /* z80: m32_band */ }
           | expression ABITAND expression { /* z80: m32_aband */ }
           | expression BITOR expression { /* z80: m32_bor */ }
           | expression ABITOR expression { /* z80: m32_abor */ }
           | expression BITXOR expression { /* z80: m32_bxor */ }
           | expression ABITXOR expression { /* z80: m32_abxor */ }
           | expression SHL expression { /* z80: m32_shl */ }
           | expression ASHL expression { /* z80: m32_ashl */ }
           | expression SHR expression { /* z80: m32_shr */ }
           | expression ASHR expression { /* z80: m32_ashr */ }
           | BITNOT expression { /* z80: m32_bnot */ }
           | ORD expression { /* z80: m32_ord */ }
           | ORD %prec EMPTY_PRINT { /* z80: m32_ord_default */ }
           | CHR expression { /* z80: m32_chr */ }
           | CHR %prec EMPTY_PRINT { /* z80: m32_chr_default */ }
           | SPRINTF expression %prec PRINT { /* z80: m32_sprintf */ }
           | PACK expression %prec PRINT { /* z80: m32_pack */ }
           | VEC string_args %prec PRINT { /* z80: m32_vec */ }
           | UNPACK string_args %prec PRINT { /* z80: m32_unpack */ }
           | expression '+' expression { /* z80: m3_action_add */ }
           | expression '-' expression { /* z80: m3_action_subtract */ }
           | expression '*' expression { /* z80: m3_action_multiply */ }
           | expression '/' expression { /* z80: m3_action_divide */ }
           | '+' expression %prec UMINUS { /* z80: m3_action_positive */ }
           | '-' expression %prec UMINUS { /* z80: m3_action_negate */ }
           | '!' expression { /* z80: m13_action_not */ }
           | WNOT expression { /* z80: m13_action_not */ }
           | DEFINED expression { /* z80: m13_action_defined */ }
           | DEFINED %prec EMPTY_PRINT { /* z80: m59_defined_default */ }
           | UNDEF expression %prec DEFINED { /* z80: m59_undef_value */ }
           | expression EQ expression { /* z80: m13_action_eq */ }
           | expression NE expression { /* z80: m13_action_ne */ }
           | expression LT expression { /* z80: m13_action_lt */ }
           | expression LE expression { /* z80: m13_action_le */ }
           | expression GT expression { /* z80: m13_action_gt */ }
           | expression GE expression { /* z80: m13_action_ge */ }
           | expression NCMP expression { /* z80: m13_action_ncmp */ }
           | expression SEQ expression { /* z80: m13_action_seq */ }
           | expression SNE expression { /* z80: m13_action_sne */ }
           | expression SLT expression { /* z80: m13_action_slt */ }
           | expression SLE expression { /* z80: m13_action_sle */ }
           | expression SGT expression { /* z80: m13_action_sgt */ }
           | expression SGE expression { /* z80: m13_action_sge */ }
           | expression SCMP expression { /* z80: m13_action_scmp */ }
           | expression AND expression { /* z80: m13_action_and */ }
           | expression OR expression { /* z80: m13_action_or */ }
           | expression DOR expression { /* z80: m13_action_dor */ }
           | expression WAND expression { /* z80: m13_action_and */ }
           | expression WOR expression { /* z80: m59_word_or */ }
           | expression '?' expression ':' expression { /* z80: m13_action_select */ }
           | PRINT %prec EMPTY_PRINT { /* z80: m10_action_print_empty */ }
           | PRINT print_destination expression %prec PRINT { /* z80: m46_print_handle */ }
           | PRINT expression %prec PRINT { /* z80: m10_action_print */ } ;
io_arg : string_arg { /* z80: m3_action_first */ }
       | FHNAME { /* z80: m46_named_arg */ } ;
io_args : io_arg %prec PRINT { /* z80: m3_action_first */ }
        | io_arg ',' string_arg { /* z80: m19_action_args_two */ }
        | io_args ',' string_arg { /* z80: m19_action_args_more */ }
        | io_args ',' { /* z80: m3_action_first */ } ;
print_destination : PRINTVAR { /* z80: m3_action_variable */ }
                  | FHNAME { /* z80: m3_action_const */ }
                  | FHOPEN expression '}' { /* z80: m3_action_second */ } ;
print_optional : /* empty */ | expression { /* z80: m3_action_first */ } ;
print_call : PRINTP '(' print_optional ')' { /* z80: m10_action_print_call */ }
           | PRINTP '(' print_destination expression ')' { /* z80: m46_print_handle_call */ } ;
array_target : AVAR { /* z80: m14_action_array */ }
             | ATD deref_operand { /* z80: m18_action_deref_av */ } ;
my_list : MY '(' my_variables ')' { /* z80: m14_action_my_list */ } ;
my_variables : my_variable { /* z80: m3_action_first */ }
             | my_variables ',' my_variable { /* z80: m14_action_comma */ }
             | my_variables ',' { /* z80: m3_action_first */ } ;
local_declaration : LOCAL atom { /* z80: m59_local_target */ } ;
our_declaration : OUR our_single { /* z80: m3_action_second */ }
                | OUR '(' our_variables ')' { /* z80: m23_our_list */ } ;
our_variables : our_variable { /* z80: m3_action_first */ }
              | our_variables ',' our_variable { /* z80: m14_action_comma */ }
              | our_variables ',' { /* z80: m3_action_first */ } ;
our_variable : our_single { /* z80: m3_action_first */ }
             | UNDEF %prec EMPTY_PRINT { /* z80: m13_action_undef */ } ;
our_single : VAR { /* z80: m23_our_scalar */ }
             | AVAR { /* z80: m23_our_array */ }
             | HVAR { /* z80: m23_our_hash */ } ;
my_variable : VAR { /* z80: m14_action_my_item */ }
            | AVAR { /* z80: m22_action_my_array_item */ }
            | HVAR { /* z80: m22_action_my_hash_item */ }
            | UNDEF %prec EMPTY_PRINT { /* z80: m13_action_undef */ } ;
scalar_prefix : SCALARP '(' { /* z80: m3_action_first */ } ;
array_call : POP %prec EMPTY_PRINT { /* z80: m15_action_pop */ }
           | SHIFT %prec EMPTY_PRINT { /* z80: m15_action_shift */ }
           | POP '(' ')' { /* z80: m15_action_pop */ }
           | SHIFT '(' ')' { /* z80: m15_action_shift */ }
           | PUSHP '(' array_target ',' expression ')' { /* z80: m14_action_push_call */ }
           | UNSHIFTP '(' array_target ',' expression ')' { /* z80: m14_action_unshift_call */ }
           | PUSHP '(' array_target ')' { /* z80: m14_action_push_empty_call */ }
           | UNSHIFTP '(' array_target ')' { /* z80: m14_action_push_empty_call */ }
           | POP array_target { /* z80: m14_action_pop */ }
           | SHIFT array_target { /* z80: m14_action_shift */ }
           | POP '(' array_target ')' { /* z80: m14_action_pop_call */ }
           | SHIFT '(' array_target ')' { /* z80: m14_action_shift_call */ } ;
sub_call : IDENT '(' print_optional ')' { /* z80: m15_action_call */ }
         | CONSTSUB { /* z80: fold_bare_call */ } ;
atom_call : atom ARROW '(' print_optional ')' { /* z80: m15_action_refcall */ }
          | IDENT ARROW '(' print_optional ')' { /* z80: m15_action_callback */ } ;
undef_prefix : UNDEFP '(' { /* z80: m3_action_first */ } ;
defined_prefix : DEFINEDP '(' { /* z80: m3_action_first */ } ;
hash_target : HVAR { /* z80: m17_action_hash */ }
            | HASHD deref_operand { /* z80: m18_action_deref_hv */ } ;
deref_operand : VAR { /* z80: m3_action_variable */ }
              | DOLLAR deref_operand { /* z80: m18_action_deref_sv */ }
              | HOPEN expression '}' { /* z80: m3_action_second */ } ;
ref_prefix : REFP '(' { /* z80: m3_action_first */ } ;
array_index : DOLLAR ELEMVAR '[' { /* z80: m33_implicit_array_base */ }
            | DOLLAR deref_operand '[' { /* z80: m42_deref_array_base */ }
            | atom ARROW '[' { /* z80: m18_action_array_base */ }
            | indexed_atom '[' { /* z80: m18_action_array_base */ } ;
hash_index : DOLLAR HELEMVAR HOPEN { /* z80: m33_implicit_hash_base */ }
           | DOLLAR deref_operand HOPEN { /* z80: m42_deref_hash_base */ }
           | atom ARROW HOPEN { /* z80: m18_action_hash_base */ }
           | indexed_atom HOPEN { /* z80: m18_action_hash_base */ } ;
tie_head : TIE hash_target ',' { /* z80: m59_tie_head */ } ;
tie_call_head : TIEP '(' hash_target ',' { /* z80: m59_tie_call_head */ } ;
hash_call : KEYS hash_target { /* z80: m17_action_keys */ }
          | VALUES hash_target { /* z80: m17_action_values */ }
          | KEYS '(' hash_target ')' { /* z80: m17_action_keys_call */ }
          | VALUES '(' hash_target ')' { /* z80: m17_action_values_call */ } ;
exists_prefix : EXISTSP '(' { /* z80: m3_action_first */ } ;
delete_prefix : DELETEP '(' { /* z80: m3_action_first */ } ;
list_expression : scope_enter expression %prec '=' { /* z80: m36_list_expression */ } ;
string_arg : expression %prec '=' { /* z80: m19_action_scalar_arg */ } ;
split_args : string_arg %prec PRINT { /* z80: m3_action_first */ }
           | string_args %prec PRINT { /* z80: m3_action_first */ } ;
string_args : string_arg ',' string_arg { /* z80: m19_action_args_two */ }
            | string_args ',' string_arg { /* z80: m19_action_args_more */ }
            | string_args ',' { /* z80: m3_action_first */ } ;
join_args : string_arg %prec EMPTY_PRINT { /* z80: m3_action_first */ }
          | string_arg ',' expression %prec PRINT { /* z80: m19_action_join_args */ } ;
length_prefix : LENGTHP '(' { /* z80: m3_action_first */ } ;
length_arg : string_arg { /* z80: m3_action_first */ }
           | length_arg ',' { /* z80: m3_action_first */ } ;
bless_args : string_arg %prec EMPTY_PRINT { /* z80: m3_action_first */ }
           | string_args %prec EMPTY_PRINT { /* z80: m3_action_first */ } ;
method_base : atom ARROW IDENT { /* z80: m25_method_named */ }
            | IDENT ARROW IDENT { /* z80: m25_class_method_named */ }
            | atom ARROW VAR { /* z80: m25_method_variable */ }
            | IDENT ARROW VAR { /* z80: m25_class_method_variable */ } ;
method_call : method_base '(' print_optional ')' { /* z80: m25_method_call */ }
            | method_base %prec EMPTY_PRINT { /* z80: m25_method_empty */ } ;
ref_slice_base : array_target '[' { /* z80: m31_ref_slice_base */ }
               | ATD ELEMVAR '[' { /* z80: m33_implicit_array_base */ } ;
href_slice_base : array_target '{' { /* z80: m31_href_slice_base */ }
                | ATD HELEMVAR HOPEN { /* z80: m33_implicit_hash_base */ } ;
list_slice_base : paren_expression '[' { /* z80: m31_list_slice_base */ } ;
goto_code : amp_target { /* z80: m3_action_first */ }
          | CODEREF IDENT { /* z80: m18_action_coderef */ }
          | CODEREF deref_operand { /* z80: m33_dynamic_coderef */ } ;
amp_target : AMP IDENT { /* z80: m18_action_coderef */ }
           | AMP deref_operand { /* z80: m33_dynamic_coderef */ } ;
glob_base : GLOBSTAR IDENT { /* z80: m33_glob_named */ }
          | GLOBSTAR deref_operand { /* z80: m33_glob_dynamic */ } ;
indexed_atom : array_index expression ']' { /* z80: m18_action_aindex */ }
             | hash_index expression '}' { /* z80: m18_action_hindex */ }
             | HELEMVAR HOPEN expression '}' { /* z80: m17_action_element */ }
             | ELEMVAR '[' expression ']' { /* z80: m14_action_element */ } ;
last_target : LASTVAR { /* z80: m14_action_last */ }
            | LASTD deref_operand { /* z80: m42_last_indirect */ } ;
angle_handle : VAR { /* z80: m3_action_variable */ }
             | FHNAME { /* z80: m3_action_const */ } ;
atom : ANGLEOPEN angle_handle GT { /* z80: m47_angle */ }
     | DIAGNOSTICP '(' expression ')' { /* z80: m60_diagnostic_call */ }
     | DIAGNOSTICP '(' ')' { /* z80: m60_diagnostic_empty */ }
     | ALARMP '(' expression ')' { /* z80: m59_alarm_call */ }
     | ALARMP '(' ')' { /* z80: m59_alarm_empty */ }
     | EXITP '(' expression ')' { /* z80: m59_exit_call */ }
     | EXITP '(' ')' { /* z80: m59_exit_empty */ }
     | REVERSEP '(' expression ')' { /* z80: m59_reverse_call */ }
     | REVERSEP '(' ')' { /* z80: m59_reverse_empty */ }
     | LCP '(' expression ')' { /* z80: m59_lc_call */ }
     | LCP '(' ')' { /* z80: m59_lc_default */ }
     | UCP '(' expression ')' { /* z80: m59_uc_call */ }
     | UCP '(' ')' { /* z80: m59_uc_default */ }
     | SLEEPP '(' expression ')' { /* z80: m59_sleep_call */ }
     | SLEEPP '(' ')' { /* z80: m59_sleep_empty */ }
     | CHOMPP '(' expression ')' { /* z80: m59_chomp_call */ }
     | CHOMPP '(' ')' { /* z80: m59_chomp_default */ }
     | ANGLEOPEN GT { /* z80: m48_readline_empty */ }
     | SAFEDIAMOND { /* z80: m48_readline_safe */ }
     | READLINEP '(' io_arg ')' { /* z80: m47_readline_call */ }
     | READLINEP '(' ')' { /* z80: m48_readline_empty */ }
     | SELECTIOP '(' io_arg ')' { /* z80: m47_select_call */ }
     | SELECTIOP '(' ')' { /* z80: m47_select_empty */ }
     | VSTRING { /* z80: m3_action_const */ }
     | MAPP '(' list_expression ',' expression ')' { /* z80: m42_map_call */ }
     | GREPP '(' list_expression ',' expression ')' { /* z80: m42_grep_call */ }
     | MAPP '(' list_expression ')' { /* z80: m42_map_call */ }
     | GREPP '(' list_expression ')' { /* z80: m42_grep_call */ }
     | glob_base %prec EMPTY_PRINT { /* z80: m3_action_first */ }
     | glob_base HOPEN expression '}' { /* z80: m33_glob_slot */ }
     | amp_target %prec EMPTY_PRINT { /* z80: m33_amp_implicit */ }
     | amp_target '(' print_optional ')' { /* z80: m33_amp_explicit */ }
     | CODEREF deref_operand { /* z80: m33_dynamic_coderef */ }
     | ref_slice_base expression ']' { /* z80: m31_array_slice */ }
     | href_slice_base expression '}' { /* z80: m31_hash_slice */ }
     | list_slice_base expression ']' { /* z80: m31_list_slice */ }
     | ASLICE '[' expression ']' { /* z80: m31_aslice */ }
     | HSLICE HOPEN expression '}' { /* z80: m31_hslice */ }
     | BLESSP '(' bless_args ')' { /* z80: m25_bless_call */ }
     | OPENP '(' io_args ')' { /* z80: m46_open_call */ }
     | CLOSEP '(' io_args ')' { /* z80: m46_close_call */ }
     | CLOSEP '(' ')' { /* z80: m47_close_empty */ }
     | READP '(' io_args ')' { /* z80: m46_read_call */ }
     | SEEKP '(' io_args ')' { /* z80: m46_seek_call */ }
     | tie_call_head expression ')' { /* z80: m59_tie */ }
     | TIEDP '(' expression ')' { /* z80: m59_tied_call */ }
     | UNTIEP '(' hash_target ')' { /* z80: m59_untie_call */ }
     | FILENOP '(' io_args ')' { /* z80: m58_fileno_call */ }
     | TELLP '(' io_args ')' { /* z80: m46_tell_call */ }
     | TELLP '(' ')' { /* z80: m47_tell_empty */ }
     | EOFP '(' io_args ')' { /* z80: m46_eof_call */ }
     | EOFP '(' ')' { /* z80: m48_eof_argv */ }
     | BINMODEP '(' io_args ')' { /* z80: m46_binmode_call */ }
     | RANDP '(' expression ')' { /* z80: m42_rand_call */ }
     | RANDP '(' ')' { /* z80: m42_rand_empty */ }
     | SRANDP '(' expression ')' { /* z80: m42_srand_call */ }
     | SRANDP '(' ')' { /* z80: m42_srand_empty */ }
     | CALLERP '(' expression ')' { /* z80: m25_caller_call */ }
     | CALLERP '(' ')' { /* z80: m25_caller_empty */ }
     | method_call { /* z80: m3_action_first */ }
     | length_prefix length_arg ')' { /* z80: m19_action_length */ }
     | length_prefix ')' { /* z80: m19_action_length_default */ }
     | ORDP '(' expression ')' { /* z80: m32_ord_call */ }
     | CHRP '(' expression ')' { /* z80: m32_chr_call */ }
     | SPRINTFP '(' expression ')' { /* z80: m32_sprintf_call */ }
     | PACKP '(' expression ')' { /* z80: m32_pack_call */ }
     | VECP '(' string_args ')' { /* z80: m32_vec_call */ }
     | UNPACKP '(' string_args ')' { /* z80: m32_unpack_call */ }
     | RINDEXP '(' string_args ')' { /* z80: m51_rindex_call */ }
     | INDEXP '(' string_args ')' { /* z80: m19_action_index_call */ }
     | SPLITP '(' split_args ')' { /* z80: m37_split_call */ }
     | SPLITP '(' ')' { /* z80: m37_split_default */ }
     | POSP '(' expression ')' { /* z80: m37_pos_call */ }
     | POSP '(' ')' { /* z80: m37_pos_default */ }
     | SUBSTRP '(' string_args ')' { /* z80: m19_action_substr_call */ }
     | JOINP '(' join_args ')' { /* z80: m19_action_join_call */ }
     | DOLLAR deref_operand { /* z80: m18_action_deref_sv */ }
     | ref_prefix expression ')' { /* z80: m18_action_ref */ }
     | ref_prefix ')' { /* z80: m59_ref_default */ }
     | CODEREF IDENT { /* z80: m18_action_coderef */ }
     | '[' print_optional ']' { /* z80: m18_action_anon_av */ }
     | ANONHASH print_optional '}' { /* z80: m18_action_anon_hv */ }
     | hash_target %prec EMPTY_PRINT { /* z80: m3_action_first */ }
     | hash_call { /* z80: m3_action_first */ }
     | exists_prefix expression ')' { /* z80: m17_action_exists */ }
     | delete_prefix expression ')' { /* z80: m17_action_delete */ }
     | WANTARRAY { /* z80: m15_action_wantarray */ }
     | WANTARRAY '(' ')' { /* z80: m15_action_wantarray */ }
     | array_target %prec EMPTY_PRINT { /* z80: m3_action_first */ }
     | indexed_atom { /* z80: m3_action_first */ }
     | last_target { /* z80: m3_action_first */ }
     | '(' ')' { /* z80: m14_action_empty */ }
     | array_call { /* z80: m3_action_first */ }
     | scalar_prefix expression ')' { /* z80: m14_action_scalar */ }
     | undef_prefix ')' { /* z80: m13_action_undef */ }
     | undef_prefix expression ')' { /* z80: m59_undef_value */ }
     | defined_prefix expression ')' { /* z80: m13_action_defined */ }
     | defined_prefix ')' { /* z80: m59_defined_default */ }
     | atom_call { /* z80: m3_action_first */ }
     | anon_definition { /* z80: m3_action_first */ }
     | sub_call { /* z80: m3_action_first */ }
     | UNDEF %prec EMPTY_PRINT { /* z80: m13_action_undef */ }
     | NUMBER { /* z80: m3_action_const */ }
     | INT { /* z80: m3_action_const */ }
     | STRING { /* z80: m3_action_const */ }
     | VAR { /* z80: m3_action_variable */ }
     | quoted { /* z80: m3_action_first */ }
     | print_call { /* z80: m3_action_first */ }
     | paren_expression %prec EMPTY_PRINT { /* z80: m3_action_first */ } ;
quoted : QSTART quote_parts QEND { /* z80: m10_action_quoted */ } ;
quote_parts : /* empty */
            | quote_parts quote_piece { /* z80: m10_action_quote_parts */ } ;
quote_piece : quoted { /* z80: m3_action_first */ }
            | quote_element { /* z80: m3_action_first */ }
            | array_target { /* z80: m59_quote_array_value */ }
            | quote_slice { /* z80: m59_quote_array_value */ }
            | STRING { /* z80: m3_action_const */ }
            | quote_scalar { /* z80: m3_action_first */ } ;
quote_scalar : VAR { /* z80: m3_action_variable */ }
             | last_target { /* z80: m3_action_first */ }
             | DOLLAR deref_operand { /* z80: m18_action_deref_sv */ } ;
quote_array_base : quote_scalar ARROW '[' { /* z80: m18_action_array_base */ }
                 | DOLLAR ELEMVAR '[' { /* z80: m33_implicit_array_base */ }
                 | DOLLAR deref_operand '[' { /* z80: m42_deref_array_base */ }
                 | quote_element ARROW '[' { /* z80: m18_action_array_base */ }
                 | quote_element '[' { /* z80: m18_action_array_base */ } ;
quote_hash_base : quote_scalar ARROW HOPEN { /* z80: m18_action_hash_base */ }
                | DOLLAR HELEMVAR HOPEN { /* z80: m33_implicit_hash_base */ }
                | DOLLAR deref_operand HOPEN { /* z80: m42_deref_hash_base */ }
                | quote_element ARROW HOPEN { /* z80: m18_action_hash_base */ }
                | quote_element HOPEN { /* z80: m18_action_hash_base */ } ;
quote_element : ELEMVAR '[' expression ']' { /* z80: m14_action_element */ }
              | HELEMVAR HOPEN expression '}' { /* z80: m17_action_element */ }
              | quote_array_base expression ']' { /* z80: m18_action_aindex */ }
              | quote_hash_base expression '}' { /* z80: m18_action_hindex */ } ;
quote_slice : ref_slice_base expression ']' { /* z80: m31_array_slice */ }
            | href_slice_base expression '}' { /* z80: m31_hash_slice */ } ;
block_code : anon_begin block { /* z80: m59_block_code */ } ;
block_args : block_code %prec EMPTY_PRINT { /* z80: m3_action_first */ }
           | block_code expression %prec PRINT { /* z80: m59_block_args */ }
           | block_code ',' expression %prec PRINT { /* z80: m14_action_comma */ } ;

%%
