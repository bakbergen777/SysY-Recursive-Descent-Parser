// =====================================================================
// LAB 2 - SYNTAX ANALYSIS (Subset of SysY Language)
// Author : Bakbergen Amir
// ID     : 202469990559
// File   : parser.cpp
// Purpose: A recursive-descent parser that recognizes a subset of the
//          SysY language containing:
//             - assignment statements
//             - if statements
//             - if ... else statements
//          The parser reads a source program from standard input (or
//          from a file given as the first command-line argument),
//          tokenizes it, and then performs syntax analysis by directly
//          implementing the EBNF grammar shown in the lab report.
//
// Build  : g++ -std=c++17 -O2 -Wall -o parser parser.cpp
// Usage  : ./parser  <  test.sy
//          ./parser test.sy
// =====================================================================

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cctype>
#include <cstdlib>
#include <unordered_set>

// ---------------------------------------------------------------------
// 1. TOKEN DEFINITIONS
// ---------------------------------------------------------------------
enum class TokenType {
    // literals / identifiers
    IDENT, INT_CONST, FLOAT_CONST,
    // keywords
    KW_IF, KW_ELSE, KW_INT, KW_FLOAT, KW_VOID,
    KW_WHILE, KW_BREAK, KW_CONTINUE, KW_RETURN, KW_CONST,
    // operators / punctuation
    ASSIGN,             // =
    PLUS, MINUS, STAR, SLASH, PERCENT,
    EQ, NEQ, LT, GT, LEQ, GEQ,
    AND, OR, NOT,
    LPAREN, RPAREN, LBRACE, RBRACE, LBRACK, RBRACK,
    SEMI, COMMA,
    // end of file
    END_OF_FILE
};

struct Token {
    TokenType type;
    std::string lexeme;
    int line;
    int col;
};

static const std::unordered_set<std::string> KEYWORDS = {
    "if","else","int","float","void","while",
    "break","continue","return","const"
};

// ---------------------------------------------------------------------
// 2. LEXER (Scanner)
// ---------------------------------------------------------------------
class Lexer {
public:
    explicit Lexer(const std::string& src) : src_(src) {}

    std::vector<Token> tokenize() {
        std::vector<Token> tokens;
        while (pos_ < src_.size()) {
            skipWhitespaceAndComments();
            if (pos_ >= src_.size()) break;
            char c = src_[pos_];

            if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
                tokens.push_back(readIdentifierOrKeyword());
            } else if (std::isdigit(static_cast<unsigned char>(c))) {
                tokens.push_back(readNumber());
            } else {
                tokens.push_back(readOperatorOrPunct());
            }
        }
        tokens.push_back({TokenType::END_OF_FILE, "<EOF>", line_, col_});
        return tokens;
    }

