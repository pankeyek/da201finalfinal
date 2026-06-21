#pragma once
#include <vector>

using namespace std;

class UnionFind {
public:
    explicit UnionFind(int n = 0) {
        init(n);
    }

    void init(int n) {
        parent_.resize(n);
        rank_.assign(n, 0);
        for (int i = 0; i < n; ++i) {
            parent_[i] = i; //super basic super understandable yay 9's root is 9, 8's root is 8, and so on
        }
    }

    int find(int x) {
        int root = x;
        while (parent_[root] != root) { //this cycle doesn't run if our set is just a normal starting set. cause each parent's root IS equal to root
            root = parent_[root]; //if our parent is not the root, we look for our grandparent. we keep looking until there's no older parent
        }
        while (parent_[x] != root) {  
            int temp = parent_[x]; //save the parent temporarily
            parent_[x] = root; //change parent
            x = temp; //x is now equal to the OLD parent
        } //now everyone is connected to the GREATEST parent instead of being in a chain. one could say that the path was... compressed...
        return root;
    }

    void unite(int x, int y) {
        int rx = find(x);
        int ry = find(y);
        if (rx == ry) {
            return; //they're already united! again, had to account for this only because AI pointed it out. i keep forgetting about such special cases
        }
        if (rank_[rx] >= rank_[ry]) {
            parent_[ry] = rx;
            if (rank_[rx] == rank_[ry]) {
                rank_[rx]++; //riiight cause then the length of the branch increases
            }
        }
        else {
            parent_[rx] = ry;
        }
    }

    bool isConnected(int x, int y) {
        return find(x) == find(y);
    }

private:
    vector<int> parent_;
    vector<int> rank_;
};
