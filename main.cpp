#include <bits/stdc++.h>
using namespace std;

constexpr int N = 20;  // 列・配送先の数
constexpr int M = 20;  // 行の数
constexpr int q = 19;  // 各配送先の荷物の数

auto read_input() {
    ios_base::sync_with_stdio(false);
    cin.tie(nullptr);
    
    array<array<int, M>, N> initial_board;
    for (int i = 0; i < M; i++) {
        for (int j = 0; j < N; j++) {
            cin >> initial_board[i][j];
        }
    }
    return initial_board;
}

int main() {
    const array<array<int, M>, N> initial_board = read_input();  // 初期状態の盤面
    
    return 0;
}