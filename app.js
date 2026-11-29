var __defProp = Object.defineProperty;
var __getOwnPropNames = Object.getOwnPropertyNames;
var __esm = (fn, res) => function __init() {
  return fn && (res = (0, fn[__getOwnPropNames(fn)[0]])(fn = 0)), res;
};
var __export = (target, all) => {
  for (var name in all)
    __defProp(target, name, { get: all[name], enumerable: true });
};

// web/op-tree.mjs
function opTreeRows(ops, rootId) {
  const byId = new Map(ops.map((o) => [o.id, o])), seen = /* @__PURE__ */ new Set(), rows = [];
  const linked = new Set(ops.flatMap((o) => [o.child, o.sibling]));
  const roots = [rootId, ...ops.filter((o) => !linked.has(o.id)).map((o) => o.id)];
  const pending = roots.reverse().map((id) => ({ id, depth: 0 }));
  while (pending.length) {
    const { id, depth } = pending.pop(), o = byId.get(id);
    if (!o || seen.has(id)) continue;
    seen.add(id);
    rows.push({ o, depth });
    if (o.sibling) pending.push({ id: o.sibling, depth });
    if (o.child) pending.push({ id: o.child, depth: depth + 1 });
  }
  for (const o of ops) if (!seen.has(o.id)) rows.push({ o, depth: 0 });
  return rows;
}
var init_op_tree = __esm({
  "web/op-tree.mjs"() {
  }
});

