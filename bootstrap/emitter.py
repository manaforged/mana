import json


def ctype(name):
    if name.startswith("List["):
        return "std::vector<" + ctype(name[5:-1]) + ">"
    return {
        "int": "int64_t",
        "i64": "int64_t",
        "u64": "uint64_t",
        "str": "std::string",
        "bool": "bool",
        "void": "void",
    }.get(name, "mana_type_" + name)


def signature(function):
    params = []
    for name, typ, mode, _ in function.ps:
        native = ctype(typ)
        if mode == "write":
            native += "&"
        elif mode == "read" and typ not in ("int", "i64", "u64", "bool"):
            native = "const " + native + "&"
        params.append(native + " v_" + name)
    result = ctype(function.ret)
    if function.ret_ref:
        result = "const " + result + "&"
    return result + " mana_fn_" + function.n + "(" + ",".join(params) + ")"


class Emitter:
    def __init__(self, checker):
        self.checker = checker

    def expr(self, expression):
        kind = expression.k
        if kind == "int":
            return "int64_t{" + str(expression.v) + "}"
        if kind == "bool":
            return "true" if expression.v else "false"
        if kind == "str":
            return expression.v + "s"
        if kind == "name":
            return "v_" + expression.v
        if kind == "field":
            return "(" + self.expr(expression.a) + ")." + "v_" + expression.v
        if kind == "unary":
            if expression.v == "-":
                return "mana_neg(" + self.expr(expression.a) + ")"
            return "(!" + self.expr(expression.a) + ")"
        if kind == "bin":
            left, right = self.expr(expression.a), self.expr(expression.b)
            if expression.v in ("&&", "||"):
                return "(" + left + expression.v + right + ")"
            operators = {"+": "add", "-": "sub", "*": "mul", "/": "div", "%": "rem"}
            if expression.v in operators:
                operation = "mana_" + operators[expression.v] + "(mana_left,mana_right)"
            else:
                operation = "(mana_left" + expression.v + "mana_right)"
            return (
                "([&](){"
                + ctype(expression.a.ty)
                + " mana_left="
                + left
                + ";"
                + ctype(expression.b.ty)
                + " mana_right="
                + right
                + ";return "
                + operation
                + ";}())"
            )
        name = expression.v
        if name.startswith("List["):
            return ctype(name) + "{}"
        if name in self.checker.structs:
            fields = self.checker.structs[name].fields
            return ctype(name) + "{" + ",".join(self.expr(expression.named[f.n]) for f in fields) + "}"
        args = [self.expr(arg) for arg in expression.args]
        if name in self.checker.funcs:
            for index, param in enumerate(self.checker.funcs[name].ps):
                if param[2] == "own":
                    args[index] = "std::move(" + args[index] + ")"
        return "mana_fn_" + name + "(" + ",".join(args) + ")"

    def block(self, statements, known):
        output = []
        for statement in statements:
            if statement.k == "assign":
                target = self.expr(statement.target)
                if statement.target.k == "name" and statement.target.v not in known:
                    known.add(statement.target.v)
                    typ = ctype(statement.ann or statement.e.ty)
                    if statement.declares_ref:
                        typ = "const " + typ + "&"
                    elif not statement.mut:
                        typ = "const " + typ
                    output.append(typ + " " + target + "=" + self.expr(statement.e) + ";")
                else:
                    output.append(target + "=" + self.expr(statement.e) + ";")
            elif statement.k == "expr":
                output.append(self.expr(statement.e) + ";")
            elif statement.k == "return":
                output.append("return" + (" " + self.expr(statement.e) if statement.e else "") + ";")
            elif statement.k == "if":
                output.append("if(" + self.expr(statement.e) + "){" + self.block(statement.body, set(known)) + "}")
                if statement.alt:
                    output.append("else{" + self.block(statement.alt, set(known)) + "}")
            elif statement.k == "while":
                output.append("while(" + self.expr(statement.e) + "){" + self.block(statement.body, set(known)) + "}")
        return "".join(output)

    def emit(self, root):
        output = ["#define MANA_SYSROOT " + json.dumps(str(root)), '#include "native.hpp"']
        remaining = dict(self.checker.structs)
        while remaining:
            ready = [s for s in remaining.values() if all(f.ty not in remaining for f in s.fields)]
            if not ready:
                raise ValueError("recursive inline struct layout")
            for struct in ready:
                output.append(
                    "struct "
                    + ctype(struct.n)
                    + "{"
                    + "".join(ctype(f.ty) + " v_" + f.n + ";" for f in struct.fields)
                    + "};"
                )
                del remaining[struct.n]
        for function in self.checker.funcs.values():
            if not function.external:
                output.append(signature(function) + ";")
        for function in self.checker.funcs.values():
            if not function.external:
                output.append(signature(function) + "{" + self.block(function.body, {p[0] for p in function.ps}) + "}")
        output.append("int main(int argc,char** argv){return mana_start(argc,argv,mana_fn_main);}")
        return "\n".join(output) + "\n"