private:
    const std::string& src_;
    size_t pos_ = 0;
    int line_ = 1, col_ = 1;

    char peek(size_t off = 0) const {
        return (pos_ + off < src_.size()) ? src_[pos_ + off] : '\0';
    }

    void advance() {
        if (pos_ < src_.size()) {
            if (src_[pos_] == '\n') { line_++; col_ = 1; }
            else                    { col_++; }
            pos_++;
        }
    }

    void skipWhitespaceAndComments() {
        while (pos_ < src_.size()) {
            char c = src_[pos_];
            if (std::isspace(static_cast<unsigned char>(c))) {
                advance();
            } else if (c == '/' && peek(1) == '/') {           // line comment
                while (pos_ < src_.size() && src_[pos_] != '\n') advance();
            } else if (c == '/' && peek(1) == '*') {           // block comment
                advance(); advance();
                while (pos_ < src_.size() &&
                       !(src_[pos_] == '*' && peek(1) == '/')) advance();
                if (pos_ < src_.size()) { advance(); advance(); }
            } else {
                break;
            }
        }
    }

    Token readIdentifierOrKeyword() {
        int sl = line_, sc = col_;
        size_t start = pos_;
        while (pos_ < src_.size() &&
               (std::isalnum(static_cast<unsigned char>(src_[pos_])) ||
                src_[pos_] == '_')) {
            advance();
        }
        std::string lex = src_.substr(start, pos_ - start);
        TokenType t = TokenType::IDENT;
        if (KEYWORDS.count(lex)) {
            if      (lex == "if")       t = TokenType::KW_IF;
            else if (lex == "else")     t = TokenType::KW_ELSE;
            else if (lex == "int")      t = TokenType::KW_INT;
            else if (lex == "float")    t = TokenType::KW_FLOAT;
            else if (lex == "void")     t = TokenType::KW_VOID;
            else if (lex == "while")    t = TokenType::KW_WHILE;
            else if (lex == "break")    t = TokenType::KW_BREAK;
            else if (lex == "continue") t = TokenType::KW_CONTINUE;
            else if (lex == "return")   t = TokenType::KW_RETURN;
            else if (lex == "const")    t = TokenType::KW_CONST;
        }
        return {t, lex, sl, sc};
    }

    Token readNumber() {
        int sl = line_, sc = col_;
        size_t start = pos_;
        bool isFloat = false;

        // hex / oct / dec
        if (src_[pos_] == '0' && (peek(1) == 'x' || peek(1) == 'X')) {
            advance(); advance();
            while (pos_ < src_.size() &&
                   std::isxdigit(static_cast<unsigned char>(src_[pos_]))) advance();
        } else {
            while (pos_ < src_.size() &&
                   std::isdigit(static_cast<unsigned char>(src_[pos_]))) advance();
            if (pos_ < src_.size() && src_[pos_] == '.') {
                isFloat = true;
                advance();
                while (pos_ < src_.size() &&
                       std::isdigit(static_cast<unsigned char>(src_[pos_]))) advance();
            }
            if (pos_ < src_.size() && (src_[pos_] == 'e' || src_[pos_] == 'E')) {
                isFloat = true;
                advance();
                if (pos_ < src_.size() && (src_[pos_] == '+' || src_[pos_] == '-')) advance();
                while (pos_ < src_.size() &&
                       std::isdigit(static_cast<unsigned char>(src_[pos_]))) advance();
            }
        }
        std::string lex = src_.substr(start, pos_ - start);
        return {isFloat ? TokenType::FLOAT_CONST : TokenType::INT_CONST,
                lex, sl, sc};
    }

    Token readOperatorOrPunct() {
        int sl = line_, sc = col_;
        char c = src_[pos_];
        char n = peek(1);
        auto make2 = [&](TokenType t, const std::string& s) {
            advance(); advance();
            return Token{t, s, sl, sc};
        };
        auto make1 = [&](TokenType t, const std::string& s) {
            advance();
            return Token{t, s, sl, sc};
        };
        switch (c) {
            case '=': return (n == '=') ? make2(TokenType::EQ , "==") : make1(TokenType::ASSIGN, "=");
            case '!': return (n == '=') ? make2(TokenType::NEQ, "!=") : make1(TokenType::NOT,    "!");
            case '<': return (n == '=') ? make2(TokenType::LEQ, "<=") : make1(TokenType::LT,     "<");
            case '>': return (n == '=') ? make2(TokenType::GEQ, ">=") : make1(TokenType::GT,     ">");
            case '&': if (n == '&') return make2(TokenType::AND, "&&"); break;
            case '|': if (n == '|') return make2(TokenType::OR , "||"); break;
            case '+': return make1(TokenType::PLUS,    "+");
            case '-': return make1(TokenType::MINUS,   "-");
            case '*': return make1(TokenType::STAR,    "*");
            case '/': return make1(TokenType::SLASH,   "/");
            case '%': return make1(TokenType::PERCENT, "%");
            case '(': return make1(TokenType::LPAREN,  "(");
            case ')': return make1(TokenType::RPAREN,  ")");
            case '{': return make1(TokenType::LBRACE,  "{");
            case '}': return make1(TokenType::RBRACE,  "}");
            case '[': return make1(TokenType::LBRACK,  "[");
            case ']': return make1(TokenType::RBRACK,  "]");
            case ';': return make1(TokenType::SEMI,    ";");
            case ',': return make1(TokenType::COMMA,   ",");
        }
        std::cerr << "[Lexer error] Unknown character '" << c
                  << "' at line " << line_ << ", col " << col_ << "\n";
        std::exit(1);
        return {};
    }
};