// web/op-guide.mjs
function explainOp(name, flags) {
  if (name === "APOP") return flags & 1 ? "shift \u3067\u914D\u5217\u306E\u5148\u982D\u306E\u5024\u3092\u53D6\u308A\u51FA\u3057\u307E\u3059\u3002" : "pop \u3067\u914D\u5217\u306E\u672B\u5C3E\u306E\u5024\u3092\u53D6\u308A\u51FA\u3057\u307E\u3059\u3002";
  if (name === "APUSH") return flags & 1 ? "unshift \u3067\u914D\u5217\u306E\u5148\u982D\u306B\u5024\u3092\u8FFD\u52A0\u3057\u307E\u3059\u3002" : "push \u3067\u914D\u5217\u306E\u672B\u5C3E\u306B\u5024\u3092\u8FFD\u52A0\u3057\u307E\u3059\u3002";
  if (name === "NCMP" || name === "SCMP") return (name === "NCMP" ? "\u6570\u5024" : "\u6587\u5B57\u5217") + "\u3068\u3057\u3066\u5DE6\u53F3\u3092\u6BD4\u8F03\u3057\u3001\u22121\u30010\u30011 \u306E\u3044\u305A\u308C\u304B\u3092\u8FD4\u3057\u307E\u3059\u3002";
  const string = name.startsWith("S");
  const condition = comparisons[string ? name.slice(1) : name];
  if (condition) return (string ? "\u6587\u5B57\u5217" : "\u6570\u5024") + "\u3068\u3057\u3066\u5DE6\u53F3\u3092\u6BD4\u8F03\u3057\u307E\u3059\u3002\u6761\u4EF6\u306F\u300C" + condition + "\u300D\u3067\u3059\u3002";
  return descriptions[name] ?? "\u3053\u306EOP\u306E\u7A2E\u985E\u306F\u307E\u3060\u7279\u5B9A\u3067\u304D\u307E\u305B\u3093\u3002";
}
var descriptions, comparisons;
var init_op_guide = __esm({
  "web/op-guide.mjs"() {
    descriptions = {
      CONST: "\u5B9A\u6570\u3092\u8A55\u4FA1\u30B9\u30BF\u30C3\u30AF\u306B\u7A4D\u307F\u307E\u3059\u3002",
      PRINT: "\u5F15\u6570\u3092\u9806\u306B\u6587\u5B57\u5217\u3068\u3057\u3066\u3001\u73FE\u5728\u306E\u51FA\u529B\u5148\u306B\u66F8\u304D\u307E\u3059\u3002",
      PADSV: "\u73FE\u5728\u306E\u30B9\u30B3\u30FC\u30D7\u306B\u3042\u308B\u30EC\u30AD\u30B7\u30AB\u30EB\u5909\u6570\u306E\u5024\u3092\u8AAD\u307F\u307E\u3059\u3002",
      GVSV: "\u30D1\u30C3\u30B1\u30FC\u30B8\u5909\u6570\u306E\u5024\u3092\u8AAD\u307F\u307E\u3059\u3002",
      DECLARE: "my \u3067\u5BA3\u8A00\u3057\u305F\u5909\u6570\u3092\u4F5C\u308A\u307E\u3059\u3002\u521D\u671F\u5024\u3092\u7701\u304F\u3068 undef \u304C\u5165\u308A\u307E\u3059\u3002",
      SASSIGN: "\u53F3\u8FBA\u306E\u5024\u3092\u5909\u6570\u306B\u4EE3\u5165\u3057\u307E\u3059\u3002",
      ADD: "\u5DE6\u8FBA\u3068\u53F3\u8FBA\u306E\u6570\u5024\u3092\u8DB3\u3057\u307E\u3059\u3002",
      SUBTRACT: "\u5DE6\u8FBA\u306E\u6570\u5024\u304B\u3089\u53F3\u8FBA\u306E\u6570\u5024\u3092\u5F15\u304D\u307E\u3059\u3002",
      MULTIPLY: "\u5DE6\u8FBA\u3068\u53F3\u8FBA\u306E\u6570\u5024\u3092\u639B\u3051\u307E\u3059\u3002",
      DIVIDE: "\u5DE6\u8FBA\u306E\u6570\u5024\u3092\u53F3\u8FBA\u306E\u6570\u5024\u3067\u5272\u308A\u307E\u3059\u3002",
      POSITIVE: "\u5358\u9805\u306E + \u3092\u51E6\u7406\u3057\u307E\u3059\u3002",
      NEGATE: "\u6570\u5024\u306E\u7B26\u53F7\u3092\u53CD\u8EE2\u3057\u307E\u3059\u3002",
      INC: "++ \u3067\u5BFE\u8C61\u306E\u5024\u3092\u4E00\u3064\u9032\u3081\u307E\u3059\u3002",
      DEC: "-- \u3067\u5BFE\u8C61\u306E\u5024\u3092\u4E00\u3064\u6E1B\u3089\u3057\u307E\u3059\u3002",
      ENTER: "\u30D6\u30ED\u30C3\u30AF\u306B\u5165\u308A\u3001\u30B9\u30B3\u30FC\u30D7\u306E\u958B\u59CB\u4F4D\u7F6E\u3092\u8A18\u9332\u3057\u307E\u3059\u3002",
      LEAVE: "\u30D6\u30ED\u30C3\u30AF\u3092\u629C\u3051\u3001\u305D\u306E\u30B9\u30B3\u30FC\u30D7\u306E\u5909\u6570\u3092\u7247\u4ED8\u3051\u307E\u3059\u3002",
      COND_EXPR: "\u6761\u4EF6\u306E\u771F\u507D\u3092\u8ABF\u3079\u3066\u3001\u6B21\u306B\u5B9F\u884C\u3059\u308BOP\u3092\u9078\u3073\u307E\u3059\u3002",
      NULL: "\u6587\u306E\u533A\u5207\u308A\u3092\u51E6\u7406\u3057\u307E\u3059\u3002",
      WARN: "\u8B66\u544A\u30E1\u30C3\u30BB\u30FC\u30B8\u3092\u901A\u77E5\u3057\u307E\u3059\u3002",
      DIE: "\u4F8B\u5916\u3092\u767A\u751F\u3055\u305B\u307E\u3059\u3002\u6355\u6349\u3059\u308B eval \u304C\u3042\u308C\u3070\u3001\u305D\u3053\u306B\u5236\u5FA1\u304C\u79FB\u308A\u307E\u3059\u3002",
      CONCAT: "\u5DE6\u8FBA\u306E\u6587\u5B57\u5217\u306E\u5F8C\u308D\u306B\u53F3\u8FBA\u306E\u6587\u5B57\u5217\u3092\u3064\u306A\u304E\u307E\u3059\u3002",
      INTERPOLATE: "\u5F15\u7528\u7B26\u306E\u4E2D\u306E\u6587\u5B57\u5217\u3068\u5C55\u958B\u3057\u305F\u5024\u3092\u9806\u306B\u3064\u306A\u304E\u307E\u3059\u3002",
      DISCARD: "\u5F0F\u306E\u8A55\u4FA1\u3092\u7D42\u3048\u3001\u4F7F\u308F\u306A\u3044\u7D50\u679C\u3092\u30B9\u30BF\u30C3\u30AF\u304B\u3089\u53D6\u308A\u9664\u304D\u307E\u3059\u3002",
      ENTERSUB: "\u540D\u524D\u3067\u6307\u5B9A\u3057\u305F\u30B5\u30D6\u30EB\u30FC\u30C1\u30F3\u306B\u5F15\u6570\u3092\u6E21\u3057\u3066\u547C\u3073\u51FA\u3057\u307E\u3059\u3002",
      RETURN: "\u8FD4\u308A\u5024\u3092\u547C\u3073\u51FA\u3057\u5143\u306B\u8FD4\u3057\u307E\u3059\u3002",
      LEAVESUB: "\u30B5\u30D6\u30EB\u30FC\u30C1\u30F3\u306E\u672B\u5C3E\u3067\u547C\u3073\u51FA\u3057\u5143\u306B\u623B\u308A\u307E\u3059\u3002",
      ANONCODE: "\u533F\u540D\u30B5\u30D6\u30EB\u30FC\u30C1\u30F3\u3078\u306E\u53C2\u7167\u3092\u7528\u610F\u3057\u307E\u3059\u3002",
      CALLREF: "\u30B3\u30FC\u30C9\u53C2\u7167\u304C\u6307\u3059\u30B5\u30D6\u30EB\u30FC\u30C1\u30F3\u3092\u547C\u3073\u51FA\u3057\u307E\u3059\u3002",
      AND: "\u5DE6\u8FBA\u304C\u771F\u306E\u3068\u304D\u3060\u3051\u53F3\u8FBA\u3092\u8A55\u4FA1\u3057\u307E\u3059\u3002",
      OR: "\u5DE6\u8FBA\u304C\u507D\u306E\u3068\u304D\u3060\u3051\u53F3\u8FBA\u3092\u8A55\u4FA1\u3057\u307E\u3059\u3002",
      DOR: "\u5DE6\u8FBA\u304C undef \u306E\u3068\u304D\u3060\u3051\u53F3\u8FBA\u3092\u8A55\u4FA1\u3057\u307E\u3059\u3002",
      NOT: "\u5024\u306E\u771F\u507D\u3092\u53CD\u8EE2\u3057\u307E\u3059\u3002",
      DEFINED: "\u5024\u304C undef \u4EE5\u5916\u306A\u3089\u771F\u3092\u8FD4\u3057\u307E\u3059\u3002",
      SELECT: "\u4E09\u9805\u6F14\u7B97\u5B50\u306E\u6761\u4EF6\u3092\u8ABF\u3079\u3066\u3001\u8A55\u4FA1\u3059\u308B\u5074\u3092\u9078\u3073\u307E\u3059\u3002",
      JOIN: "\u5206\u5C90\u3057\u305F\u5B9F\u884C\u7D4C\u8DEF\u304C\u3053\u3053\u3067\u5408\u6D41\u3057\u307E\u3059\u3002",
      AV: "\u914D\u5217\u3092\u8A55\u4FA1\u3057\u307E\u3059\u3002\u30EA\u30B9\u30C8\u6587\u8108\u3067\u306F\u8981\u7D20\u3092\u3001\u30B9\u30AB\u30E9\u30FC\u6587\u8108\u3067\u306F\u8981\u7D20\u6570\u3092\u8FD4\u3057\u307E\u3059\u3002",
      AELEM: "\u6DFB\u5B57\u3067\u6307\u5B9A\u3057\u305F\u914D\u5217\u306E\u8981\u7D20\u3092\u53D6\u308A\u51FA\u3057\u307E\u3059\u3002",
      ALAST: "\u914D\u5217\u306E\u6700\u5F8C\u306E\u6DFB\u5B57\u3092\u6271\u3044\u307E\u3059\u3002",
      MARK: "\u3053\u306E\u5F8C\u306B\u4E26\u3076\u5024\u306E\u958B\u59CB\u4F4D\u7F6E\u3092\u8A18\u9332\u3057\u307E\u3059\u3002",
      LIST: "\u533A\u5207\u308A\u4EE5\u964D\u306E\u5024\u3092\u30EA\u30B9\u30C8\u306B\u307E\u3068\u3081\u3001\u547C\u3073\u51FA\u3057\u5074\u306E\u6587\u8108\u306B\u5408\u308F\u305B\u307E\u3059\u3002",
      AVREF: "\u5F8C\u7D9A\u306EOP\u304C\u64CD\u4F5C\u3059\u308B\u914D\u5217\u3092\u30B9\u30BF\u30C3\u30AF\u306B\u7A4D\u307F\u307E\u3059\u3002",
      LVALUE: "\u4EE3\u5165\u5148\u3068\u3057\u3066\u4F7F\u3046\u5909\u6570\u3092\u53D6\u5F97\u3057\u307E\u3059\u3002",
      STORE: "\u6307\u5B9A\u3057\u305F\u683C\u7D0D\u5148\u306B\u3001\u8A55\u4FA1\u6E08\u307F\u306E\u5024\u3092\u66F8\u304D\u8FBC\u307F\u307E\u3059\u3002",
      LASSIGN: "\u53F3\u8FBA\u306E\u30EA\u30B9\u30C8\u306E\u5024\u3092\u3001\u5DE6\u8FBA\u306E\u5909\u6570\u3084\u8981\u7D20\u306B\u9806\u306B\u4EE3\u5165\u3057\u307E\u3059\u3002",
      FREEZE: "\u30EA\u30B9\u30C8\u4EE3\u5165\u3067\u3001\u4EE3\u5165\u524D\u306E\u53F3\u8FBA\u306E\u5024\u3092\u4FDD\u3064\u305F\u3081\u306E\u51E6\u7406\u3067\u3059\u3002",
      DUP: "\u30B9\u30BF\u30C3\u30AF\u306E\u4E00\u756A\u4E0A\u306B\u3042\u308B\u5024\u3092\u3082\u3046\u4E00\u5EA6\u7A4D\u307F\u307E\u3059\u3002",
      SCALAR: "\u5B50\u306E\u5F0F\u3092\u30B9\u30AB\u30E9\u30FC\u6587\u8108\u3067\u8A55\u4FA1\u3057\u307E\u3059\u3002",
      WANTARRAY: "\u30B5\u30D6\u30EB\u30FC\u30C1\u30F3\u304C\u547C\u3070\u308C\u305F\u6587\u8108\u3092\u8ABF\u3079\u307E\u3059\u3002",
      LOOP_ENTER: "\u30EB\u30FC\u30D7\u306B\u5165\u308A\u3001\u53CD\u5FA9\u3084\u8131\u51FA\u306B\u4F7F\u3046\u4F4D\u7F6E\u3092\u8A18\u9332\u3057\u307E\u3059\u3002",
      ITER: "\u53CD\u5FA9\u5BFE\u8C61\u304B\u3089\u6B21\u306E\u8981\u7D20\u3092\u53D6\u308A\u51FA\u3057\u307E\u3059\u3002",
      LOOP_EXIT: "\u30EB\u30FC\u30D7\u3092\u629C\u3051\u3001\u53CD\u5FA9\u7528\u306E\u72B6\u614B\u3092\u7247\u4ED8\u3051\u307E\u3059\u3002",
      LOOP_CONTROL: "next\u3001last\u3001redo \u306B\u5FDC\u3058\u3066\u30EB\u30FC\u30D7\u5185\u306E\u5B9F\u884C\u4F4D\u7F6E\u3092\u79FB\u3057\u307E\u3059\u3002",
      HV: "\u30CF\u30C3\u30B7\u30E5\u3092\u3001\u305D\u306E\u5F0F\u304C\u4F7F\u308F\u308C\u308B\u6587\u8108\u3067\u8A55\u4FA1\u3057\u307E\u3059\u3002",
      HELEM: "\u30AD\u30FC\u3067\u6307\u5B9A\u3057\u305F\u30CF\u30C3\u30B7\u30E5\u8981\u7D20\u3092\u53D6\u308A\u51FA\u3057\u307E\u3059\u3002",
      HVREF: "\u5F8C\u7D9A\u306EOP\u304C\u64CD\u4F5C\u3059\u308B\u30CF\u30C3\u30B7\u30E5\u3092\u30B9\u30BF\u30C3\u30AF\u306B\u7A4D\u307F\u307E\u3059\u3002",
      KEYS: "\u30CF\u30C3\u30B7\u30E5\u306E\u30AD\u30FC\u3092\u53D6\u308A\u51FA\u3057\u307E\u3059\u3002\u30B9\u30AB\u30E9\u30FC\u6587\u8108\u3067\u306F\u500B\u6570\u3092\u8FD4\u3057\u307E\u3059\u3002",
      VALUES: "\u30CF\u30C3\u30B7\u30E5\u306E\u5024\u3092\u53D6\u308A\u51FA\u3057\u307E\u3059\u3002\u30B9\u30AB\u30E9\u30FC\u6587\u8108\u3067\u306F\u500B\u6570\u3092\u8FD4\u3057\u307E\u3059\u3002",
      EXISTS: "\u6307\u5B9A\u3057\u305F\u8981\u7D20\u304C\u5B58\u5728\u3059\u308B\u304B\u8ABF\u3079\u307E\u3059\u3002",
      DELETE: "\u6307\u5B9A\u3057\u305F\u8981\u7D20\u3092\u524A\u9664\u3057\u307E\u3059\u3002",
      RV2SV: "\u53C2\u7167\u5148\u306E\u30B9\u30AB\u30E9\u30FC\u3092\u53D6\u5F97\u3057\u307E\u3059\u3002",
      RV2AV: "\u53C2\u7167\u5148\u306E\u914D\u5217\u3092\u53D6\u5F97\u3057\u307E\u3059\u3002",
      RV2HV: "\u53C2\u7167\u5148\u306E\u30CF\u30C3\u30B7\u30E5\u3092\u53D6\u5F97\u3057\u307E\u3059\u3002",
      REFGEN: "\u5BFE\u8C61\u306E\u5024\u3078\u306E\u53C2\u7167\u3092\u4F5C\u308A\u307E\u3059\u3002",
      ANONAV: "\u8981\u7D20\u304B\u3089\u533F\u540D\u914D\u5217\u3092\u4F5C\u308A\u3001\u305D\u306E\u53C2\u7167\u3092\u8FD4\u3057\u307E\u3059\u3002",
      ANONHV: "\u30AD\u30FC\u3068\u5024\u306E\u7D44\u304B\u3089\u533F\u540D\u30CF\u30C3\u30B7\u30E5\u3092\u4F5C\u308A\u3001\u305D\u306E\u53C2\u7167\u3092\u8FD4\u3057\u307E\u3059\u3002",
      REF: "\u53C2\u7167\u306E\u7A2E\u985E\u3092\u8ABF\u3079\u307E\u3059\u3002\u30AA\u30D6\u30B8\u30A7\u30AF\u30C8\u306A\u3089\u30AF\u30E9\u30B9\u540D\u3092\u8FD4\u3057\u307E\u3059\u3002",
      AELEM_REF: "\u53C2\u7167\u5148\u306E\u914D\u5217\u304B\u3089\u3001\u6DFB\u5B57\u3067\u8981\u7D20\u3092\u6307\u5B9A\u3057\u307E\u3059\u3002",
      HELEM_REF: "\u53C2\u7167\u5148\u306E\u30CF\u30C3\u30B7\u30E5\u304B\u3089\u3001\u30AD\u30FC\u3067\u8981\u7D20\u3092\u6307\u5B9A\u3057\u307E\u3059\u3002",
      CODEREF: "\u540D\u524D\u4ED8\u304D\u30B5\u30D6\u30EB\u30FC\u30C1\u30F3\u3078\u306E\u53C2\u7167\u3092\u53D6\u5F97\u3057\u307E\u3059\u3002",
      EXISTS_REF: "\u53C2\u7167\u5148\u306B\u6307\u5B9A\u3057\u305F\u8981\u7D20\u304C\u5B58\u5728\u3059\u308B\u304B\u8ABF\u3079\u307E\u3059\u3002",
      DELETE_REF: "\u53C2\u7167\u5148\u304B\u3089\u6307\u5B9A\u3057\u305F\u8981\u7D20\u3092\u524A\u9664\u3057\u307E\u3059\u3002",
      LENGTH: "\u6587\u5B57\u5217\u306E\u9577\u3055\u3092\u8FD4\u3057\u307E\u3059\u3002",
      INDEX: "\u6587\u5B57\u5217\u3092\u524D\u304B\u3089\u691C\u7D22\u3057\u3001\u898B\u3064\u304B\u3063\u305F\u4F4D\u7F6E\u3092\u8FD4\u3057\u307E\u3059\u3002",
      RINDEX: "\u6587\u5B57\u5217\u3092\u5F8C\u308D\u304B\u3089\u691C\u7D22\u3057\u3001\u898B\u3064\u304B\u3063\u305F\u4F4D\u7F6E\u3092\u8FD4\u3057\u307E\u3059\u3002",
      SUBSTR: "\u958B\u59CB\u4F4D\u7F6E\u3068\u9577\u3055\u3092\u4F7F\u3063\u3066\u90E8\u5206\u6587\u5B57\u5217\u3092\u53D6\u308A\u51FA\u3059\u304B\u3001\u7F6E\u304D\u63DB\u3048\u307E\u3059\u3002",
      STRING_JOIN: "\u533A\u5207\u308A\u6587\u5B57\u3092\u631F\u3093\u3067\u30EA\u30B9\u30C8\u306E\u5024\u3092\u3064\u306A\u304E\u307E\u3059\u3002",
      LIST_ENTER: "map\u3001grep\u3001sort \u3067\u30EA\u30B9\u30C8\u3092\u51E6\u7406\u3059\u308B\u6E96\u5099\u3092\u3057\u307E\u3059\u3002",
      LIST_STEP: "\u30EA\u30B9\u30C8\u306B\u5BFE\u3059\u308B\u53CD\u5FA9\u3084\u6BD4\u8F03\u3092\u6B21\u306B\u9032\u3081\u307E\u3059\u3002",
      LIST_CAPTURE: "\u30EA\u30B9\u30C8\u306E\u51E6\u7406\u306B\u4F7F\u3046\u30D6\u30ED\u30C3\u30AF\u306E\u8A55\u4FA1\u7D50\u679C\u3092\u53D7\u3051\u53D6\u308A\u307E\u3059\u3002",
      DRAFT_IV: "\u6574\u6570\u30EA\u30C6\u30E9\u30EB\u3092\u89E3\u6790\u3057\u3066\u3044\u308B\u9593\u3060\u3051\u4F7F\u3046\u4EEE\u306EOP\u3067\u3059\u3002",
      GLOB: "\u540D\u524D\u306B\u5BFE\u5FDC\u3059\u308B\u578B\u30B0\u30ED\u30D6\u3092\u53D6\u5F97\u3057\u307E\u3059\u3002",
      BLESS: "\u53C2\u7167\u5148\u3092\u6307\u5B9A\u3057\u305F\u30AF\u30E9\u30B9\u306E\u30AA\u30D6\u30B8\u30A7\u30AF\u30C8\u306B\u3057\u307E\u3059\u3002",
      METHOD: "\u30AA\u30D6\u30B8\u30A7\u30AF\u30C8\u307E\u305F\u306F\u30AF\u30E9\u30B9\u304B\u3089\u30E1\u30BD\u30C3\u30C9\u3092\u63A2\u3057\u3066\u547C\u3073\u51FA\u3057\u307E\u3059\u3002",
      CALLER: "\u547C\u3073\u51FA\u3057\u5143\u306E\u30D1\u30C3\u30B1\u30FC\u30B8\u3084\u30D5\u30A1\u30A4\u30EB\u3001\u884C\u756A\u53F7\u306A\u3069\u3092\u8FD4\u3057\u307E\u3059\u3002",
      REQUIRE: "\u6307\u5B9A\u3055\u308C\u305F\u30D5\u30A1\u30A4\u30EB\u3092\u8AAD\u307F\u8FBC\u307F\u3001\u89E3\u6790\u3057\u3066\u5B9F\u884C\u3057\u307E\u3059\u3002",
      ENTERTRY: "eval \u30D6\u30ED\u30C3\u30AF\u306B\u5165\u308A\u3001\u4F8B\u5916\u3092\u6355\u6349\u3059\u308B\u6E96\u5099\u3092\u3057\u307E\u3059\u3002",
      LEAVETRY: "eval \u30D6\u30ED\u30C3\u30AF\u306E\u8A55\u4FA1\u3092\u7D42\u3048\u307E\u3059\u3002",
      PHASE: "BEGIN \u3084 END \u306A\u3069\u306E\u30D6\u30ED\u30C3\u30AF\u3092\u3001\u6307\u5B9A\u3055\u308C\u305F\u6BB5\u968E\u3067\u5B9F\u884C\u3059\u308B\u305F\u3081\u306B\u6271\u3044\u307E\u3059\u3002",
      DO_CAPTURE: "do \u30D6\u30ED\u30C3\u30AF\u306E\u5F0F\u306E\u7D50\u679C\u3092\u4FDD\u6301\u3057\u307E\u3059\u3002",
      ENTERDO: "do \u306E\u8A55\u4FA1\u3092\u958B\u59CB\u3057\u307E\u3059\u3002",
      LEAVEDO: "do \u30D6\u30ED\u30C3\u30AF\u3092\u629C\u3051\u3001\u305D\u306E\u7D50\u679C\u3092\u8FD4\u3057\u307E\u3059\u3002",
      ASLICE: "\u8907\u6570\u306E\u6DFB\u5B57\u3067\u914D\u5217\u306E\u8981\u7D20\u3092\u53D6\u308A\u51FA\u3057\u307E\u3059\u3002",
      HSLICE: "\u8907\u6570\u306E\u30AD\u30FC\u3067\u30CF\u30C3\u30B7\u30E5\u306E\u8981\u7D20\u3092\u53D6\u308A\u51FA\u3057\u307E\u3059\u3002",
      LSLICE: "\u30EA\u30B9\u30C8\u304B\u3089\u6307\u5B9A\u3057\u305F\u4F4D\u7F6E\u306E\u5024\u3092\u53D6\u308A\u51FA\u3057\u307E\u3059\u3002",
      SLICE_SOURCE: "\u30B9\u30E9\u30A4\u30B9\u306E\u5BFE\u8C61\u3068\u306A\u308B\u5024\u3092\u7528\u610F\u3057\u307E\u3059\u3002",
      REPEAT: "\u5DE6\u8FBA\u306E\u6587\u5B57\u5217\u307E\u305F\u306F\u30EA\u30B9\u30C8\u3092\u3001\u6307\u5B9A\u56DE\u6570\u7E70\u308A\u8FD4\u3057\u307E\u3059\u3002",
      RANGE: "\u7BC4\u56F2\u6F14\u7B97\u5B50\u306E\u5165\u53E3\u3067\u3059\u3002\u30B9\u30AB\u30E9\u30FC\u6587\u8108\u3067\u306F\u3001\u524D\u56DE\u306E\u72B6\u614B\u304B\u3089\u958B\u59CB\u6761\u4EF6\u3068\u7D42\u4E86\u6761\u4EF6\u306E\u3069\u3061\u3089\u306B\u9032\u3080\u304B\u3092\u6C7A\u3081\u307E\u3059\u3002",
      FLIP: "\u30B9\u30AB\u30E9\u30FC\u6587\u8108\u306E\u7BC4\u56F2\u6F14\u7B97\u5B50\u3067\u3001\u958B\u59CB\u6761\u4EF6\u3092\u5224\u5B9A\u3057\u307E\u3059\u3002",
      FLOP: "\u30EA\u30B9\u30C8\u6587\u8108\u3067\u306F\u59CB\u70B9\u304B\u3089\u7D42\u70B9\u307E\u3067\u306E\u5024\u3092\u4E26\u3079\u307E\u3059\u3002\u30B9\u30AB\u30E9\u30FC\u6587\u8108\u3067\u306F\u7D42\u4E86\u6761\u4EF6\u3092\u5224\u5B9A\u3057\u307E\u3059\u3002",
      BIT_AND: "\u5DE6\u53F3\u306E\u30D3\u30C3\u30C8\u3054\u3068\u306E\u8AD6\u7406\u7A4D\u3092\u6C42\u3081\u307E\u3059\u3002",
      BIT_OR: "\u5DE6\u53F3\u306E\u30D3\u30C3\u30C8\u3054\u3068\u306E\u8AD6\u7406\u548C\u3092\u6C42\u3081\u307E\u3059\u3002",
      BIT_XOR: "\u5DE6\u53F3\u306E\u30D3\u30C3\u30C8\u3054\u3068\u306E\u6392\u4ED6\u7684\u8AD6\u7406\u548C\u3092\u6C42\u3081\u307E\u3059\u3002",
      COMPLEMENT: "\u5404\u30D3\u30C3\u30C8\u3092\u53CD\u8EE2\u3057\u307E\u3059\u3002",
      LEFT_SHIFT: "\u5DE6\u8FBA\u306E\u30D3\u30C3\u30C8\u3092\u3001\u53F3\u8FBA\u3067\u6307\u5B9A\u3057\u305F\u6570\u3060\u3051\u5DE6\u306B\u79FB\u3057\u307E\u3059\u3002",
      RIGHT_SHIFT: "\u5DE6\u8FBA\u306E\u30D3\u30C3\u30C8\u3092\u3001\u53F3\u8FBA\u3067\u6307\u5B9A\u3057\u305F\u6570\u3060\u3051\u53F3\u306B\u79FB\u3057\u307E\u3059\u3002",
      ORD: "\u6587\u5B57\u5217\u306E\u5148\u982D\u306E\u6587\u5B57\u3092\u6570\u5024\u306B\u5909\u63DB\u3057\u307E\u3059\u3002",
      CHR: "\u6570\u5024\u306B\u5BFE\u5FDC\u3059\u308B\u6587\u5B57\u3092\u8FD4\u3057\u307E\u3059\u3002",
      VEC: "\u6587\u5B57\u5217\u4E2D\u306E\u6307\u5B9A\u4F4D\u7F6E\u3092\u3001\u6307\u5B9A\u3057\u305F\u30D3\u30C3\u30C8\u5E45\u306E\u6574\u6570\u3068\u3057\u3066\u6271\u3044\u307E\u3059\u3002",
      SPRINTF: "\u66F8\u5F0F\u6587\u5B57\u5217\u306B\u5F93\u3063\u3066\u5F15\u6570\u3092\u6587\u5B57\u5217\u306B\u6574\u5F62\u3057\u307E\u3059\u3002",
      PACK: "\u30C6\u30F3\u30D7\u30EC\u30FC\u30C8\u306B\u5F93\u3063\u3066\u5024\u3092\u30D0\u30A4\u30C8\u5217\u306B\u8A70\u3081\u307E\u3059\u3002",
      UNPACK: "\u30C6\u30F3\u30D7\u30EC\u30FC\u30C8\u306B\u5F93\u3063\u3066\u30D0\u30A4\u30C8\u5217\u304B\u3089\u5024\u3092\u53D6\u308A\u51FA\u3057\u307E\u3059\u3002",
      RV2CV: "\u53C2\u7167\u3084\u540D\u524D\u304B\u3089\u30B5\u30D6\u30EB\u30FC\u30C1\u30F3\u3092\u53D6\u5F97\u3057\u307E\u3059\u3002",
      AMP_CALL: "& \u3092\u4F7F\u3046\u5F62\u5F0F\u3067\u30B5\u30D6\u30EB\u30FC\u30C1\u30F3\u3092\u547C\u3073\u51FA\u3057\u307E\u3059\u3002",
      GOTO: "goto &sub \u3067\u547C\u3073\u51FA\u3057\u5148\u306E\u30B5\u30D6\u30EB\u30FC\u30C1\u30F3\u306B\u5236\u5FA1\u3092\u6E21\u3057\u307E\u3059\u3002",
      GLOB_SLOT: "\u578B\u30B0\u30ED\u30D6\u304B\u3089\u6307\u5B9A\u3057\u305F\u7A2E\u985E\u306E\u5024\u3092\u53D6\u308A\u51FA\u3057\u307E\u3059\u3002",
      DEFINED_CV: "\u30B5\u30D6\u30EB\u30FC\u30C1\u30F3\u304C\u5B9A\u7FA9\u3055\u308C\u3066\u3044\u308B\u304B\u8ABF\u3079\u307E\u3059\u3002",
      REGCOMP: "\u30D1\u30BF\u30FC\u30F3\u304B\u3089\u6B63\u898F\u8868\u73FE\u3092\u4F5C\u308A\u307E\u3059\u3002",
      MATCH: "\u5BFE\u8C61\u306E\u6587\u5B57\u5217\u3092\u6B63\u898F\u8868\u73FE\u3068\u7167\u5408\u3057\u307E\u3059\u3002",
      REGEX_VALUE: "\u6B63\u898F\u8868\u73FE\u306E\u5F0F\u304C\u8FD4\u3057\u305F\u5024\u3092\u5F8C\u7D9A\u306EOP\u306B\u6E21\u3057\u307E\u3059\u3002",
      POS: "\u7E70\u308A\u8FD4\u3057\u7167\u5408\u3067\u4F7F\u3046\u3001\u6587\u5B57\u5217\u4E2D\u306E\u4F4D\u7F6E\u3092\u6271\u3044\u307E\u3059\u3002",
      SPLIT: "\u30D1\u30BF\u30FC\u30F3\u306B\u5F93\u3063\u3066\u6587\u5B57\u5217\u3092\u5206\u5272\u3057\u307E\u3059\u3002",
      SUBST: "\u30D1\u30BF\u30FC\u30F3\u306B\u4E00\u81F4\u3057\u305F\u90E8\u5206\u3092\u7F6E\u304D\u63DB\u3048\u307E\u3059\u3002",
      SUBSTCONT: "\u7F6E\u63DB\u5F0F\u306E\u7D50\u679C\u3092\u53D7\u3051\u53D6\u308A\u3001\u7F6E\u63DB\u3092\u7D9A\u3051\u307E\u3059\u3002",
      TRANS: "\u5909\u63DB\u8868\u306B\u5F93\u3063\u3066\u6587\u5B57\u3092\u7F6E\u304D\u63DB\u3048\u3001\u5BFE\u8C61\u306B\u306A\u3063\u305F\u6587\u5B57\u6570\u3092\u8FD4\u3057\u307E\u3059\u3002",
      ENTEREVAL: "\u6587\u5B57\u5217\u3092Perl\u306E\u30BD\u30FC\u30B9\u3068\u3057\u3066\u89E3\u6790\u3057\u3001\u5B9F\u884C\u3057\u307E\u3059\u3002",
      RAND: "\u6307\u5B9A\u3055\u308C\u305F\u4E0A\u9650\u3088\u308A\u5C0F\u3055\u3044\u4E71\u6570\u3092\u8FD4\u3057\u307E\u3059\u3002",
      SRAND: "\u4E71\u6570\u751F\u6210\u5668\u306E\u7A2E\u3092\u8A2D\u5B9A\u3057\u307E\u3059\u3002",
      OPEN: "\u30D5\u30A1\u30A4\u30EB\u540D\u3068\u30E2\u30FC\u30C9\u3092\u4F7F\u3063\u3066\u30D5\u30A1\u30A4\u30EB\u30CF\u30F3\u30C9\u30EB\u3092\u958B\u304D\u307E\u3059\u3002",
      CLOSE: "\u30D5\u30A1\u30A4\u30EB\u30CF\u30F3\u30C9\u30EB\u3092\u9589\u3058\u307E\u3059\u3002",
      READ: "\u30D5\u30A1\u30A4\u30EB\u304B\u3089\u8AAD\u307F\u53D6\u3063\u305F\u30C7\u30FC\u30BF\u3092\u5909\u6570\u306B\u683C\u7D0D\u3057\u307E\u3059\u3002",
      SEEK: "\u30D5\u30A1\u30A4\u30EB\u306E\u8AAD\u307F\u66F8\u304D\u4F4D\u7F6E\u3092\u79FB\u52D5\u3057\u307E\u3059\u3002",
      TELL: "\u30D5\u30A1\u30A4\u30EB\u306E\u73FE\u5728\u4F4D\u7F6E\u3092\u8FD4\u3057\u307E\u3059\u3002",
      EOF: "\u30D5\u30A1\u30A4\u30EB\u306E\u7D42\u7AEF\u306B\u9054\u3057\u305F\u304B\u8ABF\u3079\u307E\u3059\u3002",
      BINMODE: "\u30D5\u30A1\u30A4\u30EB\u30CF\u30F3\u30C9\u30EB\u306E\u5165\u51FA\u529B\u30EC\u30A4\u30E4\u30FC\u3092\u8A2D\u5B9A\u3057\u307E\u3059\u3002",
      PRINT_FILE: "\u6307\u5B9A\u3057\u305F\u30D5\u30A1\u30A4\u30EB\u30CF\u30F3\u30C9\u30EB\u306B\u5F15\u6570\u3092\u9806\u306B\u66F8\u304D\u307E\u3059\u3002",
      READLINE: "\u30D5\u30A1\u30A4\u30EB\u30CF\u30F3\u30C9\u30EB\u304B\u3089\u30EC\u30B3\u30FC\u30C9\u3092\u8AAD\u307F\u53D6\u308A\u307E\u3059\u3002",
      SELECT_IO: "\u65E2\u5B9A\u306E\u51FA\u529B\u5148\u3092\u8ABF\u3079\u308B\u304B\u3001\u5207\u308A\u66FF\u3048\u307E\u3059\u3002",
      FILENO: "\u30D5\u30A1\u30A4\u30EB\u30CF\u30F3\u30C9\u30EB\u306E\u756A\u53F7\u3092\u8FD4\u3057\u307E\u3059\u3002",
      FILETEST: "\u30D5\u30A1\u30A4\u30EB\u306E\u5B58\u5728\u3084\u5C5E\u6027\u3092\u8ABF\u3079\u307E\u3059\u3002",
      LABEL: "\u6587\u306B\u3064\u3044\u305F\u30E9\u30D9\u30EB\u306E\u4F4D\u7F6E\u3092\u793A\u3057\u307E\u3059\u3002",
      GOTO_LABEL: "\u30E9\u30D9\u30EB\u3078\u306E goto \u3092\u8868\u3057\u307E\u3059\u3002\u3053\u306E\u5F62\u5F0F\u306F\u5B9F\u884C\u6642\u306B\u672A\u5BFE\u5FDC\u3067\u3059\u3002",
      TIE: "\u5909\u6570\u3078\u306E\u64CD\u4F5C\u3092\u3001\u6307\u5B9A\u3057\u305F\u30AF\u30E9\u30B9\u306E\u30E1\u30BD\u30C3\u30C9\u306B\u7D50\u3073\u4ED8\u3051\u307E\u3059\u3002",
      TIED: "\u5909\u6570\u306B\u7D50\u3073\u4ED8\u3044\u3066\u3044\u308B\u30AA\u30D6\u30B8\u30A7\u30AF\u30C8\u3092\u8FD4\u3057\u307E\u3059\u3002",
      UNTIE: "\u5909\u6570\u3068\u30AA\u30D6\u30B8\u30A7\u30AF\u30C8\u306E\u7D50\u3073\u4ED8\u304D\u3092\u89E3\u9664\u3059\u308B untie \u3092\u8868\u3057\u307E\u3059\u3002\u73FE\u5728\u306E\u5B9F\u884C\u74B0\u5883\u3067\u306F\u672A\u5BFE\u5FDC\u3067\u3059\u3002",
      CHOMP: "\u6587\u5B57\u5217\u306E\u672B\u5C3E\u304B\u3089\u5165\u529B\u30EC\u30B3\u30FC\u30C9\u533A\u5207\u308A\u3092\u53D6\u308A\u9664\u304D\u307E\u3059\u3002",
      UNDEF_CV: "\u30B5\u30D6\u30EB\u30FC\u30C1\u30F3\u306E\u5B9A\u7FA9\u3092\u53D6\u308A\u9664\u304D\u307E\u3059\u3002",
      TIME: "\u4EEE\u60F3\u6A5F\u68B0\u306E\u6642\u8A08\u304B\u3089 Unix \u6642\u523B\u3092\u79D2\u5358\u4F4D\u3067\u53D6\u5F97\u3057\u307E\u3059\u3002",
      SLEEP: "\u6307\u5B9A\u3055\u308C\u305F\u6642\u9593\u3060\u3051\u5B9F\u884C\u3092\u5F85\u3061\u307E\u3059\u3002",
      UC: "\u6587\u5B57\u5217\u3092\u5927\u6587\u5B57\u306B\u5909\u63DB\u3057\u307E\u3059\u3002",
      REVERSE: "\u6587\u8108\u306B\u5FDC\u3058\u3066\u30EA\u30B9\u30C8\u306E\u9806\u5E8F\u307E\u305F\u306F\u6587\u5B57\u5217\u3092\u53CD\u8EE2\u3057\u307E\u3059\u3002",
      EXIT: "\u7D42\u4E86\u30B9\u30C6\u30FC\u30BF\u30B9\u3092\u8A2D\u5B9A\u3057\u3001\u30D7\u30ED\u30B0\u30E9\u30E0\u306E\u7D42\u4E86\u51E6\u7406\u306B\u79FB\u308A\u307E\u3059\u3002",
      ALARM: "\u30BF\u30A4\u30DE\u30FC\u3092\u8A2D\u5B9A\u3059\u308B alarm \u3092\u8868\u3057\u307E\u3059\u3002\u73FE\u5728\u306E\u5B9F\u884C\u74B0\u5883\u3067\u306F\u672A\u5BFE\u5FDC\u3067\u3059\u3002",
      LC: "\u6587\u5B57\u5217\u3092\u5C0F\u6587\u5B57\u306B\u5909\u63DB\u3057\u307E\u3059\u3002",
      CHOP: "\u6587\u5B57\u5217\u306E\u6700\u5F8C\u306E\u6587\u5B57\u3092\u53D6\u308A\u9664\u304D\u3001\u305D\u306E\u6587\u5B57\u3092\u8FD4\u3057\u307E\u3059\u3002",
      XOR: "\u5DE6\u53F3\u306E\u5024\u306E\u3046\u3061\u7247\u65B9\u3060\u3051\u304C\u771F\u306A\u3089\u771F\u3092\u8FD4\u3057\u307E\u3059\u3002",
      WAIT: "\u5B50\u30D7\u30ED\u30BB\u30B9\u3092\u5F85\u3064 wait \u3092\u8868\u3057\u307E\u3059\u3002\u73FE\u5728\u306E\u5B9F\u884C\u74B0\u5883\u3067\u306F\u672A\u5BFE\u5FDC\u3067\u3059\u3002",
      QUOTEMETA: "\u6587\u5B57\u5217\u3092\u6B63\u898F\u8868\u73FE\u306B\u57CB\u3081\u8FBC\u3081\u308B\u3088\u3046\u3001\u8A18\u53F7\u306A\u3069\u3092\u30A8\u30B9\u30B1\u30FC\u30D7\u3057\u307E\u3059\u3002",
      UCFIRST: "\u5148\u982D\u306E\u6587\u5B57\u3092\u5927\u6587\u5B57\u306B\u5909\u63DB\u3057\u307E\u3059\u3002"
    };
    comparisons = {
      EQ: "\u7B49\u3057\u3044",
      NE: "\u7570\u306A\u308B",
      LT: "\u5DE6\u8FBA\u304C\u5C0F\u3055\u3044",
      LE: "\u5DE6\u8FBA\u304C\u53F3\u8FBA\u4EE5\u4E0B",
      GT: "\u5DE6\u8FBA\u304C\u5927\u304D\u3044",
      GE: "\u5DE6\u8FBA\u304C\u53F3\u8FBA\u4EE5\u4E0A"
    };
  }
});

