#include <iostream>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <algorithm>
#include <random>
#include <chrono>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <set>

#ifdef _WIN32
#include <windows.h>
#include <conio.h>
#else
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>
#include <sys/select.h>
#endif

using namespace std;

// Permanent append-only history file
const string HISTORY_FILE = "math_quiz_permanent_history.txt";

struct QuestionData {
    string prompt;
    vector<string> options;
    int correctIndex;
    string correctStr;
};

// Cross-platform helpers for non-blocking keyboard input and sound
#ifdef _WIN32
void playBabyPop(bool enabled) {
    if (!enabled) return;
    Beep(750, 70);
}
void playBabyGiggle(bool enabled) {
    if (!enabled) return;
    int notes[] = {680, 860, 1020, 1240};
    for (int f : notes) Beep(f, 80);
}
void playBabyUhOh(bool enabled) {
    if (!enabled) return;
    Beep(600, 150);
    Beep(400, 240);
}
void playBabyRattle(bool enabled) {
    if (!enabled) return;
    Beep(1300, 45);
}
void playBabyFanfare(bool enabled) {
    if (!enabled) return;
    int melody[] = {660, 830, 990, 1320, 1180, 1320};
    for (int f : melody) Beep(f, 100);
}
void sleepMs(int ms) {
    Sleep(ms);
}
char readChoiceWithTimeout(int seconds, bool timerEnabled, bool soundEnabled, bool &timedOut) {
    timedOut = false;
    auto start = chrono::steady_clock::now();
    int lastDisplayed = -1;

    while (true) {
        if (timerEnabled) {
            auto now = chrono::steady_clock::now();
            int elapsed = (int)chrono::duration_cast<chrono::seconds>(now - start).count();
            int remaining = seconds - elapsed;
            if (remaining <= 0) {
                cout << "\rTime left:  0s | Enter choice (1-4): " << flush;
                timedOut = true;
                return '\0';
            }
            if (remaining != lastDisplayed) {
                lastDisplayed = remaining;
                cout << "\rTime left: " << setw(2) << remaining << "s | Enter choice (1-4): " << flush;
                if (remaining <= 5) {
                    playBabyRattle(soundEnabled);
                }
            }
        } else if (lastDisplayed == -1) {
            lastDisplayed = 0;
            cout << "Enter choice (1-4): " << flush;
        }

        if (_kbhit()) {
            char ch = (char)_getch();
            if (ch >= '1' && ch <= '4') {
                cout << ch << endl;
                return ch;
            }
        }
        Sleep(50);
    }
}
#else
void playBabyPop(bool enabled) {
    if (!enabled) return;
    cout << "\a" << flush;
}
void playBabyGiggle(bool enabled) {
    if (!enabled) return;
    cout << "\a" << flush;
}
void playBabyUhOh(bool enabled) {
    if (!enabled) return;
    cout << "\a" << flush;
}
void playBabyRattle(bool enabled) {
    if (!enabled) return;
    cout << "\a" << flush;
}
void playBabyFanfare(bool enabled) {
    if (!enabled) return;
    cout << "\a" << flush;
}
void sleepMs(int ms) {
    usleep(ms * 1000);
}
char readChoiceWithTimeout(int seconds, bool timerEnabled, bool soundEnabled, bool &timedOut) {
    timedOut = false;
    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    auto start = chrono::steady_clock::now();
    int lastDisplayed = -1;
    char result = '\0';

    while (true) {
        if (timerEnabled) {
            auto now = chrono::steady_clock::now();
            int elapsed = (int)chrono::duration_cast<chrono::seconds>(now - start).count();
            int remaining = seconds - elapsed;
            if (remaining <= 0) {
                cout << "\rTime left:  0s | Enter choice (1-4): " << flush;
                timedOut = true;
                break;
            }
            if (remaining != lastDisplayed) {
                lastDisplayed = remaining;
                cout << "\rTime left: " << setw(2) << remaining << "s | Enter choice (1-4): " << flush;
                if (remaining <= 5) {
                    playBabyRattle(soundEnabled);
                }
            }
        } else if (lastDisplayed == -1) {
            lastDisplayed = 0;
            cout << "Enter choice (1-4): " << flush;
        }

        fd_set set;
        struct timeval tv;
        FD_ZERO(&set);
        FD_SET(STDIN_FILENO, &set);
        tv.tv_sec = 0;
        tv.tv_usec = 50000;

        int rv = select(STDIN_FILENO + 1, &set, NULL, NULL, &tv);
        if (rv > 0) {
            char ch;
            if (read(STDIN_FILENO, &ch, 1) > 0) {
                if (ch >= '1' && ch <= '4') {
                    cout << ch << endl;
                    result = ch;
                    break;
                }
            }
        }
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return result;
}
#endif

// Math helpers
int gcd(int a, int b) {
    a = abs(a);
    b = abs(b);
    return b == 0 ? a : gcd(b, a % b);
}

string formatFraction(int num, int den) {
    if (num == 0) return "0";
    int d = gcd(num, den);
    num /= d;
    den /= d;
    if (den == 1) return to_string(num);
    return to_string(num) + "/" + to_string(den);
}

int randInt(int minVal, int maxVal, bool nonZero = false) {
    int val = 0;
    do {
        val = minVal + (rand() % (maxVal - minVal + 1));
    } while (nonZero && val == 0);
    return val;
}

string formatRightInt(int n) {
    return n < 0 ? "(" + to_string(n) + ")" : to_string(n);
}

string getCurrentDateTime() {
    time_t now = time(0);
    tm *ltm = localtime(&now);
    char buf[64];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", ltm);
    return string(buf);
}

// Permanent non-deletable history storage (append-only)
void appendPermanentHistory(const string &topic, int score, int total) {
    int count = 0;
    ifstream inFile(HISTORY_FILE);
    string line;
    while (getline(inFile, line)) {
        if (!line.empty()) count++;
    }
    inFile.close();

    ofstream outFile(HISTORY_FILE, ios::app);
    if (outFile.is_open()) {
        outFile << "#" << (count + 1) << " | " << topic
                << " | Score: " << score << "/" << total
                << " | Date: " << getCurrentDateTime() << "\n";
        outFile.close();
    }
}

void showPermanentHistory() {
    cout << "\n==========================================\n";
    cout << "   PERMANENT QUIZ HISTORY (NON-DELETABLE) \n";
    cout << "==========================================\n";
    ifstream inFile(HISTORY_FILE);
    string line;
    vector<string> records;
    while (getline(inFile, line)) {
        if (!line.empty()) records.push_back(line);
    }
    inFile.close();

    if (records.empty()) {
        cout << "No quizzes completed yet.\n";
    } else {
        for (int i = (int)records.size() - 1; i >= 0; --i) {
            cout << records[i] << "\n";
        }
    }
    cout << "==========================================\n";
}

void showPersonalDetails() {
    cout << "\n==========================================\n";
    cout << "             PERSONAL DETAILS             \n";
    cout << "==========================================\n";
    cout << "Name       : Pranta Datta\n";
    cout << "Profession : Mathematics Teacher\n";
    cout << "WhatsApp   : +91 8014746156\n";
    cout << "==========================================\n";
}

// Question Generators
QuestionData buildFractionQuestion(char op) {
    int n1 = randInt(1, 7);
    int d1 = randInt(2, 9);
    int n2 = randInt(1, 7);
    int d2 = randInt(2, 9);

    if (op == '-' && ((double)n1 / d1 < (double)n2 / d2)) {
        swap(n1, n2);
        swap(d1, d2);
    }

    int ansNum = 0, ansDen = 1;
    string opSymbol(1, op);
    if (op == '+') {
        ansNum = n1 * d2 + n2 * d1;
        ansDen = d1 * d2;
    } else if (op == '-') {
        ansNum = n1 * d2 - n2 * d1;
        ansDen = d1 * d2;
    } else if (op == '*') {
        ansNum = n1 * n2;
        ansDen = d1 * d2;
        opSymbol = "x";
    } else {
        ansNum = n1 * d2;
        ansDen = d1 * n2;
        opSymbol = "/";
    }

    string correctStr = formatFraction(ansNum, ansDen);
    string prompt = "[" + to_string(n1) + "/" + to_string(d1) + "] " + opSymbol +
                    " [" + to_string(n2) + "/" + to_string(d2) + "] = ?";

    set<string> choiceSet;
    choiceSet.insert(correctStr);
    while (choiceSet.size() < 4) {
        int fakeNum = max(1, ansNum + randInt(-2, 2));
        int fakeDen = max(2, ansDen + randInt(-2, 2));
        choiceSet.insert(formatFraction(fakeNum, fakeDen));
    }

    vector<string> options(choiceSet.begin(), choiceSet.end());
    shuffle(options.begin(), options.end(), default_random_engine((unsigned)time(0) + rand()));

    int correctIdx = 0;
    for (int i = 0; i < 4; ++i) {
        if (options[i] == correctStr) correctIdx = i;
    }
    return {prompt, options, correctIdx, correctStr};
}

QuestionData buildIntegerQuestion(char op) {
    int a = 0, b = 0, ans = 0;
    string opSymbol(1, op);
    if (op == '+') {
        a = randInt(-15, 15, true);
        b = randInt(-15, 15, true);
        ans = a + b;
    } else if (op == '-') {
        a = randInt(-15, 15, true);
        b = randInt(-15, 15, true);
        ans = a - b;
    } else if (op == '*') {
        a = randInt(-12, 12, true);
        b = randInt(-12, 12, true);
        ans = a * b;
        opSymbol = "x";
    } else {
        b = randInt(-12, 12, true);
        ans = randInt(-12, 12, true);
        a = ans * b;
        opSymbol = "/";
    }

    string correctStr = to_string(ans);
    string prompt = "[" + to_string(a) + "] " + opSymbol + " [" + formatRightInt(b) + "] = ?";

    set<string> choiceSet;
    choiceSet.insert(correctStr);
    if (ans != 0) choiceSet.insert(to_string(-ans));
    int offsets[] = {-4, -3, -2, -1, 1, 2, 3, 4};
    while (choiceSet.size() < 4) {
        int off = offsets[rand() % 8];
        choiceSet.insert(to_string(ans + off));
    }

    vector<string> options(choiceSet.begin(), choiceSet.end());
    shuffle(options.begin(), options.end(), default_random_engine((unsigned)time(0) + rand()));

    int correctIdx = 0;
    for (int i = 0; i < 4; ++i) {
        if (options[i] == correctStr) correctIdx = i;
    }
    return {prompt, options, correctIdx, correctStr};
}

QuestionData buildTableQuestion(bool range11To20) {
    int minT = range11To20 ? 11 : 1;
    int maxT = range11To20 ? 20 : 10;
    int tableNum = randInt(minT, maxT);
    int mult = randInt(1, 10);
    int ans = tableNum * mult;

    string correctStr = to_string(ans);
    string prompt = "[" + to_string(tableNum) + "] x [" + to_string(mult) + "] = ?";

    set<string> choiceSet;
    choiceSet.insert(correctStr);
    int candidates[] = {
        tableNum * (mult + 1),
        tableNum * max(1, mult - 1),
        (tableNum + 1) * mult,
        max(1, tableNum - 1) * mult,
        ans + 10,
        max(1, ans - 10),
        ans + 2,
        max(1, ans - 2)
    };
    while (choiceSet.size() < 4) {
        int pick = candidates[rand() % 8];
        if (pick > 0) choiceSet.insert(to_string(pick));
    }

    vector<string> options(choiceSet.begin(), choiceSet.end());
    shuffle(options.begin(), options.end(), default_random_engine((unsigned)time(0) + rand()));

    int correctIdx = 0;
    for (int i = 0; i < 4; ++i) {
        if (options[i] == correctStr) correctIdx = i;
    }
    return {prompt, options, correctIdx, correctStr};
}

void runQuiz(int category, char opOrRange, bool timerEnabled, bool soundEnabled) {
    const int totalQuestions = 10;
    int score = 0;

    string topicLabel;
    if (category == 1) {
        topicLabel = string("Fraction (") + opOrRange + ")";
    } else if (category == 2) {
        topicLabel = string("Integer (") + opOrRange + ")";
    } else {
        topicLabel = (opOrRange == '2') ? "Multiplication Table 11 to 20" : "Multiplication Table 1 to 10";
    }

    for (int q = 1; q <= totalQuestions; ++q) {
        cout << "\n------------------------------------------\n";
        cout << "Topic: " << topicLabel << " | Question " << q << "/" << totalQuestions
             << " | Score: " << score << "\n";
        cout << "------------------------------------------\n";

        QuestionData qData;
        if (category == 1) qData = buildFractionQuestion(opOrRange);
        else if (category == 2) qData = buildIntegerQuestion(opOrRange);
        else qData = buildTableQuestion(opOrRange == '2');

        cout << "  " << qData.prompt << "\n\n";
        for (int i = 0; i < 4; ++i) {
            cout << "  [" << (i + 1) << "] " << qData.options[i] << "    ";
            if (i == 1) cout << "\n";
        }
        cout << "\n\n";

        bool timedOut = false;
        char choice = readChoiceWithTimeout(20, timerEnabled, soundEnabled, timedOut);

        if (timedOut) {
            cout << "\nTime's up! Correct answer: " << qData.correctStr << "\n";
            playBabyUhOh(soundEnabled);
        } else {
            int chosenIdx = (choice - '1');
            if (chosenIdx == qData.correctIndex) {
                score++;
                cout << "Correct!\n";
                playBabyGiggle(soundEnabled);
            } else {
                cout << "Wrong! Correct answer: " << qData.correctStr << "\n";
                playBabyUhOh(soundEnabled);
            }
        }

        // Automatic next question after short pause
        sleepMs(1200);
    }

    playBabyFanfare(soundEnabled);
    appendPermanentHistory(topicLabel, score, totalQuestions);

    cout << "\n==========================================\n";
    cout << "              QUIZ COMPLETE!              \n";
    cout << "  Final Score: " << score << " out of " << totalQuestions << "\n";
    cout << "  (Saved to permanent history)\n";
    cout << "==========================================\n";
}

int user_main() {
    srand((unsigned)time(0));
    bool timerEnabled = true;
    bool soundEnabled = true;

    while (true) {
        cout << "\n==========================================\n";
        cout << "       FRACTION, INTEGER & TABLES QUIZ    \n";
        cout << "==========================================\n";
        cout << "  [1] Fraction\n";
        cout << "  [2] Integer\n";
        cout << "  [3] Multiplication Table\n";
        cout << "  ----------------------------------------\n";
        cout << "  [4] Quiz History (Permanent)\n";
        cout << "  [5] Personal Details\n";
        cout << "  [6] Toggle 20s Timer (Currently: " << (timerEnabled ? "ON" : "OFF") << ")\n";
        cout << "  [7] Toggle Sound     (Currently: " << (soundEnabled ? "ON" : "OFF") << ")\n";
        cout << "  [0] Exit\n";
        cout << "==========================================\n";
        cout << "Select an option: ";

        int mainChoice;
        if (!(cin >> mainChoice)) {
            cin.clear();
            cin.ignore(10000, '\n');
            continue;
        }
        cin.ignore(10000, '\n');

        if (mainChoice == 0) {
            cout << "Goodbye!\n";
            break;
        } else if (mainChoice == 4) {
            playBabyPop(soundEnabled);
            showPermanentHistory();
        } else if (mainChoice == 5) {
            playBabyPop(soundEnabled);
            showPersonalDetails();
        } else if (mainChoice == 6) {
            timerEnabled = !timerEnabled;
            playBabyPop(soundEnabled);
        } else if (mainChoice == 7) {
            soundEnabled = !soundEnabled;
            playBabyPop(soundEnabled);
        } else if (mainChoice == 1 || mainChoice == 2) {
            playBabyPop(soundEnabled);
            cout << "\n--- " << (mainChoice == 1 ? "FRACTION" : "INTEGER") << " OPERATIONS ---\n";
            cout << "  [1] Addition (+)\n";
            cout << "  [2] Subtraction (-)\n";
            cout << "  [3] Multiplication (x)\n";
            cout << "  [4] Division (/)\n";
            cout << "  [0] Back\n";
            cout << "Choose operation: ";

            int opChoice;
            if (!(cin >> opChoice)) {
                cin.clear();
                cin.ignore(10000, '\n');
                continue;
            }
            cin.ignore(10000, '\n');

            char opChar = '\0';
            if (opChoice == 1) opChar = '+';
            else if (opChoice == 2) opChar = '-';
            else if (opChoice == 3) opChar = '*';
            else if (opChoice == 4) opChar = '/';

            if (opChar != '\0') {
                playBabyPop(soundEnabled);
                runQuiz(mainChoice, opChar, timerEnabled, soundEnabled);
            }
        } else if (mainChoice == 3) {
            playBabyPop(soundEnabled);
            cout << "\n--- MULTIPLICATION TABLE ---\n";
            cout << "  [1] Table 1 to 10\n";
            cout << "  [2] Table 11 to 20\n";
            cout << "  [0] Back\n";
            cout << "Choose table range: ";

            int tblChoice;
            if (!(cin >> tblChoice)) {
                cin.clear();
                cin.ignore(10000, '\n');
                continue;
            }
            cin.ignore(10000, '\n');

            if (tblChoice == 1 || tblChoice == 2) {
                playBabyPop(soundEnabled);
                runQuiz(3, tblChoice == 2 ? '2' : '1', timerEnabled, soundEnabled);
            }
        }
    }

    return 0;
}