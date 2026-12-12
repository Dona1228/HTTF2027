#include <bits/stdc++.h>
using namespace std;

constexpr int N = 20;  // 列・配送先の数
constexpr int M = 20;  // 行の数
constexpr int q = 19;  // 各配送先の荷物の数

struct Action {
    int time;  // 時刻
    int id;  // ロボットの番号
    char type;  // 操作の種類（U：上へ移動、D：下へ移動、S：搬送）
    int ud;  // 上下のベクトル
    int lr;  // 左右のベクトル
    int power;  // 搬送の強さ

    void print_action() const {
        print("{} {} {}", time, id, type);
        if (type == 'S') print(" {} {} {}", ud, lr, power);
        println();
    }
};

class State {
  public:
    array<array<int, N>, M> board;  // 現在の盤面
    array<int, N> empty;  // 空きマスの座標
    array<array<int, q>, N> pos;  // 各配送先への荷物の位置。pos[i][j]は配送先がiの荷物のうちj番目のものの座標
    array<array<pair<int, int>, q>, N> destination;  // 各列にある荷物の配送先と行。destination[i][j]は列iにあるj番目の荷物の配送先
    
    int goaled;  // 配送先と同じ列に到着済みの荷物の数
    int time;  // 現在時刻
    int evaluation_score;  // 評価スコア
    vector<Action> actions;  // 操作

    State() {}

    State(const auto& initial_board) {
        int empty_idx = 0;
        for (int i = 0; i < M; i++) {
            for (int j = 0; j < N; j++) {
                if (initial_board[i][j] == -1) {
                    empty[empty_idx] = i * N + j;
                    empty_idx++;
                }
            }
        }

        array<int, N> pos_index;
        ranges::fill(pos_index, 0);
        array<int, N> destination_index;
        ranges::fill(destination_index, 0);

        for (int i = 0; i < M; i++) {
            for (int j = 0; j < N; j++) {
                if (initial_board[i][j] == -1) continue;

                pos[initial_board[i][j]][pos_index[initial_board[i][j]]] = i * N + j;
                pos_index[initial_board[i][j]]++;

                destination[j][destination_index[j]] = {initial_board[i][j], j};
                destination_index[j]++;
            }
        }

        for (auto& d : destination) ranges::sort(d);

        for (int i = 0; i < M; i++) {
            for (int j = 0; j < N; j++) {
                if (board[i][j] == j) goaled++;
            }
        }

        time = 0;
        
        calc_score();
    }

    void calc_score() {
        evaluation_score = goaled * 1'000'000 - time;
    }

    void print_actions() const {
        for (const auto& a : actions) {
            a.print_action();
        }
    }
};

bool operator>(const State& a, const State& b) {
    return a.evaluation_score > b.evaluation_score;
}

auto read_input() {
    ios_base::sync_with_stdio(false);
    cin.tie(nullptr);

    int junk;
    for (int i = 0; i < 3; i++) cin >> junk;
    
    array<array<int, N>, M> initial_board;
    for (int i = 0; i < M; i++) {
        for (int j = 0; j < N; j++) {
            cin >> initial_board[i][j];
        }
    }
    return initial_board;
}

State beam_search(const auto& initial_board) {
    static constexpr int beam_width = 5;

    State best_state(initial_board);

    vector<State> curr_beam;
    curr_beam.emplace_back(best_state);

    for (int t = 0;; t++) {
        vector<State> next_beam;
        for (const auto& curr_state : curr_beam) {
            
        }

        ranges::sort(next_beam, greater{});
        next_beam.resize(min(beam_width, static_cast<int>(ssize(next_beam))));

        curr_beam = next_beam;
        best_state = curr_beam[0];
    }
}

int main() {
    array<array<int, M>, N> initial_board = read_input();  // 初期状態の盤面

    State state = beam_search(initial_board);

    state.print_actions();

    return 0;
}