// web/op-name.mjs
var opNames, opName;
var init_op_name = __esm({
  "web/op-name.mjs"() {
    opNames = ["?", "CONST", "PRINT", "PADSV", "GVSV", "DECLARE", "SASSIGN", "ADD", "SUBTRACT", "MULTIPLY", "DIVIDE", "POSITIVE", "NEGATE", "INC", "DEC", "ENTER", "LEAVE", "EQ", "NE", "LT", "LE", "GT", "GE", "COND_EXPR", "NULL", "WARN", "DIE", "CONCAT", "INTERPOLATE", "DISCARD", "ENTERSUB", "RETURN", "LEAVESUB", "ANONCODE", "CALLREF", "AND", "OR", "DOR", "NOT", "DEFINED", "NCMP", "SEQ", "SNE", "SLT", "SLE", "SGT", "SGE", "SCMP", "SELECT", "JOIN", "AV", "AELEM", "ALAST", "MARK", "LIST", "AVREF", "LVALUE", "STORE", "LASSIGN", "FREEZE", "APUSH", "APOP", "DUP", "SCALAR", "WANTARRAY", "LOOP_ENTER", "ITER", "LOOP_EXIT", "LOOP_CONTROL", "HV", "HELEM", "HVREF", "KEYS", "VALUES", "EXISTS", "DELETE", "RV2SV", "RV2AV", "RV2HV", "REFGEN", "ANONAV", "ANONHV", "REF", "AELEM_REF", "HELEM_REF", "CODEREF", "EXISTS_REF", "DELETE_REF", "LENGTH", "INDEX", "SUBSTR", "STRING_JOIN", "LIST_ENTER", "LIST_STEP", "LIST_CAPTURE", "DRAFT_IV", "GLOB", "BLESS", "METHOD", "CALLER", "REQUIRE", "ENTERTRY", "LEAVETRY", "PHASE", "DO_CAPTURE", "ENTERDO", "LEAVEDO", "ASLICE", "HSLICE", "LSLICE", "SLICE_SOURCE", "REPEAT", "RANGE", "FLIP", "FLOP", "BIT_AND", "BIT_OR", "BIT_XOR", "COMPLEMENT", "LEFT_SHIFT", "RIGHT_SHIFT", "ORD", "CHR", "VEC", "SPRINTF", "PACK", "UNPACK", "RV2CV", "AMP_CALL", "GOTO", "GLOB_SLOT", "DEFINED_CV", "REGCOMP", "MATCH", "REGEX_VALUE", "POS", "SPLIT", "SUBST", "SUBSTCONT", "TRANS", "ENTEREVAL", "RAND", "SRAND", "OPEN", "CLOSE", "READ", "SEEK", "TELL", "EOF", "BINMODE", "PRINT_FILE", "READLINE", "SELECT_IO", "FILENO", "FILETEST", "LABEL", "GOTO_LABEL", "TIE", "TIED", "UNTIE", "CHOMP", "UNDEF_CV", "TIME", "SLEEP", "UC", "REVERSE", "EXIT", "ALARM", "LC", "CHOP", "XOR", "WAIT", "QUOTEMETA", "UCFIRST"];
    opName = (op) => op?.kind === 89 && op.flags & 1 ? "RINDEX" : opNames[op?.kind] ?? "?";
  }
});

// web/stage.html
var stage_default;
var init_stage = __esm({
  "web/stage.html"() {
    stage_default = '<main>\n    <header class="mast">\n      <div class="identity"><span class="chip" aria-hidden="true">Z80</span><span>Yet Another Perl Computer</span></div>\n      <div class="event">YAPC::Tokyo 2026</div>\n    </header>\n    <section class="titlebar" aria-label="\u30C7\u30E2\u306E\u9078\u629E">\n      <h1>Perl on <em>Z80</em></h1>\n      <label>\u30B5\u30F3\u30D7\u30EB <select id="sample">\n        <option value="print">print \u3067\u6328\u62F6\u3059\u308B</option>\n        <option value="add">\u5909\u6570\u3068\u8DB3\u3057\u7B97</option>\n        <option value="begin">BEGIN \u3068\u672C\u6587\u306E\u5B9F\u884C\u9806</option>\n        <option value="die">die \u3067\u7D42\u308F\u308B</option>\n      </select></label>\n    </section>\n    <div class="desk">\n      <div class="io">\n      <section class="source pane">\n        <header><h2>Perl \u30BD\u30FC\u30B9</h2><span>stage.pl</span></header>\n        <textarea id="source" aria-label="Perl \u30BD\u30FC\u30B9" spellcheck="false" autocapitalize="off" autocomplete="off" wrap="off"></textarea>\n      </section>\n      <section class="output pane">\n        <header><h2>Z80 \u304B\u3089\u306E\u51FA\u529B</h2><span id="exit"></span></header>\n        <div class="streams">\n          <p id="empty">\u51FA\u529B\u5F85\u3061</p>\n          <div id="out-stream" hidden><h3>stdout</h3><pre id="stdout"></pre></div>\n          <div id="err-stream" hidden><h3>stderr</h3><pre id="stderr"></pre></div>\n        </div>\n      </section>\n      </div>\n      <section class="guide pane" aria-labelledby="guide-title">\n        <header><h2 id="guide-title">OP \u30C4\u30EA\u30FC</h2><span id="tree-origin"></span></header>\n        <p id="tree-empty">\u89E3\u6790\u3059\u308B\u3068\u3001\u3053\u3053\u306B Z80 \u304C\u751F\u6210\u3057\u305F OP \u304C\u4E26\u3073\u307E\u3059\u3002</p>\n        <div class="guide-body" id="guide-body" hidden>\n          <nav id="op-list" aria-label="\u89E3\u8AAC\u3059\u308B OP \u3092\u9078\u3076"></nav>\n          <article class="op-reading" aria-label="\u9078\u629E\u3057\u305F OP \u306E\u89E3\u8AAC">\n            <span id="op-location"></span>\n            <h3 id="op-name"></h3>\n            <p id="op-explanation"></p>\n            <div id="op-values"></div>\n          </article>\n        </div>\n      </section>\n    </div>\n    <section class="machine" aria-label="Z80\u306E\u89B3\u6E2C">\n      <div class="observation"><h2 id="status" role="status">\u6E96\u5099\u4E2D</h2><div id="live-op"></div><div id="ops">\u89E3\u6790\u5F8C\u306B OP \u306E\u5B9F\u884C\u9806\u3092\u8868\u793A</div></div>\n      <div class="metrics"><div><span>PC</span><strong id="pc">\u2014</strong></div><div><span>T-state</span><strong id="cycles">0</strong></div></div>\n    </section>\n    <p id="error" role="alert" hidden></p>\n    <footer>\n      <div class="actions">\n        <button id="advance" class="primary" disabled>\u89E3\u6790\u307E\u3067\u9032\u3080 <kbd>\u2192</kbd></button>\n        <button id="step" disabled>\u6B21\u306E OP <kbd>N</kbd></button>\n        <button id="reset" disabled>\u6700\u521D\u306B\u623B\u3059</button>\n      </div>\n      <nav><a href="?deck">\u767A\u8868\u30B9\u30E9\u30A4\u30C9</a> \xB7 <a href="./">\u958B\u767A\u7528\u30B3\u30F3\u30BD\u30FC\u30EB \u2197</a></nav>\n    </footer>\n  </main>\n';
  }
});

