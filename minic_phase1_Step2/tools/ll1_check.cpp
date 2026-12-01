#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <sstream>
#include <algorithm>

using namespace std;

const string EPS = "ε";
const string END = "$";

using Productions = map<string, vector<vector<string>>>;

struct Grammar {
    Productions prods;
    vector<string> order;
};

vector<string> split(const string& text, char delimiter) {
    vector<string> parts;
    string part;
    stringstream ss(text);
    while (getline(ss, part, delimiter))
        parts.push_back(part);
    // Preserve a trailing empty alternative (epsilon).
    if (!text.empty() && text.back() == delimiter)
        parts.push_back("");
    return parts;
}

vector<string> splitWords(const string& text) {
    vector<string> words;
    istringstream iss(text);
    string word;
    while (iss >> word)
        words.push_back(word);
    return words;
}

string trim(const string& s) {
    size_t first = s.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

Grammar parseBNF(const string& text) {
    Grammar grammar;
    istringstream lines(text);
    string raw;

    while (getline(lines, raw)) {
        size_t comment = raw.find('#');
        if (comment != string::npos)
            raw = raw.substr(0, comment);
        raw = trim(raw);
        if (raw.empty()) continue;

        size_t arrow = raw.find("->");
        if (arrow == string::npos) continue;

        string lhs = trim(raw.substr(0, arrow));
        string rhs = trim(raw.substr(arrow + 2));

        if (!grammar.prods.count(lhs)) {
            grammar.prods[lhs] = {};
            grammar.order.push_back(lhs);
        }

        for (const string& alt : split(rhs, '|'))
            grammar.prods[lhs].push_back(splitWords(alt)); // empty vector = epsilon
    }
    return grammar;
}

const string ORIGINAL = R"GRAM(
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
)GRAM";

const string LL1 = R"GRAM(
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
)GRAM";

pair<set<string>, bool> firstOfSequence(
    const vector<string>& seq,
    const map<string, set<string>>& FIRST,
    const set<string>& nullable
) {
    set<string> result;
    for (const string& symbol : seq) {
        auto it = FIRST.find(symbol);
        if (it != FIRST.end()) {
            for (const string& x : it->second)
                if (x != EPS) result.insert(x);
        }
        if (!nullable.count(symbol))
            return {result, false};
    }
    return {result, true};
}

struct Conflict {
    string nonterminal;
    vector<string> firstAlt, secondAlt;
    vector<string> intersection;
};

struct Analysis {
    map<string, set<string>> FIRST, FOLLOW;
    set<string> nullable;
    vector<Conflict> conflicts;
};

