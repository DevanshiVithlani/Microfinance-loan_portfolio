/*
 * Microfinance Loan Portfolio and Field Visit Planner  -  C++ GUI (Windows)
 * DAA mini project.  NO external libraries: uses only the Windows API.
 *
 * Compile (MinGW g++ in VS Code):
 *     g++ microfinance_win.cpp -o microfinance.exe -mwindows
 *
 * Algorithms used:
 *  1. Merge Sort         (Divide & Conquer)  sort loans              O(n log n)
 *  2. Binary Search      (Divide & Conquer)  find loan by ID         O(log n)
 *  3. Greedy Knapsack    (Greedy)            fast portfolio pick     O(n log n)
 *  4. 0/1 Knapsack       (Dynamic Prog.)     best portfolio pick     O(n*W)
 *  5. Activity Selection (Greedy)            officer visit plan      O(n)
 *  6. Dijkstra           (Greedy on graph)   shortest route          O(V^2)
 *  7. Prim               (Greedy on graph)   cheapest road network   O(V^2)
 */
#include <windows.h>
#include <vector>
#include <string>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstdarg>
using namespace std;

const int INF = 1000000;

/* ---------- Output helper: everything the algorithms print goes here ---------- */
string out;
void say(const char *fmt, ...) {
    char buf[512];
    va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof buf, fmt, ap); va_end(ap);
    out += buf;
}

/* ---------- Data: one loan application ---------- */
struct Loan {
    int id;
    int amount;   /* money we must lend (thousands) */
    int profit;   /* expected interest income minus expected default loss */
};

/* ======================================================
   1. MERGE SORT (Divide & Conquer)   T(n) = 2T(n/2) + O(n) -> O(n log n)
   key 'r' = profit/amount ratio high->low,  key 'i' = id low->high
   ====================================================== */
bool before(const Loan &a, const Loan &b, char key) {
    if (key == 'i') return a.id <= b.id;
    return (double)a.profit / a.amount >= (double)b.profit / b.amount;
}
void mergeSort(vector<Loan> &a, vector<Loan> &tmp, int lo, int hi, char key) {
    if (lo >= hi) return;
    int mid = (lo + hi) / 2;
    mergeSort(a, tmp, lo, mid, key);          // divide
    mergeSort(a, tmp, mid + 1, hi, key);
    int i = lo, j = mid + 1, k = lo;          // combine
    while (i <= mid && j <= hi) tmp[k++] = before(a[i], a[j], key) ? a[i++] : a[j++];
    while (i <= mid) tmp[k++] = a[i++];
    while (j <= hi)  tmp[k++] = a[j++];
    for (k = lo; k <= hi; k++) a[k] = tmp[k];
}

/* ======================================================
   2. BINARY SEARCH (needs array sorted by id)   T(n) = T(n/2) + O(1) -> O(log n)
   ====================================================== */
int binarySearch(const vector<Loan> &a, int id) {
    int lo = 0, hi = (int)a.size() - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (a[mid].id == id) return mid;
        if (a[mid].id < id) lo = mid + 1; else hi = mid - 1;
    }
    return -1;
}

/* ======================================================
   3. GREEDY PORTFOLIO - best ratio first (loans already sorted by ratio)
   Fast but not always optimal.
   ====================================================== */
int greedyPortfolio(const vector<Loan> &a, int budget) {
    int used = 0, total = 0;
    for (const Loan &l : a)
        if (used + l.amount <= budget) { used += l.amount; total += l.profit; }
    return total;
}

/* ======================================================
   4. 0/1 KNAPSACK (Dynamic Programming) - always optimal
   dp[i][w] = max(dp[i-1][w], dp[i-1][w-amount] + profit)    O(n*W)
   ====================================================== */
