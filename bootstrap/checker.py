from model import Tok, StructDef
from expressions import check_expr

PRIMS = {"int", "i64", "u64", "bool", "str", "void"}
COPY_TYPES = {"int", "i64", "u64", "bool", "str"}


def expr_uses(e):
    if e is None:
        return set()
    if e.k == "name":
        return {e.v}
    if e.k in ("field", "unary"):
        return expr_uses(e.a)
    if e.k == "bin":
        return expr_uses(e.a) | expr_uses(e.b)
    if e.k == "call":
        out = set()
        for a in e.args:
            out |= expr_uses(a)
        for a in e.named.values():
            out |= expr_uses(a)
        return out
    return set()


def stmt_uses(s):
    out = expr_uses(s.e)
    if s.k == "assign" and s.target and (s.target.k == "field"):
        out |= expr_uses(s.target)
    for x in s.body:
        out |= stmt_uses(x)
    for x in s.alt:
        out |= stmt_uses(x)
    return out


def last_use(stmts, name, after_index):
    last = None
    for i in range(after_index, len(stmts)):
        if name in stmt_uses(stmts[i]):
            last = i
    return last


def path_overlap(a, b):
    m = min(len(a), len(b))
    return a[:m] == b[:m]


class Checker:
    def __init__(self, defs):
        self.structs = {}
        self.funcs = {}
        self.inspect = {"functions": {}}
        for d in defs:
            if isinstance(d, StructDef):
                if d.n in self.structs or d.n in self.funcs:
                    self.err(d.t, f"duplicate definition '{d.n}'")
                self.structs[d.n] = d
            else:
                if d.n in self.funcs or d.n in self.structs:
                    self.err(d.t, f"duplicate definition '{d.n}'")
                self.funcs[d.n] = d

    def err(self, t, msg):
        raise TypeError((t.line, t.column, msg))

    def valid_type(self, ty):
        return (
            ty in PRIMS
            or ty in self.structs
            or (ty.startswith("List[") and ty.endswith("]") and ty[5:-1] != "void" and self.valid_type(ty[5:-1]))
        )

    def run(self):
        if "main" not in self.funcs:
            self.err(Tok("", "", 1, 1), "missing fn main()")
        main = self.funcs["main"]
        if main.ps or main.ret != "void" or main.ret_ref:
            self.err(main.t, "main must be fn main()")
        for s in self.structs.values():
            seen = set()
            for f in s.fields:
                if f.n in seen:
                    self.err(f.t, f"duplicate field '{f.n}' in {s.n}")
                seen.add(f.n)
                if not self.valid_type(f.ty) or f.ty == "void":
                    self.err(f.t, f"unknown/invalid field type '{f.ty}'")
        for f in self.funcs.values():
            for _, ty, _, t in f.ps:
                if not self.valid_type(ty) or ty == "void":
                    self.err(t, f"unknown/invalid parameter type '{ty}'")
            if not self.valid_type(f.ret):
                self.err(f.t, f"unknown return type '{f.ret}'")
            if f.ret_ref and f.ret == "void":
                self.err(f.t, "cannot return ref void")
        for f in self.funcs.values():
            if f.ret_ref:
                f.borrow_sources = self.infer_borrow_sources(f)
        for f in self.funcs.values():
            if f.external:
                continue
            env = {}
            for idx, (n, ty, mode, t) in enumerate(f.ps):
                env[n] = {
                    "ty": ty,
                    "mutable": mode in ("write", "own"),
                    "state": "live",
                    "origin": mode,
                    "is_ref": False,
                    "sources": [],
                    "param_index": idx,
                    "storage": "borrowed" if mode in ("read", "write") else "owned-parameter",
                    "escapes": mode == "own",
                }
            self.inspect["functions"][f.n] = {
                "params": {},
                "locals": {},
                "return": ("ref " if f.ret_ref else "") + f.ret,
            }
            for n, ty, mode, _ in f.ps:
                self.inspect["functions"][f.n]["params"][n] = {
                    "type": ty,
                    "access": mode.upper(),
                    "storage": env[n]["storage"],
                }
            self.block(f.body, env, f, active_borrows={})
        return self

    def infer_borrow_sources(self, f):
        pindex = {n: i for i, (n, _, _, _) in enumerate(f.ps)}
        out = []

        def visit(stmts):
            for s in stmts:
                if s.k == "return" and s.e is not None:
                    root, suffix = self.static_param_path(s.e, pindex)
                    if root is None:
                        self.err(s.e.t, "borrowed return must directly reference a READ/WRITE parameter or its field")
                    mode = f.ps[root][2]
                    if mode == "own":
                        self.err(
                            s.e.t,
                            "cannot return a borrowed view into an OWN parameter; it is destroyed/transferred by the callee",
                        )
                    if not suffix:
                        self.err(
                            s.e.t,
                            "M4 borrowed returns must reference a field (direct parameter refs land with the uniform access ABI)",
                        )
                    item = (root, tuple(suffix))
                    if item not in out:
                        out.append(item)
                visit(s.body)
                visit(s.alt)

        visit(f.body)
        if not out:
            self.err(f.t, f"function '{f.n}' declares ref return but has no borrowed return")
        return out

    def static_param_path(self, e, pindex):
        parts = []
        cur = e
        while cur.k == "field":
            parts.append(cur.v)
            cur = cur.a
        if cur.k == "name" and cur.v in pindex:
            return (pindex[cur.v], list(reversed(parts)))
        return (None, None)

    def field_type(self, ty, field_name, t):
        if ty not in self.structs:
            self.err(t, f"type '{ty}' has no fields")
        for f in self.structs[ty].fields:
            if f.n == field_name:
                return f.ty
        self.err(t, f"unknown field '{field_name}' on {ty}")

    def path_of(self, e, env):
        if e.k == "name":
            if e.v not in env:
                return None
            slot = env[e.v]
            if slot["is_ref"]:
                return list(slot["sources"])
            return [(e.v,)]
        if e.k == "field":
            roots = self.path_of(e.a, env)
            if roots is None:
                return None
            return [p + (e.v,) for p in roots]
        return None

    def root_slot(self, path, env):
        return env[path[0]]

    def expire(self, active, i):
        for name in [n for n, b in active.items() if b.get("expires") is not None and b["expires"] < i]:
            active.pop(name, None)

    def conflicts(self, paths, active):
        hits = []
        for alias, b in active.items():
            for p in paths:
                for q in b["sources"]:
                    if path_overlap(p, q):
                        hits.append((alias, q))
        return hits

    def assert_live_path(self, paths, env, t):
        for p in paths:
            slot = self.root_slot(p, env)
            if slot["state"] != "live":
                self.err(t, f"use of moved value '{p[0]}'")

    def assert_write(self, paths, env, active, t):
        self.assert_live_path(paths, env, t)
        for p in paths:
            slot = self.root_slot(p, env)
            if slot["is_ref"] or not slot["mutable"] or slot["origin"] == "read":
                self.err(t, f"cannot grant WRITE access to read-only '{p[0]}'")
        hits = self.conflicts(paths, active)
        if hits:
            alias, q = hits[0]
            self.err(t, f"WRITE conflicts with live READ view '{alias}' of {'.'.join(q)}")

    def assert_own(self, paths, env, active, t):
        self.assert_live_path(paths, env, t)
        if len(paths) != 1 or len(paths[0]) != 1:
            self.err(t, "OWN currently transfers whole named values, not fields/views")
        p = paths[0]
        slot = self.root_slot(p, env)
        if slot["is_ref"]:
            self.err(t, f"cannot transfer ownership through READ view '{p[0]}'")
        if slot["origin"] == "read":
            self.err(t, f"cannot transfer ownership of READ parameter '{p[0]}'")
        if slot["origin"] == "write":
            self.err(t, f"cannot transfer ownership of WRITE parameter '{p[0]}'")
        hits = self.conflicts(paths, active)
        if hits:
            alias, q = hits[0]
            self.err(t, f"OWN transfer conflicts with live READ view '{alias}' of {'.'.join(q)}")
        slot["state"] = "moved"
        slot["escapes"] = True

    def block(self, stmts, env, func, active_borrows):
        active = {k: dict(v) for k, v in active_borrows.items()}
        for i, s in enumerate(stmts):
            self.expire(active, i)
            if s.k == "assign":
                if s.target.k == "name" and s.target.v not in env:
                    value = check_expr(self, s.e, env, active)
                    want = s.ann or value["ty"]
                    if not self.valid_type(want) or want == "void":
                        self.err(s.t, f"unknown/invalid type '{want}'")
                    if want != value["ty"]:
                        self.err(s.t, f"cannot initialize {want} with {value['ty']}")
                    if value["is_ref"]:
                        if s.mut:
                            self.err(s.t, "borrowed READ views cannot be declared mut")
                        sources = value["sources"]
                        last = last_use(stmts, s.target.v, i + 1)
                        env[s.target.v] = {
                            "ty": want,
                            "mutable": False,
                            "state": "live",
                            "origin": "borrow",
                            "is_ref": True,
                            "sources": sources,
                            "storage": "borrowed-view",
                            "escapes": False,
                        }
                        active[s.target.v] = {"sources": sources, "expires": i if last is None else last}
                        s.declares_ref = True
                        self.inspect["functions"][func.n]["locals"][s.target.v] = {
                            "type": "ref " + want,
                            "authority": "READ",
                            "storage": "borrowed-view",
                            "borrows": [".".join(p) for p in sources],
                            "last_use_stmt": last,
                        }
                    else:
                        env[s.target.v] = {
                            "ty": want,
                            "mutable": s.mut,
                            "state": "live",
                            "origin": "local",
                            "is_ref": False,
                            "sources": [],
                            "storage": self.storage_for_expr(s.e, want),
                            "escapes": False,
                        }
                        self.inspect["functions"][func.n]["locals"][s.target.v] = {
                            "type": want,
                            "authority": "OWN",
                            "mutable": s.mut,
                            "storage": env[s.target.v]["storage"],
                            "escapes": False,
                        }
                else:
                    paths = self.path_of(s.target, env)
                    if not paths:
                        self.err(s.target.t, "assignment target is not writable")
                    self.assert_write(paths, env, active, s.target.t)
                    target_ty = check_expr(self, s.target, env, active)["ty"]
                    value = check_expr(self, s.e, env, active)
                    if value["is_ref"]:
                        self.err(s.e.t, "cannot store a borrowed READ view into owned storage")
                    if target_ty != value["ty"]:
                        self.err(s.t, f"cannot assign {value['ty']} to {target_ty}")
            elif s.k == "expr":
                check_expr(self, s.e, env, active)
            elif s.k == "return":
                if s.e is None:
                    if func.ret != "void":
                        self.err(s.t, f"expected return {func.ret}, got void")
                else:
                    v = check_expr(self, s.e, env, active)
                    if v["ty"] != func.ret:
                        self.err(s.t, f"expected return {func.ret}, got {v['ty']}")
                    if func.ret_ref:
                        s.e.is_ref = True
                    elif v["is_ref"]:
                        self.err(
                            s.e.t, "cannot return borrowed READ view as owned value; copy/construct an owned value"
                        )
            elif s.k == "if":
                cond = check_expr(self, s.e, env, active)
                if cond["ty"] != "bool":
                    self.err(s.e.t, f"if condition must be bool, got {cond['ty']}")
                base = {k: dict(v) for k, v in env.items()}
                yes = self.block(s.body, {k: dict(v) for k, v in base.items()}, func, active)
                no = self.block(s.alt, {k: dict(v) for k, v in base.items()}, func, active) if s.alt else base
                for k in list(env):
                    if yes.get(k, {}).get("state") == "moved" or no.get(k, {}).get("state") == "moved":
                        env[k]["state"] = "moved"
            elif s.k == "while":
                cond = check_expr(self, s.e, env, active)
                if cond["ty"] != "bool":
                    self.err(s.e.t, f"while condition must be bool, got {cond['ty']}")
                body = self.block(s.body, {k: dict(v) for k, v in env.items()}, func, active)
                for k in list(env):
                    if body.get(k, {}).get("state") == "moved":
                        env[k]["state"] = "moved"
            for n, slot in env.items():
                if n in self.inspect["functions"][func.n]["locals"] and slot.get("escapes"):
                    self.inspect["functions"][func.n]["locals"][n]["escapes"] = True
        return env

    def storage_for_expr(self, e, ty):
        if e.k == "str":
            return "static"
        if e.k == "call" and e.v in self.structs:
            return "stack (aggregate)"
        if ty in COPY_TYPES:
            return "stack/register candidate"
        if ty == "str":
            return "compiler-chosen string storage"
        if ty in self.structs:
            return "stack/caller-slot candidate"
        return "compiler-chosen"
