"""
MiniC grammar -> FIRST / FOLLOW / LL(1) conflict checker.

usage:  python3 tools/ll1_check.py [original|ll1] [--md]

Grammars are written in plain BNF (EBNF { } and [ ] expanded by hand into helper
nonterminals). Terminals are the TokenType names of lexer/tokens.hpp, so the
documentation matches the code. An empty alternative is epsilon.
"""
import sys

EPS = "ε"
END = "$"


def parse_bnf(text):
    """'A -> x y | z |' ; first rule's LHS is the start symbol. '|' with nothing = epsilon."""
    prods, order = {}, []
    for raw in text.strip().splitlines():
        line = raw.split("#")[0].strip()
        if not line:
            continue
        lhs, rhs = line.split("->")
        lhs = lhs.strip()
        if lhs not in prods:
            prods[lhs] = []
            order.append(lhs)
        for alt in rhs.split("|"):
            syms = alt.split()
            prods[lhs].append(syms)  # [] == epsilon
    return prods, order


# ---------------------------------------------------------------------------
# 1) Grammar exactly as written in docs/grammar.md (Mahla's version), only
#    EBNF -> BNF expanded. No factoring. This is expected to show conflicts.
# ---------------------------------------------------------------------------
ORIGINAL = """
Program      -> Items
Items        -> Item Items |
Item         -> GlobalDecl | FunctionDecl
GlobalDecl   -> VarDecl | ConstDecl
Type         -> KW_INT | KW_BOOL
ReturnType   -> Type | KW_VOID
VarDecl      -> VarDeclCore SEMICOLON
VarDeclCore  -> ScalarVarDecl | ArrayVarDecl
ScalarVarDecl-> Type IDENT OptInit
OptInit      -> ASSIGN Expr |
ArrayVarDecl -> Type IDENT LBRACK INT_LIT RBRACK OptArrInit
OptArrInit   -> ASSIGN ArrayInit |
ConstDecl    -> KW_FINAL Type IDENT ASSIGN Expr SEMICOLON
ArrayInit    -> LBRACE OptElems RBRACE
OptElems     -> Expr ElemTail |
ElemTail     -> COMMA Expr ElemTail |
FunctionDecl -> ReturnType IDENT LPAREN OptParams RPAREN Block
OptParams    -> ParamList |
ParamList    -> Param ParamTail
ParamTail    -> COMMA Param ParamTail |
Param        -> Type IDENT
Block        -> LBRACE StmtList RBRACE
StmtList     -> Statement StmtList |
Statement    -> VarDecl | ConstDecl | AssignStmt | IfStmt | WhileStmt | ForStmt | ReturnStmt | PrintStmt | BreakStmt | ContinueStmt | Block | ExprStmt
AssignStmt   -> LValue ASSIGN Expr SEMICOLON
LValue       -> IDENT OptIndex
OptIndex     -> LBRACK Expr RBRACK |
IfStmt       -> KW_IF LPAREN Expr RPAREN Statement OptElse
OptElse      -> KW_ELSE Statement |
WhileStmt    -> KW_WHILE LPAREN Expr RPAREN Statement
ForStmt      -> KW_FOR LPAREN OptInitF SEMICOLON OptExpr SEMICOLON OptPost RPAREN Statement
OptInitF     -> Init |
Init         -> VarDeclCore | LValue ASSIGN Expr
OptExpr      -> Expr |
OptPost      -> Post |
Post         -> LValue INCREMENT | LValue DECREMENT | LValue ASSIGN Expr
ReturnStmt   -> KW_RETURN OptExpr SEMICOLON
PrintStmt    -> KW_PRINT Expr SEMICOLON
BreakStmt    -> KW_BREAK SEMICOLON
ContinueStmt -> KW_CONTINUE SEMICOLON
ExprStmt     -> Expr SEMICOLON
Expr         -> OrExpr
OrExpr       -> AndExpr OrTail
OrTail       -> KW_OR AndExpr OrTail |
AndExpr      -> EqExpr AndTail
AndTail      -> KW_AND EqExpr AndTail |
EqExpr       -> RelExpr EqTail
EqTail       -> EQ RelExpr EqTail | NEQ RelExpr EqTail |
RelExpr      -> AddExpr RelTail
RelTail      -> LT AddExpr RelTail | GT AddExpr RelTail | LTE AddExpr RelTail | GTE AddExpr RelTail |
AddExpr      -> MulExpr AddTail
AddTail      -> PLUS MulExpr AddTail | MINUS MulExpr AddTail |
MulExpr      -> UnaryExpr MulTail
MulTail      -> MUL UnaryExpr MulTail | DIV UnaryExpr MulTail | MOD UnaryExpr MulTail |
UnaryExpr    -> KW_NOT UnaryExpr | MINUS UnaryExpr | PostfixExpr
PostfixExpr  -> Primary PostTail
PostTail     -> INCREMENT PostTail | DECREMENT PostTail |
Primary      -> INT_LIT | KW_TRUE | KW_FALSE | IDENT | IDENT LPAREN OptArgs RPAREN | IDENT LBRACK Expr RBRACK | LPAREN Expr RPAREN
OptArgs      -> ArgList |
ArgList      -> Expr ArgTail
ArgTail      -> COMMA Expr ArgTail |
"""

