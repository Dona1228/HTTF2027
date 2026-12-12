#include <bits/stdc++.h>
using namespace std;

constexpr array<int, 4> dx = {-1, -1, 1, 1};
constexpr array<int, 4> dy = {-1, 1, -1, 1};

constexpr int N = 20;  // 列・配送先の数
constexpr int M = 20;  // 行の数
constexpr int q = 19;  // 各配送先の荷物の数
bool is_in_board(const int x, const int y) {
    return (0 <= x) && (x < M) && (0 <= y) && (y < N);
}

struct Timer {
    chrono::system_clock::time_point start;

    Timer() {
        start = chrono::system_clock::now();
    }

    void reset() {
        start = chrono::system_clock::now();
    }

    double getTime() {
        auto now = chrono::system_clock::now();
        return chrono::duration<double>(now - start).count();
    }
};

Timer timer;

struct Action {
    int time;  // 時刻
    int x, y;  // 搬送する荷物の座標
    char type;  // 操作の種類（U：上へ移動、D：下へ移動、S：搬送）
    int ud;  // 上下のベクトル
    int lr;  // 左右のベクトル
    int power;  // 搬送の強さ

    void print_action() const {
        print("{} {} {}", time, y, type);
        if (type == 'S') print(" {} {} {}", ud, lr, power);
        println();
    }
};

struct SwapAction {
    Action a1;
    Action a2;
};

class State {
  public:
    array<array<int, N>, M> board;  // 現在の盤面
    array<int, N> robot;  // ロボットの位置

    array<int, N> empty;  // 空きマスの座標
    array<array<int, q>, N> pos;  // 各配送先への荷物の位置。pos[i][j]は配送先がiの荷物のうちj番目のものの座標
    array<array<pair<int, int>, q>, N> destination;  // 各列にある荷物の配送先と行。destination[i][j]は列iにあるj番目の荷物の配送先
    
    int curr_row;
    int curr_col;

    int goaled;  // 配送先と同じ列に到着済みの荷物の数
    int time;  // 現在時刻
    int evaluation_score;  // 評価スコア
    vector<Action> actions;  // 操作

    State() {}

    State(const auto& initial_board) {
        board = initial_board;

        ranges::fill(robot, 0);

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

        curr_row = 0;
        curr_col = 0;

        goaled = 0;
        for (int i = 0; i < M; i++) {
            for (int j = 0; j < N; j++) {
                if (board[i][j] == j) goaled++;
            }
        }

        time = 0;
        
        calc_score();
    }

    bool is_done() const {
        return goaled == N * q || time >= 100'000;
    }

    void calc_score() {
        evaluation_score = goaled * 1'000'000 - time;
    }

    void print_actions() const {
        for (const auto& a : actions) {
            a.print_action();
        }
    }

    // ここがボトルネック
    vector<SwapAction> legal_actions() const {
        vector<SwapAction> legal_actions;  // ロボットの移動は入れていない

        for (int i = 0; i < M; i++) {
            for (int j = 0; j < N; j++) {
                if (board[i][j] == -1) continue;
                if (board[i][j] == j) continue;

                for (int ud = 0; ud <= 1; ud++) {
                    for (int lr = -1; lr <= 1; lr++) {
                        if (lr == 0) continue;  // swapできない上下移動は暫定的に禁止する

                        for (int power = 1; power <= N-1; power++) {
                            int target_x = i + ud * power;
                            int target_y = j + lr * power;
                            if (!is_in_board(target_x, target_y)) break;
                            if (board[target_x][target_y] == target_y) continue;

                            SwapAction swap_action;
                            swap_action.a1 = {-1, i, j, 'S', ud, lr, power};
                        
                            // 搬送先に荷物がある場合は逆方向に搬送する
                            if (board[target_x][target_y] != -1) {
                                swap_action.a2 = {-1, target_x, target_y, 'S', -ud, -lr, power};
                            } else {
                                swap_action.a2 = {-1, -1, -1, 'S', -ud, -lr, power};
                            }

                            legal_actions.emplace_back(swap_action);
                        }
                    }
                }
            }
        }

        return legal_actions;
    }

