#include <iostream>
#include <string>
#include "httplib.h"
#include <sstream>
using namespace std;

class Word {
    public:
    char symbol;
    string code;
    Word* left;
    Word* right;

    Word(char s, string c) {
        symbol = s;
        code = c;
        left = right = NULL;
    }
};

class BST {
public:
    Word* rootBySymbol = NULL;
    Word* rootByCode = NULL;

    Word* insertSymbol(Word* root, char s, string c) {
        if (root == NULL) return new Word(s, c);
        if (s < root->symbol)
            root->left = insertSymbol(root->left, s, c);
        else if (s > root->symbol)
            root->right = insertSymbol(root->right, s, c);
        return root;
    }

    Word* insertCode(Word* root, char s, string c) {
        if (root == NULL) return new Word(s, c);
        if (c < root->code)
            root->left = insertCode(root->left, s, c);
        else if (c > root->code)
            root->right = insertCode(root->right, s, c);
        return root;
    }

    string searchBySymbol(Word* root, char s) {
        if (root == NULL) return "NOT_FOUND";
        if (s == root->symbol) return root->code;
        if (s < root->symbol) return searchBySymbol(root->left, s);
        return searchBySymbol(root->right, s);
    }

    char searchByCode(Word* root, string c) {
        if (root == NULL) return '?';
        if (c == root->code) return root->symbol;
        if (c < root->code) return searchByCode(root->left, c);
        return searchByCode(root->right, c);
    }

    void display(Word* root) {   // inorder
        if (root == NULL) return;
        display(root->left);
        cout << root->symbol << " -> " << root->code << endl;
        display(root->right);
    }

    Word* findMin(Word* root) {
        while (root->left != NULL) root = root->left;
        return root;
    }

    Word* deleteSymbol(Word* root, char s) {
        if (root == NULL) return root;

        if (s < root->symbol) root->left = deleteSymbol(root->left, s);
        else if (s > root->symbol) root->right = deleteSymbol(root->right, s);
        else {
            if (root->left == NULL && root->right == NULL) {
                delete root;
                return NULL;
            }
            else if (root->left == NULL) {
                Word* temp = root->right;
                delete root;
                return temp;
            }
            else if (root->right == NULL) {
                Word* temp = root->left;
                delete root;
                return temp;
            }
            Word* temp = findMin(root->right);
            root->symbol = temp->symbol;
            root->code = temp->code;
            root->right = deleteSymbol(root->right, temp->symbol);
        }
        return root;
    }

    // NEW: same as deleteSymbol but the tree is ordered by code
    Word* deleteCode(Word* root, string c) {
        if (root == NULL) return root;

        if (c < root->code) root->left = deleteCode(root->left, c);
        else if (c > root->code) root->right = deleteCode(root->right, c);
        else {
            if (root->left == NULL && root->right == NULL) {
                delete root;
                return NULL;
            }
            else if (root->left == NULL) {
                Word* temp = root->right;
                delete root;
                return temp;
            }
            else if (root->right == NULL) {
                Word* temp = root->left;
                delete root;
                return temp;
            }
            Word* temp = findMin(root->right);
            root->symbol = temp->symbol;
            root->code = temp->code;
            root->right = deleteCode(root->right, temp->code);
        }
        return root;
    }
};

// NEW: checks that the code has only 0 and 1
bool validCode(string c) {
    if (c.length() == 0) return false;
    for (int i = 0; i < (int)c.length(); i++) {
        if (c[i] != '0' && c[i] != '1') return false;
    }
    return true;
}
//for fetch to frontend
string escapeJson(string s) {
    string out = "";
    for (int i = 0; i < (int)s.length(); i++) {
        if (s[i] == '\\') out += "\\\\";
        else if (s[i] == '"') out += "\\\"";
        else out += s[i];
    }
    return out;
}

string treeToJson(Word* root) {
    if (root == NULL) return "null";
    string sym(1, root->symbol);
    return "{\"symbol\":\"" + escapeJson(sym) +
           "\",\"code\":\"" + escapeJson(root->code) +
           "\",\"left\":" + treeToJson(root->left) +
           ",\"right\":" + treeToJson(root->right) + "}";
}

// Both trees as JSON, reused by /api/tree, /api/add and /api/delete
string bothTrees(BST& bst) {
    return "\"symbolTree\":" + treeToJson(bst.rootBySymbol) +
           ",\"codeTree\":" + treeToJson(bst.rootByCode);
}