// web/stage.css
var stage_default2;
var init_stage2 = __esm({
  "web/stage.css"() {
    stage_default2 = ':root, :host {\n  color-scheme: light;\n  font-family: "Inter", -apple-system, BlinkMacSystemFont, "Hiragino Sans", sans-serif;\n  background: #f5f4ed;\n  color: #172a27;\n  --rule: #b6c0b4;\n  --mono: "IBM Plex Mono", Menlo, Consolas, monospace;\n}\n* { box-sizing: border-box; }\nbody { margin: 0; }\nmain { width: min(100%, 1680px); padding: clamp(18px, 2.5vw, 42px) 4vw; margin: auto; }\n.mast, .identity, .titlebar, .pane header, footer, .actions, .metrics, .machine { display: flex; align-items: center; }\n.mast, .titlebar, .pane header, .machine, footer { justify-content: space-between; gap: 16px; }\n.mast { border-bottom: 1px solid var(--rule); padding-bottom: 14px; font-weight: 650; }\n.identity { gap: 12px; }\n.chip { font: bold 16px var(--mono); padding: 6px 9px; color: #dcfc96; background: #18372e; border-radius: 4px; }\n.event, .pane header span, .metrics, h3, kbd { font-family: var(--mono); }\n.event { font-size: 15px; }\n.titlebar { padding: clamp(18px, 3.6vh, 40px) 0; }\nh1 { font-size: clamp(42px, 5.2vw, 88px); letter-spacing: -.06em; line-height: 1; margin: 0; }\nh1 em { font-weight: 500; font-family: "Baskervville", Georgia, serif; color: #265d4a; }\n.titlebar label { display: flex; align-items: center; gap: 12px; font-size: 15px; }\nbutton, select { font: inherit; color: inherit; }\nselect, button { background: #fbfcf6; border: 1px solid #94a69a; border-radius: 6px; padding: 10px 15px; }\n.desk { display: grid; grid-template-columns: 1fr 1fr; gap: 14px; }\n.pane { min-width: 0; border-radius: 10px; overflow: hidden; display: flex; flex-direction: column; }\n.pane header { padding: 15px 22px; border-bottom: 1px solid var(--rule); }\n.pane h2 { margin: 0; font-size: clamp(19px, 1.8vw, 29px); }\n.source { border: 1px solid var(--rule); background: #fffef9; }\ntextarea, pre, #ops { font-family: var(--mono); }\ntextarea, .streams { height: clamp(150px, 27vh, 340px); padding: 18px 22px; overflow: auto; }\ntextarea { display: block; resize: none; border: 0; border-radius: 0; width: 100%; color: #18392e; background: transparent; font-size: clamp(22px, 2.5vw, 44px); line-height: 1.5; }\n.output { background: #172f29; color: #f7f9f0; }\n.output header { border-color: #51685d; }\n.output header span { color: #cff695; }\npre { margin: 3px 0 8px; font-size: clamp(26px, 3vw, 50px); line-height: 1.23; white-space: pre-wrap; overflow-wrap: anywhere; }\nh3 { font-size: 16px; color: #c6f29e; margin: 0; }\n#err-stream h3 { color: #ffc895; }\n#empty { margin: 2px 0; font-size: 24px; color: #b0c0b3; }\n.machine { margin: 14px 0 20px; padding: 14px 22px; border-block: 1px solid var(--rule); min-height: 90px; }\n.observation { min-width: 0; }\n.observation h2 { font-size: clamp(20px, 2vw, 32px); margin: 0 0 5px; }\n#ops { font-size: clamp(16px, 1.6vw, 28px); color: #365d4d; overflow-wrap: anywhere; }\n.metrics { gap: 24px; flex-shrink: 0; }\n.metrics span { display: block; font-size: 14px; }\n.metrics strong { font-size: clamp(20px, 2vw, 34px); font-variant-numeric: tabular-nums; }\n.actions { gap: 9px; }\nbutton { cursor: pointer; font-size: 16px; font-weight: 650; }\n.primary { background: #254e3f; border-color: #254e3f; color: white; }\nbutton:disabled { opacity: .48; cursor: default; }\nkbd { font-size: .85em; padding-left: 8px; }\na { color: #315849; }\n:focus-visible { outline: 3px solid #558fbd; outline-offset: 2px; }\ntextarea:focus-visible { outline-offset: -3px; }\n#error { color: #862914; }\n@media (max-width: 720px) {\n  .desk { grid-template-columns: 1fr; }\n  .machine, footer, .titlebar { align-items: flex-start; flex-wrap: wrap; }\n  .actions { flex-wrap: wrap; }\n  .event { font-size: 12px; }\n  .identity { font-size: 14px; }\n  textarea, .streams { height: 145px; }\n}\n\n/* Keep the tree and its reading in view while stepping through the same source. */\n.titlebar { padding-block: clamp(10px, 2vh, 24px); }\nh1 { font-size: clamp(34px, 3.6vw, 62px); }\n.desk { grid-template-columns: minmax(0, .88fr) minmax(0, 1.42fr); }\n.io { min-width: 0; display: grid; grid-template-rows: 1fr 1fr; gap: 10px; }\n.desk { height: clamp(345px, 54vh, 600px); }\n.pane header { padding: 10px 16px; }\n.io .pane { min-height: 0; }\ntextarea, .streams { flex: 1; min-height: 0; height: auto; padding: 10px 16px; }\ntextarea { font-size: clamp(21px, 1.9vw, 34px); }\npre { font-size: clamp(24px, 2.3vw, 40px); }\n.guide { background: #fffef9; border: 1px solid var(--rule); }\n#tree-empty { margin: 24px; color: #426352; font-size: 21px; }\n.guide-body { display: grid; grid-template-columns: minmax(135px, 36%) minmax(0, 1fr); flex: 1; min-height: 0; }\n.guide-body[hidden] { display: none; }\n#op-list { overflow: auto; padding: 8px; border-right: 1px solid var(--rule); background: #f0f2e9; }\n#op-list button { display: block; width: 100%; text-align: left; font: 600 clamp(16px, 1.4vw, 24px) var(--mono); border: 0; background: transparent; color: #294638; padding: 8px; padding-left: calc(7px + var(--depth) * 10px); overflow-wrap: anywhere; }\n#op-list button::before { content: attr(data-label); margin-right: 7px; font-size: .73em; font-weight: 400; }\n#op-list button[aria-pressed="true"] { background: #254e3f; color: #fff; }\n#op-list button[aria-current="step"] { box-shadow: inset 4px 0 #8aa42c; }\n.op-reading { overflow: auto; padding: 12px clamp(12px, 1.5vw, 24px); }\n#op-location { color: #52695b; font-size: 15px; }\n#op-name { color: #204c3e; font-size: clamp(26px, 2.7vw, 48px); overflow-wrap: anywhere; margin: 4px 0; }\n#op-explanation { font-size: clamp(21px, 1.85vw, 34px); line-height: 1.45; margin: 5px 0 12px; }\n#op-values { border-top: 1px solid var(--rule); font-size: clamp(19px, 1.55vw, 26px); padding-top: 8px; }\n#op-values:empty { display: none; }\n#op-values p { margin: 0 0 4px; overflow-wrap: anywhere; }\n#op-values strong { font-family: var(--mono); }\n#op-values h4 { font-size: .86em; margin: 0 0 5px; color: #426352; }\n.machine { min-height: 65px; margin: 12px 0; padding: 7px 14px; }\n@media (max-width: 850px) {\n  .desk { height: auto; grid-template-columns: 1fr; }\n  .io { grid-template-columns: 1fr 1fr; grid-template-rows: 170px; }\n  .guide { height: 320px; }\n}\n@media (max-width: 520px) {\n  .io { grid-template-columns: minmax(0, 1fr); grid-template-rows: 140px 130px; }\n  .guide-body { grid-template-columns: minmax(105px, 35%) minmax(0, 1fr); }\n}\n\n#live-op { font: 650 clamp(16px, 1.45vw, 26px) var(--mono); color:#1c5134; }\n';
  }
});

// web/stage.mjs
var stage_exports = {};
__export(stage_exports, {
  mountStage: () => mountStage
});
function mountStage(root, { sample, onReturn } = {}) {
  const sheet = new CSSStyleSheet();
  sheet.replaceSync(stage_default2);
  root.adoptedStyleSheets = [sheet];
  const host = root === document ? document.body : root;
  host.innerHTML = stage_default;
  const phases2 = ["\u5165\u529B\u3092\u6E96\u5099\u4E2D", "Perl \u3092\u89E3\u6790\u4E2D", "\u89E3\u6790\u5B8C\u4E86", "OP \u3092\u5B9F\u884C\u4E2D", "\u672C\u6587\u306E\u5B9F\u884C\u5B8C\u4E86"];
  const endings = { normal: "\u5B9F\u884C\u7D42\u4E86", abnormal: "\u7570\u5E38\u7D42\u4E86", "machine-fault": "\u6A5F\u68B0\u30A8\u30E9\u30FC", fault: "\u6A5F\u68B0\u30A8\u30E9\u30FC", timeout: "\u5B9F\u884C\u4E0A\u9650\u306B\u5230\u9054", stopped: "\u505C\u6B62" };
  const element2 = (id) => root.getElementById(id);
  const worker2 = new Worker(new URL("./worker.js", import.meta.url), { type: "module" });
  const source = element2("source");
  const advance = element2("advance");
  const step = element2("step");
  const reset = element2("reset");
  let ready2 = false;
  let result2 = null;
  let job2 = 0;
  let pending = false;
  let compiledOrder = [];
  let compiledTree = null;
  let shownTree = null;
  let selectedOp2 = null;
  let inspectionTicket = 0;
  const opList = element2("op-list");
  const opValues = element2("op-values");
  function displayValues(detail) {
    opValues.replaceChildren();
    if (!detail) {
      opValues.textContent = "\u3053\u306E\u6642\u70B9\u306E\u5024\u306F\u8AAD\u307F\u53D6\u308C\u307E\u305B\u3093\u3002";
      return;
    }
    function row(label, value) {
      const p = document.createElement("p");
      const strong = document.createElement("strong");
      strong.textContent = value;
      p.append(label ? label + "\u3000" : "", strong);
      opValues.append(p);
    }
    for (const [label, value] of detail.fields) row(label, value);
    if (detail.inputs.length || detail.expressions.length) {
      const title = document.createElement("h4");
      title.textContent = detail.inputs.length ? "\u5B9F\u884C\u76F4\u524D\u306E\u5024" : "\u3053\u306E OP \u306B\u542B\u307E\u308C\u308B\u5F0F";
      opValues.append(title);
      if (detail.inputs.length) {
        for (const [label, value] of detail.inputs) row(label, value);
      } else {
        for (const expression of detail.expressions) row("", expression);
      }
    }
  }
  function selectOp(op, follow = false) {
    selectedOp2 = op;
    renderOrder();
    for (const button of opList.children) {
      const selected2 = Number(button.dataset.id) === op.id;
      button.setAttribute("aria-pressed", String(selected2));
      if (selected2 && follow) {
        const top = button.getBoundingClientRect().top - opList.getBoundingClientRect().top;
        if (top < 0) opList.scrollTop += top;
        else if (top + button.offsetHeight > opList.clientHeight)
          opList.scrollTop += top + button.offsetHeight - opList.clientHeight;
      }
    }
    const name = opName(op);
    element2("op-name").textContent = name;
    element2("op-location").textContent = "#" + op.id + (op.line ? " \xB7 " + op.line + " \u884C\u76EE" : "");
    element2("op-explanation").textContent = explainOp(name, op.flags);
    element2("op-name").parentElement.scrollTop = 0;
    opValues.replaceChildren();
    const ticket = ++inspectionTicket;
    if (shownTree === result2 && result2.status === "paused" && !pending) {
      worker2.postMessage({ type: "inspect-op", job: job2, ticket, op, tstates: result2.tstates });
    }
  }
  function showTree(snapshot, preferred, origin) {
    const scrollTop = shownTree?.selectedUnit?.id === snapshot?.selectedUnit?.id ? opList.scrollTop : 0;
    shownTree = snapshot;
    selectedOp2 = null;
    inspectionTicket++;
    opList.replaceChildren();
    opValues.replaceChildren();
    const hasOps = !!snapshot?.ops.length;
    element2("guide-body").hidden = !hasOps;
    element2("tree-empty").hidden = hasOps;
    element2("tree-origin").textContent = hasOps ? origin : "";
    if (!hasOps) return;
    const active = snapshot === result2 && result2.pauseReason === "op" ? result2.activeOp : null;
    for (const { o, depth } of opTreeRows(snapshot.ops, snapshot.selectedUnit?.root)) {
      const button = document.createElement("button");
      button.dataset.id = o.id;
      button.dataset.label = "#" + o.id;
      button.style.setProperty("--depth", Math.min(depth, 5));
      button.textContent = opName(o);
      button.setAttribute("aria-label", opName(o) + " #" + o.id);
      if (o.id === active?.id && o.unit === active.unit) button.setAttribute("aria-current", "step");
      button.addEventListener("click", () => selectOp(o));
      opList.append(button);
    }
    opList.scrollTop = scrollTop;
    const chosen = snapshot.ops.find((o) => o.id === preferred?.id && o.unit === preferred.unit) ?? snapshot.ops.find((o) => o.id === snapshot.selectedUnit?.entry) ?? snapshot.ops[0];
    selectOp(chosen, true);
  }
  function executionOrder(observation) {
    const ops = new Map(observation.ops.map((op) => [op.id, op]));
    const seen = /* @__PURE__ */ new Set();
    const order = [];
    let id = observation.selectedUnit?.entry;
    while (ops.has(id) && !seen.has(id)) {
      seen.add(id);
      const op = ops.get(id);
      order.push(op);
      id = op.next;
    }
    return order;
  }
  function renderOrder() {
    const host2 = element2("ops");
    if (!compiledOrder.length) {
      host2.textContent = "\u89E3\u6790\u5F8C\u306B OP \u306E\u5B9F\u884C\u9806\u3092\u8868\u793A";
      return;
    }
    const index = compiledOrder.findIndex((op) => op.unit === selectedOp2?.unit && op.id === selectedOp2.id);
    const start = Math.max(0, Math.min(index - 2, compiledOrder.length - 5));
    const visible = compiledOrder.slice(start, start + 5);
    host2.replaceChildren("\u89E3\u6790\u6642\u306E OP\u3000" + (start ? "\u2026 \u2192 " : ""));
    for (const [i, op] of visible.entries()) {
      if (i) host2.append(" \u2192 ");
      if (i + start === index) {
        const emphasis = document.createElement("strong");
        emphasis.textContent = opName(op);
        host2.append(emphasis);
      } else {
        host2.append(opName(op));
      }
    }
    if (visible.at(-1).next) host2.append(" \u2192 \u2026");
  }
  function render2() {
    const running = pending || result2?.status === "running";
    const paused = result2?.status === "paused";
    const done = result2 && !running && !paused;
    const name = opName(result2?.activeOp);
    const label = paused && result2.pauseReason === "op" ? name + " \u3092\u958B\u59CB" : endings[result2?.status] ?? phases2[result2?.phase] ?? (ready2 ? "\u89E3\u6790\u5F85\u3061" : "\u6E96\u5099\u4E2D");
    element2("status").textContent = pending ? result2 ? "\u5B9F\u884C\u3092\u518D\u958B\u4E2D" : "Z80 \u3092\u8D77\u52D5\u4E2D" : label;
    const op = result2?.phase === 1 || result2?.phase === 2 ? result2.latestCompiledOp : result2?.activeOp;
    const vm = op ? (result2.phase <= 2 ? "\u751F\u6210 OP " : "\u5B9F\u884C OP ") + opName(op) + " #" + op.id + (op.line ? " \xB7 " + op.line + " \u884C\u76EE" : "") : "";
    const cpu = result2?.registers;
    const word = (n) => n.toString(16).toUpperCase().padStart(4, "0");
    element2("live-op").textContent = cpu ? [vm, "SP " + word(cpu.sp), "HL " + word(cpu.h << 8 | cpu.l)].filter(Boolean).join(" \uFF0F ") : "";
    renderOrder();
    element2("cycles").textContent = (result2?.tstates ?? 0).toLocaleString("ja-JP");
    element2("pc").textContent = result2 ? "0x" + result2.registers.pc.toString(16).toUpperCase().padStart(4, "0") : "\u2014";
    element2("exit").textContent = result2?.exitCode == null ? "" : "\u7D42\u4E86\u901A\u77E5 " + result2.exitCode;
    element2("stdout").textContent = result2?.stdout ?? "";
    element2("stderr").textContent = result2?.stderr ?? "";
    element2("out-stream").hidden = !result2?.stdout;
    element2("err-stream").hidden = !result2?.stderr;
    element2("empty").hidden = !!(result2?.stdout || result2?.stderr);
    element2("sample").disabled = running || paused;
    source.readOnly = running || paused;
    advance.firstChild.textContent = paused ? "\u6700\u5F8C\u307E\u3067\u5B9F\u884C " : done ? "\u3082\u3046\u4E00\u5EA6\u89E3\u6790 " : "\u89E3\u6790\u307E\u3067\u9032\u3080 ";
    advance.disabled = !ready2 || running;
    step.disabled = !ready2 || !paused || pending;
    reset.disabled = !ready2 || !result2 && !pending;
  }
  function clearRun() {
    if (pending || result2?.status === "running" || result2?.status === "paused") {
      worker2.postMessage({ type: "stop", job: job2 });
    }
    job2++;
    result2 = null;
    compiledOrder = [];
    compiledTree = null;
    showTree(null);
    pending = false;
    element2("error").hidden = true;
    render2();
  }
  function execute2(mode) {
    const resume = result2?.status === "paused";
    if (!resume) clearRun();
    pending = true;
    inspectionTicket++;
    opValues.replaceChildren();
    render2();
    if (resume) {
      worker2.postMessage({ type: "resume", job: job2, mode });
    } else {
      const bytes = new TextEncoder().encode(source.value);
      worker2.postMessage({
        type: "new",
        job: job2,
        mode: "compile",
        sources: [{ name: "stage.pl", kind: "run", bytes }],
        ramPages: 256,
        maxTstates: 1e9
      });
    }
  }
  function showError2(message) {
    clearRun();
    element2("error").textContent = message;
    element2("error").hidden = false;
    element2("status").textContent = "\u5B9F\u884C\u30A8\u30E9\u30FC";
  }
  worker2.onmessage = ({ data }) => {
    if (data.type === "ready") {
      ready2 = true;
      render2();
    } else if (data.job === job2 && data.type === "snapshot") {
      pending = false;
      result2 = data.result;
      if (result2.status === "paused") {
        if (result2.pauseReason === "compile") {
          compiledTree = result2;
          compiledOrder = executionOrder(result2);
        }
        showTree(result2, result2.activeOp, result2.pauseReason === "op" ? "OP \u958B\u59CB\u6642" : "\u89E3\u6790\u5B8C\u4E86\u6642");
      } else if (result2.status !== "running") {
        showTree(compiledTree, selectedOp2, "\u89E3\u6790\u5B8C\u4E86\u6642\u306E\u8A18\u9332");
      }
      render2();
    } else if (data.job === job2 && data.type === "op-detail" && data.ticket === inspectionTicket) {
      displayValues(data.detail);
    } else if (data.job === job2 && data.type === "error") {
      showError2(data.message);
    }
  };
  worker2.onerror = (event) => {
    ready2 = false;
    showError2(event.message);
  };
  advance.addEventListener("click", () => execute2("run"));
  step.addEventListener("click", () => execute2("op"));
  reset.addEventListener("click", clearRun);
  element2("sample").addEventListener("change", (event) => {
    clearRun();
    source.value = samples[event.target.value];
  });
  source.addEventListener("input", () => {
    if (result2) clearRun();
  });
  const onKey = (event) => {
    if (event.repeat || event.isComposing || event.metaKey || event.altKey || event.ctrlKey || event.shiftKey || event.target.matches("textarea, select, input")) return;
    const button = event.key === "ArrowRight" ? advance : event.key.toLowerCase() === "n" ? step : null;
    if (button && !button.disabled) {
      event.preventDefault();
      button.click();
    }
  };
  root.addEventListener("keydown", onKey);
  if (Object.hasOwn(samples, sample)) element2("sample").value = sample;
  source.value = samples[element2("sample").value];
  if (onReturn) {
    const close = document.createElement("button");
    close.textContent = "\u30B9\u30E9\u30A4\u30C9\u306B\u623B\u308B";
    close.addEventListener("click", onReturn);
    root.querySelector("footer nav").replaceChildren(close);
  }
  worker2.postMessage({ type: "init" });
  render2();
  return () => {
    root.removeEventListener("keydown", onKey);
    worker2.terminate();
  };
}
var samples;
var init_stage3 = __esm({
  "web/stage.mjs"() {
    init_op_tree();
    init_op_guide();
    init_op_name();
    init_stage();
    init_stage2();
    samples = {
      print: 'print "hello, YAPC!\\n";',
      add: "my $n = 2;\nprint $n + 3;",
      begin: 'print "RUN\\n";\nBEGIN { print "BEGIN\\n" }',
      die: "die 'hello'"
    };
  }
});

