#include <bits/stdc++.h>
using namespace std;

/*
 Dual-mode solution for Problem 025 (ACMOJ 1939).
 - If stdin contains two programs separated by lines equal to "endprogram",
   outputs a similarity score in [0,1] (anticheat mode).
 - If stdin contains a single program (one "endprogram"), echoes the program
   back unchanged (cheat mode baseline: identity transform).

 The similarity is computed from token bigram cosine + set Jaccard + length ratio.
 This is a heuristic to achieve non-trivial scoring without full interpretation.
*/

static string read_all_stdin() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    string s, line;
    s.reserve(1 << 20);
    while (getline(cin, line)) {
        s += line;
        s.push_back('\n');
    }
    return s;
}

static inline string trim(const string &s){
    size_t i=0,j=s.size();
    while(i<j && isspace((unsigned char)s[i])) ++i;
    while(j>i && isspace((unsigned char)s[j-1])) --j;
    return s.substr(i,j-i);
}

static vector<string> tokenize_program(const string &src) {
    vector<string> toks;
    toks.reserve(src.size()/2);
    string cur;
    auto flush=[&]{ if(!cur.empty()){ toks.push_back(cur); cur.clear(); } };
    for(char c: src){
        if (c=='(' || c==')') { flush(); string t(1,c); toks.push_back(t); }
        else if (isspace((unsigned char)c)) { flush(); }
        else {
            cur.push_back(c);
        }
    }
    flush();
    // normalize numbers to NUM and lowercase keywords/ids to reduce noise
    for (auto &t: toks) {
        if (t=="(" || t==")") continue;
        bool isnum=!t.empty() && (isdigit((unsigned char)t[0]) || (t[0]=='-' && t.size()>1 && isdigit((unsigned char)t[1])));
        if (isnum) { t = "NUM"; }
        else {
            for(char &ch: t) ch = (char)tolower((unsigned char)ch);
        }
    }
    return toks;
}

static double cosine_bigram(const vector<string>& a, const vector<string>& b){
    unordered_map<string,int> fa, fb;
    auto add_bi=[&](const vector<string>& tks, unordered_map<string,int>& f){
        if (tks.size()<2) return;
        for(size_t i=0;i+1<tks.size();++i){
            string key = tks[i]; key.push_back('\x1f'); key += tks[i+1];
            ++f[key];
        }
    };
    add_bi(a,fa); add_bi(b,fb);
    double dot=0, na=0, nb=0;
    for (auto &kv: fa) na += 1.0*kv.second*kv.second;
    for (auto &kv: fb) nb += 1.0*kv.second*kv.second;
    if (na==0 || nb==0) return 0.0;
    if (fa.size()<fb.size()){
        for (auto &kv: fa){ auto it=fb.find(kv.first); if(it!=fb.end()) dot += 1.0*kv.second*it->second; }
    } else {
        for (auto &kv: fb){ auto it=fa.find(kv.first); if(it!=fa.end()) dot += 1.0*kv.second*it->second; }
    }
    return max(0.0, min(1.0, dot / (sqrt(na)*sqrt(nb)) ));
}

static double jaccard_bigram(const vector<string>& a, const vector<string>& b){
    unordered_set<string> sa, sb;
    auto add_bi=[&](const vector<string>& tks, unordered_set<string>& s){
        if (tks.size()<2) return;
        for(size_t i=0;i+1<tks.size();++i){
            string key = tks[i]; key.push_back('\x1f'); key += tks[i+1];
            s.insert(move(key));
        }
    };
    add_bi(a,sa); add_bi(b,sb);
    if (sa.empty() && sb.empty()) return 0.0;
    size_t inter=0;
    if (sa.size()<sb.size()){
        for (auto &x: sa) if (sb.count(x)) ++inter;
    } else {
        for (auto &x: sb) if (sa.count(x)) ++inter;
    }
    size_t uni = sa.size()+sb.size()-inter;
    return uni? (double)inter/(double)uni : 0.0;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    vector<string> lines;
    string line;
    while (getline(cin, line)) lines.push_back(line);

    // Split programs by exact line 'endprogram'
    vector<size_t> endpos;
    for(size_t i=0;i<lines.size();++i){ if(trim(lines[i])=="endprogram") endpos.push_back(i); }

    if (endpos.size() >= 2) {
        // anticheat mode
        size_t e1 = endpos[0], e2 = endpos[1];
        string p1, p2;
        for(size_t i=0;i<e1; ++i){ p1 += lines[i]; p1.push_back('\n'); }
        for(size_t i=e1+1;i<e2; ++i){ p2 += lines[i]; p2.push_back('\n'); }

        auto t1 = tokenize_program(p1);
        auto t2 = tokenize_program(p2);
        double c = cosine_bigram(t1,t2);
        double j = jaccard_bigram(t1,t2);
        double lr = 0.0;
        if (!t1.empty() && !t2.empty()) {
            double l1 = (double)t1.size(), l2 = (double)t2.size();
            lr = min(l1,l2)/max(l1,l2);
        }
        // Weighted combination
        double s = 0.5*c + 0.3*j + 0.2*lr;
        s = max(0.0, min(1.0, s));
        cout.setf(std::ios::fixed);
        cout << setprecision(6) << s << "\n";
        return 0;
    }

    if (endpos.size() == 1) {
        // cheat mode baseline: echo program unchanged (excluding terminator line)
        size_t e = endpos[0];
        for(size_t i=0;i<e; ++i){
            cout << lines[i] << '\n';
        }
        return 0;
    }

    // Fallback: no recognizable program boundaries; output neutral similarity
    cout.setf(std::ios::fixed);
    cout << setprecision(6) << 0.5 << "\n";
    return 0;
}
