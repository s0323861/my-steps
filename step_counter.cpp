#include <iostream>
#include <fstream>
#include <string>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <vector>
#include <map>
#include <algorithm>
#include <cstdlib>
#include <cctype>

#if defined(__has_include)
#if __cplusplus >= 201703L && __has_include(<filesystem>)
#include <filesystem>
namespace fs = std::filesystem;
#define STEP_COUNTER_HAS_FILESYSTEM 1
#elif __cplusplus >= 201402L && __has_include(<experimental/filesystem>)
#include <experimental/filesystem>
namespace fs = std::experimental::filesystem;
#define STEP_COUNTER_HAS_FILESYSTEM 1
#endif
#endif

#ifndef STEP_COUNTER_HAS_FILESYSTEM
#include <dirent.h>
#include <sys/stat.h>

namespace fs {
    class path {
    public:
        path() {}
        path(const std::string& value) : value_(value) {}

        std::string string() const { return value_; }
        path filename() const {
            std::string::size_type pos = value_.find_last_of("/");
            return path(pos == std::string::npos ? value_ : value_.substr(pos + 1));
        }
        bool operator<(const path& other) const { return value_ < other.value_; }
    private:
        std::string value_;
    };

    inline bool exists(const std::string& value) {
        struct stat st;
        return ::stat(value.c_str(), &st) == 0;
    }