// ---------------------------------------------------------------------
// 3. PARSE-TREE NODE
// ---------------------------------------------------------------------
struct ParseNode {
    std::string label;                          // grammar symbol or token
    std::vector<ParseNode> children;
    ParseNode() = default;
    explicit ParseNode(std::string s) : label(std::move(s)) {}
    void add(ParseNode c) { children.push_back(std::move(c)); }
};

// Pretty-print the tree as ASCII art.
static void printTree(const ParseNode& n, const std::string& prefix = "",
                      bool isRoot = true, bool isLast = true) {
    if (isRoot) {
        std::cout << n.label << "\n";
    } else {
        std::cout << prefix << (isLast ? "`-- " : "|-- ") << n.label << "\n";
    }
    std::string childPrefix = isRoot ? "" : (prefix + (isLast ? "    " : "|   "));
    for (size_t i = 0; i < n.children.size(); ++i) {
        printTree(n.children[i], childPrefix, false,
                  i + 1 == n.children.size());
    }
}

// ---------------------------------------------------------------------
// 4. RECURSIVE-DESCENT PARSER
//    Grammar implemented (CFG of the subset, in EBNF):
//
//      Program     -> { Stmt }                EOF
//      Stmt        -> AssignStmt | IfStmt | Block
//      Block       -> '{' { Stmt } '}'
//      AssignStmt  -> LVal '=' Exp ';'
//      IfStmt      -> 'if' '(' Cond ')' Stmt [ 'else' Stmt ]
//      LVal        -> IDENT
//      Cond        -> LOrExp
//      LOrExp      -> LAndExp { '||' LAndExp }
//      LAndExp     -> EqExp   { '&&' EqExp   }
//      EqExp       -> RelExp  { ('==' | '!=') RelExp  }
//      RelExp      -> AddExp  { ('<' |'>' |'<=' |'>=') AddExp }
//      Exp         -> AddExp
//      AddExp      -> MulExp  { ('+' | '-') MulExp }
//      MulExp      -> UnaryExp{ ('*' | '/' | '%') UnaryExp }
//      UnaryExp    -> ('+' | '-' | '!') UnaryExp | PrimaryExp
//      PrimaryExp  -> '(' Exp ')' | LVal | Number
//      Number      -> INT_CONST | FLOAT_CONST
// ---------------------------------------------------------------------
class Parser {
public:
    Parser(std::vector<Token> toks) : toks_(std::move(toks)) {}

    ParseNode parseProgram() {
        ParseNode root("Program");
        while (peek().type != TokenType::END_OF_FILE) {
            root.add(parseStmt());
        }
        return root;
    }

private:
    std::vector<Token> toks_;
    size_t pos_ = 0;
    int errorCount_ = 0;

    const Token& peek(size_t off = 0) const { return toks_[pos_ + off]; }

    Token consume() { return toks_[pos_++]; }

    bool match(TokenType t) {
        if (peek().type == t) { consume(); return true; }
        return false;
    }

    Token expect(TokenType t, const std::string& what) {
        if (peek().type == t) return consume();
        const Token& bad = peek();
        std::cerr << "[Syntax error] line " << bad.line << ", col " << bad.col
                  << ": expected " << what
                  << " but found '" << bad.lexeme << "'\n";
        errorCount_++;
        // panic-mode: skip one token so we can keep going
        if (peek().type != TokenType::END_OF_FILE) consume();
        return {t, "<missing>", bad.line, bad.col};
    }

