#include <iostream>
#include <fstream>
#include <string>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <vector>
#include <algorithm>
#include <cstdlib>

// データファイルのパス（同じディレクトリに steps.txt を置く想定）
const std::string DATA_FILE = "steps.txt";

// 今日の日付を YYYY-MM-DD 形式で返す
std::string getToday() {
    std::time_t t = std::time(nullptr);
    std::tm* now = std::localtime(&t);
    std::ostringstream oss;
    oss << std::put_time(now, "%Y-%m-%d");
    return oss.str();
}

// ファイルから全レコードを読み込む
std::vector<std::pair<std::string, int>> loadRecords() {
    std::vector<std::pair<std::string, int>> records;
    std::ifstream ifs(DATA_FILE);
    if (!ifs) return records;

    std::string line;
    while (std::getline(ifs, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream iss(line);
        std::string date;
        int steps;
        if (iss >> date >> steps) {
            records.emplace_back(date, steps);
        }
    }
    return records;
}

// レコードをファイルに保存（ヘッダー付き）
void saveRecords(const std::vector<std::pair<std::string, int>>& records) {
    std::ofstream ofs(DATA_FILE);
    ofs << "# date steps\n";
    for (const auto& r : records) {
        ofs << r.first << " " << r.second << "\n";
    }
}

// 今日のデータを追加 or 更新
void addSteps(int steps) {
    std::string today = getToday();
    auto records = loadRecords();

    bool found = false;
    for (auto& r : records) {
        if (r.first == today) {
            r.second = steps;  // 上書き
            found = true;
            break;
        }
    }
    if (!found) {
        records.emplace_back(today, steps);
    }

    // 日付でソート
    std::sort(records.begin(), records.end());

    saveRecords(records);
    std::cout << today << " の歩数を " << steps << " 歩で記録しました。\n";
}

// 今日の歩数を表示
void showToday() {
    std::string today = getToday();
    auto records = loadRecords();
    for (const auto& r : records) {
        if (r.first == today) {
            std::cout << today << " : " << r.second << " 歩\n";
            return;
        }
    }
    std::cout << today << " の記録はまだありません。\n";
}

// 全記録を表示
void showAll() {
    auto records = loadRecords();
    if (records.empty()) {
        std::cout << "記録がありません。\n";
        return;
    }
    std::cout << "----- 歩数記録 -----\n";
    for (const auto& r : records) {
        std::cout << r.first << "  " << std::setw(6) << r.second << " 歩\n";
    }
}

// 簡単な統計（合計・平均・最大）
void showStats() {
    auto records = loadRecords();
    if (records.empty()) {
        std::cout << "記録がありません。\n";
        return;
    }
    long long total = 0;
    int max_steps = 0;
    std::string max_date;
    for (const auto& r : records) {
        total += r.second;
        if (r.second > max_steps) {
            max_steps = r.second;
            max_date = r.first;
        }
    }
    double avg = static_cast<double>(total) / records.size();
    std::cout << "記録日数 : " << records.size() << " 日\n";
    std::cout << "合計歩数 : " << total << " 歩\n";
    std::cout << "平均歩数 : " << std::fixed << std::setprecision(1) << avg << " 歩\n";
    std::cout << "最高記録 : " << max_steps << " 歩 (" << max_date << ")\n";
}

// ヘルプ
void showHelp() {
    std::cout << "使い方:\n"
              << "  ./step_counter <歩数>     今日の歩数を記録（同じ日は上書き）\n"
              << "  ./step_counter today      今日の記録を表示\n"
              << "  ./step_counter list       全記録を表示\n"
              << "  ./step_counter stats      統計を表示\n"
              << "  ./step_counter help       このヘルプ\n";
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        showHelp();
        return 1;
    }

    std::string cmd = argv[1];

    if (cmd == "help" || cmd == "-h" || cmd == "--help") {
        showHelp();
    } else if (cmd == "today") {
        showToday();
    } else if (cmd == "list") {
        showAll();
    } else if (cmd == "stats") {
        showStats();
    } else {
        // 数字として解釈して歩数を記録
        try {
            int steps = std::stoi(cmd);
            if (steps < 0) {
                std::cerr << "歩数は0以上で入力してください。\n";
                return 1;
            }
            addSteps(steps);
        } catch (...) {
            std::cerr << "不明なコマンドです: " << cmd << "\n";
            showHelp();
            return 1;
        }
    }
    return 0;
}
