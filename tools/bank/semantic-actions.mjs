import fs from 'node:fs';
// Build-time correspondence with grammar actions. Every not-yet-ported
// action reports a checked error; no action silently becomes a no-op.
const direct={
 m59_word_or:"59_word_or",
 m59_reverse:"59_reverse",m59_reverse_call:"59_reverse_call",m59_reverse_empty:"59_reverse_empty",
 m59_alarm:"59_alarm",m59_alarm_call:"59_alarm_call",m59_alarm_empty:"59_alarm_empty",
 m59_exit:"59_exit",m59_exit_call:"59_exit_call",m59_exit_empty:"59_exit_empty",
 m59_lc:"59_lc",m59_lc_call:"59_lc_call",m59_lc_default:"59_lc_default",
 m59_uc:"59_uc",m59_uc_call:"59_uc_call",m59_uc_default:"59_uc_default",
 m59_time:"59_time",m59_sleep:"59_sleep",m59_sleep_call:"59_sleep_call",m59_sleep_empty:"59_sleep_empty",
 m59_undef_value:"59_undef_value",
m59_tie_head:"59_tie_head",m59_tie_call_head:"59_tie_call_head",m59_tie:"59_tie",m59_tied:"59_tied",m59_tied_call:"59_tied_call",m59_untie:"59_untie",m59_untie_call:"59_untie_call",
m59_chomp:"59_chomp",m59_chomp_call:"59_chomp_call",m59_chomp_default:"59_chomp_default",
 m59_label:"59_label",m59_last:"59_last",m59_next:"59_next",m59_redo:"59_redo",m59_goto_label:"59_goto_label",
 m59_fexists:"59_fexists",m59_fregular:"59_fregular",m59_fdirectory:"59_fdirectory",m59_fsize:"59_fsize",
 m59_declare_sub:"59_declare_sub",
 m59_block_code:"59_block_code",m59_block_args:"59_block_args",
 m58_fileno:"58_fileno",m58_fileno_call:"58_fileno_call",
 m51_rindex:"51_rindex",m51_rindex_call:"51_rindex_call",
 m51_package_version:"51_package_version",m51_package_integer:"51_package_integer",
 m48_readline_empty:"readline_empty",m48_readline_safe:"readline_safe",m48_eof_argv:"eof_argv",
 m47_close_empty:"close_empty",m47_tell_empty:"tell_empty",m47_eof_empty:"eof_empty",m47_readline:"readline",m47_readline_call:"readline_call",m47_angle:"readline",m47_select:"selectio",m47_select_call:"selectio_call",m47_select_empty:"selectio_empty",
 m46_named_arg:"io_named_arg",m46_print_handle:"io_print_handle",m46_print_handle_call:"io_print_handle_call",
 m46_open:"io_open",m46_open_call:"io_open_call",
 m46_close:"io_close",m46_close_call:"io_close_call",
 m46_read:"io_read",m46_read_call:"io_read_call",
 m46_seek:"io_seek",m46_seek_call:"io_seek_call",
 m46_tell:"io_tell",m46_tell_call:"io_tell_call",
 m46_eof:"io_eof",m46_eof_call:"io_eof_call",
 m46_binmode:"io_binmode",m46_binmode_call:"io_binmode_call",

 m42_map_call:"map_call",m42_grep_call:"grep_call",
 m42_rand:"rand",m42_rand_call:"rand_call",m42_rand_empty:"rand_empty",m42_srand:"srand",m42_srand_call:"srand_call",m42_srand_empty:"srand_empty",
 m42_last_indirect:"last_indirect",m42_last_local:"last_local",
 m41_scoped_if:"scoped_if",m41_scoped_unless:"scoped_unless",m41_scoped_while:"scoped_while",m41_scoped_until:"scoped_until",
 m38_replacement_code:"replacement_code",m38_substitute_code:"substitute_code",
 m38_eval_string:"eval_string",m38_eval_default:"eval_default",
 m37_substitute:"substitute",m37_translate:"translate",
 m37_split:"split",m37_split_call:"split_call",m37_split_default:"split_default",
 m37_quote_array:"quote_array",m37_pos:"pos",m37_pos_call:"pos_call",m37_pos_default:"pos_default",
 m36_match_literal:"regex_match_literal",m36_qr:"regex_qr",m36_bind:"regex_bind",m36_notbind:"regex_notbind",
 m33_local_sv:"local_sv",m33_local_av:"local_av",m33_local_hv:"local_hv",
 m33_implicit_array_base:"implicit_array_base",m33_implicit_hash_base:"implicit_hash_base",m33_anon_prototype:"anon_prototype",m33_local_glob:"local_glob",m33_glob_named:"glob_named",m33_glob_dynamic:"glob_dynamic",m33_glob_slot:"glob_slot",
 m33_dynamic_coderef:"dynamic_coderef",m33_amp_implicit:"amp_implicit",m33_amp_explicit:"amp_explicit",m33_goto:"goto",
 m32_ord:"ord",m32_ord_call:"ord_call",m32_ord_default:"ord_default",
 m32_chr:"chr",m32_chr_call:"chr_call",m32_chr_default:"chr_default",
 m32_vec:"vec",m32_vec_call:"vec_call",
 m32_sprintf:"sprintf",m32_sprintf_call:"sprintf_call",
 m32_pack:"pack",m32_pack_call:"pack_call",
 m32_unpack:"unpack",m32_unpack_call:"unpack_call",

 m31_do:"do",m31_range:"range",m31_range3:"range3",
 m31_bare_arguments:"bare_arguments",m31_aand:"aand",m31_aor:"aor",m31_ador:"ador",
 m31_ref_slice_base:"ref_slice_base",m31_href_slice_base:"href_slice_base",m31_array_slice:"array_slice",m31_hash_slice:"hash_slice",
 m31_list_slice_base:"list_slice_base",m31_list_slice:"list_slice",
 m31_parenthesized:"parenthesized",m31_repeat:"repeat",
 m31_local_aslice:"local_aslice",m31_local_hslice:"local_hslice",m31_local_aelem:"local_aelem",
 m31_aslice:"aslice",m31_hslice:"hslice",
 m31_for_open:"for_open",m31_cfor:"cfor",m31_cfor_init:"cfor_init",m31_condition_true:"condition_true",m31_header_default:"header_open_default",
 m30_local_element:"local_element",
 m28_eval:"eval",m60_diagnostic:"diagnostic",m60_diagnostic_call:"diagnostic_call",m60_diagnostic_empty:"diagnostic_empty",
 m29_no:"no",m29_phase:"phase",
 m39_use_version:"39_use_version",m39_no_version:"39_no_version",
 m26_use:"use",m26_require:"require",m26_require_name:"require_name",
 m25_bless:"bless",m25_bless_call:"bless_call",m25_caller:"caller",m25_caller_call:"caller_call",m25_caller_empty:"caller_empty",m25_method_named:"method_named",m25_class_method_named:"class_method_named",m25_method_variable:"method_variable",m25_class_method_variable:"class_method_variable",m25_method_call:"method_call",m25_method_empty:"method_empty",
 m24_glob:"glob",m24_local_scalar:"local_scalar",m24_local_array:"local_array",m24_local_hash:"local_hash",
 m23_header_our:"header_our",m23_package_statement:"package_statement",m23_package_enter:"package_enter",m23_package_block:"package_block",
 m23_our_scalar:"our_scalar",m23_our_array:"our_array",m23_our_hash:"our_hash",m23_our_list:"our_list",m2_action_none:'none',m3_action_first:'first',m3_action_second:'second',m4_action_program:'program',m4_action_sequence:'sequence',m3_action_const:'const',m13_action_undef:'undef',m3_action_positive:'second',m10_action_print:'print',m10_action_print_call:'print_call',m11_action_discard:'discard',m10_action_quote_parts:'quote_parts',m10_action_quoted:'quoted',m13_action_simple_done:'simple_done',m3_action_variable:'variable',m13_action_my:'my',m14_action_assign:'assign',m4_action_scope_enter:'scope_enter',m4_action_block:'block',m16_action_bare:'bare',m13_action_condition:'condition',m4_action_if:'if',m16_action_unless:'unless',m16_action_while:'while',m16_action_until:'until',m16_post_if:'post_if',m16_post_unless:'post_unless',m16_post_while:'post_while',m16_post_until:'post_until'};