# ---------------------------------------------------------------------------
# 2) Implementation grammar: same language (+ the 3 tightenings marked [T]),
#    left-factored so a recursive-descent parser needs only ONE token of
#    lookahead. The single remaining conflict is the dangling else.
#    [T1] if/while/for bodies are EmbeddedStmt (no bare declarations)
#    [T2] for-Init declares only a scalar
#    [T3] Statement-level assignment/expression share ExprOrAssign
# ---------------------------------------------------------------------------
LL1 = """
Program      -> TopList
TopList      -> TopDecl TopList |
TopDecl      -> ConstDecl | KW_VOID IDENT FuncRest | Type IDENT TopRest
TopRest      -> FuncRest | VarRest SEMICOLON
FuncRest     -> LPAREN OptParams RPAREN Block
Type         -> KW_INT | KW_BOOL
VarRest      -> LBRACK INT_LIT RBRACK OptArrInit | OptInit
OptArrInit   -> ASSIGN ArrayInit |
OptInit      -> ASSIGN Expr |
ConstDecl    -> KW_FINAL Type IDENT ASSIGN Expr SEMICOLON
ArrayInit    -> LBRACE OptElems RBRACE
OptElems     -> Expr ElemTail |
ElemTail     -> COMMA Expr ElemTail |
OptParams    -> ParamList |
ParamList    -> Param ParamTail
ParamTail    -> COMMA Param ParamTail |
Param        -> Type IDENT
Block        -> LBRACE StmtList RBRACE
StmtList     -> Statement StmtList |
Statement    -> LocalDecl | EmbeddedStmt
LocalDecl    -> Type IDENT VarRest SEMICOLON | ConstDecl
EmbeddedStmt -> IfStmt | WhileStmt | ForStmt | ReturnStmt | PrintStmt | BreakStmt | ContinueStmt | Block | ExprOrAssign
ExprOrAssign -> Expr AssignTail SEMICOLON
AssignTail   -> ASSIGN Expr |
IfStmt       -> KW_IF LPAREN Expr RPAREN EmbeddedStmt ElsePart
ElsePart     -> KW_ELSE EmbeddedStmt |
WhileStmt    -> KW_WHILE LPAREN Expr RPAREN EmbeddedStmt
ForStmt      -> KW_FOR LPAREN OptInitF SEMICOLON OptExpr SEMICOLON OptPost RPAREN EmbeddedStmt
OptInitF     -> Init |
Init         -> Type IDENT OptInit | IDENT LTail ASSIGN Expr
LTail        -> LBRACK Expr RBRACK |
OptExpr      -> Expr |
OptPost      -> Post |
Post         -> IDENT LTail PostRest
PostRest     -> INCREMENT | DECREMENT | ASSIGN Expr
ReturnStmt   -> KW_RETURN OptExpr SEMICOLON
PrintStmt    -> KW_PRINT Expr SEMICOLON
BreakStmt    -> KW_BREAK SEMICOLON
ContinueStmt -> KW_CONTINUE SEMICOLON
Expr         -> OrExpr
OrExpr       -> AndExpr OrTail
OrTail       -> KW_OR AndExpr OrTail |
AndExpr      -> EqExpr AndTail
AndTail      -> KW_AND EqExpr AndTail |
EqExpr       -> RelExpr EqTail
EqTail       -> EQ RelExpr EqTail | NEQ RelExpr EqTail |
RelExpr      -> AddExpr RelTail
RelTail      -> LT AddExpr RelTail | GT AddExpr RelTail | LTE AddExpr RelTail | GTE AddExpr RelTail |
AddExpr      -> MulExpr AddTail
AddTail      -> PLUS MulExpr AddTail | MINUS MulExpr AddTail |
MulExpr      -> UnaryExpr MulTail
MulTail      -> MUL UnaryExpr MulTail | DIV UnaryExpr MulTail | MOD UnaryExpr MulTail |
UnaryExpr    -> KW_NOT UnaryExpr | MINUS UnaryExpr | PostfixExpr
PostfixExpr  -> Primary PostTail
PostTail     -> INCREMENT PostTail | DECREMENT PostTail |
Primary      -> INT_LIT | KW_TRUE | KW_FALSE | IDENT PrimaryTail | LPAREN Expr RPAREN
PrimaryTail  -> LPAREN OptArgs RPAREN | LBRACK Expr RBRACK |
OptArgs      -> ArgList |
ArgList      -> Expr ArgTail
ArgTail      -> COMMA Expr ArgTail |
"""