int dpPortfolio(const vector<Loan> &a, int budget, vector<int> &chosen) {
    int n = (int)a.size(), W = budget;
    vector<vector<int> > dp(n + 1, vector<int>(W + 1, 0));
    for (int i = 1; i <= n; i++)
        for (int w = 0; w <= W; w++) {
            dp[i][w] = dp[i - 1][w];                                  // skip loan
            if (a[i - 1].amount <= w)                                 // give loan
                dp[i][w] = max(dp[i][w], dp[i - 1][w - a[i - 1].amount] + a[i - 1].profit);
        }
    chosen.assign(n, 0);
    int w = W;
    for (int i = n; i >= 1; i--)                                      // trace back
        if (dp[i][w] != dp[i - 1][w]) { chosen[i - 1] = 1; w -= a[i - 1].amount; }
    return dp[n][W];
}

/* ======================================================
   5. ACTIVITY SELECTION (Greedy) - visits sorted by finish time.
   Always take the earliest-finishing visit that does not overlap. O(n)
   ====================================================== */
struct Visit { const char *village; int start, finish; };

int planVisits(const vector<Visit> &v, int officerEnds) {
    int lastFinish = 0, count = 0;
    for (const Visit &x : v)
        if (x.start >= lastFinish && x.finish <= officerEnds) {
            say("    visit %-9s %2d:00 - %2d:00\n", x.village, x.start, x.finish);
            lastFinish = x.finish; count++;
        }
    return count;
}

/* ======================================================
   Road graph: 0 = Office, 1..5 = villages (km). 0 = no road.
   ====================================================== */
const int V = 6;
const char *place[V] = {"Office", "Rampur", "Sitapur", "Gopalpur", "Nandgaon", "Kheri"};
int roads[V][V] = {
    {0, 4, 8, 0, 0, 0},
    {4, 0, 2, 5, 0, 0},
    {8, 2, 0, 3, 6, 0},
    {0, 5, 3, 0, 2, 7},
    {0, 0, 6, 2, 0, 3},
    {0, 0, 0, 7, 3, 0}};

/* ======================================================
   6. DIJKSTRA - shortest distance from Office. O(V^2)
   ====================================================== */
void dijkstra(int g[V][V], int dist[V], int prev[V]) {
    bool done[V] = {false};
    for (int i = 0; i < V; i++) { dist[i] = INF; prev[i] = -1; }
    dist[0] = 0;
    for (int c = 0; c < V; c++) {
        int u = -1;
        for (int i = 0; i < V; i++)
            if (!done[i] && (u == -1 || dist[i] < dist[u])) u = i;
        if (dist[u] == INF) break;
        done[u] = true;
        for (int v = 0; v < V; v++)
            if (g[u][v] && dist[u] + g[u][v] < dist[v]) { dist[v] = dist[u] + g[u][v]; prev[v] = u; }
    }
}
void printRoute(int prev[], int v) {
    if (prev[v] != -1) { printRoute(prev, prev[v]); say(" -> "); }
    say("%s", place[v]);
}

/* ======================================================
   7. PRIM - cheapest roads connecting every village. O(V^2)
   ====================================================== */
int prim(int g[V][V]) {
    bool in[V] = {false};
    int key[V], total = 0;
    for (int i = 0; i < V; i++) key[i] = INF;
    key[0] = 0;
    for (int c = 0; c < V; c++) {
        int u = -1;
        for (int i = 0; i < V; i++)
            if (!in[i] && (u == -1 || key[i] < key[u])) u = i;
        if (key[u] == INF) return -1;        // some village unreachable
        in[u] = true; total += key[u];
        for (int v = 0; v < V; v++)
            if (g[u][v] && !in[v] && g[u][v] < key[v]) key[v] = g[u][v];
    }
    return total;
}

/* ---------- Scenario logic ---------- */
double since(chrono::steady_clock::time_point t) {
    return chrono::duration<double, milli>(chrono::steady_clock::now() - t).count();
}

