import re
from model import Tok, Expr, Stmt, FieldDef, StructDef, FuncDef


def lex(src):
    pattern = re.compile(
        r'\s+|//[^\n]*|"(?:[^"\\\n]|\\[nrt0"\\])*"|[A-Za-z_][A-Za-z_0-9]*|[0-9]+|->|==|!=|<=|>=|&&|\|\||[(){}\[\];,:.=+*/%<>!\-]'
    )
    tokens = []
    pos = 0
    line = 1
    column = 1
    while pos < len(src):
        match = pattern.match(src, pos)
        if not match:
            raise SyntaxError((line, column, "invalid token or string escape"))
        value = match.group()
        if not value.isspace() and not value.startswith("//"):
            kind = value
            if value[0] == '"':
                kind = "STR"
            elif value[0].isdigit():
                kind = "INT"
            elif value[0].isalpha() or value[0] == "_":
                kind = "ID"
            tokens.append(Tok(kind, value, line, column))
        lines = value.count("\n")
        line += lines
        column = len(value.rsplit("\n", 1)[-1]) + 1 if lines else column + len(value)
        pos = match.end()
    tokens.append(Tok("EOF", "", line, column))
    return tokens


class Parser:
    def __init__(self, tokens):
        self.tokens = tokens
        self.i = 0

    @property
    def q(self):
        return self.tokens[self.i]

    def eat(self, value):
        if self.q.v == value or self.q.k == value:
            token = self.q
            self.i += 1
            return token
        return None

    def need(self, value):
        token = self.eat(value)
        if not token:
            self.err(self.q, f"expected '{value}', got '{self.q.v}'")
        return token

    def err(self, token, message):
        raise SyntaxError((token.line, token.column, message))

    def typ(self):
        name = self.need("ID").v
        if self.eat("["):
            name += "[" + self.typ()
            self.need("]")
            name += "]"
        return name

    def prog(self):
        definitions = []
        while self.q.k != "EOF":
            external = bool(self.eat("extern"))
            if self.eat("struct"):
                if external:
                    self.err(self.q, "extern requires fn")
                name = self.need("ID")
                self.need("{")
                fields = []
                while not self.eat("}"):
                    field = self.need("ID")
                    self.need(":")
                    fields.append(FieldDef(field.v, self.typ(), field))
                    self.need(";")
                definitions.append(StructDef(name.v, fields, name))
            else:
                self.need("fn")
                name = self.need("ID")
                self.need("(")
                params = []
                while not self.eat(")"):
                    param = self.need("ID")
                    self.need(":")
                    mode = "read"
                    if self.eat("write"):
                        mode = "write"
                    elif self.eat("own"):
                        mode = "own"
                    params.append((param.v, self.typ(), mode, param))
                    if self.eat(")"):
                        break
                    self.need(",")
                result = "void"
                ref = False
                if self.eat("->"):
                    ref = bool(self.eat("ref"))
                    result = self.typ()
                if external:
                    self.need(";")
                    body = []
                else:
                    body = self.block()
                definitions.append(FuncDef(name.v, params, result, ref, body, name, external))
        return definitions

    def block(self):
        self.need("{")
        statements = []
        while not self.eat("}"):
            if self.q.k == "EOF":
                self.err(self.q, "unterminated block")
            statements.append(self.stmt())
        return statements

    def stmt(self):
        token = self.q
        if self.eat("return"):
            value = None if self.q.v == ";" else self.expr()
            self.need(";")
            return Stmt("return", e=value, t=token)
        if self.eat("if"):
            condition = self.expr()
            body = self.block()
            other = []
            if self.eat("else"):
                other = [self.stmt()] if self.q.v == "if" else self.block()
            return Stmt("if", e=condition, body=body, alt=other, t=token)
        if self.eat("while"):
            return Stmt("while", e=self.expr(), body=self.block(), t=token)
        mutable = bool(self.eat("mut"))
        first = self.expr()
        annotation = None
        if self.eat(":"):
            annotation = self.typ()
        if self.eat("="):
            if first.k not in ("name", "field"):
                self.err(token, "invalid assignment target")
            value = self.expr()
            self.need(";")
            return Stmt("assign", target=first, e=value, t=token, mut=mutable, ann=annotation)
        if mutable or annotation:
            self.err(token, "declaration requires an initializer")
        self.need(";")
        return Stmt("expr", e=first, t=token)

    def expr(self, precedence=0):
        token = self.q
        if self.eat("!") or self.eat("-"):
            value = Expr("unary", token.v, a=self.expr(50), t=token)
        elif self.eat("INT"):
            value = Expr("int", int(token.v), t=token)
        elif self.eat("STR"):
            value = Expr("str", token.v, t=token)
        elif self.eat("true") or self.eat("false"):
            value = Expr("bool", token.v == "true", t=token)
        elif self.eat("("):
            value = self.expr()
            self.need(")")
        else:
            name = self.need("ID").v
            if self.eat("["):
                name += "[" + self.typ() + "]"
                self.need("]")
            if self.eat("("):
                args = []
                named = {}
                while not self.eat(")"):
                    if self.q.k == "ID" and self.tokens[self.i + 1].v == "=":
                        key = self.need("ID").v
                        self.need("=")
                        if key in named:
                            self.err(token, "duplicate named field")
                        named[key] = self.expr()
                    else:
                        args.append(self.expr())
                    if self.eat(")"):
                        break
                    self.need(",")
                value = Expr("call", name, args=args, named=named, t=token)
            else:
                value = Expr("name", name, t=token)
        while self.eat("."):
            field = self.need("ID")
            value = Expr("field", field.v, a=value, t=field)
        levels = {
            "||": 5,
            "&&": 6,
            "==": 10,
            "!=": 10,
            "<": 15,
            "<=": 15,
            ">": 15,
            ">=": 15,
            "+": 20,
            "-": 20,
            "*": 30,
            "/": 30,
            "%": 30,
        }
        while self.q.v in levels and levels[self.q.v] >= precedence:
            operator = self.q
            self.i += 1
            right = self.expr(levels[operator.v] + 1)
            value = Expr("bin", operator.v, value, right, t=operator)
        return value