Analysis analyse(const Grammar& grammar) {
    Analysis result;
    set<string> nts;
    for (const auto& entry : grammar.prods)
        nts.insert(entry.first);

    for (const string& nt : nts)
        result.FIRST[nt] = {};

    set<string> terminals;
    for (const auto& entry : grammar.prods) {
        for (const auto& alt : entry.second) {
            for (const string& symbol : alt)
                if (!nts.count(symbol)) terminals.insert(symbol);
        }
    }
    for (const string& terminal : terminals)
        result.FIRST[terminal] = {terminal};

    bool changed = true;
    while (changed) {
        changed = false;
        for (const string& nt : nts) {
            for (const auto& alt : grammar.prods.at(nt)) {
                auto [f, isNullable] = firstOfSequence(alt, result.FIRST, result.nullable);
                set<string> additions = f;
                if (isNullable) {
                    additions.insert(EPS);
                    if (!result.nullable.count(nt)) {
                        result.nullable.insert(nt);
                        changed = true;
                    }
                }
                for (const string& x : additions)
                    if (!result.FIRST[nt].count(x)) {
                        result.FIRST[nt].insert(x);
                        changed = true;
                    }
            }
        }
    }

    for (const string& nt : nts)
        result.FOLLOW[nt] = {};
    if (!grammar.order.empty())
        result.FOLLOW[grammar.order.front()].insert(END);

    changed = true;
    while (changed) {
        changed = false;
        for (const string& nt : nts) {
            for (const auto& alt : grammar.prods.at(nt)) {
                for (size_t i = 0; i < alt.size(); ++i) {
                    const string& symbol = alt[i];
                    if (!nts.count(symbol)) continue;

                    vector<string> suffix(alt.begin() + static_cast<long>(i + 1), alt.end());
                    auto [f, isNullable] = firstOfSequence(suffix, result.FIRST, result.nullable);
                    set<string> additions = f;
                    if (isNullable)
                        additions.insert(result.FOLLOW[nt].begin(), result.FOLLOW[nt].end());

                    for (const string& x : additions)
                        if (!result.FOLLOW[symbol].count(x)) {
                            result.FOLLOW[symbol].insert(x);
                            changed = true;
                        }
                }
            }
        }
    }

    for (const string& nt : grammar.order) {
        const auto& alternatives = grammar.prods.at(nt);
        vector<set<string>> selectionSets;

        for (const auto& alt : alternatives) {
            auto [f, isNullable] = firstOfSequence(alt, result.FIRST, result.nullable);
            set<string> selection = f;
            if (isNullable)
                selection.insert(result.FOLLOW[nt].begin(), result.FOLLOW[nt].end());
            selectionSets.push_back(selection);
        }

        for (size_t i = 0; i < alternatives.size(); ++i) {
            for (size_t j = i + 1; j < alternatives.size(); ++j) {
                vector<string> inter;
                set_intersection(
                    selectionSets[i].begin(), selectionSets[i].end(),
                    selectionSets[j].begin(), selectionSets[j].end(),
                    back_inserter(inter)
                );
                if (!inter.empty())
                    result.conflicts.push_back({nt, alternatives[i], alternatives[j], inter});
            }
        }
    }
    return result;
}

string formatAlternative(const vector<string>& alt) {
    if (alt.empty()) return EPS;
    string output;
    for (size_t i = 0; i < alt.size(); ++i) {
        if (i) output += " ";
        output += alt[i];
    }
    return output;
}

string formatSet(const set<string>& values) {
    string output = "{ ";
    bool first = true;
    for (const string& value : values) {
        if (!first) output += ", ";
        output += value;
        first = false;
    }
    output += " }";
    return output;
}

string formatList(const vector<string>& values) {
    string output = "[";
    for (size_t i = 0; i < values.size(); ++i) {
        if (i) output += ", ";
        output += "'" + values[i] + "'";
    }
    output += "]";
    return output;
}

int main(int argc, char* argv[]) {
    string which = "ll1";
    bool md = false;

    for (int i = 1; i < argc; ++i) {
        string arg = argv[i];
        if (arg == "--md")
            md = true;
        else if (arg == "original" || arg == "ll1")
            which = arg;
    }

    Grammar grammar = parseBNF(which == "original" ? ORIGINAL : LL1);
    Analysis analysis = analyse(grammar);

    if (md) {
        cout << "| غیرپایانه | FIRST | FOLLOW |\n";
        cout << "|---|---|---|\n";
        for (const string& nt : grammar.order)
            cout << "| `" << nt << "` | " << formatSet(analysis.FIRST[nt])
                 << " | " << formatSet(analysis.FOLLOW[nt]) << " |\n";
    } else {
        for (const string& nt : grammar.order) {
            cout << "FIRST(" << nt << ") = " << formatSet(analysis.FIRST[nt]) << "\n";
            cout << "FOLLOW(" << nt << ") = " << formatSet(analysis.FOLLOW[nt]) << "\n";
        }
    }

    cout << "\n";
    if (!analysis.conflicts.empty()) {
        cout << "LL(1) CONFLICTS: " << analysis.conflicts.size() << "\n";
        for (const Conflict& c : analysis.conflicts) {
            cout << "  [" << c.nonterminal << "]  '"
                 << formatAlternative(c.firstAlt) << "'  vs  '"
                 << formatAlternative(c.secondAlt) << "'  on "
                 << formatList(c.intersection) << "\n";
        }
    } else {
        cout << "LL(1) CONFLICTS: 0\n";
    }

    return analysis.conflicts.empty() ? 0 : 1;
}