void runPortfolio(vector<Loan> loans, int budget, bool detailed) {
    vector<Loan> tmp(loans.size());
    mergeSort(loans, tmp, 0, (int)loans.size() - 1, 'r');       // best ratio first

    auto t = chrono::steady_clock::now();
    int g = greedyPortfolio(loans, budget);
    double gt = since(t);

    vector<int> chosen;
    t = chrono::steady_clock::now();
    int d = dpPortfolio(loans, budget, chosen);
    double dt = since(t);

    say("  Loans = %d, Budget = %d\n", (int)loans.size(), budget);
    say("  Greedy : profit = %6d   time = %8.3f ms   memory = O(n)\n", g, gt);
    say("  DP     : profit = %6d   time = %8.3f ms   memory = O(n*W)\n", d, dt);
    say("  DP gain over greedy = %d\n", d - g);

    if (detailed) {
        say("  Loans chosen by DP: ");
        for (size_t i = 0; i < loans.size(); i++) if (chosen[i]) say("#%d ", loans[i].id);
        say("\n");
        mergeSort(loans, tmp, 0, (int)loans.size() - 1, 'i');   // sort by id for search
        int pos = binarySearch(loans, 5);
        if (pos >= 0)
            say("  Binary search: loan #5 -> amount %d, profit %d\n", loans[pos].amount, loans[pos].profit);
    }
}

void runFieldPlan(bool roadClosed, int officerEnds) {
    int g[V][V];
    for (int i = 0; i < V; i++) for (int j = 0; j < V; j++) g[i][j] = roads[i][j];
    if (roadClosed) { g[1][3] = g[3][1] = 0; say("  ** Road Rampur-Gopalpur CLOSED **\n"); }

    int dist[V], prev[V];
    dijkstra(g, dist, prev);
    say("  Shortest routes from Office (Dijkstra):\n");
    for (int i = 1; i < V; i++) {
        say("    %-9s %2d km : ", place[i], dist[i]);
        printRoute(prev, i); say("\n");
    }
    say("  Cheapest road network (Prim) = %d km\n", prim(g));

    vector<Visit> visits = {{"Rampur", 8, 10}, {"Sitapur", 9, 11}, {"Gopalpur", 10, 12},
                            {"Nandgaon", 11, 13}, {"Kheri", 12, 14}, {"Rampur2", 13, 15}};
    say("  Visit plan (Activity Selection, officer works until %d:00):\n", officerEnds);
    int c = planVisits(visits, officerEnds);
    say("  Total visits scheduled = %d\n", c);
}

vector<Loan> sampleLoans() {
    return {{7, 40, 30}, {3, 30, 24}, {5, 20, 10}, {1, 50, 36},
            {8, 10, 8},  {2, 25, 15}, {6, 35, 28}, {4, 15, 9}};
}

/* ======================================================
   GUI (plain Windows API)
   Each control gets an ID; WM_COMMAND tells us which button was clicked.
   ====================================================== */
enum { ID_BTN1 = 1, ID_BTN2, ID_BTN3, ID_CLEAR, ID_BUDGET, ID_STRESS, ID_SCREEN };
HWND hBudget, hStress, hScreen;

/* Add the text in 'out' to the output box (Windows edit boxes need \r\n) */
void showOutput() {
    string text;
    for (char c : out) { if (c == '\n') text += '\r'; text += c; }
    out.clear();
    int len = GetWindowTextLengthA(hScreen);
    SendMessageA(hScreen, EM_SETSEL, len, len);
    SendMessageA(hScreen, EM_REPLACESEL, FALSE, (LPARAM)text.c_str());
}