// web/op-tooltip.mjs
function element(tag, text2, cls) {
  const node = document.createElement(tag);
  node.textContent = text2;
  if (cls) node.className = cls;
  return node;
}
function attachOpTooltip(host, state, request) {
  const tip = element("aside", "", "op-tooltip");
  tip.id = "op-tooltip";
  tip.setAttribute("role", "tooltip");
  tip.hidden = true;
  document.body.append(tip);
  let anchor = null, key = null, ticket = 0, closeTimer, frame, content;
  function hide() {
    clearTimeout(closeTimer);
    anchor?.removeAttribute("aria-describedby");
    anchor = null;
    key = null;
    ticket++;
    tip.hidden = true;
  }
  function position() {
    if (!anchor) return;
    const box = anchor.getBoundingClientRect(), list = host.getBoundingClientRect();
    if (!anchor.isConnected || !box.height || box.bottom <= Math.max(0, list.top) || box.top >= Math.min(innerHeight, list.bottom) || box.right <= Math.max(0, list.left) || box.left >= Math.min(innerWidth, list.right)) {
      hide();
      return;
    }
    const gap = 7, w = tip.offsetWidth, h = tip.offsetHeight;
    let left = box.left, top = box.bottom + gap;
    if (top + h > innerHeight - gap) {
      if (box.top - gap >= h) top = box.top - gap - h;
      else if (box.left >= w + 2 * gap) {
        left = box.left - w - gap;
        top = box.top;
      } else if (box.right + w + 2 * gap <= innerWidth) {
        left = box.right + gap;
        top = box.top;
      }
    }
    tip.style.left = Math.max(gap, Math.min(left, innerWidth - w - gap)) + "px";
    tip.style.top = Math.max(gap, Math.min(top, innerHeight - h - gap)) + "px";
  }
  function show(button) {
    clearTimeout(closeTimer);
    const { result: result2, job: job2 } = state();
    const op = result2?.ops.find((o) => o.id === Number(button.dataset.opId) && o.unit === Number(button.dataset.unit));
    if (!op) {
      hide();
      return;
    }
    const paused = result2.status === "paused" && result2.pauseReason === "op" && result2.activeOp?.id === op.id && result2.activeOp.unit === op.unit;
    const newKey = [job2, op.unit, op.id, op.kind, op.flags, op.operand, op.child, op.aux, paused ? result2.tstates : result2.latestCompiledOp ? result2.tstates : "tree"].join("/");
    if (button !== anchor) anchor?.removeAttribute("aria-describedby");
    anchor = button;
    anchor.setAttribute("aria-describedby", tip.id);
    if (key === newKey) {
      position();
      return;
    }
    key = newKey;
    const name = opName(op);
    const head = element("header", "");
    head.append(element("strong", name), element("small", "#" + op.id + (op.line ? " \xB7 " + op.line + " \u884C\u76EE" : "")));
    content = element("div", "");
    tip.replaceChildren(head, element("p", explainOp(name, op.flags)), content);
    tip.hidden = false;
    position();
    request(++ticket, op, paused ? result2.tstates : null);
  }
  function reply(received, detail) {
    if (!anchor || ticket !== received) return;
    content.replaceChildren();
    function rows(title, values) {
      if (!values.length) return;
      if (title) content.append(element("h4", title));
      const dl = element("dl", "");
      for (const [label, value] of values) dl.append(element("dt", label), element("dd", value));
      content.append(dl);
    }
    if (!detail) content.append(element("p", "\u3053\u306E\u6642\u70B9\u306E\u5024\u306F\u8AAD\u307F\u53D6\u308C\u307E\u305B\u3093\u3002"));
    else {
      rows("", detail.fields);
      if (detail.inputs.length) rows("\u5B9F\u884C\u76F4\u524D\u306E\u5024", detail.inputs);
      else if (detail.expressions.length) {
        content.append(element("h4", "\u3053\u306EOP\u306B\u542B\u307E\u308C\u308B\u5F0F"));
        const ul = element("ul", "");
        for (const expr of detail.expressions) ul.append(element("li", expr));
        content.append(ul);
      }
    }
    position();
  }
  const row = (node) => node?.closest?.(".op-node");
  host.addEventListener("pointerover", (e) => {
    const button = row(e.target);
    if (button) show(button);
  });
  host.addEventListener("focusin", (e) => {
    const button = row(e.target);
    if (button) show(button);
  });
  function leave(e) {
    if (tip.contains(e.relatedTarget) || anchor && anchor.contains(e.relatedTarget)) return;
    clearTimeout(closeTimer);
    closeTimer = setTimeout(hide, 150);
  }
  host.addEventListener("pointerout", (e) => {
    if (row(e.target)) leave(e);
  });
  host.addEventListener("focusout", leave);
  tip.addEventListener("pointerenter", () => clearTimeout(closeTimer));
  tip.addEventListener("pointerleave", leave);
  document.addEventListener("keydown", (e) => {
    if (e.key === "Escape" && anchor) hide();
  });
  function sync() {
    if (anchor && host.contains(anchor)) show(anchor);
    else if (anchor) hide();
  }
  function afterScroll() {
    if (!anchor || frame) return;
    frame = requestAnimationFrame(() => {
      frame = 0;
      position();
    });
  }
  window.addEventListener("scroll", afterScroll, true);
  window.addEventListener("resize", afterScroll);
  return { sync, hide, reply };
}
var init_op_tooltip = __esm({
  "web/op-tooltip.mjs"() {
    init_op_name();
    init_op_guide();
  }
});

// web/samples.mjs
function loadSample(name, metadata2, singleFileSamples) {
  let files, storage, stdin;
  if (storageSamples[name]) {
    const [filename, key] = storageSamples[name];
    const example = metadata2[key];
    files = [{ name: filename, text: example.text }];
    storage = example.storage;
    stdin = example.stdin;
  } else if (moduleSamples[name]) {
    files = metadata2[moduleSamples[name]];
  } else {
    files = [{ name: "case.pl", text: singleFileSamples[name] }];
  }
  return {
    sources: files.map(({ name: name2, kind = "run", text: text2 }) => ({ name: name2, kind, bytes: encoder.encode(text2) })),
    storageBytes: decode(storage),
    stdinBytes: decode(stdin),
    minRamPages: name === "configModules" ? 512 : 0,
    minTstates: name === "configModules" ? 5e9 : name === "warnings" ? 2e9 : 0
  };
}
var moduleSamples, storageSamples, encoder, decode;
var init_samples = __esm({
  "web/samples.mjs"() {
    moduleSamples = {
      modules: "moduleExample",
      accessors: "accessorExample",
      strict: "strictExample",
      warnings: "warningsExample",
      unicode: "unicodeExample"
    };
    storageSamples = {
      configModules: ["settings.pl", "configExample"],
      fileModules: ["file-modules.pl", "fileModuleExample"],
      records: ["records.pl", "recordIoExample"],
      files: ["files.pl", "fileIoExample"]
    };
    encoder = new TextEncoder();
    decode = (data) => Uint8Array.from(atob(data ?? ""), (c) => c.charCodeAt(0));
  }
});

// web/source-location.mjs
function editorLine(position, bytes, parsing) {
  if (position.lineDirected) {
    const offset = parsing ? position.position : position.sourceOffset;
    if (!Number.isInteger(offset) || offset < 0 || offset > bytes.length) return null;
    let line = 1;
    for (let i = 0; i < offset; i++) if (bytes[i] === 10) line++;
    return line;
  }
  return Number.isInteger(position.line) && position.line > 0 ? position.line : null;
}
function sourceLocation(result2, sources2) {
  if (!result2) return null;
  const parsing = result2.phase === 1 || result2.phase === 2;
  const position = parsing ? result2.compiler : result2.activeOp;
  if (!position) return null;
  const generated = result2.generatedSource;
  if (generated?.unit === position.unit) return {
    sourceIndex: null,
    unit: position.unit,
    name: generated.name,
    generated,
    line: editorLine(position, new TextEncoder().encode(generated.text), parsing),
    kind: parsing ? "\u89E3\u6790" : "\u5B9F\u884C"
  };
  const association = result2.input.associations.find((a) => a.unitId === position.unit);
  if (!association) return null;
  const ordered = sources2.map((s, index) => ({ kind: s.kind ?? "run", index }));
  const indices = [...ordered.filter((s) => s.kind === "module"), ...ordered.filter((s) => s.kind !== "module")];
  const sourceIndex = indices[association.inputIndex]?.index;
  const input = result2.input.sources[association.inputIndex], source = sources2[sourceIndex];
  if (!input || !source || input.name !== source.name || input.length !== source.bytes.length) return null;
  return {
    sourceIndex,
    unit: position.unit,
    name: input.name,
    line: editorLine(position, source.bytes, parsing),
    kind: parsing ? "\u89E3\u6790" : "\u5B9F\u884C"
  };
}
var init_source_location = __esm({
  "web/source-location.mjs"() {
  }
});