    inline bool is_directory(const std::string& value) {
        struct stat st;
        return ::stat(value.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
    }

    class directory_entry {
    public:
        explicit directory_entry(const path& p) : path_(p) {}
        path path() const { return path_; }
        bool is_regular_file() const {
            struct stat st;
            return ::stat(path_.string().c_str(), &st) == 0 && S_ISREG(st.st_mode);
        }
    private:
        fs::path path_;
    };

    class directory_iterator {
    public:
        directory_iterator() : dir_(nullptr) {}
        explicit directory_iterator(const std::string& directory)
            : dir_(::opendir(directory.c_str())) {
            advance(directory);
        }

        ~directory_iterator() {
            if (dir_) ::closedir(dir_);
        }

        directory_entry operator*() const {
            return directory_entry(path(full_path_));
        }

        directory_iterator& operator++() {
            advance(directory_);
            return *this;
        }

        bool operator!=(const directory_iterator& other) const {
            return dir_ != other.dir_;
        }

    private:
        void advance(const std::string& directory) {
            directory_ = directory;
            if (!dir_) {
                full_path_.clear();
                return;
            }
            while (dirent* entry = ::readdir(dir_)) {
                if (std::string(entry->d_name) == "." || std::string(entry->d_name) == "..") continue;
                full_path_ = directory_ + "/" + entry->d_name;
                struct stat st;
                if (::stat(full_path_.c_str(), &st) == 0 && S_ISREG(st.st_mode)) return;
            }
            ::closedir(dir_);
            dir_ = nullptr;
            full_path_.clear();
        }

        DIR* dir_;
        std::string directory_;
        std::string full_path_;
    };
}
#endif

// データファイルとアーカイブディレクトリのパス
const std::string DATA_FILE = "steps.txt";
const std::string ARCHIVE_DIR = "archive";

// 今日の日付を YYYY-MM-DD 形式で返す
std::string getToday() {
    std::time_t t = std::time(nullptr);
    std::tm* now = std::localtime(&t);
    std::ostringstream oss;
    oss << std::put_time(now, "%Y-%m-%d");
    return oss.str();
}

// ファイル名 steps_YYYY-MM-DD.txt から YYYY-MM-DD を抽出（形式不一致なら空文字）
std::string extractDateFromFilename(const std::string& filename) {
    const std::string prefix = "steps_";
    const std::string suffix = ".txt";
    if (filename.size() != prefix.size() + 10 + suffix.size()) return "";
    if (filename.rfind(prefix, 0) != 0) return "";
    if (filename.substr(filename.size() - suffix.size()) != suffix) return "";

    std::string date = filename.substr(prefix.size(), 10);
    // 簡易チェック: YYYY-MM-DD
    if (date[4] != '-' || date[7] != '-') return "";
    for (size_t i = 0; i < date.size(); ++i) {
        if (i == 4 || i == 7) continue;
        if (!std::isdigit(static_cast<unsigned char>(date[i]))) return "";
    }
    return date;
}

// 1つのテキストファイルから (date, steps) レコードを読み込む
// fallback_date が指定されている場合、ファイル内に日付がなければそれを使う
std::vector<std::pair<std::string, int>> loadRecordsFromFile(
    const std::string& filepath,
    const std::string& fallback_date = ""
) {
    std::vector<std::pair<std::string, int>> records;
    std::ifstream ifs(filepath);
    if (!ifs) return records;

    std::string line;
    while (std::getline(ifs, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream iss(line);
        std::string first_token;
        if (!(iss >> first_token)) continue;

        std::string second_token;
        if (iss >> second_token) {
            // "YYYY-MM-DD steps" 形式
            try {
                int steps = std::stoi(second_token);
                records.emplace_back(first_token, steps);
            } catch (...) {
                // 不正行はスキップ
            }
        } else if (!fallback_date.empty()) {
            // "steps" のみの形式（iCloud出力が数字だけの場合など）
            try {
                int steps = std::stoi(first_token);
                records.emplace_back(fallback_date, steps);
            } catch (...) {
                // 不正行はスキップ
            }
        }
    }
    return records;
}

// 累積データファイル (steps.txt) を読み込む
std::vector<std::pair<std::string, int>> loadRecords() {
    return loadRecordsFromFile(DATA_FILE);
}

// レコードをファイルに保存（ヘッダー付き）
void saveRecords(const std::vector<std::pair<std::string, int>>& records) {
    std::ofstream ofs(DATA_FILE);
    ofs << "# date steps\n";
    for (const auto& r : records) {
        ofs << r.first << " " << r.second << "\n";
    }
}

// archive フォルダ内の steps_YYYY-MM-DD.txt を統合して steps.txt を更新
void syncArchive(bool quiet = false) {
    std::map<std::string, int> merged;

    // 既存の steps.txt をベースにする
    for (const auto& r : loadRecords()) {
        merged[r.first] = r.second;
    }

    if (fs::exists(ARCHIVE_DIR) && fs::is_directory(ARCHIVE_DIR)) {
        std::vector<fs::path> files;
        for (const auto& entry : fs::directory_iterator(ARCHIVE_DIR)) {
            if (!entry.is_regular_file()) continue;
            std::string fname = entry.path().filename().string();
            if (!extractDateFromFilename(fname).empty()) {
                files.push_back(entry.path());
            }
        }
        // ファイル名（日付）昇順で処理し、同日があれば後勝ち
        std::sort(files.begin(), files.end());

        for (const auto& path : files) {
            std::string file_date = extractDateFromFilename(path.filename().string());
            auto recs = loadRecordsFromFile(path.string(), file_date);
            for (const auto& r : recs) {
                merged[r.first] = r.second;
            }
        }
    }

    std::vector<std::pair<std::string, int>> records(merged.begin(), merged.end());
    std::sort(records.begin(), records.end());
    saveRecords(records);

    if (!quiet) {
        std::cout << ARCHIVE_DIR << " を統合し、" << DATA_FILE
                  << " を更新しました（" << records.size() << " 件）。\n";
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
              << "  ./step_counter sync       archive/steps_YYYY-MM-DD.txt を steps.txt に統合\n"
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
    } else if (cmd == "sync") {
        syncArchive(false);
    } else if (cmd == "today") {
        syncArchive(true);
        showToday();
    } else if (cmd == "list") {
        syncArchive(true);
        showAll();
    } else if (cmd == "stats") {
        syncArchive(true);
        showStats();
    } else {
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