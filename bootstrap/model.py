from dataclasses import dataclass, field


@dataclass
class Tok:
    k: str
    v: str
    line: int
    column: int


@dataclass
class Expr:
    k: str
    v: object = None
    a: object = None
    b: object = None
    args: list = field(default_factory=list)
    named: dict = field(default_factory=dict)
    t: Tok = None
    ty: str = None
    is_ref: bool = False


@dataclass
class Stmt:
    k: str
    target: object = None
    e: object = None
    body: list = field(default_factory=list)
    alt: list = field(default_factory=list)
    t: Tok = None
    mut: bool = False
    ann: str = None
    declares_ref: bool = False


@dataclass
class FieldDef:
    n: str
    ty: str
    t: Tok


@dataclass
class StructDef:
    n: str
    fields: list
    t: Tok


@dataclass
class FuncDef:
    n: str
    ps: list
    ret: str
    ret_ref: bool
    body: list
    t: Tok
    external: bool = False
    borrow_sources: list = field(default_factory=list)