    // -- helpers for building nodes ------------------------------------
    static ParseNode tokNode(const Token& t) {
        std::string lab;
        switch (t.type) {
            case TokenType::IDENT:       lab = "IDENT(" + t.lexeme + ")";        break;
            case TokenType::INT_CONST:   lab = "INT_CONST(" + t.lexeme + ")";    break;
            case TokenType::FLOAT_CONST: lab = "FLOAT_CONST(" + t.lexeme + ")";  break;
            default:                     lab = "'" + t.lexeme + "'";             break;
        }
        return ParseNode(lab);
    }

    // -- grammar rules -------------------------------------------------
    ParseNode parseStmt() {
        ParseNode n("Stmt");
        switch (peek().type) {
            case TokenType::KW_IF:  n.add(parseIfStmt());   break;
            case TokenType::LBRACE: n.add(parseBlock());    break;
            case TokenType::IDENT:  n.add(parseAssign());   break;
            default: {
                const Token& bad = peek();
                std::cerr << "[Syntax error] line " << bad.line
                          << ", col " << bad.col
                          << ": unexpected token '" << bad.lexeme
                          << "' at start of statement\n";
                errorCount_++;
                if (peek().type != TokenType::END_OF_FILE) consume();
            }
        }
        return n;
    }

    ParseNode parseBlock() {
        ParseNode n("Block");
        n.add(tokNode(expect(TokenType::LBRACE, "'{'")));
        while (peek().type != TokenType::RBRACE &&
               peek().type != TokenType::END_OF_FILE) {
            n.add(parseStmt());
        }
        n.add(tokNode(expect(TokenType::RBRACE, "'}'")));
        return n;
    }

    ParseNode parseAssign() {
        ParseNode n("AssignStmt");
        n.add(parseLVal());
        n.add(tokNode(expect(TokenType::ASSIGN, "'='")));
        n.add(parseExp());
        n.add(tokNode(expect(TokenType::SEMI, "';'")));
        return n;
    }

    ParseNode parseIfStmt() {
        ParseNode n("IfStmt");
        n.add(tokNode(expect(TokenType::KW_IF , "'if'"))) ;
        n.add(tokNode(expect(TokenType::LPAREN, "'('"))) ;
        n.add(parseCond());
        n.add(tokNode(expect(TokenType::RPAREN, "')'"))) ;
        n.add(parseStmt());
        if (peek().type == TokenType::KW_ELSE) {       // dangling-else: bind to nearest if
            n.add(tokNode(consume()));                 // 'else'
            n.add(parseStmt());
        }
        return n;
    }

    ParseNode parseLVal() {
        ParseNode n("LVal");
        n.add(tokNode(expect(TokenType::IDENT, "identifier")));
        return n;
    }

    ParseNode parseCond()    { ParseNode n("Cond");  n.add(parseLOrExp()); return n; }
    ParseNode parseExp()     { ParseNode n("Exp");   n.add(parseAddExp()); return n; }

    ParseNode parseLOrExp() {
        ParseNode n("LOrExp");
        n.add(parseLAndExp());
        while (peek().type == TokenType::OR) {
            n.add(tokNode(consume()));
            n.add(parseLAndExp());
        }
        return n;
    }

    ParseNode parseLAndExp() {
        ParseNode n("LAndExp");
        n.add(parseEqExp());
        while (peek().type == TokenType::AND) {
            n.add(tokNode(consume()));
            n.add(parseEqExp());
        }
        return n;
    }

    ParseNode parseEqExp() {
        ParseNode n("EqExp");
        n.add(parseRelExp());
        while (peek().type == TokenType::EQ || peek().type == TokenType::NEQ) {
            n.add(tokNode(consume()));
            n.add(parseRelExp());
        }
        return n;
    }