# Names that only exist because we expanded EBNF / factored: hidden from the
# "main" tables in the markdown report (they are still checked).
HELPERS_HIDE = set()


def first_of_seq(seq, FIRST, nullable):
    out = set()
    for s in seq:
        out |= FIRST[s] - {EPS}
        if s not in nullable:
            return out, False
    return out, True


def analyse(prods, order):
    nts = set(prods)
    FIRST = {n: set() for n in nts}
    terms = set()
    for alts in prods.values():
        for alt in alts:
            for s in alt:
                if s not in nts:
                    terms.add(s)
    for t in terms:
        FIRST[t] = {t}
    nullable = set()
    changed = True
    while changed:
        changed = False
        for n in nts:
            for alt in prods[n]:
                f, nul = first_of_seq(alt, FIRST, nullable)
                new = set(f)
                if nul:
                    new.add(EPS)
                    if n not in nullable:
                        nullable.add(n)
                        changed = True
                if not new <= FIRST[n]:
                    FIRST[n] |= new
                    changed = True
    FOLLOW = {n: set() for n in nts}
    FOLLOW[order[0]].add(END)
    changed = True
    while changed:
        changed = False
        for n in nts:
            for alt in prods[n]:
                for i, s in enumerate(alt):
                    if s not in nts:
                        continue
                    f, nul = first_of_seq(alt[i + 1:], FIRST, nullable)
                    add = set(f)
                    if nul:
                        add |= FOLLOW[n]
                    if not add <= FOLLOW[s]:
                        FOLLOW[s] |= add
                        changed = True
    # LL(1) conflicts
    conflicts = []
    for n in order:
        alts = prods[n]
        sets = []
        for alt in alts:
            f, nul = first_of_seq(alt, FIRST, nullable)
            sel = set(f)
            if nul:
                sel |= FOLLOW[n]
            sets.append(sel)
        for i in range(len(alts)):
            for j in range(i + 1, len(alts)):
                inter = sets[i] & sets[j]
                if inter:
                    conflicts.append((n, alts[i], alts[j], sorted(inter)))
    return FIRST, FOLLOW, nullable, conflicts


def fmt_alt(a):
    return " ".join(a) if a else EPS


def fmt_set(s):
    return "{ " + ", ".join(sorted(s)) + " }"


def main():
    which = "ll1"
    md = False
    for a in sys.argv[1:]:
        if a == "--md":
            md = True
        elif a in ("original", "ll1"):
            which = a
    text = ORIGINAL if which == "original" else LL1
    prods, order = parse_bnf(text)
    FIRST, FOLLOW, nullable, conflicts = analyse(prods, order)
    nts = [n for n in order]
    if md:
        print("| غیرپایانه | FIRST | FOLLOW |")
        print("|---|---|---|")
        for n in nts:
            f = FIRST[n]
            print(f"| `{n}` | {fmt_set(f)} | {fmt_set(FOLLOW[n])} |")
    else:
        for n in nts:
            print(f"FIRST({n}) = {fmt_set(FIRST[n])}")
            print(f"FOLLOW({n}) = {fmt_set(FOLLOW[n])}")
    print()
    if conflicts:
        print(f"LL(1) CONFLICTS: {len(conflicts)}")
        for n, a, b, inter in conflicts:
            print(f"  [{n}]  '{fmt_alt(a)}'  vs  '{fmt_alt(b)}'  on  {inter}")
    else:
        print("LL(1) CONFLICTS: 0")
    return 0 if not conflicts else 1


if __name__ == "__main__":
    sys.exit(main())