    void advance(const SwapAction& swap_action) {
        const Action& a1 = swap_action.a1;
        const Action& a2 = swap_action.a2;
        const int target_x = a1.x + a1.ud * a1.power;
        const int target_y = a1.y + a1.lr * a1.power;
        const int prev1 = board[a1.x][a1.y];
        const int prev2 = board[target_x][target_y];

        // 搬送先が空きマスの場合
        if (a2.y == -1) {
            // ロボットを移動させる
            int dist = a1.x - robot[a1.y];
            while (dist < 0) {
                actions.emplace_back(time, robot[a1.y], a1.y, 'U', 0, 0, 0);
                time++;
                robot[a1.y]--;
                dist++;
            }
            while (dist > 0) {
                actions.emplace_back(time, robot[a1.y], a1.y, 'D', 0, 0, 0);
                time++;
                robot[a1.y]++;
                dist--;
            }
            assert(dist == 0);

            // 搬送する
            swap(board[robot[a1.y]][a1.y], board[target_x][target_y]);
            actions.emplace_back(time, robot[a1.y], a1.y, 'S', a1.ud, a1.lr, a1.power);
            time += a1.power;
            if (prev1 == a1.y) goaled--;
            if (board[robot[a1.y]][a1.y] == a1.y) goaled++;
            if (board[target_x][target_y] == target_y) goaled++;
        } else {
            // ロボットを移動させる
            int dist1 = a1.x - robot[a1.y];
            int dist2 = a2.x - robot[a2.y];
            int time1 = time;
            int time2 = time;
            while (dist1 < 0) {
                actions.emplace_back(time1, robot[a1.y], a1.y, 'U', 0, 0, 0);
                time1++;
                robot[a1.y]--;
                dist1++;
            }
            while (dist1 > 0) {
                actions.emplace_back(time1, robot[a1.y], a1.y, 'D', 0, 0, 0);
                time1++;
                robot[a1.y]++;
                dist1--;
            }
            while (dist2 < 0) {
                actions.emplace_back(time2, robot[a2.y], a2.y, 'U', 0, 0, 0);
                time2++;
                robot[a2.y]--;
                dist2++;
            }
            while (dist2 > 0) {
                actions.emplace_back(time2, robot[a2.y], a2.y, 'D', 0, 0, 0);
                time2++;
                robot[a2.y]++;
                dist2--;
            }
            time = max(time1, time2);

            assert(dist1 == 0);
            assert(dist2 == 0);

            // 搬送する
            swap(board[robot[a1.y]][a1.y], board[target_x][target_y]);
            actions.emplace_back(time, robot[a1.y], a1.y, 'S', a1.ud, a1.lr, a1.power);
            actions.emplace_back(time, robot[a2.y], a2.y, 'S', a2.ud, a2.lr, a2.power);
            time += a1.power;
            if (prev1 == a1.y) goaled--;
            if (prev2 == a2.y) goaled--;
            if (board[robot[a1.y]][a1.y] == a1.y) goaled++;
            if (board[robot[a2.y]][a2.y] == a2.y) goaled++;
        }

        calc_score();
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

State beam_search(State& state) {
    static constexpr int beam_width = 1;
    static constexpr double end_time = 1.9;

    vector<State> curr_beam;
    curr_beam.emplace_back(state);

    for (int t = 0;; t++) {
        vector<State> next_beam;
        for (const auto& curr_state : curr_beam) {
            const vector<SwapAction> legal_actions = curr_state.legal_actions();

            for (const SwapAction& swap_action : legal_actions) {
                State next_state = curr_state;
                next_state.advance(swap_action);
                next_beam.emplace_back(next_state);
            }
        }

        ranges::sort(next_beam, greater{});
        next_beam.resize(min(beam_width, static_cast<int>(ssize(next_beam))));

        curr_beam = next_beam;
        state = curr_beam[0];

        if (state.is_done()) {
            break;
        }

        if (timer.getTime() > end_time) {
            break;
        }
    }

    return state;
}

State row(State& state) {
    state.curr_row = 0;
    state.curr_col = 0;

    while (true) {
        if (state.curr_col == N) {
            state.curr_row++;
            state.curr_col = 0;
            if (state.curr_row == M) {
                break;
            }
            continue;
        }

        int target = state.board[state.curr_row][state.curr_col];

        // 自身が空きマスの場合
        if (target == -1) {
            state.curr_col++;
            continue;
        }

        int target_target = state.board[state.curr_row][target];

        // 配送先がすでに完成している場合
        if (target_target == target) {
            state.curr_col++;
            continue;
        }

        // 配送先が空きマスの場合
        if (target_target == -1) {
            SwapAction swap_action;
            swap_action.a1 = {-1, state.curr_row, state.curr_col, 'S', 0, (target - state.curr_col) / abs(target - state.curr_col), abs(target - state.curr_col)};
            swap_action.a2 = {-1, -1, -1, 'S', 0, 0, 0};
            state.advance(swap_action);
        }

        // それ以外
        else {
            SwapAction swap_action;
            swap_action.a1 = {-1, state.curr_row, state.curr_col, 'S', 0, (target - state.curr_col) / abs(target - state.curr_col), abs(target - state.curr_col)};
            swap_action.a2 = {-1, state.curr_row, target, 'S', 0, -(target - state.curr_col) / abs(target - state.curr_col), abs(target - state.curr_col)};
            state.advance(swap_action);
        }
    }

    return state;
}

State one(State& state) {
    array<array<int, N+1>, M> count;  // 各行に各数字が何個あるか
    for (auto& c : count) ranges::fill(c, 0);
    for (int i = 0; i < M; i++) {
        for (int j = 0; j < N; j++) {
            if (state.board[i][j] == -1) count[i][N]++;
            else count[i][state.board[i][j]]++;
        }
    }
    
    while (true) {
        bool changed = false;

        for (int i = 0; i < M; i++) {
            for (int j = 0; j < N; j++) {
                const int curr = state.board[i][j];
                if (curr == -1) continue;

                bool done = false;
                
                // 1個以上ある数字なら斜め四方にぶん投げる
                if (count[i][curr] > 1) {
                    for (int d = 0; d < 4; d++) {
                        for (int power = 1; power < N; power++) {
                            int target_x = i + dx[d] * power;
                            int target_y = j + dy[d] * power;
                            if (!is_in_board(target_x, target_y)) break;

                            int target_target = state.board[target_x][target_y];
                            if (target_target == -1) continue;
                            if (count[target_x][curr] > 0) continue;
                            if (count[i][target_target] > 0) continue;

                            count[i][curr]--;
                            count[target_x][curr]++;
                            count[target_x][target_target]--;
                            count[i][target_target]++;
                            done = true;
                            changed = true;

                            SwapAction swap_action;
                            swap_action.a1 = {-1, i, j, 'S', dx[d], dy[d], power};
                            swap_action.a2 = {-1, target_x, target_y, 'S', -dx[d], -dy[d], power};
                            state.advance(swap_action);

                            if (done) break;
                        }

                        if (done) break;
                    }
                }
            }
        }

        if (!changed) break;
    }

    return state;
}

int main() {
    array<array<int, M>, N> initial_board = read_input();  // 初期状態の盤面

    State state(initial_board);
    state = one(state);
    state = row(state);  // 行ごとに、可能なかぎり列間のswapをおこなう
    // state = beam_search(state);
    // state = row(state);

    state.print_actions();

    return 0;
}