int main() {
    BST bst;
    bst.rootBySymbol = bst.insertSymbol(bst.rootBySymbol, 'A', "1");
    bst.rootByCode = bst.insertCode(bst.rootByCode, 'A', "1");
    bst.rootBySymbol = bst.insertSymbol(bst.rootBySymbol, 'B', "01");
    bst.rootByCode = bst.insertCode(bst.rootByCode, 'B', "01");
    bst.rootBySymbol = bst.insertSymbol(bst.rootBySymbol, 'C', "001");
    bst.rootByCode = bst.insertCode(bst.rootByCode, 'C', "001");

    httplib::Server svr;

    // 1. Serve index.html from the same folder
    svr.Get("/", [](const httplib::Request&, httplib::Response& res) {
        res.set_file_content("index.html", "text/html; charset=utf-8");
    });

    // 2. Send both BSTs as JSON to draw the tree:  /api/tree
    svr.Get("/api/tree", [&](const httplib::Request&, httplib::Response& res) {
        res.set_content("{" + bothTrees(bst) + "}", "application/json");
    });

    // 3. Encode message using searchBySymbol:  /api/encode?msg=HELLO
    svr.Get("/api/encode", [&](const httplib::Request& req, httplib::Response& res) {
        string msg = req.get_param_value("msg");
        string encoded = "";
        for (int i = 0; i < (int)msg.length(); i++) {
            char ch = msg[i];
            if (ch >= 'a' && ch <= 'z') ch = ch - 32;
            string codeRes = bst.searchBySymbol(bst.rootBySymbol, ch);
            if (encoded != "") encoded += " ";
            if (codeRes == "NOT_FOUND") encoded += "?";
            else encoded += codeRes;
        }
        res.set_content("{\"encoded\":\"" + escapeJson(encoded) + "\"}", "application/json");
    });

    // 4. Decode space-separated 0/1 codes using searchByCode:  /api/decode?codes=1 01 001
    svr.Get("/api/decode", [&](const httplib::Request& req, httplib::Response& res) {
        string codes = req.get_param_value("codes");
        stringstream ss(codes);
        string token, decoded = "";
        while (ss >> token) {
            decoded += bst.searchByCode(bst.rootByCode, token);
        }
        res.set_content("{\"decoded\":\"" + escapeJson(decoded) + "\"}", "application/json");
    });

    // 5. Add symbol + code with your existing checks:  /api/add?symbol=D&code=0001
    svr.Get("/api/add", [&](const httplib::Request& req, httplib::Response& res) {
        string symStr = req.get_param_value("symbol");
        string cd = req.get_param_value("code");
        string msg = "";

        if (symStr.empty()) {
            msg = "Symbol must be a letter A-Z";
        } else {
            char sym = symStr[0];
            if (sym >= 'a' && sym <= 'z') sym = sym - 32;

            if (sym < 'A' || sym > 'Z') msg = "Symbol must be a letter A-Z";
            else if (!validCode(cd)) msg = "Code must contain only 0 and 1";
            else if (bst.searchBySymbol(bst.rootBySymbol, sym) != "NOT_FOUND")
                msg = "Symbol already exists, duplication not allowed";
            else if (bst.searchByCode(bst.rootByCode, cd) != '?')
                msg = "Code already exists, duplication not allowed";
            else {
                bst.rootBySymbol = bst.insertSymbol(bst.rootBySymbol, sym, cd);
                bst.rootByCode = bst.insertCode(bst.rootByCode, sym, cd);
                msg = "Added successfully!";
            }
        }

        res.set_content("{\"message\":\"" + escapeJson(msg) + "\"," + bothTrees(bst) + "}",
                        "application/json");
    });

    // 6. Delete symbol from both BSTs:  /api/delete?symbol=D
    svr.Get("/api/delete", [&](const httplib::Request& req, httplib::Response& res) {
        string symStr = req.get_param_value("symbol");
        string msg = "";

        if (symStr.empty()) {
            msg = "Symbol not found";
        } else {
            char sym = symStr[0];
            if (sym >= 'a' && sym <= 'z') sym = sym - 32;

            string found = bst.searchBySymbol(bst.rootBySymbol, sym);
            if (found == "NOT_FOUND") {
                msg = "Symbol not found";
            } else {
                bst.rootBySymbol = bst.deleteSymbol(bst.rootBySymbol, sym);
                bst.rootByCode = bst.deleteCode(bst.rootByCode, found);
                msg = "Deleted successfully!";
            }
        }

        res.set_content("{\"message\":\"" + escapeJson(msg) + "\"," + bothTrees(bst) + "}",
                        "application/json");
    });

    cout << "Running on http://localhost:8080\n";
    svr.listen("0.0.0.0", 8080);
    return 0;
}