void scenario1() {
    int budget = GetDlgItemInt(GetParent(hBudget), ID_BUDGET, NULL, FALSE);
    if (budget < 10 || budget > 300) { MessageBoxA(NULL, "Budget must be 10 to 300.", "Invalid input", MB_OK | MB_ICONWARNING); return; }
    say("\n--- Scenario 1: Normal operation ---\n");
    runPortfolio(sampleLoans(), budget, true);
    runFieldPlan(false, 17);
    showOutput();
}
void scenario2() {
    say("\n--- Scenario 2: Constraint shock (budget 60, road closed, shift ends 13:00) ---\n");
    runPortfolio(sampleLoans(), 60, true);
    runFieldPlan(true, 13);
    showOutput();
}
void scenario3() {
    int n = GetDlgItemInt(GetParent(hStress), ID_STRESS, NULL, FALSE);
    if (n < 100 || n > 2000) { MessageBoxA(NULL, "Number of loans must be 100 to 2000.", "Invalid input", MB_OK | MB_ICONWARNING); return; }
    say("\n--- Scenario 3: Large-data stress test ---\n");
    srand(42);
    vector<Loan> big(n);
    for (int i = 0; i < n; i++) { big[i].id = i + 1; big[i].amount = 5 + rand() % 46; big[i].profit = 2 + rand() % 40; }
    SetCursor(LoadCursor(NULL, IDC_WAIT));
    runPortfolio(big, n * 3, false);
    SetCursor(LoadCursor(NULL, IDC_ARROW));
    showOutput();
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        HINSTANCE hi = ((LPCREATESTRUCTA)lParam)->hInstance;
        HFONT ui = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
        HFONT mono = CreateFontA(16, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, FIXED_PITCH, "Consolas");

        HWND w;
        w = CreateWindowA("STATIC", "Budget (scenario 1):", WS_CHILD | WS_VISIBLE, 10, 14, 130, 20, hwnd, NULL, hi, NULL);
        SendMessageA(w, WM_SETFONT, (WPARAM)ui, TRUE);
        hBudget = CreateWindowA("EDIT", "100", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER, 145, 10, 60, 24, hwnd, (HMENU)ID_BUDGET, hi, NULL);
        SendMessageA(hBudget, WM_SETFONT, (WPARAM)ui, TRUE);
        w = CreateWindowA("STATIC", "Stress loans:", WS_CHILD | WS_VISIBLE, 235, 14, 85, 20, hwnd, NULL, hi, NULL);
        SendMessageA(w, WM_SETFONT, (WPARAM)ui, TRUE);
        hStress = CreateWindowA("EDIT", "1000", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_NUMBER, 325, 10, 60, 24, hwnd, (HMENU)ID_STRESS, hi, NULL);
        SendMessageA(hStress, WM_SETFONT, (WPARAM)ui, TRUE);

        const char *names[4] = {"1. Normal operation", "2. Constraint shock", "3. Stress test", "Clear"};
        for (int i = 0; i < 4; i++) {
            w = CreateWindowA("BUTTON", names[i], WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                              10 + i * 170, 44, 160, 30, hwnd, (HMENU)(INT_PTR)(ID_BTN1 + i), hi, NULL);
            SendMessageA(w, WM_SETFONT, (WPARAM)ui, TRUE);
        }
        hScreen = CreateWindowA("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                                10, 84, 680, 440, hwnd, (HMENU)ID_SCREEN, hi, NULL);
        SendMessageA(hScreen, WM_SETFONT, (WPARAM)mono, TRUE);
        SendMessageA(hScreen, EM_SETLIMITTEXT, 0x7FFFFFFF, 0);
        return 0;
    }
    case WM_SIZE:   // keep the output box filling the window
        MoveWindow(hScreen, 10, 84, LOWORD(lParam) - 20, HIWORD(lParam) - 94, TRUE);
        return 0;
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case ID_BTN1:  scenario1(); break;
        case ID_BTN2:  scenario2(); break;
        case ID_BTN3:  scenario3(); break;
        case ID_CLEAR: SetWindowTextA(hScreen, ""); break;
        }
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nShow) {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = "MicrofinanceWin";
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("MicrofinanceWin", "Microfinance Portfolio & Field Visit Planner",
                              WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 720, 600,
                              NULL, NULL, hInst, NULL);
    ShowWindow(hwnd, nShow);

    MSG m;
    while (GetMessageA(&m, NULL, 0, 0)) { TranslateMessage(&m); DispatchMessageA(&m); }
    return 0;
}