    ParseNode parseRelExp() {
        ParseNode n("RelExp");
        n.add(parseAddExp());
        while (peek().type == TokenType::LT  || peek().type == TokenType::GT ||
               peek().type == TokenType::LEQ || peek().type == TokenType::GEQ) {
            n.add(tokNode(consume()));
            n.add(parseAddExp());
        }
        return n;
    }

    ParseNode parseAddExp() {
        ParseNode n("AddExp");
        n.add(parseMulExp());
        while (peek().type == TokenType::PLUS || peek().type == TokenType::MINUS) {
            n.add(tokNode(consume()));
            n.add(parseMulExp());
        }
        return n;
    }

    ParseNode parseMulExp() {
        ParseNode n("MulExp");
        n.add(parseUnaryExp());
        while (peek().type == TokenType::STAR ||
               peek().type == TokenType::SLASH ||
               peek().type == TokenType::PERCENT) {
            n.add(tokNode(consume()));
            n.add(parseUnaryExp());
        }
        return n;
    }

    ParseNode parseUnaryExp() {
        ParseNode n("UnaryExp");
        if (peek().type == TokenType::PLUS ||
            peek().type == TokenType::MINUS ||
            peek().type == TokenType::NOT) {
            n.add(tokNode(consume()));
            n.add(parseUnaryExp());
        } else {
            n.add(parsePrimaryExp());
        }
        return n;
    }

    ParseNode parsePrimaryExp() {
        ParseNode n("PrimaryExp");
        if (peek().type == TokenType::LPAREN) {
            n.add(tokNode(consume()));         // '('
            n.add(parseExp());
            n.add(tokNode(expect(TokenType::RPAREN, "')'"))) ;
        } else if (peek().type == TokenType::IDENT) {
            n.add(parseLVal());
        } else if (peek().type == TokenType::INT_CONST ||
                   peek().type == TokenType::FLOAT_CONST) {
            ParseNode num("Number");
            num.add(tokNode(consume()));
            n.add(num);
        } else {
            const Token& bad = peek();
            std::cerr << "[Syntax error] line " << bad.line << ", col " << bad.col
                      << ": expected primary expression but found '"
                      << bad.lexeme << "'\n";
            errorCount_++;
            if (peek().type != TokenType::END_OF_FILE) consume();
        }
        return n;
    }

public:
    int errorCount() const { return errorCount_; }
};

// ---------------------------------------------------------------------
// 5. DRIVER
// ---------------------------------------------------------------------
int main(int argc, char** argv) {
    std::ostringstream buf;
    if (argc >= 2) {
        std::ifstream fin(argv[1]);
        if (!fin) {
            std::cerr << "Cannot open input file: " << argv[1] << "\n";
            return 1;
        }
        buf << fin.rdbuf();
    } else {
        buf << std::cin.rdbuf();
    }
    std::string source = buf.str();

    std::cout << "================ SOURCE PROGRAM ================\n"
              << source
              << "\n================================================\n\n";

    // --- Lexical analysis --------------------------------------------
    Lexer lexer(source);
    auto tokens = lexer.tokenize();

    std::cout << "------------ TOKEN STREAM ------------\n";
    for (const auto& t : tokens) {
        if (t.type == TokenType::END_OF_FILE) break;
        std::cout << "  (line " << t.line << ", col " << t.col << ")  "
                  << t.lexeme << "\n";
    }
    std::cout << "--------------------------------------\n\n";

    // --- Syntax analysis ---------------------------------------------
    Parser parser(std::move(tokens));
    ParseNode tree = parser.parseProgram();

    std::cout << "----------- PARSE TREE -----------\n";
    printTree(tree);
    std::cout << "----------------------------------\n";

    if (parser.errorCount() == 0) {
        std::cout << "\n[OK] Parsing finished successfully. No syntax errors.\n";
        return 0;
    } else {
        std::cout << "\n[FAIL] Parsing finished with "
                  << parser.errorCount() << " syntax error(s).\n";
        return 2;
    }
}
