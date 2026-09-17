def check_expr(self, e, env, active):
    if e.k == "int":
        if e.v > 9223372036854775807:
            self.err(e.t, "integer literal exceeds signed 64-bit range")
        e.ty = "int"
        e.is_ref = False
        return {"ty": "int", "is_ref": False, "sources": []}
    if e.k == "str":
        e.ty = "str"
        e.is_ref = False
        return {"ty": "str", "is_ref": False, "sources": []}
    if e.k == "bool":
        e.ty = "bool"
        e.is_ref = False
        return {"ty": "bool", "is_ref": False, "sources": []}
    if e.k == "name":
        if e.v not in env:
            self.err(e.t, f"unknown variable '{e.v}'")
        slot = env[e.v]
        if slot["state"] != "live":
            self.err(e.t, f"use of moved value '{e.v}'")
        e.ty = slot["ty"]
        e.is_ref = slot["is_ref"]
        return {"ty": e.ty, "is_ref": slot["is_ref"], "sources": list(slot["sources"])}
    if e.k == "field":
        base = check_expr(self, e.a, env, active)
        e.ty = self.field_type(base["ty"], e.v, e.t)
        e.is_ref = False
        return {"ty": e.ty, "is_ref": False, "sources": []}
    if e.k == "unary":
        value = check_expr(self, e.a, env, active)
        e.ty = "bool" if e.v == "!" else "int"
        if value["ty"] != e.ty:
            self.err(e.t, "invalid unary operand")
        return {"ty": e.ty, "is_ref": False, "sources": []}
    if e.k == "bin":
        a = check_expr(self, e.a, env, active)
        b = check_expr(self, e.b, env, active)
        if e.v == "+" and a["ty"] == b["ty"] == "str":
            e.ty = "str"
        elif e.v in ("&&", "||"):
            if a["ty"] != "bool" or b["ty"] != "bool":
                self.err(e.t, "logical operators require bool operands")
            e.ty = "bool"
        elif e.v in "+-*/%":
            if a["ty"] != "int" or b["ty"] != "int":
                self.err(e.t, f"'{e.v}' requires int operands")
            e.ty = "int"
        elif e.v in ("<", "<=", ">", ">="):
            if a["ty"] != "int" or b["ty"] != "int":
                self.err(e.t, "ordered comparison requires ints")
            e.ty = "bool"
        else:
            if a["ty"] != b["ty"]:
                self.err(e.t, f"cannot compare {a['ty']} and {b['ty']}")
            e.ty = "bool"
        e.is_ref = False
        return {"ty": e.ty, "is_ref": False, "sources": []}
    if e.k == "call":
        if e.v.startswith("List["):
            if not self.valid_type(e.v) or e.args or e.named:
                self.err(e.t, "List construction takes no arguments")
            e.ty = e.v
            return {"ty": e.ty, "is_ref": False, "sources": []}
        if e.v in ("list_len", "list_get", "list_push", "list_set", "list_pop"):
            count = {"list_len": 1, "list_get": 2, "list_push": 2, "list_set": 3, "list_pop": 1}[e.v]
            if len(e.args) != count or e.named:
                self.err(e.t, f"{e.v} expects {count} arguments")
            values = [check_expr(self, a, env, active) for a in e.args]
            typ = values[0]["ty"]
            if not typ.startswith("List["):
                self.err(e.t, "expected List argument")
            item = typ[5:-1]
            if e.v in ("list_get", "list_set") and values[1]["ty"] != "int":
                self.err(e.t, "list index must be int")
            if e.v in ("list_push", "list_set") and values[-1]["ty"] != item:
                self.err(e.t, "incorrect list element type")
            if e.v in ("list_push", "list_set", "list_pop"):
                paths = self.path_of(e.args[0], env)
                if not paths:
                    self.err(e.t, "list mutation requires writable storage")
                self.assert_write(paths, env, active, e.t)
            e.ty = {"list_len": "int", "list_get": item, "list_push": "void", "list_set": "void", "list_pop": "void"}[
                e.v
            ]
            return {"ty": e.ty, "is_ref": False, "sources": []}
        if e.v in self.structs:
            if e.args:
                self.err(e.t, f"{e.v} construction requires named fields")
            sd = self.structs[e.v]
            expected = {f.n: f for f in sd.fields}
            for k in e.named:
                if k not in expected:
                    self.err(e.t, f"unknown field '{k}' for {e.v}")
            missing = [f.n for f in sd.fields if f.n not in e.named]
            if missing:
                self.err(e.t, f"missing field(s) for {e.v}: {', '.join(missing)}")
            for f in sd.fields:
                v = check_expr(self, e.named[f.n], env, active)
                if v["is_ref"]:
                    self.err(e.named[f.n].t, f"cannot store borrowed READ view in owned field '{f.n}'")
                if v["ty"] != f.ty:
                    self.err(e.named[f.n].t, f"field '{f.n}' expects {f.ty}, got {v['ty']}")
            e.ty = e.v
            e.is_ref = False
            return {"ty": e.ty, "is_ref": False, "sources": []}
        if e.named:
            self.err(e.t, "named arguments are currently reserved for struct construction")
        if e.v == "print":
            if len(e.args) != 1:
                self.err(e.t, "print expects one value")
            v = check_expr(self, e.args[0], env, active)
            if v["ty"] not in ("str", "bool", "int", "i64"):
                self.err(e.t, f"print does not yet support {v['ty']}")
            e.ty = "void"
            e.is_ref = False
            return {"ty": "void", "is_ref": False, "sources": []}
        if e.v not in self.funcs:
            self.err(e.t, f"unknown function '{e.v}'")
        f = self.funcs[e.v]
        if len(e.args) != len(f.ps):
            self.err(e.t, f"'{e.v}' expects {len(f.ps)} args, got {len(e.args)}")
        arg_paths = []
        for a, (pn, want, mode, _) in zip(e.args, f.ps):
            got = check_expr(self, a, env, active)
            if got["ty"] != want:
                self.err(a.t, f"expected {want}, got {got['ty']}")
            paths = self.path_of(a, env)
            arg_paths.append(paths)
            if mode == "read":
                if paths:
                    self.assert_live_path(paths, env, a.t)
            elif mode == "write":
                if not paths:
                    self.err(a.t, f"WRITE argument '{pn}' requires a writable value/field")
                self.assert_write(paths, env, active, a.t)
            elif mode == "own":
                if not paths:
                    self.err(a.t, f"OWN argument '{pn}' requires a named owned value")
                self.assert_own(paths, env, active, a.t)
        e.ty = f.ret
        e.is_ref = f.ret_ref
        sources = []
        if f.ret_ref:
            for pi, suffix in f.borrow_sources:
                actual = arg_paths[pi]
                if not actual:
                    self.err(e.args[pi].t, f"borrowed return from '{f.n}' requires addressable argument")
                for p in actual:
                    sources.append(p + tuple(suffix))
            e.borrow_sources = sources
        return {"ty": e.ty, "is_ref": e.is_ref, "sources": sources}
    self.err(e.t, f"internal: unknown expr {e.k}")