// web/app.mjs
var app_exports = {};
function valueText(v) {
  return v ? `${v.tag === 9 && v.flags & 16 ? "VEC" : valueName[v.tag] ?? "?"} #${v.id}${v.className ? " \xB7 class " + v.className : ""} \xB7 refs ${v.refcount}${v.flags & 128 ? " \xB7 readonly" : ""} \xB7 ` + (v.nativeMethod ? `${v.nativeMethod}\uFF08Z80\u5B9F\u88C5\uFF09` : v.tag === 1 ? v.flags & 1 ? '""' : String(v.iv) + (v.flags & 2 ? "E0" : "") : v.numeric ? v.numeric.text + (v.flags & 2 ? "E0" : "") : v.tag === 2 ? JSON.stringify(v.preview) + (v.length > 160 ? "\u2026" : "") + (v.utf8 ? " [UTF-8]" : " [bytes]") : v.tag === 13 ? `\u6355\u6349 $${v.payload}` : `payload ID ${v.payload}`) : "\u672A\u516C\u958B";
}
function rowTable(id, rows) {
  $(id).replaceChildren(...rows.map((cols) => {
    const r = el("tr");
    r.append(...cols.map((v) => el("td", String(v ?? "\u2014"))));
    return r;
  }));
}
function post(type, extra = {}) {
  worker.postMessage({ type, job, ...extra });
}
function showError(message) {
  text("error", message);
  $("error").hidden = false;
}
function clearError() {
  $("error").hidden = true;
}
function controls() {
  const active = status === "running", paused = status === "paused", locked = active || paused;
  for (const id of ["run", "compile", "step", "tstate"]) $(id).disabled = !ready || active;
  $("pause").disabled = !active;
  $("stop").disabled = !locked;
  $("reset").disabled = !ready || !result || active;
  $("boundary").disabled = !paused || !result || result.snapshot.available;
  $("save").disabled = active || !result?.snapshot.available;
  $("export").disabled = !result;
  $("raw-read").disabled = !result;
  $("restore-file").disabled = !ready || active;
  for (const id of ["storage-file", "storage-readonly", "stdin-file", "devices-clear"]) $(id).disabled = locked;
  $("storage-export").disabled = active || !result;
  for (const id of ["sample", "source-select", "source-name", "source-kind", "source-add", "source-remove", "source-files", "ram-pages", "max-tstates"]) $(id).disabled = locked;
  $("source").readOnly = locked || !!generatedSource;
  if (generatedSource) for (const id of ["source-name", "source-kind", "source-remove"]) $(id).disabled = true;
  $("source-remove").disabled ||= sources.length < 2;
  text("status", states[status] ?? status);
  $("status-dot").className = "status-dot " + status;
  text("status-detail", result ? `${phases[result.phase] ?? "\u5F85\u6A5F"} \xB7 ${number(result.tstates)} T-state` : ready ? "image \u306E\u691C\u8A3C\u304C\u5B8C\u4E86\u3057\u307E\u3057\u305F" : "image \u3092\u691C\u8A3C\u3057\u3066\u3044\u307E\u3059");
  text("snapshot-note", result?.snapshot.available ? "\u3053\u306E\u547D\u4EE4\u5883\u754C\u304B\u3089\u6A5F\u68B0\u3092\u4FDD\u5B58\u30FB\u5FA9\u5E30\u3067\u304D\u307E\u3059\u3002RAM\u30FBCPU\u30FB\u5A92\u4F53\u30FB\u6A19\u6E96\u5165\u529B\u3092\u542B\u307F\u307E\u3059\u3002" : result?.snapshot.reason ?? "\u6C38\u7D9A\u4FDD\u5B58\u306F\u5272\u308A\u8FBC\u307F\u304C\u7121\u52B9\u306A\u547D\u4EE4\u5883\u754C\u306E\u307F\u3067\u3059\u3002");
  text("control-note", paused ? "\u518D\u958B\u3059\u308B\u3068\u540C\u3058\u6A5F\u68B0\u306E\u5B9F\u884C\u3092\u7D9A\u3051\u307E\u3059\u3002\u96FB\u6E90\u30EA\u30BB\u30C3\u30C8\u306FCPU\u3068\u5165\u529B\u4F4D\u7F6E\u3092\u5148\u982D\u3078\u623B\u3057\u307E\u3059\u3002" : "\u300C\u89E3\u6790\u307E\u3067\u300D\u3067\u5404\u5165\u529B\u306EOP\u3092\u78BA\u8A8D\u3067\u304D\u307E\u3059\u3002\u5B9F\u884C\u4E0A\u9650\u3068\u642D\u8F09RAM\u306F\u8D77\u52D5\u524D\u306B\u5909\u66F4\u3067\u304D\u307E\u3059\u3002");
}
function gutter() {
  const position = sourceLocation(result, sources);
  const area = $("source"), count = area.value.split("\n").length, start = Math.floor(area.scrollTop / 24), lines = [];
  for (let i = start; i < Math.min(count, start + 30); i++) lines.push(el("span", i + 1, (generatedSource ? position?.unit === generatedSource.unit : position?.sourceIndex === selected) && position.line === i + 1 ? "active-line" : ""));
  const wrapper = el("div");
  wrapper.append(...lines);
  wrapper.style.transform = `translateY(${-area.scrollTop % 24}px)`;
  $("line-numbers").replaceChildren(wrapper);
}
function followSource() {
  const position = sourceLocation(result, sources);
  text("source-position", position ? `${position.kind}: ${position.name} \xB7 ${position.line ? position.line + "\u884C" : "\u884C\u60C5\u5831\u306A\u3057"}` : "Perl source");
  if (!position) return;
  const key = `${job}:${result.tstates}:${position.unit}:${position.line}`;
  if (key === lastFollowedSource) return;
  lastFollowedSource = key;
  if (position.generated) {
    if (generatedSource?.unit !== position.unit) sourceEditor(position.generated);
  } else if (generatedSource || selected !== position.sourceIndex) {
    selected = position.sourceIndex;
    sourceEditor();
  }
  const area = $("source"), lines = area.value.split("\n");
  if (!position.line || position.line > lines.length) {
    area.setSelectionRange(0, 0);
    return;
  }
  const start = lines.slice(0, position.line - 1).reduce((n, line) => n + line.length + 1, 0);
  const scrollTop = area.scrollTop, top = 18 + (position.line - 1) * 24, bottom = top + 24;
  area.setSelectionRange(start, start + lines[position.line - 1].length);
  area.scrollTop = top < scrollTop ? top : bottom > scrollTop + area.clientHeight ? bottom - area.clientHeight : scrollTop;
}
function sourceEditor(generated = null) {
  generatedSource = generated;
  $("source-select").replaceChildren(...sources.map((s, i) => {
    const o = el("option", `${i + 1}. ${s.name}`);
    o.value = i;
    return o;
  }));
  $("source-select").value = selected;
  const display = generatedSource ?? sources[selected];
  if (generatedSource) {
    const option = el("option", generatedSource.name + (generatedSource.origin === "file" ? " \xB7 \u4EEE\u60F3\u30D5\u30A1\u30A4\u30EB" : " \xB7 \u751F\u6210\u3055\u308C\u305F\u30BD\u30FC\u30B9"));
    option.value = "generated";
    $("source-select").append(option);
    $("source-select").value = "generated";
  }
  $("source-kind").value = display.kind ?? "run";
  $("source-name").value = display.name;
  $("source").value = generatedSource ? generatedSource.text : decoder.decode(display.bytes);
  $("source").scrollTop = 0;
  sourceInfo();
}
function sourceInfo() {
  text("source-size", `${generatedSource ? (generatedSource.origin === "file" ? "\u4EEE\u60F3\u30D5\u30A1\u30A4\u30EB" : "\u751F\u6210\u30BD\u30FC\u30B9") + "\uFF08\u8AAD\u53D6\u308A\u5C02\u7528\uFF09" + (generatedSource.truncated ? "\u30FB\u8868\u793A\u306F\u5148\u982D64 KiB\u307E\u3067" : "") + " \xB7 " : ""}${number(generatedSource?.length ?? sources[selected].bytes.length)} bytes \xB7 \u5168 ${number(sources.reduce((n, s) => n + s.bytes.length, 0))} bytes / ${sources.length} \u5165\u529B`);
  gutter();
  controls();
}
function invalidate() {
  revealFirstOp = false;
  lastFollowedOp = null;
  lastFollowedSource = null;
  result = null;
  status = "ready";
  selectedOp = null;
  view = {};
  clearError();
  render();
}
function execute(mode) {
  clearError();
  const resume = status === "paused" || status === "ready" && !!result;
  const maxTstates = Number($("max-tstates").value), ramPages = Number($("ram-pages").value);
  if (!resume && (!Number.isSafeInteger(maxTstates) || maxTstates < 1 || !Number.isInteger(ramPages) || ramPages < 17 || ramPages > 32768)) {
    showError("\u5B9F\u884C\u4E0A\u9650\u306F\u6B63\u306E\u5B89\u5168\u306A\u6574\u6570\u3001RAM\u306F17\u301C32768\u30DA\u30FC\u30B8\u306B\u3057\u3066\u304F\u3060\u3055\u3044\u3002");
    return;
  }
  if (mode === "run" || mode === "compile" || mode === "op") {
    view.unitId = null;
    selectedOp = null;
    lastFollowedOp = null;
    $("unit-select").value = "";
    selectTab($("tab-tree"), false);
    revealFirstOp = true;
  }
  if (resume) {
    post("resume", { mode, view });
    status = "running";
    controls();
    return;
  }
  result = null;
  selectedOp = null;
  view = {};
  job++;
  status = "running";
  controls();
  post("new", { sources, ramPages, maxTstates, mode, storageBytes, stdinBytes, storageReadOnly: $("storage-readonly").checked });
}
function showRecord(name, contents, title, description) {
  if (recordUrl) URL.revokeObjectURL(recordUrl);
  recordUrl = URL.createObjectURL(new Blob([contents], { type: "application/json" }));
  $("download-record").href = recordUrl;
  $("download-record").download = name;
  $("record-json").value = contents;
  text("record-title", title);
  document.querySelector("#record-dialog > p").textContent = description;
  text("copy-status", "\u30D5\u30A1\u30A4\u30EB\u3078\u4FDD\u5B58\u3059\u308B\u304B\u3001JSON\u3092\u30B3\u30D4\u30FC\u3067\u304D\u307E\u3059\u3002");
  $("record-dialog").showModal();
}
function selectTab(tab, reveal = true) {
  revealFirstOp = false;
  opTooltip.hide();
  for (const button of document.querySelectorAll("[role=tab]")) {
    const yes = button === tab;
    button.setAttribute("aria-selected", String(yes));
    button.tabIndex = yes ? 0 : -1;
    $(button.dataset.view).hidden = !yes;
  }
  if (reveal && tab.id === "tab-tree") revealCurrentOp(true);
}
function revealCurrentOp(force = false) {
  const host = $("op-tree");
  if (view.unitId != null || $("tree-view").hidden) return;
  const node = host.querySelector("[aria-current]");
  if (!node) return;
  if (revealFirstOp) {
    const box2 = host.getBoundingClientRect();
    if (box2.height <= innerHeight && (box2.top < 0 || box2.bottom > innerHeight))
      host.scrollIntoView({ block: "center", inline: "nearest", behavior: "instant" });
  }
  if (revealFirstOp || status === "paused" && result.pauseReason === "op") {
    const key = `${job}:${result.tstates}:${node.dataset.opId}`;
    if (revealFirstOp || force || key !== lastFollowedOp) node.scrollIntoView({ block: "nearest", inline: "nearest", behavior: "instant" });
    revealFirstOp = false;
    lastFollowedOp = key;
    return;
  }
  const box = host.getBoundingClientRect(), row = node.getBoundingClientRect();
  let top = box.top + host.clientTop, bottom = top + host.clientHeight;
  if (Math.min(bottom, innerHeight) - Math.max(top, 0) >= row.height) {
    top = Math.max(top, 0);
    bottom = Math.min(bottom, innerHeight);
  }
  if (row.top < top) host.scrollTop += row.top - top;
  else if (row.bottom > bottom) host.scrollTop += row.bottom - bottom;
  const left = box.left + host.clientLeft, right = left + host.clientWidth;
  if (row.left < left) host.scrollLeft += row.left - left;
  else if (row.right > right) host.scrollLeft += row.right - right;
}
function renderTree() {
  const r = result, host = $("op-tree"), top = host.scrollTop, left = host.scrollLeft;
  if (!r?.ops.length) {
    opTooltip.hide();
    host.replaceChildren(el("div", "\u89E3\u6790\u3059\u308B\u3068\u3001\u3053\u306E\u5358\u4F4D\u306EOP\u3092\u8868\u793A\u3057\u307E\u3059\u3002", "empty-state"));
    text("op-detail", "OP\u3092\u9078\u3076\u3068\u3001\u63A5\u7D9A\u5148\u3068\u7269\u7406\u4F4D\u7F6E\u3092\u8868\u793A\u3057\u307E\u3059\u3002");
    text("execution-order", "\u2014");
    return;
  }
  const focus = r.latestCompiledOp ?? r.activeOp;
  const byId = new Map(r.ops.map((o2) => [o2.id, o2]));
  const rows = opTreeRows(r.ops, r.selectedUnit?.root);
  const existing = new Map(Array.from(host.children, (b) => [b.dataset.unit + ":" + b.dataset.opId, b]));
  let index = 0;
  for (const { o: o2, depth } of rows) {
    const key = o2.unit + ":" + o2.id;
    let button = existing.get(key);
    if (!button) {
      button = el("button", void 0, "op-node");
      button.dataset.opId = o2.id;
      button.dataset.unit = o2.unit;
      button.append(el("span", "#" + o2.id, "op-id"), el("span", "", "op-name"), el("span", "", "op-preview"), el("span", "", "line-label"));
      button.addEventListener("click", () => {
        selectedOp = o2.id;
        renderTree();
      });
    }
    existing.delete(key);
    button.className = "op-node";
    button.removeAttribute("aria-current");
    if (o2.id === focus?.id) {
      button.classList.add(r.latestCompiledOp ? "latest" : "current");
      button.setAttribute("aria-current", r.latestCompiledOp ? "true" : "step");
    }
    if (o2.id === selectedOp) button.classList.add("selected");
    button.style.marginLeft = Math.min(depth, 10) * 12 + "px";
    [opName(o2), `operand ${o2.operand}`, `L${o2.line ?? "?"}`].forEach((label, i) => {
      if (button.children[i + 1].textContent !== label) button.children[i + 1].textContent = label;
    });
    if (host.children[index] !== button) host.insertBefore(button, host.children[index] ?? null);
    index++;
  }
  for (const stale of existing.values()) stale.remove();
  host.scrollTop = top;
  host.scrollLeft = left;
  opTooltip.sync();
  const o = byId.get(selectedOp) ?? byId.get(focus?.id);
  text("op-detail", o ? `${opName(o)} ID ${o.id} \xB7 unit ${o.unit} \xB7 physical ${hex(o.page)}:${hex(o.offset, 3)}
child #${o.child} / sibling #${o.sibling} / next #${o.next}
operand ${o.operand} / aux ${o.aux} / flags ${hex(o.flags)} / owner slot ${o.ownerSlot}` : "\u30CE\u30FC\u30C9\u3092\u9078\u629E\u3057\u3066\u304F\u3060\u3055\u3044\u3002");
  const sequence = [], walked = /* @__PURE__ */ new Set();
  let at = r.selectedUnit?.entry;
  while (at && sequence.length < 128 && !walked.has(at)) {
    walked.add(at);
    sequence.push("#" + at);
    at = byId.get(at)?.next;
  }
  text("execution-order", sequence.join(" \u2192 ") + (at ? " \u2192 \u2026" : ""));
}
function render() {
  controls();
  const r = result;
  text("device-state", `\u5A92\u4F53 ${number(r?.storage?.capacity ?? storageBytes.length)} bytes \xB7 \u4F4D\u7F6E ${number(r?.storage?.address ?? 0)} \xB7 \u30A8\u30E9\u30FC ${r?.storage?.error ?? 0} / \u6A19\u6E96\u5165\u529B ${number(r?.stdin?.position ?? 0)} / ${number(r?.stdin?.length ?? stdinBytes.length)} bytes`);
  text("stdout", r?.stdout ?? "");
  text("stderr", r?.stderr ?? "");
  text("stdout-count", number(r?.stdoutBytes.length ?? 0) + " bytes");
  text("stderr-count", number(r?.stderrBytes.length ?? 0) + " bytes");
  text("exit-status", "\u7D42\u4E86\u901A\u77E5 " + (r?.exitCode ?? "\u2014"));
  text("tstates", number(r?.tstates ?? 0));
  text("pc", hex(r?.registers.pc));
  text("sp", hex(r?.registers.sp));
  text("current-op", r?.activeOp ? "#" + r.activeOp.id : "\u2014");
  text("phase-label", r ? phases[r.phase] ?? r.phase : "\u5F85\u6A5F");
  text("pc-symbol", r ? `CPU ${hex(r.pc.address)} \u2192 \u7269\u7406 ${hex(r.pc.page)}:${hex(r.pc.offset, 3)} \xB7 ${r.pc.symbol ?? "\u30B7\u30F3\u30DC\u30EB\u306A\u3057"}${r.pc.displacement ? " +" + hex(r.pc.displacement) : ""}` : "");
  text("observation-note", r ? `\u8868\u793A\u306F1\u7A2E\u985E256\u30EC\u30B3\u30FC\u30C9\u30FB256 KiB\u8AAD\u53D6\u308A\u307E\u3067\u3002\u547D\u4EE4\u9014\u4E2D\u3067\u306F\u66F8\u63DB\u3048\u9014\u4E2D\u306E\u5024\u3092\u542B\u307F\u307E\u3059\u3002${r.issues.length ? "\n\u4ECA\u56DE\u306E\u90E8\u5206\u7D50\u679C: " + r.issues.join(" / ") : ""}` : "");
  text("op-count", r?.ops.length ?? 0);
  text("trace-count", r?.traceCount ?? 0);
  text("token-count", r?.compiler?.token ?? "\u2014");
  const parsing = r?.phase === 1 || r?.phase === 2;
  const focus = parsing ? r.latestCompiledOp : r?.activeOp;
  const label = parsing ? "\u76F4\u8FD1\u306B\u751F\u6210\u3057\u305FOP" : r?.phase === 4 ? "\u6700\u5F8C\u306B\u5B9F\u884C\u3057\u305FOP" : "\u73FE\u5728\u306EOP";
  text("op-focus-label", focus ? `${label} #${focus.id} ${opName(focus)}` : label);
  $("op-focus-legend").classList.toggle("latest", parsing);
  const selectedUnit = view.unitId ?? "", currentUnitId = r?.activeOp?.unit ?? r?.roots.M32_UNIT;
  const currentUnit = r?.units.find((u) => u.id === currentUnitId) ?? (currentUnitId && r?.selectedUnit?.id === currentUnitId ? r.selectedUnit : null);
  const currentLabel = currentUnit ? `\u81EA\u52D5\u8FFD\u5F93: #${currentUnit.id} ${currentUnit.name}` : currentUnitId ? `\u81EA\u52D5\u8FFD\u5F93: #${currentUnitId}` : "\u81EA\u52D5\u8FFD\u5F93";
  $("unit-select").replaceChildren(el("option", currentLabel), ...(r?.units ?? []).map((u) => {
    const o = el("option", `#${u.id} ${u.name}`);
    o.value = u.id;
    return o;
  }));
  $("unit-select").firstChild.value = "";
  $("unit-select").value = selectedUnit;
  text("tree-source", r?.selectedUnit ? `\u8868\u793A\u4E2D: #${r.selectedUnit.id} ${r.selectedUnit.name}` : "");
  const c = r?.compiler, x = r?.execution;
  rowTable("token-rows", c ? [["compiler ID / physical page", `${c.id} / ${hex(c.page)}`], ["unit / source buffer", `${c.unit} / ${c.source}`], ["byte position / source length", `${c.position} / ${c.length}`], ["line / byte column", `${c.line} / ${c.column}`], ["token number", c.token], ["parser state / rule", `${c.state} / ${c.rule}`], ["status / busy / error", `${c.status} / ${c.busy} / ${c.error}`]] : []);
  text("token-note", c ? "\u5024\u306FZ80\u304C\u4FDD\u6301\u3059\u308B\u89E3\u6790\u6587\u8108\u306E\u76F4\u63A5\u89B3\u6E2C\u3067\u3059\u3002" + (r?.regex?.mode === "compile" ? ` \u6B63\u898F\u8868\u73FE\u3092\u89E3\u6790\u4E2D: ${number(r.regex.position)} / ${number(r.regex.sourceLength)} \u30D0\u30A4\u30C8\u3002` : "") : "\u73FE\u5728\u306E\u89E3\u6790\u6587\u8108\u306F\u3042\u308A\u307E\u305B\u3093\u3002\u89E3\u6790\u5B8C\u4E86\u5F8C\u306B\u6587\u8108\u3068\u5143\u30BD\u30FC\u30B9\u30D0\u30C3\u30D5\u30A1\u3092\u89E3\u653E\u3057\u307E\u3059\u3002");
  rowTable("trace-rows", (r?.trace ?? []).slice(-200).map((t, i) => [Math.max(0, r.trace.length - 200) + i + 1, `#${t.id} ${opName(r.ops.find((o) => o.id === t.id))}`, r.ops.find((o) => o.id === t.id)?.line ?? "\u2014", number(t.tstates)]));
  text("trace-note", r ? `OP\u958B\u59CB ${number(r.traceCount)} \u56DE\u3002\u4FDD\u5B58\u3057\u305F\u5148\u982D ${r.trace.length} \u4EF6\u306E\u3046\u3061\u672B\u5C3E200\u4EF6\u3092\u8868\u793A\u3002${r.traceTruncated ? "\u4FDD\u5B58\u4E0A\u9650\u4EE5\u5F8C\u306F\u7701\u7565\u3057\u3066\u3044\u307E\u3059\u3002" : ""}` : "OP\u958B\u59CB\u901A\u77E5\u3092\u8868\u793A\u3057\u307E\u3059\u3002");
  for (const [id, v] of [["parser", c?.parser], ["value", x?.values]]) {
    text(id + "-bytes", v ? `${number(v.length * v.width)} / ${number(v.capacity * v.width)} B` : "\u2014");
    $(id + "-meter").max = Math.max(1, (v?.capacity ?? 0) * (v?.width ?? 0));
    $(id + "-meter").value = (v?.length ?? 0) * (v?.width ?? 0);
  }
  text("stack-values", x?.values?.rows.map((row) => "#" + read32(row)).join(" \xB7 ") || "\u7A7A / \u672A\u89B3\u6E2C");
  rowTable("bank-rows", (r?.windows ?? []).map((w) => [`${hex(w.address)}\u2013${hex(w.address + 4095)}`, hex(w.page), w.bytes.map((b) => b.toString(16).padStart(2, "0")).join(" ")]));
  text("input-state", r ? [`FIFO: ${number(r.input.position)} / ${number(r.input.length)} B`, ...r.input.sources.map((i) => `${i.index + 1}. ${i.name} \xB7 ${i.kind === "module" ? "\u8AAD\u8FBC\u307F\u7528" : "\u5B9F\u884C\u7528"} \xB7 ${number(i.length)} B
   sha256 ${i.sha256}
   unit ID ${r.input.associations.filter((a) => a.inputIndex === i.index).map((a) => a.unitId).join(", ") || (i.kind === "module" ? "\u767B\u9332\u6E08\u307F\u30FB\u672A\u89E3\u6790" : "\u672A\u89E3\u6790")}`)].join("\n") : "");
  text("module-state", r?.modules ? [`\u767B\u9332\u6E08\u307F\u30E2\u30B8\u30E5\u30FC\u30EB: ${r.modules.entries.length} \u4EF6`, ...r.modules.entries.map((m) => `  ${m.name} \xB7 ${number(m.length)} B`), `\u8AAD\u8FBC\u307F\u306E\u5165\u308C\u5B50: ${r.modules.frames?.length ?? "?"} \u4EF6`, ...(r.modules.frames?.rows ?? []).map((f, i) => `  ${i + 1}. \u547C\u51FA\u5143 unit #${read32(f, 8)} / OP #${read32(f, 12)}`)].join("\n") : "\u767B\u9332\u6E08\u307F\u30E2\u30B8\u30E5\u30FC\u30EB\u306F\u3042\u308A\u307E\u305B\u3093\u3002");
  const raw = r?.rawMemory, rawLines = [];
  if (raw) {
    rawLines.push(raw.kind === "cpu" ? `CPU ${hex(raw.address)}` : `physical page ${hex(raw.page)} + ${hex(raw.offset, 3)}`);
    for (let i = 0; i < raw.bytes.length; i += 16) rawLines.push(hex((raw.address ?? raw.offset) + i, raw.kind === "cpu" ? 4 : 3) + "  " + raw.bytes.slice(i, i + 16).map((b) => b.toString(16).padStart(2, "0")).join(" "));
  }
  text("raw-memory", rawLines.join("\n"));
  for (const id of ["calls", "loops", "closures", "variables"]) $(id + "-panel").hidden = false;
  text("calls-state", x ? [
    ...r.regex ? [`${r.regex.mode === "translate" ? "\u6587\u5B57\u306E\u5909\u63DB" : r.regex.mode === "compile" ? "\u6B63\u898F\u8868\u73FE\u306E\u89E3\u6790" : "\u6B63\u898F\u8868\u73FE\u306E\u7167\u5408"}\u4E2D: ${number(r.regex.position)} / ${number(r.regex.sourceLength)} \u30D0\u30A4\u30C8 \xB7 \u4F5C\u696DRAM ${hex(r.regex.page)}${r.regex.program === null ? "" : ` \xB7 \u30D1\u30BF\u30FC\u30F3 #${r.regex.program}`}`] : [],
    ...(r.destructors ?? []).map((d) => `DESTROY\u4E2D: SV #${d.objectId} / \u5FA9\u5E30\u5148 execution #${d.suspendedExecution} / \u9000\u907FRAM ${hex(d.page)}`),
    `execution ID ${x.id} / physical page ${hex(x.page)} / @_ SV #${x.arguments}`,
    `\u5B9F\u884C\u6642\u671F: ${["\u901A\u5E38", "BEGIN", "UNITCHECK", "CHECK", "INIT", "END"][x.languagePhase ?? 0] ?? "\u4E0D\u660E"}`,
    `\u547C\u51FA\u3057\u30FB\u51E6\u7406\u306E\u30D5\u30EC\u30FC\u30E0: ${x.calls?.length ?? "?"} \u4EF6 / eval ${x.evalDepth ?? 0} \u6BB5`,
    ...(x.calls?.rows ?? []).map((f, i) => `${i + 1}. ${f[60] === 7 ? "\u7F6E\u63DB" : f[60] === 6 ? "do" : f[60] === 1 ? "eval" : "sub"} / return OP #${read32(f)} / unit #${read32(f, 4)} / pad #${read32(f, 8)} / CV #${read32(f, 12)} / arguments #${read32(f, 16)}`),
    "\u95A2\u6570\u60C5\u5831",
    ...r.functions.map((f) => `FN #${f.id} ${f.name} \xB7 unit #${f.unit} / entry #${f.entry}`)
  ].join("\n") : "\u73FE\u5728\u306E\u5B9F\u884C\u6587\u8108\u306F\u3042\u308A\u307E\u305B\u3093\u3002");
  text("loops-state", x ? [`loop frame: ${x.loops?.length ?? "?"} \u4EF6`, ...(x.loops?.rows ?? []).map((f, i) => `${i + 1}. entry #${read32(f)} / flags ${f[16]} / index ${read32(f, 32)} / body #${read32(f, 40)} / next #${read32(f, 44)}`)].join("\n") : "");
  text("closures-state", (r?.values ?? []).filter((v) => v.tag === 3).map((v) => v.nativeMethod ? valueText(v) : `${valueText(v)} \xB7 unit #${v.position} / first pad #${v.extra}
${(v.items?.rows ?? []).map((row) => `  binding #${read32(row)} \u2192 SV #${read32(row, 4)}`).join("\n")}`).join("\n") || "CV\u306F\u672A\u89B3\u6E2C\u3067\u3059\u3002");
  text("variables-state", [x ? `current pad SV #${x.pad} / global HV #${x.global}` : "", ...(r?.values ?? []).map((v) => `${valueText(v)} \xB7 physical ${hex(v.page)}:${hex(v.offset, 3)}${v.items ? "\n  " + v.items.rows.map((row) => row.map((_, i) => i % 4 === 0 ? read32(row, i) : null).filter((n) => n !== null).join(":")).join(" / ") : ""}`)].join("\n"));
  $("registers").replaceChildren(...Object.entries(r?.registers ?? {}).map(([k, v]) => el("span", `${k.toUpperCase()} ${hex(v)}`)));
  const cap = r?.capacity;
  text("memory-summary", cap ? [
    `RAM ${number(cap.ramBytes)} B (${cap.ramPages} pages) / \u4E88\u7D04 ${cap.reservedPages} pages / \u52D5\u7684\u4F7F\u7528 ${cap.dynamicPages ?? "?"} pages / \u7A7A\u304D ${cap.freePages ?? "?"}`,
    `ROM\u5B9F\u30C7\u30FC\u30BF: \u5E38\u99D0 ${number(cap.residentBytes)} B / \u30B3\u30FC\u30C9 ${number(cap.codeBytes)} B / \u89E3\u6790\u8868 ${number(cap.tableBytes)} B`,
    `CPU stack\u6700\u5927 ${r.cpuStackBytes} B / bank OUT ${number(r.bankWrites)} / memory writes ${number(r.memoryWrites)}`,
    "\u4EE5\u4E0B\u306F\u8AAD\u53D6\u308A\u6E08\u307F\u30EC\u30B3\u30FC\u30C9\u306E\u7528\u9014\u5225\u91CF\uFF08\u5171\u6709\u30FBallocator\u4F59\u767D\u3092\u542B\u3080\u7269\u7406RAM\u5408\u8A08\u3068\u306F\u5225\uFF09",
    ...r.namespaces.map((n) => `${spaceName[n.space]} (${n.space}): ${n.count}${n.complete ? "" : "\u4EE5\u4E0A"} \u4EF6 / record ${number(n.recordBytes)} B`),
    "\u5024\u306E\u5185\u8A33\uFF08\u4E0A\u8A18SV/vector/buffer\u3068\u91CD\u8907\u3059\u308B\u305F\u3081\u52A0\u7B97\u3057\u306A\u3044\uFF09",
    ...r.valueKinds.filter((v) => v.count).map((v) => `${v.kind}: ${v.count} \u4EF6 / record ${number(v.recordBytes)} B / \u6587\u5B57\u5217\u9577 ${number(v.logicalStringBytes)} B / vector ${number(v.vectorUsedBytes)} / ${number(v.vectorCapacityBytes)} B`),
    `buffer: ${number(r.buffers.reduce((n, b) => n + b.length, 0))} B \u9577\u3055 / ${number(r.buffers.reduce((n, b) => n + b.capacity, 0))} B \u5BB9\u91CF\uFF08\u8AAD\u53D6\u6E08\u307F\u306E\u307F\uFF09`,
    ...r.vectors.slice(0, 64).map((v) => `vector #${v.id}: ${number(v.length * v.width)} / ${number(v.capacity * v.width)} B \xB7 buffer #${v.bufferId}`)
  ].join("\n") : "");
  $("phase-history").replaceChildren(...(r?.phases ?? []).slice(-30).map((p) => el("li", `${phases[p.phase] ?? p.phase} @ ${number(p.tstates)} T`)));
  followSource();
  renderTree();
  revealCurrentOp();
  gutter();
  if (r?.fault) showError(r.fault);
}
var $, text, number, hex, el, worker, encoder2, decoder, revealFirstOp, lastFollowedOp, lastFollowedSource, generatedSource, storageBytes, stdinBytes, metadata, ready, result, status, job, selected, selectedOp, view, recordUrl, sources, states, phases, samples2, valueName, spaceName, read32, opTooltip, requestedRamPages, requestedTstates;
var init_app = __esm({
  "web/app.mjs"() {
    init_op_tree();
    init_op_name();
    init_op_tooltip();
    init_samples();
    init_source_location();
    $ = (id) => document.getElementById(id);
    text = (id, s) => $(id).textContent = s ?? "\u2014";
    number = (n) => Number.isFinite(n) ? n.toLocaleString() : "\u2014";
    hex = (n, width = 4) => Number.isInteger(n) ? "0x" + n.toString(16).toUpperCase().padStart(width, "0") : "\u2014";
    el = (tag, value, className) => {
      const e = document.createElement(tag);
      if (value !== void 0) e.textContent = value;
      if (className) e.className = className;
      return e;
    };
    worker = new Worker("./worker.js", { type: "module" });
    encoder2 = new TextEncoder();
    decoder = new TextDecoder();
    revealFirstOp = false;
    lastFollowedOp = null;
    lastFollowedSource = null;
    generatedSource = null;
    storageBytes = new Uint8Array();
    stdinBytes = new Uint8Array();
    ready = false;
    result = null;
    status = "loading";
    job = 0;
    selected = 0;
    selectedOp = null;
    view = {};
    recordUrl = null;
    sources = [{ name: "case.pl", bytes: encoder2.encode('print "hello Z80\\n";') }];
    states = { loading: "\u6E96\u5099\u4E2D", ready: "\u5B9F\u884C\u3067\u304D\u307E\u3059", running: "\u5B9F\u884C\u4E2D", paused: "\u4E00\u6642\u505C\u6B62", normal: "\u6B63\u5E38\u7D42\u4E86", abnormal: "\u7570\u5E38\u7D42\u4E86", timeout: "\u5B9F\u884C\u4E0A\u9650", stopped: "\u505C\u6B62", error: "\u30A8\u30E9\u30FC", "machine-fault": "\u6A5F\u68B0\u30A8\u30E9\u30FC", "halt-without-exit": "\u7D42\u4E86\u901A\u77E5\u306A\u3057\u306EHALT" };
    phases = ["\u5165\u529B\u3092\u6E96\u5099", "\u89E3\u6790\u4E2D", "\u89E3\u6790\u5B8C\u4E86", "OP\u5B9F\u884C\u4E2D", "\u5358\u4F4D\u306E\u5B9F\u884C\u5B8C\u4E86"];
    samples2 = { hello: 'print "hello Z80\\n";', steps: 'my $n=0;while($n<3){print ++$n,"\\n";}', error: "my $n = ;", escape: 'print "one\\ntwo\\n";', closures: 'sub counter { my $n=0; return sub {++$n} } my $c=counter(); print $c->(), ":", $c->();', die: "die 'hello'" };
    valueName = ["undef", "IV", "PV", "CV", "AV", "AELEM", "HV", "HELEM", "RV", "SUBSTR", "PAD", "GLOB", "REGEXP", "CAPTURE", "POS", "IV64", "UV64", "NV", "HINTS", "HINTELEM", "WARNINGS", "ALAST", "ERRNO", "DBARG", "IO", "LINE_NUMBER", "RECORD_SEPARATOR", "AUTOFLUSH", "STATUS", "INTERPRETER_STATE"];
    spaceName = { U32: "\u30B3\u30F3\u30D1\u30A4\u30EB\u5358\u4F4D", O32: "OP", V32: "SV", VC: "\u53EF\u5909\u9577vector", BF: "byte\u30D0\u30C3\u30D5\u30A1", B32: "\u5909\u6570\u306E\u540D\u524D", FN32: "\u95A2\u6570\u60C5\u5831", T32: "\u30BD\u30FC\u30B9\u4F4D\u7F6E", X32: "\u5B9F\u884C\u6587\u8108", CC32: "\u89E3\u6790\u6587\u8108" };
    read32 = (a, p = 0) => a[p] + a[p + 1] * 256 + a[p + 2] * 65536 + a[p + 3] * 16777216;
    opTooltip = attachOpTooltip($("op-tree"), () => ({ result, job }), (ticket, op, tstates) => post("inspect-op", { ticket, op, tstates }));
    for (const id of ["storage-file", "stdin-file"]) $(id).addEventListener("change", async () => {
      const input = $(id), file = input.files[0];
      if (!file) return;
      try {
        const bytes = new Uint8Array(await file.arrayBuffer());
        if (input.files[0] !== file) return;
        if (id === "storage-file") storageBytes = bytes;
        else stdinBytes = bytes;
        invalidate();
      } catch (error) {
        if (input.files[0] === file) showError(error.message);
      } finally {
        if (input.files[0] === file) input.value = "";
      }
    });
    $("storage-readonly").addEventListener("change", invalidate);
    $("devices-clear").addEventListener("click", () => {
      $("storage-file").value = $("stdin-file").value = "";
      storageBytes = new Uint8Array();
      stdinBytes = new Uint8Array();
      $("storage-readonly").checked = false;
      invalidate();
    });
    $("storage-export").addEventListener("click", () => post("storage-export"));
    $("source").addEventListener("input", () => {
      sources[selected].bytes = encoder2.encode($("source").value);
      invalidate();
      sourceInfo();
    });
    $("source").addEventListener("scroll", gutter);
    $("source-kind").addEventListener("change", () => {
      sources[selected].kind = $("source-kind").value;
      invalidate();
      sourceInfo();
    });
    $("source-name").addEventListener("input", () => {
      sources[selected].name = $("source-name").value;
      $("source-select").options[selected].textContent = `${selected + 1}. ${sources[selected].name}`;
      invalidate();
    });
    $("source-select").addEventListener("change", () => {
      if ($("source-select").value === "generated") return;
      selected = Number($("source-select").value);
      sourceEditor();
    });
    $("source-add").addEventListener("click", () => {
      sources.push({ name: `source-${sources.length + 1}.pl`, bytes: new Uint8Array() });
      selected = sources.length - 1;
      invalidate();
      sourceEditor();
    });
    $("source-remove").addEventListener("click", () => {
      if (sources.length < 2) return;
      sources.splice(selected, 1);
      selected = Math.min(selected, sources.length - 1);
      invalidate();
      sourceEditor();
    });
    $("source-files").addEventListener("change", async () => {
      const input = $("source-files");
      const files = [...input.files];
      if (!files.length) return;
      try {
        const list = await Promise.all(files.map(async (f) => ({ name: f.name, bytes: new Uint8Array(await f.arrayBuffer()) })));
        if (input.files[0] !== files[0]) return;
        sources.push(...list);
        selected = sources.length - 1;
        input.value = "";
        invalidate();
        sourceEditor();
      } catch (e) {
        if (input.files[0] === files[0]) showError(e.message);
      }
    });
    requestedRamPages = $("ram-pages").value;
    requestedTstates = $("max-tstates").value;
    $("sample").addEventListener("change", () => {
      const sample = loadSample($("sample").value, metadata, samples2);
      sources = sample.sources;
      selected = 0;
      storageBytes = sample.storageBytes;
      stdinBytes = sample.stdinBytes;
      for (const id of ["source-files", "storage-file", "stdin-file"]) $(id).value = "";
      $("storage-readonly").checked = false;
      $("ram-pages").value = sample.minRamPages ? Math.max(Number(requestedRamPages), sample.minRamPages) : requestedRamPages;
      $("max-tstates").value = sample.minTstates ? Math.max(Number(requestedTstates), sample.minTstates) : requestedTstates;
      invalidate();
      sourceEditor();
    });
    $("ram-pages").addEventListener("input", () => {
      requestedRamPages = $("ram-pages").value;
      invalidate();
    });
    $("max-tstates").addEventListener("input", () => {
      requestedTstates = $("max-tstates").value;
      invalidate();
    });
    for (const [id, mode] of [["run", "run"], ["compile", "compile"], ["step", "op"], ["tstate", "tstate"], ["boundary", "boundary"]]) $(id).addEventListener("click", () => execute(mode));
    for (const id of ["pause", "stop", "reset"]) $(id).addEventListener("click", () => {
      clearError();
      if (id === "reset") {
        revealFirstOp = false;
        view = {};
        selectedOp = null;
      }
      post(id);
    });
    $("source").addEventListener("keydown", (e) => {
      if ((e.metaKey || e.ctrlKey) && e.key === "Enter" && !$("run").disabled) {
        e.preventDefault();
        execute("run");
      }
    });
    $("unit-select").addEventListener("change", () => {
      revealFirstOp = false;
      lastFollowedOp = null;
      view.unitId = $("unit-select").value ? Number($("unit-select").value) : null;
      selectedOp = null;
      post("view", { view });
    });
    $("raw-read").addEventListener("click", () => {
      const kind = $("raw-kind").value, a = Number($("raw-address").value), offset = Number($("raw-offset").value);
      if (!Number.isInteger(a) || a < 0 || a > 65535 || !Number.isInteger(offset) || offset < 0 || offset > 4095) {
        showError("\u756A\u5730\u30FB\u30DA\u30FC\u30B8\u306F0\u301C65535\u3001offset\u306F0\u301C4095\u3067\u3059\u3002");
        return;
      }
      view.raw = kind === "cpu" ? { kind, address: a } : { kind, page: a, offset };
      post("view", { view });
    });
    $("save").addEventListener("click", () => post("save"));
    $("restore-file").addEventListener("change", async () => {
      const f = $("restore-file").files[0];
      if (!f) return;
      try {
        const saved = await f.text();
        job++;
        status = "loading";
        result = null;
        controls();
        post("restore", { saved });
      } catch (e) {
        showError(e.message);
      }
      $("restore-file").value = "";
    });
    for (const tab of document.querySelectorAll("[role=tab]")) {
      tab.addEventListener("click", () => selectTab(tab));
      tab.addEventListener("keydown", (e) => {
        if (!["ArrowLeft", "ArrowRight", "Home", "End"].includes(e.key)) return;
        e.preventDefault();
        const tabs = [...document.querySelectorAll("[role=tab]")], i = tabs.indexOf(tab), next = e.key === "Home" ? 0 : e.key === "End" ? tabs.length - 1 : (i + (e.key === "ArrowRight" ? 1 : -1) + tabs.length) % tabs.length;
        selectTab(tabs[next]);
        tabs[next].focus();
      });
    }
    $("export").addEventListener("click", () => {
      if (!result) return;
      showRecord("z80perl-observation.json", JSON.stringify({ observation: result, notices: metadata.notices, sources: sources.map((s) => ({ name: s.name, kind: s.kind ?? "run", bytes: [...s.bytes] })) }, null, 2) + "\n", "\u5B9F\u884C\u8A18\u9332 \xB7 JSON", "\u8AAD\u53D6\u308A\u5C02\u7528\u306E\u89B3\u6E2C\u8A18\u9332\u3067\u3059\u3002\u518D\u958B\u3059\u308B\u306B\u306F\u300C\u6A5F\u68B0\u3092\u4FDD\u5B58\u300D\u3092\u4F7F\u3063\u3066\u304F\u3060\u3055\u3044\u3002");
    });
    $("close-record").addEventListener("click", () => $("record-dialog").close());
    $("copy-record").addEventListener("click", async () => {
      try {
        await navigator.clipboard.writeText($("record-json").value);
        text("copy-status", "\u30B3\u30D4\u30FC\u3057\u307E\u3057\u305F\u3002");
      } catch {
        $("record-json").focus();
        $("record-json").select();
        text("copy-status", "\u9078\u629E\u3057\u305FJSON\u3092\u30B3\u30D4\u30FC\u3057\u3066\u304F\u3060\u3055\u3044\u3002");
      }
    });
    worker.onmessage = ({ data }) => {
      if (data.type === "ready") {
        metadata = data.metadata;
        ready = true;
        status = "ready";
        text("stage-label", "ABI " + metadata.abi);
        text("stage-description", "\u30D0\u30F3\u30AF\u4ED8\u304D\u5B9F\u884C\u74B0\u5883");
        text("build-label", `Perl ${metadata.perl} \xB7 ${metadata.imageSha256.slice(0, 12)}`);
        samples2.integration = metadata.integrationExample;
        samples2.list = metadata.example;
        samples2.listSyntax = metadata.listSyntaxExample;
        samples2.packages = metadata.packageExample;
        samples2.symbols = metadata.symbolsExample;
        samples2.objects = metadata.objectExample;
        samples2.exceptions = metadata.exceptionExample;
        samples2.phases = metadata.phaseExample;
        samples2.diagnostics = metadata.diagnosticsExample;
        samples2.basicSyntax = metadata.basicSyntaxExample;
        samples2.bytes = metadata.byteOperationsExample;
        samples2.symbolForwarding = metadata.symbolForwardingExample;
        samples2.inheritance = metadata.inheritanceExample;
        samples2.autoloadDestroy = metadata.autoloadDestroyExample;
        samples2.regex = metadata.regexExample;
        samples2.stringMatching = metadata.stringMatchingExample;
        samples2.dynamicCode = metadata.dynamicCodeExample;
        samples2.numbers = metadata.numericExample;
        samples2.runtime = metadata.runtimeExample;
        for (const [key, name] of [["configModules", "\u539F\u672C\u30E2\u30B8\u30E5\u30FC\u30EB\u3067\u65E5\u672C\u8A9E\u306E\u8A2D\u5B9A\u30D5\u30A1\u30A4\u30EB\u3092\u51E6\u7406"], ["unicode", "Unicode\u306E\u6587\u5B57\u64CD\u4F5C"], ["fileModules", "\u4EEE\u60F3\u30D5\u30A1\u30A4\u30EB\u304B\u3089\u30E2\u30B8\u30E5\u30FC\u30EB\u3092\u8AAD\u307F\u3001\u8907\u6570\u30D5\u30A1\u30A4\u30EB\u3092\u51E6\u7406"], ["records", "\u6A19\u6E96\u5165\u529B\u304B\u3089\u884C\u3092\u8AAD\u307F\u3001\u30D5\u30A1\u30A4\u30EB\u3078\u4FDD\u5B58"], ["files", "\u30D0\u30A4\u30CA\u30EA\u30D5\u30A1\u30A4\u30EB\u306E\u8AAD\u307F\u66F8\u304D\uFF08\u7A7A\u306E\u5A92\u4F53\u3092\u7528\u610F\uFF09"], ["closures", "\u30AF\u30ED\u30FC\u30B8\u30E3"], ["die", "die \u306B\u3088\u308B\u7D42\u4E86"], ["list", "map\u30FBgrep\u30FBsort"], ["integration", "\u30EC\u30B3\u30FC\u30C9\u306E\u62BD\u51FA\u30FB\u6574\u5217\u30FB\u52A0\u5DE5"], ["listSyntax", "\u30EA\u30B9\u30C8\u4EE3\u5165\u3068\u672B\u5C3E\u30AB\u30F3\u30DE"], ["packages", "package \u3068 our"], ["symbols", "CODE\u767B\u9332\u3068local"], ["objects", "\u30AA\u30D6\u30B8\u30A7\u30AF\u30C8\u3068\u30E1\u30BD\u30C3\u30C9"], ["modules", "\u8907\u6570\u30E2\u30B8\u30E5\u30FC\u30EB\u3068import"], ["accessors", "\u30E2\u30B8\u30E5\u30FC\u30EB\u304B\u3089\u30A2\u30AF\u30BB\u30B5\u3092\u751F\u6210"], ["exceptions", "\u4F8B\u5916\u3092\u6355\u6349\u3057\u3066\u7D99\u7D9A"], ["phases", "\u521D\u671F\u5316\u304B\u3089\u7D42\u4E86\u307E\u3067"], ["diagnostics", "\u547C\u51FA\u5143\u3068\u8A3A\u65AD\u30D5\u30C3\u30AF"], ["basicSyntax", "for\u30FBdo\u30FB\u30B9\u30E9\u30A4\u30B9\u30FB\u7BC4\u56F2\u30FB\u7E70\u308A\u8FD4\u3057"], ["bytes", "\u30D3\u30C3\u30C8\u6F14\u7B97\u3068\u30D0\u30A4\u30C8\u5217"], ["symbolForwarding", "\u30B7\u30F3\u30DC\u30EB\u8868\u3068\u95A2\u6570\u3078\u306E\u8EE2\u9001"], ["inheritance", "\u7D99\u627F\u3068\u5171\u901A\u30E1\u30BD\u30C3\u30C9"], ["autoloadDestroy", "AUTOLOAD\u3068DESTROY"], ["regex", "\u6B63\u898F\u8868\u73FE\u3068\u6355\u6349"], ["stringMatching", "\u7F6E\u63DB\u30FB\u5206\u5272\u30FB\u9023\u7D9A\u7167\u5408"], ["dynamicCode", "\u6587\u5B57\u5217eval\u3068\u52D5\u7684\u30B3\u30FC\u30C9"], ["numbers", "64\u30D3\u30C3\u30C8\u6570\u5024\u3068\u30D0\u30FC\u30B8\u30E7\u30F3"], ["strict", "strict\u3068\u30B3\u30F3\u30D1\u30A4\u30EB\u6642\u306E\u8A2D\u5B9A"], ["warnings", "warnings\u3068\u8B66\u544A\u5236\u5FA1"], ["runtime", "\u53C2\u7167\u30FB\u4E71\u6570\u30FB\u30A8\u30E9\u30FC\u72B6\u614B\u30FB\u5F15\u6570\u8868\u793A"]]) {
          const o = el("option", name);
          o.value = key;
          $("sample").append(o);
        }
        sourceEditor();
        render();
        return;
      }
      if (data.job !== job) return;
      if (data.type === "op-detail") opTooltip.reply(data.ticket, data.detail);
      else if (data.type === "snapshot") {
        result = data.result;
        status = result.status;
        render();
      } else if (data.type === "restored") {
        revealFirstOp = false;
        view = {};
        selectedOp = null;
        lastFollowedOp = null;
        sources = data.sources;
        storageBytes = data.storageBytes;
        stdinBytes = data.stdinBytes;
        $("storage-readonly").checked = data.storageReadOnly;
        selected = 0;
        requestedRamPages = $("ram-pages").value = data.ramPages;
        requestedTstates = $("max-tstates").value = data.maxTstates;
        sourceEditor();
      } else if (data.type === "storage-exported") {
        const url = URL.createObjectURL(new Blob([data.bytes], { type: "application/octet-stream" }));
        const a = el("a");
        a.href = url;
        a.download = "z80perl-storage.bin";
        a.click();
        setTimeout(() => URL.revokeObjectURL(url), 1e3);
      } else if (data.type === "saved") showRecord("z80perl-machine.json", data.saved, "\u6A5F\u68B0\u72B6\u614B \xB7 \u518D\u958B\u53EF\u80FD\u306AJSON", "CPU\u30FB\u7269\u7406\u30E1\u30E2\u30EA\u30FB\u9078\u629E\u30EC\u30B8\u30B9\u30BF\u30FB\u5165\u529B\u3068\u51FA\u529B\u3092\u542B\u307F\u307E\u3059\u3002\u540C\u3058image\u3067\u300C\u6A5F\u68B0\u3092\u5FA9\u5E30\u300D\u304B\u3089\u8AAD\u307F\u8FBC\u3081\u307E\u3059\u3002");
      else if (data.type === "error") {
        status = data.status;
        showError(data.message);
        controls();
      }
    };
    worker.onerror = (e) => {
      status = "error";
      showError(e.message);
      controls();
    };
    worker.postMessage({ type: "init" });
    sourceEditor();
    render();
  }
});

// web/console.mjs
var params = new URLSearchParams(location.search);
if (params.has("deck")) {
  const presentation = new URL(document.getElementById("presentation-url").href);
  presentation.search = location.search;
  presentation.hash = location.hash;
  location.replace(presentation);
} else if (params.has("stage")) {
  const { mountStage: mountStage2 } = await Promise.resolve().then(() => (init_stage3(), stage_exports));
  document.title = "Perl on Z80 \xB7 \u767A\u8868\u7528\u30B3\u30F3\u30BD\u30FC\u30EB";
  document.querySelector('link[rel="stylesheet"]').disabled = true;
  mountStage2(document, { sample: params.get("sample") });
} else {
  await Promise.resolve().then(() => (init_app(), app_exports));
}
//# sourceMappingURL=app.js.map