const binary={m32_band:115,m32_bor:116,m32_bxor:117,m32_shl:119,m32_shr:120,m3_action_add:7,m3_action_subtract:8,m3_action_multiply:9,m3_action_divide:10,m10_action_concat:27,m13_action_eq:17,m13_action_ne:18,m13_action_lt:19,m13_action_le:20,m13_action_gt:21,m13_action_ge:22,m13_action_ncmp:40,m13_action_seq:41,m13_action_sne:42,m13_action_slt:43,m13_action_sle:44,m13_action_sgt:45,m13_action_sge:46,m13_action_scmp:47};
const unary={m32_bnot:118,m3_action_negate:12,m13_action_not:38,m13_action_defined:39};
direct.m59_defined_default='59_defined_default';
direct.m59_ref_default='59_ref_default';
direct.m59_local_target='59_local_target';
direct.m59_quote_array_value='59_quote_array_value';
const update={m14_action_preinc:[13,8,1],m14_action_predec:[14,8,1],m14_action_postinc:[13,10,0],m14_action_postdec:[14,10,0]};
const control={m16_last:0,m16_next:1,m16_redo:2};
const short={m13_action_and:35,m13_action_or:36,m13_action_dor:37};
const compound={m32_aband:115,m32_abor:116,m32_abxor:117,m32_ashl:119,m32_ashr:120,m31_arepeat:111,m14_action_aadd:7,m14_action_asub:8,m14_action_amul:9,m14_action_adiv:10,m14_action_acat:27};
direct.m13_action_select='select';
Object.assign(direct,{m14_action_comma:'comma',m14_action_empty:'empty_expression',m14_action_scalar:'scalar',m10_action_print_empty:'print_empty'});
Object.assign(direct,{m14_action_parent_assign:'parent_assign',m14_action_my_item:'my_item',m14_action_my_more:'my_more',m14_action_my_list:'my_list'});
const myItem={m22_action_my_array_item:[50,2],m22_action_my_hash_item:[69,4]};
const collection={m14_action_array:[50,2],m14_action_last:[52,2],m17_action_hash:[69,4]};
const element={m14_action_element:[51,2],m17_action_element:[70,4]};
const myCollection={m14_action_my_array:[55,2],m17_action_my_hash:[71,4]};
const hashBuiltin={m17_action_keys:[72,1],m17_action_values:[73,1],m17_action_keys_call:[72,2],m17_action_values_call:[73,2],m17_action_exists:[74,1],m17_action_delete:[75,1]};
const push={m14_action_push:[0,1,3],m14_action_unshift:[1,1,3],m14_action_push_call:[0,2,4],m14_action_unshift_call:[1,2,4],m14_action_push_empty:[0,1,65535],m14_action_push_empty_call:[0,2,65535]};
const pop={m14_action_pop:[0,1],m14_action_shift:[1,1],m14_action_pop_call:[0,2],m14_action_shift_call:[1,2]};
Object.assign(direct,{m18_action_refgen:'refgen',m18_action_ref:'ref'});
Object.assign(direct,{m19_action_scalar_arg:'scalar_arg',m19_action_args_two:'string_args',m19_action_args_more:'string_args',m19_action_join_args:'join_args',m19_action_length:'length',m19_action_length_default:'length_default'});
const stringFixed={m19_action_index:[89,1],m19_action_index_call:[89,2],m19_action_substr:[90,1],m19_action_substr_call:[90,2]};
const join={m19_action_join:1,m19_action_join_call:2};
Object.assign(direct,{m16_header_my:'header_my',m16_header_var:'header_var',m16_header_default:'header_default',m16_action_for:'for',m16_post_for:'post_for'});
Object.assign(direct,{m11_action_sub_begin:'sub_begin',m12_action_anon_begin:'anon_begin',m11_action_sub:'sub',m12_action_anon:'anon',m15_action_call:'call',m18_action_coderef:'coderef',m15_action_refcall:'refcall',m15_action_callback:'callback',m11_action_return:'return',m11_action_return_empty:'return_empty',m15_action_wantarray:'wantarray'});
const defaultPop={m15_action_pop:0,m15_action_shift:1};
direct.m20_action_sort='sort';
Object.assign(direct,{m42_scalar_prototype:'scalar_prototype',m51_prototype:'51_prototype'});
Object.assign(direct,{fold_action_sub:'constant_sub',fold_prototype:'prototype',fold_bare_call:'bare_call'});
const listOperator={m20_action_map:0,m20_action_grep:1,m20_action_sort_block:2};
Object.assign(direct,{m36_list_expression:'list_expression',m36_map_expression:'map_expression',m36_grep_expression:'grep_expression'});
const reference={m42_deref_array_base:[77,'deref_base'],m42_deref_hash_base:[78,'deref_base'],m18_action_deref_sv:[76,'deref'],m18_action_deref_av:[77,'deref'],m18_action_deref_hv:[78,'deref'],m18_action_array_base:[77,'reference_base'],m18_action_hash_base:[78,'reference_base'],m18_action_aindex:[83,'reference_index'],m18_action_hindex:[84,'reference_index'],m18_action_anon_av:[80,'anonymous_collection'],m18_action_anon_hv:[81,'anonymous_collection']};
export function semanticActions(){
 const entries=[...fs.readFileSync('build/bank/parser/parser-actions.inc','utf8').matchAll(/\bDW (\w+)/g)].map(m=>m[1]);
 const report=JSON.parse(fs.readFileSync('build/bank/parser/parser-report.json','utf8'));
 if(entries.length!==report.constants.YYNRULES+1)throw Error('Missing grammar action mapping');
 const actions=[...new Set(entries)],lines=['semantic32_dispatch:','LD HL,(CC32_RULE)',`LD DE,${entries.length}`,'PUSH HL','OR A','SBC HL,DE','POP HL','JP NC,mm_range','ADD HL,HL','LD DE,semantic32_actions','ADD HL,DE','LD E,(HL)','INC HL','LD D,(HL)','EX DE,HL','JP (HL)','semantic32_actions:',...entries.map(a=>'DW semantic32_gate_'+a)];
 for(const a of actions){
  lines.push('semantic32_gate_'+a+':');
  if(direct[a])lines.push('JP semantic32_'+direct[a]);
  else if(myItem[a]){const [kind,sigil]=myItem[a];lines.push('LD A,'+kind,'LD B,'+sigil,'JP semantic32_my_collection_item');}
  else if(binary[a])lines.push('LD A,'+binary[a],'JP semantic32_binary');
  else if(unary[a])lines.push('LD A,'+unary[a],'JP semantic32_unary');
  else if(update[a]){const [kind,flags,rhs]=update[a];lines.push('LD A,'+kind,'LD B,'+flags,'LD HL,'+rhs,'JP semantic32_update');}
  else if(Object.hasOwn(control,a))lines.push('LD A,'+control[a],'JP semantic32_loop_control');
  else if(short[a])lines.push('LD A,'+short[a],'JP semantic32_short');
  else if(compound[a])lines.push('LD A,'+compound[a],'JP semantic32_compound');
  else if(collection[a]||element[a]||myCollection[a]){const table=collection[a]?collection:element[a]?element:myCollection;const [kind,sigil]=table[a];lines.push('LD A,'+kind,'LD B,'+sigil,'JP semantic32_'+(table===collection?'collection':table===element?'element':'my_collection'));}
  else if(hashBuiltin[a]){const [kind,rhs]=hashBuiltin[a];lines.push('LD A,'+kind,'LD HL,'+rhs,'JP semantic32_hash_builtin');}
  else if(push[a]){const [front,target,list]=push[a];lines.push('LD A,'+front,'LD HL,'+target,'LD BC,'+list,'JP semantic32_push');}
  else if(pop[a]){const [front,target]=pop[a];lines.push('LD A,'+front,'LD HL,'+target,'JP semantic32_pop');}
  else if(reference[a]){const [kind,action]=reference[a];lines.push('LD A,'+kind,'JP semantic32_'+action);}
  else if(stringFixed[a]){const [kind,rhs]=stringFixed[a];lines.push('LD A,'+kind,'LD HL,'+rhs,'JP semantic32_string_fixed');}
  else if(join[a])lines.push('LD HL,'+join[a],'JP semantic32_join');
  else if(Object.hasOwn(defaultPop,a))lines.push('LD A,'+defaultPop[a],'JP semantic32_default_pop');
  else if(Object.hasOwn(listOperator,a))lines.push('LD A,'+listOperator[a],'JP semantic32_list_operator');
  else lines.push('JP lexer32_unsupported');
 }
 const implemented=actions.filter(a=>direct[a]||myItem[a]||binary[a]||unary[a]||update[a]||Object.hasOwn(control,a)||short[a]||compound[a]||collection[a]||element[a]||myCollection[a]||hashBuiltin[a]||push[a]||pop[a]||reference[a]||stringFixed[a]||join[a]||Object.hasOwn(defaultPop,a)||Object.hasOwn(listOperator,a));
 return {source:lines.join('\n')+'\n',entries,implemented,pending:actions.filter(a=>!implemented.includes(a))};
}
